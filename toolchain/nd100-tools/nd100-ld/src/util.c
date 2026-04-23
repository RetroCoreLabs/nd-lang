/*
 * util.c - Utility functions for the ND-100 linker.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "util.h"

int verbose_flag = 0;
int trace_flag = 0;
int big_endian_flag = 0;
const char *progname = "nd100-ld";

void
fatal(const char *fmt, ...)
{
    va_list ap;

    fprintf(stderr, "%s: ", progname);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    exit(1);
}

void
warning(const char *fmt, ...)
{
    va_list ap;

    fprintf(stderr, "%s: warning: ", progname);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
}

void *
xmalloc(size_t size)
{
    void *p = malloc(size);
    if (!p)
        fatal("out of memory allocating %zu bytes", size);
    return p;
}

void *
xrealloc(void *ptr, size_t size)
{
    void *p = realloc(ptr, size);
    if (!p)
        fatal("out of memory reallocating %zu bytes", size);
    return p;
}

char *
xstrdup(const char *s)
{
    char *p = strdup(s);
    if (!p)
        fatal("out of memory in strdup");
    return p;
}

/*
 * read_word - Read a 16-bit word from file in little-endian byte order.
 *
 * The a.out16 file format stores 16-bit words as two consecutive bytes
 * in little-endian order (least significant byte first), regardless of
 * the target CPU's endianness.  This matches the ND-100 assembler's
 * ow2byte() output when MD_BIG_ENDIAN is NOT defined.
 *
 * Example: The value 0x0407 (magic number) is stored as:
 *   Byte offset 0: 0x07 (low byte)
 *   Byte offset 1: 0x04 (high byte)
 */
int
read_word(FILE *f, uint16_t *out)
{
    int lo = fgetc(f);
    int hi = fgetc(f);
    if (lo == EOF || hi == EOF)
        return 0;
    *out = (uint16_t)(((hi & 0xFF) << 8) | (lo & 0xFF));
    return 1;
}

void
write_word(FILE *f, uint16_t val)
{
    if (big_endian_flag) {
        fputc((val >> 8) & 0xFF, f);
        fputc(val & 0xFF, f);
    } else {
        fputc(val & 0xFF, f);
        fputc((val >> 8) & 0xFF, f);
    }
}

/*
 * read_long - Read a 32-bit value in little-endian byte order.
 *
 * Stored as 4 consecutive bytes, least significant first.
 * This matches the assembler's ow4byte() function.
 */
int
read_long(FILE *f, uint32_t *out)
{
    int b0 = fgetc(f);
    int b1 = fgetc(f);
    int b2 = fgetc(f);
    int b3 = fgetc(f);
    if (b0 == EOF || b1 == EOF || b2 == EOF || b3 == EOF)
        return 0;
    *out = (uint32_t)((b3 & 0xFF) << 24) |
           (uint32_t)((b2 & 0xFF) << 16) |
           (uint32_t)((b1 & 0xFF) << 8)  |
           (uint32_t)(b0 & 0xFF);
    return 1;
}

void
write_long(FILE *f, uint32_t val)
{
    if (big_endian_flag) {
        fputc((val >> 24) & 0xFF, f);
        fputc((val >> 16) & 0xFF, f);
        fputc((val >> 8) & 0xFF, f);
        fputc(val & 0xFF, f);
    } else {
        fputc(val & 0xFF, f);
        fputc((val >> 8) & 0xFF, f);
        fputc((val >> 16) & 0xFF, f);
        fputc((val >> 24) & 0xFF, f);
    }
}
