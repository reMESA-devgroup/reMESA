# Round 206 — P5200 clear-clip 3D setup

Source is the local ELF32 i386 libsrv_init.so.1.12.2701748, SHA-256
`e1ec4288c01520aca8d590339220b5b33f8f1f4ddd57b517dd35e52a192e6c78`.
All instruction locations below are ELF VAs. The .data VA is 0x22020 at file offset 0x21020.
The program names come from strings used as arguments to allocation helpers.
Confidence is high for the static stores, lengths and links in this path only.

| Object | Init field | Label VA | Allocation call | Source and operation |
|---|---:|---:|---:|---|
| VDM | +60 | 510c | 2ede | 0x28 bytes from VA 22040 |
| Index | +64 | 5134 | 2f20 | 24 consecutive 32-bit indices starting at 0, loop 2f30–2f39 |
| PDS | +68 | 55fb | 2f5b | 0xf0 bytes from VA 22080 |
| USE | +6c | 5619 | 2f9d | 0x140 bytes from VA 22180 |
| Parameter memory | +70 | 5184 | 2fdf | ECX 0x14000, stack argument 0x100000 |
| DPM page tables | +74 | 51a8 | 3004 | ECX 0x1000, stack argument 0x1000 |
| TPC | +78 | 5637 | 3029 | ECX 0x8000, stack argument 0x1000 |
| PSG region | +7c | 51cc | 304e | ECX 0xc000, stack argument 0x1000 |

Coordinates in the table are hexadecimal. R_386_PC32 relocations at 2efc, 2f79 and 2fbb resolve to PVRSRVMemCopy.
The last four allocations use a different helper at 1228. Their argument roles and internal layouts need further verification.

| VDM byte offset | PDS byte entry | PDS task word byte offset | USE byte entry | Store VAs in init |
|---:|---:|---:|---:|---|
| 0x00 | 0 | 0x20 | 0 | 3061, 309b |
| 0x14 | 0x50 | 0x70 | 0x80 | 306c, 30b2 |
| 0x1c | 0xa0 | 0xc0 | 0x118 | 307d, 30c9 |

The three VDM words receive the corresponding PDS device address shifted right four, ORed into the original template. VDM+0xc receives the full index address at 3086. Each task word gets the low 23 bits of the corresponding USE address shifted left one, masked by 0xfffff0 and combined with 0x0100000e. At 30e4 the code separately masks the address with 0xff800000. The task word alone only identifies an offset within an 8 MiB window. The three USE entry points delimit candidate regions of 128, 152 and 40 bytes including possible padding. Exact instruction counts and stage roles remain unknown.

The offline codec in [clip.c](../src/clip.c) replaces these fields in separate caller-owned buffers. It checks template tags and trailers, rejects truncation, address loss and window crossing, and verifies relative positions during decode. These are tool constraints. Template markers alone cannot authenticate a capture. The evidence does not establish general VDM packet lengths, a general PDS opcode table or any physical execution.

## Reproduce from the project root

```sh
cmake -S . -B build-clip -DCMAKE_BUILD_TYPE=Release -DSGX544_SRV_INIT=/path/to/libsrv_init.so.1.12.2701748
cmake --build build-clip -j2
ctest --test-dir build-clip --output-on-failure
```

The local test reads the original templates into memory after a configure-time hash check. Synthetic addresses give independently calculated expected words. Bytes outside the seven fields must stay identical. There is no runtime capture of a patched submission.
