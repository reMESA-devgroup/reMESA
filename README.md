<p align="center">
  <img src="assets/remesa1600logo.png" width="480" alt="reMESA logo">
</p>

# reMESA

Hey! I'm Gama. I started with one GPU (Intel Poulsbo) and somehow ended up with two. Welcome to **reMESA (Reverse Engineered MESA)**: an independent effort to understand the GMA 500 (SGX535) and SGX544 and eventually give them usable open-source graphics drivers. Possibly the most unprofessional graphics driver project ever developed on a Galaxy Tab S7.

**Help choose what comes next:** [Vote in the poll for the update after beta 0.0.9](https://github.com/reMESA-devgroup/reMESA/discussions/17). The poll is for planning; the first beta has **not** been released yet.

Pipoca says hello too.

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocahello.gif" width="90" alt="Pipoca saying hello"></td>
    <td valign="middle"><strong>Pipoca:</strong> The Mini 12 can show a desktop, but that doesn't mean Linux has an open 3D driver for its GPU. That's why we're here.</td>
  </tr>
</table>

## Why are we doing this?

Intel Poulsbo machines can still display a Linux desktop, but `gma500` alone doesn't provide a modern open SGX 3D stack (yet, hehe). The SGX544 has its own platform and driver history, including Android graphics components. Public programming information is limited for both, so I've been digging.

Both projects exist because I want to understand these chips and build open graphics support for them. That doesn't mean they speak the same language: their command formats and hardware interfaces need independent evidence, even when some tools can be shared.

The SGX535 project started on September 16, 2026. Since then, I've studied historical drivers, compiler behavior, and hardware captures, written independent code, and tested it on a Dell Mini 12. Some discoveries took hours. `0x07000345` took a lot, lot, lot, **LOT** longer. **ALWAYS.**

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocaconfering.gif" width="90" alt="Pipoca checking the details"></td>
    <td valign="middle"><strong>Pipoca:</strong> SGX535 is the one drawing on Gama's Mini 12. SGX544 is still at the research stage. Similar names don't make them the same GPU.</td>
  </tr>
</table>

| | SGX535 | SGX544 |
| --- | --- | --- |
| Architecture | PowerVR Series5, rev121 in the tested Mini 12 | PowerVR SGX544; its interfaces must be established independently |
| Devices and environment | Intel Poulsbo / GMA 500, Dell Mini 12, Linux | Android driver research; physical testing depends on suitable hardware access |
| Maturity | Experimental Mesa/Gallium and kernel integration | Early reverse engineering; no independent working driver yet |
| Rendering | Physical GPU triangles, color/depth scenes, and a restricted original GLXGears run | No independent GPU submission or framebuffer rendering demonstrated |
| Shaders | Restricted independent USSE/PDS work and NIR integration | GLSL-to-UniFlex compiler interface and UniPatch research; final encoder unresolved |
| Kernel | Experimental gma500/DRM, GEM, and MMU work | No qualified kernel integration |
| Tests | Offline tests and documented Mini 12 physical qualifications | Research notes and testing plan; hardware execution not demonstrated |
| Limitations | General OpenGL, accelerated desktop operation, and packaging are not yet qualified | Compiler, command submission, and hardware execution remain research |
| Code and notes | [Mesa](mesa/sgx535/), [kernel](kernel/remesa/), [documentation](docs/) | [SGX544 project](projects/sgx544/) |

## SGX535 beta status — November 22, 2026

**The installable SGX535 beta has not been released yet.** Rendering and presentation are now marked **complete in the project's current development status**. The active release task is finishing the reversible `install.sh` installer and preparing the beta package for the Dell Mini 12 (1280×800, X11/EGL).

**Development status:** GPU rendering — **complete**; presentation — **complete**; installer and distribution — **in progress**. These are maintainer-reported implementation milestones. The public README does not yet link to new end-to-end physical receipts for the completed EGL X11 path, so readers should not interpret this status alone as independent proof of broad OpenGL 2.1 conformance, Minecraft compatibility, or a stable 50 FPS.

The installer is intended to deploy the driver without replacing the Linux distribution and to provide a safe rollback path. The release notes will document supported configurations and known limitations.

The [November 13 beta checkpoint](docs/phase9/BETA-STATUS-20261113.md) is a **historical snapshot**, not the latest implementation status. Some current development and physical-test bundles may not yet be published in this repository.

## What actually worked on SGX535

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocajumping.gif" width="90" alt="Pipoca celebrating"></td>
    <td valign="middle"><strong>Pipoca:</strong> Those triangles really came from the GPU! Rendering and presentation are now marked complete. Next stop: an installer people can actually use!</td>
  </tr>
</table>

The Mini 12's SGX535 rev121 has rendered real triangles, and an OpenGL `glDrawArrays` call reached the GPU through the Gallium implementation. A qualified original `glxgears` run at 1280×800 completed 600 GPU submissions and averaged **16.1345 FPS** across six measurement windows. The [physical results](docs/phase9/PHYSICAL-GLX-STATUS-20261027.md) describe the test conditions; the [GLXGears guide](docs/reproduction/GLXGEARS.md) explains what is and isn't currently reproducible from a fresh clone.

Later restricted scene tests covered color, depth, and retirement at 640×640 and 1280×800. These results are exciting, but they do not establish OpenGL 2.1 conformance or a fully accelerated desktop. I keep CPU-only experiments, offline tests, and physical GPU evidence separate because otherwise it's very easy to celebrate the wrong triangle.

## The SGX544 side

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocaohno.gif" width="90" alt="Pipoca reacting to a difficult problem"></td>
    <td valign="middle"><strong>Pipoca:</strong> The SGX544 library points to a GLSL compiler and UniFlex. Finding that signpost isn't the same as finding the road to a finished shader.</td>
  </tr>
</table>

The [SGX544 research](projects/sgx544/README.md) follows the original GLES shader compilation path, including dynamic loading of `libglslcompiler.so`, `GLSLCompileToUniflex`, and parts of UniPatch. I've tried to make clear in the notes what we actually observed and what we think might be happening. There's no working independent SGX544 renderer yet, and I can't assume SGX535 command encodings will work on it.

The starting point was an Android driver archive, including an x86 32-bit GLES library. Static analysis traced `glCompileShader` to a compiler callback and the lookup of `GLSLCompileToUniflex`; it also found UniPatch setup. The matching compiler wasn't in that archive. Where UniFlex becomes final USSE, and how this device submits work and manages GPU memory, still need answers. See the [findings and their evidence limits](projects/sgx544/docs/FINDINGS.md).

Special thanks to contributor **Incogninto** for sharing the Android driver binaries that made this investigation possible. This repository does not redistribute those proprietary libraries. Device firmware, where required, is a separate matter.

## How the pieces fit

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocathinking.gif" width="90" alt="Pipoca thinking"></td>
    <td valign="middle"><strong>Pipoca:</strong> Mesa takes the OpenGL calls, and Gallium gives the driver the draws and state. Then Gama has to convince the GPU to do something with them.</td>
  </tr>
</table>

Mesa supplies the OpenGL frontend; Gallium provides an interface through which a driver receives draws, state, and resources. The experimental SGX535 userspace builds hardware-facing state and shader programs, while the kernel side handles controlled memory access and submission. GPU virtual addresses, ownership, synchronization, and fences all matter here.

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocathinking.gif" width="90" alt="Pipoca explaining GPU synchronization"></td>
    <td valign="middle"><strong>Pipoca:</strong> Submitting work means asking the GPU to run it. Fences help us wait; retirement tells us when the work is finished and resources can be released safely. A command that looks good on the CPU hasn't drawn anything yet.</td>
  </tr>
</table>

GEM manages graphics buffers on the kernel side, and the GPU MMU maps the addresses used by the GPU. The implementation must keep those mappings and their owners valid while work is in flight. Getting the pixels right once isn't enough if the next draw uses freed memory.

USSE is the shader instruction architecture being investigated. PDS (aka: hell) programs help prepare and deliver data and tasks to the GPU. GLSL and UniFlex belong to compiler paths studied in the original software; their exact relationship to final instructions must be established from evidence. These terms are not interchangeable, and neither are the two GPUs' encodings.

## Where to look

- [`mesa/sgx535/`](mesa/sgx535/) and [`kernel/remesa/`](kernel/remesa/) contain the SGX535 implementation; [`common/remesa/`](common/remesa/) holds shared code already used by it.
- [`docs/`](docs/) contains development notes, physical evidence, and [reproduction guides](docs/reproduction/). The [previous SGX535 README](docs/history/README-SGX535-20261105.md) preserves the project story and acknowledgments.
- [`projects/sgx544/`](projects/sgx544/) preserves the SGX544 README, notes, tools, and test materials in their original relative layout. Its upstream history is [available separately](https://github.com/reMESA-devgroup/SGX544-reMESA), including the imported revision `a3398a5a2ccc03b7778932219ccb2ea71aa950cc`.
- [`tools/`](tools/) and [`checkpoints/`](checkpoints/) include tests and historical artifacts. Follow each guide's prerequisites; physical experiments are hardware-specific, and some private test bundles are not published.

For now, I'm keeping hardware-specific code separate. Both names start with SGX, but that's not enough reason to make them share a backend. (Correct.)

## Next steps and contributing

<table>
  <tr>
    <td width="100" valign="middle"><img src="assets/pipocarunningright.gif" width="90" alt="Pipoca running"></td>
    <td valign="middle"><strong>Pipoca:</strong> Next up: more draws, textures, and shaders. And eventually a desktop with actual applications. No pressure, Gama.</td>
  </tr>
</table>

For **SGX535**, rendering and presentation are marked complete for the upcoming beta; the immediate priority is finishing `install.sh`, packaging, installation/rollback checks, and publishing reproducible validation evidence. Further work will broaden application compatibility, OpenGL coverage, performance, and stability. OpenGL ES 2.0, desktop OpenGL 2.1, video acceleration, and an installable beta remain goals rather than completed features. Enhanced SGX535 variants (including GMA 600) are also on the longer-term roadmap, subject to hardware-specific evidence.

For **SGX544**, I need to understand more of the compiler and hardware interfaces, then establish memory and submission contracts before attempting independent GPU execution and verified readback on physical hardware. The [research roadmap](projects/sgx544/docs/ROADMAP.md) has the details. No pretend triangles.

<table>
  <tr>
    <td width="110" valign="middle"><img src="assets/pipocawaitingyou.gif" width="100" alt="Pipoca waiting for contributors"></td>
    <td valign="middle">Have compatible hardware, references, test results, or driver experience? Issues and contributions are welcome. Please include the device, kernel, commands, and evidence, and say whether the result was CPU-only or ran on the GPU. Keep track of where material came from, and don't contribute proprietary driver code or binaries unless you have the right to redistribute them.</td>
  </tr>
</table>

Thanks to Simon Fenney, e1zo, Alex, Garnet, monocasa, nicman24, intelminer, Incogninto, everyone sharing evidence, and of course Pipoca. The [original README](docs/history/README-SGX535-20261105.md) has the full thanks and more of the story.

<table>
  <tr>
    <td width="110" valign="middle"><img src="assets/pipocaidle.gif" width="100" alt="Pipoca resting"></td>
    <td valign="middle">The goal is serious. The documentation and commit messages don't always have to be.<br><br>— Gama</td>
  </tr>
</table>

<p align="center">
  <img src="https://stone.professorlee.work/api/stone/reMESA-devgroup/SGX535-reMESA" width="110" alt="Stone Badge">
</p>
