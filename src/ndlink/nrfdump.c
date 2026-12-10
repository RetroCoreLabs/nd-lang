/*
 * nrfdump.c - print what an NRF file loads, one line per load (nrfdump.h).
 *
 * The rule for each group is the one link.c carries out; the manual lines (LM, ND-860289-2
 * appendix D in the NDInsight Markdown copy) are given there and repeated here in short.
 */
#include "nrfdump.h"

#include "nrf.h"

#include <string.h>

enum
{
    DUMP_MAX_NAMES = 512 /* DEF and DDF names kept for FMO with a name */
};

/* A name from DEF or DDF and its place, for FMO NAME (LM 8356). */
struct dump_name
{
    unsigned sl;
    uint8_t sym[255];
    uint32_t value;
};

/* Where the dump is in the module: PP, DP and which one is BP (LM 8342-8352). */
struct dump_state
{
    uint32_t pp;
    uint32_t dp;
    uint32_t xp;   /* the free mode pointer (FMO, LM 8356-8361)                */
    int data_mode; /* 1 after DMO, 0 after PMO; FMO keeps the area in use      */
    int free_mode; /* 1 after FMO until the next PMO or DMO                    */
    FILE *out;
    unsigned nnames;
    struct dump_name names[DUMP_MAX_NAMES];
};

static uint32_t *bp_of(struct dump_state *s)
{
    if (s->free_mode)
    {
        return &s->xp;
    }
    return s->data_mode ? &s->dp : &s->pp;
}

static char area_of(const struct dump_state *s)
{
    return s->data_mode ? 'D' : 'P';
}

static void print_name(FILE *out, const nrf_group *g)
{
    unsigned i;
    for (i = 0; i < g->sl; i++)
    {
        int c = g->sym[i] & 0x7F;
        fputc((c > ' ' && c < 0x7F) ? c : '?', out);
    }
}

static void print_bytes(struct dump_state *s, const uint8_t *b, size_t n)
{
    size_t i;
    fprintf(s->out, "%c %08lx BYTES", area_of(s), (unsigned long)*bp_of(s));
    for (i = 0; i < n; i++)
    {
        fprintf(s->out, " %02x", b[i]);
    }
    fputc('\n', s->out);
    *bp_of(s) += (uint32_t)n;
}

