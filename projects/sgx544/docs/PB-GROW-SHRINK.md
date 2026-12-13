# P5200 Parameter Buffer grow/shrink path

This note follows the static Parameter Buffer (PB) helpers in the P5200
user-mode services library. It records the helper logic and a call-site guard
that limits what can be claimed about normal `SGXKickTA` execution.

## Evidence and coordinates

- Artifact: `libsrv_um.so.1.12.2701748`, SHA-256
  `ccafe90d1be3b8d8b20bfdd1c2baeeace51cd4c1d4e8ae4e07e78af8590a7053`.
- Format: ELF32 i386, little-endian. Coordinates below are ELF virtual
  addresses; for the inspected first load segment they also equal file
  offsets.
- Independent decode: `llvm-objdump -d --triple=i386-linux-gnu -j .text` on
  the hash-pinned library, cross-checked against
  `artifacts/dis/libsrv_um.dis` (SHA-256
  `1e69320a659a69bf7d837a612360e336098abcb2fc7933e6189240d8208f429e`).
- Reproduce the hash-gated call-site and branch checks with:

  ```sh
  python3 tools/p5200_pb_path_probe.py /path/to/libsrv_um.so.1.12.2701748
  ```

  The tool invokes LLVM objdump, checks the complete direct-call census for
  these helpers, verifies the argument and branch instructions, and emits a
  JSON report. It neither runs nor packages the vendor library.
- The P5200 heap IDs and names referenced below are in the separate
  [`SGXRegisterDevice` heap map](P5200-HEAP-MAP.md).

## Static call path

`SGXKickTA` contains one direct call to the `HandlePBGrowShrink` helper, at
`0x13c57`. The instructions immediately before the call load `a0` from
`[ESP+0xc40]`, load `a1` from `[ESP+0x48]`, clear `EAX`, then place `a1`, zero,
and `a0` in the three stack argument slots. Thus this call passes `a2 = 0`.

The helper at `0x16200` checks the context pointer and its `+0x64` field. It
then compares its third argument at `[ESP+0x38]` with zero; equality returns
directly. Only when that argument is nonzero and the context flags at offset
`+0` have no bits in mask `0x240` does it call the worker at `0x15b00`.
Therefore, the identified direct `SGXKickTA` call returns from the wrapper
without reaching the worker.

The helper named by its diagnostic strings as `PBGrowShrinkComplete` is called
at `0x14053` on the successful submission path, after an internal submit call
returns zero. At `0x162a0` it checks the same context `+0x64` field and tests
flag bit `0x40`. If the bit is clear it returns without changing the list. If
set, the code ANDs the flags with `0xffffff9f` (clearing bits `0x20` and
`0x40`), relinks nodes using fields at `+0x1c/+0x20`,
rotates pointers at `+0x30/+0x34/+0x38`, and clears two pointer fields.

The direct call census in `.text` finds one call to `HandlePBGrowShrink`, one
call from that helper to the worker, and one call to `PBGrowShrinkComplete`.
The only direct wrapper call supplies the zero argument described above. This
is a static call-graph result; it cannot rule out indirect entry, external
state changes, or other execution configurations.

## Worker observations

The worker at `0x15b00` has error strings naming `GrowPerContextPB` and
`CreatePBBlock`. Its observed operations include:

- Clears a dword at context `+0x48`.
- Compares the raw dword at `+0x4c` against
  `([+0x08] << 12) + [+0x50]`. If the comparison branches to `0x15ce0`, it ORs
  `0x200` into the context flags and returns zero.
- Calls an internal information helper at `0xb2d0`, then walks the returned
  array with a `0x18`-byte stride. For each entry it masks the first dword with
  `0x00ffffff` and branches on values 9, 10, and 3.
- Calls helpers at `0x15860` and `0x155f0`. It packs 16-bit values into dwords
  using a left shift by 16 and a low-half value, and ORs `0xffff` into the
  final dword of the observed list.
- On its success path, increments context `+0x54` and ORs `0x40` into the
  context flags. `PBGrowShrinkComplete` tests that same bit.

The worker's selector values 9 and 10 equal the low 24 bits of the registered
P5200 IDs `0x07000009` (`Shared 3DParameters`) and `0x0700000a`
(`Percontext 3DParameters`). Value 3 likewise matches the suffix of
`0x07000003` (`KernelData`). This is strong evidence that the array entries
carry heap-related selectors, but the array's full structure and the actions
for each selector remain undecoded.

## Interpretation and open questions

**Confirmed statically:** the named helper strings, call locations, exact
zero third argument at the only direct `SGXKickTA` wrapper call, the wrapper's
branch conditions, the `0x18` array stride, the raw selector comparisons,
the list-word transforms, the worker's `0x40` flag write, and the completion
helper's `0x40` test and pointer relinking.

**Strong interpretation:** these helpers manage Parameter Buffer growth or
shrink work for per-context 3D parameters. The names, selector values, and
heap table support that reading. The direct call gate means the observed
normal `SGXKickTA` call does not execute the worker; the completion helper
also returns when its pending flag is clear. No static evidence here proves
that a grow or shrink operation occurs during an ordinary draw.

**Still unknown:** the full `0xb2d0`, `0x15860`, and `0x155f0` contracts; the
0x18-byte entry layout; the meaning of context fields `+0x08/+0x48/+0x4c/
+0x50/+0x54/+0x60/+0x64`; the actual allocation/free operations that update
the PB heaps; whether any indirect caller reaches the worker; the firmware's
consumption of PB contents; and the relationship between these helpers and
the VDM/TA parameter stream.

**Validation:** the relevant ranges were independently disassembled from the
hash-pinned P5200 library and matched to the retained disassembly; the heap
selector values were compared with the separately decoded P5200 kernel table.
No device memory was read, no kick was submitted, and no physical rendering
was performed.
