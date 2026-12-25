/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* nplrev.c - reverse NPL: MAC text of the NPL compiler back to NPL source (docs/npl/reverse-npl.md).
 *
 * The text is read as the compiler writes it: per SUBR a blank line, the body, )FILL and its )KILL lines; at the end
 * %, )LINE, %. Inside a body every MAC line becomes one NPL statement where a rule says how; the rules are the forward
 * compiler's tables read backwards (npl.h: npl_mem_form_at, npl_reg_words, npl_rel_form_at, npl_jump_form_at) and forms
 * measured in the probes (named at each rule). A line no rule reads becomes a `*` line. A compiler label (,0001) that is
 * not the end of an IF or ELSE cannot be written in NPL, so such a text is refused by name.
 *
 * Every result is proved: the NPL text is compiled again and must give the same MAC text, or it is refused.
 */
#include "nplrev.h"

#include "npl.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAXTOK = 8,
    TOKCAP = 24,
    MAXVARS = 4096, /* unit U02 declares 297 INTEGER names before its first SUBR */
    MAXLOOP = 32,
    MAXDONE = 512, /* ctx.words: the ELSE jumps remembered per text */
    MAXLAB = 4096, /* anonymous labels of a text written from words (ctx.words) */
    MAXDISP = 256  /* made DISP names in one SUBR: one per 8-bit displacement at most */
};

/* one MAC line split at spaces; label: the line starts with spaces and is NAME=* (a label line) */
typedef struct
{
    const char *text;
    size_t len;
    int ntok;
    char tok[MAXTOK][TOKCAP];
    int indented;
} Line;

typedef struct
{
    Line *lines;
    size_t n;
    char *out;
    size_t out_len, out_cap;
    int oom;
    int refused;
    char reason[200];
    int lines_npl, lines_star;
    char vars[MAXVARS][8]; /* local variables of the SUBR being read */
    int vwords[MAXVARS];   /* their words: 1 INTEGER, 2 DOUBLE, 3 TRIPLE */
    char vfwd[MAXVARS];    /* ctx.words: declared NAME=? in the SUBR's head, its place (INTEGER NAME:=n) not read yet */
    signed char vptr[MAXVARS];   /* ctx.words: such a local is a pointer: 1 INTEGER, 2 DOUBLE, 3 TRIPLE POINTER */
    char vplain[MAXVARS];        /* ctx.words: an instruction uses such a local plain, not through I */
    char vref[MAXVARS];          /* ctx.words: such a local is named on a line of the SUBR: 2 plain before its place,
                                  * 1 only after it or quoted, 0 on no line (forward_refs) */
    size_t vplace[MAXVARS];      /* ctx.words: the label line of such a local's place */
    int nvars;
    int nglobal; /* the first nglobal of vars are declared outside every SUBR */
    int nsubr;
    npl_rev_ctx ctx;
    char loop_sl[MAXLOOP][TOKCAP], loop_el[MAXLOOP][TOKCAP]; /* the open loops: start and end labels */
    size_t loop_od[MAXLOOP]; /* the line where its OD starts */
    int nloop;
    char entries[MAXVARS][8]; /* entry names of other SUBRs (ctx.entries) */
    size_t nentries;
    int user_target; /* test_one takes a user label as the target (IF .. GO) */
    int go_far;      /* ctx.words: the test test_one read jumps through a literal, JMP I (NAME: IF .. GO FAR NAME */
    const char *or_lab; /* ctx.words, or_go: the last test of IF a OR b GO L skips over this label line to the JMP */
    /* ctx.words: every anonymous label ,nnnn, the line where it stands and how many tokens name it */
    char lab_name[MAXLAB][TOKCAP];
    size_t lab_line[MAXLAB];
    int lab_refs[MAXLAB];
    int nlab;
    size_t limit; /* ctx.words: the line that ends the part being read (its end label or )FILL) */
    size_t outer_limit; /* ctx.words: the limit of the part around it (an ELSE part may run to there) */
    char chain;         /* ctx.words: the register of the statement just written (chain_reg), 0 none */
    size_t chain_end;   /* ctx.words: out_len after it; any output since then ends the chain */
    int last_copy;      /* ctx.words: the statement just written is a bare copy (y:=x or x=:y) */
    char alt_reg;       /* ctx.words: the statement just written is a copy x=:y on its own line: y, else 0 */
    size_t alt_pos;     /* its start in out */
    char alt_text[16];  /* the same copy written y:=x */
    /* ctx.words: the made DISP names of the SUBR being read, one per displacement of an operand "d,B" or "d,X" */
    char disp_nm[MAXDISP][8];
    int disp_off[MAXDISP];
    int disp_w[MAXDISP]; /* words of the made DISP name: 1 INTEGER, 2 DOUBLE, 3 TRIPLE */
    int ndisp;
    char stops[MAXLOOP][TOKCAP]; /* the end labels of the blocks being read, outermost first ("" for none) */
    int nstops;
    size_t else_jmp[MAXLOOP]; /* ctx.words: the lines of the ELSE jumps being read (JMP to the end of an ELSE part) */
    int nelse;
    size_t else_done[MAXDONE]; /* ctx.words: the lines of the ELSE jumps read in this text */
    int ndone;
    /* ctx.words: the anonymous labels a * line has named so far; such a label that ends an IF is written after FI */
    char star_labs[MAXDONE][TOKCAP];
    int nstar_labs;
} R;

/* ---------------------------------------------------------------- output */
static void put(R *r, const char *s)
{
    size_t n = strlen(s);
    if (r->oom)
    {
        return;
    }
    if (r->out_len + n + 1 > r->out_cap)
    {
        size_t cap = r->out_cap ? r->out_cap * 2 : 4096;
        char *nb;
        while (cap < r->out_len + n + 1)
        {
            cap *= 2;
        }
        nb = (char *)realloc(r->out, cap);
        if (!nb)
        {
            r->oom = 1;
            return;
        }
        r->out = nb;
        r->out_cap = cap;
    }
    memcpy(r->out + r->out_len, s, n);
    r->out_len += n;
    r->out[r->out_len] = 0;
}
/* a statement on one register, R:=.., R=:.., R+.. and the other operators: the register letter, else 0 */
static char chain_reg(const char *s)
{
    if (!s[0] || !strchr("ATXDBL", s[0]))
    {
        return 0;
    }
    if (!strncmp(s + 1, ":=", 2) || !strncmp(s + 1, "=:", 2) || !strncmp(s + 1, "/\\", 2) ||
        !strncmp(s + 1, "\\/", 2) || (s[1] && strchr("+-*", s[1])))
    {
        return s[0];
    }
    /* R BONE n, R BZERO n, R SH n, R SHZ n ... on one register (our npl: A:=VV SH 3 BZERO 7=:VV and A BONE 2 BZERO 3:=X
     * compile operation by operation, the same words as the statements one by one) */
    if (s[1] == ' ' && (!strncmp(s + 2, "BONE ", 5) || !strncmp(s + 2, "BZERO ", 6) || !strncmp(s + 2, "SH", 2)))
    {
        return s[0];
    }
    return 0;
}
/* ctx.words: a GO right after a plain statement (no IF, FI, ELSE, DO, OD, WHILE, label, declaration, EXIT, GO or *
 * line) is written on that statement's line. The training sources (U02-U40, round 16) put a GO after a plain
 * statement on its line 672 times and on a line of its own 318 times; an EXIT 109 and 126 times, so EXIT stays alone */
static int go_joins(const R *r, const char *s)
{
    size_t e, b;
    char ln[200];
    if (!r->ctx.words || strncmp(s, "GO ", 3) || r->out_len < 2 || r->out[r->out_len - 1] != '\n')
    {
        return 0;
    }
    e = r->out_len - 1;
    b = e;
    while (b > 0 && r->out[b - 1] != '\n')
    {
        b--;
    }
    if (e - b == 0 || e - b >= sizeof ln)
    {
        return 0;
    }
    memcpy(ln, r->out + b, e - b);
    ln[e - b] = 0;
    if (ln[0] == '*' || ln[strlen(ln) - 1] == ':')
    {
        return 0;
    }
    static const char *const W[] = {"IF", "FI", "ELSE", "THEN", "DO", "OD", "WHILE", "EXIT", "EXITA", "GO", "SUBR",
                                    "RBUS", "INTEGER", "DISP", "PSID", "SYMBOL", "POINTER"};
    for (size_t p = 0; ln[p];)
    {
        size_t q = p;
        while (isalnum((unsigned char)ln[q]))
        {
            q++;
        }
        for (size_t k = 0; q > p && k < sizeof W / sizeof W[0]; k++)
        {
            if (strlen(W[k]) == q - p && !strncmp(ln + p, W[k], q - p))
            {
                return 0;
            }
        }
        p = q > p ? q : p + 1;
    }
    return 1;
}

static void stmt(R *r, const char *s)
{
    if (go_joins(r, s))
    {
        r->out_len--; /* the line end of the statement before */
        r->out[r->out_len] = 0;
        put(r, "; ");
        put(r, s);
        put(r, "\n");
        r->chain = 0;
        r->alt_reg = 0;
        r->last_copy = 0;
        return;
    }
    /* ctx.words: a statement on the register the statement just before worked on, with nothing between, joins it as
     * one chain (A:=L then A=:V is A:=L=:V, the form of the sources: MP-P2-PERF-SAMP.NPL A:=L=:"LREG"); the compiler
     * writes one instruction per operation either way */
    char c = chain_reg(s);
    /* ... but A=:A stands alone: its other way of writing, A:=A, writes no word (RJ05), so a chain on it (A:=A=:T)
     * would lose the word (XA01; U41 SGMTY 000272) */
    if (r->ctx.words && strlen(s) == 4 && s[0] == s[3] && !strncmp(s + 1, "=:", 2))
    {
        r->alt_reg = 0;
        r->last_copy = 0;
        put(r, s);
        put(r, "\n");
        r->chain = 0;
        r->chain_end = r->out_len;
        return;
    }
    /* ... but not y:=x then +1: our npl compiles y:=x+1 to one word, COPY Sx Dy AD1 (measured for A:=L+1, X:=T+1,
     * B:=X+1, T:=A+1), the two statements to two (GETFU commoncode 020672 COPY ST DX, AAX 1) */
    int copy_then_1 = r->last_copy && s[0] && !strcmp(s + 1, "+1");
    int is_copy = strlen(s) == 4 && c && s[3] && strchr("ATXDBL", s[3]) &&
                  (!strncmp(s + 1, "=:", 2) || !strncmp(s + 1, ":=", 2));
    r->last_copy = r->ctx.words && is_copy;
    if (copy_then_1)
    {
        r->alt_reg = 0;
        put(r, s);
        put(r, "\n");
        r->chain = c;
        r->chain_end = r->out_len;
        return;
    }
    /* a copy written x=:y just before, on a line of its own, and this statement works on y: the copy as y:=x, so the
     * two chain (the sources write A:=L=:"LREG", MP-P2-PERF-SAMP.NPL) */
    if (r->ctx.words && c && r->alt_reg && c == r->alt_reg && r->out_len == r->chain_end && !r->oom)
    {
        r->out_len = r->alt_pos;
        r->out[r->out_len] = 0;
        put(r, r->alt_text);
        put(r, "\n");
        r->chain = r->alt_reg;
        r->chain_end = r->out_len;
    }
    r->alt_reg = 0;
    if (r->ctx.words && c && r->chain && c == r->chain && r->out_len == r->chain_end && !r->oom)
    {
        r->out_len--; /* the line end of the statement before */
        r->out[r->out_len] = 0;
        put(r, s + 1);
        put(r, "\n");
        r->chain_end = r->out_len;
        return;
    }
    /* a copy on a line of its own: the other way of writing it, kept in case the next statement chains on the other
     * register (x=:y <-> y:=x) */
    if (r->ctx.words && strlen(s) == 4 && c && s[3] && strchr("ATXDBL", s[3]) &&
        (!strncmp(s + 1, "=:", 2) || !strncmp(s + 1, ":=", 2)))
    {
        r->alt_reg = s[3];
        r->alt_pos = r->out_len;
        snprintf(r->alt_text, sizeof r->alt_text, s[1] == '=' ? "%c:=%c" : "%c=:%c", s[3], s[0]);
    }
    put(r, s);
    put(r, "\n");
    r->chain = c;
    r->chain_end = r->out_len;
}
/* the longest line our npl and the real NPL-1896D read: 126 characters ("***** TOO LONG INPUT LINE" from 127, npl.c) */
enum
{
    SUBR_LINE_MAX = 126
};

/* a continued SUBR list fills each of its lines to at most 64 characters: the longest line of the 8 SUBR lists the real
 * sources write over lines (CC-P2-N500.NPL 179; the others 42 to 63) */
enum
{
    SUBR_PART_MAX = 64
};

/* A SUBR name list longer than the line our npl reads, in the form of the real sources (RP-P2-MONCALLS.NPL 3162-3165,
 * 09-CDR2.NPL 496-500): "@ICR", "SUBR " and the names, each line but the last ended by a comma, the continuation lines
 * indented 5 spaces under the first name, the last ended by ";", then "@CR;". Outside @ICR a line that ends with a
 * comma is an error in the real NPL-1896D and in ours (probes SL01-SL31, 58c3ec40d); under @ICR the command waits for
 * the ";" (npl.c cmd_wait). Returns 0 when one name alone does not fit a line. */
static int subr_over_lines(R *r, const char *names)
{
    char ln[SUBR_PART_MAX + 2];
    size_t len = 0;
    const char *p = names;
    put(r, "@ICR\n");
    len = (size_t)snprintf(ln, sizeof ln, "SUBR ");
    while (*p)
    {
        const char *e = strchr(p, ',');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        if (5 + n + 1 > SUBR_PART_MAX)
        {
            return 0;
        }
        if (len > 5 && len + n + 1 > SUBR_PART_MAX)
        {
            put(r, ln);
            put(r, "\n");
            len = (size_t)snprintf(ln, sizeof ln, "     ");
        }
        memcpy(ln + len, p, n);
        len += n;
        ln[len++] = e ? ',' : ';';
        ln[len] = 0;
        p = e ? e + 1 : p + n;
    }
    put(r, ln);
    put(r, "\n@CR;\n");
    r->chain = 0;
    r->alt_reg = 0;
    r->last_copy = 0;
    return 1;
}

static void refuse(R *r, const char *kind, const char *detail, const Line *l)
{
    if (r->refused)
    {
        return;
    }
    r->refused = 1;
    if (l)
    {
        snprintf(r->reason, sizeof r->reason, "%s: %s (MAC line \"%.*s\")", kind, detail,
                 (int)(l->len > 60 ? 60 : l->len), l->text);
    }
    else
    {
        snprintf(r->reason, sizeof r->reason, "%s: %s", kind, detail);
    }
}

/* ---------------------------------------------------------------- reading the MAC text */
static int split_lines(R *r, const char *mac, size_t len)
{
    size_t cap = 64, i = 0;
    r->lines = (Line *)malloc(cap * sizeof(Line));
    if (!r->lines)
    {
        return -1;
    }
    while (i < len)
    {
        size_t e = i, p;
        Line *l;
        while (e < len && mac[e] != '\n')
        {
            e++;
        }
        if (r->n == cap)
        {
            Line *nl;
            cap *= 2;
            nl = (Line *)realloc(r->lines, cap * sizeof(Line));
            if (!nl)
            {
                return -1;
            }
            r->lines = nl;
        }
        l = &r->lines[r->n++];
        memset(l, 0, sizeof *l);
        l->text = mac + i;
        l->len = e - i;
        l->indented = l->len > 0 && mac[i] == ' ';
        for (p = i; p < e;)
        {
            size_t s;
            while (p < e && mac[p] == ' ')
            {
                p++;
            }
            if (p >= e)
            {
                break;
            }
            s = p;
            while (p < e && mac[p] != ' ')
            {
                p++;
            }
            if (l->ntok < MAXTOK && p - s < TOKCAP)
            {
                memcpy(l->tok[l->ntok], mac + s, p - s);
                l->tok[l->ntok][p - s] = 0;
            }
            else
            {
                l->ntok = MAXTOK + 1; /* too many or too long: no rule reads it */
                break;
            }
            l->ntok++;
        }
        i = e < len ? e + 1 : e;
    }
    return 0;
}

static int is_line(const Line *l, const char *s)
{
    return l->len == strlen(s) && memcmp(l->text, s, l->len) == 0;
}

/* an NPL name as the compiler keeps it: letters and digits, five at most, at least one letter (a name may start with a
 * digit: the lexer reads digits followed by a letter as a name, npl.c "hasalpha"; units U02 9FLER, 5RTSI) */
static int is_name(const char *s)
{
    size_t n = strlen(s);
    int alpha = 0;
    if (n == 0 || n > 5)
    {
        return 0;
    }
    for (size_t i = 0; i < n; i++)
    {
        if (isupper((unsigned char)s[i]))
        {
            alpha = 1;
        }
        else if (!isdigit((unsigned char)s[i]))
        {
            return 0;
        }
    }
    return alpha;
}
/* A name as it stands in the MAC text, back to the NPL name: a name that is a word of MAC is written with a comma in front
 * (npl.h npl_is_mac_word; unit U02 ",IOF=*;0" from INTEGER IOF), any other name as it is. Returns 1 with the name in out. */
static int mac_name(const char *tok, char *out, size_t cap)
{
    const char *nm = tok[0] == ',' ? tok + 1 : tok;
    if (!is_name(nm) || (tok[0] == ',') != (npl_is_mac_word(nm) != 0) || strlen(nm) >= cap)
    {
        return 0;
    }
    snprintf(out, cap, "%s", nm);
    return 1;
}
static int is_octal(const char *s)
{
    if (!*s)
    {
        return 0;
    }
    for (; *s; s++)
    {
        if (*s < '0' || *s > '7')
        {
            return 0;
        }
    }
    return 1;
}
/* a compiler label ,0001 */
static int is_genlab(const char *s)
{
    return s[0] == ',' && is_octal(s + 1);
}
/* a compiler label line "              ,0001=*": the label, or NULL */
static const char *genlab_line(const Line *l, char *buf, size_t cap)
{
    size_t n;
    if (!l->indented || l->ntok != 1)
    {
        return NULL;
    }
    n = strlen(l->tok[0]);
    if (n < 4 || strcmp(l->tok[0] + n - 2, "=*") || n - 2 >= cap)
    {
        return NULL;
    }
    memcpy(buf, l->tok[0], n - 2);
    buf[n - 2] = 0;
    return is_genlab(buf) ? buf : NULL;
}
/* a 16-bit register of a COPY/RADD field "SA" / "DT": the register letter, or NULL */
/* the one-bit register of a BSET/BSKP field with no D register: SSK..SSM are 20..70 (our mac's permanent symbols) */
static char onebit_reg(const char *f)
{
    static const char *const F[] = {"20", "30", "40", "50", "60", "70"};
    for (int k = 0; k < 6; k++)
    {
        if (!strcmp(f, F[k]))
        {
            return "KZQOCM"[k];
        }
    }
    return 0;
}
static const char *reg16_field(const char *f, char want)
{
    static const char *const R16 = "AXTBLDP";
    if (f[0] != want || !f[1] || f[2] || !strchr(R16, f[1]))
    {
        return NULL;
    }
    return f + 1;
}
static int is_entry(const R *r, const char *nm)
{
    for (size_t i = 0; i < r->nentries; i++)
    {
        if (!strcmp(r->entries[i], nm))
        {
            return 1;
        }
    }
    return 0;
}
static int is_global(const R *r, const char *nm)
{
    for (int i = 0; i < r->nglobal; i++)
    {
        if (!strcmp(r->vars[i], nm))
        {
            return 1;
        }
    }
    return 0;
}
static int is_var(const R *r, const char *nm)
{
    for (int i = 0; i < r->nvars; i++)
    {
        if (!strcmp(r->vars[i], nm))
        {
            return r->vwords[i];
        }
    }
    return 0;
}
/* nm is one of the names of a list "N1,N2" */
static int name_in_list(const char *list, const char *nm)
{
    size_t n = strlen(nm);
    for (const char *p = list; *p;)
    {
        const char *e = strchr(p, ',');
        size_t k = e ? (size_t)(e - p) : strlen(p);
        if (k == n && !memcmp(p, nm, n))
        {
            return 1;
        }
        p += k + (e ? 1 : 0);
    }
    return 0;
}

