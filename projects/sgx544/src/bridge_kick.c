#include "sgx544/bridge_kick.h"

#include <string.h>

_Static_assert(sizeof(struct sgx544_services_status_update) ==
                   SGX544_SERVICES_STATUS_UPDATE_BYTES,
               "services status-update layout");
_Static_assert(sizeof(struct sgx544_services_kick_view) ==
                   SGX544_SERVICES_KICK_BYTES,
               "services CCB kick layout");

static void
parse_status_update(const uint8_t *bytes,
                    struct sgx544_services_status_update *out)
{
    out->status_device_vaddr = sgx544_read_le32(bytes);
    out->status_value = sgx544_read_le32(bytes + 4u);
    out->kernel_meminfo_handle = sgx544_read_le32(bytes + 8u);
}

enum sgx544_status
sgx544_parse_services_kick(const uint8_t *bytes, size_t size,
                           struct sgx544_services_kick_view *out)
{
    size_t i;

    if (bytes == NULL || out == NULL)
        return SGX544_INVALID_ARGUMENT;
    if (size < SGX544_SERVICES_KICK_BYTES)
        return SGX544_TRUNCATED;

    memset(out, 0, sizeof(*out));
    out->command.service_address = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_COMMAND_OFFSET);
    out->command.cache_control = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_COMMAND_OFFSET + 4u);
    for (i = 0; i < 6u; ++i) {
        out->command.data[i] = sgx544_read_le32(
            bytes + SGX544_SERVICES_KICK_COMMAND_OFFSET + 8u + i * 4u);
    }

    out->ccb_meminfo_handle = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_CCB_MEMINFO_HANDLE_OFFSET);
    out->destination_sync_count = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_DEST_SYNC_COUNT_OFFSET);
    out->hardware_sync_list_meminfo_handle = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_HW_SYNC_LIST_HANDLE_OFFSET);
    out->destination_sync_handles_pointer = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_DEST_SYNC_HANDLES_POINTER_OFFSET);
    out->ta_status_count = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_TA_STATUS_COUNT_OFFSET);
    out->three_d_status_count = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_3D_STATUS_COUNT_OFFSET);

    for (i = 0; i < SGX544_SERVICES_TA_STATUS_CAPACITY; ++i) {
        parse_status_update(
            bytes + SGX544_SERVICES_KICK_TA_STATUS_UPDATES_OFFSET +
                i * SGX544_SERVICES_STATUS_UPDATE_BYTES,
            &out->ta_status_updates[i]);
    }
    for (i = 0; i < SGX544_SERVICES_3D_STATUS_CAPACITY; ++i) {
        parse_status_update(
            bytes + SGX544_SERVICES_KICK_3D_STATUS_UPDATES_OFFSET +
                i * SGX544_SERVICES_STATUS_UPDATE_BYTES,
            &out->three_d_status_updates[i]);
    }

    out->first_kick_or_resume_word = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_FIRST_OR_RESUME_OFFSET);
    out->last_in_scene_word = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_LAST_IN_SCENE_OFFSET);
    out->ccb_offset = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_CCB_OFFSET_OFFSET);
    out->source_sync_count = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_SOURCE_SYNC_COUNT_OFFSET);
    for (i = 0; i < SGX544_SERVICES_SOURCE_SYNC_CAPACITY; ++i) {
        out->source_kernel_sync_handles[i] = sgx544_read_le32(
            bytes + SGX544_SERVICES_KICK_SOURCE_SYNC_HANDLES_OFFSET +
                i * 4u);
    }
    out->ta_dependency_word = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_TA_DEPENDENCY_OFFSET);
    out->ta_3d_syncinfo_handle = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_TA_3D_SYNC_HANDLE_OFFSET);
    out->ta_syncinfo_handle = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_TA_SYNC_HANDLE_OFFSET);
    out->three_d_syncinfo_handle = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_3D_SYNC_HANDLE_OFFSET);
    out->device_memory_context_handle = sgx544_read_le32(
        bytes + SGX544_SERVICES_KICK_DEV_MEM_CONTEXT_HANDLE_OFFSET);
    return SGX544_OK;
}
