#include "crypto.hpp"
#include "lua_utils.hpp"
#include "../project_core/atomic_file.hpp"

#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/rand.h>
#include <openssl/err.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <initializer_list>
#include <memory>
#include <new>
#include <string>
#include <span>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <sys/stat.h>
#include <unistd.h>

namespace {
using Byte = unsigned char;
using Bytes = std::span<const Byte>;
using Mutable = std::span<Byte>;
using namespace std::literals;

constexpr size_t MiB = 1024 * 1024;
constexpr size_t tag_size = 16;
constexpr size_t header_size = 44;
constexpr Byte write_chunk_log = 16;
constexpr auto magic = "BABETENC"sv;
constexpr auto stream_info = "babet.crypto.stream.v1"sv;

// Fixed capacity: no reallocations or uncleansed copies of derived keys or plaintext.
class Buffer {
    std::unique_ptr<Byte[]> storage_;
    size_t capacity_;
public:
    explicit Buffer(size_t size) : storage_(new Byte[std::max<size_t>(1, size)]), capacity_(size) {}
    ~Buffer() { OPENSSL_cleanse(storage_.get(), capacity_); }
    Mutable bytes() { return {storage_.get(), capacity_}; }
};

Bytes bytes(std::string_view s) { return {reinterpret_cast<const Byte *>(s.data()), s.size()}; }
int result(lua_State *L, Bytes b) {
    return push_string_result_protected(L, {reinterpret_cast<const char *>(b.data()), b.size()});
}
// Lua 5.5 external strings can own this allocation without copying the plaintext.
// Use the state's allocator so an embedding host's memory budget still applies.
struct PlaintextStorage {
    lua_Alloc allocator;
    void *userdata;
    size_t length;

    Byte *data() { return reinterpret_cast<Byte *>(this + 1); }

