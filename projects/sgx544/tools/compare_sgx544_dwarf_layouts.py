#!/usr/bin/env python3
"""Compare structure and enum layouts emitted by sgx544_dwarf_layouts.py."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any


def compare_maps(left: dict[str, Any], right: dict[str, Any]) -> dict[str, Any]:
    result: dict[str, Any] = {
        "left_source": left.get("source"),
        "right_source": right.get("source"),
    }
    all_match = True
    for category in ("structures", "enumerations"):
        left_items = left.get(category, {})
        right_items = right.get(category, {})
        comparisons: dict[str, str] = {}
        for name in sorted(set(left_items) | set(right_items)):
            if name not in left_items:
                status = "missing-left"
            elif name not in right_items:
                status = "missing-right"
            elif left_items[name] == right_items[name]:
                status = "match"
            else:
                status = "different"
            comparisons[name] = status
            all_match &= status == "match"
        result[category] = comparisons
    result["all_match"] = all_match
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left", type=Path, help="first extractor JSON file")
    parser.add_argument("right", type=Path, help="second extractor JSON file")
    parser.add_argument(
        "--require-match",
        action="store_true",
        help="exit nonzero if any requested item is missing or different",
    )
    args = parser.parse_args(argv)

    try:
        left = json.loads(args.left.read_text())
        right = json.loads(args.right.read_text())
        result = compare_maps(left, right)
    except (OSError, json.JSONDecodeError, TypeError) as error:
        print(f"compare_sgx544_dwarf_layouts: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, indent=2, sort_keys=True))
    if args.require_match and not result["all_match"]:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
