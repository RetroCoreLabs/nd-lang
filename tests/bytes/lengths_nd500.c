/*
 * lengths_nd500.c - does the ND-500 back end know how long its own instructions are?
 *
 * The pass that picks the size of every jump (src/planc/be-nd500/jumps.c) works out the length
 * in bytes of every instruction line the emitter writes. If one length were wrong, a
 * jump near a limit would get the wrong form - seen only as a byte that differs from the
 * real compiler's, far from the cause. This test holds the length function against the
 * assembler itself:
 *
 *   for every probe named in tests/bytes/MATCH and tests/bytes/OPEN
 *     planc NAME.PLNC -> assembly text -> nd500-as -L -> an object
 *     nd500_text_labels() (jumps.h) gives the offset of every label of the text part as
 *       the pass counts it;
 *     "nd500-dump -s" gives the value the assembler gave the same label;
 *     the two must be equal for EVERY label, and every label of the text must be found
 *     in the object.
 *
 * A label stands in front of nearly every statement that is jumped to and at every
 * routine, and the label planc_text_end stands behind the last instruction, so a wrong
 * length shows at the first label behind it, with the name of the label.
 *
 * There is no list of allowed differences. A probe our compiler refuses is reported as
 * FAILED here too: the lists hold only probes that compile.
 *
 * WHAT IT NEEDS
 *   nd500-as and nd500-dump, on the PATH or named by ND500_AS and ND500_DUMP. Without
 *   them the test prints NOT RUN and exits with 77, which ctest shows as "Skipped";
 *   nothing counts as passed.
 *
 * Exit status: 0 nothing failed, 1 something failed, 77 not run.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jumps.h"
#include "runcmd.h"
#include "../../src/planc/be-nd500/objpath.h"

#define NOT_RUN 77

/* The day $DATE gives: as bytes_nd500.c, PROBE_DATE (BUGS.md B6) */
#define PROBE_DATE "SOURCE_DATE_EPOCH=1767355200"

static const char *assembler;
static const char *dumper;

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    size_t used = 0;
    size_t cap = 0;
    size_t n;

    if (!f)
    {
        return NULL;
    }
    for (;;)
    {
        if (used + 4096 + 1 > cap)
        {
            char *grown;
            cap = cap ? cap * 2 : 1 << 16;
            grown = realloc(buf, cap);
            if (!grown)
            {
                free(buf);
                fclose(f);
                return NULL;
            }
            buf = grown;
        }
        n = fread(buf + used, 1, 4096, f);
        used += n;
        if (n < 4096)
        {
            break;
        }
    }
    fclose(f);
    buf[used] = 0;
    *len = used;
    return buf;
}

/* The labels the assembler knows: name and value of every symbol of the text part. */
typedef struct
{
    char name[80];
    int64_t value;
} symbol;

typedef struct
{
    symbol *v;
    size_t n;
    size_t cap;
} symbols;

/* Reads the table "nd500-dump -s" prints: lines of the kind
 *     4    L1                   TEXT         0x00000000 0                              */
static int read_symbols(symbols *t, const char *path)
{
    FILE *f = fopen(path, "r");
    char line[512];

    t->v = NULL;
    t->n = t->cap = 0;
    if (!f)
    {
        return -1;
    }
    while (fgets(line, sizeof line, f))
    {
        char name[80];
        char kind[40];
        uint64_t value;
        int index;
        if (sscanf(line, "%d %79s %39s 0x%" SCNx64, &index, name, kind, &value) != 4)
        {
            continue;
        }
        if (strncmp(kind, "TEXT", 4) != 0)
        {
            continue;
        }
        if (t->n == t->cap)
        {
            symbol *grown;
            t->cap = t->cap ? t->cap * 2 : 256;
            grown = realloc(t->v, t->cap * sizeof *grown);
            if (!grown)
            {
                fclose(f);
                return -1;
            }
            t->v = grown;
        }
        snprintf(t->v[t->n].name, sizeof t->v[t->n].name, "%s", name);
        t->v[t->n].value = (int64_t)value;
        t->n++;
    }
    fclose(f);
    return 0;
}

