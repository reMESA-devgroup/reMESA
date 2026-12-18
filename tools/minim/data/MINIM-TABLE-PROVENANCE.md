# MiniM descriptor table provenance

`minim-table-qemu-meta-v1.3.1.json` is a machine-readable extraction of the
descriptor rows in `target-meta/minim.h` from
[`img-meta/qemu`](https://github.com/img-meta/qemu), branch `meta-v1.3.1`,
commit `0a2402860228198ae2729048f1de05aeedb7d642`.

The source archive used for the Cius analysis had SHA-256
`7c98451870f940ddce447f9ec6c19037501694b82f6c577d8ed63496e15d2920`; the
original `minim.h` SHA-256 was
`91485eeef70f8c9c7749ccba348d102376595492833b467fab2d9b16e6db8c52`.

The source QEMU repository uses GPL-2.0 for the emulator and LGPL-2.1 for
library code; copies of its `COPYING` and `COPYING.LIB` are included here.
`tools/metag_minim.py` independently implements the descriptor matching,
bit-field expansion and inverse compaction against this public table. Neither
the table nor the decoder is firmware code. No Cisco or proprietary MSVDX
instruction is included in Prisma firmware.

This publication subset does not include the extracted table. The local
importer checks the pinned header digest and removes the table terminator
before storing the descriptors in an ignored data cache. QEMU's
`target-meta/translate.c` includes this header and carries the upstream
Imagination Technologies copyright and LGPL notice; original license copies
for the QEMU tree and its library code are retained without changes.
