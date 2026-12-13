# Implementation and evidence coverage

| Requirement area | Status | Evidence / implementation |
|---|---|---|
| Preserve existing Ghidra projects | Preserved | `SGX544-RE.gpr` and `.rep` were inspected read-only; no open/import/write was performed. The `.gpr` file is empty, so it is not a usable project launcher in its current state. |
| Existing SGX544 investigations | Read and reused | Earlier handoff notes and static-analysis reports informed this work. The source binaries and private analysis workspace are not included here. |
| SGX535 reMESA architecture reference | Inspected by inventory and README/source tree | Used only to identify driver layering seams. No SGX535 instruction definitions are included in this code. |
| USSE2 disassembler / encoder | Partial field helpers | PHAS, one raw fragment-codegen block, selected vector-move mode/opcode/raw-type fields, VEC4 MAD header/mask/operand/type fields, raw trailing-field transforms, unused-source masks, three pre-mapped swizzle placements, a five-entry raw operand selector subset (two context-gated), and two shared extension-word placements are implemented. A separate tool extracts 142 UniFlex compiler-input descriptors from two stripped builds; those are not hardware opcodes. Full instruction boundaries, selector maps, decode/encode, and operand-bank semantics remain unknown. |
| PDS disassembler / encoder | Partial emitter and data-prep subsets | Reproduces a sparse auxiliary emitter, pixel-path data/word emission, its caller's 0x24-byte vector-record transform, two secondary-attribute value transforms, the vertex secondary-upload reference and its auxiliary-descriptor mapping, and one two-word stage-state record. Raw words have no assigned ISA semantics; general PDS decoding, task dispatch, and the full vertex path remain unknown. |
| Register map | Partial | Two P5200 write sites plus distinct external SGX544MP/A83T candidates; public CORE_REVISION/SOFT_RESET and SGX544-header PDS clock-gate/invalidation fields. Offset delta `0x8000` and all candidate hardware effects remain unverified. |
| P5200 device heaps | Partial, static registration map | All 13 records from `SGXRegisterDevice` are represented, including TA data, tiled VPB, both Parameter Memory entries, SyncInfo, kernel heaps, USE and PDS code/data, and 2D. Public ABI layout and attribute constants provide cross-source field labels. Several ranges match the pinned rev. 115 DDK; its selected build disables tiling. P5200 live MMU mappings and program fetch remain unknown. |
| SGXKickTA parser | Partial, host-only | Parses observed count fields and 12-byte-stride three-dword arrays with max counts 32 and 4. |
| CCB parser | Partial, host-only | Parses 32-byte records into eight raw little-endian dwords and provides a field-name view for `service_address` and `cache_control`, including four public SGX544 invalidation masks cross-checked against P5200 writers. Data words 2–7 remain raw; ring capacity is 256. |
| Kernel staging parser | Partial, host-only | Parses 0x468-byte block counts and the two observed pair arrays. |
| Services `SGX_CCB_KICK` bridge parser | Partial, host-only | Parses the 0x28c-byte ARM bridge object and raw count/handle/pointer fields. Layout and service-command enum match Onda rev. 115 and Amazon rev. 112 DWARF; these are software bridge types, not GPU packets. |
| Control-stream parser | Unknown | No independent stream grammar established. |
| NIR backend | Not implemented | Capability gate returns false for all operations; there is no native instruction lowering. |
| DRM / Gallium / EGL / GBM / DMA-BUF / Wayland | Not implemented | Integration interfaces remain future work; no GPU capability is advertised. |
| Draw-command / VDM | Partial static evidence | One six-dword fragment, a computed `glDrawArrays` worker dispatch, and the per-mode `GetNumIndices` helper output are documented. The helper result is statically ORed into candidate word 0, and a host helper reproduces that word. Command class, word semantics, full VDM grammar, and runtime dispatch remain unconfirmed. |
| MMU | Partial static analysis; no driver implementation | P5200 kernel page-table and PTE findings exist in the research report; no integrated allocator or host parser is implemented here. |
| P5200 USE-program payloads | Five embedded source ranges confirmed; ISA unknown | Hash-pinned `.rodata` ranges in `libsrv_init` are linked to main/slave uKernel and state-restore loader paths. They are not decoded, executed, or included in the open-source archive. |
| P5200 PDS-program payloads | Nine embedded ranges confirmed; PDS semantics unknown | Loader paths identify uKernel, state-restore and event programs. Their source addresses, sizes and hashes are in `FIRMWARE-MAP.json`; no opcode or execution semantics are claimed. |
| Texture-state constant helper | Partial, host-only | Implements P5200 DDK 1.12's raw offset classifier and 18-dword initializer, plus separate Onda DDK 1.10 observations: its divisor differs and initializer writes 17 dwords. Raw output semantics, sampler descriptors, texture formats and hardware sampling remain unknown. |
| USP compiler output | Partial, host-only | The P5200 DDK 1.12 writer establishes the canonical magic/version/length envelope. The Onda rev. 115 consumer establishes the fixed type-1 header/count-delimited regions and framing extents for tags 2–7. Their payload semantics, a real compiler-produced sample, and transformation to uploaded USSE2 remain open. |
| ISP/TSP/DPM, Parameter Memory, surfaces and render targets | Partial static evidence; formats/state unknown | The P5200 heap map identifies TA, shared/per-context 3D Parameter, VPB tiling, and SyncInfo ranges. `libsrv_um` contains named PB grow/shrink helpers, but the only direct `SGXKickTA` call passes a zero gate argument and does not reach the worker. No PB contents, command format, ISP/TSP state, render-target format, or hardware execution is decoded. |
| Host tests | Implemented | C tests cover byte round trips, little-endian parsing, counts/bounds, truncation, the synthetic USP envelope/type-1 arrays and tags 2–7 framing, P5200 heap table IDs/ranges/non-overlap, the P5200 GLES draw-count helper across raw modes and boundaries, register evidence labels, partial PDS emitters, secondary-attribute transforms, reference packing and its composed auxiliary-data path, selected vector-field insert/extract pairs including vector-move selector fields and its 16-entry raw-type map, a raw fragment codegen block and variable tails, unused-source masks, three MAD raw type maps, VMAD header fields and 64 raw trailing-field combinations, P5200 and Onda texture-helper profiles, and negative NIR capabilities. Python tests cover USP CLI framing summaries, PDS register parsing, DWARF layouts/enums, cross-revision comparison, and the ELF32 UniFlex descriptor extractor. |
| UBSan | Passed | The same host suite passes with UndefinedBehaviorSanitizer. |
| AddressSanitizer | Host runtime failed before test entry | Combined ASan/UBSan binary stops in `sanitizer_allocator_primary64.h:131` during allocator initialization; no project-code stack is produced. |
| Physical SGX544 test | Not performed | No compatible device is available in the identified materials, and no physical acceleration is claimed. |

