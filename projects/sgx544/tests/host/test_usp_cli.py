#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import pathlib
import struct
import subprocess
import sys
import tempfile


def make_packet(next_tag: int) -> bytes:
    body = struct.pack("<I", 1) + bytes(124)
    if next_tag == 2:
        body += struct.pack("<I", 2)
        body += struct.pack("<H", 1) + bytes(18 + 2 + 8)
        body += struct.pack("<I", 8)
    else:
        body += struct.pack("<I", next_tag)
    return struct.pack("<III", 0x55535020, 0x25, len(body)) + body


def run(binary: str, packet: bytes) -> subprocess.CompletedProcess[str]:
    with tempfile.TemporaryDirectory(prefix="sgx544-usp-cli-") as tmp:
        path = pathlib.Path(tmp) / "sample.usp"
        path.write_bytes(packet)
        return subprocess.run(
            [binary, "usp", str(path)],
            capture_output=True,
            text=True,
            check=False,
        )


def main() -> None:
    binary = sys.argv[1]
    complete = run(binary, make_packet(8))
    assert complete.returncode == 0, complete.stderr
    assert "version=0x00000025" in complete.stdout
    assert "raw-word-array-count=0" in complete.stdout
    assert "parse=container framing parsed" in complete.stdout
    assert "record-count=2" in complete.stdout

    partial = run(binary, make_packet(2))
    assert partial.returncode == 0, partial.stderr
    assert "tag-2 count=1" in partial.stdout
    assert "tag 2..7 payloads are framing-only" in partial.stdout

    bad = run(binary, b"short")
    assert bad.returncode == 2
    assert "truncated input" in bad.stderr


if __name__ == "__main__":
    main()
