#!/usr/bin/env python3
"""Extract named C structure layouts from an ELF with llvm-dwarfdump."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path


TOP_DIE = re.compile(r"^0x[0-9a-fA-F]+:(\s+)(DW_TAG_[A-Za-z_]+)\s*$")
ATTRIBUTE = re.compile(r"^\s+DW_AT_([A-Za-z_]+)\s+\((.*)\)\s*$")
QUOTED = re.compile(r'"([^"]*)"')
INTEGER = re.compile(r"-?(?:0[xX][0-9a-fA-F]+|[0-9]+)")
OFFSET = re.compile(
    r"DW_OP_plus_uconst\s+(0[xX][0-9a-fA-F]+|[0-9]+)"
)


def _attribute_value(raw: str) -> str:
    quoted = QUOTED.search(raw)
    if quoted:
        return quoted.group(1)
    return raw.strip()


def _integer(raw: str) -> int | None:
    match = INTEGER.search(raw)
    return None if match is None else int(match.group(0), 0)


def _member_offset(raw: str) -> int | None:
    match = OFFSET.search(raw)
    if match:
        return int(match.group(1), 0)
    direct = re.fullmatch(r"\s*(0[xX][0-9a-fA-F]+|[0-9]+)\s*", raw)
    return None if direct is None else int(direct.group(1), 0)


def parse_dwarfdump(text: str) -> list[dict[str, object]]:
    """Parse structure DIEs and member attributes from selective LLVM output."""
    structures: list[dict[str, object]] = []
    structure: dict[str, object] | None = None
    member: dict[str, object] | None = None

    def finish_structure() -> None:
        nonlocal structure, member
        if (
            structure is not None
            and structure.get("name")
            and structure.get("byte_size") is not None
            and not structure.get("declaration", False)
        ):
            structure.pop("declaration", None)
            structures.append(structure)
        structure = None
        member = None

    for line in text.splitlines():
        die = TOP_DIE.match(line)
        if die:
            indent, tag = die.groups()
            if len(indent) == 1:
                finish_structure()
                if tag in ("DW_TAG_structure_type", "DW_TAG_class_type"):
                    structure = {"members": [], "declaration": False}
                continue
            if structure is not None and tag == "DW_TAG_member":
                member = {}
                members = structure["members"]
                assert isinstance(members, list)
                members.append(member)
            continue

        if structure is None:
            continue
        attribute = ATTRIBUTE.match(line)
        if attribute is None:
            continue
        name, raw = attribute.groups()
        if member is not None:
            if name == "name":
                member["name"] = _attribute_value(raw)
            elif name == "type":
                member["type"] = _attribute_value(raw)
            elif name == "data_member_location":
                member["offset"] = _member_offset(raw)
        elif name == "name":
            structure["name"] = _attribute_value(raw)
        elif name == "byte_size":
            structure["byte_size"] = _integer(raw)
        elif name == "declaration":
            structure["declaration"] = _integer(raw) == 1

    finish_structure()
    return structures


def unique_layouts(structures: list[dict[str, object]]) -> list[dict[str, object]]:
    """Collapse repeated compile-unit copies while retaining layout variants."""
    result: list[dict[str, object]] = []
    seen: set[str] = set()
    for structure in structures:
        key = json.dumps(structure, sort_keys=True, separators=(",", ":"))
        if key not in seen:
            seen.add(key)
            result.append(structure)
    return result


def parse_dwarf_enumerations(text: str) -> list[dict[str, object]]:
    """Parse named enumeration DIEs and their enumerator values."""
    enumerations: list[dict[str, object]] = []
    enumeration: dict[str, object] | None = None
    enumerator: dict[str, object] | None = None

    def finish_enumeration() -> None:
        nonlocal enumeration, enumerator
        if (
            enumeration is not None
            and enumeration.get("name")
            and enumeration.get("byte_size") is not None
        ):
            enumerations.append(enumeration)
        enumeration = None
        enumerator = None

    for line in text.splitlines():
        die = TOP_DIE.match(line)
        if die:
            indent, tag = die.groups()
            if len(indent) == 1:
                finish_enumeration()
                if tag == "DW_TAG_enumeration_type":
                    enumeration = {"enumerators": []}
                continue
            if enumeration is not None and tag == "DW_TAG_enumerator":
                enumerator = {}
                values = enumeration["enumerators"]
                assert isinstance(values, list)
                values.append(enumerator)
            continue

        if enumeration is None or enumerator is None:
            if enumeration is None:
                continue
            attribute = ATTRIBUTE.match(line)
            if attribute is None:
                continue
            name, raw = attribute.groups()
            if name == "name":
                enumeration["name"] = _attribute_value(raw)
            elif name == "byte_size":
                enumeration["byte_size"] = _integer(raw)
            continue

        attribute = ATTRIBUTE.match(line)
        if attribute is None:
            continue
        name, raw = attribute.groups()
        if name == "name":
            enumerator["name"] = _attribute_value(raw)
        elif name == "const_value":
            enumerator["value"] = _integer(raw)

    finish_enumeration()
    return enumerations


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def extract(
    elf: Path,
    type_names: list[str],
    enum_names: list[str],
    dwarfdump: str = "llvm-dwarfdump",
    expected_sha256: str | None = None,
) -> dict[str, object]:
    digest = sha256_file(elf)
    if expected_sha256 and digest.lower() != expected_sha256.lower():
        raise ValueError(
            f"SHA-256 mismatch: expected {expected_sha256.lower()}, got {digest}"
        )

    layouts: dict[str, list[dict[str, object]]] = {}
    enumerations: dict[str, list[dict[str, object]]] = {}
    for type_name, destination, parser in [
        *((name, layouts, parse_dwarfdump) for name in type_names),
        *((name, enumerations, parse_dwarf_enumerations) for name in enum_names),
    ]:
        command = [
            dwarfdump,
            f"--name={type_name}",
            "--show-children",
            str(elf),
        ]
        completed = subprocess.run(
            command, check=False, capture_output=True, text=True
        )
        if completed.returncode:
            detail = completed.stderr.strip() or completed.stdout.strip()
            raise RuntimeError(f"llvm-dwarfdump failed for {type_name}: {detail}")
        destination[type_name] = unique_layouts(parser(completed.stdout))
    return {
        "source": str(elf),
        "sha256": digest,
        "dwarfdump": dwarfdump,
        "structures": layouts,
        "enumerations": enumerations,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path, help="ELF file containing DWARF")
    parser.add_argument(
        "--type",
        action="append",
        dest="types",
        help="exact DW_AT_name of a structure DIE; may be repeated",
    )
    parser.add_argument(
        "--enum",
        action="append",
        default=[],
        dest="enums",
        help="exact DW_AT_name of an enumeration DIE; may be repeated",
    )
    parser.add_argument(
        "--llvm-dwarfdump",
        default=os.environ.get("LLVM_DWARFDUMP", "llvm-dwarfdump"),
        help="llvm-dwarfdump executable (default: LLVM_DWARFDUMP or PATH)",
    )
    parser.add_argument(
        "--expected-sha256",
        help="fail unless the whole ELF has this SHA-256 digest",
    )
    args = parser.parse_args(argv)

    try:
        result = extract(
            args.elf,
            args.types or [],
            args.enums,
            args.llvm_dwarfdump,
            args.expected_sha256,
        )
    except (OSError, RuntimeError, ValueError) as error:
        print(f"sgx544_dwarf_layouts: {error}", file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
