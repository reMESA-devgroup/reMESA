# Shared vector operand fields in P5200 `libusc`

Two helpers in the P5200 compiler tell us how some operand types get packed
into USSE2 words. The useful catch is that raw types 4 and 5 only take the
observed path when a context flag is set. We know where the bits go, but
we don't know which register banks they select.

## Provenance

- Input: `libusc.so.1.12.2701748`, SHA-256
  `7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b`.
- Ghidra 12.1.4 fresh headless project:
  `SGX544-USSE2`; image base `0x10000`.
- Ghidra addresses equal ELF VAs plus `0x10000`; for example
  `FUN_00171ba0` is ELF VA `0x161ba0`, Ghidra `0x171ba0`.
- Independent checks use `i686-linux-gnu-objdump -d -M intel` against the
  same hash-pinned ELF. `CallersDossier.java` finds the shared selector and
  extension helpers under the generic operand encoders.

## Raw selector subset: `FUN_00171d40`

The helper reads the compiler operand record's raw type at `+4` and raw tag at
`+0x0c`. The parent indexes records from `instruction + 0x14` with a
`0x14`-byte stride. When the raw tag is zero, the following cases write a
two-bit selector code into the caller-supplied output field:

| Raw type | Selector code | Status |
|---:|---:|---|
| 0 | 0 | Direct observed case |
| 1 | 1 | Direct observed case |
| 2 | 2 | Direct observed case |
| 4 | 2 | Accepted only when the raw context gate is nonzero |
| 5 | 1 | Accepted only when the raw context gate is nonzero |

Raw types 3 and 7 take paths gated by additional values and callbacks. Types
6 and 8 take diagnostic paths. A nonzero raw tag has separate cases. The host
API exposes `raw_context_gate` explicitly and returns
`SGX544_UNKNOWN_ENCODING` for unmodeled conditions instead of pretending they
have a general mapping.

The output code is called `selector_code` here. Its correspondence to a
hardware register bank or any architectural register class is **unknown**.

## Extension-field placements: `FUN_00171ba0`

The function also handles a shared operand path and writes the mapped
two-bit code into one caller-selected output word:

| Raw output-slot selector | Write |
|---:|---|
| 2 | `selector_word |= selector_code << 30` |
| 3 | `selector_word |= selector_code << 28` |

Under a type-dependent gate, it additionally performs
`auxiliary_word |= raw_auxiliary`. The conditions that set that gate are not
part of the host primitive. `sgx544_vec_operand_extension_fields_insert_raw()`
therefore accepts the already-mapped selector, slot, and gate as explicit raw
inputs. No bit is called a bank, format, or architectural modifier.

The output writes are visible at ELF VAs `0x161c64–0x161c69` for slot 3 and
`0x161c90–0x161c99` for slot 2; the i386 instructions are `shl edi,0x1c` /
`or [edx],edi` and `shl edi,0x1e` / `or [edx],edi`. The optional second-word
OR is visible at `0x161c6d–0x161c75`. `FUN_00171ba0` is called from
`FUN_00171ec0` and `FUN_00172c70`, so these placements belong to a shared
operand path rather than one isolated opcode emitter.

## Implementation boundary

`src/vector.c` provides the five-case raw selector mapping and the final
extension-field insert. `tests/host/test_vector.c` checks these cases, both
output shifts, auxiliary-bit preservation, and rejected inputs. These checks
validate the copied static transforms on the host. They do not decode a whole
instruction, identify register banks, or show that the GPU accepts the word
pair. Number-field validation in `CheckAndEncodeRegisterNumber`, special raw
types, the table-gated auxiliary policy, and hardware execution remain open.