/* ---------------------------------------------------------------- ctx.words: anonymous labels */
static int lab_index(const R *r, const char *nm)
{
    for (int k = 0; k < r->nlab; k++)
    {
        if (!strcmp(r->lab_name[k], nm))
        {
            return k;
        }
    }
    return -1;
}
/* the user label an anonymous label becomes: ,0012 -> L12 (the octal digits without leading zeros) */
static void user_label(const char *gl, char *out, size_t cap)
{
    unsigned long v = strtoul(gl + 1, NULL, 8);
    snprintf(out, cap, "L%lo", v);
}
/* Every anonymous label line and every token that names one (a jump, a literal "(,0003"). */
static int data_label(const R *r, size_t i, char *nm, size_t cap);
/* a label line "              NAME=*" with a name (not a compiler label): the name as the MAC text writes it, or NULL */
static const char *named_label_line(const Line *l, char *buf, size_t cap)
{
    size_t n;
    char nm[8];
    if (!l->indented || l->ntok != 1)
    {
        return NULL;
    }
    n = strlen(l->tok[0]);
    if (n < 3 || strcmp(l->tok[0] + n - 2, "=*") || n - 2 >= cap)
    {
        return NULL;
    }
    memcpy(buf, l->tok[0], n - 2);
    buf[n - 2] = 0;
    return !is_genlab(buf) && mac_name(buf, nm, sizeof nm) ? buf : NULL;
}
static void scan_labels(R *r)
{
    char lb[TOKCAP];
    /* ctx.words: the named label lines first (not data words), so that a jump to one ahead counts as a reference; an IF
     * may end at such a label (U43 GETBIT: IF X>>=c THEN .. FI and then GETBIT:, the FI label at the same word) */
    for (size_t i = 0; i < r->n; i++)
    {
        char dn[TOKCAP];
        const char *nl = named_label_line(&r->lines[i], lb, sizeof lb);
        if (nl && !data_label(r, i, dn, sizeof dn) && lab_index(r, nl) < 0 && r->nlab < MAXLAB)
        {
            snprintf(r->lab_name[r->nlab], TOKCAP, "%s", nl);
            r->lab_line[r->nlab] = i;
            r->nlab++;
        }
    }
    for (size_t i = 0; i < r->n; i++)
    {
        const Line *l = &r->lines[i];
        const char *gl = genlab_line(l, lb, sizeof lb);
        if (!gl && named_label_line(l, lb, sizeof lb))
        {
            continue; /* its own line names no reference */
        }
        if (gl)
        {
            int k = lab_index(r, gl);
            if (k < 0 && r->nlab < MAXLAB)
            {
                k = r->nlab++;
                snprintf(r->lab_name[k], TOKCAP, "%s", gl);
            }
            if (k >= 0)
            {
                r->lab_line[k] = i;
            }
            continue;
        }
        for (int t = 0; t < l->ntok && t < MAXTOK; t++)
        {
            const char *s = l->tok[t][0] == '(' ? l->tok[t] + 1 : l->tok[t];
            if (!is_genlab(s) && lab_index(r, s) >= 0)
            {
                r->lab_refs[lab_index(r, s)]++; /* a named label of scan's first pass */
            }
            else if (is_genlab(s))
            {
                int k = lab_index(r, s);
                if (k < 0 && r->nlab < MAXLAB)
                {
                    k = r->nlab++;
                    snprintf(r->lab_name[k], TOKCAP, "%s", s);
                    r->lab_line[k] = (size_t)-1;
                }
                if (k >= 0)
                {
                    r->lab_refs[k]++;
                }
            }
        }
    }
}
/* ctx.words: an anonymous label can end a structure started at line `from` only when one token names it (the jump of
 * that structure) and its line lies after `from` and not past the end of the part being read */
static int words_refs_in(const R *r, const char *lab, size_t from, size_t to);
static int words_refs_are_tests(R *r, const char *lab, size_t from, size_t to, int else_ok);
static int words_struct_label(R *r, const char *lab, size_t from)
{
    int k = lab_index(r, lab);
    if (k < 0 || r->lab_line[k] == (size_t)-1 || r->lab_line[k] <= from || r->lab_line[k] > r->limit)
    {
        return 0;
    }
    if (r->lab_refs[k] == 1)
    {
        return 1;
    }
    /* several IFs (and the tests of an AND) that end at the same word: one label, named by tests only, none after it
     * (our npl writes one label per IF, ,0001..,0005 at one address; the words have one; U43 TECHO ends five IFs at one
     * word). The innermost IF's FI leaves the label line to the IF around it (block_in). */
    /* The tests before `from` may only be those of the IFs open around this one that end at the same label; any other
     * would have been written as IF .. GO to a label this IF's FI then takes (U42 SNDRF: IF A><0 GO L11, then an IF
     * ending at ,0011, failed the proof) */
    {
        int open = 0;
        for (int s = 0; s < r->nstops && s < MAXLOOP; s++)
        {
            open |= !strcmp(r->stops[s], lab);
        }
        if (!open && words_refs_in(r, lab, from, r->lab_line[k]) != r->lab_refs[k])
        {
            return 0;
        }
    }
    return words_refs_in(r, lab, 0, r->lab_line[k]) == r->lab_refs[k] &&
           words_refs_are_tests(r, lab, 0, r->lab_line[k], 1);
}

/* ctx.words: the number of tokens on lines from..to (both included) that name the anonymous label lab, as
 * scan_labels counts them (a leading "(" of a literal left out) */
static int words_refs_in(const R *r, const char *lab, size_t from, size_t to)
{
    int c = 0;
    for (size_t i = from; i <= to && i < r->n; i++)
    {
        const Line *l = &r->lines[i];
        for (int t = 0; t < l->ntok && t < MAXTOK; t++)
        {
            const char *s = l->tok[t][0] == '(' ? l->tok[t] + 1 : l->tok[t];
            if (!strcmp(s, lab))
            {
                c++;
            }
        }
    }
    return c;
}

/* an octal number as the compiler prints it: NPL text, the full 16-bit octal word, never with a minus sign. Owner
 * ruling 2026-12-22: "do not use -value in the npl, use a 16 bit octal value instead where bit 16 is set to make it
 * negative, because it may not be signed". Our npl gives the same word for both forms (INTEGER L:=140067 and
 * INTEGER L:=-37711, T:=177777 and T:=-1: 006-S3FS round 39) */
static void number_text(char *dst, size_t cap, const char *oct)
{
    unsigned v = (unsigned)(strtoul(oct, NULL, 8) & 0xFFFFu);
    snprintf(dst, cap, "%o", v);
}

/* the 16-bit word of a signed number -200..177 (signed_octal), as NPL text: the full octal word, never a minus sign */
static void word_text(char *dst, size_t cap, int v)
{
    snprintf(dst, cap, "%o", (unsigned)v & 0xFFFFu);
}

/* a signed octal number as disk-reverse.py's decoder writes it ("5", "-5"): 1 with its value */
static int signed_octal(const char *s, int *v)
{
    int neg = s[0] == '-';
    if (!is_octal(s + neg) || strlen(s + neg) > 6)
    {
        return 0;
    }
    *v = (int)strtol(s + neg, NULL, 8);
    if (neg)
    {
        *v = -*v;
    }
    return 1;
}

/* an operand through B or X with no name, "-22,B", ",X", "5,X" (disk-reverse.py decode, the 8-bit displacement): 1 with
 * the base letter and the displacement */
static int rel_operand(const char *t, char *base, int *off)
{
    const char *c = strchr(t, ',');
    char num[TOKCAP];
    size_t n;
    if (!c || (c[1] != 'B' && c[1] != 'X') || c[2])
    {
        return 0;
    }
    n = (size_t)(c - t);
    if (n == 0)
    {
        *off = 0;
    }
    else
    {
        memcpy(num, t, n);
        num[n] = 0;
        if (!signed_octal(num, off) || *off < -128 || *off > 127)
        {
            return 0;
        }
    }
    *base = c[1];
    return 1;
}

/* the made DISP name of a displacement: D5, DM22 (M for minus); five characters at most (DM200) */
static void disp_name(int off, char *out, size_t cap)
{
    /* off is -200..177 (rel_operand): three octal digits at most */
    if (off < 0)
    {
        snprintf(out, cap, "DM%o", (unsigned)-off & 0777u);
    }
    else
    {
        snprintf(out, cap, "D%o", (unsigned)off & 0777u);
    }
}

/* the text of an NPL operator for an operation of the MEM_MN table */
static const char *op_text(char op)
{
    switch (op)
    {
    case 'L':
        return ":=";
    case 'S':
        return "=:";
    case '+':
        return "+";
    case '-':
        return "-";
    case '*':
        return "*";
    case '/':
        return "/";
    case '&':
        return "/\\";
    case '|':
        return "\\/";
    default:
        return NULL;
    }
}

/* ---------------------------------------------------------------- one line, one statement */
static int add_var(R *r, const char *nm, int words)
{
    if (!is_name(nm) || r->nvars >= MAXVARS || is_var(r, nm))
    {
        return 0;
    }
    r->vwords[r->nvars] = words;
    r->vfwd[r->nvars] = 0;
    r->vptr[r->nvars] = 0;
    r->vplain[r->nvars] = 0;
    r->vref[r->nvars] = 0;
    r->vplace[r->nvars] = 0;
    snprintf(r->vars[r->nvars++], sizeof r->vars[0], "%s", nm);
    return 1;
}

/* ctx.words: line i is the label of a data word - a label line ("              ,0002=*", "              NAME=*" or
 * "NAME=*") and then one octal number on a line of its own, both before the part's limit. Returns 1 with the NPL name
 * (an anonymous label as its user label, ,0002 -> L2). */
/* ctx.words: tok is a name an outside line NAME=octal defines (the lines before the SUBR, ctx.outside_lines) */
static int outside_name(const R *r, const char *tok)
{
    char nm[8];
    size_t tl = strlen(tok);
    if (!mac_name(tok, nm, sizeof nm))
    {
        return 0;
    }
    for (size_t k = 1; k <= r->ctx.outside_lines && k < r->n; k++)
    {
        const Line *o = &r->lines[k];
        if (o->ntok == 1 && !o->indented && !strncmp(o->tok[0], tok, tl) && o->tok[0][tl] == '=' &&
            is_octal(o->tok[0] + tl + 1))
        {
            return 1;
        }
    }
    return 0;
}

static int data_label(const R *r, size_t i, char *nm, size_t cap)
{
    const Line *l = &r->lines[i];
    char mnm[TOKCAP];
    size_t n;
    /* the word may be an outside name (real NPL-1896D, probes NA01 NA02 in the 006-S3FS folder, probes-round20:
     * *SPUSH=3752; INTEGER POINTER QQ:=SPUSH and INTEGER QQ:=SPUSH write the word SPUSH, 0 errors) */
    if (!r->ctx.words || i + 1 >= r->n || l->ntok != 1 || r->lines[i + 1].ntok != 1 || r->lines[i + 1].indented ||
        (!is_octal(r->lines[i + 1].tok[0]) && !outside_name(r, r->lines[i + 1].tok[0])))
    {
        return 0;
    }
    n = strlen(l->tok[0]);
    if (n < 3 || strcmp(l->tok[0] + n - 2, "=*") || n - 2 >= sizeof mnm)
    {
        return 0;
    }
    memcpy(mnm, l->tok[0], n - 2);
    mnm[n - 2] = 0;
    if (is_genlab(mnm))
    {
        /* a label a jump goes to is no data word: GO to an INTEGER is "ILL. OPERATION" in our npl (006-S3FS SEPOB
         * 056713 JMP to 171047); the label stays a label, the number a * line */
        static const char *const JUMPS[] = {"JMP", "JAZ", "JAF", "JAP", "JAN", "JXZ", "JXN", "JPC", "JNC", "JPL", NULL};
        for (size_t q = 0; q < r->n; q++)
        {
            const Line *jl = &r->lines[q];
            if (jl->ntok == 2 && !jl->indented && !strcmp(jl->tok[1], mnm))
            {
                for (int j = 0; JUMPS[j]; j++)
                {
                    if (!strcmp(jl->tok[0], JUMPS[j]))
                    {
                        return 0;
                    }
                }
            }
        }
        user_label(mnm, nm, cap);
        return 1;
    }
    return mac_name(mnm, nm, cap);
}

/* the index of variable nm, or -1 */
static int var_index(const R *r, const char *nm)
{
    for (int k = 0; k < r->nvars; k++)
    {
        if (!strcmp(r->vars[k], nm))
        {
            return k;
        }
    }
    return -1;
}

/* ctx.words, at the start of a SUBR: every data word with a label in lines i..f-1 is a local INTEGER declared NAME=? in
 * the SUBR's head, so that a word before its place can use it by name (measured with our npl: "INTEGER VV=?,L1=?",
 * "A:=L1; A=:VV", "INTEGER L1:=5", "INTEGER VV:=0" give the same words as "*LDA L1", "*STA VV", "*5",
 * "INTEGER VV:=0"; the =? form adds no word). The sources write it so: U02 "INTEGER 9FLRMSG=?,9FLRSIZE=?". */
/* the variable a MAC operand names (NAME, or an anonymous label ,0046 as L46): its index, or -1 */
static int tok_var(const R *r, const char *tok)
{
    char nm[8], ul[TOKCAP];
    if (is_genlab(tok))
    {
        user_label(tok, ul, sizeof ul);
        return strlen(ul) < sizeof nm ? var_index(r, ul) : -1;
    }
    return mac_name(tok, nm, sizeof nm) ? var_index(r, nm) : -1;
}
/* the words of the register of mnemonic mn in the MEM_MN table: 1, 2 (AD) or 3 (TAD); 0 when mn is not in it, -1 when
 * its rows have two widths (FAD, FSB, FMU, FDV: AD and TAD) */
static int mem_width(const char *mn)
{
    int w = 0;
    for (size_t m = 0; m < npl_mem_form_count() && w >= 0; m++)
    {
        npl_mem_form fm;
        npl_mem_form_at(m, &fm);
        if (!strcmp(fm.mn, mn) && op_text(fm.op))
        {
            int rw = npl_reg_words(fm.reg);
            w = (w == 0 || w == rw) ? rw : -1;
        }
    }
    return w;
}
/* ctx.words, forward_data: how lines i..f-1 name each data word local of index first.. (vref). A plain operand (STA L2,
 * LDA I L3) on a line before the word's place needs the head line NAME=? (A:=L2 before INTEGER L2 is ILL. OPERATION,
 * RL03); a quoted one (LDA (L2, A:="L2") does not. Measured with our npl 2026-12-22: "QA: A:="L2"; EXIT;
 * INTEGER L2:=7" with and without "INTEGER L2=?" in the head gives LDA (L2 both times, 0 errors. The real source writes
 * it so: NDInsight SINTRAN/NPL-SOURCE/NPL/5P-P2-MON60.NPL line 428 A:="INZPRT", its declaration INTEGER INZPRT:=INZRTP
 * at line 659 and no INZPRT=? in the file; and =? where a plain use comes first: line 614 INTEGER POINTER INZ5LREG=?,
 * line 617 A:=L=:"INZ5LREG", line 680 GO INZ5LREG, the place at line 657. */
static void forward_refs(R *r, size_t i, size_t f, int first)
{
    for (int v = first; v < r->nvars; v++)
    {
        r->vref[v] = 0;
    }
    for (size_t q = i; q < f; q++)
    {
        const Line *l = &r->lines[q];
        if (l->ntok > MAXTOK)
        {
            continue;
        }
        for (int t = 0; t < l->ntok; t++)
        {
            const char *tok = l->tok[t];
            int quoted = tok[0] == '(';
            int v = tok_var(r, quoted ? tok + 1 : tok);
            if (v < first || !r->vfwd[v] || q == r->vplace[v])
            {
                continue;
            }
            if (q < r->vplace[v] && !quoted)
            {
                r->vref[v] = 2;
            }
            else if (r->vref[v] < 2)
            {
                r->vref[v] = 1;
            }
        }
    }
}
static void forward_data(R *r, size_t i, size_t f)
{
    char s[72], nm[TOKCAP];
    int first = r->nvars;
    for (size_t k = i; k < f && !r->oom; k++)
    {
        int v;
        if (!data_label(r, k, nm, sizeof nm) || is_var(r, nm) || !add_var(r, nm, 1))
        {
            continue;
        }
        v = var_index(r, nm);
        r->vfwd[v] = 1;
        r->vptr[v] = 0;
        r->vplain[v] = 0;
        r->vplace[v] = k;
    }
    /* a local that a jump or call goes through (JMP I L46, JPL I L46) is an INTEGER POINTER (U43 fault e). Our npl:
     * with INTEGER POINTER L46, GO L46 is JMP I L46, CALL L46 JPL I L46, A:=L46 LDA I L46, A:="L46" LDA L46,
     * A=:"L46" STA L46, 0=:"L46" STZ L46, and INTEGER POINTER L46=? / INTEGER POINTER L46:=5 the head and the place */
    /* Any instruction through I on such a local makes it a pointer, of the width of the register it reads or writes.
     * Real NPL-1896D, probes RB01, RC01, RC03 (0 errors): with INTEGER POINTER QQ, A:=QQ LDA I QQ, A=:QQ STA I QQ,
     * T:=QQ LDT I QQ, X=:QQ STX I QQ, A+QQ ADD I QQ, MIN QQ MIN I QQ, 0=:QQ STZ I QQ, CALL QQ JPL I QQ, GO QQ
     * JMP I QQ; with DOUBLE POINTER PP, AD=:PP STD I PP, AD:=PP LDD I PP; with TRIPLE POINTER TP, TAD:=TP LDF I TP,
     * TAD=:TP STF I TP; DOUBLE POINTER PP:=147417 and TRIPLE POINTER TP:=3752 are one word each. Uses of two widths,
     * a mnemonic of two widths (FAD), or a plain use of a DOUBLE or TRIPLE POINTER (not measured): no pointer. */
    for (size_t k = i; k < f; k++)
    {
        const Line *l = &r->lines[k];
        int v, w = 0;
        if (l->indented || (v = tok_var(r, l->ntok == 3 ? l->tok[2] : l->ntok == 2 ? l->tok[1] : "")) < first ||
            !r->vfwd[v] || r->vptr[v] < 0)
        {
            continue;
        }
        if (l->ntok == 2)
        {
            if (r->vptr[v] > 1)
            {
                r->vptr[v] = -1;
            }
            r->vplain[v] = 1;
            continue;
        }
        if (l->ntok != 3 || strcmp(l->tok[1], "I"))
        {
            continue;
        }
        w = (!strcmp(l->tok[0], "JMP") || !strcmp(l->tok[0], "JPL") || !strcmp(l->tok[0], "STZ") ||
             !strcmp(l->tok[0], "MIN"))
                ? 1
                : mem_width(l->tok[0]);
        if (w <= 0 || (r->vptr[v] && r->vptr[v] != w) || (w > 1 && r->vplain[v]))
        {
            r->vptr[v] = -1;
            continue;
        }
        r->vptr[v] = (signed char)w;
    }
    for (int v = first; v < r->nvars; v++)
    {
        if (r->vptr[v] < 0)
        {
            r->vptr[v] = 0;
        }
    }
    forward_refs(r, i, f, first);
    for (int ptr = 0; ptr < 4; ptr++)
    {
        static const char *const HEAD[] = {"INTEGER ", "INTEGER POINTER ", "DOUBLE POINTER ", "TRIPLE POINTER "};
        size_t len = 0;
        for (int v = first; v < r->nvars && !r->oom; v++)
        {
            /* the head names only a word that a line before its place names plain (forward_refs) */
            if (!r->vfwd[v] || r->vptr[v] != ptr || r->vref[v] != 2)
            {
                continue;
            }
            /* one INTEGER line holds names up to 60 characters (a longer line is TOO LONG INPUT LINE in our npl) */
            if (len && len + strlen(r->vars[v]) + 3 > 60)
            {
                stmt(r, s);
                len = 0;
            }
            len += (size_t)snprintf(s + len, sizeof s - len, "%s%s=?", len ? "," : HEAD[ptr], r->vars[v]);
        }
        if (len)
        {
            stmt(r, s);
        }
    }
}

