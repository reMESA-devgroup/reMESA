# P5200 heap registration map

This map records every heap entry written by the Samsung P5200 kernel's
`SGXRegisterDevice` function. It captures the initial registration table used
to describe general memory, TA data, Parameter Memory, synchronization,
tiling, and shader/PDS code heaps. It does not claim that these ranges were
mapped or accessed by a running GPU.

## P5200 binary evidence

- Artifact: `pvrsgx.ko`, SHA-256
  `aa0320a5ba477d5e4d394f74f1f16e71fc1a91921f170f768ff267422923072d`.
- Function: `SGXRegisterDevice`, ELF section coordinate `.text+0x2a480`,
  corroborated by `objdump -t` and the retained disassembly.
- The function allocates and clears `0x294` bytes, then writes 13 records of
  `0x2c` bytes each (`0x0b` dwords). It computes the active table length as
  `0x23c` bytes, or 13 records. Record dword positions are relative to the
  first heap record; the allocation's heap-array pointer is stored at
  `device-node+0xac`. The `.rel.text` entries resolve the allocation and clear
  calls to `OSAllocMem_Impl` at `.text+0x2a586` and `OSMemSet` at
  `.text+0x2a5a0`.
- Names are relocations to `.rodata.str1.1`. The section-relative addends and
  exact string bytes were checked against the same ELF's relocation table,
  section headers, and string data. Dword positions below are therefore table
  positions, not instruction addresses.
- Direct stores establish each record's ID, name addends, base, size,
  attributes, heap-type value, data-page-size value, and X-tile-stride value.
  The function's initial clear establishes zero values in the handle and local
  allocator words at registration time.

| Name | ID | Record dword | Base | Size | Attributes | Heap type (raw) | Data page | X-tile stride |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `General` | `0x07000000` | `0x00` | `0x10000000` | `0xb4fff000` | `0x00014200` | `0` | `0x1000` | `0` |
| `VPB Tiled` | `0x0700000e` | `0x0b` | `0xc5000000` | `0x0cfff000` | `0x00014200` | `0` | `0x1000` | `2` |
| `TA Data` | `0x07000001` | `0x16` | `0xe2000000` | `0x0cfff000` | `0x00024200` | `0` | `0x1000` | `0` |
| `Kernel Code` | `0x07000002` | `0x21` | `0xf2000000` | `0x0007f000` | `0x00024200` | `3` | `0x1000` | `0` |
| `KernelData` | `0x07000003` | `0x2c` | `0xf4000000` | `0x04fff000` | `0x00024200` | `3` | `0x1000` | `0` |
| `PixelShaderUSSE` | `0x07000004` | `0x37` | `0xf9000000` | `0x04fff000` | `0x00014200` | `0` | `0x1000` | `0` |
| `VertexShaderUSSE` | `0x07000005` | `0x42` | `0xfe000000` | `0x01fff000` | `0x00014200` | `0` | `0x1000` | `0` |
| `PDSPixelCodeData` | `0x07000006` | `0x4d` | `0xf0000000` | `0x01fff000` | `0x00014200` | `0` | `0x1000` | `0` |
| `PDSVertexCodeData` | `0x07000007` | `0x58` | `0xf2400000` | `0x01bff000` | `0x00014200` | `0` | `0x1000` | `0` |
| `CacheCoherent` | `0x07000008` | `0x63` | `0xef000000` | `0x00fff000` | `0x00024200` | `3` | `0x1000` | `0` |
| `Shared 3DParameters` | `0x07000009` | `0x6e` | `0xd2000000` | `0x00000000` | `0x00024200` | `3` | `0x1000` | `0` |
| `Percontext 3DParameters` | `0x0700000a` | `0x79` | `0xd2000000` | `0x0ffff000` | `0x00014200` | `0` | `0x1000` | `0` |
| `2D` | `0x0700000c` | `0x84` | `0x00100000` | `0x07eff000` | `0x00014200` | `3` | `0x1000` | `0` |

The record order is the order in `SGXRegisterDevice`; IDs `0x0b` and `0x0d`
have no active record in this table. The `Shared 3DParameters` entry has a
zero size and shares its base with the nonzero per-context Parameter Memory
entry. The VPB entry is the only one with a nonzero X-tile-stride field.

