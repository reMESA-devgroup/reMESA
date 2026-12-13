# SGX544 architecture evidence ledger

This document records the current implementation boundary. It separates observations in the Samsung P5200 software stack from interpretation and from hardware behavior. Static disassembly does not prove execution by a GPU.

## Target identity

| Item | Current record | Evidence level |
|---|---|---|
| GPU family | PowerVR SGX544, Series5XT (as requested by the project) | Target label |
| User-mode driver revision | `SGX544_115` | Observed filename and static reports |
| DDK build | `1.12.2701748` | String and module metadata reported in `sgx544-re/docs/INVESTIGACAO-LIBGLSLCOMPILER-SYSTEM-P5200.md`, addenda 153 onward |
| Platform | Samsung GT-P5200 Android firmware | Artifact path and investigation scope |
| Silicon stepping | Unknown | No authoritative stepping record is established |
| Physical command execution | Not demonstrated | No SGX544 device test evidence is present |

## Confirmed static command path

The accumulated report follows a static path from GLESv2 draw setup through `SGXKickTA`, the kernel kick bridge, `SGXDoKickKM`, and `SGXScheduleCCBCommand` to an MMIO write. The source report contains the corresponding per-function assembly observations; these are not runtime observations.

### SGXKickTA input arrays

The Samsung user-mode kick payload has these observed fields:

| Byte offset | Observed use | Bounds / evidence |
|---:|---|---|
| `0x30` | List-A count | Kernel bound 32 records |
| `0x34` | List-B count | Kernel bound 4 records |
| `0x38` | List-A records, 12-byte stride, three dwords copied into the kernel input | `SGXKickTA`; source report rounds 17–19 |
| `0x1b8` | List-B records, same 12-byte input stride | `SGXKickTA`; source report rounds 17–19 |
| `0x1f0` | Offset to a per-kick staging block | `SGXDoKickKM` bounds check |

The meanings of each record's three dwords are not uniform throughout the full call path. In particular, the kernel resolves the third dword through a handle lookup, then stages only the first two dwords into the device-visible block. The implementation keeps all input words raw.

### Kernel staging block

`SGXDoKickKM` validates that the per-kick block has `0x468` bytes available. The observed layout is:

| Byte offset | Observed contents |
|---:|---|
| `0x00` | Flags word, bit 0 set before scheduling |
| `0x04` | List-A count |
| `0x08` | List-B count |
| `0x348` | List-A pairs, 8-byte stride, at most 32 entries |
| `0x448` | List-B pairs, 8-byte stride, at most 4 entries |
| `0x468` | End of validated staging extent |

The parsers validate offsets, array counts, and bounds. They do not assign undocumented meanings to address/tag words.

### CCB record and submission

The kernel scheduler uses 32-byte records with eight dwords, indexes a 256-entry ring using an 8-bit producer index, commits the next index to the CCB control cell and a mirror counter, then writes `1` to register offset `0x8ac8`. The source report classifies the register's doorbell role as a high-confidence inference from its location at the submission tail. The parser exposes each record as eight raw dwords.

The class-to-command value table at device-data offset `+0x60` and the full meaning of CCB words 0–7 remain incomplete in the open description. `CCB+0x8ac8` is represented in the table as an inferred register label; no absolute physical address is claimed.

## Initialization and register observations

The report records a static write of value `1` to register offset `0x8ac0` from `SGXInitialise` and a submission-tail write of value `1` to `0x8ac8`. The former is recorded with a neutral name. The report proposes `0x8ac8` as the kick/doorbell register but does not claim a physical-device measurement. This initial implementation records only those two observed write sites; it is not a complete register map.

A public SGX544MP/A83T reference lists the related event-kick offsets at `0x0ac0/0x0ac4/0x0ac8`, which differs by `0x8000` from P5200's binary. The candidate core-relative register table and its bitfields are kept separate in [the register-map note](SGX544-REGISTER-MAP.md).

## Shader path and TBR pipeline

The user-mode report establishes a compiler interface named `GLSLCompileToUniflex`, UniPatch consumption, allocations named as vertex/fragment USSE/PDS heaps, and draw/kick data movement. A six-dword draw-command fragment and one possible `glDrawArrays` dispatch path are now documented; its exact hardware command class is still unconfirmed. PDS host support covers a sparse stage emitter, the pixel path's vector table and data/word emitter, two secondary-attribute transforms, and one two-word stage-state record. Static callers distinguish the `EDX=1` vertex branch from the `EDX=2` fragment branch in `FUN_00068fe0`. These are observed helper outputs, not a decoded PDS ISA or proven task dispatch. The full executable USSE2/PDS encoding, shader upload address and fetch, and runtime consumption of program state are not reconstructed. The complete VDM grammar, ISP/TSP/DPM behavior, parameter-buffer format, texture/surface encodings, and GPU MMU page-table contract in the implementation remain unknown.

No public register, bitfield, opcode, texture format, or hardware capability is emitted from those unknowns. Future entries must cite source artifact hash, function and coordinate system (ELF VA, Ghidra address, file offset, or section-relative offset), concrete operation, confidence, and validation method.

## SGX535 comparison boundary

| Area | SGX535 reMESA evidence | SGX544 P5200 evidence | Portability decision |
|---|---|---|---|
| Target | SGX535 revision 121 on Intel Poulsbo/Mini 12 (existing reMESA source and hardware reports) | SGX544_115, DDK 1.12.2701748, Samsung GT-P5200 binaries | Distinct target and driver build |
| Userspace/kernel seam | Open DRM/Gallium work with SGX535-specific memory, submit and lifecycle code | Static analysis of proprietary PVR Services bridge/ioctl, kernel CCB and `pvrsgx.ko` | Do not reuse ioctl, memory or submission ABI |
| Shader compiler | NIR-facing code exists in SGX535 project, with deliberately restricted supported forms | `GLSLCompileToUniflex` and UniPatch path observed; final SGX544 codegen unresolved | No SGX544 NIR lowering established |
| USSE / PDS encoding | Local SGX535 source labels the host IR/CPU encoders as candidate or symbolic and does not establish a full architectural ISA | No SGX544 instruction boundary/encoding corpus yet | Keep all SGX535 opcode, PDS, register-bank and command encoding out of SGX544 code |
| Physical rendering | SGX535 project documents physical tests on its target | No SGX544 physical execution/readback evidence | SGX535 results do not validate SGX544 |

Existing SGX535 reMESA work is useful for software architecture seams: DRM-facing device state, memory/resource lifetime, shader IR and Gallium plumbing. It does not establish SGX544 instruction encodings, register maps, command layouts, or capabilities. This SGX544 code has its own evidence table and imports no SGX535 opcode or register definition.
