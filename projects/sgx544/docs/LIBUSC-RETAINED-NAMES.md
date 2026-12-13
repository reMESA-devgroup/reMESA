# Names retained in the P5200 `libusc` binary

The P5200 libraries were stripped, but one of them kept a useful clue:
`libusc` still passes internal assembler names to `__assert2`. There are six
distinct names across seven calls. We can use those names to follow the
compiler without treating them as ELF symbols.

## What remains, and what was stripped

Input: P5200 `libusc.so.1.12.2701748`, ELF32 i386, SHA-256
`7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b`.

The file is marked stripped. `readelf -SW` shows `.dynsym` and `.dynstr`, but
no `.symtab` or `.debug_*` sections. The dynamic table still exports the public
`PVRUniFlex*` entry points. That is ordinary dynamic-linking metadata; it is
not a complete list of internal functions.

There is also a `.gnu_debuglink` section. It names `libusc.dbg` and stores CRC
`0x7fa9c3d3`. Ghidra 12.1.4 recognized the link but logged that it could not
find the external DWARF information. No `libusc.dbg` file was found in the
SGX544 artifact directories inspected for this analysis. The link is evidence
that a separate debug file was expected, not proof that one is available.

## P5200 vendor-library sweep

The eight ELF32 i386 shared libraries in the extracted P5200 `vendor-lib`
directory all report “stripped”. `readelf -SW` found `.dynsym` and
`.gnu_debuglink` in each, with no `.symtab` or `.debug_*` sections. The listed
`.dbg` names were not present beside the libraries, in a `.debug` subdirectory,
or elsewhere under the inspected SGX544 firmware/work directories.

| Library | `.dynsym` entries | `.gnu_debuglink` target | CRC | `__assert2` relocations |
|---|---:|---|---:|---:|
| `gralloc.clovertrail.so.1.12.2701748` | 92 | `gralloc.clovertrail.dbg` | `0x47f6618c` | 0 |
| `libGLESv2_POWERVR_SGX544_115.so.1.12.2701748` | 214 | `libGLESv2_POWERVR_SGX544_115.dbg` | `0x10f3ca15` | 0 |
| `libIMGegl.so.1.12.2701748` | 109 | `libIMGegl.dbg` | `0xfc7a280e` | 0 |
| `libPVRRS.so.1.12.2701748` | 79 | `libPVRRS.dbg` | `0x731c1620` | 0 |
| `libPVRScopeServices.so.1.12.2701748` | 19 | `libPVRScopeServices.dbg` | `0x9cc4f7b8` | 0 |
| `libsrv_init.so.1.12.2701748` | 24 | `libsrv_init.dbg` | `0x4da3c161` | 0 |
| `libsrv_um.so.1.12.2701748` | 169 | `libsrv_um.dbg` | `0x6485728b` | 0 |
| `libusc.so.1.12.2701748` | 26 | `libusc.dbg` | `0x7fa9c3d3` | 7 |

The only direct `__assert2` relocation set in this directory is in `libusc`.
Its seven calls are enumerated below; the other libraries may retain names
through different mechanisms that this sweep did not attempt to reconstruct.
Full artifact SHA-256 values for these inputs are recorded in
`docs/EVIDENCE-MANIFEST.json`.

The binary nevertheless retains names in its assertion diagnostics. Ghidra
references the strings as the third argument to calls to `__assert2`; nearby
arguments include the original source path and assertion expression. The path
is `tools/intern/useasm/useasm.c`. These are useful source-level labels, but
they are **not** ELF symbols or a recovered symbol table.

## Recovered internal routine names

The Ghidra import uses default-space addresses equal to ELF virtual addresses
plus `0x10000`. The table gives ELF virtual addresses for the function entry
and assertion call.

| Assertion name string | Function entry (ELF VA) | Assertion call (ELF VA) | Retained condition or expression |
|---|---:|---:|---|
| `EncodeDualIssueVectorSwizzle` | `0x15f2f0` | `0x15f3aa`, `0x15f677` | `!bExtendedSwizzleUsed`; `!bSrc2SlotUsed` |
| `EncodeUnusedSource` | `0x161220` | `0x161257` | `uArg == 1 || uArg == 2` |
| `EncodeVecDestinationWriteMask` | `0x1612a0` | `0x16132b` | `eDestFormat == DATA_FORMAT_F16` |
| `CheckAndEncodeRegisterNumber` | `0x161420` | `0x1614f7` | `uMaxRegNum == (IMG_UINT32)((1 << uNumberFieldLength) - 1)` |
| `EncodeVecMovInstruction` | `0x171be0` | `0x17250b` | `psInst->uFlags1 & USEASM_OPFLAGS1_MOVC_FMTF16` |
| `EncodeVEC4MadInstruction` | `0x173a60` | `0x174a94` | `psInst->uOpcode == USEASM_OP_VMAD` |

