/*
 * prog.c - linking ND-100 BRF objects into a :PROG file. The rules are in prog.h.
 */
#include "prog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "brf.h"

/* The most symbols one program has. PLANC-1BANK-F00 has 133 ENTR and 131 LIBR names; a
 * program with every unit of it and a few hundred of its own stays far below. */
#define PROG_MAX_SYMBOLS 4096

/* A REF waiting for its symbol: the word at `address` gets the symbol's address. */
typedef struct
{
    uint16_t address;
    int32_t next; /* the next waiting REF of the same symbol, -1 at the end */
} prog_waiting;

typedef struct
{
    char name[BRF_NAME_MAX + 2];
    int defined;
    uint16_t value;
    int32_t first_waiting; /* -1: none */
} prog_symbol;

typedef struct
{
    uint16_t *mem;    /* the bank, PROG_ADDRESS_SPACE words */
    uint32_t clc;     /* the location counter; 0x10000 is one past the bank */
    uint32_t highest; /* one past the highest address anything was loaded at */
    prog_symbol *sym;
    size_t nsym;
    prog_waiting *wait;
    size_t nwait;
    size_t wait_cap;
    int has_main;
    uint16_t start;
    char *why;
    size_t why_size;
} prog_state;

/* The 16-bit word `i` of a group, high byte first. */
static uint16_t group_word(const brf_record *rec, size_t i)
{
    return (uint16_t)((rec->words[2 * i] << 8) | rec->words[2 * i + 1]);
}

static prog_symbol *find_symbol(prog_state *s, const char *name)
{
    size_t i;
    for (i = 0; i < s->nsym; i++)
    {
        if (strcmp(s->sym[i].name, name) == 0)
        {
            return &s->sym[i];
        }
    }
    return NULL;
}

static prog_symbol *symbol(prog_state *s, const char *name)
{
    prog_symbol *p = find_symbol(s, name);
    if (p != NULL)
    {
        return p;
    }
    if (s->nsym >= PROG_MAX_SYMBOLS)
    {
        snprintf(s->why, s->why_size, "more than %d symbols", PROG_MAX_SYMBOLS);
        return NULL;
    }
    p = &s->sym[s->nsym++];
    memset(p, 0, sizeof *p);
    {
        size_t k = strlen(name);
        if (k >= sizeof p->name)
        {
            s->nsym--;
            snprintf(s->why, s->why_size, "a symbol longer than %d characters", BRF_NAME_MAX + 1);
            return NULL;
        }
        memcpy(p->name, name, k + 1);
    }
    p->first_waiting = -1;
    return p;
}

/* One word at the location counter, which then moves on. */
static int put_word(prog_state *s, uint16_t v)
{
    if (s->clc >= PROG_ADDRESS_SPACE)
    {
        snprintf(s->why, s->why_size, "the program does not fit in one bank of 64K words");
        return -1;
    }
    s->mem[s->clc++] = v;
    if (s->clc > s->highest)
    {
        s->highest = s->clc;
    }
    return 0;
}

/* ENTR or MAIN: `name` gets the value of the location counter; every REF waiting for it
 * gets that address. */
static int define(prog_state *s, const char *name, const char *file)
{
    prog_symbol *p = symbol(s, name);
    int32_t k;
    if (p == NULL)
    {
        return -1;
    }
    if (p->defined)
    {
        snprintf(s->why, s->why_size, "%s: %s is defined twice", file, name);
        return -1;
    }
    p->defined = 1;
    p->value = (uint16_t)s->clc;
    for (k = p->first_waiting; k >= 0; k = s->wait[k].next)
    {
        s->mem[s->wait[k].address] = p->value;
    }
    p->first_waiting = -1;
    return 0;
}

/* REF: the word at the location counter is the address of `name`. */
static int reference(prog_state *s, const char *name)
{
    prog_symbol *p = symbol(s, name);
    uint16_t at = (uint16_t)s->clc;
    if (p == NULL)
    {
        return -1;
    }
    if (put_word(s, p->defined ? p->value : 0) != 0)
    {
        return -1;
    }
    if (!p->defined)
    {
        if (s->nwait == s->wait_cap)
        {
            size_t cap = s->wait_cap ? s->wait_cap * 2 : 256;
            prog_waiting *w = (prog_waiting *)realloc(s->wait, cap * sizeof *w);
            if (w == NULL)
            {
                snprintf(s->why, s->why_size, "out of memory");
                return -1;
            }
            s->wait = w;
            s->wait_cap = cap;
        }
        s->wait[s->nwait].address = at;
        s->wait[s->nwait].next = p->first_waiting;
        p->first_waiting = (int32_t)s->nwait;
        s->nwait++;
    }
    return 0;
}

