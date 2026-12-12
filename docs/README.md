# reMESA documentation

Use this page to find the right guide. The [project README](../README.md) describes the current public testing and installation status. Dated checkpoints are research records, not release notes.

| I want to… | Start here |
| --- | --- |
| Test a GMA 500 machine | [Installation status](../README.md#installation) and [what to include in a report](#report-a-test). |
| Check what actually ran | [Verified results and how to read the evidence](#reproduce-a-result). |
| Run Wayland on Intel GMA 500 (Poulsbo) | [Mini 12 desktop results and limits](wayland-intel-gma500-poulsbo.md). |
| Work on the driver | [Technical map by subsystem](TECHNICAL-MAP.md) and [Mesa/Gallium development records](phase9/README.md). |
| Follow upstream plans | [Mesa upstream plan](#mesa-upstream-plan). |
| Find an old report | [Project history](history/PROJECT-HISTORY.md), [hardware evidence index](hardware-evidence/README.md), or the [document catalog](DOCUMENT-CATALOG.md). |

## Report a test

Start a [GitHub Discussion](https://github.com/reMESA-devgroup/reMESA/discussions) if you have a Poulsbo machine available to test. For a reproducible bug, [open an issue](https://github.com/reMESA-devgroup/reMESA/issues) and include:

- Machine model, distribution, kernel version, CPU architecture, and GPU PCI ID.
- reMESA build or commit, steps to reproduce, and the relevant log or screenshot.
- Whether the session was nested or native, and which renderer the app reported. If you don't know whether it used the CPU or GPU, say so.

Remove credentials and private identifiers from logs before posting. Keep your normal boot entry and follow only the installation and rollback instructions for your exact build, when available.

## Reproduce a result

- [First triangle](reproduction/TRIANGLE.md) and [indexed square](reproduction/SQUARE.md): exact GPU readbacks.
- [Physical display](reproduction/DISPLAY.md): publication of preserved pixels via CPU/Xorg, not direct SGX scanout.
- [GLXGears](reproduction/GLXGEARS.md): a scoped historical GPU test, not an API conformance result.
- [Reproduction limits](reproduction/README.md): what can be checked offline, what needs the original bundle, and what a new hardware run requires.

## Understand the implementation

Start with the [technical map](TECHNICAL-MAP.md) for memory, PDS/USSE, rasterization, textures, and desktop integration. The [early pipeline overview](PROJECT-OVERVIEW.md) describes the fixed bring-up path. For later work, use the [Phase 9 guide](phase9/README.md). Neither is an installation guide.

## Mesa upstream plan

**reMESA** is the name of the independent project and its experimental MSVDX video driver. The upstream plan below is a proposal, not an accepted Mesa driver.

The proposed submission order is:

1. **MSVDX:** hardware video decoding (VA-API).
2. **SGX535:** 3D graphics, starting with Intel GMA 500 (Poulsbo).
3. **SGX544:** later 3D work, separate from the initial SGX535 submission.

## History and evidence

- [Archived lab notes and early reports](https://github.com/reMESA-devgroup/reMESA/tree/7068bd04c697b1818f3c2bb65984d201b9189d3e/docs): browse the original files at their old paths.

- [Previous full project README](https://github.com/reMESA-devgroup/reMESA/blob/201e40d8176df6015222a7dab77ac0c4cc6c8e08/README.md): desktop components, architecture notes, roadmap, and acknowledgments.
- [October 6 milestone record](CURRENT-STATUS.json): despite its filename, this JSON describes the old fixed workload as of 2026-10-06.
- [November 13 checkpoint](phase9/BETA-STATUS-20261113.md) and [evidence summary](phase9/BETA-STATUS-20261113.json): a historical development target, not a release.
- [Phase 8 archive](phase8/README.md), [hardware evidence index](hardware-evidence/README.md), and [archive policy](history/README.md).

**Maintaining these docs:** keep new entry points in this index, label reports with the date and evidence type (physical GPU, CPU/display, offline, or pending), and leave hashed evidence and source snapshots at their original paths. Local `references/` links name separately obtained material, not content bundled in the repository.
