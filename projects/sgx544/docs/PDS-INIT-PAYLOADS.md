# P5200 PDS initialization payloads

The P5200 `libsrv_init` library contains nine byte ranges that its
initialization code allocates and copies under PDS-program loader paths. They
cover the slave-uKernel PDS program, uKernel initialization, state-restore
programs, and two event programs. The source bytes and Ghidra project are
excluded from this repository. These are static loader findings; the PDS
instruction encoding and GPU execution are not decoded or verified.

## Source

| Item | Value |
|---|---|
| Artifact | `libsrv_init.so.1.12.2701748` |
| SHA-256 | `e1ec4288c01520aca8d590339220b5b33f8f1f4ddd57b517dd35e52a192e6c78` |
| Format | ELF32 i386, little-endian |
| Container | `.rodata`, where ELF VA equals file offset |
| Ghidra mapping | ELF VA + `0x10000` |

## Confirmed copy sites

| Loader label | Source VA / file offset | Size | Range SHA-256 | Copy call (ELF VA) |
|---|---:|---:|---|---:|
| Slave uKernel PDS program | `0x8520` | `0x44` | `77acd1768b09792b9198a2866695f6b14dccd9726c2f4f7fc461467ab0e7cdd3` | `0x1d5c` |
| PDS primary program 1 for uKernel initialization | `0x8a1c` | `0x18` | `ebfd69d1e85cc37ee36f433ae35a4c6bf9543b1c87f57706f0d87972336085e8` | `0x1e2e` |
| PDS secondary program for uKernel initialization | `0x8a40` | `0x38` | `10f343868ab82067533b99c1aaa1a28c5aedb20ac92107e5249587a85db12b05` | `0x1efc` |
| PDS primary program 2 for uKernel initialization | `0x8a78` | `0x18` | `ebfd69d1e85cc37ee36f433ae35a4c6bf9543b1c87f57706f0d87972336085e8` | `0x1fd5` |
| Context-switch state termination PDS program | `0x86a0` | `0x18` | `ebfd69d1e85cc37ee36f433ae35a4c6bf9543b1c87f57706f0d87972336085e8` | `0x2274` |
| TA state restore PDS program | `0x8740` | `0x2c` | `238df0bd77145b2afd781dff4120183b76a973fb844484b948b92bf7fbfdac26` | `0x24b7` |
| Secondary-attribute restore PDS program | `0x8780` | `0xac` | `470ccf898fc34ee892826d73535dc45f16c836539897fec44344db1153260c8f` | `0x270c` |
| EDM other-events PDS program | `0x8840` | `0x134` | `3a8720a1970ee4ddb63229ebbac3c88d4e7fa4da125d8b94482bf00255c46bf5` | `0x286d` |
| uKernel loopback-events PDS program | `0x8980` | `0x9c` | `2f06cacbe960d5fffb2dac8abed3e862d498c936c0559ecbcef64784b94a5b01` | `0x2b56` |

The allocation and copy-size constants are visible in the same initialization
routine. Each entry follows a device-memory allocation and a failure string
that names the relevant PDS loader and role. The nine copy calls use
`PVRSRVMemCopy(destination, source VA, size)`. The final two entries are
explicitly labeled in the `LoaduKernelPrograms` paths as the EDM other-events
and uKernel loopback-events PDS programs.

## Provenance and limits

- `readelf -S` confirms all four source ranges fall in `.rodata` and that VA
  equals file offset for this ELF.
- `i686-linux-gnu-objdump -d` independently shows each allocation, size,
  source constant, `PVRSRVMemCopy` call, and failure path.
- Read-only Ghidra 12.1.4 analysis maps those sites to Ghidra VAs
  `0x11d5c`, `0x11e2e`, `0x11efc`, and `0x11fd5`.
- `tools/firmware_map.py` hash-checks the artifact and each source range and
  writes them to the `pds_programs` array in `FIRMWARE-MAP.json`.

The evidence supports the loader labels and byte ranges. It does not reveal
PDS opcodes, task encoding, entry points, data dependencies, shader dispatch,
or whether these programs ran on hardware. Treat the byte ranges as opaque;
do not use them as an instruction table or as driver implementation code.
