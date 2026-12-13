# Round 207 — PHAS in the SGX544_115 3D path

The host codec covers one family of eight-byte little-endian instructions.
Source is the P5200 GLESv2 ELF with SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
ELF VA 0x61b30 takes an output pointer and seven values. The diagnostic at
0x61c0d resolves through GOT 0xb6ff4 minus 0x11510 to the PHAS dependency warning at 0xa5ae4.
Stores at 0x61baf and 0x61bf9 and the pointer advance at 0x61b8f establish the stride.
The following transformations have high static confidence for that emitter.

| Operand | Encoding | ELF VA |
|---|---|---|
| target | low word = input divided by 8 | 61ba8–61baf |
| amount | high word low byte = input divided by 4 within the supported range | 61bb1–61bb5 |
| dep | selectors 0,1,2 map to 0,2,1 at bit 8 | 61b47–61b69, 61c00–61c07, 61be9 |
| bit13, bit12 | boolean inputs, high word bits 13 and 12 | 61bb8–61be5 |
| last | low word zero and high word 0xfa440700 before bit19 | 61b6f–61b8c |
| bit19 | boolean high word bit 19 in both forms | 61b77–61b87, 61bd1–61bf7 |

The ordinary high word starts at 0xfa440000. The tool accepts decimal operands
in emitter order, e.g. `phas 0 0 0 0 0 1 0`. It requires exact alignment and
limits amount to 1020 to avoid field overlap. The last form requires zero unused
inputs. These are canonical tool choices. The last-phase interpretation is
inferred. Bit19, bit13, bit12, resource units and the full address range still
need semantic confirmation. See round 208 for the inline bit 11 variant.

Independent GLES writers at 18f69 and 3befd use 0xfa440700 and 0xfa4c0700.
The three [clear-clip](3D-CLIP.md) USE entries at file offsets 21180, 21200
and 21298 (hex) all start with the first form. The optional local ELF test reads
them directly. The Python comparison covers 18,434 synthetic encodings and
negative cases via both CLI directions. Synthetic coverage does not establish
legal hardware operand combinations. PDS instruction semantics and general
USSE2 decoding remain open.

## Round 208 — inline phase targets

The same GLES ELF has two additional producers. At 0x582ac–0x582bf the next
address is a device base from descriptor +8 plus a local offset and eight.
At 0x582d6–0x58318 the emitter subtracts the base reached via +0x15c then
+0xe0, checks that the quotient by 8 MiB fits four bits and the low three
bits are zero, and emits only bits 22 through 3 as the low word.
At 0x582c2–0x582cf the quantity is rounded up in groups of four. The high
word combines this count with 0xfa4c0800. A final-form pair follows immediately.
The independent path 0x5767a–0x57700 repeats the arithmetic with base
0xfa440800 and extra OR inputs. These transformations have high static
confidence. The role of bit 11 and selection of the upper address window
remain unknown. Low words alone cannot reconstruct a device address.

The local syntax `phas.b11 24 16 0 0 0 0 1` expresses an offset in bytes and
the rounded amount. The suffix names a bit, with no inferred execution mode.
The codec restricts this form to zero dependency and zero bits 12 and 13.
The C builder sgx544_phas_inline accepts unrounded counts and nonwrapping
addresses. Host tests add 1,536 synthetic pairs and a cross-window case.
No target execution has been observed.

## Round 210 — vector destination fields

P5200 libusc.so.1.12.2701748, ELF32 i386, SHA-256
`7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b`.
Recheck ELF VAs with i686-linux-gnu-objdump -d and readelf -Wr.
The assertion relocations 16132c, 17250c and 174a95 target __assert2.
Their function strings at 1834fa, 183540 and 1834e1 identify the mask,
vector move and VEC4 MAD routines respectively.

| Emitter | Call | Result placement |
|---|---|---|
| VEC4 MAD | 174ab4 | shift 7 at 174ac2, OR into output +4 at 174aca |
| Vector move | 1723b6 | shift 24 at 1723bb, OR into output +0 at 1723c3 |

