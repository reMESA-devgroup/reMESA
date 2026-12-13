# GT-P5200 GLES draw preparation

## Evidence identity

The analyzed user library is ELF32 i386 little-endian
`libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
Addresses below are ELF virtual addresses. The new headless Ghidra project
maps these functions to default-space address ELF VA + `0x10000`.

## Confirmed static call path

| Source | Evidence | Observation |
|---|---|---|
| `glDrawElements`, VA `0x200e0` | Ghidra `0x300e0`, 434 instructions, 30 direct calls | Validates mode/count/index-type arguments and stages per-draw state. |
| `glDrawElements`, VA `0x202d6` | Direct call in disassembly | Calls VA `0x5b400` after draw-state checks. |
| Internal draw setup, VA `0x5b400` | Ghidra `0x6b400`, 601 instructions, 11 direct calls | Updates state and dispatches separate vertex and fragment preparation. |
| Vertex preparation, VA `0x55770` | Call at `0x5b62a`; corroborated by Ghidra direct reference `0x65770` | Called with current GLES context and an output pointer at stack `+0x44`. |
| Fragment preparation, VA `0x56570` | Call at `0x5b663`; corroborated by Ghidra direct reference `0x66570` | Same call shape as the vertex preparation path. |

Existing analysis of the callees follows separate USE allocation contexts at
GLES context offsets `+0xfc` and `+0x100`. The compiler interface and stage
objects are separate from the VDM words. This call path proves static
preparation only. It does not prove the shader programs are fetched or run.

## Index-type handling in `glDrawElements`

The entry at VA `0x200e0` receives the public API mode, count, index type and
index pointer in the i386 ABI. Instructions `0x20140..0x2014e` validate a
small mode range and compare the type with `0x1401`. The code later compares
against `0x1405` at `0x20330`, against `0x1401` at `0x20367`, and branches
through separate conversion paths. At `0x20496..0x204c3` it forms helper
arguments using the caller's index pointer and count. A separate branch at
`0x206a2..0x206b0` explicitly selects type `0x1401`.

These immediate comparisons are confirmed. Their complete transformation,
ownership and format behavior have not yet been reconstructed. Do not assume
that the synthetic three-dword index fixture in `INDEPENDENT-TRIANGLE.md`
matches a GPU buffer format.

## Six-dword draw-command fragment (VDM candidate)

The six-dword writer at ELF VA `0x5bea0` is not a direct callee of draw-state
setup `0x5b400`. A separate `glDrawArrays` worker reaches it through a
computed dispatch:

| ELF VA | Ghidra address | Evidence | Observation |
|---|---:|---|---|
| `0x1ff39` | `0x2ff39` | Instruction in `glDrawArrays` | Calls through `%eax`; preceding branches load candidate worker addresses, including `0x1f6c0`. |
| `0x1f7db` | `0x2f7db` | Direct call in worker `0x1f6c0` | Calls the six-dword writer at `0x5bea0`. |
| `0x1f8ba` | `0x2f8ba` | Tail jump in worker `0x1f6c0` | Alternate path also transfers control to `0x5bea0`. |

The headless call-reference dossier found a computed-call reference from
`glDrawArrays` at Ghidra `0x2ff39` to worker `0x2f6c0`. Its four possible
computed targets include `0x2f6c0`; the disassembly also shows literal
`0x1f6c0` loaded into `%eax` on one branch. This establishes a static route
through one dispatch case, but not which branch a particular runtime draw
selects. Ghidra reports 13 incoming call references to the writer, including
workers `0x2f6c0` and `0x2ecc0`. The latter has computed-call references from
`0x30910` and `0x30ec0`; no specific `glDrawElements` execution is inferred
from those references. The `glDrawElements` path proven above still reaches
`0x5b400`, whose direct-call list excludes the writer.

### `GetNumIndices` helper result reaches the candidate worker

At ELF VA `0x1fd70`, `glDrawArrays` passes raw mode in `EAX` and requested
count in `EDX` to the helper at `0x1c990`. The result is copied into `ECX`,
then supplied as one argument to the computed dispatch at `0x1ff39`. In the
candidate worker `0x1f6c0`, that value is later passed as the six-dword
emitter's fourth argument at `0x1f7db`. The writer ORs that argument with
`0x81c00000` and the mode-indexed selector dword when it builds word 0
(`0x5c060..0x5c06f`). For this candidate path, the observed word is therefore
`0x81c00000 | selector_bits[mode] | GetNumIndices(mode, count)`.

The arithmetic selected for each raw mode is recorded in
[GL-DRAW-COUNT.md](GL-DRAW-COUNT.md) and implemented in
`sgx544_p5200_draw_count_helper()`. This closes one host-side data-flow link
from the public draw inputs into word 0 of the candidate emitter. A host helper
can reproduce this candidate word, but the output's hardware meaning, the
command's hardware class, and runtime worker selection remain unknown.

### Newly traced input to word 4

At ELF VA `0x5cca3`, the writer calls helper `0xcaa0` with the output slot,
the row table at `context+0x1b20`, the cursor returned by the row reservation,
and row index `3`. The helper selects `rows[3]`, checks the cursor's upper
bound against the row base plus capacity (no separate lower-bound test is
visible), then stores:

```text
cursor - row_base + row_offset_base
```

The returned value is written to `context+0x14e4` at `0x5ccd5`. Therefore,
word 4 consumes a row-relative queue offset shifted right by four, ORed with an
additional stack value. It is not itself a GPU virtual address. This
interpretation is supported by the helper's instructions and the row-table
call shape; the exact hardware meaning of the resulting word remains unknown.
Word 5 reads the dword at `+4` of the object pointer loaded through
`*(*(context+0x1504)+0x134)` at `0x5ccdb`. When that pointer is null, the same
function calls `calloc(1, 0xdf8)` at `0x5c989` and stores the returned pointer
at `+0x134` of the object at `context+0x1504` (`0x5c9a5`). The ELF relocation
at `0x5c989` is `R_386_PC32 calloc`. This confirms the host-side allocation
source for the object; the dword at its `+4` and any later writers to that
field remain unknown. Its neighboring pointer field at `+0x130` has a
separate null path that calls `calloc(1, 0xeac)` at `0x5ce8a` and stores the
result at `0x5cea6`. The evidence establishes two host allocations with
different sizes; it does not establish the payload formats or GPU use.

### Evidence confidence and validation

| Finding | Confidence | Validation and limit |
|---|---|---|
| `glDrawArrays` has a computed-call reference to worker `0x1f6c0`; that worker calls or tail-jumps to `0x5bea0` | High for the static references and instruction targets; runtime branch selection unverified | Re-read the hash-pinned ELF disassembly and ran `CallersDossier.java` / `FunctionDossier.java` in headless Ghidra. No device trace was collected. |
| Candidate word 0 ORs the `GetNumIndices` result, mode selector bits and `0x81c00000` | High for the candidate worker path's data flow and writer instructions; runtime target selection remains unverified | Followed the result from `0x1fd74` through the computed call and worker `0x1f6c0` into writer arg 3, then checked the stores at `0x5c060..0x5c06f`. No VDM field meaning is assigned. |
| `context+0x14e4` receives a row-relative offset from `rows[3]` | High for the helper formula and caller argument flow; hardware meaning of the packed result unknown | Checked the caller's argument stores and helper `0xcaa0` loads, bound check, subtract/add and output store in the same ELF; corroborated the helper's other row-table users. No address was compared with GPU memory. |
| `context+0x14e8` comes from the dword at `+4` of a host object loaded through `*(*(context+0x1504)+0x134)` | High for the observed load chain and the paired `calloc` null paths (`0xdf8` at `0x5c989`, `0xeac` at `0x5ce8a`); the field's later writers and meaning are unknown | Followed register/stack data flow and checked `readelf -rW` relocations `0x5c989` and `0x5ce8a` to `calloc`. No semantic label is assigned to `+4`. |

These links improve the static draw-path map. They do not establish this
fragment's exact hardware command class, identify the full VDM grammar, or
pair the fragment with a particular CCB record. The six words are not a full
draw stream, and no submit operation is provided by this repository.

## Validation and limits

Static Ghidra analysis succeeded for the P5200 GLESv2 binary. Sixty-eight
external symbols remain unresolved in the standalone import. Local host tests
cover byte parsers and selected field transforms. They do not validate GL
argument behavior, PDS attribute fetch, render-target state, GPU memory
mapping, kernel submission, synchronization or physical pixels.

The reusable `CallersDossier.java` and `FunctionDossier.java` scripts report
direct call instructions separately from Ghidra computed-call references.
Computed references are candidate targets from static analysis, not observed
runtime dispatch.