typedef struct
{
    const symbols *table;
    int labels;
    int wrong;
    char first[200];
} check;

static void one_label(void *ctx, const char *name, size_t name_len, int64_t offset)
{
    check *c = ctx;
    size_t i;

    c->labels++;
    for (i = 0; i < c->table->n; i++)
    {
        if (strlen(c->table->v[i].name) == name_len &&
            memcmp(c->table->v[i].name, name, name_len) == 0)
        {
            break;
        }
    }
    if (i == c->table->n)
    {
        if (!c->wrong++)
        {
            snprintf(c->first, sizeof c->first, "the label %.*s is not in the object",
                     (int)name_len, name);
        }
        return;
    }
    if (c->table->v[i].value != offset && !c->wrong++)
    {
        snprintf(c->first, sizeof c->first,
                 "the label %.*s: the assembler put it at %" PRId64
                 ", the pass counts %" PRId64,
                 (int)name_len, name, c->table->v[i].value, offset);
    }
}

/* 0 the lengths are right, 1 not, with the reason printed */
static int one_probe(const char *probe)
{
    const char *name = strrchr(probe, '/');
    char src[1024];
    char dir[1024];
    char work[1024];
    char path[1100];
    char why[700];
    char corpus_include[1100];
    char planc_out[1100];
    char log[1100];
    int as_rc;
    const char *planc_argv[9];
    const char *as_argv[6];
    unsigned nobjs;
    unsigned k;
    const char *dump_argv[4];
    char *text;
    size_t len = 0;
    symbols table;
    check c;
    int64_t size = 0;

    name = name ? name + 1 : probe;
    snprintf(src, sizeof src, "%s/%s.PLNC", BYTES_PROBE_DIR, probe);
    snprintf(dir, sizeof dir, "%s/%.*s", BYTES_PROBE_DIR, (int)(name - probe), probe);
    snprintf(work, sizeof work, "%s/%s", BYTES_WORK_DIR, name);
    snprintf(corpus_include, sizeof corpus_include, "%s/../corpus/include", BYTES_PROBE_DIR);
    snprintf(planc_out, sizeof planc_out, "%s.s", work);
    snprintf(log, sizeof log, "%s.planc.log", work);
    planc_argv[0] = BYTES_PLANCC;
    planc_argv[1] = "-I";
    planc_argv[2] = dir;
    planc_argv[3] = "-I";
    planc_argv[4] = corpus_include;
    planc_argv[5] = src;
    planc_argv[6] = "-o";
    planc_argv[7] = planc_out;
    planc_argv[8] = NULL;
    if (runcmd_to_log(planc_argv, log, PROBE_DATE) != 0)
    {
        printf("FAILED  %s: planc did not compile it (%s.planc.log)\n", name, work);
        return 1;
    }
    /* One text per module, one object each (src/planc/be-nd500/objpath.h): every text is
     * held against its own object, the labels of all of them counted together. */
    nobjs = nd500_object_text_count(planc_out);
    if (nobjs == 0)
    {
        printf("FAILED  %s: planc wrote no text (%s)\n", name, planc_out);
        return 1;
    }
    memset(&c, 0, sizeof c);
    for (k = 1; k <= nobjs; k++)
    {
        char piece[1100];
        size_t plen;
        if (nd500_object_text_path(planc_out, k, piece, sizeof piece) != 0 ||
            nd500_object_text_path(planc_out, k, path, sizeof path) != 0)
        {
            printf("FAILED  %s: the name of module text %u does not fit\n", name, k);
            return 1;
        }
        plen = strlen(path);
        path[plen - 1] = 'o'; /* NAME.s -> NAME.o, NAME.k.s -> NAME.k.o */
        snprintf(log, sizeof log, "%s.as.log", work);
        as_argv[0] = assembler;
        as_argv[1] = "-L";
        as_argv[2] = "-o";
        as_argv[3] = path;
        as_argv[4] = piece;
        as_argv[5] = NULL;
        as_rc = runcmd_to_log(as_argv, log, NULL);
        if (as_rc != 0)
        {
            /* The status and what nd500-as wrote: a failure seen once under load and not
             * again (BUGS.md P8) left no message, so its cause is not known. as_rc is the raw
             * wait status on Linux (exit 3 is 768), the exit code on Windows. */
            char said[200];
            FILE *lf = fopen(log, "r");
            printf("FAILED  %s: nd500-as failed on the text planc wrote (%s; status %d)\n",
                   name, piece, as_rc);
            if (lf != NULL)
            {
                while (fgets(said, sizeof said, lf) != NULL)
                {
                    printf("  %s", said);
                }
                fclose(lf);
            }
            return 1;
        }
        snprintf(log, sizeof log, "%s.sym", work);
        dump_argv[0] = dumper;
        dump_argv[1] = "-s";
        dump_argv[2] = path;
        dump_argv[3] = NULL;
        if (runcmd_to_log(dump_argv, log, NULL) != 0)
        {
            printf("FAILED  %s: nd500-dump failed on the object (%s)\n", name, path);
            return 1;
        }
        if (read_symbols(&table, log) != 0)
        {
            printf("FAILED  %s: cannot read %s\n", name, log);
            return 1;
        }
        text = read_file(piece, &len);
        if (!text)
        {
            printf("FAILED  %s: cannot read %s\n", name, piece);
            free(table.v);
            return 1;
        }
        c.table = &table;
        if (nd500_text_labels(text, len, one_label, &c, &size, why, sizeof why) != 0)
        {
            printf("FAILED  %s: %s\n", name, why);
            free(text);
            free(table.v);
            return 1;
        }
        free(text);
        free(table.v);
    }
    if (c.wrong)
    {
        printf("FAILED  %s: %d of %d labels lie elsewhere; the first: %s\n", name, c.wrong,
               c.labels, c.first);
        return 1;
    }
    if (c.labels == 0)
    {
        printf("FAILED  %s: no label was found in the text - nothing was compared\n", name);
        return 1;
    }
    return 0;
}

