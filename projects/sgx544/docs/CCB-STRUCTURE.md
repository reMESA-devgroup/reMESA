# SGX544 CCB command record

This note names two fields in the P5200 command record using a public SGX544
kernel interface, then checks them against the P5200 kernel writer. The parser
still preserves all eight words; meanings for the remaining six data words
are not assigned.

## Evidence sources

| Source | Identity | Use |
|---|---|---|
| P5200 kernel module | `pvrsgx.ko`, SHA-256 `aa0320a5ba477d5e4d394f74f1f16e71fc1a91921f170f768ff267422923072d` | Local disassembly of `SGXScheduleCCBCommand` in `.text` |
| Public SGX544 kernel header | `embed-3d/BPI-M3-PVR-SGX`, commit `aca2e4b264643363187950adb8954cd0587aa2b7`, `linux-sunxi/drivers/gpu/pvr/eurasia_km/services4/include/sgx_mkif_km.h`, SHA-256 `181d7f21bf0ec78022b43b988c9ea49714d4843b79d3d3ed6a944344807ed5db` | Declares `SGXMKIF_COMMAND`, a 32-byte record with eight 32-bit words |

The public header is marked dual MIT/GPLv2. No source text from it is copied
into this project; it supplies field names for the evidence-backed view. The
header is from the BPI-M3 integration, so the P5200 disassembly is used as the
independent cross-check for this target.

An Amazon Fire SGX544 rev. 112 kernel module now supplies a third static
cross-check. Its DWARF describes SGXMKIF_COMMAND as 0x20 bytes, with the same
service address, cache-control, and six-data-word fields, and describes a
PVRSRV_SGX_KERNEL_CCB containing 256 entries. The module identity and limits
are recorded in [AMAZON-REV112-DWARF.pt-BR.md](AMAZON-REV112-DWARF.pt-BR.md).
This confirms the software structure across the two observed integrations;
it does not assign meanings to data words 2–7 or prove GPU consumption.

The Onda V972 SGX544 rev. 115 kernel module adds an independent DWARF
cross-check. Its `_SGXMKIF_COMMAND_`, 256-entry kernel ring, TA shared block,
MMU context/heap, and shared-PB stub layouts match the Amazon rev. 112 module;
its `_SGX_CCB_KICK_` layout and `_SGXMKIF_CMD_TYPE_` enum also match exactly.
The Onda module's `SGXScheduleCCBCommand` independently shows a 32-byte slot
stride, service-table lookup at the device-data `+0x60` region, and a
submission-tail write at offset `0x8ac8`. Details, hashes and coordinate
limits are in [ONDA-V972-REV115-DWARF.pt-BR.md](ONDA-V972-REV115-DWARF.pt-BR.md).
This evidence confirms a software submission path, not firmware consumption
or physical execution.

## Record layout

| Byte offset | Word | Field name | Evidence and confidence |
|---:|---:|---|---|
| `0x00` | 0 | `service_address` | The public SGX544 header names `ui32ServiceAddress` and describes it as a USE command handler address. P5200 `SGXScheduleCCBCommand` copies eight words into a 32-byte slot, then overwrites word 0 with a value loaded from the per-device service-address table at `device_data+0x60+class*4` (`.text+0x2bbdf–0x2bbe9`). **Confirmed cross-source field identity.** |
| `0x04` | 1 | `cache_control` | The public header names `ui32CacheControl` and defines four `SGXMKIF_CC_INVAL_*` bits. P5200 copies the source second word to slot `+4` (`.text+0x2bb95–0x2bb98`); the scheduler moves a pending value from `device_data+0xa0` into that source word and clears the cell (`.text+0x2bb71–0x2bb84`). P5200 code ORs masks `0x4`, `0x5`, `0x6` and `0xc` into that pending cell; named MMU and cleanup call sites are listed below. These values match combinations of the public BIF/data invalidation flags. **Field and mask names are confirmed by the public interface and cross-checked against P5200 data flow.** Hardware effects on P5200 have not been physically measured. |
| `0x08–0x1f` | 2–7 | `data[6]` | The public header declares six data words. P5200 copies source words to these offsets (`.text+0x2bb9b–0x2bbbc`). Their per-command meanings remain unknown. |

The public header declares `asCommands[256]`; the P5200 scheduler uses a
`0x20`-byte stride and an 8-bit producer index, matching 256 command slots.
The public control structure calls its cells byte offsets aligned to 16
bytes, while the inspected P5200 path updates an 8-bit index. Do not assume
the control-cell unit is identical across these integrations without tracing
its exact allocation and consumers.

## Cache-control mask names

| Mask | Public SGX544 interface name | P5200 evidence |
|---:|---|---|
| `0x1` | `BIF_PT` | Included in P5200 accumulated mask `0x5` |
| `0x2` | `BIF_PD` | Included in P5200 accumulated mask `0x6` |
| `0x4` | `BIF_SL` | P5200 ORs `0x4` in `MMU_Alloc`, `0x6` in `MMU_InsertHeap` and `MMU_Alloc`, `0x5` in `MMU_MapScatter` and `MMU_UnmapPages`, and `0xc` in `SGXCleanupRequest` into pending `device_data+0xa0` |
| `0x8` | `DATA` | Included in P5200 accumulated mask `0xc` |

P5200 sites are `SGXCleanupRequest` (`orl $0xc,0xa0(%ebx)` at
`.text+0x2c37b`), `MMU_InsertHeap` (`orl $0x6,0xa0(%eax)` at
`.text+0x2eb75`), `MMU_Alloc` (`orl $0x4` at `.text+0x2f022` and
`orl $0x6` at `.text+0x2f2e6`), `MMU_MapScatter` (`orl $0x5` at
`.text+0x2f768`), and `MMU_UnmapPages` (`orl $0x5` at `.text+0x2ff90`).
At the MMU sites, the disassembly loads the device-data pointer from the
context's `+0x1010` field before accessing `+0xa0`; `SGXScheduleCCBCommand`
consumes the same device-data `+0xa0` cell. This confirms the shared pending
cell at the static data-flow level. The public names support interpreting the
word as an invalidation mask. Exact hardware cache/TLB effects and required
ordering still need hardware or revision-matched firmware validation. Earlier notes called `+0xa0` a
“priority latch” based on its set-and-consume pattern; that provisional label
is superseded by this field cross-check.

## Host API

`sgx544_parse_ccb_records()` continues to return each record's raw eight
little-endian words. `sgx544_ccb_record_view()` names words 0 and 1 and copies
words 2–7 into `data[6]`; it does not transform or discard the raw record.
The host test checks both the raw parse and this view. It cannot validate the
GPU's consumption of a CCB record.

## Remaining unknowns

- Meanings and valid values for each `data[6]` word for TA/3D kicks.
- Complete mapping from service-address table classes to firmware handlers.
- Cache-control bit behavior on the P5200 revision.
- CCB control-cell producer/consumer units and firmware read behavior.
- Physical completion, interrupt and fence behavior.
