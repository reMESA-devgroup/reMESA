#include "sgx544/bridge_kick.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void
test_service_command_enum(void)
{
    assert(SGX544_SERVICES_CMD_TA == 0);
    assert(SGX544_SERVICES_CMD_TRANSFER == 1);
    assert(SGX544_SERVICES_CMD_2D == 2);
    assert(SGX544_SERVICES_CMD_POWER == 3);
    assert(SGX544_SERVICES_CMD_CONTEXT_SUSPEND == 4);
    assert(SGX544_SERVICES_CMD_CLEANUP == 5);
    assert(SGX544_SERVICES_CMD_GET_MISC_INFO == 6);
    assert(SGX544_SERVICES_CMD_PROCESS_QUEUES == 7);
    assert(SGX544_SERVICES_CMD_DATA_BREAKPOINT == 8);
    assert(SGX544_SERVICES_CMD_SET_HW_PERF_STATUS == 9);
    assert(SGX544_SERVICES_CMD_FLUSHPDCACHE == 10);
    assert(SGX544_SERVICES_CMD_MAX == 11);
    assert(SGX544_SERVICES_CMD_FORCE_I32 == -1);
}

static void
test_kick_layout_parse(void)
{
    uint8_t bytes[SGX544_SERVICES_KICK_BYTES + 1u] = {0};
    struct sgx544_services_kick_view view;

    sgx544_write_le32(bytes + 0x00u, UINT32_C(0x11223344));
    sgx544_write_le32(bytes + 0x04u, UINT32_C(0x55667788));
    for (size_t i = 0; i < 6u; ++i)
        sgx544_write_le32(bytes + 0x08u + i * 4u,
                          UINT32_C(0x10000000) + (uint32_t)i);
    sgx544_write_le32(bytes + 0x20u, UINT32_C(0x20000020));
    sgx544_write_le32(bytes + 0x24u, UINT32_C(0xffffffff));
    sgx544_write_le32(bytes + 0x28u, UINT32_C(0x20000028));
    sgx544_write_le32(bytes + 0x2cu, UINT32_C(0x2000002c));
    sgx544_write_le32(bytes + 0x30u, 32u);
    sgx544_write_le32(bytes + 0x34u, 4u);

    sgx544_write_le32(bytes + 0x38u, UINT32_C(0x30000000));
    sgx544_write_le32(bytes + 0x3cu, UINT32_C(0x30000004));
    sgx544_write_le32(bytes + 0x40u, UINT32_C(0x30000008));
    sgx544_write_le32(bytes + 0x38u + 31u * 12u,
                      UINT32_C(0x31000000));
    sgx544_write_le32(bytes + 0x38u + 31u * 12u + 4u,
                      UINT32_C(0x31000004));
    sgx544_write_le32(bytes + 0x38u + 31u * 12u + 8u,
                      UINT32_C(0x31000008));
    sgx544_write_le32(bytes + 0x1b8u, UINT32_C(0x32000000));
    sgx544_write_le32(bytes + 0x1bcu, UINT32_C(0x32000004));
    sgx544_write_le32(bytes + 0x1c0u, UINT32_C(0x32000008));
    sgx544_write_le32(bytes + 0x1b8u + 3u * 12u,
                      UINT32_C(0x33000000));
    sgx544_write_le32(bytes + 0x1b8u + 3u * 12u + 4u,
                      UINT32_C(0x33000004));
    sgx544_write_le32(bytes + 0x1b8u + 3u * 12u + 8u,
                      UINT32_C(0x33000008));

    sgx544_write_le32(bytes + 0x1e8u, UINT32_C(0xaaaaaaaa));
    sgx544_write_le32(bytes + 0x1ecu, UINT32_C(0xbbbbbbbb));
    sgx544_write_le32(bytes + 0x1f0u, UINT32_C(0x12345678));
    sgx544_write_le32(bytes + 0x1f4u, UINT32_C(0xffffffff));
    sgx544_write_le32(bytes + 0x1f8u, UINT32_C(0x40000000));
    sgx544_write_le32(bytes + 0x1f8u + 31u * 4u,
                      UINT32_C(0x4000007c));
    sgx544_write_le32(bytes + 0x278u, UINT32_C(0xcccccccc));
    sgx544_write_le32(bytes + 0x27cu, UINT32_C(0x5000007c));
    sgx544_write_le32(bytes + 0x280u, UINT32_C(0x50000080));
    sgx544_write_le32(bytes + 0x284u, UINT32_C(0x50000084));
    sgx544_write_le32(bytes + 0x288u, UINT32_C(0x50000088));

    assert(sgx544_parse_services_kick(bytes, SGX544_SERVICES_KICK_BYTES + 1u,
                                      &view) == SGX544_OK);
    assert(view.command.service_address == UINT32_C(0x11223344));
    assert(view.command.cache_control == UINT32_C(0x55667788));
    assert(view.command.data[0] == UINT32_C(0x10000000));
    assert(view.command.data[5] == UINT32_C(0x10000005));
    assert(view.ccb_meminfo_handle == UINT32_C(0x20000020));
    assert(view.destination_sync_count == UINT32_C(0xffffffff));
    assert(view.hardware_sync_list_meminfo_handle ==
           UINT32_C(0x20000028));
    assert(view.destination_sync_handles_pointer == UINT32_C(0x2000002c));
    assert(view.ta_status_count == 32u);
    assert(view.three_d_status_count == 4u);
    assert(view.ta_status_updates[0].status_device_vaddr ==
           UINT32_C(0x30000000));
    assert(view.ta_status_updates[0].status_value ==
           UINT32_C(0x30000004));
    assert(view.ta_status_updates[0].kernel_meminfo_handle ==
           UINT32_C(0x30000008));
    assert(view.ta_status_updates[31].kernel_meminfo_handle ==
           UINT32_C(0x31000008));
    assert(view.three_d_status_updates[0].status_device_vaddr ==
           UINT32_C(0x32000000));
    assert(view.three_d_status_updates[3].kernel_meminfo_handle ==
           UINT32_C(0x33000008));
    assert(view.first_kick_or_resume_word == UINT32_C(0xaaaaaaaa));
    assert(view.last_in_scene_word == UINT32_C(0xbbbbbbbb));
    assert(view.ccb_offset == UINT32_C(0x12345678));
    assert(view.source_sync_count == UINT32_C(0xffffffff));
    assert(view.source_kernel_sync_handles[0] == UINT32_C(0x40000000));
    assert(view.source_kernel_sync_handles[31] == UINT32_C(0x4000007c));
    assert(view.ta_dependency_word == UINT32_C(0xcccccccc));
    assert(view.ta_3d_syncinfo_handle == UINT32_C(0x5000007c));
    assert(view.ta_syncinfo_handle == UINT32_C(0x50000080));
    assert(view.three_d_syncinfo_handle == UINT32_C(0x50000084));
    assert(view.device_memory_context_handle == UINT32_C(0x50000088));

    assert(sgx544_parse_services_kick(bytes,
                                      SGX544_SERVICES_KICK_BYTES - 1u,
                                      &view) == SGX544_TRUNCATED);
    assert(sgx544_parse_services_kick(NULL, sizeof(bytes), &view) ==
           SGX544_INVALID_ARGUMENT);
    assert(sgx544_parse_services_kick(bytes, sizeof(bytes), NULL) ==
           SGX544_INVALID_ARGUMENT);
}

int
main(void)
{
    test_service_command_enum();
    test_kick_layout_parse();
    puts("services bridge-kick tests passed");
    return 0;
}