High confidence for these sites. Internal selector 0x116 is compared
against an assertion naming VMAD at 174a6d–174a94. It belongs to the compiler IR.
The alternate selector 0x120 sets high bit 26 at 1769d8 and selects mode 1.

The mask helper at 1612a0 has four transformations. Direct truncation to a
nibble occurs at 1613a4 for destination type 7 or an alternate gated path.
Ordinary mode 0 at 1613c0 accepts the low pair. Mode 1 is associated with F16
by the assertion at 16130c. At 161330–161395 each adjacent pair must be complete
or absent to avoid a diagnostic callback. Logical masks 0,3,12,15 become
0,1,4,5. Mode 2 at 1613f0 expects 15. The codec rejects diagnostic cases.
It requires the caller to identify the site and transformation. Reachability
of every combination, register bank names and full opcode selection are open.
Host tests independently check both placements, neighboring bits, pair
constraints and rejection. No physical test or runtime compiler output.

## Round 211 — VEC4 MAD operand fields

Same P5200 libusc hash and ELF VA convention as round 210. The caller passes
a low-word pointer and a high-word pointer displaced by four bytes (174ab9–174aca).
The following positions describe ordinary paired numbers. L and H name the
low and high 32-bit words, with bit zero least significant in each word.

| Slot | Call VA | IR operand index | Number | Bank | Extension |
|---|---|---|---|---|---|
| destination | 174b13 | 0 | L27:22 | H1:0 | H19 |
| source 0 | 174b83 | 1 | L17:12 | H2 | none here |
| source 1 | 174c7b | 3 | L11:6 | L31:30 | H17 |
| source 2 | 174d73 | 5 | L5:0 | L29:28 | H16 |

Static observations. The wrapper 162130–162187 builds a seven-bit maximum,
then 161f1b–161f26 selects the operand at IR+0x14+20*index.
161fda–162014 checks for odd numbers before halving and shifting the result
of 161420 on the ordinary path. Six-bit width is inferred from this operation
and neighboring fields. Types 5, 6 and 8 bypass halving. The codec operates on
already packed numbers and does not resolve special forms.

Bank evidence. Destination uses 161d89 and 161dd7 with a selector table
at 18230c. Source 0 uses table 182260 and 160a2c–160a3b with extension
argument zero. The remaining sources use table 1822e8 and 161c11–161c99.
The two-bit shifts are 30 and 28. Extension masks at 174c74 and 174d6c
are 0x20000 and 0x10000. Confirm via i686-linux-gnu-objdump -d on .text and
-s on .rodata. The API places extension above the selector for convenience.

Tests use synthetic pairs with independent expected dwords, checking neighboring
fields, invalid inputs and round trips. The API cannot identify an opcode,
classify bank names, certify selector legality or issue a complete instruction.

## Round 216 — PDS auxiliary emitter subset

The local implementation in [PDS-AUX-EMITTER.md](PDS-AUX-EMITTER.md) and
`src/pds_aux.c` reproduces the observed sparse data placement, 16-byte code
offset alignment, four raw word patterns, and the `0xaf000000` terminator from
GLES ELF VA `0x5ea10`. It deliberately does not give the patterns instruction
names. Eight host CTest cases passed at that round, including the PDS emitter
test. No
hardware validation is available; full PDS disassembly and shader dispatch
remain open.

## Round 217 — pixel-path auxiliary emitter

The evidence and field table are in [PDS-PIXEL-EMITTER.md](PDS-PIXEL-EMITTER.md).
Read-only Ghidra decompilation of `FUN_0006f080` (Ghidra `0x6f080`, ELF VA
`0x5f080`) and helpers `FUN_0006e820`, `FUN_0006e640` and `FUN_0006e610`
established the balanced two-counter slot allocation, data span, sentinel
merge, and the raw word expressions selected through helper modes 2, 4 and 5.
The pixel path calls this helper from `FUN_000686a0`; the related
`LoadSecondaryAttributes` path in `FUN_00068fe0` remains only partially mapped.