`readelf -rW` reports seven `R_386_PC32` relocations to `__assert2`; the two
`EncodeDualIssueVectorSwizzle` conditions account for its two calls. The
`AssertNameDossier.java` scan recovered a function-name string at each of the
seven calls. This is complete coverage of those seven direct assertion
relocations, not complete coverage of every internal routine in the library.

## Evidence path and scripts

The string literals appear at ELF VAs/file offsets `0x1834e1`, `0x1834fa`,
and `0x183540` for VEC4 MAD, the destination mask, and vector move. A separate
read-only Ghidra import verified their xrefs:

| String | Ghidra reference instruction | Function containing the reference |
|---|---:|---:|
| `EncodeVEC4MadInstruction` | `0x184a7d` | `0x183a60` |
| `EncodeVecDestinationWriteMask` | `0x171314` | `0x1712a0` |
| `EncodeVecMovInstruction` | `0x1824f4` | `0x181be0` |

In each case, the string address is loaded into `[ESP+8]` before a call to
`__assert2`. The corresponding `.rel.dyn` relocation address is one byte after
the `CALL` instruction start, as expected for the i386 relative-call operand.
`tools/ghidra/StringReferenceDossier.java` checks selected string xrefs;
`AssertNameDossier.java` scans the program for these assertion names. Both
scripts are read-only.

## New evidence about the unused-source helper

Ghidra labels the function at ELF VA `0x161220` as `EncodeUnusedSource` through
the assertion string. Its decompiled body accepts `uArg` 1 or 2 and ORs masks
into two caller-supplied words:

| `uArg` | OR into first word | OR into second word |
|---:|---:|---:|
| 1 | `0x80000000` | `0x00020000` |
| 2 | `0x20000000` | `0x00010000` |

The arguments are direct observations of the helper. This note calls the
outputs “first” and “second” words because their architectural fields and bank
names have not yet been independently established. For values other than 1
or 2, the proprietary helper calls `__assert2`; the open host helper returns
an error without changing either word.

The observed caller `FUN_00172f50` at Ghidra `0x172f50` tail-jumps to the helper
with `EAX=2` and passes two output pointers in `EDX` and `ECX`. This confirms
one source-2 use in that emitter path. It does not identify the complete
instruction class or prove runtime execution.

`sgx544_vec_encode_unused_source()` in `src/vector.c` reproduces these ORs.
The same file contains `sgx544_vec_swizzle_insert_raw()`, which reproduces the
three documented field placements when given an already-mapped selector.
The existing host vector test checks both cases, preservation of pre-existing
bits, the partial swizzle placements, invalid inputs, and no mutation on
error. This validates the host helpers against transcribed static operations
only; it is not a captured instruction or a physical SGX544 test.

## Dual-issue vector swizzle helper: partial field observations

The function identified by the retained name `EncodeDualIssueVectorSwizzle`
has four direct callers in the vector encoder at Ghidra `0x1827d0`. Its
decompiled body maps an internal selector value to `uVar2`, then inserts that
value into the output pair. The observed placement depends on raw argument
`param_3`:

| `param_3` | Output operation | Additional observed rule |
|---:|---|---|
| 0 | second word `|= uVar2 << 6` | asserts if extended-swizzle flag is set |
| 1 | second word `|= uVar2 << 2` | sets second-word bit 20 when extended-swizzle flag is set |
| 3 | second word `|= uVar2 << 16` | extended form sets first-word bit 15, unless source-2 slot is already used (assert) |

This documents bit placement in one compiler helper. The
`sgx544_vec_swizzle_insert_raw()` host helper reproduces these three insertion
forms from an already-mapped selector; it does not recreate the preceding
table lookup. The helper's raw mode 2 branch has a different call/return path
and is not encoded by this API; it returns `SGX544_UNKNOWN_ENCODING` to keep
that path explicit. The `0x14`-byte table records, selector classes, fallback
cases, full parameter contract, and architectural instruction names remain
only partly mapped. This is not a complete swizzle assembler or disassembler.

## VEC4 MAD raw type-to-field maps

