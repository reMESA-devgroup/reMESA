# P5200 GLES draw-count helper

This note decodes one small input transformation on the static
`glDrawArrays` preparation path. The C implementation preserves the numeric
output from the helper; it does not assign a VDM or hardware meaning to that
output.

## Evidence

- Source: P5200 `libGLESv2_POWERVR_SGX544_115.so.1.12.2701748`, SHA-256
  `2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c`.
- The helper is at ELF VA `0x1c990`. Its error string at `.rodata` VA
  `0x8ff70` says `GetNumIndices: Bad mode (0x%X) - shouldn't be here`, which
  strongly identifies the helper's internal name. Its mode jump table is at `.rodata`
  VA/file offset `0x8fddc`; the `.rodata` section has matching address and
  file-offset values in the ELF.
- `glDrawArrays` at VA `0x1fc90` puts its raw mode in `EAX` and raw count in
  `EDX`, then calls the helper at `0x1fd74`. The result is copied into `ECX`
  and passed into the computed worker dispatch at `0x1ff39`. On the candidate
  worker path through `0x1f6c0`, that result is forwarded to the six-dword
  emitter at `0x5bea0` as its fourth argument. The emitter ORs it with
  `0x81c00000` and the selector-table value indexed by mode when writing word
  0. Thus this candidate path has the observed formula
  `0x81c00000 | selector_bits[mode] | helper_output`. It is a host-side
  data-flow link only; it does not identify the word's VDM/hardware meaning.

The jump table and selected helper bodies produce these exact transforms:

| Raw mode | GLES2 mode | Helper target | Helper output |
|---:|---|---:|---|
| `0` | `GL_POINTS` | `0x1c9f0` | `count` |
| `1` | `GL_LINES` | `0x1c9f8` | `count & ~1`, if the result is greater than 1; otherwise 0 |
| `2` | `GL_LINE_LOOP` | `0x1ca08` | `2 * count`, if `count >= 2`; otherwise 0 |
| `3` | `GL_LINE_STRIP` | `0x1ca18` | `2 * count - 2`, if `count >= 2`; otherwise 0 |
| `4` | `GL_TRIANGLES` | `0x1c9d0` | `3 * floor(count / 3)`, if the result is at least 3; otherwise 0 |
| `5` | `GL_TRIANGLE_STRIP` | `0x1c9de` | `count`, if `count > 2`; otherwise 0 |
| `6` | `GL_TRIANGLE_FAN` | `0x1c9de` | `count`, if `count > 2`; otherwise 0 |

The GLES2 enum names and numeric values follow the
[Khronos OpenGL-Registry GLES2 header](https://github.com/KhronosGroup/OpenGL-Registry/blob/main/api/GLES2/gl2.h).

Arithmetic is 32-bit unsigned, so the doubling cases wrap as in the observed
i386 instructions. For mode values above 6 the helper logs a bad-mode
diagnostic and returns zero. The host API reports unsupported modes separately
instead of reproducing logging behavior.

## Implementation and reproduction

The raw count transformation is implemented as
`sgx544_p5200_draw_count_helper()` in
[draw_count.h](../include/sgx544/draw_count.h). Inspect a case with:

```sh
sgx544-inspect p5200-gl-work-count 4 7
```

For the candidate worker's word 0, use:

```sh
sgx544-inspect p5200-gl-drawarrays-word0 4 7
```

This composes the observed count helper with the observed selector table and
word-0 OR operations. Runtime dispatch to worker `0x1f6c0` is not established.
The matching host API is
`sgx544_p5200_gl_drawarrays_word0_candidate()` in the same header.

The host tests exercise every raw mode, threshold values, invalid modes, and
32-bit wrapping. They validate the extracted arithmetic only.

## Confidence and limits

**Confirmed statically:** helper address, jump-table entries, arithmetic
operations and thresholds, `glDrawArrays` input registers, the helper result's
flow into the computed worker, its forwarding as the emitter's fourth argument,
and its OR into word 0 with the selector table and fixed prefix.

**Unknown:** whether the result is an output index count, a reservation size,
or another preparation quantity; the exact meaning of the emitter argument;
the mode-specific command grammar; and whether the emitted data is consumed by
VDM or executed by hardware. No complete draw stream, device submission, or
physical rendering is demonstrated.
