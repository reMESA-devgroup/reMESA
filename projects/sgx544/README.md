# SGX544-reMESA

*Making a 2012 PowerVR potato earn its pixels again 🥹*

An experimental, open-source Mesa/Gallium driver project for the **PowerVR SGX544**.

**Special thanks to Incogninto** for sharing the Android PowerVR driver binaries that made this investigation possible.

I'm also working on [SGX535-reMESA](https://github.com/gabrieelgama/SGX535-reMESA), which started as an attempt to bring hardware-accelerated 3D graphics back to Intel's Poulsbo chipset. Now I'm giving the SGX544 a shot too.

## Where things stand

**r213: we can reproduce one piece of the P5200 draw stream offline. No, the potato isn't drawing triangles on its own yet. 💀**

The target for this round is the Samsung GT-P5200, **SGX544_115**, with Android DDK 1.12.2701748 as the reference. The little host tool now writes the six dwords I traced in one GLES VDM emitter. That's a concrete chunk of work, but it isn't a whole draw. The inputs in the fixture are made up. We don't map them to GPU memory, touch the kernel, or send them to the chip.

What landed:

- A C11 library and `sgx544-inspect` for parsing selected stream/register structures and working with the observed PHAS forms and vector fields. These are not a full USSE2 or PDS assembler.
- A six-dword [VDM fragment writer](tools/triangle_packet.py) and a synthetic fixture. The [triangle notes](INDEPENDENT-TRIANGLE.md) show exactly where each word came from.
- [Clear-clip notes](docs/3D-CLIP.md) with three PDS/USE address links from the original init path. Clear-clip is an init workaround, not an attribute-fetch program.
- An offline [USSE comparison tool](tools/usse_compare.py). It keeps P5200 and PS Vita observations separate; sharing a PowerVR name isn't proof that the encodings transfer.
- Two [device reference probes](tests/device/), written for the driver already installed on the tablet. They can't test the independent command path, because that path doesn't exist yet.

The earlier compiler work is still relevant: `glCompileShader`, the dynamic `libglslcompiler.so` loader, the `GLSLCompileToUniflex` entry point, and the UniPatch lifecycle give us places to follow the shader path. See the [findings](docs/FINDINGS.md). Finding the entry point is not the same as finding or implementing the machine-code encoder.

## Level 2: a bit more of the P5200 draw path

The new notes follow `glDrawArrays` to a candidate for the six-dword writer,
then pick up the PDS data prep: pixel vectors, secondary attributes, and a
two-word stage-state record. I can explain where those two words come from.
I still can't point to the TA/CCB field that carries them to the GPU.

- [Draw path](docs/DRAW-PATH.md) and [architecture notes](docs/SGX544-ARCHITECTURE.md)
- [Auxiliary PDS emitter](docs/PDS-AUX-EMITTER.md), [pixel path](docs/PDS-PIXEL-EMITTER.md),
  [secondary attributes](docs/PDS-SECONDARY-ATTRIBUTES.md), and [stage state](docs/PDS-STAGE-STATE.md)
- [Register map](docs/SGX544-REGISTER-MAP.md), [render context bridge](docs/SGX544-ROUND205-RENDER-CONTEXT-BRIDGE.md),
  and [evidence manifest](docs/EVIDENCE-MANIFEST.json)
- [Coverage](docs/COVERAGE.md) · [Leia em português](docs/README.pt-BR.md)

This update brings in the notes. The newer host helpers mentioned in them
are from the separate research archive. No GPU run for this round, and
still no independent triangle. 💀

## Try it on the host

From `projects/sgx544`, with a C11 compiler, CMake 3.16+ and Python 3.8+:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
python3 tools/triangle_packet.py tests/host/triangle-input.json triangle-out
```

`triangle-out` must be a new directory. The generator writes a 24-byte little-endian fragment and `record.json`, which records the raw inputs and all six words. If you're checking the included fixture, the words are `81c00003 00001000 01000000 003fffff 00000200 00000003`. Passing that test means we can pack those words correctly on a host; it doesn't mean they're safe to submit or that a pixel changed.

The standard suite doesn't need Samsung files. The separate [optional clear-clip test](docs/3D-CLIP.md#reproduce-from-the-project-root) accepts only a matching local ELF by SHA-256. For what changed in this import and what I'd test next, see the [r213 notes](docs/RELEASE-NOTES-R213.md).

## What I'm trying to do

Build an independent Mesa/Gallium driver, learn how SGX544 programs are compiled and submitted, and eventually test real rendering on hardware. Some infrastructure from SGX535-reMESA may be reusable, but SGX544 differences need their own verification.

I don't own an SGX544 device. The initial binaries came from Incogninto; hardware testing depends on future access and coordination.

## Research notes

- [Findings and evidence levels](docs/FINDINGS.md)
- [Compiler callbacks and offsets](docs/COMPILER_INTERFACE.md)
- [Function map](docs/FUNCTION_MAP.md)
- [Shader pipeline and unknowns](docs/SHADER_PIPELINE.md)
- [Hardware testing plan](docs/HARDWARE_TESTING.md)
- [Roadmap](docs/ROADMAP.md)
- [Provenance and clean-room rules](docs/PROVENANCE.md)
- [Research log](docs/RESEARCH_LOG.md)

## Clean-room policy

No proprietary PowerVR libraries, disassembled implementation bodies, or copied driver code are distributed here. This repository is for independently written code, tests, and documentation of observed behavior. Symbol names and offsets in the research notes are analysis references, not claims of public API stability.

## License

MIT. See [LICENSE](LICENSE).

## One more thing

I already spent almost a month figuring out what a single instruction meant on the SGX535.
something is coming

Probably not. 💀