`src/pds_pixel_aux.c` reproduces this emitter subset with a host descriptor
adapter that uses raw offsets where field meanings are unknown. Its output
preserves unwritten bytes and does not mutate its input. The names “mode 2/4/5”
refer only to observed helper arguments. They are not architectural PDS opcode
names. Nine host CTest cases passed in Release and UBSan builds. No PDS ISA
decoder, GPU submission or physical rendering is established by this result.

## Round 218 — pixel vector preparation and stage routing

`FUN_000686a0` (Ghidra `0x686a0`) directly calls `FUN_0006f080` from the
pixel/fragment setup. Its `0x24`-byte compiled-object records select a four-
dword row in `context+0x1250`; each output component is
`mask & selected_word | base`. The count and source pointer are observed at
compiled-object `+0x98/+0x9c`, and the result table is cached at context
`+0x1470` with capacity `+0x1474`. `sgx544_pds_pixel_aux_build_vector_table()`
now reproduces this caller-side transform from raw-indexed records.

Direct callers of `FUN_00068fe0` are both in `FUN_0006bea0`: Ghidra
`0x6c576` sets `EDX=2`; `0x6c8fe` sets `EDX=1`. The function's `EDX==1`
branch selects `context+0x4bc` and vertex state; `EDX==2` uses
`context+0x4b8`. `FUN_000686a0`, called at `0x6c5a9`, also reads
`context+0x4b8`. This resolves those two call-path stage labels. The detailed
raw field provenance and limits are in [PDS-PIXEL-EMITTER.md](PDS-PIXEL-EMITTER.md).

Nine host CTest cases still pass in Release and UBSan after adding the vector
builder. This validates the host transform against the static expression, not
the full PDS program or GPU execution.

## Round 219 — secondary-attribute value transforms

Read-only Ghidra decompilation and call-site assembly show that `FUN_00068fe0`
walks `0x14`-byte records grouped by stage-object boundaries `[0x6b..0x72]`.
The range `[0x6b,0x6c)` calls `FUN_0003eff0` and inserts 16 converted bits;
`[0x6c,0x6d)` calls `FUN_0003f0e0` and inserts 10 bits. Both use record fields
`+4` (source shift), `+8` (destination slot), and `+0xa` (destination shift).
`[0x73]` supplies a separate high-water count. Other ranges copy values or
follow a pointer path whose semantics remain unresolved.

`src/pds_secondary.c` now reproduces the two raw value transforms and the
preserving field insertion primitive. Their inputs are raw float words; no
public data type or PDS instruction meaning is asserted. Ten host CTest cases
passed in Release and UBSan. The full record-table gather and its endpoint in
the submitted TA command remain open; evidence and unknowns are in
[PDS-SECONDARY-ATTRIBUTES.md](PDS-SECONDARY-ATTRIBUTES.md).

## Round 220 — stage-state record producer

Read-only analysis of `FUN_0006b220(context, 0)` found a two-dword record
reserved and committed through the ring rooted at `context+0x1b20`. Its words
are derived from `context+0x14f4`, `context+0x14f8`, and program state
`+0x19c`; exact shifts and literals are in
[PDS-STAGE-STATE.md](PDS-STAGE-STATE.md). The pair is not identified as a PDS
opcode, and its TA/CCB consumer remains unknown.

## Round 221 — `libusc` assertion residue and vector fields

The hash-pinned P5200 `libusc.so.1.12.2701748` is stripped of `.symtab` and
`.debug_*`, but `.gnu_debuglink` still names `libusc.dbg` (CRC `0x7fa9c3d3`).
Ghidra could not find that companion. A metadata sweep found the same
`.gnu_debuglink` pattern in all eight extracted P5200 vendor libraries; no
matching `.dbg` files were in the inspected artifact directories. All seven
direct `__assert2` relocations in `libusc` carry a recoverable function-name
string; these are assertion diagnostics, not ELF symbols. The names, source
path, expressions, xrefs, and method are recorded in
[LIBUSC-RETAINED-NAMES.md](LIBUSC-RETAINED-NAMES.md).

