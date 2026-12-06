# The October SGX535 triangle

This is the small C client from the October 2026 reMESA triangle experiment on the Dell Mini 12. The SGX535 drew 120 magenta pixels into a 32×32 buffer. That was GPU rendering into memory, not direct scanout, general OpenGL support, or MSVDX video decoding.

## Start with the code

- [One-shot client](frozen_triangle_one_shot_response.c): prepares a fixed request, calls the ioctl once, and saves the raw reply and color buffer. It never retries the ioctl.
- [Private ioctl header](../../kernel/sgx535_frozen/gma500_fixed_uapi.h): the request carries no client-supplied GPU addresses, pointers, registers, or command buffer.
- [Kernel entry point](../../kernel/sgx535_frozen/gma500_fixed_entry.c) and [backend](../../kernel/sgx535_frozen/gma500_fixed_backend.c): the existing driver-side code for the fixed scene. This directory adds no kernel code or registration changes.

The C file is the same source as the [October snapshot](../../docs/phase8/artifacts/FIRE3-TRIANGLE-20261006/source-snapshot/frozen_triangle_one_shot_response.c), SHA-256 `919c2611e048e4a660ecae3542264adf5a5367d9b0fbe7fbceff2f45f90adedf`. The client and UAPI header keep their GPL-2.0-only notices. No shader fixtures, firmware, vendor binaries, or boot images are added here.

## Build or verify without the GPU

From the repository root, with a C compiler and development headers providing `drm/drm.h`:

```sh
cc -std=c11 -Wall -Wextra -Werror -O2 \
  examples/sgx535-triangle/frozen_triangle_one_shot_response.c \
  -o /tmp/remesa-triangle-client
python3 tools/reproduction/verify.py triangle
python3 examples/sgx535-triangle/preview.py triangle.ppm
```

The first command builds the client only. The verification command checks the archived render. The preview command checks the original readback's SHA-256 and writes a 512×512 nearest-neighbor preview. Neither command submits work to the GPU.

For a **new physical render**, start with the [triangle reproduction guide](../../docs/reproduction/TRIANGLE.md). This client targets the private ioctl on the exact experimental driver, not stock `gma500_gfx` or any arbitrary current build. Building the source does not select or authorize a new hardware run. Use the documented setup and fresh bindings; never reuse the archived boot identity or authorization.

## Follow the October procedure

- [Exact source, build, boot and single-run procedure](../../docs/phase8/FIRE3-TRIANGLE-REPRODUCTION.md)
- [SHA-256 manifest for the archived materials](../../docs/phase8/FIRE3-TRIANGLE-REPRODUCTION.json)
- [Verified CPU/Xorg presentation on the Mini's LVDS panel](../../docs/reproduction/DISPLAY.md)
- [Direct scanout status and what must be verified](DIRECT-SCANOUT.md)
