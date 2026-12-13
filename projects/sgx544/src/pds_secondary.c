// SPDX-License-Identifier: MIT
#include "sgx544/pds_secondary.h"
#include "sgx544/pds_aux.h"

#include <stdint.h>

#define F32_SIGN 0x80000000u
#define F32_ABS_MASK 0x7fffffffu
#define F32_EXP_MASK 0x7f800000u
#define F32_MANTISSA_MASK 0x007fffffu
#define WORD16_SATURATION 0x47ffe000u

uint32_t
sgx544_pds_secondary_convert_word16(uint32_t float_word)
{
    uint32_t sign = 0u;
    uint32_t exponent;
    uint32_t mantissa;
    uint32_t round_bit;
    uint32_t packed;
    uint32_t magnitude = float_word;
    uint32_t exponent_field = magnitude & F32_EXP_MASK;
    int32_t adjusted_exponent;
    int is_nan = exponent_field == F32_EXP_MASK &&
                 (magnitude & F32_MANTISSA_MASK) != 0u;

    /* Both unordered UCOMISS/JBE branches reach the saturating word. */
    if (is_nan)
        return 0x00007fffu;
    if ((magnitude & F32_ABS_MASK) == 0u)
        return 0u;
    if ((magnitude & F32_SIGN) != 0u) {
        sign = 0xffff8000u;
        magnitude ^= F32_SIGN;
    }

    if (magnitude >= WORD16_SATURATION) {
        exponent = 0x7c00u;
        mantissa = 0x03ffu;
        round_bit = 0u;
        packed = sign | exponent | mantissa;
    } else {
        adjusted_exponent = (int32_t)(magnitude >> 23) - 0x70;
        if (adjusted_exponent < 1) {
            uint32_t shift = 0x71u - (magnitude >> 23);
            uint32_t subnormal;
            if (shift > 0x17u)
                return sign;
            subnormal = ((magnitude & F32_MANTISSA_MASK) | 0x00800000u)
                        >> shift;
            round_bit = subnormal & 0x1000u;
            mantissa = (subnormal >> 13) & 0xffff03ffu;
            packed = sign | mantissa;
        } else {
            round_bit = magnitude & 0x1000u;
            exponent = ((uint32_t)adjusted_exponent * 0x400u) & 0xffff7c00u;
            mantissa = (magnitude & F32_MANTISSA_MASK) >> 13;
            packed = sign | exponent | mantissa;
        }
    }

    /* The source returns the high half before rounding and rounds the low
     * half upward whenever bit 12 is set. */
    return (packed & 0xffff0000u) |
           (uint16_t)((uint16_t)packed + (uint16_t)(round_bit != 0u));
}

uint32_t
sgx544_pds_secondary_convert_word10(uint32_t float_word)
{
    uint32_t exponent = (float_word & F32_EXP_MASK) >> 23;
    uint32_t value;

    if (exponent == 0xffu)
        return 0u;

    if ((exponent & 0x80u) != 0u) {
        uint32_t positive_signed = float_word <= 0x7fffffffu;
        value = (-(uint32_t)positive_signed & 0x3fcu) - 0x1feu;
        return value & 0xffff03ffu;
    }

    if (0x3b008087u >= (float_word & 0x3fffffffu))
        return 0u;

    if (exponent > 0x76u) {
        uint32_t shift = ((exponent & 0x0fu) - 7u) & 0x1fu;
        uint32_t scaled =
            ((float_word & F32_MANTISSA_MASK) | 0x00800000u) << shift;
        uint32_t rounded = (scaled + 0x00400000u) - (scaled >> 8);
        uint32_t selected = rounded & 0xff000000u;
        uint32_t magnitude;

        if ((rounded & F32_MANTISSA_MASK) != 0u)
            selected = rounded;
        magnitude = selected >> 23;
        if ((float_word & F32_SIGN) != 0u)
            magnitude = 0u - magnitude;
        return magnitude & 0xffff03ffu;
    }

    value = (-(uint32_t)(float_word <= 0x7fffffffu) & 2u) - 1u;
    return value & 0xffff03ffu;
}

enum sgx544_status
sgx544_pds_secondary_insert_field(uint32_t existing_word, uint32_t value,
                                  uint8_t width, uint8_t source_shift,
                                  uint8_t destination_shift,
                                  uint32_t *result_word)
{
    uint32_t value_mask;
    uint32_t field_bits;
    uint32_t field_mask;

    if (result_word == NULL)
        return SGX544_INVALID_ARGUMENT;
    if ((width != 10u && width != 16u) || source_shift > width ||
        destination_shift > 31u ||
        (uint32_t)destination_shift + (uint32_t)(width - source_shift) > 32u)
        return SGX544_INVALID_LAYOUT;

    value_mask = (1u << width) - 1u;
    field_mask = ((1u << (width - source_shift)) - 1u) << destination_shift;
    field_bits = ((value & value_mask) >> source_shift) << destination_shift;
    *result_word = (existing_word & ~field_mask) | field_bits;
    return SGX544_OK;
}

enum sgx544_status
sgx544_pds_secondary_upload_ref_encode(uint32_t vertex_heap_base,
                                       uint32_t task_gpu_address,
                                       uint16_t raw_count_2a,
                                       uint32_t *word)
{
    uint32_t delta;
    uint32_t region;
    uint32_t low_offset;
    uint32_t count_groups;

    if (word == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (task_gpu_address < vertex_heap_base)
        return SGX544_INVALID_LAYOUT;

    delta = task_gpu_address - vertex_heap_base;
    region = (delta >> 23) + 0xau;
    low_offset = delta & 0x7fffffu;
    if (region > 0xfu || (low_offset & 7u) != 0u)
        return SGX544_INVALID_LAYOUT;

    count_groups = ((uint32_t)raw_count_2a + 3u) >> 2;
    *word = (count_groups << 24) | (region & 0xfu) |
            ((low_offset >> 3) << 4);
    return SGX544_OK;
}

enum sgx544_status
sgx544_pds_secondary_upload_ref_apply(
    uint32_t vertex_heap_base, uint32_t task_gpu_address,
    uint16_t raw_count_2a,
    struct sgx544_pds_aux_descriptor *descriptor)
{
    uint32_t word;
    enum sgx544_status status;

    if (descriptor == NULL)
        return SGX544_INVALID_ARGUMENT;
    status = sgx544_pds_secondary_upload_ref_encode(
        vertex_heap_base, task_gpu_address, raw_count_2a, &word);
    if (status != SGX544_OK)
        return status;

    descriptor->words[9] = 1u;
    descriptor->words[13] = word;
    descriptor->words[14] = 2u;
    descriptor->words[15] = 0u;
    return SGX544_OK;
}
