# UniFlex input instruction descriptors

This note records a compiler-interface table recovered from two stripped
`libusc` binaries. It is useful context for a future NIR-to-UniFlex frontend.
It is **not** an SGX544 USSE2 instruction table, a PDS ISA table, or a GPU
opcode map.

## Sources and method

| Build | Artifact | SHA-256 | Format |
|---|---|---|---|
| Onda V972, SGX544 rev. 115, DDK 1.10 `1.10@2379759` | `libusc.so` | `fe884da58f94aa4ec5cdada726939dcbf299ef81ee3a554c791058bd0c30d187` | ELF32 ARM little-endian |
| Samsung P5200, SGX544 rev. 115, DDK 1.12 `1.12.2701748` | `libusc.so.1.12.2701748` | `7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b` | ELF32 i386 little-endian |
| Onda compiler consumer | `libglslcompiler.so` | `3b7caa8bae31c174769fc472510c4beef8f448b39b791794378c77a7e7516eb0` | ELF32 ARM little-endian |
| P5200 compiler consumer | local reference `libglslcompiler.so` | `8b87c1c3bbc8e3f3f0e53ccc7869e176812fd29a0516e4ca8fafa56c689c51b8` | ELF32 i386 little-endian |

The Onda package came from a third-party mirror and was removed from Downloads
after the user-space debug-link audit. The extracted libraries remain only in
a temporary analysis directory. The P5200 artifact is the locally analyzed
file already identified in the evidence manifest. Neither library nor any
decompiler output is included in this source tree.

Both libraries export `PVRUniFlexGetInputInstDesc`. Its compiled code accepts
an index from 0 through 141 and returns a pointer computed with a 12-byte
stride. Indices above 141 return null. In the Onda ELF, the PC-relative literal
at `.text+0xe8740` resolves the table base to `.data.rel.ro.local` VA
`0x137b64`. In P5200, the PC thunk and `lea` at `.text+0x12bb81` resolve the
base to `.data.rel.ro.local` VA `0x1adbc0`.

The reusable [`uniflex_input_descriptors.py`](../tools/uniflex_input_descriptors.py)
tool parses ELF32 little-endian section headers, requires the table range to
fit an allocated section, hash-gates the input when requested, preserves the
three raw dwords, and resolves the third dword as a string pointer. It does not
assign meaning to the two numeric fields.

Example commands, when the local artifacts are available:

```sh
python3 tools/uniflex_input_descriptors.py /path/to/onda/libusc.so \
  --table-vaddr 0x137b64 \
  --expected-sha256 fe884da58f94aa4ec5cdada726939dcbf299ef81ee3a554c791058bd0c30d187

python3 tools/uniflex_input_descriptors.py /path/to/p5200/libusc.so \
  --table-vaddr 0x1adbc0 \
  --expected-sha256 7b589130c73fe29fb7b5aa1869103be774130f31d268231976e165d3dc0de82b
```

## Result

After resolving the name pointers, all 142 table rows match between the two
builds: both raw dwords and the associated text are identical at each index.
The third raw dword differs because each binary points to strings at different
addresses. Representative names include `ADD`, `MAD`, `LDGATHER4`, `IF`,
`TEXWRITE`, `ATOM_ADD`, and `REINTERP`. The full normalized vendor table is
not checked into the repository; it can be regenerated from a locally
authorized binary with the hash-gated tool.

This establishes a shared UniFlex input-descriptor mapping across these two
userspace builds. Consumer analysis narrows one raw field's use without giving
it an architectural name: in Onda `libglslcompiler.so`, the caller at ELF
`.text+0x19d44` calls the getter, then loops from instruction-node offset
`+0x58` in `0x28`-byte steps until a count loaded from descriptor word 1 is
reached (`.text+0x19d80–0x19dac`). The P5200 caller at the relocation for
`.text+0x24fae` performs the same `count * 0x28` bound and scans records from
node `+0x58` (`.text+0x24fc2–0x24fff`). Thus word 1 is used as a count for
compiler-side records in both builds. Whether every such record should be
called a source operand remains an interpretation. Word 0 is tested for zero
and gates a special case: when nonzero, the Onda caller checks whether node
field `+8` equals 16 and may rewrite node field `+4` from a stack table
(`.text+0x19d4c–0x19d70`). The semantic label for word 0 and those node fields
remains unknown.

The descriptor mapping still does not establish the operation's lowering,
USSE2 opcode bits, register-bank selection, instruction size, PDS dispatch,
or whether every descriptor is usable on this GPU. No SGX535 opcode
definitions are used.

Ghidra 12.1.4 independently recognized the Onda export at Ghidra address
`0xf871c` (ELF VA plus `0x10000`) and decompiled its index bound and 12-byte
stride. ARM `llvm-objdump` provided the independent instruction and
PC-relative-address cross-check. The Ghidra project is temporary and excluded
from the source tree.