The `EncodeVEC4MadInstruction` body at Ghidra `0x183a60` has three switch
tables in addition to the register-number fields. The listing reads three raw
dwords at `[EBX+0x3c]`, `[EBX+0x64]`, and `[EBX+0x8c]`, then maps each through a
separate table to a 3-bit selector. These are compiler-side type codes; their
architectural names are not assigned here.

| Raw word offset | Raw value | Selector |
|---:|---:|---:|
| `+0x3c` | `0x000`, `0x21a`, `0x492`, `0x6db`, `0x688`, `0x611`, `0x6c8`, `0x249` | `0`, `1`, `2`, `3`, `4`, `5`, `6`, `7` |
| `+0x64` | `0x000`, `0x249`, `0x492`, `0x6db`, `0x688`, `0x448`, `0x6c9`, `0x68b` | `0`, `1`, `2`, `3`, `4`, `5`, `6`, `7` |
| `+0x8c` | `0x000`, `0x249`, `0x492`, `0x6db`, `0x688`, `0x6d0`, `0x440`, `0x488` | `0`, `1`, `2`, `3`, `4`, `5`, `6`, `7` |

For selectors `A`, `B`, and `C` from those rows, the encoder writes:

```text
word[0] bits 19:18 = A bits 1:0
word[1] bit 21     = A bit 2
word[0] bits 21:20 = B bits 1:0
word[1] bit 12     = B bit 2
word[1] bits 15:13 = C bits 2:0
```

Each mapping block is guarded by a call to `FUN_0016f2a0` (Ghidra
`0x16f2a0`). Its body checks three fields in a `0x14`-stride record and calls
an error callback when the checks fail. The call's complete data contract and
the meaning of the gate are unresolved, so these host helpers model only the
three field maps; they do not decide when the encoder should emit them.

The corresponding Ghidra insertion sequences are `0x184bf3..0x184c0a`,
`0x184ceb..0x184d00`, and `0x184de6..0x184df0`; convert to ELF VAs by
subtracting `0x10000`. `sgx544_mad_type_fields_insert()` and
`sgx544_mad_type_fields_extract()` reproduce these three mappings and field
positions. They preserve all other instruction bits and reject raw type words
outside the observed tables. Host tests round-trip every selector in all three
tables. They do not identify the types as register banks or prove that every
combination executes on hardware.

## VEC4 MAD header flags

The same function reads an instruction flag word at `[EBX+4]`. The decompiler
and listing show these writes to output word 1:

| Input | Output field |
|---|---|
| flag bit 0 | bit 23 |
| flag bit 2 | bit 20 |
| flag bit 3 | bit 11 |
| `(flags & 0x1e000) >> 13` equal to `0`, `1`, `3`, or `7` | two-bit code `0`, `1`, `2`, or `3` in bits 25:24 |
| raw opcode `0x120` | bit 26 is set |
| raw opcode `0x116` | assertion requires `USEASM_OP_VMAD`; bit 26 remains clear |

An opcode selector other than `0x116` or `0x120`, or an unrecognized flag-mode
value, takes an error path in the vendor routine. `sgx544_vec4_mad_header_insert()`
reproduces the listed flag and opcode fields, preserving word 0 and all other
bits in word 1. The mask field at bits 10:7 is emitted through the separate
`EncodeVecDestinationWriteMask` path; register numbers, raw type maps, and
swizzle fields also remain separate helpers.

The source path is `EncodeVEC4MadInstruction` in `tools/intern/useasm/useasm.c`.
The assertion at ELF VA `0x174a94` accepts opcode word `0x116` as
`USEASM_OP_VMAD`. The branch for `0x120` is confirmed only by its literal and
bit-26 write; it has no recovered architectural name. The decompiler and
instruction listing were read-only.

## `EncodeVecMovInstruction`: selected raw fields

The same hash-pinned `libusc` identifies `EncodeVecMovInstruction` through an
assertion at ELF VA `0x17250b`; the containing function starts at ELF VA
`0x171be0` (Ghidra `0x181be0`). Its emitted instruction pair is assembled
through several helpers. The following subset is directly visible in the
function and its helper, without assigning names to USSE2 fields.

At Ghidra `0x181c65` the function calls `FUN_00170ae0` with the instruction
flags from record `+4` and helper variant zero. `FUN_00170ae0` extracts
`(flags & 0x1e000) >> 13`. In variant zero, the complete observed selector map
is:

