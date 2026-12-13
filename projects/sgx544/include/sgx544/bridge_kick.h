#ifndef SGX544_BRIDGE_KICK_H
#define SGX544_BRIDGE_KICK_H

#include <stddef.h>
#include <stdint.h>

#include "sgx544/stream.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SGX544_SERVICES_KICK_BYTES 0x28cu
#define SGX544_SERVICES_STATUS_UPDATE_BYTES 0x0cu
#define SGX544_SERVICES_TA_STATUS_CAPACITY 32u
#define SGX544_SERVICES_3D_STATUS_CAPACITY 4u
#define SGX544_SERVICES_SOURCE_SYNC_CAPACITY 32u

#define SGX544_SERVICES_KICK_COMMAND_OFFSET 0x000u
#define SGX544_SERVICES_KICK_CCB_MEMINFO_HANDLE_OFFSET 0x020u
#define SGX544_SERVICES_KICK_DEST_SYNC_COUNT_OFFSET 0x024u
#define SGX544_SERVICES_KICK_HW_SYNC_LIST_HANDLE_OFFSET 0x028u
#define SGX544_SERVICES_KICK_DEST_SYNC_HANDLES_POINTER_OFFSET 0x02cu
#define SGX544_SERVICES_KICK_TA_STATUS_COUNT_OFFSET 0x030u
#define SGX544_SERVICES_KICK_3D_STATUS_COUNT_OFFSET 0x034u
#define SGX544_SERVICES_KICK_TA_STATUS_UPDATES_OFFSET 0x038u
#define SGX544_SERVICES_KICK_3D_STATUS_UPDATES_OFFSET 0x1b8u
#define SGX544_SERVICES_KICK_FIRST_OR_RESUME_OFFSET 0x1e8u
#define SGX544_SERVICES_KICK_LAST_IN_SCENE_OFFSET 0x1ecu
#define SGX544_SERVICES_KICK_CCB_OFFSET_OFFSET 0x1f0u
#define SGX544_SERVICES_KICK_SOURCE_SYNC_COUNT_OFFSET 0x1f4u
#define SGX544_SERVICES_KICK_SOURCE_SYNC_HANDLES_OFFSET 0x1f8u
#define SGX544_SERVICES_KICK_TA_DEPENDENCY_OFFSET 0x278u
#define SGX544_SERVICES_KICK_TA_3D_SYNC_HANDLE_OFFSET 0x27cu
#define SGX544_SERVICES_KICK_TA_SYNC_HANDLE_OFFSET 0x280u
#define SGX544_SERVICES_KICK_3D_SYNC_HANDLE_OFFSET 0x284u
#define SGX544_SERVICES_KICK_DEV_MEM_CONTEXT_HANDLE_OFFSET 0x288u

/* DDK service/CCB dispatch classes, not hardware instruction opcodes.
 * Values are present in SGX544 rev. 112 and rev. 115 kernel DWARF. */
enum sgx544_services_command_type {
    SGX544_SERVICES_CMD_TA = 0,
    SGX544_SERVICES_CMD_TRANSFER = 1,
    SGX544_SERVICES_CMD_2D = 2,
    SGX544_SERVICES_CMD_POWER = 3,
    SGX544_SERVICES_CMD_CONTEXT_SUSPEND = 4,
    SGX544_SERVICES_CMD_CLEANUP = 5,
    SGX544_SERVICES_CMD_GET_MISC_INFO = 6,
    SGX544_SERVICES_CMD_PROCESS_QUEUES = 7,
    SGX544_SERVICES_CMD_DATA_BREAKPOINT = 8,
    SGX544_SERVICES_CMD_SET_HW_PERF_STATUS = 9,
    SGX544_SERVICES_CMD_FLUSHPDCACHE = 10,
    SGX544_SERVICES_CMD_MAX = 11,
    SGX544_SERVICES_CMD_FORCE_I32 = -1
};

/* CTL_STATUS plus the kernel MemInfo handle in one status-update entry.
 * All fields are 32-bit values in the analyzed ARM bridge ABI. */
struct sgx544_services_status_update {
    uint32_t status_device_vaddr;
    uint32_t status_value;
    uint32_t kernel_meminfo_handle;
};

/* Read-only view of the SGX_CCB_KICK software bridge payload. Handle and
 * pointer values stay raw 32-bit words; the parser never dereferences them.
 * Count fields are preserved without applying bounds not established by the
 * selected producer/consumer evidence. */
struct sgx544_services_kick_view {
    struct sgx544_ccb_command_view command;
    uint32_t ccb_meminfo_handle;
    uint32_t destination_sync_count;
    uint32_t hardware_sync_list_meminfo_handle;
    uint32_t destination_sync_handles_pointer;
    uint32_t ta_status_count;
    uint32_t three_d_status_count;
    struct sgx544_services_status_update
        ta_status_updates[SGX544_SERVICES_TA_STATUS_CAPACITY];
    struct sgx544_services_status_update
        three_d_status_updates[SGX544_SERVICES_3D_STATUS_CAPACITY];
    uint32_t first_kick_or_resume_word;
    uint32_t last_in_scene_word;
    uint32_t ccb_offset;
    uint32_t source_sync_count;
    uint32_t source_kernel_sync_handles[SGX544_SERVICES_SOURCE_SYNC_CAPACITY];
    uint32_t ta_dependency_word;
    uint32_t ta_3d_syncinfo_handle;
    uint32_t ta_syncinfo_handle;
    uint32_t three_d_syncinfo_handle;
    uint32_t device_memory_context_handle;
};

/* Parses the fixed 0x28c-byte SGX_CCB_KICK bridge object. A larger buffer is
 * accepted; trailing bytes are ignored. This is not a parser for VDM/PDS/USE
 * command streams and does not imply hardware consumption of these fields. */
enum sgx544_status sgx544_parse_services_kick(
    const uint8_t *bytes, size_t size,
    struct sgx544_services_kick_view *out);

#ifdef __cplusplus
}
#endif

#endif