/* A symbol that is referred to and not defined: a library unit with it as LIBR is wanted. */
static int wanted(prog_state *s, const char *name)
{
    prog_symbol *p = find_symbol(s, name);
    return p != NULL && !p->defined && p->first_waiting >= 0;
}

/*
 * Loads one unit; the reader stands on the group after BEG. Returns 0 at its END, -1 on
 * an error (in s->why).
 */
static int load_unit(prog_state *s, brf_reader *r, const char *file, size_t unit, int library)
{
    uint16_t pb = (uint16_t)s->clc; /* the program base: the counter at BEG (RL 1345) */
    brf_record rec;
    size_t i;
    int got;

    while ((got = brf_next(r, &rec)) == 1)
    {
        switch (rec.control)
        {
        case BRF_LONGF:
            break;
        case BRF_LIBR: /* only a condition for loading, read before the unit was loaded. In a
                          file not loaded in library mode: what the real linker does is not
                          measured (the probes load their objects with LIBRARY-MODE off and
                          none has a LIBR group) */
            if (!library)
            {
                snprintf(s->why, s->why_size,
                         "%s: unit %zu: a LIBR group outside library mode is not built "
                         "(docs/BUGS.md F7a)",
                         file, unit);
                return -1;
            }
            break;
        case BRF_LF:
            if (put_word(s, group_word(&rec, 0)) != 0)
            {
                return -1;
            }
            break;
        case BRF_LNF:
            for (i = 0; i < rec.nwords; i++)
            {
                if (put_word(s, group_word(&rec, i)) != 0)
                {
                    return -1;
                }
            }
            break;
        case BRF_LR: /* W1 + PB - 1: the first word of the unit counts as 1 (brf.h) */
            if (put_word(s, (uint16_t)(group_word(&rec, 0) + pb - 1u)) != 0)
            {
                return -1;
            }
            break;
        case BRF_AFL: /* W1 + (CLC) -> (CLC), fill zeros (RL 1340) */
        {
            uint16_t n = group_word(&rec, 0);
            for (i = 0; i < n; i++)
            {
                if (put_word(s, 0) != 0)
                {
                    return -1;
                }
            }
            break;
        }
        case BRF_SRL: /* W1 + PB - 1 -> (CLC) (RL 1341; the base as for LR) */
            s->clc = (uint16_t)(group_word(&rec, 0) + pb - 1u);
            break;
        case BRF_AFR: /* W1 + (W2 + PB - 1) -> (W2 + PB - 1) (RL 1337) */
        {
            uint16_t at = (uint16_t)(group_word(&rec, 1) + pb - 1u);
            s->mem[at] = (uint16_t)(s->mem[at] + group_word(&rec, 0));
            break;
        }
        case BRF_ENTR:
            if (define(s, rec.name, file) != 0)
            {
                return -1;
            }
            break;
        case BRF_MAIN: /* the start of the program, and an entry of that name */
            if (s->has_main)
            {
                snprintf(s->why, s->why_size, "%s: a second MAIN (%s)", file, rec.name);
                return -1;
            }
            s->has_main = 1;
            s->start = (uint16_t)s->clc;
            if (define(s, rec.name, file) != 0)
            {
                return -1;
            }
            break;
        case BRF_REF:
            if (reference(s, rec.name) != 0)
            {
                return -1;
            }
            break;
        case BRF_END:
            if (!rec.checksum_ok)
            {
                snprintf(s->why, s->why_size, "%s: unit %zu: the checksum is wrong", file, unit);
                return -1;
            }
            return 0;
        default:
            snprintf(s->why, s->why_size,
                     "%s: unit %zu: group %s (%03o) is not built (docs/BUGS.md F7a)", file, unit,
                     brf_group_name(rec.control), (unsigned)rec.control);
            return -1;
        }
    }
    snprintf(s->why, s->why_size, "%s: unit %zu: the file ends inside the unit", file, unit);
    return -1;
}

