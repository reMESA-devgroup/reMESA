// SPDX-License-Identifier: MIT
#include "sgx544/texture_state.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void
test_parameter_defaults(void)
{
    static const uint32_t expected[SGX544_TEXTURE_PARAMETER_WORD_COUNT] = {
        0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u,
        0x00000001u, 0x00000688u, 0x00000000u, 0x00000004u,
        0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000001u, 0x00000001u, 0x00000002u, 0x00000008u,
        0x00000000u, 0x00000000u
    };
    uint32_t words[SGX544_TEXTURE_PARAMETER_WORD_COUNT + 1u];
    uint32_t before[SGX544_TEXTURE_PARAMETER_WORD_COUNT];
    size_t i;

    for (i = 0; i < SGX544_TEXTURE_PARAMETER_WORD_COUNT + 1u; i++)
        words[i] = 0xa5a5a5a5u;
    assert(sgx544_texture_parameters_init(words,
            SGX544_TEXTURE_PARAMETER_WORD_COUNT + 1u) == SGX544_OK);
    for (i = 0; i < SGX544_TEXTURE_PARAMETER_WORD_COUNT; i++)
        assert(words[i] == expected[i]);
    assert(words[SGX544_TEXTURE_PARAMETER_WORD_COUNT] == 0xa5a5a5a5u);

    for (i = 0; i < SGX544_TEXTURE_PARAMETER_WORD_COUNT; i++)
        words[i] = before[i] = (uint32_t)(0x12340000u + (uint32_t)i);
    assert(sgx544_texture_parameters_init(words,
            SGX544_TEXTURE_PARAMETER_WORD_COUNT - 1u) == SGX544_OUTPUT_TOO_SMALL);
    for (i = 0; i < SGX544_TEXTURE_PARAMETER_WORD_COUNT; i++)
        assert(words[i] == before[i]);
    assert(sgx544_texture_parameters_init(NULL,
            SGX544_TEXTURE_PARAMETER_WORD_COUNT) == SGX544_INVALID_ARGUMENT);
}

static void
test_offset_classes(void)
{
    struct sgx544_texture_state_offset_fields out = {
        .raw_class = 0xaaaaaaaau,
        .raw_group_index = 0xbbbbbbbbu,
        .raw_selector = 0xccccccccu,
        .raw_auxiliary = 0xddddddddu
    };
    uint32_t offset;

    assert(sgx544_texture_state_offset_unpack(4u, 15u, &out) == SGX544_OK);
    assert(out.raw_class == 0u && out.raw_group_index == 0u);
    assert(out.raw_selector == 3u && out.raw_auxiliary == 3u);

    out.raw_selector = 0xccccccccu;
    out.raw_auxiliary = 0xddddddddu;
    assert(sgx544_texture_state_offset_unpack(4u, 16u, &out) == SGX544_OK);
    assert(out.raw_class == 1u && out.raw_selector == 0u);
    assert(out.raw_auxiliary == 0xddddddddu);

    for (offset = 20u; offset <= 23u; offset++) {
        out.raw_selector = 0xccccccccu;
        out.raw_auxiliary = 0xddddddddu;
        assert(sgx544_texture_state_offset_unpack(4u, offset, &out) == SGX544_OK);
        assert(out.raw_class == offset - 18u);
        assert(out.raw_selector == 0xccccccccu);
        assert(out.raw_auxiliary == 0xddddddddu);
    }

    for (offset = 24u; offset <= 27u; offset++) {
        out.raw_selector = 0xccccccccu;
        out.raw_auxiliary = 0xddddddddu;
        assert(sgx544_texture_state_offset_unpack(4u, offset, &out) == SGX544_OK);
        assert(out.raw_class == 6u && out.raw_selector == 0xccccccccu);
        assert(out.raw_auxiliary == (offset & 3u));
    }

    assert(sgx544_texture_state_offset_unpack(4u, 71u, &out) == SGX544_OK);
    assert(out.raw_group_index == 2u && out.raw_class == 0u);
    assert(out.raw_selector == 3u && out.raw_auxiliary == 3u);

    /* Zero is a valid raw parameter: class 0 is skipped, so division by the
     * parameter is never evaluated. */
    assert(sgx544_texture_state_offset_unpack(0u, 0u, &out) == SGX544_OK);
    assert(out.raw_class == 1u && out.raw_group_index == 0u);
}

