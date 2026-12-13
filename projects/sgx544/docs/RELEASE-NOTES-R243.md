# Release notes r243

This source snapshot adds two kinds of static evidence: an Onda V972 SGX544
rev. 115 kernel module with DWARF, and a second, stripped Onda userspace build
for comparison with the P5200 DDK. The Onda package came from a third-party
mirror and was not authenticated as official firmware. No vendor binary,
source code, normalized vendor table, or Ghidra project is included.

## Added

- A host parser and test for the `0x28c`-byte Services `SGX_CCB_KICK` bridge
  object, plus the observed software command-class enum. Handles and pointers
  stay opaque. This is a driver ABI structure, not a hardware packet.
- Hash-gated DWARF extraction for structures and signed enums, plus a layout
  comparator. Nine software structures and the enum match between Amazon
  SGX544 rev. 112 and Onda rev. 115 module DWARF.
- Separate Onda texture helpers reflecting its DDK 1.10 `libusc` build: its
  raw offset divisor is `(p+2)*4` and its initializer writes 17 dwords. The
  P5200 DDK 1.12 helper uses `p*4+12` and writes 18 dwords. The first 17
  initializer values match.
- A hash-gated ELF32 extractor for 142 UniFlex compiler-input descriptors.
  The raw scalar fields and resolved names match across the Onda ARM and P5200
  i386 `libusc` files. One compiler consumer uses the second field as a bound
  for a `0x28`-byte record loop; its formal field name remains unknown.

## Validation

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

The same 20 CTest cases pass in Release and UndefinedBehaviorSanitizer builds.
The tests run on the host CPU. They validate parsers, reconstructed helper
behavior, and metadata extraction; they do not execute vendor libraries or
validate GPU command acceptance, rendering, or physical acceleration. No
SGX544 hardware test or remote publication is included in this release.
