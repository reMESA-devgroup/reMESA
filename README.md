<p align="center">
  <img src="assets/remesa1600logo.png" width="400" alt="reMESA logo">
</p>

# reMESA

An independent, experimental Linux graphics driver for **Intel GMA 500 (Poulsbo / PowerVR SGX535)**. Built on a Galaxy Tab S7. **Made in Brazil. 🇧🇷**

**reMESA's Gallium video driver is experimental and is not part of upstream Mesa.**

[Releases](https://github.com/reMESA-devgroup/reMESA/releases) · [Documentation](docs/README.md) · [reMESA MSVDX provenance](docs/msvdx-provenance.md) · [Discussions](https://github.com/reMESA-devgroup/reMESA/discussions) · [Development updates](https://github.com/reMESA-devgroup/reMESA/issues/10)

## Help test reMESA

**Have a Dell Mini 12, Sony VAIO P, or another GMA 500 machine? I'm looking for testers.** Tell me your model, Linux distribution, kernel version, and GPU PCI ID in [GitHub Discussions](https://github.com/reMESA-devgroup/reMESA/discussions). See [what to include in a test report](docs/README.md#report-a-test).

## What actually worked on SGX535

- **3D on real hardware:** the SGX535 rendered [verified triangles](docs/reproduction/TRIANGLE.md) ([C source example](examples/sgx535-triangle/README.md)) and ran [restricted GLXGears tests](docs/reproduction/GLXGEARS.md) on the Mini 12.
- **Wayland and XWayland:** [Wayland on Intel GMA 500 (Poulsbo)](docs/wayland-intel-gma500-poulsbo.md) covers the Mini 12 dual-display test, with an external 1080p monitor at 60 Hz. The desktop result used CPU rendering.
- **Hybrid Rendering Engine (HRE):** reMESA splits rendering work between the Atom and SGX535. Game compatibility and OpenGL 2.1 / GLES 2.0 coverage are still in development.

## Explore the November Gallium/NIR scene

The [archived Gallium/NIR example](examples/sgx535-gallium/README.md) includes the original
client and supervisor for a restricted SGX535 draw, verified on the Mini 12
at 1280×800 and 640×640. This is not a complete 3D driver.

## Reproduce the October triangle

The SGX535 drew 120 magenta pixels into a 32×32 buffer on the Mini 12. Here's how the driver reports the result of the fixed draw to userspace:

```c
ret = sgx535_gma500_fixed_attempt(dev, result);
io->operation_errno = ret;
io->outcome = result->outcome;
io->phase = result->phase;
io->observed_events = result->observed_events;
```

[Driver source (GPL-2.0-only)](kernel/sgx535_frozen/gma500_fixed_entry.c) · [Build the client, verify the readback and reproduce the run](examples/sgx535-triangle/README.md)

The archived panel demo used CPU/Xorg presentation. [Direct SGX scanout is not yet verified](examples/sgx535-triangle/DIRECT-SCANOUT.md).

## Lookout

<p align="center">
  <img src="assets/screenshots/remesa-mini12-dual-display.jpg" width="400" alt="Dell Mini 12 and an external monitor showing the reMESA desktop">
  <img src="assets/screenshots/remesa-es2gears.png" width="400" alt="es2gears on the reMESA desktop ( I suspect someone is looking at the repository to implement it in parallel )">
</p>

<p align="center"><em>Mini 12 with two displays · es2gears on reMESA Desktop</em></p>

## Installation

Packaged builds, supported configurations, and rollback instructions will be listed in [GitHub Releases](https://github.com/reMESA-devgroup/reMESA/releases) when ready ( It will probably be in the APT, but not the remesa apt ). For now, testing is coordinated case by case. Keep your normal boot entry available and don't install an experimental kernel module on an unverified kernel.

## Contribute

Start with the [documentation index](docs/README.md) or [open an issue](https://github.com/reMESA-devgroup/reMESA/issues). [SGX544](projects/sgx544/README.md) is a separate research effort, not another supported target.

<img src="assets/pipocahello.gif" width="76" alt="Pipoca says hello">

**Poulsbo isn't dead.**
