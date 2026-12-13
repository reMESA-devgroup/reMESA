#!/usr/bin/env python3
"""Extract PDS-related register constants from a public SGX544 defs header."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path


PINNED_SHA256 = "d1cde7cc4394b08fee3b982e291bf49d222c9a3e88fc79c258af4ef7afe81687"
DEFINE = re.compile(
    r"^\s*#define\s+([A-Za-z_][A-Za-z0-9_]*)\s+"
    r"(0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*\s*$"
)
FIELD_SUFFIXES = ("_MASK", "_SHIFT", "_SIGNED")
BASE_REGISTERS = (
    "EUR_CR_CLKGATECTL",
    "EUR_CR_CLKGATESTATUS",
    "EUR_CR_CLKGATECTLOVR",
    "EUR_CR_SOFT_RESET",
)


def parse_defines(text: str) -> dict[str, tuple[int, int]]:
    values: dict[str, tuple[int, int]] = {}
    for line_number, line in enumerate(text.splitlines(), 1):
        match = DEFINE.match(line)
        if match:
            name, literal = match.groups()
            values[name] = (int(literal, 0), line_number)
    return values


def extract(text: str) -> dict[str, object]:
    defines = parse_defines(text)
    register_names = {
        name
        for name in defines
        if name.startswith("EUR_CR_PDS_") and not name.endswith(FIELD_SUFFIXES)
    }
    register_names.update(
        name
        for name in BASE_REGISTERS
        if name in defines
        and any(candidate.startswith(name + "_") and "PDS_" in candidate
                for candidate in defines)
    )

    registers: list[dict[str, object]] = []
    for register_name in sorted(register_names, key=lambda name: defines[name][1]):
        offset, register_line = defines[register_name]
        field_bases: set[str] = set()
        prefix = register_name + "_"
        for macro_name in defines:
            if not macro_name.startswith(prefix) or "PDS_" not in macro_name:
                continue
            for suffix in FIELD_SUFFIXES:
                if macro_name.endswith(suffix):
                    field_bases.add(macro_name[: -len(suffix)])
                    break

        fields: list[dict[str, object]] = []
        for base in sorted(field_bases, key=lambda name: defines.get(name + "_MASK", (0, 0))[1]):
            mask_entry = defines.get(base + "_MASK")
            shift_entry = defines.get(base + "_SHIFT")
            signed_entry = defines.get(base + "_SIGNED")
            if mask_entry is None or shift_entry is None:
                raise ValueError(f"{base}: expected both MASK and SHIFT macros")
            mask, mask_line = mask_entry
            shift, shift_line = shift_entry
            if mask == 0 or shift >= 32 or (mask >> shift) == 0 or (mask & ((1 << shift) - 1)):
                raise ValueError(f"{base}: invalid mask/shift pair")
            normalized = mask >> shift
            if normalized & (normalized + 1):
                raise ValueError(f"{base}: mask is not a contiguous field")
            fields.append(
                {
                    "name": base[len(prefix):],
                    "mask": f"0x{mask:08x}",
                    "lsb": shift,
                    "width": normalized.bit_length(),
                    "signed": None if signed_entry is None else bool(signed_entry[0]),
                    "source_lines": {"mask": mask_line, "shift": shift_line},
                }
            )

        registers.append(
            {
                "name": register_name,
                "offset": f"0x{offset:04x}",
                "source_line": register_line,
                "fields": fields,
            }
        )
    return {"registers": registers}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("header", type=Path, help="path to sgx544defs.h")
    parser.add_argument(
        "--allow-unpinned", action="store_true",
        help="analyze a different header hash (it will be reported in the output)",
    )
    args = parser.parse_args(argv)
    raw = args.header.read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest != PINNED_SHA256 and not args.allow_unpinned:
        parser.error(
            f"header SHA-256 {digest} differs from pinned SGX544 source; "
            "pass --allow-unpinned to inspect another header"
        )
    try:
        result = extract(raw.decode("utf-8"))
    except (UnicodeDecodeError, ValueError) as error:
        print(f"pds_register_extract: {error}", file=sys.stderr)
        return 1
    result["source"] = str(args.header)
    result["sha256"] = digest
    result["pinned_source_match"] = digest == PINNED_SHA256
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