/* a row of the MEM_MN table for mnemonic mn on a one-word operand: 1 with the register and the NPL operator */
static int mem_form_1(const char *mn, const char **reg, const char **op)
{
    for (size_t k = 0; k < npl_mem_form_count(); k++)
    {
        npl_mem_form f;
        npl_mem_form_at(k, &f);
        if (!strcmp(f.mn, mn) && npl_reg_words(f.reg) == 1 && op_text(f.op))
        {
            *reg = f.reg;
            *op = op_text(f.op);
            return 1;
        }
    }
    return 0;
}
/* the instruction of a statement on a one-word operand that a made DISP name can stand in: MEM_MN, STZ (0=:V), MIN */
static int rel_mnemonic(const char *mn)
{
    const char *reg, *op;
    return !strcmp(mn, "STZ") || !strcmp(mn, "MIN") || mem_form_1(mn, &reg, &op);
}
/* the made DISP name of displacement off for a variable of w words, or -1 */
static int disp_index_w(const R *r, int off, int w)
{
    for (int k = 0; k < r->ndisp; k++)
    {
        if (r->disp_off[k] == off && r->disp_w[k] == w)
        {
            return k;
        }
    }
    return -1;
}
static int disp_index(const R *r, int off)
{
    return disp_index_w(r, off, 1);
}
/* the NPL text of an instruction through an INTEGER POINTER DISP field, "%s" the name (probe SC01), or NULL */
static const char *disp_ptr_mn(const char *mn)
{
    static const char *const MN[][2] = {
        {"LDA", "A:=%s"}, {"STA", "A=:%s"}, {"LDX", "X:=%s"}, {"MIN", "MIN %s"}, {"JPL", "CALL %s"},
        /* real NPL-1896D, probes RH01, RH02: T:=IP LDT I,B; A-IP SUB I,B; A+IP ADD I,B; 0=:IP STZ I,B; T=:IP STT I,B;
         * A/\IP AND I,B */
        {"LDT", "T:=%s"}, {"SUB", "A-%s"}, {"ADD", "A+%s"}, {"STZ", "0=:%s"}, {"STT", "T=:%s"}, {"AND", "A/\\%s"},
        /* real NPL-1896D, probe SN15 (006-S3FS probes-round19): GO IP is JMP I,B IP */
        {"JMP", "GO %s"}};
    for (size_t k = 0; k < sizeof MN / sizeof MN[0]; k++)
    {
        if (!strcmp(mn, MN[k][0]))
        {
            return MN[k][1];
        }
    }
    return NULL;
}
/* a two- or three-word register through a DISP POINTER (I,B) or a DISP ARRAY (,X ,B): the made name's width code
 * (6 DOUBLE POINTER, 7 TRIPLE POINTER, 8 DOUBLE ARRAY, 9 TRIPLE ARRAY) and its NPL text with "%s" the name, or 0.
 * Real NPL-1896D, probes SN10, SN12, SN32, SN33 (006-S3FS probes-round19): DISP 11; DOUBLE POINTER DP; PSID, AD:=DP is
 * LDD I,B and AD=:DP STD I,B; a DISP TRIPLE POINTER, TAD:=FP is LDF I,B; DISP 12; DOUBLE ARRAY DR(3); PSID, AD:=DR(X) is
 * LDD ,X ,B; TAD:=FR(X) of a TRIPLE ARRAY LDF ,X ,B. STF through either and STD through ,X ,B are not measured. */
static int disp_wide_mn(const char *mn, int arr, const char **txt)
{
    static const struct
    {
        const char *mn;
        int arr, w;
        const char *txt;
    } MN[] = {{"LDD", 0, 6, "AD:=%s"},    {"STD", 0, 6, "AD=:%s"},     {"LDF", 0, 7, "TAD:=%s"},
              {"LDD", 1, 8, "AD:=%s(X)"}, {"LDF", 1, 9, "TAD:=%s(X)"}};
    for (size_t k = 0; k < sizeof MN / sizeof MN[0]; k++)
    {
        if (MN[k].arr == arr && !strcmp(mn, MN[k].mn))
        {
            *txt = MN[k].txt;
            return MN[k].w;
        }
    }
    return 0;
}
/* ctx.words, at the start of a SUBR: every displacement of an operand through B or X with no name gets a made DISP name,
 * declared in the head (our npl: "DISP 177756; INTEGER DM22; PSID" adds no word; A:=DM22 is LDA ,B DM22 and T:=X.D5 is
 * LDT ,X D5, the words of LDA -22,B and LDT 5,X) */
static void disp_scan(R *r, size_t i, size_t f)
{
    char s[64];
    r->ndisp = 0;
    for (size_t k = i; k < f && !r->oom; k++)
    {
        static const char *const TYPE[] = {"", "INTEGER", "DOUBLE", "TRIPLE"};
        static const char *const PREFIX[] = {"", "", "D", "T"};
        const Line *l = &r->lines[k];
        char base, nm[8];
        int off, w;
        /* a two- or three-word register (LDD, STD, LDF, STF ...): a DOUBLE or TRIPLE name, its own name also when an
         * INTEGER name has the same displacement. Real NPL-1896D, probes RB03, RC02 (0 errors): "DISP 6; DOUBLE DD6;
         * PSID", AD:=DD6 is LDD ,B DD6, AD=:X.DD6 STD ,X DD6; TAD:=TT4 LDF ,B TT4; DISP 6 with INTEGER I6 and DOUBLE D6
         * in one SUBR. D with a DOUBLE is ILL. OPERATION (RA03): the register is AD. */
        /* through I and B: an INTEGER POINTER DISP name Q<off> (kept as width 4; real NPL-1896D, probe SC01: DISP 1;
         * INTEGER POINTER IP; PSID, A:=IP is LDA I,B IP; STA, LDX, MIN, JPL likewise; X.IP is ILL. OPERATION) */
        if (!l->indented && l->ntok == 3 && !strcmp(l->tok[1], "I") && disp_ptr_mn(l->tok[0]) &&
            rel_operand(l->tok[2], &base, &off) && base == 'B' && disp_index_w(r, off, 4) < 0 && r->ndisp < MAXDISP)
        {
            r->disp_off[r->ndisp] = off;
            r->disp_w[r->ndisp] = 4;
            disp_name(off, nm, sizeof nm);
            snprintf(r->disp_nm[r->ndisp], sizeof r->disp_nm[0], "Q%s", nm + 1);
            snprintf(s, sizeof s, "DISP %o; INTEGER POINTER %s; PSID", (unsigned)off & 0xFFFFu,
                     r->disp_nm[r->ndisp]);
            r->ndisp++;
            stmt(r, s);
            continue;
        }
        /* through I and B, or through B and X, a two- or three-word register: a DOUBLE / TRIPLE POINTER name QD<off> /
         * QT<off>, or a DOUBLE / TRIPLE ARRAY name ED<off> / ET<off> (disp_wide_mn) */
        {
            const char *wt;
            int arr = l->ntok == 4 && !strcmp(l->tok[1], ",B") && !strcmp(l->tok[2], ",X");
            int ww = (!l->indented && ((l->ntok == 3 && !strcmp(l->tok[1], "I")) || arr))
                         ? disp_wide_mn(l->tok[0], arr, &wt)
                         : 0;
            if (ww && (arr ? (signed_octal(l->tok[3], &off) && off >= -128 && off <= 127)
                           : (rel_operand(l->tok[2], &base, &off) && base == 'B')))
            {
                static const char *const WIDE[] = {"DOUBLE POINTER QD", "TRIPLE POINTER QT", "DOUBLE ARRAY ED",
                                                   "TRIPLE ARRAY ET"};
                if (disp_index_w(r, off, ww) < 0 && r->ndisp < MAXDISP)
                {
                    r->disp_off[r->ndisp] = off;
                    r->disp_w[r->ndisp] = ww;
                    disp_name(off, nm, sizeof nm);
                    snprintf(r->disp_nm[r->ndisp], sizeof r->disp_nm[0], "%c%c%.5s", ww < 8 ? 'Q' : 'E',
                             (ww & 1) ? 'T' : 'D', nm + 1);
                    snprintf(s, sizeof s, "DISP %o; %s%s%s; PSID", (unsigned)off & 0xFFFFu, WIDE[ww - 6], nm + 1,
                             ww < 8 ? "" : "(3)");
                    r->ndisp++;
                    stmt(r, s);
                }
                continue;
            }
        }
        /* through B and X (no I), a one-word register: an INTEGER ARRAY DISP name E<off> indexed by X (kept as width 5;
         * real NPL-1896D, probe SD01: DISP 5; INTEGER ARRAY DA(3); PSID, A:=DA(X) is LDA ,X ,B ,DA; STA, MIN, ADD,
         * LDT likewise. The same through I has no NPL form: DP(X) and IP(X) of a DISP POINTER are ILL. STATEMENT,
         * probes SD02, SD03) */
        if (!l->indented && l->ntok == 4 && !strcmp(l->tok[1], ",B") && !strcmp(l->tok[2], ",X") &&
            rel_mnemonic(l->tok[0]) && signed_octal(l->tok[3], &off) && off >= -128 && off <= 127)
        {
            if (disp_index_w(r, off, 5) < 0 && r->ndisp < MAXDISP)
            {
                r->disp_off[r->ndisp] = off;
                r->disp_w[r->ndisp] = 5;
                disp_name(off, nm, sizeof nm);
                snprintf(r->disp_nm[r->ndisp], sizeof r->disp_nm[0], "E%s", nm + 1);
                snprintf(s, sizeof s, "DISP %o; INTEGER ARRAY %s(3); PSID", (unsigned)off & 0xFFFFu,
                         r->disp_nm[r->ndisp]);
                r->ndisp++;
                stmt(r, s);
            }
            continue;
        }
        w = rel_mnemonic(l->tok[0]) ? 1 : mem_width(l->tok[0]);
        if (l->indented || l->ntok != 2 || w < 1 || !rel_operand(l->tok[1], &base, &off) ||
            disp_index_w(r, off, w) >= 0 || r->ndisp >= MAXDISP)
        {
            continue;
        }
        r->disp_off[r->ndisp] = off;
        r->disp_w[r->ndisp] = w;
        disp_name(off, nm, sizeof nm);
        snprintf(r->disp_nm[r->ndisp], sizeof r->disp_nm[0], "%s%s", PREFIX[w], nm);
        snprintf(s, sizeof s, "DISP %o; %s %s; PSID", (unsigned)off & 0xFFFFu, TYPE[w], r->disp_nm[r->ndisp]);
        r->ndisp++;
        stmt(r, s);
    }
}

/* The declarations of a local variable (measured: T01, D01, D03, D04, D05, D06, D15, D16). Returns the MAC lines read. */
static int declaration(R *r, size_t i)
{
    static const struct
    {
        const char *tail; /* what follows NAME */
        int words;
        const char *npl;
    } DECL[] = {
        {"=*;0", 1, "INTEGER"},    /* D01, T01 */
        {"=*;0;0", 2, "DOUBLE"},   /* D05 */
        {"=*;0;0;0", 3, "TRIPLE"}, /* D06 (REAL writes the same line, D07: TRIPLE is chosen) */
    };
    const Line *l = &r->lines[i];
    char s[96], mnm[TOKCAP], nm[8], vn[8], num[16];
    const char *eq;
    size_t n;
    int fv;
    /* ctx.words: the place of a data word declared NAME=? in the head (forward_data): INTEGER NAME:=n */
    if (data_label(r, i, nm, sizeof nm) && (fv = var_index(r, nm)) >= 0 && r->vfwd[fv])
    {
        static const char *const PLACE[] = {"INTEGER ", "INTEGER POINTER ", "DOUBLE POINTER ", "TRIPLE POINTER "};
        /* a run of such words that no line names (vref 0), each a number: one INTEGER ARRAY at its place, named by
         * its first word, at most 12 values a line (a line of 128 characters or more is TOO LONG INPUT LINE). Measured
         * with our npl 2026-12-22: INTEGER ARRAY L4:=(54070,50070,140067) after the code of a SUBR gives the words of
         * INTEGER L4:=54070, INTEGER L5:=50070, INTEGER L6:=140067, 0 errors. The real source writes a run of data
         * words so: 5P-P2-MON60.NPL line 357 INTEGER ARRAY PM104:=(5TM,5TMUNIT), line 1851 INTEGER ARRAY PIP:=(IP1). */
        if (r->vref[fv] == 0 && r->vptr[fv] == 0 && is_octal(r->lines[i + 1].tok[0]))
        {
            char as[128];
            size_t len, k = i;
            int nw = 0, av;
            len = (size_t)snprintf(as, sizeof as, "INTEGER ARRAY %s:=(", nm);
            while (nw < 12 && k + 1 < r->limit && data_label(r, k, vn, sizeof vn) && (av = var_index(r, vn)) >= 0 &&
                   r->vfwd[av] && r->vref[av] == 0 && r->vptr[av] == 0 && is_octal(r->lines[k + 1].tok[0]))
            {
                number_text(num, sizeof num, r->lines[k + 1].tok[0]);
                len += (size_t)snprintf(as + len, sizeof as - len, "%s%s", nw ? "," : "", num);
                nw++;
                k += 2;
            }
            if (nw > 1)
            {
                for (size_t q = i; q < k; q += 2)
                {
                    data_label(r, q, vn, sizeof vn);
                    r->vfwd[var_index(r, vn)] = 0;
                }
                snprintf(as + len, sizeof as - len, ")");
                stmt(r, as);
                return (int)(k - i);
            }
        }
        r->vfwd[fv] = 0;
        if (is_octal(r->lines[i + 1].tok[0]))
        {
            number_text(num, sizeof num, r->lines[i + 1].tok[0]);
        }
        else
        {
            snprintf(num, sizeof num, "%.7s", r->lines[i + 1].tok[0]);
        }
        snprintf(s, sizeof s, "%s%s:=%s", PLACE[r->vptr[fv] > 0 && r->vptr[fv] < 4 ? r->vptr[fv] : 0], nm, num);
        stmt(r, s);
        return 2;
    }
    if (l->indented || l->ntok != 1 || !(eq = strchr(l->tok[0], '=')) ||
        (size_t)(eq - l->tok[0]) >= sizeof mnm)
    {
        return 0;
    }
    n = (size_t)(eq - l->tok[0]);
    memcpy(mnm, l->tok[0], n);
    mnm[n] = 0;
    if (!mac_name(mnm, nm, sizeof nm))
    {
        return 0;
    }
    for (size_t k = 0; k < sizeof DECL / sizeof DECL[0]; k++)
    {
        if (!strcmp(eq, DECL[k].tail))
        {
            if (!add_var(r, nm, DECL[k].words))
            {
                return 0;
            }
            snprintf(s, sizeof s, "%s %s", DECL[k].npl, nm);
            stmt(r, s);
            return 1;
        }
    }
    /* NAME=* and a number on the next line: INTEGER NAME:=n (D03, D15, D16 - the number in octal, 16 bits) */
    if (!strcmp(eq, "=*") && i + 1 < r->n && r->lines[i + 1].ntok == 1 &&
        !r->lines[i + 1].indented && is_octal(r->lines[i + 1].tok[0]) && add_var(r, nm, 1))
    {
        number_text(num, sizeof num, r->lines[i + 1].tok[0]);
        snprintf(s, sizeof s, "INTEGER %s:=%s", nm, num);
        stmt(r, s);
        return 2;
    }
    /* W=V, V a variable of the SUBR: INTEGER W=V, the same word under a second name (D04) */
    if (mac_name(eq + 1, vn, sizeof vn) && is_var(r, vn) == 1 && add_var(r, nm, 1))
    {
        snprintf(s, sizeof s, "INTEGER %s=%s", nm, vn);
        stmt(r, s);
        return 1;
    }
    return 0;
}

