# Public SGX544 PDS register candidates

This note records PDS-related names and bit positions from one public
SGX544-specific header. They describe that public integration's register map;
they do not establish values or a safe programming sequence for the P5200.

## Provenance

- Source: `sgx544defs.h` in BPI-M3-PVR-SGX, pinned commit
  `aca2e4b264643363187950adb8954cd0587aa2b7`.
- Path: `linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/hwdefs/sgx544defs.h`.
- SHA-256: `d1cde7cc4394b08fee3b982e291bf49d222c9a3e88fc79c258af4ef7afe81687`.
- The header declares dual MIT/GPLv2 licensing. This project records the
  register labels, offsets, masks, and shifts as evidence; it does not include
  the upstream header or copy its implementation code.
- Source path within that pinned tree:
  `linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/srvkm/hwdefs/sgx544defs.h`.

The same commit's `eurasia_km/Makefile` selects `SGX544`, `SGX_CORE_REV=115`
and `SGXCORE=544` for `CONFIG_PVR_SGXCORE_544`. Its `config_kernel.h` sets
`SGX_FEATURE_MP` and `SGX_FEATURE_MP_CORE_COUNT 1`. These settings identify the
public Sunxi build configuration; they do not identify the P5200 configuration.

The entries are represented separately from `sgx544_registers()`, which
contains static observations from the P5200 binary. Code labels them
`SGX544_EVIDENCE_PUBLIC_REFERENCE`.

## Register and field observations

| Register | Offset | Field | LSB | Width | Mask | Header evidence |
|---|---:|---|---:|---:|---:|---|
| `EUR_CR_CLKGATECTL` | `0x0000` | `PDS_CLKG` | 14 | 2 | `0x0000c000` | `EUR_CR_CLKGATECTL_PDS_CLKG_*` |
| `EUR_CR_CLKGATESTATUS` | `0x0008` | `PDS_CLKS` | 7 | 1 | `0x00000080` | `EUR_CR_CLKGATESTATUS_PDS_CLKS_*` |
| `EUR_CR_CLKGATECTLOVR` | `0x000c` | `PDS_CLKO` | 14 | 2 | `0x0000c000` | `EUR_CR_CLKGATECTLOVR_PDS_CLKO_*` |
| `EUR_CR_SOFT_RESET` | `0x0080` | `PDS_RESET` | 8 | 1 | `0x00000100` | Already listed in the public candidate bitfield table |
| `EUR_CR_PDS_INV0` | `0x0ad0` | `DSC` | 0 | 1 | `0x00000001` | `EUR_CR_PDS_INV0_DSC_*` |
| `EUR_CR_PDS_INV1` | `0x0ad4` | `DSC` | 0 | 1 | `0x00000001` | `EUR_CR_PDS_INV1_DSC_*` |
| `EUR_CR_PDS_INV3` | `0x0adc` | `DSC` | 0 | 1 | `0x00000001` | `EUR_CR_PDS_INV3_DSC_*` |
| `EUR_CR_PDS_INV_CSC` | `0x0ae0` | `KICK` | 0 | 1 | `0x00000001` | `EUR_CR_PDS_INV_CSC_KICK_*` |

The public register names and exact numeric fields are **confirmed in that
header**. Their hardware behavior, access direction, reset values, legal clock
gate encodings, invalidation effects, required ordering, and relation to
P5200's mapped addresses are **unknown**. In particular, the token names
`DSC`, `CSC`, and `KICK` are retained verbatim; this note does not expand or
interpret them.

## What the public reset path establishes

The public Sunxi configuration above selects the `SGX_FEATURE_MP` branch of
`SGXReset()` in `sgxreset.c`. That branch writes `EUR_CR_MASTER_SOFT_RESET`,
waits, initializes the master BIF and (when configured) system-cache control,
clears the master reset register, waits again, then calls `SGXInitClocks()`.
`SGXInitClocks()` writes `EUR_CR_CLKGATECTL` and, when defined,
`EUR_CR_CLKGATECTL2` using values held in `psDevInfo`. `sgxinit.c` shows those
values copied from `psInitInfo`; it does not supply their literal values in
this source path.

The helper `SGXResetSoftReset()` that ORs `EUR_CR_SOFT_RESET_PDS_RESET_MASK`
into a block-reset value is inside `#if !defined(SGX_FEATURE_MP)`. It is not
the reset helper selected by the public Sunxi configuration. Therefore this
source does **not** establish that the PDS-specific soft-reset bit is used by
that MP build. Nor does the MP sequence prove which internal PDS state is
reset by the master/core reset operation.

This is static control-flow evidence from a public DDK source tree. It is not a
P5200 initialization recipe, and it does not reveal the PDS clock-gate value:
the clock word arrives through `psInitInfo`. No writes to hardware were made.

A source-identifier scan across this pinned tree's PVR `.c` files found no
references to `EUR_CR_PDS_INV0/1/3`, `EUR_CR_PDS_INV_CSC`, `PDS_CLKG`,
`PDS_CLKS`, or `PDS_CLKO`. The only C-file hit among those PDS-related register
identifiers was the `PDS_RESET` mask at `sgxreset.c:309-310`, inside the
non-MP helper described above. This is a bounded text search; raw-offset writes
or generated code would not necessarily contain those identifiers.

## Confidence and validation

- **High confidence:** the pinned SGX544 header contains the register offsets
  and masks/shifts shown above. Each width in the table is derived from the
  declared mask and shift; for example,
  `(0x0000c000 >> 14) == 3`, giving a two-bit field.
- **Low confidence / unknown:** whether each field has the same offset or
  behavior on P5200, the literal PDS clock-gate value, and what sequence makes
  PDS usable. The public MP reset code writes the clock-gate register from an
  opaque initialization value; it does not show the PDS subfield value. The
  identifier scan found no source-level PDS invalidation use in this tree.
- **Validation performed:** the source was pinned by commit and SHA-256, the
  macros and preprocessor branches were inspected in the SGX544-specific
  header, target configuration, and reset sources; host checks confirm the
  candidate table returns the recorded offsets and field ranges.
- To repeat the header scan, run
  `python3 tools/pds_register_extract.py /path/to/sgx544defs.h`. The extractor
  checks the pinned SHA-256 by default, reports source line numbers, and rejects
  masks that are not contiguous. Use `--allow-unpinned` only when deliberately
  examining a different header revision.
- **Not validated:** no register read/write was performed on hardware, and
  host tests do not validate clocking, reset, invalidation, PDS execution, or
  rendering.

See [the combined register map](SGX544-REGISTER-MAP.md) and the provenance
entry `sgx544-public-pds-register-candidates` in
`EVIDENCE-MANIFEST.json`.
