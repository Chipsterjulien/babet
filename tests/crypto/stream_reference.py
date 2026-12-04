#!/usr/bin/env python3
"""Implémentation de référence du format de fichier chiffré babet.crypto v1
(sert de spécification exécutable et produit les fichiers de test).
Dépendance : python3-cryptography (paquet Ubuntu) ou pip install cryptography."""
import os, struct, sys, hashlib
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from cryptography.hazmat.primitives.kdf.hkdf import HKDF
from cryptography.hazmat.primitives import hashes
from cryptography.exceptions import InvalidTag

MAGIC = b"BABETENC"
VERSION, ALG_AES256GCM, CHUNK_LOG2 = 1, 1, 16
HEADER_LEN, TAG_LEN = 44, 16
INFO = b"babet.crypto.stream.v1"

class AuthError(Exception): pass
class FormatError(Exception): pass

def file_key(key, salt):
    return HKDF(algorithm=hashes.SHA256(), length=32, salt=salt, info=INFO).derive(key)

def chunk_nonce(i):
    return b"\x00\x00\x00\x00" + struct.pack(">Q", i)

def chunk_aad(header, i, final, aad):
    return header + struct.pack(">Q", i) + (b"\x01" if final else b"\x00") + aad

def encrypt(key, plaintext, aad=b"", salt=None, chunk_log2=CHUNK_LOG2):
    assert len(key) == 32
    salt = os.urandom(32) if salt is None else salt
    header = MAGIC + bytes([VERSION, ALG_AES256GCM, chunk_log2, 0]) + salt
    k = AESGCM(file_key(key, salt))
    size = 1 << chunk_log2
    out = [header]
    i, pos = 0, 0
    while True:
        chunk = plaintext[pos:pos + size]
        pos += len(chunk)
        final = pos >= len(plaintext)          # plus rien après ce morceau
        out.append(k.encrypt(chunk_nonce(i), chunk, chunk_aad(header, i, final, aad)))
        i += 1
        if final:
            return b"".join(out)

def decrypt(key, data, aad=b""):
    assert len(key) == 32
    if len(data) < HEADER_LEN + TAG_LEN or data[:8] != MAGIC:
        raise FormatError("invalid format")
    header = data[:HEADER_LEN]
    version, alg, chunk_log2, reserved = header[8], header[9], header[10], header[11]
    if version != VERSION or alg != ALG_AES256GCM:
        raise FormatError("unsupported version")
    if not 12 <= chunk_log2 <= 24 or reserved != 0:
        raise FormatError("invalid format")
    k = AESGCM(file_key(key, header[12:44]))
    record = (1 << chunk_log2) + TAG_LEN
    out, i, pos = [], 0, HEADER_LEN
    while True:
        rec = data[pos:pos + record]
        if len(rec) < TAG_LEN:
            raise AuthError("authentication failed")   # morceau final absent ou tronqué
        pos += len(rec)
        final = pos >= len(data)
        try:
            out.append(k.decrypt(chunk_nonce(i), rec, chunk_aad(header, i, final, aad)))
        except InvalidTag:
            raise AuthError("authentication failed")
        i += 1
        if final:
            return b"".join(out)

if __name__ == "__main__":
    # Fichiers de test déterministes (sel fixe) pour la suite de tests de Babet.
    key = bytes(range(32)); salt = bytes(range(0x40, 0x60))
    outdir = sys.argv[1] if len(sys.argv) > 1 else "."
    cases = {
        "stream_v1_empty.bin": (b"", b""),
        "stream_v1_short.bin": (b"Besace", b"fichier:7"),
        "stream_v1_exact.bin": (bytes((i * 7) % 256 for i in range(65536)), b""),
        "stream_v1_multi.bin": (bytes((i * 7) % 256 for i in range(150000)), b""),
    }
    for name, (plain, aad) in cases.items():
        blob = encrypt(key, plain, aad, salt)
        with open(os.path.join(outdir, name), "wb") as f:
            f.write(blob)
        print(f"{name}: {len(plain)} octets clairs -> {len(blob)} octets, "
              f"sha256 {hashlib.sha256(blob).hexdigest()}, aad={aad!r}")
