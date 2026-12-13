#!/usr/bin/env python3
"""Host tests for the SGX544 PDS register macro extractor."""

import importlib.util
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
MODULE_PATH = ROOT / "tools" / "pds_register_extract.py"
SPEC = importlib.util.spec_from_file_location("pds_register_extract", MODULE_PATH)
assert SPEC is not None and SPEC.loader is not None
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def main() -> None:
    fixture = """\
#define EUR_CR_CLKGATECTL 0x0000
#define EUR_CR_CLKGATECTL_PDS_CLKG_MASK 0x0000c000U
#define EUR_CR_CLKGATECTL_PDS_CLKG_SHIFT 14
#define EUR_CR_CLKGATECTL_PDS_CLKG_SIGNED 0
#define EUR_CR_PDS_INV0 0x0ad0
#define EUR_CR_PDS_INV0_DSC_MASK 0x00000001U
#define EUR_CR_PDS_INV0_DSC_SHIFT 0
#define EUR_CR_PDS_INV0_DSC_SIGNED 0
#define EUR_CR_UNRELATED 0x1234
#define EUR_CR_UNRELATED_FIELD_MASK 0x00000003U
#define EUR_CR_BAD_PDS_MASK 0x00000005U
#define EUR_CR_BAD_PDS_SHIFT 0
"""
    result = MODULE.extract(fixture)
    registers = result["registers"]
    assert [(r["name"], r["offset"]) for r in registers] == [
        ("EUR_CR_CLKGATECTL", "0x0000"),
        ("EUR_CR_PDS_INV0", "0x0ad0"),
    ]
    assert registers[0]["fields"] == [
        {
            "name": "PDS_CLKG",
            "mask": "0x0000c000",
            "lsb": 14,
            "width": 2,
            "signed": False,
            "source_lines": {"mask": 2, "shift": 3},
        }
    ]
    assert registers[1]["fields"][0]["name"] == "DSC"
    assert registers[1]["fields"][0]["width"] == 1
    try:
        MODULE.extract(fixture + "#define EUR_CR_PDS_INV1_BAD_MASK 0x00000005U\n"
                       "#define EUR_CR_PDS_INV1_BAD_SHIFT 0\n"
                       "#define EUR_CR_PDS_INV1 0x0ad4\n")
    except ValueError as error:
        assert "contiguous" in str(error)
    else:
        raise AssertionError("non-contiguous PDS field mask was accepted")
    print("PDS register extractor: PASS")


if __name__ == "__main__":
    main()
