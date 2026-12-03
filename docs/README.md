# Documentation

## Start here

- **Testing on a GMA 500?** Read the [installation status](../README.md#installation) and the [reproduction limits](reproduction/README.md) before touching your system.
- **Checking what ran on hardware?** See the [project’s hardware results](../README.md#what-actually-worked-on-sgx535). The [November 13 development checkpoint](phase9/BETA-STATUS-20261113.md) and its [evidence summary](phase9/BETA-STATUS-20261113.json) are historical, not a release.
- **Working on the driver?** Start with the [project overview](PROJECT-OVERVIEW.md) and [implementation references](#understand-the-implementation). The [milestone record](CURRENT-STATUS.json) is also available as JSON.

## Report a test

Start a [GitHub Discussion](https://github.com/reMESA-devgroup/reMESA/discussions) if you have a Poulsbo machine available to test. For a reproducible bug, [open an issue](https://github.com/reMESA-devgroup/reMESA/issues) and include:

- Machine model, distribution, kernel version, CPU architecture, and GPU PCI ID.
- reMESA build or commit, steps to reproduce, and the relevant log or screenshot.
- Whether the session was nested or native, and which renderer the app reported. If you don't know whether it used the CPU or GPU, say so.

Remove credentials and private identifiers from logs before posting. Keep your normal boot entry and follow only the installation and rollback instructions for your exact build, when available.

## Reproduce a result

- [Triangle](reproduction/TRIANGLE.md): the first nonzero SGX readback.
- [Square](reproduction/SQUARE.md): two indexed foreground triangles in one draw.
- [Physical display](reproduction/DISPLAY.md): CPU/Xorg publication of preserved GPU pixels.
- [Reproduction limits and terminology](reproduction/README.md).

## Understand the implementation

- [Current experimental pipeline](PROJECT-OVERVIEW.md).
- [Memory and address spaces](mmu-bif.md), [Poulsbo integration](poulsbo-architecture.md), and [historical ABI](poulsbo-historical-abi.md).
- [Phase 7 reconstruction](phase7/psb-dri-re/README.md).
- [Phase 8 results and active work](phase8/README.md).
- [3D roadmap](phase8/FIRST-REAL-3D-ROADMAP.md) and [frame reuse design](phase8/REUSABLE-RENDER-FRAMES.md).

## History and evidence

- [Previous full project README](https://github.com/reMESA-devgroup/reMESA/blob/201e40d8176df6015222a7dab77ac0c4cc6c8e08/README.md): desktop components, architecture notes, roadmap, and acknowledgments.

- [Project history](history/PROJECT-HISTORY.md) and [archive policy](history/README.md).
- [First triangle full-hash manifest](phase8/FIRE3-TRIANGLE-REPRODUCTION.json).
- [Square full-hash manifest](phase8/MULTI-TRIANGLE-REPRODUCTION.json).
- [First visible triangle manifest](phase8/VISIBLE-TRIANGLE-REPRODUCTION.json).
- [Square display result](phase8/square-display-result-20261006.json).
- [Privacy audit](PRIVACY-AUDIT-20261006.md) and [cleanup inventory](history/REPOSITORY-CLEANUP-20261006.md).

Older documents describe the state at their recorded date. In particular, a
historical blocked gate does not undo the later successful experiments. Local
`references/` links require the separately obtained checkout identified by the
linked research record; they are not files included in this repository.