`EncodeUnusedSource` at ELF VA `0x161220` ORs `(0x80000000, 0x00020000)` for
argument 1 or `(0x20000000, 0x00010000)` for argument 2 into two output words.
`sgx544_vec_encode_unused_source()` reproduces that helper. The identified
`EncodeDualIssueVectorSwizzle` helper has three observed selector placements:
second-word shifts 6, 2, and 16 for raw modes 0, 1, and 3. The partial
`sgx544_vec_swizzle_insert_raw()` API inserts a pre-mapped selector and
preserves neighboring bits; it does not implement the helper's table lookup.
Raw mode 2 is left unknown by the API because its body takes a separate
call/return path and is not part of these insertion forms.
Mode 0 rejects the observed extended-swizzle flag; mode 1 adds second-word
bit 20 for the extended form; mode 3 sets first-word bit 15 unless the source-2
slot is already occupied, which triggers the original assertion.

These additions describe selected compiler field writes. The internal table,
bank identities, full selector mapping, instruction boundaries, complete
USSE2 assembly/disassembly, and physical execution remain unknown.

## Round 222 — VEC4 MAD operand-type selectors

Read-only Ghidra instruction and decompiler views of
`EncodeVEC4MadInstruction` (ELF VA `0x173a60`) agree on three input dwords at
record offsets `+0x3c`, `+0x64`, and `+0x8c`. Each has an eight-entry raw-code
map to a three-bit selector. The selectors occupy word 0 bits 19:18 and word
1 bit 21 for the first input; word 0 bits 21:20 and word 1 bit 12 for the
second; and word 1 bits 15:13 for the third. Full maps and Ghidra instruction
ranges are in [LIBUSC-RETAINED-NAMES.md](LIBUSC-RETAINED-NAMES.md).

Added `sgx544_mad_type_fields_insert()` and
`sgx544_mad_type_fields_extract()` to `src/vector.c`. The API calls the inputs
raw type codes and does not call them register banks. It round-trips all eight
selectors for all three tables, preserves the other 55 instruction bits, and
rejects unrecognized raw values without modifying the instruction pair. The
11-test Release and UBSan suites pass after this addition. These are host
checks of transcribed compiler field logic, not hardware validation.

In the proprietary encoder, each table block is conditional on
`FUN_0016f2a0` returning nonzero. That helper's full argument contract and
reason for gating these fields are still unknown; the host field codecs do not
model the gate.

## Round 223 — VEC4 MAD header fields

The same encoder writes selected bits from its raw instruction flags into the
high word: flag bits 0, 2, and 3 map to bits 23, 20, and 11. The flag field
`(flags & 0x1e000) >> 13` accepts `0, 1, 3, 7` and maps them to codes `0..3`
in bits 25:24. Raw opcode selector `0x120` sets bit 26; selector `0x116` is
guarded by the retained `USEASM_OP_VMAD` assertion and leaves bit 26 clear.

Added `sgx544_vec4_mad_header_insert()` as a partial header-field codec. It
rejects unobserved opcode selectors or flag-mode values without changing the
instruction pair and preserves the separately encoded mask field. The 11-test
Release and UBSan suites pass. This still does not assemble a complete VMAD:
register fields, conditional type maps, swizzles, remaining modifiers, and
architectural meaning of selector `0x120` need further evidence.

## Round 224 — VEC4 MAD trailing raw fields

Continued the same read-only analysis through the end of
`EncodeVEC4MadInstruction`. Raw dwords at record offsets `+0x80` and `+0x58`
and flags at `+0x30` feed word 1 as follows:

