#define _POSIX_C_SOURCE 200809L

#include "sgx544/capabilities.h"
#include "sgx544/registers.h"
#include "sgx544/stream.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void
test_le32(void)
{
    const uint8_t bytes[] = {0x78, 0x56, 0x34, 0x12};
    uint8_t encoded[4] = {0};
    assert(sgx544_read_le32(bytes) == UINT32_C(0x12345678));
    sgx544_write_le32(encoded, UINT32_C(0x89abcdef));
    assert(encoded[0] == 0xef && encoded[1] == 0xcd &&
           encoded[2] == 0xab && encoded[3] == 0x89);
}

static void
test_ccb_records(void)
{
    uint8_t input[SGX544_CCB_RECORD_BYTES * 2u] = {0};
    struct sgx544_ccb_record records[2];
    struct sgx544_ccb_command_view command;
    size_t count = 99;

    assert(SGX544_CCB_CACHE_INVALIDATE_BIF_PAGE_TABLE == 0x1u);
    assert(SGX544_CCB_CACHE_INVALIDATE_BIF_PAGE_DIRECTORY == 0x2u);
    assert(SGX544_CCB_CACHE_INVALIDATE_BIF_SEGMENT_LIST == 0x4u);
    assert(SGX544_CCB_CACHE_INVALIDATE_DATA == 0x8u);

    sgx544_write_le32(input, UINT32_C(0x11223344));
    sgx544_write_le32(input + 7u * 4u, UINT32_C(0xabcdef01));
    sgx544_write_le32(input + SGX544_CCB_RECORD_BYTES,
                      UINT32_C(0x55667788));
    assert(sgx544_parse_ccb_records(input, sizeof(input), records, 2,
                                    &count) == SGX544_OK);
    assert(count == 2);
    assert(records[0].words[0] == UINT32_C(0x11223344));
    assert(records[0].words[7] == UINT32_C(0xabcdef01));
    assert(records[1].words[0] == UINT32_C(0x55667788));
    for (size_t i = 1; i < SGX544_CCB_WORD_COUNT; ++i)
        sgx544_write_le32(input + i * 4u, (uint32_t)(0x101u + i));
    assert(sgx544_parse_ccb_records(input, SGX544_CCB_RECORD_BYTES,
                                    records, 2, &count) == SGX544_OK);
    assert(sgx544_ccb_record_view(&records[0], &command) == SGX544_OK);
    assert(command.service_address == UINT32_C(0x11223344));
    assert(command.cache_control == UINT32_C(0x102));
    assert(command.data[0] == UINT32_C(0x103));
    assert(command.data[5] == UINT32_C(0x108));
    assert(records[0].words[0] == UINT32_C(0x11223344));
    assert(records[0].words[7] == UINT32_C(0x108));
    assert(sgx544_ccb_record_view(NULL, &command) == SGX544_INVALID_ARGUMENT);
    assert(sgx544_ccb_record_view(&records[0], NULL) == SGX544_INVALID_ARGUMENT);
    assert(sgx544_parse_ccb_records(input, sizeof(input) - 1u, records, 2,
                                    &count) == SGX544_TRUNCATED);
    assert(sgx544_parse_ccb_records(input, sizeof(input), records, 1,
                                    &count) == SGX544_OUTPUT_TOO_SMALL);
    assert(sgx544_parse_ccb_records(input, sizeof(input), records, 2,
                                    NULL) == SGX544_INVALID_ARGUMENT);
}

static void
test_kick_lists(void)
{
    uint8_t input[0x2a0] = {0};
    struct sgx544_kick_lists lists;

    sgx544_write_le32(input + 0x30u, 1);
    sgx544_write_le32(input + 0x34u, 1);
    sgx544_write_le32(input + SGX544_KICK_LIST_A_OFFSET, 0x1000);
    sgx544_write_le32(input + SGX544_KICK_LIST_A_OFFSET + 4u, 0x1100);
    sgx544_write_le32(input + SGX544_KICK_LIST_A_OFFSET + 8u, 0x42);
    sgx544_write_le32(input + SGX544_KICK_LIST_B_OFFSET, 0x2000);
    sgx544_write_le32(input + SGX544_KICK_LIST_B_OFFSET + 4u, 0x2200);
    sgx544_write_le32(input + SGX544_KICK_LIST_B_OFFSET + 8u, 0x52);

    assert(sgx544_parse_kick_lists(input, sizeof(input), &lists) == SGX544_OK);
    assert(lists.count_a == 1 && lists.count_b == 1);
    assert(lists.list_a[0].words[2] == 0x42);
    assert(lists.list_b[0].words[2] == 0x52);
    sgx544_write_le32(input + 0x30u, SGX544_KICK_LIST_A_MAX + 1u);
    assert(sgx544_parse_kick_lists(input, sizeof(input), &lists) ==
           SGX544_INVALID_COUNT);
    sgx544_write_le32(input + 0x30u, 0);
    sgx544_write_le32(input + 0x34u, SGX544_KICK_LIST_B_MAX + 1u);
    assert(sgx544_parse_kick_lists(input, sizeof(input), &lists) ==
           SGX544_INVALID_COUNT);
    sgx544_write_le32(input + 0x34u, 1);
    assert(sgx544_parse_kick_lists(input, SGX544_KICK_LIST_B_OFFSET + 8u,
                                   &lists) == SGX544_TRUNCATED);
}

