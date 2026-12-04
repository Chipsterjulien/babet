// Exercise the real binding with an embedding host that refuses allocations.
#include "crypto.hpp"

#include <lua.hpp>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr size_t plaintext_size = 150000; // stream_v1_multi.bin
enum class Failure { none, plaintext, after_plaintext };
struct Allocator {
    Failure failure = Failure::none;
    void *plaintext = nullptr;
    bool armed = false;
    unsigned refused = 0;
    unsigned released = 0;
};

void check(bool ok, const char *message) {
    if (!ok) {
        std::fprintf(stderr, "[FAIL] decryptFromFile: %s\n", message);
        std::exit(1);
    }
}

void *allocate(void *ud, void *ptr, size_t old_size, size_t size) {
    auto &a = *static_cast<Allocator *>(ud);
    if (!size) {
        if (ptr && ptr == a.plaintext) {
            check(old_size > plaintext_size, "unexpected result allocation size");
            auto *end = static_cast<unsigned char *>(ptr) + old_size;
            for (size_t i = 1; i <= plaintext_size + 1; ++i)
                check(end[-static_cast<std::ptrdiff_t>(i)] == 0, "released plaintext was not cleansed");
            a.plaintext = nullptr;
            ++a.released;
        }
        std::free(ptr);
        return nullptr;
    }
    const bool large = !ptr && size >= plaintext_size && size < plaintext_size + 1024;
    if ((a.failure == Failure::plaintext && large) ||
        (a.failure == Failure::after_plaintext && a.armed && (!ptr || size > old_size))) {
        ++a.refused;
        return nullptr;
    }
    void *next = std::realloc(ptr, size);
    if (next && large) {
        check(a.plaintext == nullptr, "allocated two full result buffers");
        a.plaintext = next;
        a.armed = true;
    }
    return next;
}

void run(lua_State *L, Allocator &a, Failure failure, bool valid_key, const char *path) {
    lua_getglobal(L, "crypto");
    lua_getfield(L, -1, "decryptFromFile");
    lua_remove(L, -2);
    char key[32];
    for (unsigned i = 0; i < sizeof(key); ++i) key[i] = static_cast<char>(i);
    if (!valid_key) ++key[0];
    lua_pushlstring(L, key, sizeof(key));
    lua_pushstring(L, path);
    a.failure = failure;
    a.armed = false;
    a.refused = 0;
    const auto released_before = a.released;
    int status = lua_pcall(L, 2, LUA_MULTRET, 0);
    a.failure = Failure::none;
    check(status == LUA_OK && lua_gettop(L) == 2, "operational failure raised a Lua error or changed arity");
    if (failure == Failure::none && valid_key) {
        size_t n;
        const auto *data = reinterpret_cast<const unsigned char *>(lua_tolstring(L, 1, &n));
        check(data && n == plaintext_size && lua_isnil(L, 2), "wrong successful result");
        for (size_t i = 0; i < n; ++i) check(data[i] == (i * 7 % 256), "incorrect plaintext");
        check(a.plaintext && a.released == released_before, "Lua lost the live string");
    } else {
        check(lua_isnil(L, 1) && lua_type(L, 2) == LUA_TSTRING, "expected nil and an error string");
        const char *err = lua_tostring(L, 2);
        if (failure == Failure::none) check(std::strcmp(err, "authentication failed") == 0, err);
        else check(a.refused && std::strstr(err, "memory"), "did not report the injected allocation failure");
    }
    lua_settop(L, 0);
    lua_gc(L, LUA_GCCOLLECT);
    check(!a.plaintext, "result buffer leaked");
    const unsigned expected = failure == Failure::plaintext ? 0 : 1;
    check(a.released == released_before + expected, "result buffer release count");
}
} // namespace

int main(int argc, char **argv) {
    check(argc == 2, "expected the 150000-byte stream fixture");
    Allocator allocator;
    lua_State *L = lua_newstate(allocate, &allocator, 42);
    check(L != nullptr, "could not create Lua state");
    lua_newtable(L);
    register_crypto(L);
    lua_getfield(L, -1, "crypto");
    lua_setglobal(L, "crypto");
    lua_pop(L, 1);
    run(L, allocator, Failure::none, true, argv[1]);
    run(L, allocator, Failure::plaintext, true, argv[1]);
    run(L, allocator, Failure::after_plaintext, true, argv[1]);
    run(L, allocator, Failure::none, false, argv[1]);
    run(L, allocator, Failure::none, true, argv[1]);
    lua_close(L);
    std::puts("[PASS] decryptFromFile returns allocation errors, recovers and cleanses its single result buffer");
}
