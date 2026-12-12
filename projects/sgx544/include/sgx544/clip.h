// SPDX-License-Identifier: MIT
#ifndef SGX544_CLIP_H
#define SGX544_CLIP_H
#include "sgx544/stream.h"

/* P5200 clear-clip layout only. All addresses in bytes. */
#define SGX544_CLIP_VDM_BYTES 40u
#define SGX544_CLIP_PDS_BYTES 240u
#define SGX544_CLIP_USE_BYTES 320u
struct sgx544_clip_links {
    uint32_t pds_va[3];
    uint32_t index_va;
    uint32_t use_offset[3]; /* relative to an 8 MiB window */
};

enum sgx544_status sgx544_clip_decode(const uint8_t *vdm, size_t nv,
    const uint8_t *pds, size_t np, struct sgx544_clip_links *out);
enum sgx544_status sgx544_clip_relocate(uint8_t *vdm, size_t nv,
    uint8_t *pds, size_t np, uint32_t pds_va, uint32_t index_va, uint32_t use_va);
#endif
