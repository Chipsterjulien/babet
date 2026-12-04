#!/usr/bin/env python3
"""Exercise Babet's encrypted formats, SQLite and worker bindings on disposable files."""
import hashlib
import importlib.util
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent.parent
TESTS = ROOT / "tests/crypto"
FIX = TESTS / "fixtures"
DIGESTS = {
    "empty": "48f473cfd18683c9cd745960be88ab8794b9d46db42824db8c3e7a26a2a7326f",
    "short": "145e71ed491bb38afe4fa60ce37704e9c625a3ee765a50e85ad685d564cc28a1",
    "exact": "680d4db3f49f76a7ff2d6f8127027bb4226451b4f45ac9ae2f548e45373448f0",
    "multi": "b2760ff3a5634874e402dc1b62ba5d38b49e6032f19265b539be92e53df3d286",
}


def run(*args):
    # Argon2 and SQLite3MC use production KDF settings on small ARM boards too.
    subprocess.run(args, check=True, timeout=900)


def main():
    binary = Path(sys.argv[1]).resolve()
    for name, digest in DIGESTS.items():
        assert hashlib.sha256((FIX / f"stream_v1_{name}.bin").read_bytes()).hexdigest() == digest
    with tempfile.TemporaryDirectory(prefix="babet crypto ") as td:
        work = Path(td)
        run(binary, TESTS / "encryption.lua", work, FIX)
        assert not list(work.glob(".babet-write-*"))
        assert not list(work.glob(".babet-sqlite-backup-*"))
        os.link(work / "plain", work / "alias")
        (work / "link").symlink_to(work / "plain")
        run(binary, TESTS / "filesystem.lua", work)
        if importlib.util.find_spec("cryptography"):
            sys.path.insert(0, str(TESTS))
            sys.dont_write_bytecode = True
            import stream_reference as ref
            key = bytes(range(32))
            plain = (work / "plain").read_bytes()
            assert ref.decrypt(key, (work / "blob").read_bytes(), b"a\0b") == plain
            for log in (12, 24):
                (work / str(log)).write_bytes(ref.encrypt(key, plain, chunk_log2=log))
            run(binary, TESTS / "variable_chunks.lua", work)
            print("[PASS] Babet and Python read each other's streams", flush=True)
        else:
            print("[SKIP] live Python interoperability requires python3-cryptography (committed vectors passed)", flush=True)
        project = work / "project"
        project.mkdir()
        (project / "main.lua").write_text("""
local k=assert(babet.crypto.randomBytes(32))
local d=assert(babet.sqlite.open(arg[1],{key=k}))
assert(d:exec('CREATE TABLE note(body)'));assert(d:close())
d=assert(babet.sqlite.open(arg[1],{key=k,readonly=true}));assert(d:close())
assert(babet.crypto.decrypt(k,assert(babet.crypto.encrypt(k,'embedded')))=='embedded')
assert(not pcall(babet.setDumpable,0));assert(babet.setDumpable(false))
local f=assert(io.open('/proc/self/limits'));local limits=f:read('a');f:close()
assert(limits:match('Max core file size%s+0%s+0'));assert(babet.setDumpable(true))
print('[PASS] generated executable and Linux core limits')
""")
        out = work / "embedded"
        run(binary, "--create-exe", project, out)
        run(out, work / "generated.db")


if __name__ == "__main__":
    main()
