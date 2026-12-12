// SPDX-License-Identifier: MIT
#include "sgx544/vector.h"

/* Indexed by logical component mask, -1 denotes an unsupported combination. */
static const signed char map[][16] = {
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {0,1,2,3,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    {0,-1,-1,1,-1,-1,-1,-1,-1,-1,-1,-1,4,-1,-1,5},
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,15}
};
static const unsigned shift[] = {39, 24};

static enum sgx544_status
validate(const uint8_t *code, size_t size, enum sgx544_vec_site site,
         enum sgx544_vec_mask_mode mode)
{
    if (!code || (unsigned)site >= sizeof(shift)/sizeof(*shift) ||
        (unsigned)mode >= sizeof(map)/sizeof(*map))
        return SGX544_INVALID_ARGUMENT;
    return size < 8 ? SGX544_TRUNCATED : SGX544_OK;
}

enum sgx544_status
sgx544_vec_set_mask(uint8_t *code, size_t size, enum sgx544_vec_site site,
                    enum sgx544_vec_mask_mode mode, unsigned lanes)
{
    enum sgx544_status s = validate(code,size,site,mode);
    if (s) return s;
    if (lanes >= 16 || map[mode][lanes] < 0)
        return SGX544_INVALID_LAYOUT;
    unsigned b = shift[site] % 32;
    uint8_t *word = code + 4 * (shift[site] / 32);
    uint32_t value = sgx544_read_le32(word) & ~(15u << b);
    sgx544_write_le32(word, value | ((uint32_t)map[mode][lanes] << b));
    return SGX544_OK;
}

enum sgx544_status
sgx544_vec_get_mask(const uint8_t *code, size_t size, enum sgx544_vec_site site,
                    enum sgx544_vec_mask_mode mode, unsigned *lanes)
{
    enum sgx544_status s = validate(code,size,site,mode);
    if (s) return s;
    if (!lanes) return SGX544_INVALID_ARGUMENT;
    uint32_t value = sgx544_read_le32(code + 4 * (shift[site] / 32));
    int field = (value >> (shift[site] % 32)) & 15;
    for (unsigned i = 0; i < 16; ++i) {
        if (map[mode][i] == field) {
            *lanes = i;
            return SGX544_OK;
        }
    }
    return SGX544_INVALID_LAYOUT;
}

/* Positions in a little-endian instruction pair. */
static const struct {
    unsigned number, bank, width, extension;
} mad[4] = {
    {22, 32, 2, 51}, {12, 34, 1, 0},
    {6, 30, 2, 49}, {0, 28, 2, 48}
};

enum sgx544_status
sgx544_mad_insert(uint8_t *code, size_t size, const struct sgx544_mad_operands *args)
{
    if (!code || !args) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    uint64_t bits = sgx544_read_le32(code) |
                    ((uint64_t)sgx544_read_le32(code + 4) << 32);
    for (unsigned i = 0; i < 4; ++i) {
        unsigned width = mad[i].width;
        unsigned bank = args->bank[i];
        if (args->number[i] > 63 || bank >= (1u << (width + !!mad[i].extension)))
            return SGX544_INVALID_LAYOUT;
        uint64_t mask = (1u << width) - 1;
        bits &= ~((UINT64_C(63) << mad[i].number) | (mask << mad[i].bank));
        bits |= ((uint64_t)args->number[i] << mad[i].number) |
                ((bank & mask) << mad[i].bank);
        if (mad[i].extension) {
            bits &= ~(UINT64_C(1) << mad[i].extension);
            bits |= (uint64_t)(bank >> width) << mad[i].extension;
        }
    }
    sgx544_write_le32(code, (uint32_t)bits);
    sgx544_write_le32(code + 4, (uint32_t)(bits >> 32));
    return SGX544_OK;
}

enum sgx544_status
sgx544_mad_extract(const uint8_t *code, size_t size, struct sgx544_mad_operands *args)
{
    if (!code || !args) return SGX544_INVALID_ARGUMENT;
    if (size < 8) return SGX544_TRUNCATED;
    uint64_t bits = sgx544_read_le32(code) |
                    ((uint64_t)sgx544_read_le32(code + 4) << 32);
    for (unsigned i = 0; i < 4; ++i) {
        args->number[i] = (bits >> mad[i].number) & 63;
        args->bank[i] = (bits >> mad[i].bank) & ((1u << mad[i].width) - 1);
        if (mad[i].extension)
            args->bank[i] |= ((bits >> mad[i].extension) & 1) << mad[i].width;
    }
    return SGX544_OK;
}
