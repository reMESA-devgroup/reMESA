#define _POSIX_C_SOURCE 200809L

#include "sgx544/stream.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

enum sgx544_status
sgx544_disassemble_bytes(const uint8_t *bytes, size_t size, FILE *out)
{
    size_t i;

    if ((bytes == NULL && size != 0) || out == NULL)
        return SGX544_INVALID_ARGUMENT;
    for (i = 0; i < size; ++i) {
        if (i % 16u == 0 && fputs(".byte ", out) == EOF)
            return SGX544_INVALID_ARGUMENT;
        if (fprintf(out, "0x%02x", bytes[i]) < 0)
            return SGX544_INVALID_ARGUMENT;
        if (i % 16u == 15u || i + 1u == size) {
            if (fputc('\n', out) == EOF)
                return SGX544_INVALID_ARGUMENT;
        } else if (fputs(", ", out) == EOF) {
            return SGX544_INVALID_ARGUMENT;
        }
    }
    return SGX544_OK;
}

static int
parse_byte_token(const char **cursor, uint8_t *value)
{
    char *end;
    unsigned long parsed;

    while (isspace((unsigned char)**cursor))
        ++*cursor;
    if (**cursor == '0' && ((*cursor)[1] == 'x' || (*cursor)[1] == 'X')) {
        errno = 0;
        parsed = strtoul(*cursor, &end, 16);
        if (errno != 0 || end == *cursor || parsed > 0xffu)
            return 0;
        *value = (uint8_t)parsed;
        *cursor = end;
        return 1;
    }
    return 0;
}

enum sgx544_status
sgx544_assemble_bytes(FILE *in, uint8_t *out, size_t capacity,
                      size_t *written)
{
    char *line = NULL;
    size_t line_capacity = 0;
    size_t count = 0;
    ssize_t length;
    enum sgx544_status status = SGX544_OK;

    if (in == NULL || written == NULL || (out == NULL && capacity != 0))
        return SGX544_INVALID_ARGUMENT;
    while ((length = getline(&line, &line_capacity, in)) >= 0) {
        const char *p = line;
        (void)length;
        while (isspace((unsigned char)*p))
            ++p;
        if (*p == '\0' || *p == '\n' || *p == ';')
            continue;
        if (strncmp(p, ".byte", 5u) != 0 ||
            !(isspace((unsigned char)p[5]) || p[5] == '\0')) {
            status = SGX544_INVALID_TEXT;
            break;
        }
        p += 5;
        {
            size_t line_start_count = count;
        for (;;) {
            uint8_t value;
            while (isspace((unsigned char)*p))
                ++p;
            if (*p == ';' || *p == '\n' || *p == '\0')
                break;
            if (!parse_byte_token(&p, &value)) {
                status = SGX544_INVALID_TEXT;
                break;
            }
            if (count == capacity) {
                status = SGX544_OUTPUT_TOO_SMALL;
                break;
            }
            out[count++] = value;
            while (isspace((unsigned char)*p))
                ++p;
            if (*p == ',') {
                ++p;
                continue;
            }
            if (*p == ';' || *p == '\n' || *p == '\0')
                break;
            status = SGX544_INVALID_TEXT;
            break;
        }
            if (status == SGX544_OK && count == line_start_count)
                status = SGX544_INVALID_TEXT;
        }
        if (status != SGX544_OK)
            break;
    }
    free(line);
    if (ferror(in) && status == SGX544_OK)
        status = SGX544_INVALID_ARGUMENT;
    if (status == SGX544_OK)
        *written = count;
    return status;
}
