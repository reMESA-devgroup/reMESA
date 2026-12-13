#include "sgx544/draw_count.h"

static const uint32_t p5200_mode_selector_bits[7] = {
    UINT32_C(8), UINT32_C(4), UINT32_C(4), UINT32_C(4),
    UINT32_C(0), UINT32_C(12), UINT32_C(16)
};

bool
sgx544_p5200_draw_count_helper(uint32_t raw_mode,
                               uint32_t requested_count,
                               uint32_t *helper_output)
{
    if (helper_output == 0)
        return false;

    switch (raw_mode) {
    case 0:
        *helper_output = requested_count;
        return true;
    case 1: {
        uint32_t even_count = requested_count & ~UINT32_C(1);
        *helper_output = even_count > 1 ? even_count : 0;
        return true;
    }
    case 2:
        *helper_output = requested_count >= 2
                             ? requested_count * UINT32_C(2) : 0;
        return true;
    case 3:
        *helper_output = requested_count >= 2
                             ? requested_count * UINT32_C(2) - UINT32_C(2) : 0;
        return true;
    case 4:
        *helper_output = requested_count >= 3
                             ? requested_count - requested_count % UINT32_C(3)
                             : 0;
        return true;
    case 5:
    case 6:
        *helper_output = requested_count >= 3 ? requested_count : 0;
        return true;
    default:
        return false;
    }
}

bool
sgx544_p5200_gl_drawarrays_word0_candidate(uint32_t raw_mode,
                                            uint32_t requested_count,
                                            uint32_t *word0)
{
    uint32_t helper_output;

    if (word0 == 0 ||
        !sgx544_p5200_draw_count_helper(raw_mode, requested_count,
                                        &helper_output))
        return false;

    *word0 = UINT32_C(0x81c00000) |
             p5200_mode_selector_bits[raw_mode] | helper_output;
    return true;
}