/* Returns the number of MAC lines written as one NPL statement, 0 when no rule reads line i. */
static int one_line(R *r, size_t i)
{
    const Line *l = &r->lines[i];
    char s[96], num[16], opn[8] = "";
    const char *a, *b;
    int nd, opw = 0, sv = 0;
    if (l->ntok > MAXTOK || l->ntok == 0)
    {
        return 0;
    }
    if ((nd = declaration(r, i)) > 0)
    {
        return nd;
    }
    /* "              L1=*" : the label L1 (the label line of print_label; GO L1 is JMP L1) */
    if (l->indented && l->ntok == 1)
    {
        size_t n = strlen(l->tok[0]);
        if (n > 2 && !strcmp(l->tok[0] + n - 2, "=*") && n - 2 < TOKCAP)
        {
            char mnm[TOKCAP], nm[8];
            memcpy(mnm, l->tok[0], n - 2);
            mnm[n - 2] = 0;
            if (mac_name(mnm, nm, sizeof nm) && !is_var(r, nm))
            {
                snprintf(s, sizeof s, "%s:", nm);
                stmt(r, s);
                return 1;
            }
        }
        return 0;
    }
    if (l->indented)
    {
        return 0;
    }
    if (l->ntok == 1 && !strcmp(l->tok[0], "EXIT"))
    {
        stmt(r, "EXIT");
        return 1;
    }
    /* ctx.words: RAND and RORA with no fields are 0/\0 and 0\/0 (expr.inc:1090-1097, zero_primary with the operand
     * token 0; measured with our npl: "CALL X; 0/\0" is JPL I (X, RAND; "0\/0" is RORA). The sources write 0/\0 after a
     * CALL to clear A (J06 BDTOU "CALL SNDBUF; 0/\0") */
    if (r->ctx.words && l->ntok == 1 && (!strcmp(l->tok[0], "RAND") || !strcmp(l->tok[0], "RORA")))
    {
        stmt(r, l->tok[0][1] == 'A' ? "0/\\0" : "0\\/0");
        return 1;
    }
    /* ctx.words: BSET ONE/ZRO with no D field and the field 20..70 is a one-bit register set to 1 or 0 (CONST_LOAD
     * expr.inc: K:=1 is BSET ONE SSK, K:="0" is BSET ZRO SSK; SSK..SSM are 20, 30, .. 70: K Z Q O C M). The 0 is
     * written quoted: the real NPL-1896D refuses K:=0 with ILL. OPERATION -K- and writes no word (probes FK01..FK27,
     * 025-S3IRPIT 2026-12-25). "0 BZERO 2" gives the same word; the sources write K:="0" (J06 T1XEXI) */
    /* ctx.words: BSET ZRO 0 (the words' decoder writes BSET alone) and BSET ONE 0, no D field: bit 0 of the zero
     * register is 0 BZERO "0" / 0 BONE "0" (real NPL-1896D, probe BS01 of the 006-S3FS round 13; the unquoted
     * 0 BZERO 0 is ILL. OPERATION there; 0 BONE 1 is BSET ONE 10). The sources write 0 BZERO "0" (MP-P2-DISK-START) */
    if (r->ctx.words && ((l->ntok == 1 && !strcmp(l->tok[0], "BSET")) ||
                         (l->ntok == 3 && !strcmp(l->tok[0], "BSET") && !strcmp(l->tok[1], "ONE") &&
                          !strcmp(l->tok[2], "0"))))
    {
        stmt(r, l->ntok == 1 ? "0 BZERO \"0\"" : "0 BONE \"0\"");
        return 1;
    }
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[0], "BSET") &&
        (!strcmp(l->tok[1], "ONE") || !strcmp(l->tok[1], "ZRO")) && onebit_reg(l->tok[2]))
    {
        snprintf(s, sizeof s, "%c:=%s", onebit_reg(l->tok[2]), l->tok[1][0] == 'O' ? "1" : "\"0\"");
        stmt(r, s);
        return 1;
    }
    /* ctx.words: RADD Sr DP and the JMP words after it are r GOSW L1,L2,.. (expr.inc:888, stmt.inc:1753-1874: RADD
     * <S r> DP, then one JMP <label> per label; measured with our npl: T GOSW L1,L2,L3 is RADD ST DP, JMP L1, JMP L2,
     * JMP L3; J08 HOSTI "GOSW MOSI4, MOSI3, MOSI2, MOSI1"). The words do not say where the list ends: every JMP to a
     * label right after the RADD is taken; a GO after a GOSW gives the same words. */
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[0], "RADD") && !strcmp(l->tok[2], "DP") &&
        (a = reg16_field(l->tok[1], 'S')) != NULL && strcmp(a, "P"))
    {
        char gs[400];
        size_t j = i + 1, used;
        used = (size_t)snprintf(gs, sizeof gs, "%s GOSW ", a);
        while (j < r->n && r->lines[j].ntok == 2 && !r->lines[j].indented && !strcmp(r->lines[j].tok[0], "JMP"))
        {
            char ln[TOKCAP];
            const char *t = r->lines[j].tok[1];
            if (is_genlab(t))
            {
                user_label(t, ln, sizeof ln);
            }
            else if (!(mac_name(t, ln, sizeof ln) && !is_var(r, ln) &&
                       !(r->ctx.subr_names && name_in_list(r->ctx.subr_names, ln))))
            {
                break;
            }
            if (used + strlen(ln) + 2 >= sizeof gs)
            {
                break;
            }
            used += (size_t)snprintf(gs + used, sizeof gs - used, "%s%s", j > i + 1 ? "," : "", ln);
            j++;
        }
        if (j > i + 1)
        {
            stmt(r, gs);
            return (int)(j - i);
        }
    }
    if (l->ntok == 2 && mac_name(l->tok[1], opn, sizeof opn))
    {
        opw = is_var(r, opn);
    }
    else if (r->ctx.words && l->ntok == 2 && is_genlab(l->tok[1]))
    {
        /* an anonymous label that is a data word declared by forward_data: the variable by its user label */
        char ul[TOKCAP];
        user_label(l->tok[1], ul, sizeof ul);
        const size_t uln = strlen(ul);
        if (uln < sizeof opn && is_var(r, ul))
        {
            /* uln < sizeof opn is checked above; a copy of that length (not snprintf of the whole
             * TOKCAP buffer) so GCC's format-truncation check sees it cannot be cut */
            memcpy(opn, ul, uln + 1);
            opw = is_var(r, opn);
        }
    }
    /* ctx.words: an INTEGER POINTER local (forward_data): through I it is the pointer's target, plain it is "NAME" */
    if (r->ctx.words && (l->ntok == 3 || l->ntok == 2))
    {
        const char *pt = l->ntok == 3 ? l->tok[2] : l->tok[1];
        int pv = (l->ntok == 2 || !strcmp(l->tok[1], "I")) ? tok_var(r, pt) : -1;
        const char *reg, *op;
        if (pv >= 0 && r->vptr[pv] > 0)
        {
            const char *nm = r->vars[pv];
            int pw = r->vptr[pv];
            reg = NULL;
            if (l->ntok == 3)
            {
                /* the MEM_MN row of the pointer's width (forward_data: probes RB01, RC01, RC03) */
                for (size_t m = 0; m < npl_mem_form_count() && !reg; m++)
                {
                    npl_mem_form fm;
                    npl_mem_form_at(m, &fm);
                    if (!strcmp(fm.mn, l->tok[0]) && npl_reg_words(fm.reg) == pw && op_text(fm.op))
                    {
                        reg = fm.reg;
                        op = op_text(fm.op);
                    }
                }
            }
            if (l->ntok == 3 && pw == 1 && !strcmp(l->tok[0], "JMP"))
            {
                snprintf(s, sizeof s, "GO %s", nm);
            }
            else if (l->ntok == 3 && pw == 1 && !strcmp(l->tok[0], "JPL"))
            {
                snprintf(s, sizeof s, "CALL %s", nm);
            }
            else if (l->ntok == 3 && pw == 1 && (!strcmp(l->tok[0], "STZ") || !strcmp(l->tok[0], "MIN")))
            {
                snprintf(s, sizeof s, l->tok[0][0] == 'S' ? "0=:%s" : "MIN %s", nm);
            }
            else if (l->ntok == 3 && reg)
            {
                snprintf(s, sizeof s, "%s%s%s", reg, op, nm);
            }
            else if (l->ntok == 2 && !strcmp(l->tok[0], "STZ"))
            {
                snprintf(s, sizeof s, "0=:\"%s\"", nm);
            }
            else if (l->ntok == 2 && mem_form_1(l->tok[0], &reg, &op))
            {
                snprintf(s, sizeof s, "%s%s\"%s\"", reg, op, nm);
            }
            else
            {
                return 0;
            }
            stmt(r, s);
            return 1;
        }
    }
    /* ctx.words: a jump to an anonymous label that ends no structure is GO to its user label */
    if (r->ctx.words && l->ntok == 2 && !strcmp(l->tok[0], "JMP") && is_genlab(l->tok[1]))
    {
        user_label(l->tok[1], opn, sizeof opn);
        snprintf(s, sizeof s, "GO %s", opn);
        stmt(r, s);
        return 1;
    }
    /* ctx.words: a jump to a name of this SUBR stays a * line: GO to an entry is a far jump, JMP I (NAME (stmt.inc
     * "U06 JMP I (CVCAL"), where the words have a P-relative JMP (measured: disk routine 000000 "JMP 0") */
    if (r->ctx.words && l->ntok == 2 && !strcmp(l->tok[0], "JMP") && opn[0] && r->ctx.subr_names &&
        name_in_list(r->ctx.subr_names, opn))
    {
        return 0;
    }
    if (l->ntok == 2 && !strcmp(l->tok[0], "JMP") && opn[0] && !opw)
    {
        snprintf(s, sizeof s, "GO %s", opn);
        stmt(r, s);
        return 1;
    }
    /* a memory instruction on a local INTEGER, the plain operand form (the last row of OPND_FORM): MEM_MN backwards,
     * the register chosen by REG_WIDTH from the width of the variable (FAD V is AD+V for a DOUBLE, TAD+V for a TRIPLE) */
    /* round 20, words only: CALL FAR / GO FAR to a label of this SUBR. Our npl writes JPL I (,BB and JMP I (,BB for
     * "BB: ..." and "CALL FAR BB; GO FAR BB" (measured); U41 SPLRE "CALL FAR STPOTTABLE", "GO FAR ESPLRE" */
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[1], "I") && l->tok[2][0] == '(' && is_genlab(l->tok[2] + 1) &&
        (!strcmp(l->tok[0], "JPL") || !strcmp(l->tok[0], "JMP")))
    {
        user_label(l->tok[2] + 1, opn, sizeof opn);
        snprintf(s, sizeof s, "%s FAR %s", l->tok[0][1] == 'P' ? "CALL" : "GO", opn);
        stmt(r, s);
        return 1;
    }
    /* NAME through a literal, "I (NAME": CALL is JPL I (NAME, a far GO or a GO to an entry JMP I (NAME (stmt.inc, the
     * image of CALL/GO); a global variable used inside a SUBR is MN I (NAME (the MEM_MN mnemonic; unit U02 LDA I (A5PIT) */
    if (l->ntok == 3 && !strcmp(l->tok[1], "I") && l->tok[2][0] == '(' &&
        mac_name(l->tok[2] + 1, opn, sizeof opn))
    {
        int w = is_var(r, opn);
        if (!strcmp(l->tok[0], "JPL") && !w)
        {
            snprintf(s, sizeof s, "CALL %s", opn);
            stmt(r, s);
            return 1;
        }
        /* JMP I (NAME: GO NAME when NAME is an entry of another SUBR the caller named (U40 GO PIRET: GO to an entry is a far
         * jump, stmt.inc "U06 JMP I (CVCAL"). Else a * line: GO FAR NAME gives the same jump but lists NAME in )KILL. */
        if (!strcmp(l->tok[0], "JMP") && !w && is_entry(r, opn))
        {
            snprintf(s, sizeof s, "GO %s", opn);
            stmt(r, s);
            return 1;
        }
        /* round 19, words only: JMP I (NAME to any other name is GO FAR NAME (stmt.inc 1670-1675). Its )KILL line
         * makes no word, and the words are what the caller proves (J06 SETST "GO TSTOWFL" through the made name R36) */
        if (r->ctx.words && !strcmp(l->tok[0], "JMP") && !w)
        {
            snprintf(s, sizeof s, "GO FAR %s", opn);
            stmt(r, s);
            return 1;
        }
        if (w && is_global(r, opn))
        {
            for (size_t k = 0; k < npl_mem_form_count(); k++)
            {
                npl_mem_form f;
                npl_mem_form_at(k, &f);
                if (!strcmp(f.mn, l->tok[0]) && npl_reg_words(f.reg) == w && op_text(f.op))
                {
                    snprintf(s, sizeof s, "%s%s%s", f.reg, op_text(f.op), opn);
                    stmt(r, s);
                    return 1;
                }
            }
        }
        return 0;
    }
    /* ctx.words: through I and B, the INTEGER POINTER DISP name of disp_scan (probe SC01) */
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[1], "I") && disp_ptr_mn(l->tok[0]))
    {
        char base;
        int off, k;
        if (rel_operand(l->tok[2], &base, &off) && base == 'B' && (k = disp_index_w(r, off, 4)) >= 0)
        {
            snprintf(s, sizeof s, disp_ptr_mn(l->tok[0]), r->disp_nm[k]);
            stmt(r, s);
            return 1;
        }
    }
    /* ctx.words: a two- or three-word register through a DISP POINTER or DISP ARRAY name of disp_scan (disp_wide_mn) */
    if (r->ctx.words && ((l->ntok == 3 && !strcmp(l->tok[1], "I")) ||
                         (l->ntok == 4 && !strcmp(l->tok[1], ",B") && !strcmp(l->tok[2], ",X"))))
    {
        const char *wt;
        char base;
        int off, k, arr = l->ntok == 4;
        int ww = disp_wide_mn(l->tok[0], arr, &wt);
        if (ww && (arr ? signed_octal(l->tok[3], &off) : (rel_operand(l->tok[2], &base, &off) && base == 'B')) &&
            (k = disp_index_w(r, off, ww)) >= 0)
        {
            snprintf(s, sizeof s, wt, r->disp_nm[k]);
            stmt(r, s);
            return 1;
        }
    }
    /* ctx.words: through B and X, the INTEGER ARRAY DISP name of disp_scan indexed by X (probe SD01) */
    if (r->ctx.words && l->ntok == 4 && !strcmp(l->tok[1], ",B") && !strcmp(l->tok[2], ",X") &&
        rel_mnemonic(l->tok[0]))
    {
        const char *reg, *op;
        int off, k;
        if (signed_octal(l->tok[3], &off) && (k = disp_index_w(r, off, 5)) >= 0)
        {
            if (!strcmp(l->tok[0], "STZ") || !strcmp(l->tok[0], "MIN"))
            {
                snprintf(s, sizeof s, l->tok[0][0] == 'S' ? "0=:%s(X)" : "MIN %s(X)", r->disp_nm[k]);
            }
            else if (mem_form_1(l->tok[0], &reg, &op))
            {
                snprintf(s, sizeof s, "%s%s%s(X)", reg, op, r->disp_nm[k]);
            }
            else
            {
                return 0;
            }
            stmt(r, s);
            return 1;
        }
    }
    if (r->ctx.words && l->ntok == 2)
    {
        const char *reg, *op;
        char base, dn[16];
        int off, v, k;
        /* STZ V is 0=:V, MIN V is MIN V (our npl, measured with a local INTEGER and a DISP name) */
        if (opw == 1 && (!strcmp(l->tok[0], "STZ") || !strcmp(l->tok[0], "MIN")))
        {
            snprintf(s, sizeof s, l->tok[0][0] == 'S' ? "0=:%s" : "MIN %s", opn);
            stmt(r, s);
            return 1;
        }
        /* through B or X with no name: the made DISP name of disp_scan; bare it is B-relative, X.NAME X-relative
         * (our npl: A:=DM22 is LDA ,B DM22; T:=X.D5 is LDT ,X D5; 0=:X.D5 is STZ ,X D5; MIN X.D0 is MIN ,X D0) */
        /* a two- or three-word register names the DOUBLE or TRIPLE name of the displacement (disp_scan; probes RB03,
         * RC02: AD:=DD6 is LDD ,B DD6, TAD=:X.TT4 STF ,X TT4) */
        int dw = rel_mnemonic(l->tok[0]) ? 1 : mem_width(l->tok[0]);
        if (dw >= 1 && rel_operand(l->tok[1], &base, &off) && (k = disp_index_w(r, off, dw)) >= 0)
        {
            snprintf(dn, sizeof dn, "%s%s", base == 'X' ? "X." : "", r->disp_nm[k]);
            reg = NULL;
            for (size_t m = 0; dw > 1 && m < npl_mem_form_count() && !reg; m++)
            {
                npl_mem_form fm;
                npl_mem_form_at(m, &fm);
                if (!strcmp(fm.mn, l->tok[0]) && npl_reg_words(fm.reg) == dw && op_text(fm.op))
                {
                    reg = fm.reg;
                    op = op_text(fm.op);
                }
            }
            if (dw == 1 && (!strcmp(l->tok[0], "STZ") || !strcmp(l->tok[0], "MIN")))
            {
                snprintf(s, sizeof s, l->tok[0][0] == 'S' ? "0=:%s" : "MIN %s", dn);
            }
            else if (dw == 1 && mem_form_1(l->tok[0], &reg, &op))
            {
                snprintf(s, sizeof s, "%s%s%s", reg, op, dn);
            }
            else if (dw > 1 && reg)
            {
                snprintf(s, sizeof s, "%s%s%s", reg, op, dn);
            }
            else
            {
                return 0;
            }
            stmt(r, s);
            return 1;
        }
        /* MN (n, a number from the literal pool: the register's operation with the number (our npl: A:=200 is LDA (200,
         * A+300 is ADD (300, A/\176000 is AND (176000); the number as an unsigned octal word */
        /* ... but a load, + or - of a number -200..177 is SAx/AAx in our npl (A:=25 is SAA 25, A:=-200 SAA 177600,
         * A:=200 LDA (200), so LDA (25 has no NPL form: a * line (U41 OVERL) */
        unsigned long lv = l->tok[1][0] == '(' ? strtoul(l->tok[1] + 1, NULL, 8) & 0xFFFFu : 0;
        int small = lv < 0200u || lv >= 0177600u;
        if (l->tok[1][0] == '(' && is_octal(l->tok[1] + 1) && strlen(l->tok[1] + 1) <= 6 &&
            mem_form_1(l->tok[0], &reg, &op) && strcmp(op, "=:") &&
            !(small && (!strcmp(op, ":=") || !strcmp(op, "+") || !strcmp(op, "-"))))
        {
            snprintf(s, sizeof s, "%s%s%lo", reg, op, strtoul(l->tok[1] + 1, NULL, 8) & 0xFFFFu);
            stmt(r, s);
            return 1;
        }
        /* AAx -n: x+w, w the 16-bit word (the words give AAA -5; our npl: A+177773 is AAA 177773, the same word;
         * no minus sign, owner ruling 2026-12-22) */
        if (strlen(l->tok[0]) == 3 && !strncmp(l->tok[0], "AA", 2) && strchr("ATX", l->tok[0][2]) &&
            l->tok[1][0] == '-' && signed_octal(l->tok[1], &v) && v < 0)
        {
            char wn[TOKCAP];
            word_text(wn, sizeof wn, v);
            snprintf(s, sizeof s, "%c+%s", l->tok[0][2], wn);
            stmt(r, s);
            return 1;
        }
    }
    /* COPY AD1 SL DP: EXITA (stmt.inc do_exit writes EXIT AD1); COPY AD1 Sx Dy: y:=x+1 (our npl: A:=L+1; the words'
     * decoder writes AD1 before the fields) */
    if (r->ctx.words && l->ntok == 4 && !strcmp(l->tok[0], "COPY") && !strcmp(l->tok[1], "AD1") &&
        (a = reg16_field(l->tok[2], 'S')) && (b = reg16_field(l->tok[3], 'D')))
    {
        if (a[0] == 'L' && b[0] == 'P')
        {
            stmt(r, "EXITA");
            return 1;
        }
        if (b[0] != 'P')
        {
            snprintf(s, sizeof s, "%c:=%c+1", b[0], a[0]);
            stmt(r, s);
            return 1;
        }
    }
    /* COPY ADC Sx Dy: y:=x+C, the carry added (real NPL-1896D, probe SA01: A:=A+C is COPY SA DA ADC, and D+T; A:=A+C
     * is RADD ST DD, COPY SA DA ADC; probe Y56 T:=A+C is COPY SA DT ADC; a bare A+C is ILL. OPERATION -C-; the
     * words' decoder writes ADC before the fields, 006-S3FS) */
    if (r->ctx.words && l->ntok == 4 && !strcmp(l->tok[0], "COPY") && !strcmp(l->tok[1], "ADC") &&
        (a = reg16_field(l->tok[2], 'S')) && (b = reg16_field(l->tok[3], 'D')) && b[0] != 'P')
    {
        snprintf(s, sizeof s, "%c:=%c+C", b[0], a[0]);
        stmt(r, s);
        return 1;
    }
    /* COPY AD1 DD with no source: D:=1 (real NPL-1896D, probes RJ03-RJ04 in the 006-S3FS measurement folder,
     * probes-round18: D:=1 and D:=0+1 are COPY DD AD1; our npl writes the same for D:=1). A:=C is ILL. OPERATION -C-
     * (RJ01); the other registers and +C follow below. */
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[0], "COPY") && !strcmp(l->tok[1], "AD1") &&
        !strcmp(l->tok[2], "DD"))
    {
        stmt(r, "D:=1");
        return 1;
    }
    /* COPY AD1 / ADC Dr with no source: r:=0+1, r:=0+C (real NPL-1896D, probes RK01-RK12 in tests/npl/probes: one
     * word COPY Dr AD1 / COPY Dr ADC for A, D, T, L, X, B; our npl writes the same since d20e3a8e8). P is left out:
     * not in the text, and a P destination is a jump */
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[0], "COPY") &&
        (!strcmp(l->tok[1], "AD1") || !strcmp(l->tok[1], "ADC")) && (b = reg16_field(l->tok[2], 'D')) &&
        b[0] != 'P')
    {
        snprintf(s, sizeof s, "%c:=0+%c", b[0], l->tok[1][2] == 'C' ? 'C' : '1');
        stmt(r, s);
        r->chain = 0;
        return 1;
    }
    /* RADD with the flags first, as the words' decoder writes them (COPY is RADD CLD): round 15, our npl:
     * A- is COPY DA SA CM2 (RADD CM2 CLD SA DA), A-, is COPY DA SA CM1, D+1 is RADD DD AD1, L-1 is RADD DL CM1
     * (expr.inc:897-912, 1150-1164; J06 SETST, J20 BDDUM, J09 PSTWO, J17 PRTCG) */
    if (r->ctx.words && (l->ntok == 3 || l->ntok == 5) && !strcmp(l->tok[0], "RADD"))
    {
        if (l->ntok == 5 && !strcmp(l->tok[2], "CLD") && (!strcmp(l->tok[1], "CM2") || !strcmp(l->tok[1], "CM1")) &&
            (a = reg16_field(l->tok[3], 'S')) && (b = reg16_field(l->tok[4], 'D')) && !strcmp(a, b))
        {
            snprintf(s, sizeof s, "%c-%s", a[0], !strcmp(l->tok[1], "CM1") ? "," : "");
            stmt(r, s);
            /* nothing joins after it: T:=D23- then T-1 joined as T:=D23--1 failed the proof (J20 BDDUM) */
            r->chain = 0;
            return 1;
        }
        if (l->ntok == 3 && (!strcmp(l->tok[1], "AD1") || !strcmp(l->tok[1], "CM1")) &&
            (b = reg16_field(l->tok[2], 'D')) && (b[0] == 'D' || b[0] == 'L'))
        {
            snprintf(s, sizeof s, "%c%s1", b[0], !strcmp(l->tok[1], "AD1") ? "+" : "-");
            stmt(r, s);
            return 1;
        }
        /* RADD AD1 / ADC Dr with no source: r+0+1, r+0+C (real NPL-1896D, probes-round15 RA04 X+0+1 RADD DX AD1,
         * RA05 A+0+1 RADD DA AD1; our npl writes the same, probes RQ01-RQ58). D+1 / L+1 above keep their form */
        if (l->ntok == 3 && (!strcmp(l->tok[1], "AD1") || !strcmp(l->tok[1], "ADC")) &&
            (b = reg16_field(l->tok[2], 'D')))
        {
            snprintf(s, sizeof s, "%c+0+%c", b[0], l->tok[1][2] == 'C' ? 'C' : '1');
            stmt(r, s);
            r->chain = 0;
            return 1;
        }
    }
    /* RADD AD1/ADC Sx Dy: y+x+1, y+x+C (real NPL-1896D, probes-round15 RA01 X+A+1 RADD SA DX AD1, RA07 X+D+1, RA02
     * T+A+C RADD SA DT ADC, RA03 A+T+C RADD ST DA ADC) */
    if (r->ctx.words && l->ntok == 4 && !strcmp(l->tok[0], "RADD") &&
        (!strcmp(l->tok[1], "AD1") || !strcmp(l->tok[1], "ADC")) && (a = reg16_field(l->tok[2], 'S')) &&
        (b = reg16_field(l->tok[3], 'D')) && strcmp(a, b))
    {
        snprintf(s, sizeof s, "%c+%c+%c", b[0], a[0], l->tok[1][2] == 'C' ? 'C' : '1');
        stmt(r, s);
        r->chain = 0;
        return 1;
    }
    /* SWAP Sx Dy: y:=:x (our npl: A:=:X is SWAP SX DA, T:=:A is SWAP SA DT) */
    if (r->ctx.words && l->ntok == 3 && !strcmp(l->tok[0], "SWAP") && (a = reg16_field(l->tok[1], 'S')) &&
        (b = reg16_field(l->tok[2], 'D')) && strcmp(a, b))
    {
        snprintf(s, sizeof s, "%c:=:%c", b[0], a[0]);
        stmt(r, s);
        return 1;
    }
    /* BSET ONE/ZRO n Dr: r BONE n/10, r BZERO n/10 (our npl: A BZERO 7 is BSET ZRO DA 70, T BONE 1 is BSET ONE DT 10;
     * the bit number is a plain number, never a name) */
    if (r->ctx.words && l->ntok == 4 && !strcmp(l->tok[0], "BSET") &&
        (!strcmp(l->tok[1], "ONE") || !strcmp(l->tok[1], "ZRO")) && is_octal(l->tok[2]) &&
        (b = reg16_field(l->tok[3], 'D')) && strchr("ATXBLD", b[0]))
    {
        unsigned long bit = strtoul(l->tok[2], NULL, 8);
        if (bit % 8 == 0 && bit / 8 < 16)
        {
            /* bit 0 is written "0": after BONE/BZERO the plain number 0 is ILL. OPERATION on every register (real
             * NPL-1896D, BZ25 A BONE 0, BZ37 A BZERO 0); the quoted "0" is taken (BZ51 V BZERO "0") */
            if (bit == 0)
            {
                snprintf(s, sizeof s, "%c %s \"0\"", b[0], l->tok[1][0] == 'O' ? "BONE" : "BZERO");
            }
            else
            {
                snprintf(s, sizeof s, "%c %s %lo", b[0], l->tok[1][0] == 'O' ? "BONE" : "BZERO", bit / 8);
            }
            stmt(r, s);
            return 1;
        }
    }
    /* shifts: SHA/SHT/SHD/SAD [ZIN|ROT|LIN] [SHR] n is A/T/D/AD SH/SHZ/SHR/SHL n, SHR making the count negative (our npl:
     * A SHZ -4 is SHA ZIN SHR 4, A SHR -2 is SHA ROT SHR 2, A SHL 3 is SHA LIN 3, AD SHZ -4 is SAD ZIN SHR 4) */
    if (r->ctx.words && l->ntok >= 2 && l->ntok <= 4)
    {
        static const char *const SHIFT[][2] = {{"SHA", "A"}, {"SHT", "T"}, {"SHD", "D"}, {"SAD", "AD"}};
        static const char *const MODE[][2] = {{"ZIN", "SHZ"}, {"ROT", "SHR"}, {"LIN", "SHL"}};
        const char *rg = NULL, *md = "SH";
        int t = 1, neg = 0;
        for (size_t k = 0; k < 4; k++)
        {
            if (!strcmp(l->tok[0], SHIFT[k][0]))
            {
                rg = SHIFT[k][1];
            }
        }
        for (size_t k = 0; rg && t < l->ntok && k < 3; k++)
        {
            if (!strcmp(l->tok[t], MODE[k][0]))
            {
                md = MODE[k][1];
                t++;
                break;
            }
        }
        if (rg && t < l->ntok && !strcmp(l->tok[t], "SHR"))
        {
            neg = 1;
            t++;
        }
        if (rg && t == l->ntok - 1 && is_octal(l->tok[t]) && strtoul(l->tok[t], NULL, 8) > 0 &&
            strtoul(l->tok[t], NULL, 8) < 64)
        {
            snprintf(s, sizeof s, "%s %s %s%s", rg, md, neg ? "-" : "", l->tok[t]);
            stmt(r, s);
            return 1;
        }
    }
    if (opw)
    {
        for (size_t i = 0; i < npl_mem_form_count(); i++)
        {
            npl_mem_form f;
            npl_mem_form_at(i, &f);
            if (strcmp(f.mn, l->tok[0]) || npl_reg_words(f.reg) != opw || !op_text(f.op))
            {
                continue;
            }
            snprintf(s, sizeof s, "%s%s%s", f.reg, op_text(f.op), opn);
            stmt(r, s);
            return 1;
        }
        return 0;
    }
    /* SAx n : x:=n, a small number into A, T, X (CONST_LOAD H_SET; measured A01, R11). Not for 0: SAA 0 and AAT 0 come
     * from other source forms (E03, K29, NQ05: the round trip refused x:=0 and x+0); SAx 0 is x:="0", below.
     * Also B, and a negative number as disk-reverse.py's decoder writes it ("SAA -6"): real NPL-1896D, probe RA01 and
     * L13, L21: T:=-3, X:=-3, B:=-3 are SAT/SAX/SAB 177775, B:=5 SAB 5, B:=177 SAB 177, B:=-200 SAB 177600. */
    if (l->ntok == 2 && strlen(l->tok[0]) == 3 && !strncmp(l->tok[0], "SA", 2) &&
        strchr("ATXB", l->tok[0][2]) && strcmp(l->tok[1], "0") &&
        (is_octal(l->tok[1]) || (signed_octal(l->tok[1], &sv) && sv < 0 && sv >= -0200)))
    {
        if (l->tok[1][0] == '-')
        {
            word_text(num, sizeof num, sv); /* -1..-200 as the 16-bit word 177777..177600, from the value */
        }
        else
        {
            number_text(num, sizeof num, l->tok[1]);
        }
        snprintf(s, sizeof s, "%c:=%s", l->tok[0][2], num);
        stmt(r, s);
        return 1;
    }
    /* SAx 0 : x:="0" for A, T, X (real NPL-1896D, probes E03 and RZ01-RZ03 of the 006-S3FS measurement folder,
     * probes-round17: A:="0", T:="0", X:="0" are SAA 0, SAT 0, SAX 0; x:=0 is COPY Dx, RG01). SAB 0 is not measured. */
    if (l->ntok == 2 && strlen(l->tok[0]) == 3 && !strncmp(l->tok[0], "SA", 2) && strchr("ATX", l->tok[0][2]) &&
        !strcmp(l->tok[1], "0"))
    {
        snprintf(s, sizeof s, "%c:=\"0\"", l->tok[0][2]);
        stmt(r, s);
        return 1;
    }
    /* AAx n : x+n or x-n, a small number added (expr.inc, the AA%s of a + or - constant) */
    if (l->ntok == 2 && strlen(l->tok[0]) == 3 && !strncmp(l->tok[0], "AA", 2) &&
        strchr("ATX", l->tok[0][2]) && strcmp(l->tok[1], "0") && is_octal(l->tok[1]))
    {
        number_text(num, sizeof num, l->tok[1]);
        snprintf(s, sizeof s, "%c+%s", l->tok[0][2], num); /* the full word: A+177773, never A-5 */
        stmt(r, s);
        return 1;
    }
    /* COPY Sx Dy : y:=x (do_load, a 16-bit register from another); COPY SA DA AD1 : A:=A+1 (A01) */
    /* ctx.words: COPY Dy (no S field, the value 0) is y:=0 (our compiler writes T:=0 as COPY DT) */
    if (r->ctx.words && l->ntok == 2 && !strcmp(l->tok[0], "COPY") && (b = reg16_field(l->tok[1], 'D')))
    {
        snprintf(s, sizeof s, "%s:=0", b);
        stmt(r, s);
        return 1;
    }
    if ((l->ntok == 3 || l->ntok == 4) && !strcmp(l->tok[0], "COPY") &&
        (a = reg16_field(l->tok[1], 'S')) && (b = reg16_field(l->tok[2], 'D')))
    {
        /* ctx.words: per register pair the form the SINTRAN NPL sources write more often (NDInsight NPL-SOURCE/NPL and
         * NPL-SOURCE-2/NPL-CLEAN, counted 2026-12-20): y:=x for these pairs x->y (A->X 83:50, T->A 91:35, T->X 28:20,
         * X->A 139:12, X->T 33:27, D->A 191:42, D->T 19:15, D->X 126:87, D->B 22:14, B->A 79:23, B->T 9:6, B->X 79:15,
         * L->A 51:4, L->T 14:4, L->X 27:21, L->B 4:3), x=:y for the others; stmt() turns it round when the next
         * statement chains on the other register. The words are the same (our compiler: COPY Sx Dy or COPY Dy Sx). */
        if (r->ctx.words && l->ntok == 3 && strcmp(a, b))
        {
            static const char *const COLON_EQ[] = {"AX", "TA", "TX", "XA", "XT", "DA", "DT", "DX",
                                                   "DB", "BA", "BT", "BX", "LA", "LT", "LX", "LB"};
            int ceq = 0;
            for (size_t k = 0; k < sizeof COLON_EQ / sizeof COLON_EQ[0]; k++)
            {
                if (COLON_EQ[k][0] == a[0] && COLON_EQ[k][1] == b[0])
                {
                    ceq = 1;
                }
            }
            snprintf(s, sizeof s, ceq ? "%s:=%s" : "%s=:%s", ceq ? b : a, ceq ? a : b);
            stmt(r, s);
            return 1;
        }
        /* ctx.words: COPY SA DA is A=:A (real NPL-1896D, probe XA01 in the 006-S3FS folder, probes-round20: A=:A is
         * COPY DA SA, the same word; A:=A writes no word, RJ05). Other registers not measured: left to the * line */
        if (r->ctx.words && l->ntok == 3 && !strcmp(a, "A") && !strcmp(b, "A"))
        {
            stmt(r, "A=:A");
            return 1;
        }
        if (l->ntok == 3 && strcmp(a, b))
        {
            snprintf(s, sizeof s, "%s:=%s", b, a);
            stmt(r, s);
            return 1;
        }
        if (l->ntok == 4 && !strcmp(a, b) && !strcmp(l->tok[3], "AD1"))
        {
            snprintf(s, sizeof s, "%s:=%s+1", b, a);
            stmt(r, s);
            return 1;
        }
        return 0;
    }
    /* RADD/RSUB/RAND/RORA Sx Dy : y+x, y-x, y/\x, y\/x (expr.inc, an operation with a register) */
    if (l->ntok == 3 && (a = reg16_field(l->tok[1], 'S')) && (b = reg16_field(l->tok[2], 'D')))
    {
        const char *op = !strcmp(l->tok[0], "RADD")   ? "+"
                         : !strcmp(l->tok[0], "RSUB") ? "-"
                         : !strcmp(l->tok[0], "RAND") ? "/\\"
                         : !strcmp(l->tok[0], "RORA") ? "\\/"
                                                      : NULL;
        if (op)
        {
            snprintf(s, sizeof s, "%s%s%s", b, op, a);
            stmt(r, s);
            return 1;
        }
    }
    return 0;
}