/* Carry out one group that is not REP. Returns 0, 1 at END, -1 for a group not followed. */
static int dump_one(struct dump_state *s, const nrf_group *g)
{
    static const char *const mis_names[] = {"CGR0", "CGR1", "ADD", "SUB", "MUL", "DIV"};
    uint32_t *bp = bp_of(s);

    switch (g->control)
    {
    case NRF_NUL:
    case NRF_BEG:
        return 0;
    case NRF_END:
        return 1;
    case NRF_PMO:
        /* "BP = PP = PP + numeric value." (LM 8344) */
        s->pp += (uint32_t)g->value;
        s->data_mode = 0;
        s->free_mode = 0;
        return 0;
    case NRF_DMO:
        /* "BP = DP = DP + numeric value." (LM 8350) */
        s->dp += (uint32_t)g->value;
        s->data_mode = 1;
        s->free_mode = 0;
        return 0;
    case NRF_FMO:
    {
        /* "If the symbolic length <> 0, BP = XP = numeric value + value of the symbol. If
         * the symbolic field = 0, BP = XP = BP + numeric value. The information is loaded
         * in the area in use at the time. PP and DP are left unmodified." (LM 8356-8361) */
        uint32_t v = (uint32_t)g->value;
        if (g->sl != 0)
        {
            unsigned i;
            for (i = 0; i < s->nnames; i++)
            {
                if (s->names[i].sl == g->sl && memcmp(s->names[i].sym, g->sym, g->sl) == 0)
                {
                    break;
                }
            }
            if (i == s->nnames)
            {
                break; /* not a name defined before: NOT FOLLOWED */
            }
            v += s->names[i].value;
        }
        else
        {
            v += *bp;
        }
        s->xp = v;
        s->free_mode = 1;
        return 0;
    }
    case NRF_ADI:
    {
        /* "The numeric value is added into the NL next bytes of the current area, the
         * first of which is pointed to by BP. BP is then incremented by NL." (LM 8373) */
        unsigned i;
        fprintf(s->out, "%c %08lx ADI", area_of(s), (unsigned long)*bp);
        for (i = 0; i < g->nl; i++)
        {
            fprintf(s->out, " %02x", g->num[i]);
        }
        fputc('\n', s->out);
        *bp += g->nl;
        return 0;
    }
    case NRF_AJS:
        /* "BP = BP + numeric value." (LM 8332) */
        *bp += (uint32_t)g->value;
        return 0;
    case NRF_LDI:
        /* "The NL trailing bytes are loaded ... BP is then incremented by NL." (LM 8369) */
        print_bytes(s, g->num, g->nl);
        return 0;
    case NRF_LDN:
        /* "Load the N bytes following the numeric field." (LM 8419) */
        print_bytes(s, g->raw, g->nraw);
        return 0;
    case NRF_APA:
    case NRF_ADA:
        /* "The PP (DP) value + the numeric value is stored into the next four bytes.
         * BP = BP + 4." (LM 8377-8378, 8382) */
        fprintf(s->out, "%c %08lx ADDR %c %08lx\n", area_of(s), (unsigned long)*bp,
                g->control == NRF_APA ? 'P' : 'D',
                (unsigned long)((g->control == NRF_APA ? s->pp : s->dp) + (uint32_t)g->value));
        *bp += 4;
        return 0;
    case NRF_REF:
    case NRF_DRF:
    case NRF_LRF:
    {
        /* "NL=0, the symbol value will occupy the next four bytes. NL<>0 ... the next N
         * bytes" and "BP is then incremented by an equivalent number of bytes" (LM
         * 8280-8285). With NL 0 the number is 0. */
        unsigned nbytes = g->nl ? g->nl : 4u;
        fprintf(s->out, "%c %08lx %s ", area_of(s), (unsigned long)*bp,
                nrf_control_name(g->control));
        print_name(s->out, g);
        fprintf(s->out, " %+ld %u\n", (long)(g->nl ? g->value : 0), nbytes);
        *bp += nbytes;
        return 0;
    }
    case NRF_DEF:
    case NRF_DDF:
        /* DEF with NL 0: the value is PP (LM 8271); DDF: DP (LM 8302). A numeric field is
         * printed as it is. */
        fprintf(s->out, "%s ", nrf_control_name(g->control));
        print_name(s->out, g);
        if (s->nnames < DUMP_MAX_NAMES)
        {
            struct dump_name *n = &s->names[s->nnames++];
            n->sl = g->sl;
            memcpy(n->sym, g->sym, g->sl);
            n->value = g->nl ? (uint32_t)g->value
                             : (g->control == NRF_DEF ? s->pp : s->dp);
        }
        if (g->nl)
        {
            fprintf(s->out, " = %08lx\n", (unsigned long)(uint32_t)g->value);
        }
        else
        {
            fprintf(s->out, " %c %08lx\n", g->control == NRF_DEF ? 'P' : 'D',
                    (unsigned long)(g->control == NRF_DEF ? s->pp : s->dp));
        }
        return 0;
    case NRF_MSA:
        fprintf(s->out, "MSA NL %u %08lx P %08lx\n", g->nl, (unsigned long)(uint32_t)g->value,
                (unsigned long)s->pp);
        return 0;
    case NRF_MIS:
        if (g->value >= NRF_MIS_ADD && g->value <= NRF_MIS_DIV)
        {
            fprintf(s->out, "MIS %s\n", mis_names[g->value]);
            return 0;
        }
        break;
    case NRF_RMV:
        /* "Remove symbol from the symbol table" (LM 8317-8321): nothing is loaded and no
         * pointer moves; the name is printed. */
        fputs("RMV ", s->out);
        print_name(s->out, g);
        fputc('\n', s->out);
        return 0;
    case NRF_MSG:
        fputs("MSG ", s->out);
        print_name(s->out, g);
        fputc('\n', s->out);
        return 0;
    default:
        break;
    }
    fprintf(s->out, "NOT FOLLOWED %s at %08lx\n", nrf_control_name(g->control),
            (unsigned long)g->offset);
    return -1;
}

int ndl_dump_nrf(const uint8_t *buf, size_t len, FILE *out)
{
    struct dump_state s;
    size_t pos = 0;

    s.pp = 0;
    s.dp = 0;
    s.xp = 0;
    s.data_mode = 0;
    s.free_mode = 0;
    s.nnames = 0;
    s.out = out;
    while (pos < len)
    {
        nrf_group g;
        int r;
        if (nrf_read_group(buf, len, pos, &g) != 0)
        {
            fprintf(out, "NOT FOLLOWED: the file ends inside a group at %08lx\n",
                    (unsigned long)pos);
            return -1;
        }
        pos = g.offset + g.length;
        if (g.control == NRF_EOF)
        {
            return 0;
        }
        if (g.control == NRF_REP)
        {
            /* REP: the next group is loaded `count` times, the count unsigned; 0 loads it
             * zero times (measured on B01, link.c exec_repeat). A compound group is not
             * followed here. */
            nrf_group h;
            uint64_t i;
            if (nrf_read_group(buf, len, pos, &h) != 0 ||
                (h.control == NRF_MIS && h.value == NRF_MIS_CGR0))
            {
                fprintf(out, "NOT FOLLOWED REP at %08lx\n", (unsigned long)g.offset);
                return -1;
            }
            pos = h.offset + h.length;
            for (i = 0; i < g.uvalue; i++)
            {
                if (dump_one(&s, &h) < 0)
                {
                    return -1;
                }
            }
            continue;
        }
        r = dump_one(&s, &g);
        if (r < 0)
        {
            return -1;
        }
        if (r > 0)
        {
            return 0;
        }
    }
    return 0;
}