## Public Services ABI cross-reference

The independent public source is the
[BPI-M3-PVR-SGX DDK](https://github.com/embed-3d/BPI-M3-PVR-SGX/tree/aca2e4b264643363187950adb8954cd0587aa2b7),
pinned to commit `aca2e4b264643363187950adb8954cd0587aa2b7`. Its dual-licensed
`services4/srvkm/include/device.h` declares `DEVICE_MEMORY_HEAP_INFO` as 11
dwords in the same order and size (`0x2c` bytes): ID, name, backing-store
name, device-virtual base, size, attributes, heap type, heap handle, local
allocator, MMU data-page size, and X-tile stride. The matching SHA-256 is
`8a1df0ef767eb57d8808c4ac162095d0fe7ed83018c4ba408467b85093c70470`.
This public ABI layout gives strong field-name correspondences for the
P5200 records; the P5200 runtime use of each field is still unobserved.

The same pinned source's `include4/services.h` defines the attribute values:

- `0x00014200` = RAM-backed allocation (`0x200`) + write-combine (`0x4000`) +
  single-process (`0x10000`).
- `0x00024200` = RAM-backed allocation (`0x200`) + write-combine (`0x4000`) +
  multi-process (`0x20000`).

That header's SHA-256 is
`d595145e40d6c613ef05940fc1a86e3d7b2faa984a5a79fd8b9ccc47b3aad780`.
`device.h` defines heap-type values 0–3 as per-context, kernel, shared, and
shared-exported. The P5200 raw values are 0 or 3; this naming follows the
public ABI enum and is not a claim about live access permissions.

## Comparison with the public SGX544 rev. 115 configuration

The pinned Sunxi configuration independently uses the same addresses and
sizes for the TA data, Kernel Code, KernelData, pixel/vertex USSE, pixel/vertex
PDS, CacheCoherent/SyncInfo, and per-context 3D Parameter heaps. Its general
heap is larger (`0xc1fff000` versus the P5200's `0xb4fff000`) because that
build does not enable memory tiling; P5200 registers the adjacent VPB tiled
range at `0xc5000000..0xd1fff000`. The public configuration's conditional
tiling branch uses the same general-heap size and VPB base/size recorded by
P5200. Its selected build does not define that branch. The P5200 `2D` record
has no matching SGX heap macro in the checked configuration.

In the public source, `sgxinit.c` checks `ui32XTileStride > 0` and passes the
heap's base, end (`base + size`) and stride to `SGX_AllocMemTilingRangeInt`.
The tiling configuration sets the VPB heap's stride to
`TILING_TILE_STRIDE_2K`. This ties the P5200 value 2 to a VPB tiling descriptor
field, but does not establish the encoded unit or the P5200 hardware effect.

The probe validates source hashes and the pinned revision, compiles the
configuration headers, and compares the selected macro values:

```sh
python3 tools/sgx544_heap_config_probe.py /path/to/BPI-M3-PVR-SGX
```

The comparison is a source/configuration cross-check, not proof that the
Samsung device uses the same live page tables or that the two integrations
have identical initialization sequences.

## Implementation and evidence levels

The complete 13-record table is available through
`sgx544_p5200_heap_descriptions()` in [heaps.h](../include/sgx544/heaps.h),
and can be inspected with:

```sh
sgx544-inspect p5200-heaps
```

Confirmed static facts are the record count and order, stride, IDs, names,
section-relative name addends, base/size/attribute words, raw heap-type words,
zeroed initial handle/allocator words, page-size values, and X-tile-stride
values. Public ABI field names and flag/enum labels are cross-referenced
interpretations. The device-virtual base interpretation is strongly supported
by the public structure and DDK writers.

Still unknown are the P5200's runtime MMU mappings and physical backing, the
meaning/units of the VPB `X-tile stride` value in its actual address-generation
path, how the zero-sized shared Parameter Memory entry is consumed, the
subsequent handle/allocator mutations, and whether the registered PDS/USSE
contents are fetched or executed. No P5200 register access, submission, or
physical rendering was performed.
