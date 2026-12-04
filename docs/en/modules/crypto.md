> **English** | [Français](../../fr/modules/crypto.md)

# Authenticated encryption with babet.crypto

The module supplies randomness, key derivation, and authenticated encryption in memory and on disk. The CLI, generated applications and workers use the runtime’s OpenSSL provider. Success returns the value and `nil`. Operational errors return `nil, err`. Wrong arity, types, option ranges and unknown options raise Lua errors. Strings accept binary data, including NUL bytes.

## Deriving and using keys

```lua
local c = babet.crypto
local salt = assert(c.randomBytes(16)) -- save this salt for reopening
local master = assert(c.argon2id(password, salt))
local key = assert(c.hkdf(master, "", "notes.content.v1", 32))
local blob = assert(c.encrypt(key, "Hello", {aad = "note:42"}))
local text, err = c.decrypt(key, blob, {aad = "note:42"})
```

| Function | Contract |
| --- | --- |
| `randomBytes(n)` | Returns 1 to 1,048,576 random bytes from OpenSSL. |
| `argon2id(password, salt, opts?)` | Argon2id v1.3. Password length is 0–65,536 bytes and salt length is 8–1,024 bytes. |
| `hkdf(key, salt, info, length)` | HKDF-SHA256 extract and expand. Key length is 1–1,024 bytes, salt and info are 0–1,024 bytes, output is 1–8,160 bytes. Empty salt uses the RFC 5869 default. |
| `encrypt(key, plaintext, opts?)` / `decrypt(key, blob, opts?)` | AES-256-GCM with a 32-byte key. Plaintext is limited to 256 MiB. Optional `aad` is an authenticated binary string with an empty default. Supply the same bytes on decryption. |

| Argon2id option | Default | Integer range |
| --- | --- | --- |
| `memory` (KiB) | 65536 | 8 × `parallelism` to 4194304 |
| `iterations` | 3 | 1–100 |
| `parallelism` (lanes) | 4 | 1–16 |
| `length` (bytes) | 32 | 16–64 |

Derivation uses one OpenSSL thread. Derivation and file operations block their calling thread. A worker can perform the entire operation locally. Worker messages accept NUL-free UTF-8 strings. Encoding and decoding a transferred key, for example with Base64, creates additional copies of the secret. Babet cleanses native plaintext and key buffers on release. Lua strings have garbage-collected lifetimes. Lua can retain other copies until collection.

Encryption protects data at rest. Malicious software running under the same user account may be able to intercept input or recover data after the application unlocks, depending on its access to the session. `babet.setDumpable(false)` restricts core dumps and some debugger access. Isolating a hostile program requires a separate boundary, such as a different user account.

## Files

| Function | Result |
| --- | --- |
| `encryptFile(key, src, dst, opts?)` | Streams a regular file and publishes the ciphertext at `dst`. |
| `decryptFile(key, src, dst, opts?)` | Publishes plaintext after authenticating every record. |
| `encryptToFile(key, data, dst, opts?)` | Writes encrypted records from an in-memory string. |
| `decryptFromFile(key, src, opts?)` | Returns a plaintext string. `max_size` defaults to 64 MiB and ranges from 0 bytes to 1 GiB. The size is checked before decryption. Once authentication succeeds, Lua takes ownership of the result buffer without a second full-size copy. An allocation failure returns `nil, err`. |
| `isEncryptedFile(path)` | Checks for the eight-byte signature. Use decryption to authenticate the file. Read errors return `nil, err`. |

The three writers return `true, nil`. Options are `aad`, `overwrite` (default `false`), `permissions` (default 0600, integer 0–511) and `durable` (default `true`). `decryptFromFile` takes `aad` and `max_size`. Source symlinks to regular files are followed. A destination with the same inode is rejected.

Publication follows [writeFileAtomic](write-file-atomic.md). A private temporary is created in the destination directory. Read or authentication failures remove the temporary and preserve any prior destination. If the final directory sync fails after publication, the new file is visible and its durability is uncertain. Decryption to disk stages plaintext on the destination filesystem. Abrupt process termination or power loss can leave this temporary file on disk. Display an image without a plaintext file by passing the result of `decryptFromFile` to `gui.picture {data = ...}`.

## Version 1 formats

**String.** Bytes `01 01` identify version 1 and AES-256-GCM. A random 12-byte nonce, the ciphertext and a 16-byte tag follow. GCM authenticates the two identifier bytes followed by caller AAD. An empty message occupies 30 bytes.

**File.** The 44-byte header contains the eight bytes `BABETENC`, version 1, algorithm 1, the base-2 logarithm of chunk size, reserved byte 0 and a fresh random 32-byte salt. The file key is `HKDF-SHA256(key, salt, "babet.crypto.stream.v1", 32)`. Writers use 65,536-byte chunks. Readers accept chunk exponents 12 through 24.

Each record ends with a 16-byte GCM tag. Its nonce is four zero bytes followed by the zero-based unsigned 64-bit index in big-endian order. Its AAD concatenates the header, the eight-byte index, a final flag byte (1 for the last record, 0 otherwise) and caller AAD. EOF identifies the last record, which may occupy a full chunk. An empty file has one final empty record.

| Stable error | Meaning |
| --- | --- |
| `invalid format` | Input too short, wrong magic, invalid chunk exponent or nonzero reserved byte. |
| `unsupported version` | Unsupported version or algorithm. |
| `authentication failed` | Wrong key or AAD, altered content or inconsistent record length. |
| `too large` | Size limit exceeded. |

File errors include a system diagnostic. For database pages and backups, see the [SQLite module](sqlite.md).