    static void dispose(PlaintextStorage *storage) noexcept {
        const size_t bytes = storage->length + 1;
        OPENSSL_cleanse(storage->data(), bytes);
        storage->allocator(storage->userdata, storage, sizeof(PlaintextStorage) + bytes, 0);
    }
    static void *lua_free(void *userdata, void *, size_t, size_t) noexcept {
        dispose(static_cast<PlaintextStorage *>(userdata));
        return nullptr;
    }
};

using PlaintextOwner = std::unique_ptr<PlaintextStorage, decltype(&PlaintextStorage::dispose)>;

PlaintextOwner allocate_plaintext(lua_State *L, size_t length) {
    void *userdata;
    lua_Alloc allocator = lua_getallocf(L, &userdata);
    // The public limit is 1 GiB, including on 32-bit platforms.
    void *memory = allocator(userdata, nullptr, 0, sizeof(PlaintextStorage) + length + 1);
    if (!memory) throw std::bad_alloc();
    auto *storage = new (memory) PlaintextStorage{allocator, userdata, length};
    storage->data()[length] = 0;
    return PlaintextOwner(storage, PlaintextStorage::dispose);
}

int plaintext_result(lua_State *L, PlaintextOwner &owner) {
    auto emit = [&owner](lua_State *state) noexcept {
        // Once entered, lua_pushexternalstring also frees the buffer on error.
        auto *storage = owner.release();
        const size_t length = storage->length;
        lua_pushexternalstring(state, reinterpret_cast<const char *>(storage->data()),
                               length, PlaintextStorage::lua_free, storage);
        // Account for external bytes when pacing collection, as luaL_pushresult does.
        if (length >= LUAL_BUFFERSIZE) lua_gc(state, LUA_GCSTEP, length);
        lua_pushnil(state);
        return 2;
    };
    return lua_build_results_protected(L, emit, 2);
}

void check_ssl(int status) {
    if (status != 1) {
        ERR_clear_error();
        throw std::runtime_error("cryptographic operation failed");
    }
}
void random_bytes(Mutable out) { check_ssl(RAND_bytes(out.data(), static_cast<int>(out.size()))); }

void arity(lua_State *L, int least, int most) {
    if (!lua_arity_between(L, least, most)) luaL_error(L, "babet.crypto: wrong number of arguments");
}
Bytes binary(lua_State *L, int idx) {
    luaL_checktype(L, idx, LUA_TSTRING);
    size_t size;
    const char *p = lua_tolstring(L, idx, &size);
    return {reinterpret_cast<const Byte *>(p), size};
}
Bytes bounded(lua_State *L, int idx, size_t low, size_t high) {
    Bytes b = binary(L, idx);
    if (b.size() < low || b.size() > high) luaL_argerror(L, idx, "invalid byte length");
    return b;
}
Bytes aes_key(lua_State *L, const char *operation) {
    if (lua_type(L, 1) != LUA_TSTRING || lua_rawlen(L, 1) != 32)
        luaL_error(L, "babet.crypto.%s: key must be a 32-byte string", operation);
    return binary(L, 1);
}
lua_Integer integer(lua_State *L, int idx, lua_Integer low, lua_Integer high) {
    if (!lua_isinteger(L, idx)) luaL_argerror(L, idx, "expected an integer");
    auto n = lua_tointeger(L, idx);
    if (n < low || n > high) luaL_argerror(L, idx, "integer outside allowed range");
    return n;
}
void options(lua_State *L, int idx, std::initializer_list<std::string_view> keys) {
    if (lua_isnoneornil(L, idx)) return;
    luaL_checktype(L, idx, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, idx)) {
        if (!lua_is_strict_string(L, -2)) luaL_error(L, "babet.crypto: expected string option name");
        size_t n;
        const char *k = lua_tolstring(L, -2, &n);
        if (std::find(keys.begin(), keys.end(), std::string_view(k, n)) == keys.end())
            luaL_error(L, "babet.crypto: unknown option");
        lua_pop(L, 1);
    }
}
// Keep option values rooted, including strings from a weak table.
bool field(lua_State *L, int idx, const char *name) {
    if (!lua_istable(L, idx)) return false;
    lua_pushstring(L, name);
    lua_rawget(L, idx);
    return !lua_isnil(L, -1);
}
lua_Integer number_option(lua_State *L, int idx, const char *key, lua_Integer def,
                          lua_Integer low, lua_Integer high) {
    return field(L, idx, key) ? integer(L, -1, low, high) : def;
}
bool bool_option(lua_State *L, int idx, const char *key, bool def) {
    if (!field(L, idx, key)) return def;
    luaL_checktype(L, -1, LUA_TBOOLEAN);
    return lua_toboolean(L, -1);
}
Bytes aad_option(lua_State *L, int idx) { return field(L, idx, "aad") ? binary(L, -1) : Bytes{}; }

