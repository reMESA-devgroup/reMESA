// SPDX-License-Identifier: MIT
#include "sgx544/texture_state.h"

#include <string.h>

static const uint32_t texture_parameter_defaults[SGX544_TEXTURE_PARAMETER_WORD_COUNT] = {
    0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u,
    0x00000001u, 0x00000688u, 0x00000000u, 0x00000004u,
    0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000001u, 0x00000001u, 0x00000002u, 0x00000008u,
    0x00000000u, 0x00000000u
};

static const uint32_t onda_texture_parameter_defaults[
    SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT] = {
    0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u,
    0x00000001u, 0x00000688u, 0x00000000u, 0x00000004u,
    0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000001u, 0x00000001u, 0x00000002u, 0x00000008u,
    0x00000000u
};

enum sgx544_status
sgx544_texture_state_offset_unpack(uint32_t raw_parameter,
                                   uint32_t raw_offset,
                                   struct sgx544_texture_state_offset_fields *out)
{
    uint32_t extent;
    uint32_t period;
    uint32_t remainder;
    uint32_t class_1_end;
    uint32_t class_2_end;

    if (out == NULL)
        return SGX544_INVALID_ARGUMENT;

    extent = raw_parameter * 4u;
    period = extent + 12u;
    if (period == 0u)
        return SGX544_INVALID_LAYOUT;

    out->raw_group_index = raw_offset / period;
    remainder = raw_offset % period;

    if (remainder < extent) {
        /* The source only reaches these divisions when raw_parameter != 0. */
        out->raw_selector = (remainder / raw_parameter) & 3u;
        out->raw_auxiliary = remainder % raw_parameter;
        out->raw_class = 0u;
        return SGX544_OK;
    }

    class_1_end = extent + 4u;
    if (remainder < class_1_end) {
        out->raw_selector = remainder & 3u;
        out->raw_class = 1u;
        return SGX544_OK;
    }
    if (remainder == class_1_end) {
        out->raw_class = 2u;
        return SGX544_OK;
    }
    if (remainder == extent + 5u) {
        out->raw_class = 3u;
        return SGX544_OK;
    }
    if (remainder == extent + 6u) {
        out->raw_class = 4u;
        return SGX544_OK;
    }
    if (remainder == extent + 7u) {
        out->raw_class = 5u;
        return SGX544_OK;
    }

    class_2_end = extent + 8u;
    if (remainder < class_2_end || period <= remainder) {
        out->raw_class = 7u;
        return SGX544_OK;
    }

    out->raw_auxiliary = remainder & 3u;
    out->raw_class = 6u;
    return SGX544_OK;
}

enum sgx544_status
sgx544_onda_v972_texture_state_offset_unpack(
    uint32_t raw_parameter, uint32_t raw_offset,
    struct sgx544_texture_state_offset_fields *out)
{
    uint32_t extent;
    uint32_t period;
    uint32_t remainder;
    uint32_t class_1_end;

    if (out == NULL)
        return SGX544_INVALID_ARGUMENT;

    extent = raw_parameter * 4u;
    period = (raw_parameter + 2u) * 4u;
    if (period == 0u)
        return SGX544_INVALID_LAYOUT;

    out->raw_group_index = raw_offset / period;
    remainder = raw_offset % period;

    if (remainder < extent) {
        /* The original reaches these divisions only when raw_parameter != 0. */
        out->raw_selector = (remainder / raw_parameter) & 3u;
        out->raw_auxiliary = remainder % raw_parameter;
        out->raw_class = 0u;
        return SGX544_OK;
    }

    class_1_end = (raw_parameter + 1u) * 4u;
    if (remainder < class_1_end) {
        out->raw_selector = remainder & 3u;
        out->raw_class = 1u;
        return SGX544_OK;
    }
    if (remainder == class_1_end) {
        out->raw_class = 2u;
        return SGX544_OK;
    }
    if (remainder == class_1_end + 1u) {
        out->raw_class = 3u;
        return SGX544_OK;
    }
    if (remainder == class_1_end + 2u) {
        out->raw_class = 4u;
        return SGX544_OK;
    }
    if (remainder == class_1_end + 3u) {
        out->raw_class = 5u;
        return SGX544_OK;
    }

    /* Present in the Onda binary; unreachable for a non-wrapping divisor. */
    out->raw_class = 6u;
    return SGX544_OK;
}

enum sgx544_status
sgx544_texture_parameters_init(uint32_t *words, size_t word_count)
{
    if (words == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (word_count < SGX544_TEXTURE_PARAMETER_WORD_COUNT)
        return SGX544_OUTPUT_TOO_SMALL;

    memcpy(words, texture_parameter_defaults, sizeof(texture_parameter_defaults));
    return SGX544_OK;
}

enum sgx544_status
sgx544_onda_v972_texture_parameters_init(uint32_t *words, size_t word_count)
{
    if (words == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (word_count < SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT)
        return SGX544_OUTPUT_TOO_SMALL;

    memcpy(words, onda_texture_parameter_defaults,
           sizeof(onda_texture_parameter_defaults));
    return SGX544_OK;
}
