# P5200 microkernel payloads embedded in `libsrv_init`

This note records five USE-program byte ranges that the Samsung P5200
initialization library copies into device memory: the main and slave uKernel
payloads plus three named state-restore programs. It does not decode the
payloads or claim that the GPU executed them.

## Source and coordinates

| Item | Value |
|---|---|
| Source artifact | `libsrv_init.so.1.12.2701748` from the local P5200 firmware extraction |
| SHA-256 | `e1ec4288c01520aca8d590339220b5b33f8f1f4ddd57b517dd35e52a192e6c78` |
| Format | ELF32, i386, little-endian; shared object |
| `.rodata` | ELF VA `0x4a20`, file offset `0x4a20`, size `0x1b9d9` |
| Ghidra mapping | This import places the examined ELF VAs at Ghidra address `VA + 0x10000` |

The ranges below lie in `.rodata`; their file offsets equal their ELF VAs for
this artifact. The original vendor library and extracted payload bytes are
not part of this open source tree.

## Confirmed static copies

| Loader path | Source VA / file offset | Size | Payload SHA-256 | Evidence |
|---|---:|---:|---|---|
| `SetupuKernel`, diagnostic label `SGX ukernel` | `0x8aa0` | `0x17818` bytes | `131d909f4f0360e44fcc68f7065214618c7b600dce28bd3c352211c2a29fea35` | Ghidra `FUN_00011320`, `0x11999–0x119e3`; ELF VA `0x1999–0x19e3` |
| `LoadSlaveuKernel`, diagnostic label `slave uKernel` | `0x57a0` | `0x2d80` bytes | `51ec922c46c574ccb3c1045c5f59abbcf564816d35f283bac3fc10b1668b59cd` | Ghidra `FUN_00011320`, `0x11aa0–0x11c05`; ELF VA `0x1aa0–0x1c05` |
| `LoadCtxSwitchStateTermProgram` | `0x8580` | `0x120` bytes | `8003f8f7096609935d8338f3fb89e2466ef708ba0b95e9ee2f54f1899b4c17bb` | Ghidra `0x120ee`; ELF VA `0x20ee`; diagnostic says USE program |
| `LoadTAStateRestoreProgram` | `0x86c0` | `0x78` bytes | `6385c999ebdd1ec8892d35a4e45e0eef64abf67cb2f9f05497907d3fc1448ad3` | Ghidra `0x123f8`; ELF VA `0x23f8`; diagnostic says USE program |
| `LoadSARestoreProgram` | `0x876c` | `0x10` bytes | `74c3e748098b2bb8929d17726a235565ab9d36ace0bd4897604ecc6e1847cece` | Ghidra `0x1264d`; ELF VA `0x264d`; diagnostic says USE program |

For the first range, the loader calls `PVRSRVAllocDeviceMem` with size
`0x17818`, flags `9`, and alignment `8` (Ghidra `0x1198d–0x119b0`). It then
checks the allocation's device-address field at `+8` with mask `0x7fffff`
(`0x119bd–0x119c8`) and calls `PVRSRVMemCopy(destination, 0x8aa0, 0x17818)`
(`0x119ce–0x119e3`). The nearby error path supplies the diagnostic string
`SetupuKernel : Failed to allocate 0x%x bytes for %s USE program` with the
label `SGX ukernel` (`0x11bad–0x11bdc`).

For the second range, the loader allocates `0x2d80` bytes with flags `9` and
alignment `8`, storing its allocation result through the initialization
structure at `+0x94` (Ghidra `0x11a7e–0x11abd`). The success branch calls
`PVRSRVMemCopy(destination, 0x57a0, 0x2d80)` (`0x11be6–0x11c05`). Its failure
path uses the string `LoadSlaveuKernel : Failed to allocate USE program`
(`0x11aca–0x11ae9`).

The evidence establishes that these ranges are embedded USE-program payloads
selected by named P5200 initialization paths and copied to device-memory
allocations. It does not establish their instruction boundaries, exact ISA
revision, entry points, command-ring reader, or runtime behavior. Their first
bytes are recorded only as raw bytes by `FIRMWARE-MAP.json`; no disassembler
has identified valid instructions. No firmware was executed and no GPU was
submitted work during this analysis.

## Provenance and validation

- `readelf -S` places both ranges inside `.rodata`; `readelf -l` confirms a
  loadable ELF segment covers that section.
- `i686-linux-gnu-objdump -d` independently confirms the allocation arguments,
  constants, copy calls, and diagnostic-path labels.
- A read-only Ghidra 12.1.4 project under
  `SGX544-Init-Analysis` confirms the same
  instruction flow. It is a new project and did not modify the original
  Ghidra projects.
- `python3 tools/firmware_map.py <path-to-libsrv_init.so>` checks the source
  ELF hash and each discovered range hash, then emits the annotated entries
  in the `use_programs` array of `FIRMWARE-MAP.json`.

## Still unknown

- Whether the payload instruction encoding is SGX544 USSE2 or another
  firmware-specific representation.
- How the payloads are started and which one consumes a submitted CCB or
  user-mode command ring.
- The firmware-side command and control stream grammar, interrupt/fence
  behavior, and any silicon-revision differences.
- Whether either payload has executed successfully on physical SGX544
  hardware.
