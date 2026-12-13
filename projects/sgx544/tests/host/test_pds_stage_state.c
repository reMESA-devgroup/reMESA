// SPDX-License-Identifier: MIT
#include "sgx544/pds_stage_state.h"

#include <assert.h>
#include <stdint.h>

int
main(void)
{
    struct sgx544_pds_stage_state_words words;

    assert(sgx544_pds_stage_state_encode(0x12345670u, 0x30u, 5u,
                                         &words) == SGX544_OK);
    assert(words.words[0] == 0x41234567u);
    assert(words.words[1] == 0x1800e102u);

    assert(sgx544_pds_stage_state_encode(0x00002000u, 0x10u, 0u,
                                         &words) == SGX544_OK);
    assert(words.words[0] == 0x40000200u);
    assert(words.words[1] == 0x0800e100u);

    assert(sgx544_pds_stage_state_encode(0, 0, 0, NULL) ==
           SGX544_INVALID_ARGUMENT);
    return 0;
}