```text
bits 4:3 = raw[+0x80] bits 1:0
bits 6:5 = (raw[+0x58] XOR flags[+0x30] bit 0) bits 1:0
bit 18   = flags[+0x30] bit 1
```

`sgx544_mad_raw_modifier_fields_insert()` in `src/vector.c` implements just
these observed field writes and preserves unrelated bits. Tests cover every
combination of the two flag bits and the two two-bit raw inputs, plus invalid
arguments and no mutation on error. Release and UBSan CTest both pass 11/11.
The source instructions and their ELF/Ghidra address conversion are recorded
in [LIBUSC-RETAINED-NAMES.md](LIBUSC-RETAINED-NAMES.md).

The fields remain deliberately unnamed: the evidence does not establish
whether they encode swizzles, modifiers, or another USSE2 concept. This is a
host check of a compiler field transform, not a complete VMAD encoder, an
independent binary vector, or physical validation. Instruction semantics,
selector legality and hardware behavior remain open.

## Round 225 — selected vector-move fields

Read-only analysis of `EncodeVecMovInstruction` (ELF VA `0x171be0`) and
`FUN_00170ae0` established a complete eight-value mapping for the flags field
`(flags & 0x1e000) >> 13` in helper variant zero:
`0,1,2,5,6,3,4,7`. The caller inserts this result into word 1 bits 26:24.
The helper's alternate nonzero variant accepts only values 0–3 and maps them
identically. The move encoder also maps raw selector `0x113` to no bits in
word 1 bits 15:14, `0x114` to bit 14 and `0x115` to bit 15; other values abort
in the vendor routine.

Added `sgx544_vec_mov_mode_selector_insert()` and
`sgx544_vec_mov_opcode_field_insert()`. The evidence dossier records the
function/call addresses, source artifact hash, field operations and limits.
Tests exercise all 16 extracted flag values for both variants, each raw
selector, preservation and error cases. Release and UBSan pass 11/11; a
separate `i686-linux-gnu-objdump` read confirms the helper's mask and dispatch
table. These remain selected compiler field transforms: mode names,
architectural opcode meanings, complete operand semantics and physical
execution are not established.

## Round 226 — vector-move raw type field

The same `EncodeVecMovInstruction` routine reads a raw dword from one of two
operand-record positions, selected by whether its raw opcode selector is
`0x114/0x115`. The compiler maps 16 observed raw values to constants occupying
word 1 bits 6:3. In the restricted branch, only raw value `0x688` is accepted.
The per-record checks and all values are documented in
[LIBUSC-RETAINED-NAMES.md](LIBUSC-RETAINED-NAMES.md).

Added `sgx544_vec_mov_raw_type_field_insert()` and
`sgx544_vec_mov_raw_type_field_extract()`. They encode and recover the
observed raw table under an explicit gate argument; neither validates the
surrounding operand record. Every mapped value, the restricted path, rejected
values, truncation, and bit preservation are covered by the host suite. A
separate i386 `objdump` pass confirms the compare-and-write constants across
the table branches. Release and UBSan CTest pass 11/11. The raw values and
output field still have no confirmed architectural type or bank names.

## Round 227 — fragment-path raw code-generation block

Read-only Ghidra analysis of `FUN_00066570` found six calls to
`FUN_00064d80` while setting up the fragment path. The helper writes a
20-dword prefix from an input word and an index, then delegates a variable
tail to `FUN_00072310`. i386 `objdump` independently confirms the stores,
constants, branch selectors and three table addresses. The decompiler's
apparent call to a revision getter was checked against machine code: it is a
PIC thunk that sets EBX, while the compared EAX value is an existing
parameter.

Added `sgx544_usse_fragment_codegen_emit()` with tests for raw prefix words,
all three observed table selectors, both tail variants, bounds, and optional
terminators. Release and UBSan CTest now pass 12/12. The documented words
remain undecoded, and this is neither a general USSE encoder nor physical GPU
validation. See [USSE-FRAGMENT-CODEGEN.md](USSE-FRAGMENT-CODEGEN.md).

