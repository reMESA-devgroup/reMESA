# SGX544 static analysis, round 205: render-context registration bridge

## Scope and inputs

This note records a static cross-check of the user-mode render-context setup and its kernel bridge. No vendor binary was executed and no GPU command was submitted.

| Artifact | SHA-256 | Coordinate system |
|---|---|---|
| `libsrv_um.so.1.12.2701748` | `ccafe90d1be3b8d8b20bfdd1c2baeeace51cd4c1d4e8ae4e07e78af8590a7053` | ELF32 i386; user-function references below are ELF VAs unless explicitly labeled Ghidra. |
| `pvrsgx.ko` | `aa0320a5ba477d5e4d394f74f1f16e71fc1a91921f170f768ff267422923072d` | ELF32 i386 relocatable module; kernel references below are `.text+offset` unless explicitly labeled Ghidra. |
| Existing disassembly extracts | `libsrv_um.dis`: `1e69320a659a69bf7d837a612360e336098abcb2fc7933e6189240d8208f429e`; `pvrsgx.dis`: `59ca4e16038351c14d49b199d060286fc6c9dd48c254a8ebbb9d82c8722f9535` | Generated disassembly used for instruction-level coordinates. |

## Confirmed static path

1. In `libsrv_um.dis`, `SGXCreateRenderContext` starts at ELF VA `0x164f0`. At `0x16ef7..0x16f0e`, it prepares a call to ELF VA `0xeb30`; the argument setup includes a pointer `EBX+0x3c`, an input-size value `0x58`, a page-directory patch offset `8`, an input pointer from stack `+0x34`, and a pointer `EBX+0x10`. These are observed argument values and addresses; this note does not assign semantic names to each word of the `0x58`-byte region.
2. The helper beginning at ELF VA `0xeb30` sets ioctl value `0xc01c6769` at `0xeb84`. Its setup at `0xeb74..0xeb98` passes sizes `0x18` and `0x0c` and two local-buffer addresses to the common bridge call at `0xeba7`. This confirms that the user path reaches ioctl `0xc01c6769`; the C structure definitions are not fully recovered here.
3. The P5200 kernel bridge registration table associates id `0x69` with handler `.text+0x24e60` (round 204 evidence). A fresh Ghidra headless analysis of `pvrsgx.ko` maps that handler to Ghidra address `0x34e80`; `FunctionDossier.java` reports a direct call target at Ghidra `0x3c6e0`, the function `SGXRegisterHWRenderContextKM`.
4. The target function is at kernel ELF `.text+0x2c6c0`, mapped to Ghidra `0x3c6e0`. Its assembly at `.text+0x2c742..0x2c755` passes the variable length from EDI (0x58 here), a separate alignment candidate `0x20` and flags `0x4f` to `_PVRSRVAllocDeviceMemKM`; it then calls `OSCopyFromUser`, performs a class-3 handle lookup, calls the function pointer at node offset `+0x64`, and registers the resource. These operations establish the static context-registration path but not the meaning of every copied field.

## Ghidra observations

Separate Ghidra projects were used for `libsrv_um` and `pvrsgx.ko`. The original Ghidra project was inspected read-only and was not modified.

`FunctionDossier.java` results:

- User `SGXCreateRenderContext`, Ghidra `0x264f0`: 646 instructions; 62 direct calls; 20 unique direct targets, including Ghidra `0x1eb30`.
- User helper at Ghidra `0x1eb30`: 71 instructions; 4 direct calls. The helper contains the ioctl immediate `0xc01c6769` at ELF VA `0xeb84`.
- Kernel dispatch handler, Ghidra `0x34e80`: 87 instructions; 10 direct calls; one target is Ghidra `0x3c6e0`.
- Kernel `SGXRegisterHWRenderContextKM`, Ghidra `0x3c6e0`: 151 instructions; 14 direct calls; 10 unique direct targets.

The script reports direct references only. Indirect calls, including node dispatch at `+0x64`, require separate analysis. The user-library import also left 55 external symbols unresolved because dependencies were not imported.

## Evidence classification and limits

- **CONFIRMED (STATIC):** user call from `SGXCreateRenderContext` to the helper; ioctl immediate `0xc01c6769`; kernel bridge handler's direct call to `SGXRegisterHWRenderContextKM`; observed allocation/copy/lookup/resource-registration sequence.
- **INFERRED:** ioctl low byte `0x69` is the bridge id, corroborated by the kernel dispatch-table mapping in round 204 and this user ioctl immediate.
- **UNKNOWN:** full `0x58`-byte user block field meanings; complete ioctl input/output ABI ownership and lifetimes; semantics of each kernel-copied word; runtime success; GPU use of any resulting state.

Host static-analysis outputs validate file parsing and code references only. They do not demonstrate physical context registration or rendering.

## Round 206 correction

The 0x58 allocation and zero fill at user VA 166a8–166d7 feed the helper at 16f0e. Input +0xc is the length, +0x10 the patch offset. Kernel .text+24ef8–24f19 passes these via ECX and the first stack argument. The length survives in EDI at 2c6d3, 2c74a and 2c76b. The allocator at de4d and d1e4 tracks the length separately. The callback at node+0x64 is bound by R_386_32 at 2a512 to MMU_GetPDDevPAddr, which returns context+8 at 30038. At 2c7b2–2c7d7 this value is copied into the device allocation at byte offset 8. The returned device VA is a separate field at output +8, via d1aa–d1db and 2c788–2c78e. The handle is at output +4. The common transport at user VA 11e06 resolves to drmCommandWrite via relocation 11e07, with command 0x12 and a 0x1c-byte package containing the inner selector 0xc01c6769. The kernel masks the selector to eight bits at 565e before dispatch at 228d1. These are static observations for this build.
