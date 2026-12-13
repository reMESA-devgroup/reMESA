# SGX544 independent triangle research kit

Target: Samsung GT-P5200, SGX544_115, Android DDK 1.12.2701748.
This is a research kit for an independent driver. It reproduces one observed
GLES emitter fragment offline and analyzes public PS Vita shader examples.
It has no native GPU submission path. The first independent triangle remains
unfinished.

## Reproduce

Use Python 3.8+, CMake 3.16+ and a C11 compiler on Linux.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j2
    ctest --test-dir build --output-on-failure
    python3 tools/triangle_packet.py tests/host/triangle-input.json triangle-out

Use a fresh output folder. The JSON values are synthetic raw emitter fields. The output contains only a
24-byte, six-dword fragment and a JSON record.
It does not contain shader code, VDM state setup, PDS programs, parameter data,
actual index or vertex buffers, a kernel submit request, or a completion fence.
Its values do not point at allocated device memory. Do not submit this packet.

## One observed draw-command fragment (VDM candidate)

Source is the P5200 GLESv2 ELF32 i386 library with SHA-256
2d8c70a0e4432f2b9dddc85fe8ae38a0f2421621fa60064ca7e57aa73ef8f91c.
Coordinates below are ELF VAs. Reproduce them with
i686-linux-gnu-objdump -d and the read-only words with objdump -s.

The function at VA 0x5bea0 writes a six-dword record after obtaining space
via 0xc690. These stores are direct observations:

| Word | Evidence | Observed write |
|---|---|---|
| 0 | 5c060–5c06f | 0x81c00000 OR selector-table bits OR raw word0 operand; in the candidate `glDrawArrays` worker path the operand is the `GetNumIndices` helper output |
| 1 | 5c080–5c083 | stack argument 5 masked with 0xfffffffc |
| 2 | 5c086–5c099 | stack arguments/outputs ORed with 0x01000000 |
| 3 | 5c09f | literal 0x003fffff |
| 4 | 5c0a5–5c0c8 | row-relative offset at context +0x14e4 shifted right four, OR stack output |
| 5 | 5c0a5–5c0c8 | value at context +0x14e8 shifted right four, OR stack output |

The selector table at rodata VA 0x95680 has eight observed dwords
[8,4,4,4,0,12,16,8]. Their primitive meanings have not been verified.
Before the worker dispatch, `glDrawArrays` also calls a separate `GetNumIndices`
helper with the raw mode and count. In the candidate worker path, its result
is ORed into word 0 with the mode selector bits and `0x81c00000`; the word's
hardware meaning remains unknown.
The exact numeric transforms are documented in
[GL-DRAW-COUNT.md](docs/GL-DRAW-COUNT.md).
Word 1's producer is the byte at object offset +0x2e7, masked with 0x7f
before being passed. It is not identified as an index address. A fresh
headless Ghidra cross-reference and the helper body show that +0x14e4 receives
a row-relative queue offset from `rows[3]`, not a GPU virtual address. The
meaning of +0x14e8 and the resulting packed words remains unknown. The
generator therefore takes raw caller values and preserves their unknown
meaning. It reproduces only operations visible in this call path. It does not
generate a complete VDM stream or connect this fragment to the example
indices. For the candidate `glDrawArrays` worker, derive the raw word-0
candidate with `sgx544-inspect p5200-gl-drawarrays-word0 MODE COUNT`. That is
still one word, not a VDM submission. See [DRAW-PATH.md](docs/DRAW-PATH.md) and
[GL-DRAW-COUNT.md](docs/GL-DRAW-COUNT.md) for evidence.

## Why this is not yet a triangle

The fixture contains no connected vertex data or shader. An independent
triangle requires all of these before any submission can be valid:

1. A documented SGX544 register and reset/init sequence for this device revision.
2. Device memory mapping, MMU directory and PTE state, and correct permissions.
3. Actual usable USE code for a vertex shader and a fragment shader, with PDS
   tasks that fetch attributes, load constants and dispatch each program.
4. Confirmed command-stream state, viewport, tile regions, render target and
   parameter-memory allocations.
5. Kernel submission through the real device ABI, synchronization, completion
   and safe framebuffer readback.
6. A controlled hardware observation that distinguishes the drawn triangle
   from a clear-only result.

One part of item 3 is now traced statically in the P5200 driver: the vertex
setup allocates a secondary upload block, stores its descriptor at `stage+0x190`,
and places its packed GPU address in dword 13 of the auxiliary-emitter input.
The emitter output is mapped, its base/offset are written into the user command
ring, and `DoKickTA` publishes ring metadata in the kick payload. The CCB
receives sync metadata, but the analysis has not shown that firmware fetches
the ring contents or executes this block. The path therefore does not
establish shader dispatch or make a triangle ready for submission. See
[PDS-SECONDARY-ATTRIBUTES.md](docs/PDS-SECONDARY-ATTRIBUTES.md).

The current PHAS, VMAD field and vector mask tools decode selected instruction
fields. They do not assemble either shader. The separate clear-clip example
shows three PDS/USE address relocations. It is initialization code for a
workaround, not a draw PDS program. The public GT-P5200 firmware blobs reveal
part of initialization and the kernel CCB path. They do not supply the missing
native driver.

Round 230 confirmed two USE-program byte ranges embedded in the P5200
`libsrv_init` library and copied to device-memory allocations. Their loader
labels and hashes are documented in
[UKERNEL-PAYLOADS.md](docs/UKERNEL-PAYLOADS.md). The instruction encoding,
startup path, command-ring consumer and physical execution are still unknown;
finding the payloads does not complete shader dispatch or make a triangle
submittable.

The file tests/device/triangle.c draws through whatever EGL driver is
already installed. It is a device/driver reference test only. It does not
test this independent packet writer and is not proof of independent acceleration.
The WebGL probe also runs through the installed browser driver. Neither one is
a replacement or validation of an open submission path.

## Provenance and limits

The research artifacts stay outside this source kit. No Samsung binary,
firmware, generated proprietary pseudocode, or extracted instruction bytes are
included. To reproduce the static field evidence, obtain the authorized local
P5200 reference binaries and compare their hashes with the evidence ledger.
The test fixture itself uses synthetic integers and validates only host-side
serialization.
