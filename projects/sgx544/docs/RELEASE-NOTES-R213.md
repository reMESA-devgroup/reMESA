# r213: six dwords, not a triangle yet

I wanted to stop guessing what went into this part of a draw and get one piece we could actually check. r213 follows a single GLES emitter on the GT-P5200 and writes what that emitter writes. The result is small on purpose: six dwords. It's a better starting point than a bigger packet with invented fields.

The old draft called the input to word 1 an index address. That was wrong. We can trace it to a byte at object offset `+0x2e7`, masked with `0x7f` on the way in, and see what the emitter does to it. We can't call it an index pointer just because the result has two low bits cleared. The generator now accepts raw inputs and names the unresolved values by offset instead of making up meanings for them.

## What the tests actually prove

| Check | What it covers | What it doesn't prove |
| --- | --- | --- |
| [Host library contracts](../tests/host/test_sgx544.c) | The selected host structures, fields and bounds | A complete GPU command grammar |
| [Clear-clip links](../tests/host/test_clip.c) | Encoding and checking the address links in that specific template | A working PDS program for this draw |
| [PHAS round trip](../tests/host/test_phas.py) | The documented forms, their fields and rejection cases | Arbitrary USSE2 instructions or successful execution |
| [Vector fields](../tests/host/test_vector.c) | The observed destinations, masks and selected MAD operand fields | A complete opcode or register bank map |
| [VDM writer](../tools/test_triangle_packet.py) | Six-word serialization, the selector table and rejection of invalid raw inputs | A legal stream or a rendered triangle |
| [USSE comparison](../tools/test_usse_compare.py) | Host-side comparison using synthetic shader fixtures | A binary-compatible P5200/Vita shader pipeline |

No Samsung libraries, firmware images, compiled shaders or Ghidra project are distributed here. The [VDM notes](../INDEPENDENT-TRIANGLE.md), [USSE2/PDS notes](USSE2-PDS-STATUS.md) and [clear-clip notes](3D-CLIP.md) give the binary digests and ELF addresses for checking the static observations against authorized local copies. They don't turn those binaries into build dependencies.

## What's between this and the triangle

1. Follow the two unresolved context fields and prove where their values come from. The emitter's shifts are known; the allocations those values may refer to aren't.
2. Establish the surrounding VDM state and connect vertex/index data to a minimal PDS dispatch. Keep the clear-clip path separate from ordinary drawing.
3. Build a usable vertex/fragment shader pair for this revision and verify which resources it needs.
4. Set up mapping, render target, tile and parameter memory through a documented device path. Retain resources until completion is known.
5. Compare a clear-only run with a real independent draw on the tablet. If only the installed driver or a synthetic host fixture passed, say that and stop short of calling it independent.

The host suite is progress. The milestone is still one triangle with our own submission and independently verified pixels.
