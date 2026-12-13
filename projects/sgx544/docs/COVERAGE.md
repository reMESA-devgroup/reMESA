# What we can reproduce on the host

This table follows the separate research archive. Newer helpers listed here
are not part of this documentation-only update.

| Area | Status | Evidence / implementation |
|---|---|---|
| Existing SGX544 investigations | Read and reused | Earlier handoff notes and static-analysis reports informed this work. The source binaries and private analysis workspace are not included here. |
| SGX535 reMESA architecture reference | Inspected by inventory and README/source tree | Used only to identify driver layering seams. No SGX535 instruction definitions are included in this code. |
| USSE2 disassembler / encoder | Incomplete | Byte-preserving `.byte` serializer exists; instruction decode/encode unknown. |
| PDS disassembler / encoder | Partial emitter and data-prep subsets | Reproduces a sparse auxiliary emitter, pixel-path data/word emission, its caller's 0x24-byte vector-record transform, two secondary-attribute value transforms, and one two-word stage-state record. Raw words have no assigned ISA semantics; general PDS decoding, task dispatch, and the full vertex path remain unknown. |
| Register map | Partial | Two P5200 write sites plus distinct external SGX544MP/A83T candidate entries and public CORE_REVISION/SOFT_RESET bitfields. Offset delta `0x8000` remains unexplained. |
| SGXKickTA parser | Partial, host-only | Parses observed count fields and 12-byte-stride three-dword arrays with max counts 32 and 4. |
| CCB parser | Partial, host-only | Parses consecutive 32-byte records into eight raw little-endian dwords; ring capacity bound 256 from static report. |
| Kernel staging parser | Partial, host-only | Parses 0x468-byte block counts and the two observed pair arrays. |
| Control-stream parser | Unknown | No independent stream grammar established. |
| NIR backend | Not implemented | Capability gate returns false for all operations; there is no native instruction lowering. |
| DRM / Gallium / EGL / GBM / DMA-BUF / Wayland | Not implemented | Integration interfaces remain future work; no GPU capability is advertised. |
| Draw-command / VDM | Partial static evidence | One six-dword fragment and a possible `glDrawArrays` dispatch path are documented; command class and full grammar remain unconfirmed. |
| MMU | Partial static analysis; no driver implementation | P5200 kernel page-table and PTE findings exist in the research report; no integrated allocator or host parser is implemented here. |
| ISP/TSP/DPM, Parameter Memory, textures, surfaces and render targets | Unknown | No evidence-backed formats or complete pipeline state are implemented. |
| Host tests | Implemented | C tests cover byte round trips, little-endian parsing, counts/bounds, truncation, register evidence labels, both partial PDS emitters, secondary-attribute transforms, and negative NIR capabilities. |
| UBSan | Passed | The same host suite passes with UndefinedBehaviorSanitizer. |
| AddressSanitizer | Host runtime failed before test entry | Combined ASan/UBSan binary stops in `sanitizer_allocator_primary64.h:131` during allocator initialization; no project-code stack is produced. |
| Physical SGX544 test | Not performed | No compatible device is available in the identified materials, and no physical acceleration is claimed. |

## Validation policy

The host tests check what the tools pack and parse. They never submit a job, so they cannot tell us whether the GPU accepts those words.

Round 206 adds [clear-clip VDM/PDS/USE links](3D-CLIP.md) for one identified 3D path. General control-stream grammar remains open.

Round 207 supersedes the raw-only USSE2 status for [PHAS](USSE2-PDS-STATUS.md) only. The local test confirms three entry words in a single artifact.

Round 215 adds a static candidate link from one `glDrawArrays` dispatch branch
to the six-word command writer and traces one writer input to a row-relative
queue offset. The indirect dispatch remains runtime-unverified; the writer is
not a complete VDM packet and this does not draw a triangle.

Round 216 adds the PDS auxiliary emitter codec; rounds 217–218 add the
pixel-path data/word emitter and its caller-side vector transform. Round 219
adds the secondary-attribute transforms, and round 220 adds one stage-state
record producer. These reproduce specific user-mode operations, not the
general PDS ISA, and have only host-side validation. See
[PDS-PIXEL-EMITTER.md](PDS-PIXEL-EMITTER.md) and
[PDS-SECONDARY-ATTRIBUTES.md](PDS-SECONDARY-ATTRIBUTES.md) and
[PDS-STAGE-STATE.md](PDS-STAGE-STATE.md).