## Validation policy

Host tests prove only byte-parser and metadata behavior. They do not prove instruction semantics, command acceptance, kernel compatibility, GPU submission, rendering, or physical acceleration.

Round 206 adds [clear-clip VDM/PDS/USE links](3D-CLIP.md) for one identified 3D path. General control-stream grammar remains open.

Round 207 supersedes the raw-only USSE2 status for [PHAS](USSE2-PDS-STATUS.md) only. The local test confirms three entry words in a single artifact.

Round 215 adds a static candidate link from one `glDrawArrays` dispatch branch
to the six-word command writer and traces one writer input to a row-relative
queue offset. The indirect dispatch remains runtime-unverified; the writer is
not a complete VDM packet and this does not draw a triangle.

Round 216 adds the PDS auxiliary emitter codec; rounds 217–218 add the
pixel-path data/word emitter and its caller-side vector transform. Round 219
adds the secondary-attribute transforms, round 220 adds one stage-state
record producer, round 228 adds a vertex secondary-upload reference word, and
round 229 links that reference into the auxiliary descriptor and ring/kick
metadata path. These reproduce specific user-mode operations, not the general
PDS ISA, and have only host-side validation. See
[PDS-PIXEL-EMITTER.md](PDS-PIXEL-EMITTER.md) and
[PDS-SECONDARY-ATTRIBUTES.md](PDS-SECONDARY-ATTRIBUTES.md),
[PDS-STAGE-STATE.md](PDS-STAGE-STATE.md),
[LIBUSC-RETAINED-NAMES.md](LIBUSC-RETAINED-NAMES.md), and
[USSE-FRAGMENT-CODEGEN.md](USSE-FRAGMENT-CODEGEN.md).

Round 221 adds USSE helpers from P5200 `libusc` assertion residue; round 222
adds three raw operand-type maps; rounds 223–224 add selected VEC4 MAD header
and trailing raw-field transforms; rounds 225–226 add selected vector-move
mode, opcode and raw type fields; round 227 adds a raw fragment-path codegen
block. The 12-case CTest suite passes in Release and UBSan.
These host checks do not validate GPU acceptance or physical rendering.

Round 230 identifies five `libsrv_init` embedded USE-program payloads and
nine embedded PDS-program payloads through their copy sites, allocation
arguments, and loader diagnostics. Their ranges are hash-pinned in the
evidence map but their bytes are excluded from the source archive. The loader
labels do not identify the instruction encoding or prove execution. PDS
instruction semantics and runtime execution remain unknown. See
[PDS-INIT-PAYLOADS.md](PDS-INIT-PAYLOADS.md).

Round 231 names CCB words 0 and 1 from a public SGX544 kernel interface and
cross-checks both against the P5200 writer. The four public cache-control masks
also match values accumulated by the P5200 kernel. The host API retains all raw
words; meanings of words 2–7 and physical cache effects remain unknown. Release
and UBSan host suites pass 12/12, with no GPU execution.

Round 232 names the P5200 MMU and cleanup functions that OR cache-control masks
into the pending CCB field, and follows their device-data pointer to the same
`+0xa0` cell consumed by the scheduler. This remains static analysis: it does
not validate the cache effects, command-ring consumer, or a rendered triangle.