/* a line that is not read: a `*` line, unless it names a compiler label (that cannot be written in NPL) */
static void star_line(R *r, const Line *l)
{
    /* ctx.words: the line again from its tokens, an anonymous label named as its user label (a literal "(,0003" too) */
    if (r->ctx.words && l->ntok <= MAXTOK && !l->indented && l->len >= 1 && l->text[0] != ')' &&
        l->text[0] != '%')
    {
        put(r, "*");
        for (int i = 0; i < l->ntok; i++)
        {
            const char *t = l->tok[i];
            int lit = t[0] == '(';
            char nm[TOKCAP + 2];
            if (is_genlab(lit ? t + 1 : t))
            {
                char ul[TOKCAP];
                if (r->nstar_labs < MAXDONE)
                {
                    snprintf(r->star_labs[r->nstar_labs++], TOKCAP, "%s", lit ? t + 1 : t);
                }
                user_label(lit ? t + 1 : t, ul, sizeof ul);
                snprintf(nm, sizeof nm, "%s%s", lit ? "(" : "", ul);
                t = nm;
            }
            put(r, i ? " " : "");
            put(r, t);
        }
        put(r, "\n");
        r->lines_star++;
        return;
    }
    for (int i = 0; i < l->ntok && i < MAXTOK; i++)
    {
        if (strstr(l->tok[i], ",0") || is_genlab(l->tok[i]))
        {
            refuse(r, "compiler label", "a jump or label of the compiler that is not an IF or ELSE",
                   l);
            return;
        }
    }
    if (l->len >= 1 && (l->text[0] == ')' || l->text[0] == '%'))
    {
        refuse(r, "structure", "a ) or % line inside a SUBR", l);
        return;
    }
    put(r, "*");
    {
        char tmp[200];
        size_t n = l->len < sizeof tmp - 1 ? l->len : sizeof tmp - 1;
        memcpy(tmp, l->text, n);
        tmp[n] = 0;
        put(r, tmp);
    }
    put(r, "\n");
    r->lines_star++;
}

/* One test of a condition at line i that jumps to a compiler label: on FALSE (on_true 0: the test of an IF or the last test
 * of an OR chain) or on TRUE (on_true 1: a test of an OR chain, jumping to the body). The NPL text and the label. Returns the
 * MAC lines it takes, 0 when the lines are not such a test. */
/* the target of a test: a compiler label, or (while an IF .. GO is read, r->user_target) a user label that is no variable */
static int is_target(const R *r, const char *t)
{
    char nm[8];
    int k;
    /* ctx.words: a named label line of the text can end an IF too (scan_labels) */
    if (r->ctx.words && !is_genlab(t) && (k = lab_index(r, t)) >= 0 && r->lab_line[k] != (size_t)-1)
    {
        return 1;
    }
    return is_genlab(t) || (r->user_target && mac_name(t, nm, sizeof nm) && !is_var(r, nm));
}

/* ctx.words, while an IF .. GO is read (r->user_target): the jump j of a test is JMP I through a local INTEGER POINTER
 * (lab: its label; real NPL-1896D, probe SN01 in the 006-S3FS folder, probes-round19: IF A BIT 17 GO QQ with INTEGER
 * POINTER QQ is BSKP ZRO DA 170, JMP I QQ) or JMP I (NAME, a GO FAR (lab: NAME, r->go_far set; probes SN02, SN03:
 * IF A=0 GO FAR QQ is SKP DA UEQ, JMP I (QQ). 1 when it is one of them. */