OSSL_PARAM octets(const char *name, Bytes value) {
    return OSSL_PARAM_construct_octet_string(name, const_cast<Byte *>(value.data()), value.size());
}
void derive(const char *name, OSSL_PARAM *params, Mutable output) {
    std::unique_ptr<EVP_KDF, decltype(&EVP_KDF_free)> kdf(EVP_KDF_fetch(nullptr, name, nullptr), EVP_KDF_free);
    if (!kdf) check_ssl(0);
    std::unique_ptr<EVP_KDF_CTX, decltype(&EVP_KDF_CTX_free)> ctx(EVP_KDF_CTX_new(kdf.get()), EVP_KDF_CTX_free);
    if (!ctx) check_ssl(0);
    check_ssl(EVP_KDF_derive(ctx.get(), output.data(), output.size(), params));
}
void hkdf(Bytes key, Bytes salt, Bytes info, Mutable out) {
    char digest[] = "SHA256";
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_utf8_string(OSSL_KDF_PARAM_DIGEST, digest, 0),
        octets(OSSL_KDF_PARAM_KEY, key), octets(OSSL_KDF_PARAM_INFO, info),
        OSSL_PARAM_construct_end(), OSSL_PARAM_construct_end()
    };
    if (!salt.empty()) params[3] = octets(OSSL_KDF_PARAM_SALT, salt);
    derive("HKDF", params, out);
}
int l_random(lua_State *L) {
    arity(L, 1, 1);
    Buffer out(integer(L, 1, 1, MiB));
    random_bytes(out.bytes());
    return result(L, out.bytes());
}
int l_hkdf(lua_State *L) {
    arity(L, 4, 4);
    auto key = bounded(L, 1, 1, 1024), salt = bounded(L, 2, 0, 1024), info = bounded(L, 3, 0, 1024);
    Buffer out(integer(L, 4, 1, 8160));
    hkdf(key, salt, info, out.bytes());
    return result(L, out.bytes());
}
int l_argon(lua_State *L) {
    arity(L, 2, 3);
    auto password = bounded(L, 1, 0, 65536), salt = bounded(L, 2, 8, 1024);
    options(L, 3, {"memory", "iterations", "parallelism", "length"});
    uint32_t lanes = number_option(L, 3, "parallelism", 4, 1, 16);
    uint32_t memory = number_option(L, 3, "memory", 65536, 8 * lanes, 4194304);
    uint32_t iterations = number_option(L, 3, "iterations", 3, 1, 100);
    uint32_t threads = 1;
    Buffer out(number_option(L, 3, "length", 32, 16, 64));
    OSSL_PARAM params[] = {
        octets(OSSL_KDF_PARAM_PASSWORD, password), octets(OSSL_KDF_PARAM_SALT, salt),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ITER, &iterations),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_MEMCOST, &memory),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_LANES, &lanes),
        OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_THREADS, &threads), OSSL_PARAM_construct_end()
    };
    derive("ARGON2ID", params, out.bytes());
    return result(L, out.bytes());
}

// GCM emits one output byte per input byte and adds no final plaintext.
void gcm(bool encrypt, Bytes key, Bytes nonce, std::initializer_list<Bytes> aad,
         Bytes input, Mutable output, Byte *tag) {
    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx) check_ssl(0);
    check_ssl(EVP_CipherInit_ex2(ctx.get(), EVP_aes_256_gcm(), key.data(), nonce.data(), encrypt, nullptr));
    int count = 0;
    for (Bytes part : aad) {
        while (!part.empty()) {
            auto n = std::min<size_t>(part.size(), INT_MAX);
            check_ssl(EVP_CipherUpdate(ctx.get(), nullptr, &count, part.data(), static_cast<int>(n)));
            part = part.subspan(n);
        }
    }
    if (!input.empty()) {
        check_ssl(EVP_CipherUpdate(ctx.get(), output.data(), &count, input.data(), static_cast<int>(input.size())));
        if (static_cast<size_t>(count) != input.size()) check_ssl(0);
    }
    if (!encrypt) check_ssl(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, tag_size, tag));
    std::array<Byte, EVP_MAX_BLOCK_LENGTH> final{};
    int ok = EVP_CipherFinal_ex(ctx.get(), final.data(), &count);
    OPENSSL_cleanse(final.data(), final.size());
    if (!encrypt && ok != 1) {
        ERR_clear_error();
        throw std::runtime_error("authentication failed");
    }
    check_ssl(ok);
    if (count != 0) check_ssl(0);
    if (encrypt) check_ssl(EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, tag_size, tag));
}

