# Comparing SGX544 debug evidence across deliveries

The Amazon and Onda packages provide kernel-side type information for two
SGX544 revisions. They do not provide equivalent DWARF in the userspace
compiler libraries. This is why this update uses debug layouts for the
Services boundary and compares the stripped compiler builds separately.

| Source | Verified artifact identity in the research notes | What it can support |
| --- | --- | --- |
| Amazon Kindle Fire HD 8.9 (2012, jem), OMAP4470, rev. 112 | `pvrsrvkm_sgx544_112.ko`, ELF32 ARM EABI5; SHA-256 `9206b92f11c687f4287f880983414b67f5a9b2de332042fed367f2c5d0cfb516`. The notes report matching the extracted member against an HTTP range of the Amazon OTA and verifying 43 DWARF compilation units. The full OTA signature was not checked. | Named kernel Services, CCB, shared TA/3D, MMU and Parameter Buffer layouts. |
| Onda V972, Allwinner A31, rev. 115 | `pvrsrvkm.ko`, ELF32 ARM EABI5; SHA-256 `bc69e7fcab6c6dd2269f9dea13bfda2f9ddd88c871866a089a099a87f07312e6`. The notes report 42 verified DWARF units. The package was from an unauthenticated third-party mirror. | A cross-check of kernel-side structures on another SGX544 revision. The userspace audit found debug links, not matching debug companions. |
| Samsung GT-P5200, rev. 115, DDK `1.12.2701748` | Stripped i386 `libusc`, pinned in the [evidence manifest](EVIDENCE-MANIFEST.json). Internal labels survived in assertion strings; these are not a recovered ELF symbol table. | Compiler writer and descriptor observations. Same SGX core revision as Onda does not establish an identical driver API or compiler behavior. |
| Cisco Cius, **SGX535** rev. 121 | Separately analyzed i386 userspace libraries with preserved debug information. | A richer reference for the SGX535 work. Its types and instructions are not assumed compatible with SGX544MP2. |

## Which boundaries coincide

The two ARM kernel modules agree on the layouts of nine inspected software
structures and on the inspected command-type enum. Among the consistent
observations are a `0x20`-byte microkernel CCB entry and a 256-entry
(`0x2000`-byte) ring, with an 8-byte control structure. The reviewed
`SGX_CCB_KICK` object is a separate `0x28c`-byte userspace Services bridge
structure. The host parser keeps handles and pointers opaque. Neither
structure is a VDM hardware packet.

On the compiler side, the Onda ARM DDK 1.10 and P5200 i386 DDK 1.12
libraries expose 142 corresponding UniFlex input descriptors after
resolving the name pointers. One raw word bounds a loop over 40-byte
compiler-side records, but the fields still lack semantic names.
The texture helpers differ: Onda initializes 17 dwords and uses a
`(p+2)*4` divisor; P5200 initializes 18 and uses `p*4+12`. The host
helpers keep the builds separate rather than generalizing either rule.

Start with [UniFlex descriptors](UNIFLEX-INPUT-DESCRIPTORS.md) for the input
side and [USP framing](USP-FORMAT.md) for the output side. The next missing
link is the transformation from the CPU-side compiler object to uploaded
USSE2/PDS payloads. No GPU submission or physical rendering follows from
these static matches.

Original detailed notes:
[Amazon, Portuguese](AMAZON-REV112-DWARF.pt-BR.md) ·
[Onda, Portuguese](ONDA-V972-REV115-DWARF.pt-BR.md).
