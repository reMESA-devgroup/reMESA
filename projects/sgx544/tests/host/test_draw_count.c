#include "sgx544/draw_count.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void
check(uint32_t mode, uint32_t requested, uint32_t expected)
{
    uint32_t output = UINT32_C(0xdeadbeef);
    assert(sgx544_p5200_draw_count_helper(mode, requested, &output));
    assert(output == expected);
}

static void
test_all_raw_modes(void)
{
    check(0, 0, 0);
    check(0, 1, 1);
    check(0, 3, 3);

    check(1, 0, 0);
    check(1, 1, 0);
    check(1, 2, 2);
    check(1, 3, 2);
    check(1, 4, 4);

    check(2, 0, 0);
    check(2, 1, 0);
    check(2, 2, 4);
    check(2, 3, 6);

    check(3, 0, 0);
    check(3, 1, 0);
    check(3, 2, 2);
    check(3, 3, 4);

    check(4, 0, 0);
    check(4, 2, 0);
    check(4, 3, 3);
    check(4, 4, 3);
    check(4, 5, 3);
    check(4, 6, 6);
    check(4, 7, 6);

    check(5, 0, 0);
    check(5, 2, 0);
    check(5, 3, 3);
    check(5, 4, 4);
    check(6, 0, 0);
    check(6, 2, 0);
    check(6, 3, 3);
    check(6, 4, 4);
}

static void
test_invalid_inputs_and_wrapping(void)
{
    uint32_t output = UINT32_C(0x12345678);
    assert(!sgx544_p5200_draw_count_helper(7, 3, &output));
    assert(output == UINT32_C(0x12345678));
    assert(!sgx544_p5200_draw_count_helper(0, 3, NULL));

    /* The source uses 32-bit arithmetic; the host helper preserves wrapping. */
    check(2, UINT32_C(0x80000001), 2);
    check(3, UINT32_C(0x80000001), 0);
    check(1, UINT32_MAX, UINT32_C(0xfffffffe));
    check(4, UINT32_MAX, UINT32_MAX);
}

static void
test_gl_drawarrays_candidate_word0(void)
{
    uint32_t word0;

    assert(sgx544_p5200_gl_drawarrays_word0_candidate(4, 3, &word0));
    assert(word0 == UINT32_C(0x81c00003));
    assert(sgx544_p5200_gl_drawarrays_word0_candidate(4, 7, &word0));
    assert(word0 == UINT32_C(0x81c00006));
    assert(sgx544_p5200_gl_drawarrays_word0_candidate(1, 3, &word0));
    assert(word0 == UINT32_C(0x81c00006));
    assert(sgx544_p5200_gl_drawarrays_word0_candidate(0, 2, &word0));
    assert(word0 == UINT32_C(0x81c0000a));
    assert(!sgx544_p5200_gl_drawarrays_word0_candidate(7, 3, &word0));
    assert(!sgx544_p5200_gl_drawarrays_word0_candidate(4, 3, NULL));
}

int
main(void)
{
    test_all_raw_modes();
    test_invalid_inputs_and_wrapping();
    test_gl_drawarrays_candidate_word0();
    puts("P5200 raw draw-count helper: PASS");
    return 0;
}
