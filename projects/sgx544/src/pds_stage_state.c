// SPDX-License-Identifier: MIT
#include "sgx544/pds_stage_state.h"

enum sgx544_status
sgx544_pds_stage_state_encode(uint32_t mapped_gpu_base,
                              uint32_t code_offset_bytes,
                              uint32_t field_19c,
                              struct sgx544_pds_stage_state_words *out)
{
    if (out == NULL)
        return SGX544_INVALID_ARGUMENT;
    out->words[0] = (mapped_gpu_base >> 4) | 0x40000000u;
    out->words[1] = ((code_offset_bytes >> 4) << 27) |
                    ((field_19c + 3u) >> 2) | 0xe100u;
    return SGX544_OK;
}
