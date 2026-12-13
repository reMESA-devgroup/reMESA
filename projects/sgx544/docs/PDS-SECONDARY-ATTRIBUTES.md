# P5200 secondary-attribute data preparation

## Evidence boundary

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

## Vertex secondary-upload reference

A follow-up trace closes the producer-to-consumer link for one vertex-side
address field:

1. `FUN_00065770` obtains the finalized vertex object and, when its 16-bit
   field at `+0x1c` is nonzero, calls `FUN_000640e0` with output pointer
   `&stage+0x190` and selector `1`.
2. `FUN_000640e0` contains the diagnostic string
   `SetupUSESecondaryUploadTask: Out of USE memory!`. It selects the
   allocation handle at `context+0x2af0+0xfc`, allocates
   `u16(object+0x1c)*8 + 8` bytes (plus one
   extra 8-byte pair when object flag bit `0x100` is set), writes the observed
   raw header `{0, 0xfa440700}`, copies `u16(object+0x1c)*8` bytes from
   `object+0x20`, and stores the returned allocation descriptor through
   `&stage+0x190`. On the optional-tail path, it first writes
   `{0, 0xf8000140}` and then replaces the second dword with `0xf8040140`, so
   the final tail in memory is `{0, 0xf8040140}`. On the non-tail path it sets
   bit `0x40000` in the preceding word.
3. In `FUN_00068fe0`'s vertex branch, a non-null `stage+0x190` leads to reading
   the allocation's GPU address at descriptor `+8`. The code subtracts the
   base at `*(context+0x15c)+0xe4`, checks that the 8-byte-aligned offset
   falls within region indices `0..5`, and forms a raw word with the finalized
   object's 16-bit field at `+0x2a`:

   ```text
   delta        = task_gpu_address - vertex_heap_base
   count_groups = (u16(finalized_object + 0x2a) + 3) >> 2
   raw_word     = (count_groups << 24)
                | (0x0a + (delta >> 23))
                | (((delta & 0x7fffff) >> 3) << 4)
   ```

   The enclosing 16-dword descriptor passed to `FUN_0006ea10` is zeroed at
   ELF VA `0x58fef`. The vertex path then sets descriptor word 9 to `1`, word
   13 to `raw_word`, word 14 to `2`, and word 15 to `0` (Ghidra stores at
   `0x69707`, `0x69772`, and the earlier `0x696e3/0x696f1`). The call at
   Ghidra `0x697e3` passes the descriptor base at `[ESP+0x90]`; after the
   preceding `FUN_0001caa0` returns four stack bytes, the caller's matching
   stack adjustment restores this base. Independent i386 disassembly agrees
   with the stores and call.

   Since word 9 enables the emitter's extra-value path, `FUN_0006ea10` reads
   descriptor word 13 as one of its raw data inputs. Its dword destination
   depends on the earlier pair count and slot cursor. In a synthetic case with
   one preceding pair, the existing host emitter places this reference at
   output data dword 4; this does not establish a fixed offset for every draw.
   `sgx544_pds_secondary_upload_ref_apply()` now fills words 9, 13, 14, and 15
   while preserving the other descriptor words.

   `FUN_0006ea10` writes into the reserved CPU buffer; its caller maps that
   buffer and stores the mapped base and inner code offset in context
   `+0x14f4/+0x14f8`. `FUN_0006b220(context, 0)` later encodes those two values
   into a two-word record in the ring rooted at `context+0x1b20`. At `DoKickTA`,
   the user driver publishes the ring device base through `kick+0xd0` and
   copies each ring descriptor's cursor snapshot into the first kick list.
   The kernel copies the first two words of those list records to `CCB+0x348`
   and resolves the third word as a handle. These are confirmed static
   submission links; they do not show that the CCB or firmware fetches this
   ring's contents. The raw words remain undecoded, and no GPU execution was
   observed.

The evidence is the hash-pinned P5200 GLES ELF identified above. Read-only
Ghidra decompilation of `FUN_00065770`, `FUN_000640e0`, and `FUN_00068fe0`
establishes the fields and control flow. A separate i386 `objdump` pass
cross-checks the allocation selector and header stores at ELF VAs
`0x540e0..0x5417f`, the call-site argument setup at `0x5599f..0x559b0`, and
the address/count calculation at `0x596cd..0x5976b` (Ghidra addresses are ELF
VAs plus `0x10000` in this program). `sgx544_pds_secondary_upload_ref_encode()`
reproduces only the final raw-word formula; `sgx544_pds_secondary_upload_ref_apply()`
places it in the observed auxiliary-descriptor fields. Host tests use
constructed addresses, counts, and pair layouts; they do not validate device
memory or hardware behavior.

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
path, the architectural meaning of the upload header and reference word, how
the mapping list is consumed by PDS/USE, and which firmware/hardware field
fetches the generated buffer. The ring's base/cursor metadata reaches the kick
and CCB sync list, but this does not prove that the ring contents are fetched.
