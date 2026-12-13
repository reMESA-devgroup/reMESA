# USSE2 and PDS notes from the P5200

The later PDS sections describe helpers from the separate research archive.

## Round 207 — PHAS in the SGX544_115 3D path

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