static void run_list(const char *file, int *right, int *failed)
{
    char path[1024];
    char line[16384]; /* as long as bytes_nd500.c reads: a line of OPEN
                         with a list of places is long, and the rest of
                         a line cut short would be read as a probe */
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", BYTES_DATA_DIR, file);
    f = fopen(path, "r");
    if (!f)
    {
        printf("FAILED  cannot read %s\n", path);
        (*failed)++;
        return;
    }
    while (fgets(line, sizeof line, f))
    {
        char probe[256];
        if (line[0] == '#' || sscanf(line, "%255s", probe) != 1)
        {
            continue;
        }
        if (one_probe(probe) == 0)
        {
            (*right)++;
        }
        else
        {
            (*failed)++;
        }
    }
    fclose(f);
}

int main(void)
{
    int right = 0;
    int failed = 0;

    assembler = getenv("ND500_AS");
    dumper = getenv("ND500_DUMP");
    if (assembler == NULL || assembler[0] == 0)
    {
        assembler = "nd500-as";
    }
    if (dumper == NULL || dumper[0] == 0)
    {
        dumper = "nd500-dump";
    }
    if (!have_program(assembler) || !have_program(dumper))
    {
        printf("NOT RUN: nd500-as or nd500-dump was not found (on the PATH, or named by ND500_AS\n"
               "and ND500_DUMP). No instruction length was checked. NOTHING WAS TESTED and\n"
               "nothing counts as passed.\n");
        return NOT_RUN;
    }
    run_list("MATCH", &right, &failed);
    run_list("OPEN", &right, &failed);
    printf("%d probes: in %d every label lies where the jump pass counts it, %d failed\n",
           right + failed, right, failed);
    return failed ? 1 : 0;
}