/* Skips a unit that is not wanted, up to and including its END (RL 1213: "check-read"). */
static int skip_unit(prog_state *s, brf_reader *r, const char *file, size_t unit)
{
    brf_record rec;
    int got;
    while ((got = brf_next(r, &rec)) == 1)
    {
        if (rec.control == BRF_END)
        {
            return 0;
        }
    }
    snprintf(s->why, s->why_size, "%s: unit %zu: not BRF, or the file ends inside it", file, unit);
    return -1;
}

/* Whether a library unit is wanted: one of the LIBR groups right behind its BEG names a
 * symbol that is referred to and not defined. The reader `r` is not moved. */
static int unit_wanted(prog_state *s, const brf_reader *r)
{
    brf_reader look = *r;
    brf_record rec;
    while (brf_next(&look, &rec) == 1)
    {
        if (rec.control == BRF_LONGF)
        {
            continue;
        }
        if (rec.control != BRF_LIBR)
        {
            return 0;
        }
        if (wanted(s, rec.name))
        {
            return 1;
        }
    }
    return 0;
}

static int load_file(prog_state *s, const prog_input *in)
{
    brf_reader r;
    brf_record rec;
    size_t unit = 0;
    int got;

    brf_reader_init(&r, in->data, in->len);
    while ((got = brf_next(&r, &rec)) == 1)
    {
        if (rec.control == BRF_EOF)
        {
            return 0;
        }
        if (rec.control != BRF_BEG)
        {
            snprintf(s->why, s->why_size, "%s: group %s outside a unit", in->name,
                     brf_group_name(rec.control));
            return -1;
        }
        unit++;
        if (in->library && !unit_wanted(s, &r))
        {
            if (skip_unit(s, &r, in->name, unit) != 0)
            {
                return -1;
            }
            continue;
        }
        if (load_unit(s, &r, in->name, unit, in->library) != 0)
        {
            return -1;
        }
    }
    if (got < 0)
    {
        snprintf(s->why, s->why_size, "%s: not BRF at byte %zu", in->name, r.pos);
        return -1;
    }
    return 0;
}

/* The names left undefined, for the message: "undefined: A B C". */
static int report_undefined(prog_state *s)
{
    size_t i;
    size_t used;
    int any = 0;
    used = (size_t)snprintf(s->why, s->why_size, "undefined (docs/BUGS.md F7b):");
    for (i = 0; i < s->nsym; i++)
    {
        if (!s->sym[i].defined && used < s->why_size)
        {
            used += (size_t)snprintf(s->why + used, s->why_size - used, " %s", s->sym[i].name);
            any = 1;
        }
    }
    return any;
}

int prog_link(const prog_input *in, size_t n, uint8_t **out, size_t *out_len, char *why, size_t why_size)
{
    prog_state s;
    size_t i;
    size_t len;
    uint8_t *f;
    int rc = -1;

    *out = NULL;
    *out_len = 0;
    memset(&s, 0, sizeof s);
    s.why = why;
    s.why_size = why_size;
    if (why_size)
    {
        why[0] = '\0';
    }
    s.mem = (uint16_t *)calloc(PROG_ADDRESS_SPACE, sizeof *s.mem);
    s.sym = (prog_symbol *)calloc(PROG_MAX_SYMBOLS, sizeof *s.sym);
    if (s.mem == NULL || s.sym == NULL)
    {
        snprintf(why, why_size, "out of memory");
        goto done;
    }
    for (i = 0; i < n; i++)
    {
        if (load_file(&s, &in[i]) != 0)
        {
            goto done;
        }
    }
    if (report_undefined(&s))
    {
        goto done;
    }
    if (!s.has_main)
    {
        snprintf(why, why_size, "no MAIN group: no start address (docs/BUGS.md F7c)");
        goto done;
    }
    if (s.highest == 0)
    {
        snprintf(why, why_size, "nothing was loaded");
        goto done;
    }

    /* fact 2: 512 + 2 * (last - first + 1) bytes, rounded up to 2048 */
    len = PROG_HEADER_SIZE + 2u * (size_t)s.highest;
    len = (len + PROG_FILE_ROUND - 1u) / PROG_FILE_ROUND * PROG_FILE_ROUND;
    f = (uint8_t *)calloc(len, 1);
    if (f == NULL)
    {
        snprintf(why, why_size, "out of memory");
        goto done;
    }
    {
        uint16_t head[8];
        head[0] = s.start;                    /* start                          */
        head[1] = s.start;                    /* restart: the same (PM 2)       */
        head[2] = 0;                          /* first address                  */
        head[3] = (uint16_t)(s.highest - 1u); /* last address                   */
        head[4] = PROG_NO_BANK2;              /* no bank 2                      */
        head[5] = 0;
        head[6] = 0;
        head[7] = 0; /* no data-bank copy             */
        for (i = 0; i < 8; i++)
        {
            f[2 * i] = (uint8_t)(head[i] >> 8);
            f[2 * i + 1] = (uint8_t)head[i];
        }
    }
    for (i = 0; i < s.highest; i++)
    {
        f[PROG_HEADER_SIZE + 2 * i] = (uint8_t)(s.mem[i] >> 8);
        f[PROG_HEADER_SIZE + 2 * i + 1] = (uint8_t)s.mem[i];
    }
    *out = f;
    *out_len = len;
    rc = 0;
done:
    free(s.mem);
    free(s.sym);
    free(s.wait);
    return rc;
}