static int ind_jump(R *r, const Line *j, char *lab, size_t lcap)
{
    char nm[8];
    int v;
    if (!r->ctx.words || !r->user_target || j->ntok != 3 || j->indented || strcmp(j->tok[0], "JMP") ||
        strcmp(j->tok[1], "I"))
    {
        return 0;
    }
    if (is_genlab(j->tok[2]))
    {
        user_label(j->tok[2], nm, sizeof nm);
        v = var_index(r, nm);
        if (v < 0 || r->vptr[v] != 1)
        {
            return 0;
        }
        snprintf(lab, lcap, "%s", j->tok[2]);
        return 1;
    }
    if (j->tok[2][0] == '(' && (is_genlab(j->tok[2] + 1) || (mac_name(j->tok[2] + 1, nm, sizeof nm) && !is_var(r, nm))))
    {
        snprintf(lab, lcap, "%s", j->tok[2] + 1);
        r->go_far = 1;
        return 1;
    }
    return 0;
}

static int test_one(R *r, size_t i, int on_true, char *cond, size_t ccap, char *lab, size_t lcap)
{
    const Line *l = &r->lines[i];
    char num[16] = "";
    int load = 0;
    /* SAx n in front of SKP Sx ...: the small number is the test's side, "A=30" (CONST_LOAD H_SET; unit U06 TLPRI
     * "SAT 30" + "SKP ST DA UEQ"); 0 is not taken (SAA 0 comes from other forms, see one_line) */
    if (l->ntok == 2 && !l->indented && strlen(l->tok[0]) == 3 && !strncmp(l->tok[0], "SA", 2) &&
        strchr("ATX", l->tok[0][2]) && strcmp(l->tok[1], "0") && is_octal(l->tok[1]) && i + 1 < r->n &&
        r->lines[i + 1].ntok == 4 && !strcmp(r->lines[i + 1].tok[0], "SKP") &&
        r->lines[i + 1].tok[1][0] == 'S' && r->lines[i + 1].tok[1][1] == l->tok[0][2] &&
        !r->lines[i + 1].tok[1][2])
    {
        int n;
        number_text(num, sizeof num, l->tok[1]);
        n = test_one(r, i + 1, on_true, cond, ccap, lab, lcap);
        if (n)
        {
            /* the S register in the text is the number */
            char *p = strchr(cond, l->tok[0][2]);
            char tmp[64];
            /* ctx.words: only the form our npl writes for "IF r rel k", a number on the right (measured: SAT k then
             * SKP ST Dr for every r, also r = T; a number on the left goes into the right side's register, so SAA k,
             * SKP SA DT is "A:=k" and a test of A and T, SPCLO 006-S3FS 067633) */
            if (r->ctx.words && (l->tok[0][2] != 'T' || !p || p == cond || cond[0] == 'T'))
            {
                return 0;
            }
            if (p && (p == cond || p[1] == 0))
            {
                if (p == cond)
                {
                    snprintf(tmp, sizeof tmp, "%s%s", num, p + 1);
                }
                else
                {
                    snprintf(tmp, sizeof tmp, "%.*s%s", (int)(p - cond), cond, num);
                }
                snprintf(cond, ccap, "%s", tmp);
                load = 1;
                return n + load;
            }
        }
        return 0;
    }
    /* ctx.words: LDT (c or LDT V in front of SKP ST Dr ...: the right side of the test is c or V (our npl: IF X>>=136000
     * THEN is LDT (136000, SKP ST DX MGRE, JMP ,0001; IF X>>=V THEN is LDT V, ...; unit U43 GETBIT) */
    if (r->ctx.words && l->ntok == 2 && !l->indented && !strcmp(l->tok[0], "LDT") && i + 1 < r->n &&
        r->lines[i + 1].ntok == 4 && !strcmp(r->lines[i + 1].tok[0], "SKP") && !strcmp(r->lines[i + 1].tok[1], "ST"))
    {
        char opnd[16], vn[8], ul[TOKCAP];
        size_t cl;
        int n;
        opnd[0] = 0;
        if (l->tok[1][0] == '(' && is_octal(l->tok[1] + 1) && strlen(l->tok[1] + 1) <= 6)
        {
            /* a number -200..177 is SAT in our npl (the SAx rule above), so LDT (n is no test with n then */
            unsigned long lv = strtoul(l->tok[1] + 1, NULL, 8) & 0xFFFFu;
            if (lv >= 0200u && lv < 0177600u)
            {
                snprintf(opnd, sizeof opnd, "%lo", lv);
            }
        }
        else if (mac_name(l->tok[1], vn, sizeof vn) && is_var(r, vn) == 1)
        {
            snprintf(opnd, sizeof opnd, "%s", vn);
        }
        else if (is_genlab(l->tok[1]))
        {
            user_label(l->tok[1], ul, sizeof ul);
            const size_t uln = strlen(ul);
            if (uln < sizeof vn && is_var(r, ul) == 1)
            {
                /* uln < sizeof vn <= sizeof opnd: a copy of that length, which GCC's
                 * format-truncation check can see cannot be cut */
                memcpy(opnd, ul, uln + 1);
            }
        }
        if (!opnd[0])
        {
            return 0;
        }
        /* a POINTER local loaded plain: the bare name would be LDT I; "NAME" is LDT NAME (our npl: IF A="L1" THEN with
         * INTEGER POINTER L1 gives LDT L1; real NPL-1896D probe PT01, probes-round15; 006-S3FS join 135075-135301,
         * where IF A=L27 assembled as LDT I L27) */
        {
            int pv = tok_var(r, opnd);
            if (pv >= 0 && r->vptr[pv] > 0)
            {
                char q[16];
                snprintf(q, sizeof q, "\"%.7s\"", opnd);
                snprintf(opnd, sizeof opnd, "%s", q);
            }
        }
        /* only the form "r rel T", T on the right and r not T */
        n = test_one(r, i + 1, on_true, cond, ccap, lab, lcap);
        cl = strlen(cond);
        if (!n || cl < 3 || cond[cl - 1] != 'T' || cond[0] == 'T' || cl - 1 + strlen(opnd) + 1 > ccap)
        {
            return 0;
        }
        snprintf(cond + cl - 1, ccap - (cl - 1), "%s", opnd);
        return n + 1;
    }
    /* ctx.words: BSKP ONE/ZRO 8n Dr + JMP: a BIT test (our npl: IF T BIT 5 AND A BIT 7 THEN is BSKP ONE DT 50, JMP ,0001,
     * BSKP ONE DA 70, JMP ,0001; IF A NBIT 6 THEN is BSKP ZRO DA 60, JMP; in IF A BIT 3 OR T NBIT 4 the first test, which
     * jumps on TRUE, is BSKP ZRO DA 30): jumping on FALSE ONE is BIT and ZRO NBIT, on TRUE the other way round */
    if (r->ctx.words && l->ntok == 4 && !l->indented && !strcmp(l->tok[0], "BSKP") &&
        (!strcmp(l->tok[1], "ONE") || !strcmp(l->tok[1], "ZRO")) && is_octal(l->tok[2]) && i + 1 < r->n)
    {
        const Line *j = &r->lines[i + 1];
        const char *b = reg16_field(l->tok[3], 'D');
        unsigned long bit = strtoul(l->tok[2], NULL, 8);
        int one = l->tok[1][0] == 'O';
        int ind = 0;
        if (!b || !strchr("ATXBLD", b[0]) || bit % 8 || bit / 8 > 15 ||
            (!(ind = ind_jump(r, j, lab, lcap)) &&
             (j->ntok != 2 || j->indented || strcmp(j->tok[0], "JMP") || !is_target(r, j->tok[1]))))
        {
            return 0;
        }
        snprintf(cond, ccap, "%c %s %lo", b[0], (one != on_true) ? "BIT" : "NBIT", bit / 8);
        if (!ind)
        {
            snprintf(lab, lcap, "%s", j->tok[1]);
        }
        return 2;
    }
    /* ctx.words: BSKP ONE SSK + JMP jumping on FALSE is IF K (stmt.inc:225-237; measured with our npl: IF K THEN is
     * BSKP ONE SSK, JMP ,0001; J06 T1XEX "IF K THEN"); on TRUE BSKP ZRO. The NBIT form of a one-bit register was not
     * measured: left to the * line */
    if (r->ctx.words && l->ntok == 3 && !l->indented && !strcmp(l->tok[0], "BSKP") &&
        (!strcmp(l->tok[1], "ONE") || !strcmp(l->tok[1], "ZRO")) && onebit_reg(l->tok[2]) && i + 1 < r->n)
    {
        const Line *j = &r->lines[i + 1];
        int one = l->tok[1][0] == 'O';
        if (one == on_true || j->ntok != 2 || j->indented || strcmp(j->tok[0], "JMP") || !is_target(r, j->tok[1]))
        {
            return 0;
        }
        snprintf(cond, ccap, "%c", onebit_reg(l->tok[2]));
        snprintf(lab, lcap, "%s", j->tok[1]);
        return 2;
    }
    /* JAF ,0001 : the JUMP_FORM table backwards, the comparand is zero (C01) */
    if (l->ntok == 2 && !l->indented && is_target(r, l->tok[1]))
    {
        for (size_t k = 0; k < npl_jump_form_count(); k++)
        {
            npl_jump_form f;
            npl_jump_form_at(k, &f);
            if (f.on_true == on_true && !strcmp(f.mn, l->tok[0]))
            {
                snprintf(cond, ccap, "%s%s0", f.reg, f.rel);
                snprintf(lab, lcap, "%s", l->tok[1]);
                return 1;
            }
        }
        return 0;
    }
    /* SKP Sr DR cc + JMP ,0001 : the REL_FORM table backwards; IF..THEN jumps on FALSE, so the row whose cc_false is cc;
     * not exchanged: the S field is the right side and D the left (stmt.inc, emit of SKP f6 f10 cc) */
    /* SKP DR cc + JMP ,0001 : a register against zero, no S field (the S field 0 reads the value 0); only the rows whose
     * sides are not exchanged, so the text is "R rel 0" (round trip: unit test form 12, WHILE T=0) */
    if (l->ntok == 3 && !l->indented && !strcmp(l->tok[0], "SKP") && i + 1 < r->n)
    {
        const Line *j = &r->lines[i + 1];
        const char *b = reg16_field(l->tok[1], 'D');
        /* SKP Sr cc + JMP: the sides exchanged, zero in the D field (round 15; our npl: IF A<=0 THEN is SKP SA GRE,
         * JMP; IF A>0 THEN SKP SA LST; IF A>>0 THEN SKP SA MLST; IF A<<=0 THEN SKP SA MGRE; J20 BYTGE) */
        int sw = 0;
        if (!b && (b = reg16_field(l->tok[1], 'S')) != NULL)
        {
            sw = 1;
        }
        int ind = 0;
        if (!b || (!(ind = ind_jump(r, j, lab, lcap)) &&
                   (j->ntok != 2 || j->indented || strcmp(j->tok[0], "JMP") || !is_target(r, j->tok[1]))))
        {
            return 0;
        }
        for (size_t k = 0; k < npl_rel_form_count(); k++)
        {
            npl_rel_form f;
            npl_rel_form_at(k, &f);
            if (!f.swap == !sw && !strcmp(on_true ? f.cc_true : f.cc_false, l->tok[2]))
            {
                snprintf(cond, ccap, "%s%s0", b, f.rel);
                if (!ind)
                {
                    snprintf(lab, lcap, "%s", j->tok[1]);
                }
                return 2;
            }
        }
        return 0;
    }
    if (l->ntok == 4 && !l->indented && !strcmp(l->tok[0], "SKP") && i + 1 < r->n)
    {
        const Line *j = &r->lines[i + 1];
        const char *a = reg16_field(l->tok[1], 'S'), *b = reg16_field(l->tok[2], 'D');
        int extra = 0;
        /* ctx.words, the last test of IF a OR b GO L (or_go): the label the other tests jump to stands between the SKP
         * and the JMP (real NPL-1896D, probe SE01: IF A=100 OR A=56 GO L1 is SAT 100, SKP ST DA UEQ, JMP ,0001, SAT 56,
         * SKP ST DA UEQ, ,0001=*, JMP L1; probe SB01 the same with JMP I QQ) */
        if (r->or_lab && j->indented && j->ntok == 1 && i + 2 < r->n &&
            !strncmp(j->tok[0], r->or_lab, strlen(r->or_lab)) && !strcmp(j->tok[0] + strlen(r->or_lab), "=*"))
        {
            j = &r->lines[i + 2];
            extra = 1;
        }
        /* ctx.words, a jump on TRUE through a local INTEGER POINTER: IF cond GO QQ (real NPL-1896D, probe SB01:
         * INTEGER POINTER QQ, IF A=73 GO QQ is SAT 73, SKP ST DA UEQ, JMP I QQ; 006-S3FS SEPST 042237); through a
         * literal it is GO FAR (ind_jump; probe SN03: IF A=T GO FAR QQ is SKP ST DA UEQ, JMP I (QQ) */
        if (a && b && on_true && j->ntok == 3 && !strcmp(j->tok[0], "JMP") && !strcmp(j->tok[1], "I"))
        {
            if (!ind_jump(r, j, lab, lcap))
            {
                return 0;
            }
            for (size_t k = 0; k < npl_rel_form_count(); k++)
            {
                npl_rel_form f;
                npl_rel_form_at(k, &f);
                if (!strcmp(f.cc_true, l->tok[3]))
                {
                    snprintf(cond, ccap, "%s%s%s", f.swap ? a : b, f.rel, f.swap ? b : a);
                    return 2 + extra;
                }
            }
            return 0;
        }
        if (!a || !b || j->ntok != 2 || j->indented || strcmp(j->tok[0], "JMP") ||
            !is_target(r, j->tok[1]))
        {
            return 0;
        }
        for (size_t k = 0; k < npl_rel_form_count(); k++)
        {
            npl_rel_form f;
            npl_rel_form_at(k, &f);
            if (!strcmp(on_true ? f.cc_true : f.cc_false, l->tok[3]))
            {
                if (f.swap)
                {
                    snprintf(cond, ccap, "%s%s%s", a, f.rel, b);
                }
                else
                {
                    snprintf(cond, ccap, "%s%s%s", b, f.rel, a);
                }
                snprintf(lab, lcap, "%s", j->tok[1]);
                return 2 + extra;
            }
        }
    }
    return 0;
}

/* ctx.words: IF a OR b .. OR z GO L at line i. Each test but the last jumps on TRUE to one compiler label G that stands
 * after the last test, right in front of the JMP to L (or JMP I through a local INTEGER POINTER); nothing else names G
 * (real NPL-1896D, probes SE01 and SB01). The NPL text in s, the lines taken, else 0. */
static int or_go(R *r, size_t i, char *s, size_t cap)
{
    char cond[96], lab[TOKCAP], g[TOKCAP], all[256], nm[8];
    size_t pos = i;
    int parts = 0, ng, len = 0;
    g[0] = 0;
    for (;;)
    {
        r->user_target = 1;
        r->go_far = 0;
        ng = test_one(r, pos, 1, cond, sizeof cond, lab, sizeof lab);
        r->user_target = 0;
        /* a test through a literal (GO FAR) in an OR chain was not measured */
        if (ng <= 0 || r->go_far || !is_genlab(lab) || (g[0] && strcmp(g, lab)) || len + strlen(cond) + 5 >= sizeof all)
        {
            break;
        }
        snprintf(g, sizeof g, "%s", lab);
        len += snprintf(all + len, sizeof all - (size_t)len, "%s%s", parts ? " OR " : "", cond);
        pos += (size_t)ng;
        parts++;
    }
    if (parts < 1 || words_refs_in(r, g, 0, r->n) != parts)
    {
        return 0;
    }
    r->or_lab = g;
    r->user_target = 1;
    r->go_far = 0;
    ng = test_one(r, pos, 1, cond, sizeof cond, lab, sizeof lab);
    r->user_target = 0;
    r->or_lab = NULL;
    if (r->go_far)
    {
        return 0;
    }
    /* the last test must have taken the label line G=* (its lines end at the JMP after it) */
    if (ng < 3 || pos + (size_t)ng - 2 >= r->n || !r->lines[pos + (size_t)ng - 2].indented ||
        len + strlen(cond) + 5 >= sizeof all)
    {
        return 0;
    }
    for (int k = 0; k < r->nloop; k++)
    {
        if (!strcmp(lab, r->loop_el[k]))
        {
            return 0;
        }
    }
    for (int k = 0; k < r->nstops && k < MAXLOOP; k++)
    {
        if (!strcmp(lab, r->stops[k]))
        {
            return 0;
        }
    }
    if (is_genlab(lab))
    {
        user_label(lab, nm, sizeof nm);
    }
    else if (!mac_name(lab, nm, sizeof nm) || (r->ctx.subr_names && name_in_list(r->ctx.subr_names, nm)))
    {
        return 0;
    }
    snprintf(s, cap, "IF %s OR %s GO %s", all, cond, nm);
    return (int)(pos - i) + ng;
}

/* The condition of an IF (or WHILE) whose jump to its FI, ELSE or OD label starts at line i: the NPL text and that label;
 * the MAC lines it takes, 0 when the lines are not one. a OR b OR c: each test but the last jumps on TRUE to a label of its
 * own that stands right after the last test, the start of the body; the last jumps on FALSE (stmt.inc: "a true first test
 * jumps to the body, which is the label after the tests", Y79; unit U06 TLPRI). */
static int if_head_in(R *r, size_t i, char *cond, size_t ccap, char *lab, size_t lcap, int and_ok);
static int if_head_chain(R *r, size_t i, char *cond, size_t ccap, char *lab, size_t lcap);
/* ctx.words: line i loads A, T or X from a variable, a made local or a DISP field with no index: the register's letter
 * and the operand's NPL text (vn), else 0. A pointer is loaded as "NAME" and is not such a load */
static char cond_load(R *r, size_t i, char *vn, size_t cap)
{
    const Line *l = &r->lines[i];
    const char *t;
    char base, ul[TOKCAP], nm[8];
    int off, k;
    if (!r->ctx.words || i + 1 >= r->n || l->ntok != 2 || l->indented || strlen(l->tok[0]) != 3 ||
        strncmp(l->tok[0], "LD", 2) || !strchr("ATX", l->tok[0][2]))
    {
        return 0;
    }
    t = l->tok[1];
    vn[0] = 0;
    if (mac_name(t, nm, sizeof nm) && is_var(r, nm) == 1 && strlen(nm) < cap)
    {
        snprintf(vn, cap, "%s", nm);
    }
    else if (is_genlab(t))
    {
        user_label(t, ul, sizeof ul);
        if (strlen(ul) < cap && is_var(r, ul) == 1)
        {
            snprintf(vn, cap, "%s", ul);
        }
    }
    else if (rel_operand(t, &base, &off) && (k = disp_index(r, off)) >= 0 && strlen(r->disp_nm[k]) + 2 < cap)
    {
        /* a made DISP name: bare it is B-relative, X.name X-relative (disp_scan) */
        snprintf(vn, cap, "%s%s", base == 'X' ? "X." : "", r->disp_nm[k]);
    }
    if (vn[0] && var_index(r, vn) >= 0 && r->vptr[var_index(r, vn)])
    {
        vn[0] = 0;
    }
    return vn[0] ? l->tok[0][2] : 0;
}
/* ctx.words: a load into the register the first test of the condition reads is part of the condition, as the
 * sources write it. Measured with our npl: IF X:=ECHOT><0 THEN is LDX ECHOT, JXZ; IF X:=DM11><6510 AND X><6520 is
 * LDX ,B DM11, LDT (6510, SKP ST DX UEQ, JMP, ...; IF T:=DM45 BIT 5 AND A BIT 7 is LDT ,B DM45, BSKP ONE DT 50, ...;
 * IF DM11 NBIT 2 is LDA ,B DM11, BSKP ZRO DA 20 (a BIT test of A names the variable alone: U43 TECHO
 * "IF DFLAG NBIT 5SPEC AND A NBIT 5HDUP THEN") */
