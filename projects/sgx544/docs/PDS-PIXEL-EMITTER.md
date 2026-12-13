# P5200 pixel-path auxiliary emitter subset

The host helper and tests named below are from the research archive and
are not included in this documentation update.

## Where this came from

Source: local authorized ELF32 i386
`libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
The existing Ghidra project was inspected read-only; its default-space
addresses equal ELF VAs plus `0x10000`. `DecompilerDump.java` and
`InstructionDump.java` are reusable local analysis scripts.

Ghidra function `FUN_000686a0` (ELF VA `0x586a0`) has diagnostics naming
`WritePDSPixelShaderProgram` and calls `FUN_0006f080` (ELF VA `0x5f080`).
This establishes the helper in that pixel-path producer. The function names
are analyst labels inferred from strings and callers, not symbols. `FUN_00068fe0`
(ELF VA `0x58fe0`) is a separate `LoadSecondaryAttributes` path; its stage
selection is not fully resolved. This codec covers only `FUN_0006f080` and
the helper operations described below.

The observations below are static. They do not prove that the emitted words
are complete executable PDS, that any descriptor combination is accepted by
the GPU, or that a pixel shader is dispatched.

## Raw descriptor fields used by the helper

`FUN_0006f080(param_1, param_2, param_3)` treats `param_1` as a four-dword
vector table, `param_2` as an input descriptor, and `param_3` as a destination
pointer. These are ABI/data-flow roles observed in its body; the pointed-to
objects do not have a recovered public C layout.

| Input | Observed use | Confidence and limit |
|---|---|---|
| descriptor dwords `[2..4]` | Three initial data words | High for reads and stores; meanings unknown |
| descriptor dword `[5]` | Entry count for both loops | High for loop bound; no source-side maximum check was found |
| descriptor dword `[6+i]` | Raw data word for entry `i` | High for reads and stores |
| descriptor dword `[0x86+i]` | Selector; `0xffffffff` takes the sentinel path, otherwise selects a four-dword vector at `param_1 + selector*16` | High for comparison and address calculation; selector meaning unknown |
| descriptor byte `0x418+i` | Input to the mode-2 word helper; can be copied to the preceding entry during a merge | High for byte reads and propagation; meaning unknown |
| descriptor byte `0x498+i` | Input to the mode-4 word helper | High for byte read and call setup; meaning unknown |
| descriptor dword `[0x146+i]` | Input to the mode-4 word helper; zero/nonzero controls one output bit | High for the condition and output bit; meaning unknown |

The host API maps only these observed fields into
`sgx544_pds_pixel_aux_descriptor` and `sgx544_pds_pixel_aux_entry`; it does not
claim to reproduce the full caller object. It caps entries at 128 because the
source function uses 128-element local arrays. That is a host safety bound,
not a proven hardware limit or proof that all counts through 128 are valid.

## Caller mapping and pixel vector table

`FUN_000686a0` (Ghidra `0x686a0`, ELF VA `0x586a0`) is a direct caller on the
pixel/fragment path. At Ghidra `0x68c5b..0x68cc0`, it builds the vector table
passed as `param_1` to `FUN_0006f080`. The output is cached at context
`+0x1470`, with capacity at `+0x1474`; the count comes from the compiled
object at `stage+0x18c+0x98`, and its record pointer is at `+0x9c`.

Those source records have a confirmed `0x24`-byte stride. The Ghidra code
reads two 16-bit indices at record `+0x00/+0x02`, four base dwords at
`+0x04..+0x10`, and four mask dwords at `+0x14..+0x20`. For each record it
computes `index = index_1 + 4*index_0`, then reads four dwords from the word
table at context `+0x1250 + index*0x10` and writes:

```text
vector[i][component] =
    mask[i][component] & context_words[index][component]
    | base[i][component]
