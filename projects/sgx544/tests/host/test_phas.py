# SPDX-License-Identifier: MIT
import hashlib
import itertools
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

def convert(mode, data, success=True):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "input"
        path.write_bytes(data)
        p = subprocess.run([sys.argv[1], "phas-" + mode, path], capture_output=True)
        if p.returncode != (0 if success else 2):
            raise RuntimeError((p.returncode, p.stderr))
        return p.stdout

text = bytearray()
binary = bytearray()
for addr, size, dep, a, b, c in itertools.product(
        (0, 8, 0xfffffff8), range(0, 1024, 4), range(3), range(2), range(2), range(2)):
    text.extend(f"phas {addr} {size} {dep} {a} {b} 0 {c}\n".encode())
    high = 0xfa440000 + 524288*c + 8192*a + 4096*b + [0,512,256][dep] + size//4
    binary.extend(struct.pack("<II", addr//8, high))
text.extend(b"phas 0 0 0 0 0 1 0\nphas 0 0 0 0 0 1 1\n")
binary.extend(bytes.fromhex("00000000000744fa0000000000074cfa"))
for offset, flag, count in itertools.product((0, 8, 0x7ffff8), range(2), range(256)):
    text.extend(f"phas.b11 {offset} {count*4} 0 0 0 0 {flag}\n".encode())
    binary.extend(struct.pack("<II", offset//8, (0xfa4c0800 if flag else 0xfa440800) + count))
if convert("asm", text) != binary or convert("dis", binary) != text:
    raise ValueError("PHAS vector mismatch")
for invalid in (b"phas 1 0 0 0 0 0 0", b"phas 0 1024 0 0 0 0 0",
                b"phas 0 0 3 0 0 0 0", b"phas 8 0 0 0 0 1 0",
                b"phas 4294967296 0 0 0 0 0 0", b"phas 0 0 0 0 0 0 0 junk"):
    convert("asm", invalid, False)
for invalid in (bytes(7), bytes(8), struct.pack("<II",0,0xfa440900),
                struct.pack("<II",1,0xfa440700), struct.pack("<II",0,0xfa440300)):
    convert("dis", invalid, False)
if len(sys.argv) == 3:
    elf = Path(sys.argv[2]).read_bytes()
    if hashlib.sha256(elf).hexdigest() != "e1ec4288c01520aca8d590339220b5b33f8f1f4ddd57b517dd35e52a192e6c78":
        raise ValueError("unexpected input")
    for pos in (0x21180, 0x21200, 0x21298):
        if convert("dis", elf[pos:pos+8]) != b"phas 0 0 0 0 0 1 0\n":
            raise ValueError(hex(pos))
