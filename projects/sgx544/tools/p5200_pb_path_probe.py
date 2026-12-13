#!/usr/bin/env python3
"""Verify the P5200 PB helper call edges in the hash-pinned libsrv_um ELF."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys


EXPECTED_SHA256 = "ccafe90d1be3b8d8b20bfdd1c2baeeace51cd4c1d4e8ae4e07e78af8590a7053"
LINE_RE = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:(?:[0-9a-fA-F]{2})\s+)+(.*?)\s*$"
)
CALL_RE = re.compile(r"\bcalll?\s+0x([0-9a-fA-F]+)\b")


def disassemble(binary: Path, tool: str) -> tuple[str, dict[int, str]]:
    completed = subprocess.run(
        [tool, "-d", "--triple=i386-linux-gnu", "-j", ".text", str(binary)],
        check=True,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    instructions: dict[int, str] = {}
    for line in completed.stdout.splitlines():
        match = LINE_RE.match(line)
        if match:
            instructions[int(match.group(1), 16)] = " ".join(match.group(2).split())
    if not instructions:
        raise ValueError("llvm-objdump produced no .text instructions")
    return completed.stdout, instructions


def require(instructions: dict[int, str], address: int, pattern: str) -> str:
    assembly = instructions.get(address)
    if assembly is None or re.search(pattern, assembly, re.IGNORECASE) is None:
        raise ValueError(
            f"unexpected instruction at 0x{address:x}: {assembly!r}; "
            f"expected /{pattern}/"
        )
    return assembly


def direct_call_sites(disassembly: str, target: int) -> list[int]:
    sites: list[int] = []
    for line in disassembly.splitlines():
        match = LINE_RE.match(line)
        if not match:
            continue
        address = int(match.group(1), 16)
        assembly = match.group(2)
        call = CALL_RE.search(assembly)
        if call and int(call.group(1), 16) == target:
            sites.append(address)
    return sites


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("libsrv_um", type=Path,
                        help="P5200 libsrv_um.so.1.12.2701748 from an authorized image")
    parser.add_argument("--llvm-objdump", default="llvm-objdump",
                        help="LLVM objdump executable (default: llvm-objdump)")
    args = parser.parse_args()
    binary = args.libsrv_um.resolve()

    try:
        digest = hashlib.sha256(binary.read_bytes()).hexdigest()
        if digest != EXPECTED_SHA256:
            raise ValueError(f"unexpected libsrv_um SHA-256: {digest}")
        disassembly, instructions = disassemble(binary, args.llvm_objdump)

        call_setup = {
            0x13C3F: r"\bxorl\s+%eax,\s*%eax\b",
            0x13C41: r"\bmovl\s+0x48\(%esp\),\s*%ecx\b",
            0x13C45: r"\bmovl\s+0xc40\(%esp\),\s*%edi\b",
            0x13C4C: r"\bmovl\s+%ecx,\s*0x4\(%esp\)$",
            0x13C50: r"\bmovl\s+%eax,\s*0x8\(%esp\)$",
            0x13C54: r"\bmovl\s+%edi,\s*\(%esp\)$",
            0x13C57: r"\bcalll?\s+0x16200\b",
        }
        for address, pattern in call_setup.items():
            require(instructions, address, pattern)

        wrapper_checks = {
            0x16214: r"\bcmpl\s+\$0x0,\s*0x64\(%ecx\)",
            0x16218: r"\bje\s+0x16229\b",
            0x1621A: r"\bcmpl\s+\$0x0,\s*0x38\(%esp\)",
            0x1621F: r"\bje\s+0x16229\b",
            0x16221: r"\btestl\s+\$0x240,\s*\(%ecx\)",
            0x16227: r"\bje\s+0x16230\b",
            0x16234: r"\bcalll?\s+0x15b00\b",
        }
        for address, pattern in wrapper_checks.items():
            require(instructions, address, pattern)

        completion_checks = {
            0x14053: r"\bcalll?\s+0x162a0\b",
            0x15C7A: r"\borl\s+\$0x40,\s*\(%edi\)",
            0x162C5: r"\btestb\s+\$0x40,\s*%cl",
            0x162C8: r"\bje\s+0x162ef\b",
            0x162D0: r"\bandl\s+\$-0x61,\s*%ecx",
        }
        for address, pattern in completion_checks.items():
            require(instructions, address, pattern)

        references = {
            "HandlePBGrowShrink_0x16200": direct_call_sites(disassembly, 0x16200),
            "GrowPerContextPB_worker_0x15b00": direct_call_sites(disassembly, 0x15B00),
            "PBGrowShrinkComplete_0x162a0": direct_call_sites(disassembly, 0x162A0),
        }
        if references != {
            "HandlePBGrowShrink_0x16200": [0x13C57],
            "GrowPerContextPB_worker_0x15b00": [0x16234],
            "PBGrowShrinkComplete_0x162a0": [0x14053],
        }:
            raise ValueError(f"direct call-site census changed: {references}")

        report = {
            "artifact_sha256": digest,
            "call_setup": {
                "site": "0x13c57",
                "arg0_source": "[ESP+0xc40]",
                "arg1_source": "[ESP+0x48]",
                "arg2": 0,
            },
            "direct_call_sites": {
                name: [f"0x{site:x}" for site in sites]
                for name, sites in references.items()
            },
            "wrapper_gate": {
                "returns_if_context_plus_0x64_is_zero": True,
                "returns_if_arg2_is_zero": True,
                "calls_worker_only_when_flags_and_0x240_are_zero": True,
                "worker_call_site": "0x16234",
            },
            "completion_gate": {
                "call_site_after_successful_submit": "0x14053",
                "requires_flag_0x40": True,
                "flag_writer": "0x15c7a",
                "queue_flag_and_mask": "0xffffff9f",
            },
            "static_conclusion": (
                "the only direct SGXKickTA wrapper call has arg2=0 and returns "
                "before the worker; this does not rule out indirect callers "
                "or external state changes"
            ),
            "physical_validation": False,
        }
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        parser.error(str(error))

    json.dump(report, sys.stdout, indent=2, sort_keys=True)
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