Round 233 adds host codecs for two hash-pinned P5200 `libusc` exports:
`PVRUniFlexUnpackTextureStateConstantOffset` and
`PVRUniFlexInitTextureParameters`. Fresh headless Ghidra and independent i386
disassembly agree on their operation ranges and raw outputs. Release and UBSan
host suites pass 13/13. The work does not decode a texture instruction or prove
texture sampling on hardware; descriptor meanings remain open.

Round 234 traces two shared operand helpers in `libusc`. The host code supports
five raw type-to-selector entries; types 4 and 5 require a nonzero raw context
gate. It also reproduces selector-word shifts at bits 31:30 and 29:28, with an
optional raw auxiliary-word OR supplied by the caller. This does not name
register banks or implement all context-dependent type gates. Release and
UBSan host suites pass 13/13.

Round 236 records public SGX544 PDS clock-gate and invalidation register
candidates from a pinned SGX544-specific header in a separate evidence domain.
It also records the matching public Sunxi SGX544 rev. 115 MP reset/clock path;
the clock value is supplied at runtime and the PDS reset helper is excluded
from that MP build. A hash-gated extractor reproduces the eight public register
groups and their fields. Exact metadata is tested in Release and UBSan; P5200
compatibility and hardware behavior remain unknown.

Round 237 adds the P5200 kernel's four statically registered USSE/PDS heaps and
cross-checks their base/size pairs against a preprocessed, hash-pinned public
SGX544 rev. 115 configuration. Round 238 expands this to all 13 registration
records, adds public ABI field/attribute cross-references, and compares the
other shared heap ranges. Host checks validate every captured table field and
non-overlap. The live GPU virtual mappings, dynamic PDS allocations, VPB tile
stride effects, and program fetch path remain open.

Round 240 adds a tested host reproduction of the P5200 `GetNumIndices` mode
helper and traces its output into a candidate draw worker/emitter argument.
This is command-preparation evidence; it does not identify a VDM field or
prove command consumption.

Round 242 adds an independent Amazon OMAP4470 SGX544 rev. 112 kernel artifact
with verified DWARF and symbol tables. It confirms the CCB record and ring
dimensions and exposes TA synchronization, MMU context/heap, and driver-side
shared-PB descriptor layouts. A reusable llvm-dwarfdump extractor and host
tests were added. This does not establish rev. 115 field compatibility, PTE
encoding, hardware PB format, command grammar, or physical execution.

An independent range query of the Amazon-hosted OTA matched the exact kernel
module bytes and scanned its 1377-entry central directory: no matching user
debug sidecar is present. All 11 selected SGX544 user-space shared libraries
have .gnu_debuglink sections but no .symtab or .debug sections. The kernel
module is therefore the useful DWARF source in this image; its symbols and
layouts remain revision-112 evidence.

Round 243 adds the Onda V972 SGX544 rev. 115 `pvrsrvkm.ko` as a second DWARF
source. Nine structures and the Services command enum match the Amazon rev. 112
module exactly. The host parser covers the 0x28c-byte `SGX_CCB_KICK` bridge
payload and preserves pointers and handles without dereferencing them. Static
Onda kernel disassembly confirms its CCB slot stride, service-handler lookup,
producer update, and write to register offset `0x8ac8`; this is not physical
submission or proof of a GPU-side consumer. The 12 inspected Onda PowerVR
userspace libraries have debuglink sections but no DWARF or symbol tables.
Their stripped code may still support static userspace comparisons, which is
the next investigation focus. Release and UBSan validation is recorded in the
Round 243 checkpoint.
The extractor reads signed enum values, and a host-tested comparison tool
reports matching, differing or absent layouts between saved extraction
results.
The userspace comparison found that two stripped `libusc` builds expose 142
UniFlex input-descriptor records with matching raw scalar fields and resolved
names. A hash-gated ELF32 extractor was added. The table is compiler-interface
metadata, not a USSE2/PDS opcode list. Separately modeled Onda texture helpers
preserve the DDK 1.10 behavior where it differs from P5200 DDK 1.12. A fresh
temporary Ghidra ARM analysis and `llvm-objdump` agree on the exported helper
bounds and transformations; no vendor code or full descriptor table is in
the source tree.
Static compiler-consumer analysis also confirms that descriptor word 1 bounds
a loop over `0x28`-byte records at node `+0x58` in both builds; the field keeps
its raw name because the formal descriptor definition is unavailable. Release
and UBSan CTest suites pass 20/20.

Round 244 maps the USP output envelope from the P5200 DDK 1.12 writer and the
type-1 fixed header/count arrays plus tag 2–7 framing extents from the Onda
rev. 115 GLES consumer. A host parser validates framing to terminal tag 8 and
leaves later payload semantics opaque. Release and UBSan checks use synthetic
input only; a compiler-produced sample, USSE2 upload, and physical execution
remain unknown. See
[USP-FORMAT.pt-BR.md](USP-FORMAT.md).
