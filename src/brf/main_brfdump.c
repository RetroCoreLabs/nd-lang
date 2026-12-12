/*
 * brfdump - prints every group of a BRF file: where it stands in the file, the load address
 * of its unit before it (from 0 at BEG), the control number, its name, and its symbol or
 * words in octal. Nothing is left out; a checksum is marked "ok" or "BAD".
 *
 *     brfdump FILE.BRF [ENTRY]
 *     brfdump --help       the usage text on standard output, exit 0
 *
 * With ENTRY only the units that have a MAIN, LIBR or ENTR group of that name are printed
 * (a library has many units). The decodes in docs/be-nd100/brf-decoded.md were made with
 * this program.
 * Exit status: 0 the whole file was read; 1 it was not (stderr says where it stopped).
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "brf.h"

/* The buffers of the dump. Both GROW. */
typedef struct
{
    /* The text of the unit being read: the chat server is one unit with more than 64 KB of
     * text, and a fixed buffer made the dump stop printing in the middle of it (BUGS.md D36:
     * nothing behind listing address 17170). */
    char *unit;
    size_t ulen;
    size_t ucap;
    char *line; /* the text of the group being read */
    size_t lcap;
} dump_buf;

/* Makes room in the line buffer for a group of nwords words. Returns 0, or -1 after
 * printing the reason. */
static int line_reserve(dump_buf *d, size_t nwords)
{
    size_t need = 256 + (8 * nwords);
    /* a line holds every word of its group: a group of 12968 words (an array of the chat
     * user interface, one LNF group) is 90 KB of text, and a fixed line cut it off
     * (BUGS.md D36: a dump that stops printing is no way to compare whole objects) */
    if (need > d->lcap)
    {
        char *grown = (char *)realloc(d->line, need);
        if (grown == NULL)
        {
            fprintf(stderr, "brfdump: out of memory\n");
            return -1;
        }
        d->line = grown;
        d->lcap = need;
    }
    return 0;
}

/* Writes the text of one group into the line buffer; returns its length. */
static size_t format_group(dump_buf *d, const brf_record *rec)
{
    size_t i;
    size_t n;
    char *line = d->line;
    size_t lcap = d->lcap;

    n = (size_t)snprintf(line, lcap, "%06" PRIX64 " %6o  %2o %-5s", (uint64_t)rec->at,
                         rec->load_address, rec->control, brf_group_name(rec->control));
    if (rec->name[0])
    {
        n += (size_t)snprintf(line + n, lcap - n, " %s", rec->name);
    }
    if (rec->control == BRF_LNF || rec->control == BRF_STAMP)
    {
        n += (size_t)snprintf(line + n, lcap - n, " %" PRIo64 ":", (uint64_t)rec->nwords);
    }
    for (i = 0; i < rec->nwords && n + 16 < lcap; i++)
    {
        n += (size_t)snprintf(line + n, lcap - n, " %06o",
                              (rec->words[2 * i] << 8) | rec->words[(2 * i) + 1]);
    }
    if (rec->control == BRF_END)
    {
        n += (size_t)snprintf(line + n, lcap - n, " checksum %s", rec->checksum_ok ? "ok" : "BAD");
    }
    return n;
}

/* Appends the n bytes of the line buffer and a newline to the unit buffer. Returns 0, or -1
 * after printing the reason and freeing the unit buffer. */
static int unit_append(dump_buf *d, size_t n)
{
    if (d->ulen + n + 2 > d->ucap)
    {
        size_t ncap = d->ucap ? d->ucap : (size_t)1 << 16;
        char *grown;
        while (d->ulen + n + 2 > ncap)
        {
            ncap *= 2;
        }
        grown = (char *)realloc(d->unit, ncap);
        if (grown == NULL)
        {
            fprintf(stderr, "brfdump: out of memory\n");
            free(d->unit);
            return -1;
        }
        d->unit = grown;
        d->ucap = ncap;
    }
    memcpy(d->unit + d->ulen, d->line, n);
    d->ulen += n;
    d->unit[d->ulen++] = '\n';
    return 0;
}

int main(int argc, char **argv)
{
    FILE *f;
    uint8_t *data;
    size_t len;
    brf_reader r;
    brf_record rec;
    int rc;
    int units = 0;
    int count[BRF_CONTROL_COUNT];
    int c;
    dump_buf d;
    int wanted = 0;

    memset(&d, 0, sizeof d);
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0))
    {
        fputs("usage: brfdump FILE.BRF [ENTRY]\n"
              "  every group of the BRF file; with ENTRY only the units that have a MAIN,\n"
              "  LIBR or ENTR group of that name\n",
              stdout);
        return 0;
    }
    if (argc < 2 || argc > 3)
    {
        fputs("usage: brfdump FILE.BRF [ENTRY]\n", stderr);
        return 1;
    }
    f = fopen(argv[1], "rb");
    data = (uint8_t *)malloc(1u << 22);
    if (f == NULL || data == NULL)
    {
        fprintf(stderr, "brfdump: cannot read %s\n", argv[1]);
        return 1;
    }
    len = fread(data, 1, 1u << 22, f);
    fclose(f);
    memset(count, 0, sizeof count);
    brf_reader_init(&r, data, len);
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        size_t n;
        count[rec.control]++;
        if (line_reserve(&d, rec.nwords) != 0)
        {
            return 1;
        }
        if (rec.control == BRF_BEG)
        {
            units++;
            d.ulen = 0;
            wanted = argc == 2;
        }
        n = format_group(&d, &rec);
        if ((rec.control == BRF_MAIN || rec.control == BRF_LIBR || rec.control == BRF_ENTR) &&
            argc == 3 && strcmp(rec.name, argv[2]) == 0)
        {
            wanted = 1;
        }
        if (unit_append(&d, n) != 0)
        {
            free(data);
            return 1;
        }
        if (rec.control == BRF_END || rec.control == BRF_EOF)
        {
            if (wanted || (rec.control == BRF_EOF && argc == 2))
            {
                if (rec.control == BRF_END)
                {
                    printf("--- unit %d\n", units);
                }
                fwrite(d.unit, 1, d.ulen, stdout);
            }
            d.ulen = 0;
            wanted = argc == 2;
        }
    }
    if (rc < 0)
    {
        fprintf(stderr, "brfdump: %s: cannot be read past byte %" PRIX64 "H\n", argv[1],
                (uint64_t)r.pos);
        free(d.unit);
        free(data);
        return 1;
    }
    printf("%" PRIu64 " bytes, %d units; groups:", (uint64_t)len, units);
    for (c = 0; c < BRF_CONTROL_COUNT; c++)
    {
        if (count[c])
        {
            printf(" %s(%o) x %d", brf_group_name(c), c, count[c]);
        }
    }
    printf("\n");
    free(d.line);
    free(d.unit);
    free(data);
    return 0;
}