## Round 228 — vertex secondary-upload reference

Read-only Ghidra analysis linked `FUN_00065770` to `FUN_000640e0`: the latter
allocates a raw upload block from the vertex-side allocation handle and stores
its descriptor at `stage+0x190`. In the vertex branch of `FUN_00068fe0`, the
driver reads that allocation's GPU address, makes it relative to
`*(context+0x15c)+0xe4`, and combines its 8-byte-aligned offset with a rounded
count from the finalized object. The independent i386 disassembly agrees with
the Ghidra call arguments, allocation selector, header words, range check and
packing operations.

Added `sgx544_pds_secondary_upload_ref_encode()` and host vectors for ordinary
offsets, region boundaries and rejected layouts. The emitted value is kept as
a raw helper field; the header, instruction meaning and eventual hardware
consumer remain unknown. This static path trace and its limits are documented
in [PDS-SECONDARY-ATTRIBUTES.md](PDS-SECONDARY-ATTRIBUTES.md). No device memory,
GPU submission, or physical rendering was tested in this round.

## Round 229 — vertex reference enters the auxiliary emitter

The `FUN_00068fe0` vertex path stores the packed upload reference in dword 13
of the 16-dword descriptor passed to `FUN_0006ea10`; dword 9 enables the extra
value path, and dwords 14/15 are set to `2/0`. The host emitter model confirms
dword 13 becomes a data write whose destination depends on the earlier pair
count. Added `sgx544_pds_secondary_upload_ref_apply()` and a composed host test
with one synthetic pair layout.

The generated buffer's mapped base and inner offset feed the two-word
stage-state record in `context+0x1b20`. Static analysis connects that ring's
base/cursor metadata to the `SGXKickTA` payload and CCB sync-record area. The
CCB copies sync metadata, not the ring contents, so firmware consumption
remains unknown. Release and UBSan CTest pass 12/12; there is no hardware
validation.

## Round 234 — shared vector operand raw fields

Fresh headless Ghidra analysis of the hash-pinned P5200 `libusc` and an
independent i386 `objdump` pass agree on two helpers shared by the generic
operand path. `FUN_00171d40` reads a raw type word at operand-record `+4` and
raw tag at `+0x0c`; with tag zero, type values `0,1,2` map to selector codes
`0,1,2`. Types `4,5` map to `2,1` only when the raw context gate is nonzero.
Other types/tags take gated or diagnostic paths and remain unsupported in the
host helper.

`FUN_00171ba0` inserts a pre-mapped two-bit value at bit positions 31:30 when
its raw output-slot selector is `2`, and at 29:28 when it is `3`. Under an
additional type-dependent gate, it ORs a raw auxiliary value into a second
word. The open API makes that gate an explicit input. Its fields remain
unnamed; no register-bank identity is assigned. See
[USSE-VECTOR-OPERAND-FIELDS.md](USSE-VECTOR-OPERAND-FIELDS.md).

Host tests pass in Release and UBSan. They validate these field transformations
against static compiler code only; they do not establish whole-instruction
boundaries, register-bank semantics, shader dispatch, or hardware acceptance.

## Round 236 — public PDS register candidates

A pinned public SGX544 header defines PDS-related clock-gate fields at
`CLKGATECTL`, `CLKGATESTATUS` and `CLKGATECTLOVR`, plus single-bit fields at
`PDS_INV0`, `PDS_INV1`, `PDS_INV3` and `PDS_INV_CSC`. Their offsets, masks,
shifts, source hash and licensing statement are recorded in
[PDS-REGISTER-CANDIDATES.md](PDS-REGISTER-CANDIDATES.md). The code exposes
these in the separate `PUBLIC_REFERENCE` candidate table, never as P5200
observations. Names such as `DSC` and `KICK` remain uninterpreted.

