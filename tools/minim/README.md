# MiniM disassembly tools (experimental)

Offline tools for raw, little-endian MiniM instruction streams. The expander
produces 32-bit Meta GP words and an optional map back to compressed byte
offsets. It does not parse firmware containers, execute code, access the GPU,
or establish which instruction mode a device uses. The descriptor table is
not an architectural completeness claim.

Python 3.10 or newer, no Python packages required. Download `target-meta/minim.h`
from the [pinned public QEMU source](https://raw.githubusercontent.com/img-meta/qemu/0a2402860228198ae2729048f1de05aeedb7d642/target-meta/minim.h).
From this directory, given that downloaded file:

```sh
python3 import_qemu_table.py /path/to/minim.h
python3 -m unittest -v
python3 metag_minim.py unpack input.minim expanded.bin --map offsets.json
metag-elf-objdump -D -b binary -m metag -EL expanded.bin
```

The table importer verifies the pinned SHA-256 before generating the ignored
local cache. The last command requires GNU Binutils built with Meta support
(e.g. 2.32, configured with `--target=metag-elf`). Expanded objdump addresses
are **not** original MiniM PCs; use the JSON map. Raw disassembly cannot infer
code/data boundaries. Default decoding rejects odd, truncated and unmatched
input; `--allow-unmatched` emits a marked placeholder and is diagnostic only.
Never treat a placeholder as a real instruction or execute expanded output.

The optional `pack-gp` subcommand is a restricted inverse of the descriptor
mapping, not an assembler. It rejects non-encodable words. Its output is padded
to a multiple of four bytes; the emitted map excludes padding.

License: this isolated tool retains its `LGPL-2.1-or-later` source headers
and the QEMU notices in [data](data). It is not relicensed by the reMESA root
MIT license. The pinned table comes from QEMU, not firmware; see
[provenance](data/MINIM-TABLE-PROVENANCE.md). No firmware, proprietary listing,
or manufacturer-derived fixture is distributed here.