static void
test_staging_block(void)
{
    uint8_t input[SGX544_STAGE_BYTES] = {0};
    struct sgx544_staging_block block;

    sgx544_write_le32(input + 4u, 1);
    sgx544_write_le32(input + 8u, 1);
    sgx544_write_le32(input + SGX544_STAGE_LIST_A_OFFSET, 0xdeadbeef);
    sgx544_write_le32(input + SGX544_STAGE_LIST_A_OFFSET + 4u, 0x1234);
    sgx544_write_le32(input + SGX544_STAGE_LIST_B_OFFSET, 0xfacefeed);
    sgx544_write_le32(input + SGX544_STAGE_LIST_B_OFFSET + 4u, 0x5678);

    assert(sgx544_parse_staging_block(input, sizeof(input), &block) ==
           SGX544_OK);
    assert(block.count_a == 1 && block.count_b == 1);
    assert(block.list_a[0].words[0] == UINT32_C(0xdeadbeef));
    assert(block.list_b[0].words[1] == 0x5678);
    assert(sgx544_parse_staging_block(input, sizeof(input) - 1u, &block) ==
           SGX544_TRUNCATED);
    sgx544_write_le32(input + 8u, SGX544_KICK_LIST_B_MAX + 1u);
    assert(sgx544_parse_staging_block(input, sizeof(input), &block) ==
           SGX544_INVALID_COUNT);
}

static void
test_raw_byte_roundtrip(void)
{
    uint8_t source[257];
    uint8_t decoded[257];
    size_t n;

    for (n = 0; n < sizeof(source); ++n)
        source[n] = (uint8_t)((n * 73u + 19u) & 0xffu);
    for (n = 0; n <= sizeof(source); ++n) {
        FILE *text = tmpfile();
        size_t written = 999;
        enum sgx544_status status;
        assert(text != NULL);
        assert(sgx544_disassemble_bytes(source, n, text) == SGX544_OK);
        rewind(text);
        status = sgx544_assemble_bytes(text, decoded, sizeof(decoded),
                                       &written);
        if (status != SGX544_OK)
            fprintf(stderr, "raw roundtrip failed at size %zu: %s\n", n,
                    sgx544_status_string(status));
        assert(status == SGX544_OK);
        assert(written == n);
        assert(memcmp(source, decoded, n) == 0);
        fclose(text);
    }
}

static void
test_byte_assembler_errors(void)
{
    uint8_t output[2];
    size_t written = 0;
    FILE *text = tmpfile();
    assert(text != NULL);
    fputs(".byte 0x01, 0x100\n", text);
    rewind(text);
    assert(sgx544_assemble_bytes(text, output, sizeof(output), &written) ==
           SGX544_INVALID_TEXT);
    fclose(text);

    text = tmpfile();
    assert(text != NULL);
    fputs(".byte 0x01, 0x02, 0x03\n", text);
    rewind(text);
    assert(sgx544_assemble_bytes(text, output, sizeof(output), &written) ==
           SGX544_OUTPUT_TOO_SMALL);
    fclose(text);

    text = tmpfile();
    assert(text != NULL);
    fputs(".byte\n", text);
    rewind(text);
    assert(sgx544_assemble_bytes(text, output, sizeof(output), &written) ==
           SGX544_INVALID_TEXT);
    fclose(text);
}