/* ---- the command ----------------------------------------------------------------------- */

static uint8_t *read_whole(const char *path, size_t *len)
{
    FILE *fp = fopen(path, "rb");
    uint8_t *buf = NULL;
    size_t cap = 0;
    size_t n = 0;
    size_t got;
    if (fp == NULL)
    {
        return NULL;
    }
    for (;;)
    {
        if (n == cap)
        {
            size_t nc = cap ? cap * 2 : 65536;
            uint8_t *nb = (uint8_t *)realloc(buf, nc);
            if (nb == NULL)
            {
                free(buf);
                fclose(fp);
                return NULL;
            }
            buf = nb;
            cap = nc;
        }
        got = fread(buf + n, 1, cap - n, fp);
        n += got;
        if (got == 0)
        {
            break;
        }
    }
    fclose(fp);
    *len = n;
    return buf;
}

int prog_command(int argc, char **argv)
{
    prog_input *in = (prog_input *)calloc((size_t)(argc > 0 ? argc : 1), sizeof *in);
    const char *out_path = NULL;
    size_t n = 0;
    size_t i;
    int a;
    int rc = 1;
    uint8_t *file = NULL;
    size_t file_len = 0;
    char why[1024];

    if (in == NULL)
    {
        fprintf(stderr, "ndlink: out of memory\n");
        return 1;
    }
    for (a = 1; a < argc; a++)
    {
        int lib = 0;
        if (strcmp(argv[a], "-o") == 0 && a + 1 < argc)
        {
            out_path = argv[++a];
            continue;
        }
        if (strcmp(argv[a], "-l") == 0 && a + 1 < argc)
        {
            lib = 1;
            a++;
        }
        else if (argv[a][0] == '-')
        {
            fprintf(stderr, "ndlink --prog: unknown option %s\n", argv[a]);
            goto done;
        }
        in[n].name = argv[a];
        in[n].library = lib;
        in[n].data = read_whole(argv[a], &in[n].len);
        if (in[n].data == NULL)
        {
            fprintf(stderr, "ndlink: cannot read %s\n", argv[a]);
            goto done;
        }
        n++;
    }
    if (out_path == NULL || n == 0)
    {
        fprintf(stderr, "usage: ndlink --prog -o NAME.PROG OBJECT.BRF ... [-l LIBRARY.BRF] ...\n");
        goto done;
    }
    if (prog_link(in, n, &file, &file_len, why, sizeof why) != 0)
    {
        fprintf(stderr, "ndlink: %s\n", why);
        goto done;
    }
    {
        FILE *fp = fopen(out_path, "wb");
        if (fp == NULL || fwrite(file, 1, file_len, fp) != file_len)
        {
            fprintf(stderr, "ndlink: cannot write %s\n", out_path);
            if (fp != NULL)
            {
                fclose(fp);
            }
            goto done;
        }
        if (fclose(fp) != 0)
        {
            fprintf(stderr, "ndlink: cannot write %s\n", out_path);
            goto done;
        }
    }
    rc = 0;
done:
    for (i = 0; i < n; i++)
    {
        free((void *)in[i].data);
    }
    free(in);
    free(file);
    return rc;
}