```

The C API reproduces that operation in
`sgx544_pds_pixel_aux_build_vector_table()` and statically asserts the
`0x24`-byte record layout. This closes the data transform that produces
`FUN_0006f080`'s vector source. It does not identify the table as a particular
GL uniform class or hardware attribute format.

The same caller populates the raw descriptor consumed by `FUN_0006f080`:

| Descriptor field | Producer in `FUN_000686a0` | Evidence limit |
|---|---|---|
| `[5]` entry count | Compiled object `+0x168` | Exact loop bound; no source maximum check found |
| `[6+i]` raw word | Stage object `+0xe8+4*i` | Value copied directly; meaning unknown |
| `[0x86+i]` selector | Stage object `+0x6c+4*i` | `0xffffffff` selects the sentinel branch; otherwise indexes the generated vector table |
| byte `0x418+i` | Low byte of `(compiled record +0x18) - 1`, where record base is compiled object `+0x4c+0x1c*i` | Truncation and source offset observed; meaning unknown |
| byte `0x498+i` | Compiled record `+0x10` maps source values `1→2`, `0→3`, `4→0`; other values assert | Exact mapping at this call path, but output field semantics unknown |
| `[0x146+i]` | Dword at compiled record `+0x14` | Copied into the mode-4 helper input; meaning unknown |

`FUN_0006bea0` invokes `FUN_00068fe0` at Ghidra `0x6c576` with `EDX=2`
and at `0x6c8fe` with `EDX=1`. In `FUN_00068fe0`, selector `1` takes the
vertex branch (`context+0x4bc`); selector `2` takes the other branch
(`context+0x4b8`). The same state function calls `FUN_000686a0` at
`0x6c5a9`, whose body reads `context+0x4b8`. These call sites fix stage
selection for these paths, although the table entries and emitted words still
do not define the full hardware PDS program.

## Data-slot allocation and merge

`FUN_0006e820` receives pointers to two counters in EAX and EDX. The assembly
at Ghidra `0x6e824..0x6e89e` shows it compares `count_a >> 1` and
`count_b >> 1`, increments the counter with the smaller row (A on a tie), and
returns a slot:

```text
slot_a(n) = (n & 1) + 4 * (n >> 1)
slot_b(n) = (n & 1) + 2 + 4 * (n >> 1)
```

It asserts that the returned slot is at most `0x5f`. For the observed call
sequence this interleaves allocated indices in increasing order. The helper
`FUN_0006e610` (`0x5e610`) computes the data span from the two counters:

```text
span_a(0) = span_b(0) = 0
span_a(n) = 4 * ((n - 1) >> 1) + ((n - 1) & 1) + 1
span_b(n) = 4 * ((n - 1) >> 1) + ((n - 1) & 1) + 3
data_span = max(span_a(count_a), span_b(count_b))
code_offset = align_up(data_span * 4, 16)
```

Three initial words are allocated first. A sentinel entry allocates one raw
word. If its low nibble is `0xf`, the helper retains that slot. A later
non-sentinel entry then replaces the retained word with
`(old & 0xfffff000) | (current & 0x00000fff)` and allocates four vector dwords.
Otherwise, a non-sentinel entry allocates its raw word followed by those four
vector dwords. This is a literal description of the observed operations; it
does not name the field as an address or an attribute format.

The helper writes selected slots and leaves unselected output bytes alone. It
does not clear the destination. The host API preserves holes and alignment-gap
bytes for the same reason.

## Observed raw code-word expressions

`FUN_0006e640` (`0x5e640`) is called from this emitter with modes 2, 4 and 5.
The expressions below reproduce the helper's observed 32-bit OR/shift logic.
`slot` is constrained to `0..95` by the observed allocator assertion.

Let `row = slot >> 2`.

| Mode | Observed expression | Output evidence |
|---:|---|---|
| 2, `slot & 2 == 0` | `(slot&1 ? 0x07000602 : 0x07000102) | row<<18 | row<<12 | field_a<<6 | field_b<<4` | `FUN_0006e640`, Ghidra entry `0x6e640` |
| 2, `slot & 2 != 0` | `(slot&1 ? 0x07000c02 : 0x07000b02) | row<<12 | field_a<<6 | (row+1)<<18 | field_b<<4` | `FUN_0006e640`, Ghidra entry `0x6e640` |
| 4, `slot & 2 == 0` | `0x07000004 | row<<18 | row<<12 | field_b<<4 | (field_a != 0 ? 0x40 : 0)` | `FUN_0006e640`, Ghidra entry `0x6e640` |
| 4, `slot & 2 != 0` | `0x07000804 | row<<12 | (row+1)<<18 | field_b<<4 | (field_a != 0 ? 0x40 : 0)` | `FUN_0006e640`, Ghidra entry `0x6e640` |
| 5 setup | `0x070001b5` for the observed call `(slot, field_a, field_b) = (0,0,0)` | Call site Ghidra `0x6f30a..0x6f314` |
| terminator | literal `0xaf000000` | Store at `FUN_0006f080` Ghidra `0x6f423` |

The parameter names `mode`, `field_a`, and `field_b` describe this host API's
inputs only. No PDS mnemonic, opcode class, source/destination bank, or
execution behavior is assigned. The OR-combined fields need not be invertible,
so this subset does not claim a semantic disassembler.

## Host implementation and validation

`include/sgx544/pds_pixel_aux.h` and `src/pds_pixel_aux.c` reproduce the
observed vector-table transform, slot placement, sentinel merge, three raw
word families and terminator. The input descriptor remains immutable; the
function returns the code offset and data write list in its result.
`tools/sgx544_inspect` does not yet expose this descriptor adapter as a CLI
file format.

`tests/host/test_pds_pixel_aux.c` checks the 36-byte vector-record layout and
mask/base transform, hand-calculated word vectors, the two-counter slot
sequence, empty/sentinel/vector entries, the merge path, untouched holes and
alignment padding, invalid selectors, bounds, capacity, and unaligned
destinations. At the Round 218 checkpoint, nine host checks passed in Release
and under UBSan. Later checks added the separate secondary-attribute and
stage-state helpers documented in
[PDS-SECONDARY-ATTRIBUTES.md](PDS-SECONDARY-ATTRIBUTES.md).

These are host tests against transcribed static formulas. No independent
captured output vector, proprietary runtime, GPU submission, physical test, or
hardware PDS decoding validates the words. The proprietary ELF and temporary
decompiler output are not included in the open source tree.