static void
test_evidence_gates(void)
{
    static const uint32_t pds_register_offsets[] = {
        0x0000u, 0x0008u, 0x000cu, 0x0ad0u, 0x0ad4u, 0x0adcu, 0x0ae0u
    };
    static const char *const pds_register_names[] = {
        "CLKGATECTL", "CLKGATESTATUS", "CLKGATECTLOVR", "PDS_INV0",
        "PDS_INV1", "PDS_INV3", "PDS_INV_CSC"
    };
    static const uint32_t pds_field_offsets[] = {
        0x0000u, 0x0008u, 0x000cu, 0x0ad0u, 0x0ad4u, 0x0adcu, 0x0ae0u
    };
    static const uint8_t pds_field_lsbs[] = {14u, 7u, 14u, 0u, 0u, 0u, 0u};
    static const uint8_t pds_field_widths[] = {2u, 1u, 2u, 1u, 1u, 1u, 1u};
    static const char *const pds_field_names[] = {
        "PDS_CLKG", "PDS_CLKS", "PDS_CLKO", "PDS_INV0_DSC",
        "PDS_INV1_DSC", "PDS_INV3_DSC", "PDS_INV_CSC_KICK"
    };
    const struct sgx544_revision_info *revision = sgx544_revision_p5200();
    const struct sgx544_register_description *registers;
    const struct sgx544_register_description *public_registers;
    const struct sgx544_bitfield_description *public_fields;
    size_t count;
    size_t public_count;
    size_t field_count;

    assert(strcmp(revision->driver_revision, "SGX544_115") == 0);
    assert(!revision->usse2_isa_decoded);
    assert(!revision->pds_isa_decoded);
    assert(!revision->physical_rendering_verified);
    assert(!sgx544_nir_backend_has_native_lowering("fadd"));
    assert(!sgx544_nir_backend_has_native_lowering("anything"));
    registers = sgx544_registers(&count);
    assert(count == 2);
    assert(registers[0].offset == 0x8ac8u);
    assert(registers[0].evidence == SGX544_EVIDENCE_INFERRED);
    assert(registers[1].offset == 0x8ac0u);
    assert(registers[1].evidence == SGX544_EVIDENCE_CONFIRMED_STATIC);
    public_registers = sgx544_public_register_candidates(&public_count);
    assert(public_count == 12);
    assert(public_registers[4].offset == 0x0ac8u);
    assert(public_registers[4].evidence == SGX544_EVIDENCE_PUBLIC_REFERENCE);
    assert(public_registers[5].offset == 0x0000u);
    assert(strcmp(public_registers[5].name, "CLKGATECTL") == 0);
    assert(public_registers[8].offset == 0x0ad0u);
    assert(strcmp(public_registers[8].name, "PDS_INV0") == 0);
    assert(public_registers[11].offset == 0x0ae0u);
    assert(strcmp(public_registers[11].name, "PDS_INV_CSC") == 0);
    for (size_t i = 0; i < sizeof(pds_register_offsets) /
                            sizeof(pds_register_offsets[0]); ++i) {
        assert(public_registers[5u + i].offset == pds_register_offsets[i]);
        assert(strcmp(public_registers[5u + i].name,
                      pds_register_names[i]) == 0);
        assert(public_registers[5u + i].evidence ==
               SGX544_EVIDENCE_PUBLIC_REFERENCE);
    }
    public_fields = sgx544_public_bitfield_candidates(&field_count);
    assert(field_count == 30);
    assert(public_fields[0].register_offset == 0x0024u);
    assert(public_fields[0].lsb == 24u && public_fields[0].width == 8u);
    assert(strcmp(public_fields[23].name, "PDS_CLKG") == 0);
    assert(public_fields[23].register_offset == 0x0000u);
    assert(public_fields[23].lsb == 14u && public_fields[23].width == 2u);
    assert(strcmp(public_fields[26].name, "PDS_INV0_DSC") == 0);
    assert(public_fields[26].register_offset == 0x0ad0u);
    assert(strcmp(public_fields[29].name, "PDS_INV_CSC_KICK") == 0);
    assert(public_fields[29].register_offset == 0x0ae0u);
    for (size_t i = 0; i < sizeof(pds_field_offsets) /
                            sizeof(pds_field_offsets[0]); ++i) {
        assert(public_fields[23u + i].register_offset == pds_field_offsets[i]);
        assert(public_fields[23u + i].lsb == pds_field_lsbs[i]);
        assert(public_fields[23u + i].width == pds_field_widths[i]);
        assert(strcmp(public_fields[23u + i].name, pds_field_names[i]) == 0);
    }
}

int
main(void)
{
    test_le32();
    test_ccb_records();
    test_kick_lists();
    test_staging_block();
    test_raw_byte_roundtrip();
    test_byte_assembler_errors();
    test_evidence_gates();
    puts("SGX544 host contracts: PASS");
    return 0;
}
