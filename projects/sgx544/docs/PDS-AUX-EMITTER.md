# P5200 auxiliary PDS word emitter: partial host codec

The host helper and tests named below are from the research archive and
are not included in this documentation update.

## Where this came from

Source: local authorized ELF32 i386
`libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
The separate headless Ghidra project maps these ELF VAs to default-space
addresses by adding `0x10000`.

This codec reproduces the observable writes of `FUN_0006ea10` (ELF VA
`0x5ea10`). The stage builder `FUN_00068fe0` calls it from its per-stage
preparation path after reserving and mapping a buffer. That establishes the
producer path in the GLES driver. It does not prove that the emitted bytes are
a complete PDS program, that any one pattern is an architectural opcode, or
that the hardware executes this buffer.

## Confirmed input and layout mechanics

The input is treated as sixteen raw dwords. Evidence in the emitter:

| Field | Observed use | Confidence |
|---:|---|---|
| `[2]` | Pair count; assertion requires `<= 3` | High for the bound and control flow; field meaning beyond pair count remains unassigned |
| `[3..8]` | Up to three pairs copied to selected data dword locations | High for source indices and stores |
| `[9]`, `[10]` | Either nonzero value enables an extra three-value path | High for the branch; meanings unknown |
| `[11]` | Nonzero enables one extra data word and one code word | High for the branch; meaning unknown |
| `[12]` | Data value is shifted left eight before being stored | High for the transform; meaning unknown |
| `[13..15]` | Three raw data values used by the `[9]`/`[10]` path | High for source indices and stores |

For `[9]`/`[10]`, the first two values use one class-2 pair and output offset
`0`; the third value uses one class-1 slot and output offset `2`. The `[11]`/
`[12]` path also uses one class-1 slot and output offset `2`. These
class/offset assignments are visible in the call setup and stores; they remain
mechanical labels, not architectural register-bank names.

The output pointer must be 16-byte aligned. The helper `FUN_0006e7c0` receives
a cursor pointer in EAX and an allocation class in EDX. Class `1` reserves one
cursor unit. Class `2` rounds the cursor up to an even value and reserves two
units. It asserts that the resulting cursor does not exceed `0x30`. These are
observed allocation mechanics; the class numbers are not given architectural
register-bank names.

The helper places stored dwords at an interleaved index derived from the
returned cursor `s`:

```text
index = ((s & 1) + 4 * (s >> 1)) + output_offset
```

The call sites use output offsets `0` and `2`. The codec keeps those literal
offsets; it does not label them DS0/DS1.

`FUN_0006e610` computes the data span from the two cursor counts:

```text
span_a(0) = span_b(0) = 0
span_a(n) = 4 * ((n - 1) >> 1) + ((n - 1) & 1) + 1
span_b(n) = 4 * ((n - 1) >> 1) + ((n - 1) & 1) + 3
data_span_dwords = max(span_a(class_2_count), span_b(class_1_count))
code_offset_bytes = align_up(data_span_dwords * 4, 16)
```

The observed function resets the two cursors before emitting code words.
Unwritten data slots are not initialized by this helper, so the host API leaves
them unchanged too.

## Four emitted word patterns

Ghidra pseudocode and the corresponding ELF disassembly show four literal
bases combined with slot-derived fields, followed by literal `0xaf000000`.
The host API calls them *patterns* and exposes only the slot numbers. The table
does not assign PDS instruction mnemonics or behavior.

| Pattern ID | Observed expression | Source VA |
|---|---|---:|
| `0x7018113` | `0x07018113 | ((slot >> 1) << 18)` | `0x5ec68..0x5ec70` and repeated pair path |
| `0x7600bb3` | `0x07600bb3 | ((slot >> 1) << 12)` | `0x5edc0..0x5edc8` |
| `0x7800006` | `0x07800006 | ((slot >> 1) << 12) | 0x220` for slots returned by the class-2 allocator | `0x5ec30..0x5ec44` |
| `0x7000105` | `0x07000105 | ((slot_a >> 1) << 18) | ((slot_b >> 1) << 12) | 0xa0` for class-2 slots | `0x5eb1e..0x5eb3b` |
| terminator literal | `0xaf000000` | `0x5eb40` |

The parity contributions in the last two nonterminal expressions are fixed in
this API because `FUN_0006e7c0` returns even slots for class `2`. Those words
are observed emitter output. Their bitfield semantics and execution effect
remain unknown.

## Implementation and validation

`include/sgx544/pds_aux.h` exposes `sgx544_pds_aux_emit()` plus one-word
encode/decode helpers for only these observed patterns. The serializer writes
the observed sparse data stores, aligned code words, and terminator. It rejects
pair counts above three, invalid slot encodings, unaligned destinations, and
short output buffers before modifying output. The decoder returns
`SGX544_UNKNOWN_ENCODING` for words outside the observed patterns. The source
also writes the output pointer and code offset back to descriptor words `[0]`
and `[1]`; the host API leaves the input descriptor unchanged and returns the
offset and total size in its result structure.

The `sgx544-inspect pds-aux FILE` CLI accepts a 64-byte little-endian raw
descriptor and prints indexed data writes, span/alignment, and raw word
patterns. It deliberately does not assign PDS instruction mnemonics.

`tests/host/test_pds_aux.c` checks exact synthetic dword vectors, round trips
for every even allocator slot `0..46`, all 32 combinations of pair count
and optional paths, data-slot placement, an empty descriptor, untouched holes,
alignment, bounds, and unknown words. At this implementation checkpoint, all
eight CTest cases passed in Release and with UndefinedBehaviorSanitizer.

These tests validate this host serializer against the transcribed emitter
formulas. They do not prove legal combinations, a complete PDS ISA, hardware
acceptance, shader dispatch, or physical rendering. The proprietary ELF and
temporary decompiler text are not included in the source kit.
