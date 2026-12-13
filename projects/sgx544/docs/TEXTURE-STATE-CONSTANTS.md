# P5200 texture-state constant helpers

This note records two exported helpers from the Samsung P5200 `libusc` binary.
It documents their compiler-side byte behavior; it does not decode a USSE2
texture instruction, a PDS program, or the SGX544 texture descriptor.

## Provenance and method

| Item | Evidence |
|---|---|
| Input | `libusc.so.1.12.2701748`, SHA-256 `7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b` |
| Format | ELF32 i386, little-endian |
| Ghidra | 12.1.4 headless, separate fresh project; image base `0x10000` |
| Exports | `readelf -Ws` gives ELF VAs/sizes; `ProgramMapDossier.java` confirms the `+0x10000` Ghidra mapping and exact function boundaries |
| Independent check | `i686-linux-gnu-objdump -d -M intel` over both routines agrees with the decompiler's stores, divides, comparisons, and branches |
| Caller search | `CallersDossier.java` finds no in-library call references to the unpack helper. Its external caller and runtime use are unknown. |

The original Ghidra projects were not edited. The new database and the Samsung
binary are not part of the source archive. The host implementation below was
written from the observed operations; it contains no copied vendor code.

## `PVRUniFlexUnpackTextureStateConstantOffset`

The symbol is at ELF VA `0x12b940`, size 281 bytes; its Ghidra entry is
`0x13b940`. The name identifies this as a texture-state constant-offset
helper, but the available binary does not establish the meanings of its input
parameter or four output words. The open API therefore calls them raw fields.

Let `p` be the first raw parameter, `o` the raw offset, and use 32-bit
unsigned arithmetic:

```text
extent = p * 4
period = extent + 12
group  = o / period
r      = o % period
```

The function writes `group` on every non-trapping path and classifies `r`:

| Condition | Raw class | Other output writes |
|---|---:|---|
| `r < extent` | 0 | selector = `(r / p) & 3`; auxiliary = `r % p` |
| `r < extent + 4` | 1 | selector = `r & 3` |
| `r == extent + 4` | 2 | none |
| `r == extent + 5` | 3 | none |
| `r == extent + 6` | 4 | none |
| `r == extent + 7` | 5 | none |
| `r < extent + 8` or `period <= r` after the earlier cases | 7 | none |
| otherwise | 6 | auxiliary = `r & 3` |

Fields omitted from a row are left untouched by the vendor function; the host
helper preserves that behavior. The class-7 branch is present in the code, but
under the exact 32-bit arithmetic it is unreachable when the divisor is
nonzero. To see this, let `E = p*4` modulo 2^32. If `E <= 0xfffffff3`, then
`period = E + 12` and classes 0–6 partition every possible remainder. If
`E >= 0xfffffff4`, the 32-bit `period` wraps to at most 7; every remainder is
then less than `E` and takes class 0. This is a mathematical consequence of
the observed operations, not a hardware semantic. The host keeps the branch
for source-shape fidelity, but valid inputs do not exercise it.

The arithmetic can make `period` zero for some 32-bit inputs, which would
fault at the original divide. The host API returns `SGX544_INVALID_LAYOUT`
without changing its output in that case. A zero raw parameter is supported:
the class-0 branch cannot be entered, so no divide by that parameter occurs.

## `PVRUniFlexInitTextureParameters`

The symbol is at ELF VA `0x12ba60`, size 130 bytes; its Ghidra entry is
`0x13ba60`. It writes 18 dwords (a `0x48`-byte prefix). The raw defaults are:

| Byte offset | Value | Byte offset | Value |
|---:|---:|---:|---:|
| `0x00` | `0x00000000` | `0x24` | `0x00000000` |
| `0x04` | `0x00000001` | `0x28` | `0x00000000` |
| `0x08` | `0x00000001` | `0x2c` | `0x00000000` |
| `0x0c` | `0x00000001` | `0x30` | `0x00000001` |
| `0x10` | `0x00000001` | `0x34` | `0x00000001` |
| `0x14` | `0x00000688` | `0x38` | `0x00000002` |
| `0x18` | `0x00000000` | `0x3c` | `0x00000008` |
| `0x1c` | `0x00000004` | `0x40` | `0x00000000` |
| `0x20` | `0xffffffff` | `0x44` | `0x00000000` |

These are observed initialization values, not names for sampler modes, texture
formats, channels, or hardware registers.

## Host tools and limits

`include/sgx544/texture_state.h` and `src/texture_state.c` provide the raw
decomposition and default initialization. `tests/host/test_texture_state.c`
checks the observed classes, quotient, conditional output preservation,
initialization footprint, and invalid divide-by-zero input. Release and UBSan
tests validate this host implementation against the static observations; they
do not validate a GPU texture fetch.

Still unknown: the external caller, semantic names for the four raw outputs,
the texture/sampler descriptor layout, texture formats and swizzles, and how
these helpers relate to PDS dispatch or USSE2 sampling instructions.

The separate Onda V972 rev. 115 / DDK 1.10 `libusc` build exports helpers with
the same names but a different offset divisor and a 17-word texture-parameter
initializer. The project implements those observations under separate
`sgx544_onda_v972_*` APIs. See the [Onda cross-revision and userspace note](ONDA-V972-REV115-DWARF.pt-BR.md);
the P5200 behavior above remains tied to its hash-pinned DDK 1.12 binary.
