# SGX544-reMESA

*Making a 2012 PowerVR potato earn its pixels again 🥹*

I'm working toward an independent Linux and Mesa driver for the PowerVR
SGX544. The target here is the Samsung GT-P5200 (SGX544_115), with Android DDK
1.12.2701748 as the reference. Thanks to Incogninto for sharing the Android
PowerVR binaries used in the research. The binaries are not in this repo.

[Leia em português](docs/README.pt-BR.md).

## What changed in r235

The P5200 libraries are stripped, but `libusc` still has seven calls to
`__assert2`. Their diagnostic strings give us six names from the internal
assembler. The table in [Names retained in libusc](docs/LIBUSC-RETAINED-NAMES.md)
shows where each name came from. We didn't recover a symbol table or the missing
debug file.

The workbench now has more pieces of USSE2 and PDS: raw vector operand selectors,
a fragment word emitter, PDS setup helpers, and two texture-state routines. When
we know where bits go but not what the GPU calls the field, the notes keep the
raw name. The original six-dword VDM fragment is still useful, but it hasn't
been submitted to the GPU. No, the potato isn't drawing triangles on its own yet.

## Build and run the host checks

Requirements: CMake, a C11 compiler, and Python 3 for the Python-based checks.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

These checks run on the CPU. Passing them says that the implemented host-side
logic behaves as expected for its test cases; it does not show that the GPU
accepts the data or that any graphics are rendered.

## What is still missing

The complete USSE2 and PDS instruction sets are not decoded. The project also
does not yet have a complete geometry command format, shader pair, initialized
render target, GPU memory-management path, DRM submission code, Gallium driver,
or physical rendering result. NIR, EGL, GBM, DMA-BUF, and Wayland integration
are not implemented. No software renderer is used as a substitute.

For the current first-triangle status and the exact gaps, see
[Independent triangle](INDEPENDENT-TRIANGLE.md).

## Where to start reading

- [Architecture overview](docs/SGX544-ARCHITECTURE.md): what is known about the
  hardware and the observed P5200 driver path.
- [Evidence coverage](docs/COVERAGE.md): implemented, partial, and unknown
  areas at a glance.
- [USSE2 and PDS status](docs/USSE2-PDS-STATUS.md): confirmed shader-related
  fields and the limits of the current findings.
- [Raw fragment code generation](docs/USSE-FRAGMENT-CODEGEN.md): one
  evidence-backed word emitter used in the GLES fragment setup path, with no
  architectural opcode names assigned.
- [Names retained in `libusc`](docs/LIBUSC-RETAINED-NAMES.md): assertion strings
  that reveal internal compiler helper names and a few additional field facts.
- [Texture-state constants](docs/TEXTURE-STATE-CONSTANTS.md): the two raw
  texture-parameter helpers, their binary provenance, and remaining unknowns.
- [USSE vector operand fields](docs/USSE-VECTOR-OPERAND-FIELDS.md): a shared
  raw type-selector subset and two extension-word placements, with no bank
  names assigned.
- [P5200 USE payloads](docs/UKERNEL-PAYLOADS.md) and
  [PDS initialization payloads](docs/PDS-INIT-PAYLOADS.md): fourteen embedded
  firmware program ranges confirmed from the hash-pinned initialization
  library; their bytes are not included and their instruction semantics remain
  unknown.
- [PDS helper notes](docs/PDS-AUX-EMITTER.md),
  [pixel path](docs/PDS-PIXEL-EMITTER.md),
  [secondary attributes](docs/PDS-SECONDARY-ATTRIBUTES.md), and
  [stage-state words](docs/PDS-STAGE-STATE.md): evidence behind the small PDS
  helpers, including a raw vertex upload-reference transform. The raw words
  are not named architectural opcodes.
- [Draw path](docs/DRAW-PATH.md): the observed route from a GLES draw call
  toward command submission, including the unresolved link.
- [CCB structure](docs/CCB-STRUCTURE.md): public SGX544 field names for the
  first two CCB words, cross-checked against the P5200 kernel writer.
- [Register notes](docs/SGX544-REGISTER-MAP.md): observed P5200 writes are kept
  separate from public register candidates for other SGX544 integrations.
- [Evidence manifest](docs/EVIDENCE-MANIFEST.json): source hashes, addresses,
  code links, and limits for recorded claims.

## Earlier work

The [r213 notes](docs/RELEASE-NOTES-R213.md) describe the first VDM fragment.
See the [compiler findings](docs/FINDINGS.md), [target test plan](docs/HARDWARE_TESTING.md)
and [SGX544 provenance](docs/PROVENANCE.md) for the earlier research and its limits.

## Evidence and licensing

The source code in this repository is MIT-licensed. Vendor binaries and Ghidra
project databases are intentionally not included. The evidence manifest records
which external artifacts informed individual findings, and each technical note
labels confirmed static observations, interpretations, and open questions.
Static analysis and host tests are not physical-device validation.

See [LICENSE](LICENSE) for the license text.
