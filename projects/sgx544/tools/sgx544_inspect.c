#include "sgx544/capabilities.h"
#include "sgx544/registers.h"
#include "sgx544/stream.h"
#include "sgx544/phas.h"
#include "sgx544/pds_aux.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *
read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    uint8_t *data;
    long length;

    if (file == NULL)
        return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = malloc((size_t)length == 0 ? 1u : (size_t)length);
    if (data == NULL || fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return data;
}

static int
fail_status(enum sgx544_status status)
{
    fprintf(stderr, "sgx544-inspect: %s\n", sgx544_status_string(status));
    return 2;
}

int
main(int argc, char **argv)
{
    uint8_t *data;
    size_t size;
    enum sgx544_status status;

    if (argc != 3) {
        fprintf(stderr,
                "usage: %s {phas-asm|phas-dis|pds-aux|program-bytes|ccb-records|kick-lists|staging} FILE\n"
                "program-bytes emits byte-preserving .byte directives; it does not decode ISA.\n"
                "pds-aux reads 16 raw little-endian descriptor dwords and reports one observed emitter subset.\n",
                argv[0]);
        return 2;
    }
    int assemble = !strcmp(argv[1], "phas-asm");
    if (assemble || !strcmp(argv[1], "phas-dis")) {
        FILE *input = fopen(argv[2], "rb");
        if (!input) {
            perror(argv[2]);
            return 2;
        }
        status = sgx544_phas_translate(input, stdout, assemble);
        fclose(input);
        return status == SGX544_OK ? 0 : fail_status(status);
    }
    data = read_file(argv[2], &size);
    if (data == NULL) {
        fprintf(stderr, "sgx544-inspect: cannot read %s: %s\n", argv[2],
                strerror(errno));
        return 2;
    }
    if (strcmp(argv[1], "pds-aux") == 0) {
        struct sgx544_pds_aux_descriptor descriptor;
        struct sgx544_pds_aux_result result;
        _Alignas(16) uint8_t generated[512];
        if (size != SGX544_PDS_AUX_DESCRIPTOR_WORDS * 4u) {
            status = size < SGX544_PDS_AUX_DESCRIPTOR_WORDS * 4u
                         ? SGX544_TRUNCATED : SGX544_INVALID_LAYOUT;
        } else {
            for (size_t i = 0; i < SGX544_PDS_AUX_DESCRIPTOR_WORDS; ++i)
                descriptor.words[i] = sgx544_read_le32(data + i * 4u);
            memset(generated, 0xa5, sizeof(generated));
            status = sgx544_pds_aux_emit(&descriptor, generated,
                                         sizeof(generated), &result);
            if (status == SGX544_OK) {
                printf("data-span-dwords=%" PRIu32
                       " code-offset=0x%zx total-bytes=0x%zx\n",
                       result.data_span_dwords, result.code_offset_bytes,
                       result.total_bytes);
                for (size_t i = 0; i < result.data_write_count; ++i) {
                    printf("data-write offset=0x%04x word=0x%08" PRIx32 "\n",
                           result.data_writes[i].dword_offset * 4u,
                           result.data_writes[i].value);
                }
                for (size_t i = 0; i < result.code_word_count; ++i) {
                    struct sgx544_pds_aux_pattern_fields fields;
                    uint32_t word = result.code_words[i];
                    status = sgx544_pds_aux_decode_pattern(word, &fields);
                    if (status != SGX544_OK)
                        break;
                    printf("code[%zu] offset=0x%04zx word=0x%08" PRIx32,
                           i, result.code_offset_bytes + i * 4u, word);
                    switch (fields.pattern) {
                    case SGX544_PDS_AUX_PATTERN_7018113:
                        printf(" pattern=0x7018113 slot=%u\n", fields.slot_a);
                        break;
                    case SGX544_PDS_AUX_PATTERN_7600BB3:
                        printf(" pattern=0x7600bb3 slot=%u\n", fields.slot_a);
                        break;
                    case SGX544_PDS_AUX_PATTERN_7800006:
                        printf(" pattern=0x7800006 slot=%u\n", fields.slot_a);
                        break;
                    case SGX544_PDS_AUX_PATTERN_7000105:
                        printf(" pattern=0x7000105 slot-a=%u slot-b=%u\n",
                               fields.slot_a, fields.slot_b);
                        break;
                    case SGX544_PDS_AUX_PATTERN_TERMINATOR:
                        printf(" pattern=terminator-literal\n");
                        break;
                    }
                }
            }
        }
    } else if (strcmp(argv[1], "program-bytes") == 0) {
        status = sgx544_disassemble_bytes(data, size, stdout);
    } else if (strcmp(argv[1], "ccb-records") == 0) {
        struct sgx544_ccb_record records[SGX544_CCB_RING_CAPACITY_OBSERVED];
        size_t count = 0;
        size_t i;
        size_t j;
        status = sgx544_parse_ccb_records(data, size, records,
                                           SGX544_CCB_RING_CAPACITY_OBSERVED,
                                           &count);
        if (status == SGX544_OK) {
            for (i = 0; i < count; ++i) {
                printf("record[%zu]", i);
                for (j = 0; j < SGX544_CCB_WORD_COUNT; ++j)
                    printf(" w%zu=0x%08" PRIx32, j, records[i].words[j]);
                putchar('\n');
            }
        }
    } else if (strcmp(argv[1], "kick-lists") == 0) {
        struct sgx544_kick_lists lists;
        size_t i;
        size_t j;
        status = sgx544_parse_kick_lists(data, size, &lists);
        if (status == SGX544_OK) {
            printf("List-A count=%" PRIu32 " (three raw dwords each)\n",
                   lists.count_a);
            printf("List-B count=%" PRIu32 " (three raw dwords each)\n",
                   lists.count_b);
            for (i = 0; i < lists.count_a; ++i) {
                printf("A[%zu]", i);
                for (j = 0; j < 3; ++j)
                    printf(" w%zu=0x%08" PRIx32, j, lists.list_a[i].words[j]);
                putchar('\n');
            }
            for (i = 0; i < lists.count_b; ++i) {
                printf("B[%zu]", i);
                for (j = 0; j < 3; ++j)
                    printf(" w%zu=0x%08" PRIx32, j, lists.list_b[i].words[j]);
                putchar('\n');
            }
        }
    } else if (strcmp(argv[1], "staging") == 0) {
        struct sgx544_staging_block block;
        size_t i;
        status = sgx544_parse_staging_block(data, size, &block);
        if (status == SGX544_OK) {
            printf("List-A count=%" PRIu32 "; List-B count=%" PRIu32
                   "; block-size=0x%x\n", block.count_a, block.count_b,
                   SGX544_STAGE_BYTES);
            for (i = 0; i < block.count_a; ++i)
                printf("A[%zu] 0x%08" PRIx32 " 0x%08" PRIx32 "\n", i,
                       block.list_a[i].words[0], block.list_a[i].words[1]);
            for (i = 0; i < block.count_b; ++i)
                printf("B[%zu] 0x%08" PRIx32 " 0x%08" PRIx32 "\n", i,
                       block.list_b[i].words[0], block.list_b[i].words[1]);
        }
    } else {
        free(data);
        fprintf(stderr, "sgx544-inspect: unknown mode %s\n", argv[1]);
        return 2;
    }
    free(data);
    return status == SGX544_OK ? 0 : fail_status(status);
}
