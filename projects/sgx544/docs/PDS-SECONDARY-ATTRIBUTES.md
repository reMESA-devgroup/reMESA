# P5200 secondary-attribute data preparation

The host helper and tests named below are from the research archive and
are not included in this documentation update.

## Where this came from

Source: local authorized ELF32 i386
`libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
The existing Ghidra project was inspected with `-readOnly -noanalysis`; default
space is ELF VA plus `0x10000`. Decompiled bodies and instruction listings were
temporary and are not included in the open source tree.

Direct call sites in `FUN_0006bea0` pass selector `EDX=1` at Ghidra `0x6c8fe`
and `EDX=2` at `0x6c576` to `FUN_00068fe0` (ELF VA `0x58fe0`). Its body selects
`context+0x4bc` and state `+0x120` for `1`; all other values take the
`context+0x4b8` / state `+0x1bc` branch. In this caller the observed `2` is the
fragment branch. `FUN_000686a0`, called at `0x6c5a9`, reads the same
`context+0x4b8` stage object. These are static call-path facts, not proof that
the corresponding programs execute on the GPU.

`FUN_00068fe0` checks compiled-object flag bits `0x04` and `0x20`, allocates
8-byte descriptors on demand, then builds indexed dwords in a temporary
mapping list. The source table base is stage-object dword `[0x69]`; its eight
boundary dwords are `[0x6b..0x72]`, and `[0x73]` is a separate high-water
count. Each record has a `0x14`-byte stride. The current evidence establishes
these uses:

| Record range | Observed operation | Evidence limit |
|---|---|---|
| `[0, boundary[0x6b])` | Dword at record `+0` selects a source word; 16-bit record field `+8` selects a destination slot | Source and store are confirmed; field meanings unknown |
| `[boundary[0x6b], boundary[0x6c])` | Calls `FUN_0003eff0` on a float word selected through state `+0x6c`; record `+4` supplies a right shift, `+8` destination slot and `+0xa` destination shift; inserts 16 result bits | Formula and offsets confirmed; semantic field names unknown |
| `[boundary[0x6c], boundary[0x6d])` | Same table/shift pattern, using `FUN_0003f0e0` and the low 10 converted bits | Formula and offsets confirmed; semantic field names unknown |
| `[boundary[0x6d], boundary[0x6e])` | Copies record dword `+0` to the destination slot at `+8` | Raw copy only |
| `[boundary[0x6e], boundary[0x6f])` | Uses record dword `+0` to select a pointer path; helper `FUN_00025a70` returns length `0x18` and pointer `param_1+0x70c` when called with zero mode; later adds stage field `+0x78` | Pointer traversal is observed; object and address meanings remain unresolved |
| `[boundary[0x6f], boundary[0x70])` | Writes a word loaded from a state object at `+0x128+8` | Role unknown |
| `[boundary[0x70], boundary[0x71])` | Writes the adjacent word at `+0x128+8+4` | Role unknown |
| `[boundary[0x71], boundary[0x72])` | Writes literal `0x800008` | Meaning unknown |

The stage object's `[0x73]` is used as a high-water count, taking the maximum
of that value and the generated mapping count. `FUN_00068fe0` then copies the
mapping words into a reserved buffer and calls `FUN_0006ea10` to emit its
auxiliary words. Context fields `+0x14f4/+0x14f8` receive the mapped GPU base
and inner offset, respectively, in the observed path; this still does not
identify the exact TA/CCB word that consumes the program.

## Reproduced value transforms

`FUN_0003eff0` (Ghidra `0x3eff0`, ELF VA `0x2eff0`) converts a float word into
a low 16-bit field using the sign mask at Ghidra `0xa1e00` (`0x80000000`) and
threshold at `0x9eef0` (`0x47ffe000`). The instruction sequence at Ghidra
`0x3efff..0x3f033` uses `UCOMISS`; its unordered path reaches the saturating
word `0x7fff` for either-sign NaNs. The source expression rounds upward when
bit 12 is set.
`FUN_0003f0e0` (Ghidra `0x3f0e0`, ELF VA `0x2f0e0`) emits a low 10-bit value
with observed cutoff `0x3b008087` and separate large-exponent and sign
branches. The latter's positive test values map `0.5→128`, `1.0→255`,
`2.0→510`; negative `1.0` maps to low ten bits `0x301`. These are exact
observations of helper outputs; interpretation as a particular vertex format
or public numeric type is not assigned.

`src/pds_secondary.c` reproduces both helpers from their bit operations.
`sgx544_pds_secondary_insert_field()` reproduces the record-driven insertion
pattern for widths 16 and 10, preserving bits outside the inserted range.
The API uses raw float words and shift fields; it does not parse the full
per-stage table or resolve its external pointer sources.

## Validation and remaining unknowns

`tests/host/test_pds_secondary.c` covers signed/unsigned transform vectors,
subnormal and saturation boundaries, neighbor-bit preservation, and invalid
shift combinations. At this checkpoint, all ten CTest cases passed in Release
and under UBSan.

The tests check host formulas against hand-derived values. No captured output
from the proprietary driver, GPU submission, PDS instruction semantics or
physical rendering validates these words. Still unresolved are the complete
0x14-byte table contract, legal boundary combinations, the `+0x6e` pointer
path, how the mapping list is consumed by PDS/USE, and the exact TA/CCB fields
that reference the generated buffers.
