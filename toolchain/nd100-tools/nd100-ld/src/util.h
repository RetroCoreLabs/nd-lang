/*
 * util.h - Utility functions for the ND-100 linker.
 */

#ifndef UTIL_H
#define UTIL_H

#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

/* Error reporting */
void fatal(const char *fmt, ...);
void warning(const char *fmt, ...);

/* Checked memory allocation */
void *xmalloc(size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);

/*
 * Little-endian I/O for a.out16 files.
 *
 * The a.out16 format stores all multi-byte values in little-endian
 * byte order on disk, matching the ND-100 assembler output and
 * the host x86 byte order.
 */

/* Read a 16-bit word from file in little-endian byte order.  Returns 1
 * on success, 0 on EOF/error. */
int read_word(FILE *f, uint16_t *out);

/* Write a 16-bit word to file in little-endian byte order. */
void write_word(FILE *f, uint16_t val);

/* Read a 32-bit value from file in little-endian byte order (two
 * consecutive 16-bit words, low word first).  Returns 1/0. */
int read_long(FILE *f, uint32_t *out);

/* Write a 32-bit value to file in little-endian byte order. */
void write_long(FILE *f, uint32_t val);

/* Global flags */
extern int verbose_flag;
extern int trace_flag;
extern int big_endian_flag;
extern const char *progname;

#endif /* UTIL_H */
