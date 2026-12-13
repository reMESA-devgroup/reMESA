# Register map: P5200 observations and public SGX544MP candidates

The table deliberately has two evidence domains. P5200 kernel writes use offsets relative to the mapped base passed to `OSWriteHWReg`. Public SGX544MP/A83T documents give a core-relative map. The offset difference is not silently normalized.

## P5200 local observations

| Offset used by P5200 DDK | Value | Evidence | Meaning |
|---:|---:|---|---|
| `0x8ac0` | `1` | `pvrsgx.ko` `SGXInitialise`, `.text+0x2a073` (source report round 193) | Write observed; role is not renamed here |
| `0x8ac8` | `1` | `pvrsgx.ko` `SGXScheduleCCBCommand`, `.text+0x2bc1a..0x2bc27` | Write follows CCB producer-index commit; report infers a CCB kick/doorbell |

The analyzed `pvrsgx.ko` has SHA-256 `aa0320a5ba477d5e4d394f74f1f16e71fc1a91921f170f768ff267422923072d`. An `i686-linux-gnu-objdump` re-read of `.text+0x2bc0e..0x2bc27` confirmed `mov $0x8ac8,%edx`, `mov $1,%ecx`, then the relocated call to `OSWriteHWReg`. The helper at `.text+0x2460` adds EDX to the passed base and stores ECX at the resulting address. This confirms the literal offset used by the P5200 binary; it does not establish the physical base mapping or observe a hardware write.

## External public SGX544MP/A83T candidates

The public [SGX544MP register table](https://linux-sunxi.org/SGX544MP/Registers) attributes its list to published Imagination code and identifies an A83T 64 KiB register window. It lists `EVENT_KICK2` at `0x0ac0`, `EVENT_KICKER` at `0x0ac4`, and `EVENT_KICK0` at `0x0ac8`. The accompanying [PVRSGX_hwdoc Release 1.0](https://app.readthedocs.org/projects/pvrsgx-hwdoc/) contains a core revision field split into designer/major/minor/maintenance bytes and SOFT_RESET fields for BIF, VDM, DPM, TE, MTE, ISP, TSP, PDS, PBE, TCU, UCACHE, ITR, TEX, IDXFIFO and TA.

The public values differ from the P5200 offsets by `0x8000`. This can reflect a device-integration or mapping-base difference, but the available evidence does not prove that explanation. The SGX544MP/A83T candidates are represented in code through `sgx544_public_register_candidates()` and `sgx544_public_bitfield_candidates()` with a distinct `PUBLIC_REFERENCE` evidence label. They are not returned by the P5200 observed-register function and must not be used as P5200 programming values.

The pinned SGX544-specific `sgx544defs.h` adds public candidates for the PDS clock-gate fields and `PDS_INV0/1/3` plus `PDS_INV_CSC`. Their names, offsets and bit positions are documented separately in [PDS-REGISTER-CANDIDATES.md](PDS-REGISTER-CANDIDATES.md); no P5200 write sequence or hardware effect is inferred.

## Unresolved map questions

- Whether P5200's `devinfo+0x14` MMIO base is already offset relative to the SGX core window.
- Whether P5200's `0x8ac0` and `0x8ac8` correspond to public `EVENT_KICK2` and `EVENT_KICK0` at `0x0ac0/0x0ac8` through a `0x8000` integration delta.
- The values returned by CORE_ID/CORE_REVISION on P5200, and which stepping/feature configuration those values encode.
- The complete P5200 register map, access direction, reserved-bit behavior, ordering, and reset values.
- Any register write verified by readback on physical GT-P5200 hardware.
