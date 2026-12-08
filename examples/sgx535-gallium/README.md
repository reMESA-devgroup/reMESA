<!-- SPDX-License-Identifier: MIT -->

# SGX535 bound Gallium/NIR scene

This is an archived reMESA 3D example, not a complete driver or an installable
release. It preserves the original C client and Python supervisor from
[the tested source revision](https://github.com/reMESA-devgroup/reMESA/tree/39c2552e0307910134e15cee8fbbefb99f2f0623).

The client takes a bound Gallium/NIR scene through GEM to the native SGX535
submission path. After the kernel reports retirement, it collects the COLOR
and Z24 buffers while their allocations are still held. It does not render
reference pixels on the CPU.

## What ran on the Mini 12

The SGX535 rev121 rendered one restricted scene in each of two isolated runs:

| Render target | COLOR mismatches | Defined Z24 mismatches |
|---|---:|---:|
| 1280×800 | 0 | 0 |
| 640×640 | 0 | 0 |

The original verifier also checked the guard buffers, cleanup and return
to the stock driver. See the [physical qualification report](https://github.com/reMESA-devgroup/reMESA/blob/3870564dd8c65bf60f9ff0f4c3c5bad874c9977a/docs/gallium-physical-qualification.md)
for the exact comparisons, tolerances and recorded build hashes.

## What this does not cover

These are single-scene tests through closed profiles 7 and 8. They do not
establish general OpenGL or OpenGL ES support, desktop acceleration, direct
scanout, sustained frame rates or game compatibility. No San Andreas
benchmark was run with this example. MSVDX is not included.

The files here are for reading. They depend on the matching driver, module,
supervisor helpers and fixtures from the pinned revision. Use the
[original build and test notes](https://github.com/reMESA-devgroup/reMESA/blob/39c2552e0307910134e15cee8fbbefb99f2f0623/docs/gallium-native-scene-client.md).
Do not mix this client with another module revision or enable its closed
test path on a normal boot.

## License and attribution

The two source files retain their original MIT notices and are unchanged.
They come from the [original reMESA commit by gabrieelgama](https://github.com/reMESA-devgroup/reMESA/commit/39c2552e0307910134e15cee8fbbefb99f2f0623).
See the [MIT license](../../LICENSE). No kernel code, proprietary files,
firmware, binaries or private captures are included here.
