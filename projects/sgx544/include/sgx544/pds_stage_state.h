// SPDX-License-Identifier: MIT
#ifndef SGX544_PDS_STAGE_STATE_H
#define SGX544_PDS_STAGE_STATE_H

#include "sgx544/stream.h"

#ifdef __cplusplus
extern "C" {
#endif

struct sgx544_pds_stage_state_words {
    uint32_t words[2];
};

/* Encode the two words written by FUN_0006b220 when its selector is zero.
 * Address/offset values come from context+0x14f4/+0x14f8; field_19c is the
 * raw value consumed from the associated program state at +0x19c. */
enum sgx544_status sgx544_pds_stage_state_encode(
    uint32_t mapped_gpu_base, uint32_t code_offset_bytes,
    uint32_t field_19c, struct sgx544_pds_stage_state_words *out);

#ifdef __cplusplus
}
#endif

#endif