template<bool encrypt>
int l_blob(lua_State *L) {
    arity(L, 2, 3);
    auto key = aes_key(L, encrypt ? "encrypt" : "decrypt"), data = binary(L, 2);
    options(L, 3, {"aad"});
    auto aad = aad_option(L, 3);
    constexpr size_t prefix = 14, overhead = prefix + tag_size;
    if constexpr (encrypt) {
        if (data.size() > 256 * MiB) return push_fail_protected(L, "too large");
        Buffer storage(data.size() + overhead);
        auto out = storage.bytes();
        out[0] = out[1] = 1;
        auto nonce = out.subspan(2, 12);
        random_bytes(nonce);
        gcm(true, key, nonce, {out.first(2), aad}, data, out.subspan(prefix, data.size()), out.last(tag_size).data());
        return result(L, out);
    } else {
        if (data.size() < overhead) return push_fail_protected(L, "invalid format");
        if (data[0] != 1 || data[1] != 1) return push_fail_protected(L, "unsupported version");
        if (data.size() - overhead > 256 * MiB) return push_fail_protected(L, "too large");
        Buffer clear(data.size() - overhead);
        auto tag = data.last(tag_size);
        gcm(false, key, data.subspan(2,12), {data.first(2), aad}, data.subspan(prefix, clear.bytes().size()),
            clear.bytes(), const_cast<Byte *>(tag.data()));
        return result(L, clear.bytes());
    }
}

[[noreturn]] void io_error(const char *operation, const char *action, const char *path) {
    const int saved = errno;
    throw std::system_error(saved, std::generic_category(),
                            std::string("babet.crypto.") + operation + ": " + action + " '" + path + "'");
}

class Input {
    const char *operation_;
    const char *path_ = nullptr;
    int fd_ = -1;
    Bytes memory_;
    uint64_t size_ = 0;
public:
    explicit Input(const char *operation) : operation_(operation) {}
    Input(const Input &) = delete;
    Input &operator=(const Input &) = delete;
    ~Input() { if (fd_ >= 0) ::close(fd_); }
    void memory(Bytes data) { memory_ = data; size_ = data.size(); }
    void open(const char *path) {
        path_ = path;
        fd_ = ::open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (fd_ < 0) io_error(operation_, "open source", path_);
        struct stat st{};
        if (::fstat(fd_, &st) < 0) io_error(operation_, "stat source", path_);
        if (!S_ISREG(st.st_mode) || st.st_size < 0)
            throw std::runtime_error(std::string("babet.crypto.") + operation_ +
                                     ": source must be a regular file: '" + path + "'");
        size_ = static_cast<uint64_t>(st.st_size);
    }
    int fd() const { return fd_; }
    uint64_t size() const { return size_; }
    // A short positive POSIX read is not necessarily EOF.
    size_t fill(Mutable out) {
        if (fd_ < 0) {
            size_t n = std::min(out.size(), memory_.size());
            if (n) std::memcpy(out.data(), memory_.data(), n);
            memory_ = memory_.subspan(n);
            return n;
        }
        size_t total = 0;
        while (total < out.size()) {
            ssize_t n = ::read(fd_, out.data() + total, out.size() - total);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) io_error(operation_, "read source", path_);
            if (!n) break;
            total += static_cast<size_t>(n);
        }
        return total;
    }
};

const char *path_arg(lua_State *L, int idx) {
    auto b = binary(L, idx);
    if (std::memchr(b.data(), 0, b.size())) luaL_argerror(L, idx, "path contains NUL");
    return reinterpret_cast<const char *>(b.data());
}
void write_fd(int fd, Bytes data, const char *operation, const char *path) {
    while (!data.empty()) {
        ssize_t n = ::write(fd, data.data(), data.size());
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) {
            if (n == 0) errno = EIO;
            io_error(operation, "write temporary destination for", path);
        }
        data = data.subspan(static_cast<size_t>(n));
    }
}
void read_header(Input &input, Mutable header, Mutable prefix) {
    // v1 requires the header and at least one tag, even for an empty file.
    if (input.fill(header) != header.size() || input.fill(prefix) != prefix.size())
        throw std::runtime_error("invalid format");
    if (std::memcmp(header.data(), magic.data(), magic.size())) throw std::runtime_error("invalid format");
    if (header[8] != 1 || header[9] != 1) throw std::runtime_error("unsupported version");
    if (header[10] < 12 || header[10] > 24 || header[11]) throw std::runtime_error("invalid format");
}
uint64_t clear_length(Bytes header, uint64_t payload) {
    const uint64_t record = (uint64_t{1} << header[10]) + tag_size;
    const auto tail = payload % record;
    if (tail && tail < tag_size) throw std::runtime_error("authentication failed");
    return payload - (payload / record + (tail != 0)) * tag_size;
}