static int if_head(R *r, size_t i, char *cond, size_t ccap, char *lab, size_t lcap)
{
    char vn[24], c2[160], l2[TOKCAP];
    char reg = cond_load(r, i, vn, sizeof vn);
    if (reg)
    {
        int n2 = if_head_chain(r, i + 1, c2, sizeof c2, l2, sizeof l2);
        char out[200];
        out[0] = 0;
        if (n2 > 0 && c2[0] == reg && strlen(l2) < lcap)
        {
            if (reg == 'A' && (!strncmp(c2, "A BIT ", 6) || !strncmp(c2, "A NBIT ", 7)))
            {
                snprintf(out, sizeof out, "%s%s", vn, c2 + 1);
            }
            else if ((c2[1] != ' ' && !isalpha((unsigned char)c2[1]) && !(c2[1] == ':' && c2[2] == '=')) ||
                     !strncmp(c2 + 1, " BIT ", 5) || !strncmp(c2 + 1, " NBIT ", 6))
            {
                snprintf(out, sizeof out, "%c:=%s%s", reg, vn, c2 + 1);
            }
        }
        if (out[0] && strlen(out) < ccap)
        {
            memcpy(cond, out, strlen(out) + 1);
            snprintf(lab, lcap, "%s", l2);
            return n2 + 1;
        }
    }
    return if_head_chain(r, i, cond, ccap, lab, lcap);
}
/* ctx.words: one test at line q, or a load (cond_load) then a test of that register: the test's text with the load in
 * it, as if_head writes it (round 16, U43 TBREAK "IF X:=TINFO BIT 58BIT AND CHARN BIT 7 THEN"; our npl: IF X:=TINFO BIT
 * 5 AND L1 BIT 7 THEN is LDX ,B TINFO, BSKP ONE DX 50, JMP ,0001, LDA L1, BSKP ONE DA 70, JMP ,0001). The lines taken */
static int test_load(R *r, size_t q, int on_true, char *one, size_t cap, char *lab, size_t lcap)
{
    char vn[24], c2[64], reg;
    int n = test_one(r, q, on_true, one, cap, lab, lcap);
    if (n > 0 || !r->ctx.words || !(reg = cond_load(r, q, vn, sizeof vn)))
    {
        return n;
    }
    n = test_one(r, q + 1, on_true, c2, sizeof c2, lab, lcap);
    if (n <= 0 || c2[0] != reg || strlen(c2) + strlen(vn) + 3 >= cap)
    {
        return 0;
    }
    char out[96];
    if (reg == 'A' && (!strncmp(c2, "A BIT ", 6) || !strncmp(c2, "A NBIT ", 7)))
    {
        snprintf(out, sizeof out, "%s%s", vn, c2 + 1);
    }
    else if ((c2[1] != ' ' && !isalpha((unsigned char)c2[1]) && !(c2[1] == ':' && c2[2] == '=')) ||
             !strncmp(c2 + 1, " BIT ", 5) || !strncmp(c2 + 1, " NBIT ", 6))
    {
        snprintf(out, sizeof out, "%c:=%s%s", reg, vn, c2 + 1);
    }
    else
    {
        return 0;
    }
    if (strlen(out) >= cap)
    {
        return 0;
    }
    memcpy(one, out, strlen(out) + 1);
    return n + 1;
}
static int if_head_chain(R *r, size_t i, char *cond, size_t ccap, char *lab, size_t lcap)
{
    /* an OR chain first; the AND reading only when there is none */
    int n = if_head_in(r, i, cond, ccap, lab, lcap, 0);
    if (r->ctx.words && !(n > 0 && strstr(cond, " OR ")))
    {
        char c2[160], l2[TOKCAP];
        int na = if_head_in(r, i, c2, sizeof c2, l2, sizeof l2, 1);
        if (na > n && strstr(c2, " AND ") && strlen(c2) < ccap && strlen(l2) < lcap)
        {
            snprintf(cond, ccap, "%s", c2);
            snprintf(lab, lcap, "%s", l2);
            return na;
        }
    }
    return n;
}
static int if_head_in(R *r, size_t i, char *cond, size_t ccap, char *lab, size_t lcap, int and_ok)
{
    char one[64], tl[TOKCAP] = "", l1[TOKCAP], b2[TOKCAP];
    size_t p = i;
    int n, ors = 0;
    cond[0] = 0;
    /* ctx.words: a AND b ...: two or more tests in a row that all jump on FALSE to one label, which does not stand right
     * after them (that would be an OR chain's body label). Taken only when the same lines are no OR chain (if_head below:
     * U43 TBREA's A=17 OR A=20 OR .. OR A=32, whose tests also read as an AND of jumps on FALSE to the body label, failed
     * the proof read as AND) (our npl: IF T BIT 5 AND A BIT 7 THEN is BSKP ONE DT 50, JMP ,0001, BSKP ONE DA 70,
     * JMP ,0001) */
    if (r->ctx.words && and_ok)
    {
        char la[TOKCAP], lb[TOKCAP], lq[TOKCAP];
        size_t q = i;
        int k = 0, na = test_one(r, q, 0, one, sizeof one, la, sizeof la);
        if (na > 0 && strlen(one) < ccap)
        {
            snprintf(cond, ccap, "%s", one);
            q += (size_t)na;
            k = 1;
            while (q < r->n && (na = test_load(r, q, 0, one, sizeof one, lb, sizeof lb)) > 0 && !strcmp(la, lb) &&
                   strlen(cond) + strlen(one) + 6 < ccap)
            {
                strcat(cond, " AND ");
                strcat(cond, one);
                q += (size_t)na;
                k++;
            }
            if (k >= 2 && !(q < r->n && genlab_line(&r->lines[q], lq, sizeof lq) && !strcmp(lq, la)) &&
                strlen(la) < lcap)
            {
                snprintf(lab, lcap, "%s", la);
                return (int)(q - i);
            }
            cond[0] = 0;
        }
    }
    while (p < r->n && (n = test_one(r, p, 1, one, sizeof one, l1, sizeof l1)) > 0 &&
           (!tl[0] || !strcmp(l1, tl)))
    {
        if (strlen(cond) + strlen(one) + 5 >= ccap)
        {
            return 0;
        }
        strcat(cond, one);
        strcat(cond, " OR ");
        snprintf(tl, sizeof tl, "%s", l1);
        p += (size_t)n;
        ors++;
    }
    if (p >= r->n || (n = test_one(r, p, 0, one, sizeof one, lab, lcap)) == 0)
    {
        return ors ? test_one(r, i, 0, cond, ccap, lab, lcap) : 0;
    }
    if (strlen(cond) + strlen(one) + 1 >= ccap)
    {
        return 0;
    }
    strcat(cond, one);
    p += (size_t)n;
    if (ors)
    {
        const char *g = p < r->n ? genlab_line(&r->lines[p], b2, sizeof b2) : NULL;
        if (!g || strcmp(g, tl))
        {
            return test_one(r, i, 0, cond, ccap, lab, lcap);
        }
        /* ctx.words: the IF writes the body label itself, so only the chain's own tests may name it (RMAGT 006-S3FS
         * 123226: an IF A=42 GO L3 before the chain names it too) */
        if (r->ctx.words)
        {
            int k = lab_index(r, tl);
            if (k < 0 || r->lab_refs[k] != ors)
            {
                return test_one(r, i, 0, cond, ccap, lab, lcap);
            }
        }
        p++;
    }
    return (int)(p - i);
}

/* Read the lines from *i up to the compiler label line `stop` (or )FILL when stop is NULL). */
static void block_in(R *r, size_t *i, const char *stop);

/* ctx.words: whether every line from..to that names the anonymous label lab is the jump of a test that if_head reads
 * with that label (a WHILE when lab ends a loop), read from that line or at most three lines before it (a SKP test);
 * a JMP behind a BSKP is no such test (RDISK 006-S3FS 102054), and OD writes no label for it */
static int words_refs_are_tests(R *r, const char *lab, size_t from, size_t to, int else_ok)
{
    for (size_t q = from; q <= to && q < r->n; q++)
    {
        const Line *l = &r->lines[q];
        int names = 0, ok = 0;
        for (int t = 0; t < l->ntok && t < MAXTOK; t++)
        {
            const char *s = l->tok[t][0] == '(' ? l->tok[t] + 1 : l->tok[t];
            names |= !strcmp(s, lab);
        }
        for (int e = 0; names && e < r->nelse && e < MAXLOOP; e++)
        {
            names = r->else_jmp[e] != q; /* the jump of an ELSE being read ends that ELSE part, no test */
        }
        /* else_ok 0 (the end label of a DO): NPL's ELSE jumps to its FI, which inside a DO is the word of the jump
         * back, never the word after it, so a JMP to the end label is never the jump of an ELSE (006-S3FS join
         * 157415-160067, test_nplrev.c words: read so, the jump landed one word early) */
        if (else_ok && names && l->ntok == 2 && !l->indented && !strcmp(l->tok[0], "JMP") && q + 1 < r->n)
        {
            /* the jump of an ELSE: JMP lab right before the label of an IF named only before it (IF .. THEN .. ELSE
             * .. FI, do_if_body: JMP ,m then ,n=*; U43 TECHO 000102 ends the THEN part so) */
            char ln[TOKCAP];
            int k2;
            if (genlab_line(&r->lines[q + 1], ln, sizeof ln) && (k2 = lab_index(r, ln)) >= 0 && r->lab_refs[k2] > 0 &&
                words_refs_in(r, ln, q + 1, r->n - 1) == 0)
            {
                continue;
            }
        }
        if (!names)
        {
            continue;
        }
        for (size_t b = 0; b <= 3 && b <= q && !ok; b++)
        {
            char cond[96], lb[TOKCAP];
            int nh = if_head(r, q - b, cond, sizeof cond, lb, sizeof lb);
            ok = nh > 0 && q - b + (size_t)nh > q && !strcmp(lb, lab);
        }
        if (!ok)
        {
            return 0;
        }
    }
    return 1;
}
/* ctx.words: the part read ends at the line of its end label (or of )FILL); the part around it is kept for ELSE */
static void block(R *r, size_t *i, const char *stop)
{
    size_t old = r->limit, old_outer = r->outer_limit;
    if (r->ctx.words && stop)
    {
        int k = lab_index(r, stop);
        r->outer_limit = old;
        r->limit = k >= 0 && r->lab_line[k] != (size_t)-1 ? r->lab_line[k] : old;
    }
    /* the end labels of the blocks open around this one (IF .. GO to one of them is not written, see block_in) */
    if (r->nstops < MAXLOOP)
    {
        snprintf(r->stops[r->nstops], TOKCAP, "%s", stop ? stop : "");
    }
    r->nstops++;
    block_in(r, i, stop);
    r->nstops--;
    r->limit = old;
    r->outer_limit = old_outer;
}
static void block_in(R *r, size_t *i, const char *stop)
{
    char cond[64], lab[TOKCAP], lb2[TOKCAP];
    while (*i < r->n && !r->refused)
    {
        const Line *l = &r->lines[*i];
        const char *gl = genlab_line(l, lb2, sizeof lb2);
        int nh;
        {
            /* the label of a data word declared in the head (forward_data) is no label: its line and the number after
             * it are INTEGER NAME:=n (declaration) */
            char dn[TOKCAP];
            int dv;
            if (gl && data_label(r, *i, dn, sizeof dn) && (dv = var_index(r, dn)) >= 0 && r->vfwd[dv])
            {
                gl = NULL;
            }
        }
        if (is_line(l, ")FILL"))
        {
            if (stop)
            {
                refuse(r, "compiler label", "an IF whose end label is missing", l);
            }
            return;
        }
        {
            /* ctx.words: an IF that ends at a named label: the label line stays, written as NAME: after FI */
            char nb[TOKCAP];
            const char *nl = r->ctx.words ? named_label_line(l, nb, sizeof nb) : NULL;
            if (stop && nl && !strcmp(nl, stop))
            {
                return;
            }
        }
        if (gl)
        {
            if (stop && !strcmp(gl, stop))
            {
                return; /* the caller reads the label */
            }
            /* DO (do_do): the label of the loop's start ,s is written at DO; the end label ,s+1 was taken with it and is
             * written at OD after JMP ,s (do_od). WHILE inside is a jump on FALSE to ,s+1 (do_while_body). */
            if (r->nloop < MAXLOOP)
            {
                char el[TOKCAP], sl[TOKCAP], s[64], vn[8];
                unsigned long sn = strtoul(gl + 1, NULL, 8);
                size_t j, od;
                int top, fx = 0;
                snprintf(sl, sizeof sl, "%s", gl); /* gl points into lb2, which the search below uses again */
                gl = sl;
                snprintf(el, sizeof el, ",%04lo", (sn + 1) & 0xFFFFu);
                /* the OD first: JMP ,s directly followed by ,s+1 (the labels are unique in a SUBR) */
                for (j = *i + 1; j + 1 < r->n; j++)
                {
                    const Line *m = &r->lines[j];
                    const char *nl = genlab_line(&r->lines[j + 1], lb2, sizeof lb2);
                    /* ctx.words: JNC back to the label is the OD of FOR X DO (real NPL-1896D, probes FX01-FX03 in the
                     * 006-S3FS folder, probes-round20: FOR X DO A+1 OD is ,0001=*, AAA 1, JNC ,0001, ,0002=*; X counts
                     * up by JNC). The end label after it is written by OD; in words it is there only when a WHILE names
                     * it, so with no label line after the JNC the loop has no end label that anything names */
                    if (r->ctx.words && m->ntok == 2 && !m->indented && !strcmp(m->tok[0], "JNC") &&
                        !strcmp(m->tok[1], gl))
                    {
                        int k = lab_index(r, gl);
                        if (k < 0 || r->lab_refs[k] != 1 || j >= r->limit)
                        {
                            j = r->n;
                            break;
                        }
                        if (nl)
                        {
                            int ke = lab_index(r, nl);
                            if (j + 1 > r->limit || ke < 0 || r->lab_refs[ke] > 1 ||
                                words_refs_in(r, nl, *i + 1, j) != r->lab_refs[ke] ||
                                !words_refs_are_tests(r, nl, *i + 1, j, 0))
                            {
                                j = r->n;
                                break;
                            }
                            snprintf(el, sizeof el, "%s", nl);
                            fx = 1;
                        }
                        else
                        {
                            /* no label names the loop's end: a name no line holds */
                            snprintf(el, sizeof el, ",FORX");
                            fx = 2;
                        }
                        break;
                    }
                    /* ctx.words: the labels are not numbered by a compiler, so the end label is the one that follows
                     * the jump back; the start label is named by that jump only, and the end lies inside the part */
                    if (m->ntok == 2 && !m->indented && !strcmp(m->tok[0], "JMP") && !strcmp(m->tok[1], gl) &&
                        nl && (r->ctx.words || !strcmp(nl, el)))
                    {
                        if (r->ctx.words && j > 0 && r->lines[j - 1].ntok > 0 &&
                            (!strcmp(r->lines[j - 1].tok[0], "SKP") || !strcmp(r->lines[j - 1].tok[0], "BSKP")))
                        {
                            /* a jump back behind a skip is a test, not the OD (3OUTS 025-S3IRPIT 112671) */
                            j = r->n;
                            break;
                        }
                        if (r->ctx.words)
                        {
                            /* the end label is written at OD with no jump of its own: at most one token may name
                             * it (the jump of a WHILE), else a GO or a * line would name a label the NPL text lacks */
                            int k = lab_index(r, gl), ke = lab_index(r, nl);
                            /* ... and that one token lies inside the loop (5XACT 026-S3IMPIT 132400 reads the label
                             * after its jump back with LDT I before the loop) */
                            if (k < 0 || r->lab_refs[k] != 1 || j + 1 > r->limit || ke < 0 ||
                                r->lab_refs[ke] > 1 || words_refs_in(r, nl, *i + 1, j) != r->lab_refs[ke] ||
                                !words_refs_are_tests(r, nl, *i + 1, j, 0))
                            {
                                j = r->n;
                            }
                            else
                            {
                                snprintf(el, sizeof el, "%s", nl);
                            }
                        }
                        break;
                    }
                }
                if (j + 1 >= r->n)
                {
                    if (r->ctx.words)
                    {
                        /* no DO: the anonymous label is a user label */
                        char ul[TOKCAP];
                        user_label(gl, ul, sizeof ul);
                        snprintf(s, sizeof s, "%s:", ul);
                        stmt(r, s);
                        r->lines_npl++;
                        (*i)++;
                        continue;
                    }
                    refuse(r, "compiler label", "a label of the compiler that starts no DO", l);
                    return;
                }
                od = j;
                /* FOR V DO (do_for, a variable and DO): the OD is MIN V, JMP ,s, ,s+1 (do_od) */
                if (fx)
                {
                    snprintf(s, sizeof s, "FOR X DO");
                }
                else if (od > *i + 1 && r->lines[od - 1].ntok == 2 && !r->lines[od - 1].indented &&
                    !strcmp(r->lines[od - 1].tok[0], "MIN") &&
                    mac_name(r->lines[od - 1].tok[1], vn, sizeof vn) && is_var(r, vn))
                {
                    od--;
                    snprintf(s, sizeof s, "FOR %s DO", vn);
                }
                else
                {
                    snprintf(s, sizeof s, "DO");
                }
                top = r->nloop++;
                snprintf(r->loop_sl[top], TOKCAP, "%s", gl);
                snprintf(r->loop_el[top], TOKCAP, "%s", el);
                r->loop_od[top] = od;
                stmt(r, s);
                r->lines_npl++;
                (*i)++;
                block(r, i, el);
                if (r->refused)
                {
                    return;
                }
                if (*i != od)
                {
                    refuse(r, "compiler label", "a loop whose body does not end at its OD", l);
                    return;
                }
                r->lines_npl += (int)(j + (fx == 2 ? 1 : 2) - od);
                *i = j + (fx == 2 ? 1 : 2);
                r->nloop--;
                stmt(r, "OD");
                continue;
            }
            refuse(r, "compiler label", "a label of the compiler that ends no IF", l);
            return;
        }
        /* the OD of the innermost loop (found by the loop above): the loop reads it */
        if (r->nloop && *i == r->loop_od[r->nloop - 1])
        {
            if (stop && strcmp(stop, r->loop_el[r->nloop - 1]))
            {
                refuse(r, "compiler label", "an OD inside an IF of its loop", l);
            }
            return;
        }
        if (l->len == 0)
        {
            refuse(r, "structure", "a blank line inside a SUBR", l);
            return;
        }
        /* IF cond GO NAME: a test that jumps on TRUE straight to the user label, then a label of the compiler that nothing
         * jumps to (the IF's own end label is still written; unit U06 TLPRI "IF XRG=0 GO CRTACT": JAZ CRTAC, ,0002=*) */
        if (r->ctx.words)
        {
            char s[300];
            int no = or_go(r, *i, s, sizeof s);
            if (no > 0)
            {
                stmt(r, s);
                r->lines_npl += no;
                *i += (size_t)no;
                continue;
            }
        }
        nh = if_head(r, *i, cond, sizeof cond, lab, sizeof lab);
        /* ctx.words: a test whose anonymous label cannot end an IF here (used elsewhere too, behind, or past the end
         * of the part) is IF cond GO Lnnnn: the same test read as a jump on TRUE, no label of the compiler after it */
        if (r->ctx.words && nh && !(r->nloop && !strcmp(lab, r->loop_el[r->nloop - 1])) &&
            !words_struct_label(r, lab, *i))
        {
            nh = 0;
        }
        if (r->ctx.words && !nh)
        {
            int ng;
            r->user_target = 1;
            r->go_far = 0;
            ng = test_one(r, *i, 1, cond, sizeof cond, lab, sizeof lab);
            r->user_target = 0;
            /* the end label of an open loop is written by OD with no name of its own: IF .. GO to it would name a label
             * the NPL text lacks (J24 STSLI: IF X>>=L21 GO L13 failed the proof); the lines stay * lines */
            for (int k = 0; ng > 0 && k < r->nloop; k++)
            {
                if (!strcmp(lab, r->loop_el[k]))
                {
                    ng = 0;
                }
            }
            /* ... nor to the end label of a block open around it: that IF consumes the label at its FI, so the GO would
             * name a label the text lacks (J17 ICHAI: IF A>>=44 GO L4 inside IF .. THEN whose end is ,0004). The test is
             * read again from its next line, as an IF of its own (T:=44, IF T>>A THEN) */
            /* Only the innermost open block counts: a test that jumps to the end of an OUTER block is IF .. GO, and the
             * label is written after the FIs (real NPL-1896D, probe RP04 in the 006-S3FS measurement folder,
             * probes-round12: IF A=0 GO L6 inside two IFs that end at L6's word gives JAZ L6). */
            if (ng > 0 && r->nstops > 0 && r->nstops <= MAXLOOP && !strcmp(lab, r->stops[r->nstops - 1]))
            {
                ng = 0;
            }
            if (ng > 0)
            {
                char s[96], nm[8];
                if (is_genlab(lab))
                {
                    user_label(lab, nm, sizeof nm);
                }
                else if (r->go_far)
                {
                    /* JMP I (NAME: GO FAR NAME gives that jump to any name (probes SN02, SN03) */
                    if (!mac_name(lab, nm, sizeof nm))
                    {
                        nm[0] = 0;
                    }
                }
                else if (!mac_name(lab, nm, sizeof nm) ||
                         (r->ctx.subr_names && name_in_list(r->ctx.subr_names, nm)))
                {
                    /* GO to an entry of the SUBR is a far jump, JMP I (NAME (stmt.inc "U06 JMP I (CVCAL"), not the
                     * P-relative jump of the words (U43 GETBIT: IF .. GO GETBIT failed the proof) */
                    nm[0] = 0;
                }
                if (nm[0])
                {
                    /* the end label of an outer open block: its FI must write the label as NAME: (RP04 above) */
                    for (int k = 0; k < r->nstops && k < MAXLOOP; k++)
                    {
                        if (!strcmp(lab, r->stops[k]) && r->nstar_labs < MAXDONE)
                        {
                            snprintf(r->star_labs[r->nstar_labs++], TOKCAP, "%s", lab);
                            break;
                        }
                    }
                    snprintf(s, sizeof s, "IF %s GO %s%s", cond, r->go_far ? "FAR " : "", nm);
                    stmt(r, s);
                    r->lines_npl += ng;
                    *i += (size_t)ng;
                    continue;
                }
            }
        }
        if (!r->ctx.words)
        {
            int ng;
            r->user_target = 1;
            ng = test_one(r, *i, 1, cond, sizeof cond, lab, sizeof lab);
            r->user_target = 0;
            if (ng > 0 && !is_genlab(lab) && *i + (size_t)ng < r->n &&
                genlab_line(&r->lines[*i + (size_t)ng], lb2, sizeof lb2))
            {
                char s[96], nm[8];
                if (mac_name(lab, nm, sizeof nm))
                {
                    snprintf(s, sizeof s, "IF %s GO %s", cond, nm);
                    stmt(r, s);
                    r->lines_npl += ng + 1;
                    *i += (size_t)ng + 1;
                    continue;
                }
            }
        }
        if (!r->ctx.words)
        {
            nh = if_head(r, *i, cond, sizeof cond, lab, sizeof lab);
        }
        if (nh && r->nloop && !strcmp(lab, r->loop_el[r->nloop - 1]))
        {
            /* a jump on FALSE to the end of the innermost loop: WHILE (do_while_body, the same forms as IF) */
            char s[96];
            snprintf(s, sizeof s, "WHILE %s", cond);
            stmt(r, s);
            r->lines_npl += nh;
            *i += (size_t)nh;
            continue;
        }
        if (nh)
        {
            char s[96];
            snprintf(s, sizeof s, "IF %s THEN", cond);
            stmt(r, s);
            r->lines_npl += nh;
            /* the THEN part (and an ELSE part, below), up to the label that ends the IF */
            size_t head = *i;
            *i += (size_t)nh;
            block(r, i, lab);
            if (r->refused)
            {
                return;
            }
            /* the label line that ends the IF (or its ELSE part); a named one stays for one_line (NAME:) */
            if (*i < r->n && genlab_line(&r->lines[*i], lb2, sizeof lb2) && !(stop && !strcmp(lb2, stop)))
            {
                int go = 0;
                (*i)++;
                r->lines_npl++;
                /* ctx.words: a plain jump inside the IF to this label that is no ELSE jump was written GO Ln; the label
                 * is then written after FI, at the same word (U45 CLE5S: GO L14 inside an IF ending at ,0014 failed
                 * the proof) */
                for (size_t q = head; r->ctx.words && !go && q + 1 < *i; q++)
                {
                    const Line *jl = &r->lines[q];
                    /* a JMP behind a skip is the jump of a test, not a GO */
                    if (jl->ntok == 2 && !jl->indented && !strcmp(jl->tok[0], "JMP") && !strcmp(jl->tok[1], lb2) &&
                        !(q > 0 && r->lines[q - 1].ntok >= 1 && (!strcmp(r->lines[q - 1].tok[0], "SKP") ||
                                                                 !strcmp(r->lines[q - 1].tok[0], "BSKP"))))
                    {
                        go = 1;
                        for (int e = 0; e < r->ndone && e < MAXDONE; e++)
                        {
                            go &= r->else_done[e] != q;
                        }
                    }
                }
                /* ... and so is a label a * line inside the IF names (006-S3FS RV1 026706: *JAP L6 inside an IF of the
                 * ELSE part; without the label line the jump assembled as 130000) */
                for (int e = 0; r->ctx.words && !go && e < r->nstar_labs && e < MAXDONE; e++)
                {
                    go = !strcmp(r->star_labs[e], lb2);
                }
                stmt(r, "FI");
                if (go)
                {
                    char ul[TOKCAP], s2[TOKCAP + 2];
                    user_label(lb2, ul, sizeof ul);
                    snprintf(s2, sizeof s2, "%s:", ul);
                    stmt(r, s2);
                }
                continue;
            }
            stmt(r, "FI");
            continue;
        }
        /* ELSE (C02): the THEN part ends with JMP ,m directly followed by the label ,n of the IF; the ELSE part runs up
         * to ,m. It returns at ,m, which the IF above steps over as the end of the IF. */
        if (stop && l->ntok == 2 && !l->indented && !strcmp(l->tok[0], "JMP") &&
            is_genlab(l->tok[1]) && *i + 1 < r->n)
        {
            const char *nl = genlab_line(&r->lines[*i + 1], lb2, sizeof lb2);
            /* ctx.words: ,m is named by this jump only and lies inside the part around the IF */
            int k = r->ctx.words ? lab_index(r, l->tok[1]) : -1;
            int ok = !r->ctx.words || (k >= 0 && r->lab_line[k] != (size_t)-1 && r->lab_line[k] > *i + 1 &&
                                       r->lab_line[k] <= r->outer_limit);
            size_t at = *i;
            if (ok && r->ctx.words && r->lab_refs[k] != 1)
            {
                /* ,m also ends IFs: those of the ELSE part, and those open around this IF that end at the same word
                 * (our npl writes their labels ,0005 ,0004 ,0001 at one word; U43 TECHO 000102). Every other name of
                 * it must be a test, none after it, and one before this jump only from an IF open around it */
                int open = 0;
                for (int s2 = 0; s2 < r->nstops && s2 < MAXLOOP; s2++)
                {
                    open |= !strcmp(r->stops[s2], l->tok[1]);
                }
                ok = r->nelse < MAXLOOP && (open || words_refs_in(r, l->tok[1], 0, at - 1) == 0) &&
                     words_refs_in(r, l->tok[1], 0, r->lab_line[k]) == r->lab_refs[k];
                if (ok)
                {
                    r->else_jmp[r->nelse++] = at;
                    ok = words_refs_are_tests(r, l->tok[1], 0, r->lab_line[k], 1);
                    r->nelse--;
                }
            }
            if (nl && !strcmp(nl, stop) && ok)
            {
                char m[TOKCAP];
                snprintf(m, sizeof m, "%s", l->tok[1]);
                *i += 2; /* the JMP and the label of the IF */
                r->lines_npl += 2;
                stmt(r, "ELSE");
                if (r->ctx.words && r->ndone < MAXDONE)
                {
                    r->else_done[r->ndone++] = at;
                }
                if (r->ctx.words && r->nelse < MAXLOOP)
                {
                    r->else_jmp[r->nelse++] = at;
                    block(r, i, m);
                    r->nelse--;
                }
                else
                {
                    block(r, i, m);
                }
                return;
            }
        }
        {
            int used = one_line(r, *i);
            if (used > 0)
            {
                r->lines_npl += used;
                *i += (size_t)used;
                continue;
            }
        }
        star_line(r, l);
        (*i)++;
    }
    if (!r->refused)
    {
        refuse(r, "structure", "the text ends inside a SUBR", NULL);
    }
}