The same public Sunxi source pins its build to SGX544 core revision 115 with
`SGX_FEATURE_MP`. Its selected `SGXReset()` path performs a master/core reset,
then calls `SGXInitClocks()`, which writes clock-gate words supplied at runtime
through initialization state. The helper that includes the PDS soft-reset bit
is guarded for non-MP builds and is not selected by this configuration. This
clarifies the public DDK's reset path, but neither identifies a literal PDS
clock value nor proves the P5200 sequence.

Release and UBSan host suites pass 13/13 after adding exact table checks. This
confirms only the metadata values. It does not establish P5200 compatibility,
clock/reset/invalidation behavior, a PDS initialization sequence, or physical
execution.

## Round 237 — P5200 PDS/USE heap map

The P5200 `pvrsgx.ko` registration routine exposes the four named USE/PDS
heaps. Their static IDs, base fields, sizes, record dword positions, and raw
`+0x24` values were first captured and cross-checked against the public
BPI-M3 SGX544 revision-115 configuration. That public build also establishes
its own address-space and USE code-window settings. See the next round for the
complete table.

## Round 238 — complete P5200 heap table and ABI cross-reference

Expanded the map to all 13 records written by `SGXRegisterDevice`, including
the VPB tiled and TA heaps, both shared/per-context 3D Parameter entries,
CacheCoherent, kernel heaps, and the 2D entry. A pinned public `device.h`
structure has the same 11-dword size/order and supplies field names. Public
Services attribute definitions decode the two raw attribute combinations.
The raw VPB X-tile-stride word is 2; its units and effect in the P5200 address
path remain unknown. The public rev. 115 probe now compares all corresponding
heap ranges and records the intentional configuration difference: BPI-M3
disables memory tiling and therefore omits VPB while giving General a larger
extent.

Added `sgx544-inspect p5200-heaps` for a human-readable dump and expanded the
host test to check all 13 rows, source-name offsets, raw attributes/type values,
page sizes, X-tile stride, arithmetic bounds, and non-overlap. These checks
validate the extracted table only; P5200 live mappings, dynamic handle updates,
VPB address-generation behavior, PDS/USE fetch, and physical rendering remain
unverified. Release and UBSan results are recorded in `CHECKPOINT.md` after
the current round's verification.

## Round 239 — P5200 Parameter Buffer grow/shrink call path

The hash-pinned `libsrv_um` contains error strings for `HandlePBGrowShrink`,
`GrowPerContextPB`, `CreatePBBlock`, and `PBGrowShrinkComplete`, plus static
worker code that scans 0x18-byte records and uses selector values 9, 10, and 3.
Values 9 and 10 match the low 24 bits of the registered shared and per-context
3D Parameter heap IDs.

The only direct `SGXKickTA` call to `HandlePBGrowShrink` passes zero for the
helper's third argument. The helper returns on zero before calling the
`GrowPerContextPB` worker. A separate completion helper runs after successful
submission but is conditional on a flag the worker sets. This corrects the
earlier hypothesis that PB growth occurs before every kick. No dynamic PB
growth, PB packet format, firmware consumption, or physical execution is
proved. See [PB-GROW-SHRINK.md](PB-GROW-SHRINK.md) for exact instructions,
branch conditions, hashes, confidence and unknowns.

## Round 240 — P5200 GLES `GetNumIndices` transform

Decoded the seven-entry mode jump table used by the P5200 `glDrawArrays`
helper at ELF VA `0x1c990`. The raw numeric result flows through a computed
draw-worker dispatch and reaches one argument of the six-dword emitter in
candidate worker `0x1f6c0`. Added the host function
`sgx544_p5200_draw_count_helper()`, an inspect command, and per-mode boundary
tests. Further tracing showed the helper value is ORed with `0x81c00000` and
the mode selector bits into word 0 for the candidate worker path; this exact
candidate word is now available through a second inspect mode. The value is
not identified as a VDM field or as the number of vertices executed by
hardware. See
[GL-DRAW-COUNT.md](GL-DRAW-COUNT.md) for equations and provenance.