static void
test_onda_v972_ddk_110_offset_classes(void)
{
    struct sgx544_texture_state_offset_fields out = {
        .raw_class = 0xaaaaaaaau,
        .raw_group_index = 0xbbbbbbbbu,
        .raw_selector = 0xccccccccu,
        .raw_auxiliary = 0xddddddddu
    };

    /* Onda's observed divisor is 4*p+8; the P5200 helper uses 4*p+12. */
    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 23u, &out) ==
           SGX544_OK);
    assert(out.raw_group_index == 0u && out.raw_class == 5u);
    assert(out.raw_selector == 0xccccccccu);
    assert(out.raw_auxiliary == 0xddddddddu);

    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 15u, &out) ==
           SGX544_OK);
    assert(out.raw_group_index == 0u && out.raw_class == 0u);
    assert(out.raw_selector == 3u && out.raw_auxiliary == 3u);
    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 16u, &out) ==
           SGX544_OK);
    assert(out.raw_class == 1u && out.raw_selector == 0u);
    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 19u, &out) ==
           SGX544_OK);
    assert(out.raw_class == 1u && out.raw_selector == 3u);

    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 24u, &out) ==
           SGX544_OK);
    assert(out.raw_group_index == 1u && out.raw_class == 0u);
    assert(out.raw_selector == 0u && out.raw_auxiliary == 0u);

    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 20u, &out) ==
           SGX544_OK);
    assert(out.raw_class == 2u);
    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 21u, &out) ==
           SGX544_OK);
    assert(out.raw_class == 3u);
    assert(sgx544_onda_v972_texture_state_offset_unpack(4u, 22u, &out) ==
           SGX544_OK);
    assert(out.raw_class == 4u);

    out.raw_class = 0xaaaaaaaau;
    out.raw_group_index = 0xbbbbbbbbu;
    out.raw_selector = 0xccccccccu;
    out.raw_auxiliary = 0xddddddddu;
    assert(sgx544_onda_v972_texture_state_offset_unpack(
               UINT32_C(0x3ffffffe), 7u, &out) == SGX544_INVALID_LAYOUT);
    assert(out.raw_class == 0xaaaaaaaau);
    assert(out.raw_group_index == 0xbbbbbbbbu);
    assert(out.raw_selector == 0xccccccccu);
    assert(out.raw_auxiliary == 0xddddddddu);
}

static void
test_onda_v972_ddk_110_parameter_defaults(void)
{
    static const uint32_t expected[SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT] = {
        0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u,
        0x00000001u, 0x00000688u, 0x00000000u, 0x00000004u,
        0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000001u, 0x00000001u, 0x00000002u, 0x00000008u,
        0x00000000u
    };
    uint32_t words[SGX544_TEXTURE_PARAMETER_WORD_COUNT];
    size_t i;

    for (i = 0; i < SGX544_TEXTURE_PARAMETER_WORD_COUNT; ++i)
        words[i] = 0xa5a5a5a5u;
    assert(sgx544_onda_v972_texture_parameters_init(
               words, SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT) ==
           SGX544_OK);
    for (i = 0; i < SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT; ++i)
        assert(words[i] == expected[i]);
    assert(words[SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT] ==
           0xa5a5a5a5u);
    assert(sgx544_onda_v972_texture_parameters_init(
               words, SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT - 1u) ==
           SGX544_OUTPUT_TOO_SMALL);
    assert(sgx544_onda_v972_texture_parameters_init(NULL,
               SGX544_ONDA_V972_TEXTURE_PARAMETER_WORD_COUNT) ==
           SGX544_INVALID_ARGUMENT);
}

static void
test_divisor_zero_is_rejected_without_mutation(void)
{
    struct sgx544_texture_state_offset_fields out = {
        .raw_class = 0xaaaaaaaau,
        .raw_group_index = 0xbbbbbbbbu,
        .raw_selector = 0xccccccccu,
        .raw_auxiliary = 0xddddddddu
    };

    assert(sgx544_texture_state_offset_unpack(0x3ffffffdu, 7u, &out) ==
           SGX544_INVALID_LAYOUT);
    assert(out.raw_class == 0xaaaaaaaau);
    assert(out.raw_group_index == 0xbbbbbbbbu);
    assert(out.raw_selector == 0xccccccccu);
    assert(out.raw_auxiliary == 0xddddddddu);
    assert(sgx544_texture_state_offset_unpack(4u, 0u, NULL) ==
           SGX544_INVALID_ARGUMENT);
}

int
main(void)
{
    test_parameter_defaults();
    test_offset_classes();
    test_onda_v972_ddk_110_offset_classes();
    test_onda_v972_ddk_110_parameter_defaults();
    test_divisor_zero_is_rejected_without_mutation();
    puts("SGX544 texture state helpers: PASS");
    return 0;
}