/* the whole text: SUBRs, then the end lines */
static void unit(R *r)
{
    size_t i = 0;
    /* the end: %, )LINE, %, then a form feed with no newline (A01.mac ends "%\n)LINE\n%\n\f") */
    if (r->n > 0 && is_line(&r->lines[r->n - 1], "\f"))
    {
        r->n--;
    }
    else
    {
        refuse(r, "structure", "the text does not end with a form feed", NULL);
        return;
    }
    if (r->n < 3 || !is_line(&r->lines[r->n - 3], "%") || !is_line(&r->lines[r->n - 2], ")LINE") ||
        !is_line(&r->lines[r->n - 1], "%"))
    {
        refuse(r, "structure", "the text does not end with %, )LINE, %", NULL);
        return;
    }
    r->n -= 3;
    /* the object text starts with one empty line (npl.c: "the real compiler starts its object text with an empty line") */
    if (r->n == 0 || r->lines[0].len != 0)
    {
        refuse(r, "structure", "the text does not start with an empty line", NULL);
        return;
    }
    i = 1;
    /* the declarations outside every SUBR, as many lines as the caller says (the MAC text has no mark where a SUBR starts) */
    while (i < 1 + r->ctx.outside_lines && !r->refused)
    {
        int used;
        /* ctx.words: NAME=octal, a name from the symbol list with its value: the same line as a `*` line */
        if (r->ctx.words && i < r->n && !r->lines[i].indented && r->lines[i].ntok == 1)
        {
            const char *eq = strchr(r->lines[i].tok[0], '=');
            char nm[TOKCAP];
            if (eq && (size_t)(eq - r->lines[i].tok[0]) < sizeof nm && is_octal(eq + 1))
            {
                memcpy(nm, r->lines[i].tok[0], (size_t)(eq - r->lines[i].tok[0]));
                nm[eq - r->lines[i].tok[0]] = 0;
                if (is_name(nm))
                {
                    put(r, "*");
                    put(r, r->lines[i].tok[0]);
                    put(r, "\n");
                    i++;
                    continue;
                }
            }
        }
        used = i < r->n ? declaration(r, i) : 0;
        if (used <= 0 || i + (size_t)used > 1 + r->ctx.outside_lines)
        {
            refuse(r, "outside text", "a line outside the SUBRs that is no declaration",
                   i < r->n ? &r->lines[i] : NULL);
            return;
        }
        r->lines_npl += used;
        i += (size_t)used;
    }
    r->nglobal = r->nvars;
    /* the entries of other SUBRs: a SUBR that only names them, one )FILL line per group */
    for (size_t e = 0; e < r->ctx.nentries && !r->refused; e += NPL_REV_ENTRY_GROUP)
    {
        char s[96];
        size_t len = 0;
        len += (size_t)snprintf(s, sizeof s, "SUBR ");
        for (size_t k = e; k < r->ctx.nentries && k < e + NPL_REV_ENTRY_GROUP; k++)
        {
            const char *nm = r->ctx.entries[k];
            if (!is_name(nm) || r->nentries >= MAXVARS || len + strlen(nm) + 2 >= sizeof s)
            {
                refuse(r, "outside text", "an entry name the caller gave is no NPL name", NULL);
                return;
            }
            len += (size_t)snprintf(s + len, sizeof s - len, "%s%s", k > e ? "," : "", nm);
            snprintf(r->entries[r->nentries++], sizeof r->entries[0], "%s", nm);
        }
        if (i >= r->n || !is_line(&r->lines[i], ")FILL"))
        {
            refuse(r, "outside text", "no )FILL line for the entries of other SUBRs",
                   i < r->n ? &r->lines[i] : NULL);
            return;
        }
        stmt(r, s);
        stmt(r, "RBUS");
        r->lines_npl++;
        i++;
    }
    /* then the SUBRs one after the other, each up to its )FILL and )KILL lines */
    while (i < r->n && !r->refused)
    {
        char s[SUBR_LINE_MAX + 1];
        r->nvars = r->nglobal;
        r->nloop = 0;
        r->nsubr++;
        /* the routine's name is not in the MAC text: the caller's, else one is made up (reverse-npl.md section 3) */
        if (r->nsubr == 1 && r->ctx.subr_names)
        {
            /* the whole name list, never cut: s holds 63 characters, and a cut list loses entries the rest of
             * npl-rev still treats as names of this SUBR (006-S3FS MDLFI: 19 names, 9 lost). The line our npl and
             * the real NPL-1896D read is at most 126 characters ("TOO LONG INPUT LINE", npl.c); a longer list is
             * written over lines between @ICR and @CR; (subr_over_lines) */
            if (strlen(r->ctx.subr_names) + 5 > SUBR_LINE_MAX)
            {
                if (!subr_over_lines(r, r->ctx.subr_names))
                {
                    refuse(r, "names", "a SUBR name longer than one line", NULL);
                    break;
                }
                s[0] = 0;
            }
            else
            {
                snprintf(s, sizeof s, "SUBR %s", r->ctx.subr_names);
            }
        }
        else
        {
            snprintf(s, sizeof s, "SUBR RV%d", r->nsubr);
        }
        if (s[0])
        {
            stmt(r, s);
        }
        if (r->ctx.words)
        {
            size_t f = i;
            while (f < r->n && !is_line(&r->lines[f], ")FILL"))
            {
                f++;
            }
            r->limit = f;
            r->outer_limit = f;
            forward_data(r, i, f);
            disp_scan(r, i, f);
        }
        block(r, &i, NULL);
        if (r->refused)
        {
            return;
        }
        i++; /* )FILL */
        stmt(r, "RBUS");
        while (i < r->n && r->lines[i].len > 6 && !memcmp(r->lines[i].text, ")KILL ", 6))
        {
            i++; /* the compiler writes the )KILL lines again from the names it entered */
        }
    }
}

int npl_reverse(const char *mac, size_t len, npl_rev_result *out)
{
    return npl_reverse_ctx(mac, len, NULL, out);
}

int npl_reverse_ctx(const char *mac, size_t len, const npl_rev_ctx *ctx, npl_rev_result *out)
{
    R *r = (R *)calloc(1, sizeof(R));
    int rc;
    memset(out, 0, sizeof *out);
    if (!r)
    {
        return -1;
    }
    if (ctx)
    {
        r->ctx = *ctx;
    }
    if (split_lines(r, mac, len) < 0)
    {
        free(r->lines);
        free(r);
        return -1;
    }
    if (r->ctx.words)
    {
        scan_labels(r);
    }
    unit(r);
    if (r->oom)
    {
        free(r->lines);
        free(r->out);
        free(r);
        return -1;
    }
    if (!r->refused)
    {
        /* the proof: compiled again, the same MAC text */
        npl_result b;
        int crc = npl_compile(r->out ? r->out : "", r->out_len, &b);
        if (crc < 0)
        {
            r->oom = 1;
        }
        else if (crc != 0)
        {
            /* the first message and the NPL line it is on, so that the reason says what to fix */
            char why[128];
            const char *src = r->out ? r->out : "";
            int ln = b.ndiags > 0 ? b.diags[0].line : 0;
            const char *at = src;
            for (int q = 1; q < ln && at; q++)
            {
                at = strchr(at, '\n');
                at = at ? at + 1 : NULL;
            }
            size_t ll = at ? strcspn(at, "\n") : 0;
            snprintf(why, sizeof why, "the NPL text has compile errors (%.30s, line \"%.*s\")",
                     b.ndiags > 0 ? b.diags[0].classic : "?", (int)(ll > 40 ? 40 : ll), at ? at : "");
            refuse(r, "round trip", why, NULL);
        }
        else if (r->ctx.words)
        {
            /* the words are compared by the caller (tools/npl/disk-reverse.py): the compiler writes its own labels */
        }
        else if (b.mac_len != len || memcmp(b.mac, mac, len) != 0)
        {
            size_t k = 0, line = 1;
            while (k < len && k < b.mac_len && b.mac[k] == mac[k])
            {
                if (mac[k] == '\n')
                {
                    line++;
                }
                k++;
            }
            {
                char d[64];
                snprintf(d, sizeof d, "the NPL text gives other MAC text from line %zu", line);
                refuse(r, "round trip", d, line - 1 < r->n ? &r->lines[line - 1] : NULL);
            }
        }
        npl_result_free(&b);
    }
    if (r->oom)
    {
        free(r->lines);
        free(r->out);
        free(r);
        return -1;
    }
    out->lines_npl = r->lines_npl;
    out->lines_star = r->lines_star;
    if (r->refused)
    {
        out->refused = 1;
        snprintf(out->reason, sizeof out->reason, "%s", r->reason);
        free(r->out);
        rc = 1;
    }
    else
    {
        out->npl = r->out ? r->out : (char *)calloc(1, 1);
        out->npl_len = r->out_len;
        rc = out->npl ? 0 : -1;
    }
    free(r->lines);
    free(r);
    return rc;
}

void npl_rev_free(npl_rev_result *r)
{
    free(r->npl);
    r->npl = NULL;
    r->npl_len = 0;
}