| Extracted value | Output code |
|---:|---:|
| 0 | 0 |
| 1 | 1 |
| 2 | 2 |
| 3 | 5 |
| 4 | 6 |
| 5 | 3 |
| 6 | 4 |
| 7 | 7 |

The caller shifts that result by 24 and ORs it into the second instruction
word, whose same construction includes literal `0x38000000`. The output bits
affected by this selector are therefore word 1 bits 26:24. The helper's
nonzero-variant branch accepts extracted values 0–3 and returns them unchanged;
other values take its diagnostic callback and return zero. That alternate
branch is reproduced as a raw mapping variant, but no separate caller has
been established for it here.

The function also branches on raw `param_1[0]` values. Selector `0x114` ORs
`0x4000` into word 1, selector `0x115` ORs `0x8000`, and `0x113` reaches the
common path without setting either bit. Other values call `abort()`. The
comparisons are at Ghidra `0x181cd2..0x181ceb`; the two writes are at
`0x182118` and `0x181cf8`. These are retained compiler selector values, not
architectural opcode names.

Added paired insert/extract APIs for the mode selector and opcode field in
`src/vector.c`. They modify only the observed bits and reject unsupported
values without mutation. Host tests round-trip all possible values for both
mapping branches, all three raw opcode selectors, output-bit preservation,
truncation and invalid input.
Release and UBSan both pass 11/11 tests. Evidence comes from read-only Ghidra
decompilation plus an independent `i686-linux-gnu-objdump` cross-check of
`FUN_00170ae0`'s mask, branch and raw selector table. This is not a complete
move instruction encoder or decoder and is not hardware validation.

### Raw type-to-field table

`EncodeVecMovInstruction` selects a raw operand record at
`param_1[iVar4 * 5 + 5]`: `iVar4` is 2 for selectors other than `0x114/0x115`
and 4 for those two selectors. After checking the adjacent record fields, the
function maps the raw word to an encoded value ORed into word 1. These values
occupy bits 6:3. The table below comes from the decompiler switch and was
cross-checked against the independent i386 instruction listing.

| Raw value | Word 1 bits 6:3 value | Four-bit code |
|---:|---:|---:|
| `0x000` | `0x00` | 0 |
| `0x208` | `0x40` | 8 |
| `0x240` | `0x68` | 13 |
| `0x249` | `0x08` | 1 |
| `0x440` | `0x38` | 7 |
| `0x488` | `0x30` | 6 |
| `0x411` | `0x60` | 12 |
| `0x492` | `0x10` | 2 |
| `0x688` | `0x20` | 4 |
| `0x4c8` | `0x48` | 9 |
| `0x642` | `0x50` | 10 |
| `0x69a` | `0x58` | 11 |
| `0x6d1` | `0x28` | 5 |
| `0x6d0` | `0x70` | 14 |
| `0x6db` | `0x18` | 3 |
| `0xa88` | `0x78` | 15 |

The table runs when the emitter's local condition `bVar3` is true. When it is
false, the observed path accepts only raw value `0x688`, which maps to
`0x20`; other values take an error callback. The adjacent record checks
require one field equal to `0xf` and two other fields equal to zero. Those
conditions belong to the producer path and are not implied by the field
codec. Their architectural meanings remain unknown.

Added `sgx544_vec_mov_raw_type_field_insert()` and
`sgx544_vec_mov_raw_type_field_extract()` to `src/vector.c`.
`table_enabled` represents only the observed branch gate. The helper changes
word 1 bits 6:3, preserves every other bit, and rejects unrecognized values.
Tests round-trip all 16 table entries, the restricted `0x688` path, unsupported
values and invalid input. Release and UBSan pass 11/11. This map does not
identify register banks, data formats or architectural operand types.

The VMAD body also reads raw dwords at record offsets `+0x80` and `+0x58`,
plus flags at `+0x30`. It writes:

```text
word[1] bits 4:3 = raw[+0x80] bits 1:0
word[1] bits 6:5 = (raw[+0x58] XOR (flags[+0x30] bit 0)) bits 1:0
word[1] bit 18   = flags[+0x30] bit 1
```

`sgx544_mad_raw_modifier_fields_insert()` reproduces only those operations;
the fields' meanings remain unknown. The API does not label them swizzles or
instruction modifiers.

## Limits

The dynamic exports, assertion strings, and orphan debug link provide useful
anchors for continued static analysis. They do not restore the missing DWARF
types, all internal function names, original source, or hardware semantics.
No proprietary binary, debug file, decompiler listing, or Ghidra database is
included in the open-source package.