// All file output is staged until the final record and EOF have been verified.
template<class Write>
void records(bool encrypt, Bytes master, Bytes aad, Input &in, Bytes header, Bytes prefix, Write write) {
    Buffer key(32);
    hkdf(master, header.subspan(12), bytes(stream_info), key.bytes());
    size_t chunk = size_t{1} << header[10];
    size_t record = encrypt ? chunk : chunk + tag_size;
    Buffer source(record), target(chunk + tag_size), lookahead(1);
    uint64_t index = 0;
    for (;;) {
        auto buffer = source.bytes();
        if (!prefix.empty()) std::memcpy(buffer.data(), prefix.data(), prefix.size());
        size_t n = prefix.size() + in.fill(buffer.subspan(prefix.size()));
        if (!encrypt && n < tag_size) throw std::runtime_error("authentication failed");
        // A full final record has the same size as a non-final record. Read
        // one byte ahead before authenticating the final flag.
        bool final = n < record || in.fill(lookahead.bytes()) == 0;
        auto data = buffer.first(n);
        std::array<Byte, 12> nonce{};
        for (unsigned j = 0; j < 8; ++j) nonce[11 - j] = static_cast<Byte>(index >> (8 * j));
        Byte end = final ? 1 : 0;
        size_t plain = encrypt ? n : n - tag_size;
        auto out = target.bytes().first(plain);
        auto *tag = encrypt ? target.bytes().data() + plain : data.data() + plain;
        gcm(encrypt, key.bytes(), nonce, {header, Bytes(nonce).subspan(4), Bytes(&end, 1), aad},
            data.first(plain), out, tag);
        write(Bytes(target.bytes()).first(plain + (encrypt ? tag_size : 0)));
        if (final) break;
        prefix = lookahead.bytes();
        ++index;
    }
}

