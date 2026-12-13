# The SGX544 UniFlex output container

USP is a serialized compiler result. The Onda userspace compiler writes it,
and GLESv2 reads it into a CPU-side object associated with the shader. This is
not evidence that the entire container is executable USSE2 code, that it can
be copied directly to an instruction heap, or that a draw has run on SGX544.

## Evidence and revision boundaries

The observations below are static. ELF virtual addresses and Ghidra addresses
are distinct: the imports used here apply a `+0x10000` image base. Names of
the form `FUN_…` are Ghidra labels, not recovered linker symbols.

| Artifact | Evidence |
| --- | --- |
| Onda V972 `libusc.so`, DDK 1.10, SHA-256 `fe884da58f94aa4ec5cdada726939dcbf299ef81ee3a554c791058bd0c30d187` | `PVRUniFlexCompileToUspBin` (ELF `0xe82a4`) calls the writer (ELF `0xece54`) twice. The first pass measures; the second writes into an allocated buffer and checks the final size. The writer uses separate callbacks for 16-bit and 32-bit units. |
| Samsung GT-P5200 `libusc.so.1.12.2701748`, SHA-256 `7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b` | The writer at ELF `0x133390` emits the canonical magic and version, stores total size minus 12, and emits the opening and terminal tags. It does not independently establish the Onda payload grammar. |
| Onda V972 rev. 115 GLESv2, SHA-256 `22bfef07ace7fe54c1595e66f2c757093eb6f415fc30dd4dc3830e9ee589a7be` | The reader at ELF `0x42a68` checks the envelope and consumes the type-1 fixed block and its counted regions. It proceeds through subsequent records and validates the final cursor. |
| Onda `libglslcompiler.so`, SHA-256 `3b7caa8bae31c174769fc472510c4beef8f448b39b791794378c77a7e7516eb0` | The observed call path leads from `GLSLCompileToUniflex` through an adapter to `PVRUniFlexCompileToUspBin`. In GLESv2, the parser is given the pointer at offset `0x98` in the UniFlex object. |

The Onda userspace libraries examined here have neither DWARF nor a full
`.symtab`. The DWARF-bearing **SGX535** package from Cisco Cius helps explain
why analysis of that older core could start from richer evidence. It is not
a source of SGX544MP2 field definitions, not an ABI match, and not included
in this import. Keep the Onda DDK 1.10 and P5200 DDK 1.12 findings separate.

## Envelope

All numeric fields in this canonical variant are little-endian.

| Byte offset | Size | Observed field |
| --- | ---: | --- |
| `0x00` | 4 | Raw marker `0x55535020` |
| `0x04` | 4 | Version `0x25` |
| `0x08` | 4 | Number of bytes after the 12-byte prefix, including the terminator |
| `0x0c` | 4 | First record tag, `1` |

The Onda reader has another callback path when the marker is `0x00000055`.
Its encoding is unresolved and this inspector deliberately does not parse it.

## Record 1

The fixed part occupies 124 bytes, from `0x10` through `0x8b` inclusive.
The names below describe the reads, not their architectural meaning.

| Absolute offset | Width | What the reader uses it for |
| --- | ---: | --- |
| `0x10` | 4 | Reads the optional bitmap only when this raw word equals 1 |
| `0x28` | 4 | Number of 4-byte words |
| `0x4e` | 2 | Count A, 12-byte records |
| `0x50` | 2 | Count C, 12-byte records |
| `0x52` | 4 | Count B, 12-byte records |
| `0x56` | 2 | Number of 6-byte records |
| `0x82` | 2 | Bit count for the optional bitmap |
| `0x84` | 2 | Bit count for the next bitmap |
| `0x86` | 2 | Number of 4-byte pairs of halfwords |

The variable regions follow the order **words, A, B, C, short records,
optional bitmap, second bitmap, pairs**. Bitmap storage rounds each count
up to 32-bit words. The host inspector bounds those regions and leaves the
payload content raw; it does not reproduce every vendor validity check.

## Later records

Extents below **exclude** each 4-byte record tag.

| Tag | Observed payload | Bytes |
| ---: | --- | ---: |
| 2 | A 16-bit count, 18-byte descriptor, counted halfwords, then counted dword pairs | `20 + 10 × count` |
| 3 | Two dwords and a halfword | 10 |
| 4 | One halfword | 2 |
| 5 | Halfword, 18-byte descriptor, dword, 12 halfwords, and an eight-byte variant | 56 |
| 6 | 18-byte descriptor, dword and 26 halfwords | 74 |
| 7 | 20 dwords and a halfword | 82 |
| 8 | Terminator, no payload | 0 |

`sgx544-inspect usp FILE` checks the envelope, count arithmetic,
record ordering and end-of-file boundary. If tags 2–7 are present, a
correctly framed container deliberately returns `PARTIAL`; that result
does not mean those fields were decoded. Unknown tags, unsupported
versions, truncation and a size mismatch are rejected.

## How to reproduce and what remains

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure -R 'usp-container'
```

The tests construct their inputs on the host. The release contains no
compiler-produced USP capture, vendor binaries or debug databases, and
these tests do not qualify the hardware. The next evidence to collect is
one independently generated USP sample from a matched compiler and
consumer, then the handoff from the parsed object to USSE2/PDS upload
and submission. Until then, do not call this a shader assembler, a
working draw path, or a hardware ABI.

[Portuguese research notes](USP-FORMAT.pt-BR.md) ·
[Evidence manifest](EVIDENCE-MANIFEST.json)
