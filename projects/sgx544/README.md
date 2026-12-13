# SGX544 open driver research

**Status: early reverse-engineering workbench. This is not yet a graphics driver.**

This project studies the PowerVR SGX544 used in devices such as the Samsung
GT-P5200. It turns specific observations from the shipped driver into small,
reviewable tools and documents how each observation was checked. The goal is
to build an independent Linux and Mesa driver over time.

[Leia em português](docs/README.pt-BR.md).

## What works today

- A small C library reads selected SGX544-related data structures and preserves
  unknown words instead of guessing what they mean.
- Experimental tools reproduce a few observed USSE and PDS data-building
  operations. They do **not** decode the complete shader instruction sets.
- A texture-state helper reproduces two raw `libusc` operations: constant-offset
  decomposition and an 18-word defaults initializer. Their field meanings and
  hardware sampling behavior are not known.
- A partial six-word draw-command fragment can be inspected and written when
  its raw input fields are supplied. It has not been submitted to the GPU.
- Host-side tests check these parsers and transformations using known test
  inputs.
- Ghidra scripts help collect function, caller, and instruction evidence.

The code is useful for reviewing and extending the reverse engineering. It does
not currently render a triangle or accelerate graphics.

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

- [Cross-revision DWARF evidence](docs/SGX544-DWARF-COMPARISON.md): what the
  Amazon and Onda kernel modules establish, and what they cannot tell us
  about the stripped compiler libraries.

- [Architecture overview](docs/SGX544-ARCHITECTURE.md): what is known about the
  hardware and the observed P5200 driver path.
- [Evidence coverage](docs/COVERAGE.md): implemented, partial, and unknown
  areas at a glance.
- [Release notes r243](docs/RELEASE-NOTES-R243.md): this snapshot's new
  cross-revision findings, parsers and host validation limits.
- [Release notes r244](docs/RELEASE-NOTES-R244.md): USP envelope and type-1
  parser progress, with remaining record types kept explicit.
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
- [UniFlex input descriptors](docs/UNIFLEX-INPUT-DESCRIPTORS.md): 142 compiler
  input descriptors compare identically across Onda and P5200 userspace; these
  are not SGX544 hardware opcodes.
- [USP compiler container](docs/USP-FORMAT.md): the canonical envelope,
  type-1 arrays and later record boundaries, with payload semantics left opaque.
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
  first two CCB words, cross-checked against the P5200 kernel writer and
  Amazon SGX544 rev. 112 DWARF.
- [Amazon SGX544 rev. 112 DWARF](docs/AMAZON-REV112-DWARF.pt-BR.md): recovered
  kernel symbols and CCB, TA, MMU, heap, and Parameter Buffer layouts, with
  strict revision and provenance limits. The vendor binary is not included.
- [Onda V972 SGX544 rev. 115 DWARF](docs/ONDA-V972-REV115-DWARF.pt-BR.md): a
  cross-revision check of the Services kick ABI and command-class enum, plus
  the static kernel submission path. Onda userspace libraries lack DWARF;
  they remain useful only for stripped-binary comparison.
- [Register notes](docs/SGX544-REGISTER-MAP.md): observed P5200 writes are kept
  separate from public register candidates for other SGX544 integrations.
- [PDS register candidates](docs/PDS-REGISTER-CANDIDATES.md): public
  SGX544 clock-gate and invalidation fields, with provenance, limits, and a
  hash-gated extraction tool.
- [P5200 heap map](docs/P5200-HEAP-MAP.md): all 13 static heap records,
  including TA, tiling, Parameter Memory, SyncInfo, USE and PDS ranges, with
  public ABI field cross-references and a DDK configuration comparison.
- [P5200 PB grow/shrink path](docs/PB-GROW-SHRINK.md): static helper behavior
  and the direct-kick argument gate that prevents claiming PB growth on the
  normal observed call path.
- [P5200 draw-count helper](docs/GL-DRAW-COUNT.md): per-mode arithmetic and
  candidate word-0 construction on one `glDrawArrays` worker path.
- [Evidence manifest](docs/EVIDENCE-MANIFEST.json): source hashes, addresses,
  code links, and limits for recorded claims.

## Evidence and licensing

The source code in this repository is MIT-licensed. Vendor binaries and Ghidra
project databases are intentionally not included. The evidence manifest records
which external artifacts informed individual findings, and each technical note
labels confirmed static observations, interpretations, and open questions.
Static analysis and host tests are not physical-device validation.

See [LICENSE](LICENSE) for the license text.
