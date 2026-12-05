# Wayland on Intel GMA 500 (Poulsbo)

**Yes, we ran a Wayland desktop on a Dell Inspiron Mini 12 with Intel GMA 500 (GMA500 / PowerVR SGX535).** These were experimental reMESA Desktop tests with CPU rendering. They don't establish hardware-accelerated Wayland composition or general OpenGL support.

![Dell Inspiron Mini 12 running the reMESA desktop with an external display](../assets/screenshots/remesa-mini12-dual-display.jpg)

## What ran on the Mini 12

| Item | Result |
| --- | --- |
| Test machine | Dell Inspiron Mini 12 (1210), Intel Atom Z520, 1 GB of RAM, Intel GMA 500 |
| Desktop | Experimental Wayland and XWayland sessions; the reMESA Desktop setup used Labwc |
| Displays | Built-in panel and external 1920×1080 at 60 Hz, active together |
| Desktop rendering | CPU rendering demonstrated; GPU-accelerated Wayland composition not established |

The [November 25, 2026 desktop notes](https://github.com/reMESA-devgroup/reMESA/blob/201e40d8176df6015222a7dab77ac0c4cc6c8e08/README.md#wait-wayland) describe the original tests. The photo shows the two-display setup, not where rendering happened. It doesn't establish which exact driver build produced that session.

## Do I need reMESA to run Wayland?

Not necessarily. The [stock Linux gma500 driver](https://github.com/torvalds/linux/tree/master/drivers/gpu/drm/gma500) provides display and modesetting support, not a Mesa 3D driver for the SGX535. A compositor with a compatible software renderer can draw on the CPU and use KMS to show the result. Whether a specific compositor works depends on its version and configuration.

## Does reMESA accelerate the Wayland desktop?

**Partially.** reMESA has demonstrated hardware acceleration for selected 2D framebuffer copies. That can offload copying pixels, but it does not mean the GPU draws or blends every window. The Wayland desktop test above used CPU rendering; full GPU composition remains unverified. See the [project's 2D and desktop notes](https://github.com/reMESA-devgroup/reMESA/blob/201e40d8176df6015222a7dab77ac0c4cc6c8e08/README.md).

[GPU-rendered triangles](reproduction/TRIANGLE.md) and [restricted GLXGears workloads](reproduction/GLXGEARS.md) are separate 3D results, not evidence of accelerated Wayland composition or general game compatibility.

## Trying it on a Mini 12 or VAIO P?

Start with the [current installation status](../README.md#installation). The setup above is a hardware report, not a supported installation recipe for every GMA 500 machine. Keep your normal boot entry. If you test, [report the hardware, build, session and renderer](README.md#report-a-test) in [GitHub Discussions](https://github.com/reMESA-devgroup/reMESA/discussions).
