# reMESA MSVDX on Poulsbo: source provenance

Here's what I used to get H.264 decoding working on Intel GMA 500 (Poulsbo/US15W) with reMESA's Gallium Video backend and kernel module. This page is about MSVDX, not SGX 3D. The reMESA video driver isn't in upstream Mesa. The [main provenance page](../provenance.md) covers the rest of the project.

I want to make it easy to tell what I looked at, what went into the code, what firmware the driver loads, and what actually ran on the Mini. I'm not claiming this was a clean-room implementation or making a legal determination.

## Source and attribution

| Component | Origin and evidence |
| --- | --- |
| Linux DRM foundation | reMESA modifies Linux's gma500 driver. The reviewed `psb_drv.c` carries GPL-2.0-only and retains Intel Corporation and Tungsten Graphics notices. See [Linux v5.10 gma500](https://github.com/torvalds/linux/tree/v5.10/drivers/gpu/drm/gma500) and the [antiX kernel audit](kernel-5.10.240-antix-audit.md). The exact upstream import commit has not been established for every file in the experimental module. |
| MSVDX kernel path | The reviewed candidate adds submission, ownership, validation, queue and fence handling, interrupts, engine recovery, and firmware loading. Representative implementation files carry GPL-2.0-only. The [historical Poulsbo MSVDX kernel driver](https://github.com/gregkh/psb-kmp/blob/98b5307e5158a9ac401b29128ddd1184ae06b4d7/psb_msvdx.c) is a public reference for the host/firmware interface. Shared register values do not by themselves establish source derivation. |
| Userspace ABI | The reviewed MSVDX and video-buffer ioctl headers match their userspace copies byte for byte. The MSVDX UAPI header carries MIT. The driver implementation and exported declarations retain their own file-level notices. The ABI is experimental, not an upstream Linux UAPI. |
| Mesa and reMESA | The candidate is based on [Mesa 25.2.0](https://docs.mesa3d.org/relnotes/25.2.0.html), uses its VA frontend and Gallium interfaces, and adds the reMESA video backend under Mesa's `src/gallium/drivers/` tree. The 16 inspected backend C files carry MIT. Keep the original authors' and contributors' notices throughout the Mesa tree. |
| H.264 VLC data | All 520 words in `transport/remesa_vaapi_msvdx_vlc.c` match the [public Intel/Imagination MRST codebook](https://android.googlesource.com/platform/hardware/intel/img/psb_video/+/b89bcc9ae9e5fe7187f6bc62f171c8cce0b4e489/src/mrst/psb_H264.c). SHA-256 of the 520 little-endian 16-bit words: `251e799f9256dac2055c05ed3e4025c4389feea4ccac1cda4224edfbc202a1b9`. This is attributed MIT-licensed third-party data, not firmware or an original reMESA table. The source retains Intel and Imagination attribution and the permission notice. |

The reviewed experimental source snapshot is identified by SHA-256 `b2eb06b5fee7829455c5468930d2b84848f6f237a78c71d81ba0565f815937bf` (Render Recycle). The later EACCES policy change was reviewed as a separate delta, SHA-256 `533f5f50b90d9b7af6317d6ef430846e586bb40d9453c146075d1de57cd138d0`. These hashes identify the reviewed artifacts; they are not claims that the artifacts correspond to a public Git revision or that the code is qualified.

The table match does not establish the origin of every fixed command block, descriptor template, or literal admitted by the validator. Those items and individual authorship still need source-level attribution where the record is incomplete. I [document where I used AI assistance](../provenance.md). I don't have a complete author or model record for every function.

## Historical binaries and firmware

- **`psb_drv_video.so` and Dell OEM driver packages:** I used these as references to understand how the original driver talked to the hardware. The MSVDX notes identify the shared object as VA ABI 0.29, SHA-256 `f0103b67f8c7bc522fe67bdb0d0fc47c0e15cd1a08963aebe07e1a1176c6495b`. Neither is needed to build the driver. I'm not reproducing any Dell or Intel OEM code or disassembly here. I don't have a separate generic Intel Windows 7 package to list as a source.
- **MSVDX firmware:** The candidate loads external `/lib/firmware/remesa/msvdx_fw.bin` for hardware decode. It is not needed to build or run the host tests. The recorded 15,564-byte image, SHA-256 `61e799209466adbfbad9202611c3d496e6e253472118870b07f16807d4345c55`, and its Intel binary-use notice match the historical ALT Linux package examined by the project. The kernel loader's license does not apply to the firmware. The [linux-firmware proposal](https://lore-kernel.gnuweeb.org/linux-firmware/CAFGNeahvpgX%2BMfxezR5FGtTaFC_c63BEzqgS9uXm31-6mu8dXw%40mail.gmail.com/T/) hasn't been merged as far as I know. That's not the same as a rejection, and I'm not claiming redistribution has been approved.

## Hardware results and their limits

I got 24 bit-exact I/P frames through Gallium/VA-API as root on my Dell Mini 12. After the EACCES fix I got one bit-exact frame without root. Then the next frame hit an MMU fault. So yes, the decoder ran without root, but I haven't shown continuous playback or isolation between clients. Matching pixels don't tell you where the code came from.

## Separate note: reMESA PDS Disassembly

My reMESA PDS disassembler does **not** incorporate proprietary third-party code. The [public history](https://github.com/reMESA-devgroup/reMESA/commit/4227b6a928bb1906a1b390e44984e179432ecb64) describes it as an unpublished reMESA research tool, separate from the vendor-backed Imagination **USSE** decoder. When I wrote “proprietary to reMESA,” I meant it was my own unpublished tool, not that it used vendor code. I haven't published its source for independent review. I'm talking about this disassembler specifically, not the other SGX tools or the MSVDX research above.