enum class FileOp { encrypt, decrypt, from_memory, to_memory };
template<FileOp op>
int l_file(lua_State *L) {
    constexpr bool encrypt = op == FileOp::encrypt || op == FileOp::from_memory;
    constexpr bool to_memory = op == FileOp::to_memory;
    constexpr int opt = to_memory ? 3 : 4;
    arity(L, opt - 1, opt);
    constexpr const char *operation = op == FileOp::encrypt ? "encryptFile" :
                                      op == FileOp::decrypt ? "decryptFile" :
                                      op == FileOp::from_memory ? "encryptToFile" : "decryptFromFile";
    auto key = aes_key(L, operation);
    const char *source = nullptr;
    Bytes data;
    if constexpr (op == FileOp::from_memory) data = binary(L, 2);
    else source = path_arg(L, 2);
    const char *destination = nullptr;
    if constexpr (!to_memory) destination = path_arg(L, 3);
    babet_atomic_file::Options policy;
    size_t limit = 0;
    if constexpr (to_memory) {
        options(L, opt, {"aad", "max_size"});
        limit = number_option(L, opt, "max_size", 64 * MiB, 0, 1024 * MiB);
    } else {
        options(L, opt, {"aad", "permissions", "overwrite", "durable"});
        policy.permissions = number_option(L, opt, "permissions", 0600, 0, 0777);
        policy.overwrite = bool_option(L, opt, "overwrite", false);
        policy.durable = bool_option(L, opt, "durable", true);
    }
    auto aad = aad_option(L, opt);
    Input input(operation);
    if (source) input.open(source); else input.memory(data);
    Buffer header_storage(header_size), prefix(encrypt ? 0 : tag_size);
    auto header = header_storage.bytes();
    if constexpr (encrypt) {
        std::memcpy(header.data(), magic.data(), magic.size());
        header[8] = header[9] = 1;
        header[10] = write_chunk_log;
        header[11] = 0;
        random_bytes(header.subspan(12));
    } else {
        read_header(input, header, prefix.bytes());
    }
    if constexpr (to_memory) {
        if (input.size() < header_size + tag_size) return push_fail_protected(L, "invalid format");
        auto plain = clear_length(header, input.size() - header_size);
        if (plain > limit) return push_fail_protected(L, "too large");
        auto output = allocate_plaintext(L, static_cast<size_t>(plain));
        Mutable remaining(output->data(), output->length);
        records(false, key, aad, input, header, prefix.bytes(), [&](Bytes block) {
            if (block.size() > remaining.size()) throw std::runtime_error("authentication failed");
            if (!block.empty()) std::memcpy(remaining.data(), block.data(), block.size());
            remaining = remaining.subspan(block.size());
        });
        if (!remaining.empty()) throw std::runtime_error("authentication failed");
        return plaintext_result(L, output);
    } else {
        auto writer = [&](int fd, std::string &) {
            if constexpr (encrypt) write_fd(fd, header, operation, destination);
            records(encrypt, key, aad, input, header, prefix.bytes(), [&](Bytes b) { write_fd(fd, b, operation, destination); });
            return true;
        };
        std::string error;
        if (!babet_atomic_file::write_stream_atomic(destination, policy, input.fd(), writer, error))
            return push_fail_protected(L, std::string("babet.crypto.") + operation + ": " + error);
        return push_ok_protected(L);
    }
}
int l_identify(lua_State *L) {
    arity(L, 1, 1);
    auto path = path_arg(L, 1);
    Input input("isEncryptedFile");
    input.open(path);
    Buffer prefix(magic.size());
    bool match = input.fill(prefix.bytes()) == magic.size() &&
                 std::memcmp(prefix.bytes().data(), magic.data(), magic.size()) == 0;
    lua_pushboolean(L, match);
    lua_pushnil(L);
    return 2;
}

template<int (*Fn)(lua_State *)>
int operational(lua_State *L) {
    try { return Fn(L); }
    catch (const std::runtime_error &error) { return push_fail_protected(L, error.what()); }
}
template<int (*Fn)(lua_State *)>
int binding(lua_State *L) {
    return lua_cfunction_exception_boundary<operational<Fn>>(L, "out of memory",
        "cryptographic operation failed", "cryptographic operation failed");
}

// Catch Lua allocation failures during argument handling as well as result creation.
// Lua already leaves its fixed memory-error string on the stack.
int decrypt_from_file(lua_State *L) {
    const int nargs = lua_gettop(L);
    lua_pushcfunction(L, binding<l_file<FileOp::to_memory>>);
    lua_insert(L, 1);
    const int status = lua_pcall(L, nargs, LUA_MULTRET, 0);
    if (status == LUA_OK) return lua_gettop(L);
    if (status != LUA_ERRMEM) return lua_error(L);
    lua_pushnil(L);
    lua_insert(L, -2);
    return 2;
}
} // namespace

void register_crypto(lua_State *L) {
    static const luaL_Reg methods[] = {
        {"randomBytes", binding<l_random>}, {"argon2id", binding<l_argon>}, {"hkdf", binding<l_hkdf>},
        {"encrypt", binding<l_blob<true>>}, {"decrypt", binding<l_blob<false>>},
        {"encryptFile", binding<l_file<FileOp::encrypt>>}, {"decryptFile", binding<l_file<FileOp::decrypt>>},
        {"encryptToFile", binding<l_file<FileOp::from_memory>>}, {"decryptFromFile", decrypt_from_file},
        {"isEncryptedFile", binding<l_identify>}, {nullptr, nullptr}
    };
    luaL_newlib(L, methods);
    lua_setfield(L, -2, "crypto");
}
