/*
 * lengths_nd500.c - does the ND-500 back end know how long its own instructions are?
 *
 * The pass that picks the size of every jump (src/be-nd500/jumps.c) works out the length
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
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jumps.h"

#define NOT_RUN 77

/* The day $DATE gives: as bytes_nd500.c, PROBE_DATE (BUGS.md B6) */
#define PROBE_DATE "SOURCE_DATE_EPOCH=1767355200 "

static const char *assembler;
static const char *dumper;

static int run(const char *fmt, ...)
{
    char cmd[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof cmd, fmt, ap);
    va_end(ap);
    return system(cmd);
}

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
    long value;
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
        unsigned long value;
        int index;
        if (sscanf(line, "%d %79s %39s 0x%lx", &index, name, kind, &value) != 4)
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
        t->v[t->n].value = (long)value;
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

static void one_label(void *ctx, const char *name, size_t name_len, long offset)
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
                 "the label %.*s: the assembler put it at %ld, the pass counts %ld", (int)name_len,
                 name, c->table->v[i].value, offset);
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
    char *text;
    size_t len = 0;
    symbols table;
    check c;
    long size = 0;

    name = name ? name + 1 : probe;
    snprintf(src, sizeof src, "%s/%s.PLNC", BYTES_PROBE_DIR, probe);
    snprintf(dir, sizeof dir, "%s/%.*s", BYTES_PROBE_DIR, (int)(name - probe), probe);
    snprintf(work, sizeof work, "%s/%s", BYTES_WORK_DIR, name);
    if (run(PROBE_DATE "\"%s\" -I \"%s\" -I \"%s/../corpus/include\" \"%s\" -o \"%s.s\" > "
                       "\"%s.planc.log\" 2>&1",
            BYTES_PLANCC, dir, BYTES_PROBE_DIR, src, work, work) != 0)
    {
        printf("FAILED  %s: planc did not compile it (%s.planc.log)\n", name, work);
        return 1;
    }
    if (run("\"%s\" -L -o \"%s.o\" \"%s.s\" > \"%s.as.log\" 2>&1", assembler, work, work, work) !=
        0)
    {
        printf("FAILED  %s: nd500-as failed on the text planc wrote (%s.s)\n", name, work);
        return 1;
    }
    if (run("\"%s\" -s \"%s.o\" > \"%s.sym\" 2>&1", dumper, work, work) != 0)
    {
        printf("FAILED  %s: nd500-dump failed on the object (%s.o)\n", name, work);
        return 1;
    }
    snprintf(path, sizeof path, "%s.sym", work);
    if (read_symbols(&table, path) != 0)
    {
        printf("FAILED  %s: cannot read %s\n", name, path);
        return 1;
    }
    snprintf(path, sizeof path, "%s.s", work);
    text = read_file(path, &len);
    if (!text)
    {
        printf("FAILED  %s: cannot read %s\n", name, path);
        free(table.v);
        return 1;
    }
    memset(&c, 0, sizeof c);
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
    if (run("command -v \"%s\" > /dev/null 2>&1", assembler) != 0 ||
        run("command -v \"%s\" > /dev/null 2>&1", dumper) != 0)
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
