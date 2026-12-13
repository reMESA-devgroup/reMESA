#!/usr/bin/env python3
"""Preprocess and evaluate the pinned public SGX544 BPI-M3 heap config."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


PINNED_COMMIT = "aca2e4b264643363187950adb8954cd0587aa2b7"
SOURCE_HASHES = {
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/config_kernel.h":
        "633e7eb2e074fffb2b6c39fff50a275e21aad00c2f4e0caa00c806901696c792",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/Makefile":
        "45bedbee3eb31a0fb3a2fd8b78a241583cca56f12a32d30ee9053bb2e7099d42",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/devices/sgx/sgxconfig.h":
        "9b9c8b1765a2cb337946276e8385aed958f5c870a05708f5e9c2788a36772503",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/hwdefs/sgxfeaturedefs.h":
        "0f3e2d7170c81a882b371023159b5a6112232431c43c2113b031b4bf7b9ba7e4",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/hwdefs/sgxerrata.h":
        "b6b7a7e53708f9b9516d3b53a317c27bea9aa9b2302c853b1d1d944ac3554e4d",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/devices/sgx/sgxinit.c":
        "27d53e714b1b5eaa7887fc9677976246d6f0ef7c03cb75f70e8b54972f445f2b",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/include/device.h":
        "8a1df0ef767eb57d8808c4ac162095d0fe7ed83018c4ba408467b85093c70470",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/include4/services.h":
        "d595145e40d6c613ef05940fc1a86e3d7b2faa984a5a79fd8b9ccc47b3aad780",
    "linux-sunxi/drivers/gpu/pvr/eurasia_km/include4/sgxapi_km.h":
        "6b7c444bd2a3e800a8ab4c9e5586589d3f3e940a104701c9eb618cc0dcba4ccd",
}
P5200_HEAP_VALUES = {
    "General": ("SGX_GENERAL_HEAP_BASE", "SGX_GENERAL_HEAP_SIZE",
                (0x10000000, 0xb4fff000)),
    "VPB Tiled": ("SGX_VPB_TILED_HEAP_BASE", "SGX_VPB_TILED_HEAP_SIZE",
                  (0xc5000000, 0x0cfff000)),
    "TA Data": ("SGX_TADATA_HEAP_BASE", "SGX_TADATA_HEAP_SIZE",
                (0xe2000000, 0x0cfff000)),
    "Kernel Code": ("SGX_KERNEL_CODE_HEAP_BASE", "SGX_KERNEL_CODE_HEAP_SIZE",
                    (0xf2000000, 0x0007f000)),
    "KernelData": ("SGX_KERNEL_DATA_HEAP_BASE", "SGX_KERNEL_DATA_HEAP_SIZE",
                   (0xf4000000, 0x04fff000)),
    "PixelShaderUSSE": ("SGX_PIXELSHADER_HEAP_BASE", "SGX_PIXELSHADER_HEAP_SIZE",
                        (0xf9000000, 0x04fff000)),
    "VertexShaderUSSE": ("SGX_VERTEXSHADER_HEAP_BASE", "SGX_VERTEXSHADER_HEAP_SIZE",
                         (0xfe000000, 0x01fff000)),
    "PDSPixelCodeData": ("SGX_PDSPIXEL_CODEDATA_HEAP_BASE",
                         "SGX_PDSPIXEL_CODEDATA_HEAP_SIZE",
                         (0xf0000000, 0x01fff000)),
    "PDSVertexCodeData": ("SGX_PDSVERTEX_CODEDATA_HEAP_BASE",
                          "SGX_PDSVERTEX_CODEDATA_HEAP_SIZE",
                          (0xf2400000, 0x01bff000)),
    "CacheCoherent": ("SGX_SYNCINFO_HEAP_BASE", "SGX_SYNCINFO_HEAP_SIZE",
                      (0xef000000, 0x00fff000)),
    "Shared 3DParameters": ("SGX_SHARED_3DPARAMETERS_HEAP_BASE",
                            "SGX_SHARED_3DPARAMETERS_HEAP_SIZE",
                            (0xd2000000, 0)),
    "Percontext 3DParameters": ("SGX_PERCONTEXT_3DPARAMETERS_HEAP_BASE",
                                "SGX_PERCONTEXT_3DPARAMETERS_HEAP_SIZE",
                                (0xd2000000, 0x0ffff000)),
}
PROBE_SOURCE = Path(__file__).with_name("sgx544_heap_config_probe.c")


def run(command: list[str], cwd: Path) -> str:
    result = subprocess.run(command, cwd=cwd, check=True, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return result.stdout


def verify_sources(root: Path) -> dict[str, str]:
    hashes: dict[str, str] = {}
    for relpath, expected in SOURCE_HASHES.items():
        source = root / relpath
        digest = hashlib.sha256(source.read_bytes()).hexdigest()
        if digest != expected:
            raise ValueError(f"source hash mismatch for {relpath}: {digest}")
        hashes[relpath] = digest
    git_dir = root / ".git"
    if git_dir.exists():
        commit = run(["git", "rev-parse", "HEAD"], root).strip()
        if commit != PINNED_COMMIT:
            raise ValueError(f"source commit mismatch: {commit}")
    return hashes


def parse_probe(stdout: str) -> dict[str, int]:
    values: dict[str, int] = {}
    for line in stdout.splitlines():
        name, separator, value = line.partition("=")
        if not separator or not name or not value:
            raise ValueError(f"invalid probe output line: {line!r}")
        if name in values:
            raise ValueError(f"duplicate probe output key: {name}")
        values[name] = int(value, 0)
    return values


def compile_and_probe(root: Path, compiler: list[str]) -> dict[str, int]:
    pvr = root / "linux-sunxi/drivers/gpu/pvr/eurasia_km"
    include_dirs = [
        pvr / "services4/srvkm/devices/sgx",
        pvr / "services4/srvkm/hwdefs",
        pvr / "services4/srvkm/include",
        pvr / "services4/include",
        pvr / "include4",
        pvr / "services4/system/sunxi",
    ]
    with tempfile.TemporaryDirectory(prefix="sgx544-heap-probe-") as temp_dir:
        executable = Path(temp_dir) / "heap-probe"
        command = compiler + [
            "-x", "c", "-include", str(pvr / "config_kernel.h"),
            "-D__linux__", "-DLINUX", "-DSGX544", "-DSUPPORT_SGX544",
            "-DSGX_CORE_REV=115", "-DSGXCORE=544",
        ]
        for include_dir in include_dirs:
            command += ["-I", str(include_dir)]
        command += [str(PROBE_SOURCE), "-o", str(executable)]
        run(command, root)
        output = run([str(executable)], root)
    return parse_probe(output)


def make_report(root: Path, hashes: dict[str, str],
                values: dict[str, int]) -> dict[str, object]:
    names = {
        name: (base_key, size_key)
        for name, (base_key, size_key, _) in P5200_HEAP_VALUES.items()
    }
    heaps = []
    for name, (base_key, size_key) in names.items():
        expected = P5200_HEAP_VALUES[name][2]
        if base_key not in values or size_key not in values:
            heaps.append({
                "name": name,
                "configured": False,
                "matches_p5200_kernel_table": None,
                "expected_p5200_base": f"0x{expected[0]:08x}",
                "expected_p5200_size": f"0x{expected[1]:08x}",
            })
            continue
        base = values[base_key]
        size = values[size_key]
        heaps.append({
            "name": name,
            "configured": True,
            "base": f"0x{base:08x}",
            "size": f"0x{size:08x}",
            "matches_p5200_kernel_table": (base, size) == expected,
            "expected_p5200_base": f"0x{expected[0]:08x}",
            "expected_p5200_size": f"0x{expected[1]:08x}",
        })
    return {
        "source_repository": "embed-3d/BPI-M3-PVR-SGX",
        "source_commit": PINNED_COMMIT,
        "source_root": str(root),
        "source_hashes": hashes,
        "selected_configuration": {
            "sgx_core_revision": values["SGX_CORE_REV"],
            "address_space_bits": values["SGX_FEATURE_ADDRESS_SPACE_SIZE"],
            "mp_core_count": values["SGX_FEATURE_MP_CORE_COUNT"],
            "usse_code_segment_range_bits": values["SGX_USE_CODE_SEGMENT_RANGE_BITS"],
            "sgx_feature_mp": bool(values["SGX_FEATURE_MP"]),
            "address_space_extension": bool(values["SGX_FEATURE_ADDRESS_SPACE_EXTENSION"]),
            "fix_hw_brn_31620": bool(values["FIX_HW_BRN_31620"]),
            "support_percontext_pb": bool(values["SUPPORT_PERCONTEXT_PB"]),
            "support_memory_tiling": bool(values["SUPPORT_MEMORY_TILING"]),
        },
        "pds_and_usse_heaps": heaps,
        "probe_values": {key: f"0x{value:08x}" for key, value in values.items()},
        "limitations": [
            "This evaluates the pinned BPI-M3/Sunxi compile-time configuration only.",
            "It does not validate Samsung P5200 runtime mappings or physical memory.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repository", type=Path,
                        help="root of the pinned BPI-M3-PVR-SGX checkout")
    parser.add_argument("--compiler", default=os.environ.get("CC", "cc"),
                        help="C compiler command (default: CC or cc)")
    args = parser.parse_args()
    root = args.repository.resolve()
    try:
        hashes = verify_sources(root)
        values = compile_and_probe(root, shlex.split(args.compiler))
        report = make_report(root, hashes, values)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
