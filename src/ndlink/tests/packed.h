/*
 * packed.h - comparing a WHOLE domain file with a real one that is kept packed.
 *
 * A domain file from ND Linker B01 is 6 MB long, nearly all of it zero. The golden files
 * under tests/ndlink (NAME.packed, NAME.real-domain) hold a real domain as the stretches
 * that are not zero, each with its place, and the length of the file; they are written by
 * tools/oracle/pack-domain.py, whose head describes the format. Nothing of the real file
 * is left out by that: every byte outside the stretches is zero. So the comparison here is
 * of every byte of the file - header, debug area, link information with the bytes behind
 * its list, program segment, data segment, trap area - and of its length.
 *
 * THE PACKED FILE (our own format, not a vendor one; written by tools/oracle/pack-domain.py),
 * every number four bytes, most significant byte first:
 *
 *     offset  size  field
 *     0       8     "NDDOMPK1"   PACKED_MAGIC, names the format
 *     8       4     length       the length of the real domain file
 *     12      ...   stretches, each:  offset (4), count (4), then `count` bytes
 *
 * The stretches are in rising order of offset and do not overlap; every byte of the real
 * file outside them is zero. Two stretches with fewer than 16 zero bytes between them are
 * written as one (GAP in the script).
 */
#ifndef NDLINK_TESTS_PACKED_H
#define NDLINK_TESTS_PACKED_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define PACKED_MAGIC        "NDDOMPK1"
#define PACKED_MAGIC_BYTES  8u  /* length of PACKED_MAGIC                              */
#define PACKED_HEADER_BYTES 12u /* magic (8) + length of the real file (4)             */
#define PACKED_STRETCH_HEAD 8u  /* offset (4) + count (4) in front of each stretch     */

static uint32_t packed_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* Report one byte that differs; the first `show` are printed. */
static void packed_report(unsigned long *n, unsigned show, size_t at, unsigned ours, unsigned real)
{
    if (*n < show)
    {
        printf("    byte %lXH is %02X, the real linker wrote %02X\n", (unsigned long)at, ours,
               real);
    }
    (*n)++;
}

/*
 * Compare the `len` bytes of a domain file with the packed real one. Returns the number of
 * bytes that differ (a file of another length counts as one more), or (unsigned long)-1
 * if the packed file is not in the format. Prints the first `show` differences.
 */
static unsigned long packed_differences(const uint8_t *file, size_t len, const uint8_t *packed,
                                        size_t packed_len, unsigned show)
{
    unsigned long n = 0;
    size_t p = PACKED_HEADER_BYTES;
    size_t pos = 0;
    size_t i;
    uint32_t real_len;

    if (packed_len < PACKED_HEADER_BYTES || memcmp(packed, PACKED_MAGIC, PACKED_MAGIC_BYTES) != 0)
    {
        return (unsigned long)-1;
    }
    real_len = packed_be32(packed + PACKED_MAGIC_BYTES);
    if (len != real_len)
    {
        printf("    the file is %lu bytes long, the real one %lu\n", (unsigned long)len,
               (unsigned long)real_len);
        n++;
    }
    while (p < packed_len)
    {
        uint32_t off;
        uint32_t count;
        if (packed_len - p < PACKED_STRETCH_HEAD)
        {
            return (unsigned long)-1;
        }
        off = packed_be32(packed + p);
        count = packed_be32(packed + p + 4); /* the count follows the offset */
        p += PACKED_STRETCH_HEAD;
        if (off < pos || count > packed_len - p || off > real_len || count > real_len - off)
        {
            return (unsigned long)-1;
        }
        /* zero in the real file from `pos` to `off` */
        for (i = pos; i < off && i < len; i++)
        {
            if (file[i] != 0)
            {
                packed_report(&n, show, i, file[i], 0);
            }
        }
        for (i = 0; i < count && off + i < len; i++)
        {
            if (file[off + i] != packed[p + i])
            {
                packed_report(&n, show, off + i, file[off + i], packed[p + i]);
            }
        }
        p += count;
        pos = (size_t)off + count;
    }
    for (i = pos; i < len; i++)
    {
        if (file[i] != 0)
        {
            packed_report(&n, show, i, file[i], 0);
        }
    }
    return n;
}

#endif /* NDLINK_TESTS_PACKED_H */
