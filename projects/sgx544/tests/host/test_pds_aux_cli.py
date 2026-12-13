#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import pathlib
import struct
import subprocess
import sys
import tempfile


def main():
    tool = sys.argv[1]
    words = [0] * 16
    words[2] = 1
    words[3] = 0x11
    words[4] = 0x22
    words[9] = 1
    words[13] = 0x33
    words[14] = 0x44
    words[15] = 0x55

    with tempfile.TemporaryDirectory(prefix="sgx544-pds-cli-") as directory:
        descriptor = pathlib.Path(directory) / "descriptor.bin"
        descriptor.write_bytes(struct.pack("<16I", *words))
        result = subprocess.run([tool, "pds-aux", str(descriptor)],
                                check=True, capture_output=True, text=True)

    expected = [
        "data-span-dwords=6 code-offset=0x20 total-bytes=0x2c",
        "data-write offset=0x0000 word=0x00000011",
        "data-write offset=0x0004 word=0x00000022",
        "data-write offset=0x0010 word=0x00000033",
        "data-write offset=0x0014 word=0x00000044",
        "data-write offset=0x0008 word=0x00000055",
        "code[0] offset=0x0020 word=0x07018113 pattern=0x7018113 slot=0",
        "code[1] offset=0x0024 word=0x070421a5 pattern=0x7000105 slot-a=2 slot-b=4",
        "code[2] offset=0x0028 word=0xaf000000 pattern=terminator-literal",
    ]
    for line in expected:
        assert line in result.stdout, (line, result.stdout)

    with tempfile.TemporaryDirectory(prefix="sgx544-pds-cli-short-") as directory:
        short = pathlib.Path(directory) / "short.bin"
        short.write_bytes(b"\0" * 60)
        failed = subprocess.run([tool, "pds-aux", str(short)],
                                capture_output=True, text=True)
        assert failed.returncode == 2
        assert "truncated" in failed.stderr


if __name__ == "__main__":
    main()
