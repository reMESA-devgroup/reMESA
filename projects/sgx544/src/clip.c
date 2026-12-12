// SPDX-License-Identifier: MIT
#include "sgx544/clip.h"

static const unsigned state[3] = {0, 0x14, 0x1c};
static const unsigned entry[3] = {0, 0x80, 0x118};
static const uint32_t tag[3] = {0x40000000, 0x30000000, 0x40000000};

static enum sgx544_status
check(const uint8_t *v, size_t nv, const uint8_t *p, size_t np)
{
    if (!v || !p)
        return SGX544_INVALID_ARGUMENT;
    if (nv < SGX544_CLIP_VDM_BYTES || np < SGX544_CLIP_PDS_BYTES)
        return SGX544_TRUNCATED;
    if (sgx544_read_le32(v + 36) != 0xc0000000u)
        return SGX544_INVALID_LAYOUT;
    for (unsigned i = 0; i < 3; ++i) {
        if ((sgx544_read_le32(v + state[i]) & 0xf0000000u) != tag[i] ||
            sgx544_read_le32(p + i * 80 + 76) != 0xaf000000u)
            return SGX544_INVALID_LAYOUT;
    }
    return SGX544_OK;
}

enum sgx544_status
sgx544_clip_decode(const uint8_t *v, size_t nv, const uint8_t *p, size_t np,
                   struct sgx544_clip_links *out)
{
    if (!out)
        return SGX544_INVALID_ARGUMENT;
    enum sgx544_status s = check(v, nv, p, np);
    if (s != SGX544_OK)
        return s;
    struct sgx544_clip_links links = {.index_va = sgx544_read_le32(v + 12)};
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t task = sgx544_read_le32(p + i * 80 + 32);
        if ((task & 0xff00000fu) != 0x0100000eu)
            return SGX544_INVALID_LAYOUT;
        links.pds_va[i] = sgx544_read_le32(v + state[i]) << 4;
        links.use_offset[i] = (task & 0xfffff0u) >> 1;
        if (i && ((uint64_t)links.pds_va[0] + i * 80 != links.pds_va[i] ||
                  links.use_offset[0] + entry[i] != links.use_offset[i]))
            return SGX544_INVALID_LAYOUT;
    }
    if (links.pds_va[0] > UINT32_MAX - (SGX544_CLIP_PDS_BYTES - 1) ||
        links.use_offset[0] > 0x800000u - SGX544_CLIP_USE_BYTES ||
        links.index_va > UINT32_MAX - 95u)
        return SGX544_INVALID_LAYOUT;
    *out = links;
    return SGX544_OK;
}

/* Caller owns separate VDM and PDS captures. Validate before modifying either. */
enum sgx544_status
sgx544_clip_relocate(uint8_t *v, size_t nv, uint8_t *p, size_t np,
                     uint32_t pds_va, uint32_t index_va, uint32_t use_va)
{
    enum sgx544_status s = check(v, nv, p, np);
    if (s != SGX544_OK)
        return s;
    if ((pds_va & 15u) || (use_va & 7u) ||
        pds_va > UINT32_MAX - (SGX544_CLIP_PDS_BYTES - 1) ||
        index_va > UINT32_MAX - 95u ||
        (use_va & 0x7fffffu) > 0x800000u - SGX544_CLIP_USE_BYTES)
        return SGX544_INVALID_ARGUMENT;
    for (unsigned i = 0; i < 3; ++i) {
        sgx544_write_le32(v + state[i], tag[i] | ((pds_va + i * 80) >> 4));
        uint32_t offset = (use_va + entry[i]) & 0x7fffffu;
        sgx544_write_le32(p + i * 80 + 32, 0x0100000eu | (offset << 1));
    }
    sgx544_write_le32(v + 12, index_va);
    return SGX544_OK;
}
