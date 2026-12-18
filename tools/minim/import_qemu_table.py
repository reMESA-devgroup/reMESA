#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later
"""Derive the private descriptor cache from a pinned, public QEMU header."""
import argparse
import hashlib
import json
import re
from pathlib import Path

COMMIT = "0a2402860228198ae2729048f1de05aeedb7d642"
DIGEST = "91485eeef70f8c9c7749ccba348d102376595492833b467fab2d9b16e6db8c52"
FIELDS = "prefix core_mask se_msb se_bits se_bit core_val enc_core ext_mask ext_val enc_ext copy_bits copy_src copy_dst".split()
OUTPUT = Path(__file__).with_name("data") / "minim-table-qemu-meta-v1.3.1.json"


def derive(data):
    if hashlib.sha256(data).hexdigest() != DIGEST:
        raise ValueError("unexpected minim.h SHA-256; use the documented QEMU commit")
    raw = re.sub(r"/\*.*?\*/", "", data.decode("ascii"), flags=re.S)
    body, = re.findall(r"minim_table\[\]\s*=\s*\{(.*?)\n\};", raw, re.S)
    records = []
    for row in re.findall(r"\{([^{}]*)\}", body):
        parts = [int(word.strip(), 0) for word in row.split(",")]
        if len(parts) < len(FIELDS):
            raise ValueError("truncated descriptor")
        records.append(parts[:len(FIELDS)])
    if len(records) != 115 or records[-1] != [0xFFFF] + [0] * 12:
        raise ValueError(f"unexpected descriptor count: {len(records)}")
    return {"source": "img-meta/qemu target-meta/minim.h", "branch": "meta-v1.3.1",
            "commit": COMMIT, "source_sha256": DIGEST, "fields": FIELDS,
            "descriptors": records[:-1]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("minim_h", type=Path)
    args = parser.parse_args()
    try:
        table = derive(args.minim_h.read_bytes())
        with OUTPUT.open("x", encoding="utf-8") as out:
            json.dump(table, out, separators=(",", ":"))
            out.write("\n")
    except (OSError, ValueError) as exc:
        parser.exit(2, f"import_qemu_table: {exc}\n")
    print(f"{len(table['descriptors'])} descriptors imported")


if __name__ == "__main__":
    main()
