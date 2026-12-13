# P5200 stage-state record producer

The host helper and tests named below are from the research archive and
are not included in this documentation update.

## Where this came from

Source: the hash-pinned P5200 GLES ELF32 i386 artifact
`libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, SHA-256
`2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
Ghidra default-space addresses equal ELF VAs plus `0x10000`; the existing
Ghidra project was read-only for this analysis.

`FUN_00068fe0` stores a mapped GPU base and code offset in context
`+0x14f4/+0x14f8` in the observed stage path. `FUN_0006bea0` later calls
`FUN_0006b220(context, 0)` on its selector-zero state-update branch. At Ghidra
`0x6b220`, `FUN_0006b220` reserves two dwords from the circular buffer rooted
at `context+0x1b20`, fills the pair below, and commits those two dwords through
`FUN_0001ca20`:

```text
word[0] = (load_u32(context + 0x14f4) >> 4) | 0x40000000
word[1] = ((load_u32(context + 0x14f8) >> 4) << 27)
          | ((load_u32(program_state + 0x19c) + 3) >> 2)
          | 0x0000e100
```

The other `FUN_0006b220(context, 1)` branch emits a different pair based on
context `+0x14d0..+0x14e0`; this encoder covers only the selector-zero branch.
The literals and shifts are direct observations. The fields are kept raw;
this note does not label the pair as a PDS opcode or prove that the ring itself
is the hardware command stream. The consumer that carries this pair to a
specific TA/CCB field remains unknown.

## Host helper

`include/sgx544/pds_stage_state.h` and `src/pds_stage_state.c` expose
`sgx544_pds_stage_state_encode()`. It reproduces the two words without
mutating context, and calls the third input `field_19c` to keep its role open.
The encoder does not check address alignment because the source helper itself
does not; its upstream producer contains separate alignment checks.

`tests/host/test_pds_stage_state.c` checks exact synthetic dword vectors. It
does not compare against a runtime buffer capture or validate hardware
acceptance. The host suite passed all eleven CTest cases in Release and UBSan.
