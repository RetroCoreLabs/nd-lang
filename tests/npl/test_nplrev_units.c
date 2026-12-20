/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* test_nplrev_units.c - the surviving SINTRAN NPL units as round trips of reverse NPL (docs/plan-npl-mac-editor.md,
 * "Reverse NPL" step 2; results in docs/measurements/npl-reverse-sintran-units-2026-12-19.md).
 *
 * The units live outside the repository: NPL_UNITS_DIR (default $HOME/npl-work) with units/U01.npl .. U45.npl and
 * junits/J01.npl .. J25.npl. When neither folder is there the test says NOT RUN and exits 77 (ctest: skipped), never passed.
 *
 * Per unit: our compiler writes the MAC text. Per ROUTINE (a SUBR .. RBUS body of the symbol records):
 *  - a routine with a compile error in its lines is not reversed ("source error": owner 2026-10-14, no matching of what the
 *    compiler does after an error);
 *  - else a MAC text of its own is made: the global variables of the unit declared by our compiler (INTEGER/DOUBLE/TRIPLE,
 *    from the symbol records), then the routine's MAC lines exactly as the unit's compile wrote them, its )FILL and )KILL
 *    lines, and the end lines. The generated labels start again at every RBUS (npl.c, measured J17), so the routine's text
 *    stands alone unchanged. npl_reverse_ctx reverses it; the result is compiled again here and must give the same MAC text
 *    byte for byte - a difference is a FAILURE (npl-rev proves itself, so it must never happen). Equal MAC text is equal
 *    input to the assembler, so the words are equal too; the words are not assembled here.
 *  - closeness: the routine's original source lines and the generated lines, both without % comments, blank lines and
 *    repeated blanks; the share of original lines found unchanged in order (longest common subsequence).
 * NPLREV_UNITS_OUT=DIR writes DIR/units.txt (a line per unit), DIR/refused.txt (every refused routine with its reason) and
 * DIR/worst.txt (the 10 least close reversed routines, original and generated with the lines not shared marked) and
 * DIR/routines.jsonl (a JSON record per routine: unit, names, unit lines, status, reason, closeness and the NPL text).
 */
#include "npl.h"
#include "nplrev.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXKINDS 32
#define NWORST 10
#define MAXENT 256

#ifndef NPL_PRELUDE_DIR
#error "NPL_PRELUDE_DIR must be defined by the build"
#endif
/* the version whose prelude is used: L07 for the s3vs-4 units (their listing is version L); for the J units see the results page */
#define NPL_PRELUDE_U "prelude-L07.json"
#define NPL_PRELUDE_J "prelude-L07.json"

static int g_fail;
static FILE *g_ref, *g_units, *g_jsonl;
/* NPLREV_UNITS_OUT=DIR also writes DIR/corpus.jsonl: for every routine that compiles without an error, one record per
 * source line - the unit, the routine, the line number, the line as written and the MAC lines our compiler made from it
 * (the line map). The corpus of the words-to-NPL table (docs/measurements/npl-decompile-corpus-2026-12-20.md). */
static FILE *g_corpus;
static const char *g_outdir; /* NPLREV_UNITS_OUT, or NULL */

/* a text as a JSON string */
static void json_put(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++)
    {
        unsigned char ch = (unsigned char)*s;
        if (ch == '"' || ch == '\\')
        {
            fputc('\\', f);
            fputc(ch, f);
        }
        else if (ch == '\n')
        {
            fputs("\\n", f);
        }
        else if (ch < 0x20 || ch > 0x7E)
        {
            fprintf(f, "\\u%04x", ch);
        }
        else
        {
            fputc(ch, f);
        }
    }
    fputc('"', f);
}

typedef struct
{
    char kind[120];
    int n;
} Kind;
static Kind g_kinds[MAXKINDS];
static int g_nk;

typedef struct
{
    double share;
    char unit[16], name[64];
    char *orig, *gen; /* the normalised texts */
} Worst;
static Worst g_worst[NWORST];
static int g_nworst;

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *b = NULL;
    size_t cap = 0, n = 0;
    if (!f)
    {
        return NULL;
    }
    for (;;)
    {
        size_t got;
        if (n + 4097 > cap)
        {
            char *nb;
            cap = cap ? cap * 2 : 65536;
            nb = (char *)realloc(b, cap);
            if (!nb)
            {
                free(b);
                fclose(f);
                return NULL;
            }
            b = nb;
        }
        got = fread(b + n, 1, 4096, f);
        n += got;
        if (got < 4096)
        {
            break;
        }
    }
    fclose(f);
    b[n] = 0;
    *len = n;
    return b;
}

static char *dup_text(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = (char *)malloc(n);
    if (!d)
    {
        exit(2);
    }
    memcpy(d, s, n);
    return d;
}

static void count_kind(const char *reason)
{
    size_t c = strcspn(reason, ":");
    char kind[120];
    int j;
    if (c >= sizeof kind)
    {
        c = sizeof kind - 1;
    }
    memcpy(kind, reason, c);
    kind[c] = 0;
    for (j = 0; j < g_nk && strcmp(g_kinds[j].kind, kind); j++)
    {
    }
    if (j == g_nk && g_nk < MAXKINDS)
    {
        snprintf(g_kinds[g_nk].kind, sizeof g_kinds[0].kind, "%s", kind);
        g_kinds[g_nk++].n = 0;
    }
    if (j < g_nk)
    {
        g_kinds[j].n++;
    }
}

/* ------------------------------------------------------------------ text helpers */
typedef struct
{
    char *p;
    size_t n, cap;
} Buf;
static void bput(Buf *b, const char *s, size_t n)
{
    /* b->n + n + 1 must not wrap round to a small number, or nothing is grown before the copy
     * (GCC -O3 on Windows refused the copy for that reason: stringop-overflow) */
    if (n > SIZE_MAX - b->n - 1)
    {
        fprintf(stderr, "buffer too large\n");
        exit(2);
    }
    if (b->n + n + 1 > b->cap)
    {
        size_t cap = b->cap ? b->cap : 4096;
        char *nb;
        while (cap < b->n + n + 1)
        {
            cap *= 2;
        }
        nb = (char *)realloc(b->p, cap);
        if (!nb)
        {
            fprintf(stderr, "out of memory\n");
            exit(2);
        }
        b->p = nb;
        b->cap = cap;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}
static void bstr(Buf *b, const char *s)
{
    bput(b, s, strlen(s));
}

/* the start of every line of a text; returns the count (the last line may lack its newline) */
static size_t line_starts(const char *t, size_t len, size_t **out)
{
    size_t n = 0, cap = 1024;
    size_t *v = (size_t *)malloc(cap * sizeof *v);
    if (!v)
    {
        exit(2);
    }
    for (size_t i = 0; i < len;)
    {
        if (n + 2 > cap)
        {
            cap *= 2;
            v = (size_t *)realloc(v, cap * sizeof *v);
            if (!v)
            {
                exit(2);
            }
        }
        v[n++] = i;
        while (i < len && t[i] != '\n')
        {
            i++;
        }
        i++;
    }
    v[n] = len + 1; /* one past the end, so line k runs from v[k] to v[k+1]-1 */
    *out = v;
    return n;
}

/* One source line for the closeness measure: the % comment dropped (a % outside '...' and "..." starts a comment to the end
 * of the line, npl.c lexer), blanks run together, leading and trailing blanks dropped. */
static void norm_one(const char *s, size_t n, Buf *out)
{
    char q = 0;
    int blank = 0;
    size_t start = out->n;
    for (size_t i = 0; i < n; i++)
    {
        char c = s[i];
        if (c == '\r' || c == '\f')
        {
            continue;
        }
        if (!q && c == '%')
        {
            break;
        }
        if (q && c == q)
        {
            q = 0;
        }
        else if (!q && (c == '\'' || c == '"'))
        {
            q = c;
        }
        if (c == ' ' || c == '\t')
        {
            blank = 1;
            continue;
        }
        if (blank && out->n > start)
        {
            bput(out, " ", 1);
        }
        blank = 0;
        bput(out, &c, 1);
    }
    if (out->n > start)
    {
        bput(out, "\n", 1);
    }
}

/* One source line as statements, one per output line, so that "L1: A:=1; T:=2" and the generated "L1:" "A:=1" "T:=2" compare
 * line for line: split at ; outside quotes, a label "NAME:" (not ":=") on its own; from a * on, the rest of the line is one
 * MAC line (the compiler takes it to the end of the line). */
static void norm_line(const char *s, size_t n, Buf *out)
{
    Buf one = {0};
    char *p;
    norm_one(s, n, &one);
    p = one.p;
    while (p && *p && *p != '\n')
    {
        char *e = p, q = 0;
        while (*p == ' ')
        {
            p++;
        }
        if (*p == '*')
        {
            /* a * line runs to the newline, or to the end when the last line has none */
            e = strchr(p, '\n');
            if (!e)
            {
                e = p + strlen(p);
            }
            bput(out, p, (size_t)(e - p));
            bput(out, "\n", 1);
            break;
        }
        /* a label in front */
        for (e = p; (*e >= 'A' && *e <= 'Z') || (*e >= '0' && *e <= '9') || *e == '.'; e++)
        {
        }
        if (e > p && *e == ':' && e[1] != '=')
        {
            bput(out, p, (size_t)(e - p + 1));
            bput(out, "\n", 1);
            p = e + 1;
            continue;
        }
        for (e = p; *e && *e != '\n' && (q || *e != ';'); e++)
        {
            if (q && *e == q)
            {
                q = 0;
            }
            else if (!q && (*e == '\'' || *e == '"'))
            {
                q = *e;
            }
        }
        {
            char *t = e;
            while (t > p && t[-1] == ' ')
            {
                t--;
            }
            if (t > p)
            {
                bput(out, p, (size_t)(t - p));
                bput(out, "\n", 1);
            }
        }
        p = *e == ';' ? e + 1 : e;
    }
    free(one.p);
}

/* the lines of a normalised text as an array of pointers into it (newlines made 0) */
static size_t split_norm(char *t, char ***out)
{
    size_t n = 0, cap = 64;
    char **v = (char **)malloc(cap * sizeof *v);
    if (!v)
    {
        exit(2);
    }
    for (char *p = t; p && *p;)
    {
        char *e = strchr(p, '\n');
        if (n == cap)
        {
            cap *= 2;
            v = (char **)realloc(v, cap * sizeof *v);
            if (!v)
            {
                exit(2);
            }
        }
        v[n++] = p;
        if (!e)
        {
            break;
        }
        *e = 0;
        p = e + 1;
    }
    *out = v;
    return n;
}

/* longest common subsequence of two line lists; keep[i] = 1 for the lines of a in it, keepb the same for b */
static size_t lcs(char **a, size_t na, char **b, size_t nb, char *keepa, char *keepb)
{
    size_t w = nb + 1, k;
    unsigned *t = (unsigned *)calloc((na + 1) * w, sizeof *t);
    size_t i, j;
    if (!t)
    {
        exit(2);
    }
    for (i = na; i-- > 0;)
    {
        for (j = nb; j-- > 0;)
        {
            if (!strcmp(a[i], b[j]))
            {
                t[i * w + j] = t[(i + 1) * w + j + 1] + 1;
            }
            else
            {
                unsigned x = t[(i + 1) * w + j], y = t[i * w + j + 1];
                t[i * w + j] = x > y ? x : y;
            }
        }
    }
    k = t[0];
    memset(keepa, 0, na);
    memset(keepb, 0, nb);
    for (i = 0, j = 0; i < na && j < nb;)
    {
        if (!strcmp(a[i], b[j]))
        {
            keepa[i++] = 1;
            keepb[j++] = 1;
        }
        else if (t[(i + 1) * w + j] >= t[i * w + j + 1])
        {
            i++;
        }
        else
        {
            j++;
        }
    }
    free(t);
    return k;
}

static void keep_worst(double share, const char *unit, const char *name, const char *orig,
                       const char *gen)
{
    int at = g_nworst;
    if (g_nworst == NWORST)
    {
        at = 0;
        for (int i = 1; i < NWORST; i++)
        {
            if (g_worst[i].share > g_worst[at].share)
            {
                at = i;
            }
        }
        if (g_worst[at].share <= share)
        {
            return;
        }
        free(g_worst[at].orig);
        free(g_worst[at].gen);
    }
    else
    {
        g_nworst++;
    }
    g_worst[at].share = share;
    snprintf(g_worst[at].unit, sizeof g_worst[at].unit, "%s", unit);
    snprintf(g_worst[at].name, sizeof g_worst[at].name, "%s", name);
    g_worst[at].orig = dup_text(orig);
    g_worst[at].gen = dup_text(gen);
}

/* ------------------------------------------------------------------ the prelude of a version */
/* The prelude files of the kernel matcher (docs/measurements/npl-kernel-match-2026-12-19/prelude-<v>.json, format on
 * docs/measurements/npl-kernel-match-sample-2026-12-19.md): units.<unit>.lines replace the unit's first lines one for one,
 * the stand-in INTEGER lines becoming the declarations the version's symbol list gives. g_prelude is the file's text for
 * the units being read, or NULL for the units as they are. */
static char *g_prelude;

/* one JSON string at *p (after its opening quote) into out; 0 at a form this reader does not take */
static int json_string(const char **p, Buf *out)
{
    const char *s = *p;
    while (*s && *s != '"')
    {
        char ch = *s++;
        if (ch == '\\')
        {
            char e = *s++;
            if (e == 'u')
            {
                /* \u00XX only: the prelude lines are ASCII */
                char hex[5] = {0};
                unsigned v;
                for (int k = 0; k < 4; k++)
                {
                    if (!s[k])
                    {
                        return 0;
                    }
                    hex[k] = s[k];
                }
                v = (unsigned)strtoul(hex, NULL, 16);
                if (v > 0x7F)
                {
                    return 0;
                }
                ch = (char)v;
                s += 4;
            }
            else
            {
                ch = e == 'n' ? '\n' : e == 't' ? '\t' : e == '"' || e == '\\' || e == '/' ? e : 0;
                if (!ch)
                {
                    return 0;
                }
            }
        }
        bput(out, &ch, 1);
    }
    if (*s != '"')
    {
        return 0;
    }
    *p = s + 1;
    return 1;
}

/* The unit's text with its first lines replaced by the prelude's lines. Returns a new text (the caller frees it) and sets
 * *n_pre to the number of lines replaced; NULL with *n_pre 0 when the prelude has no entry for the unit; NULL with
 * *n_pre -1 when the entry cannot be read or the unit is shorter than it. */
static char *apply_prelude(const char *src, size_t slen, const char *unit, size_t *out_len, int *n_pre)
{
    char key[32];
    const char *u, *p, *s = src, *end = src + slen;
    Buf out = {0};
    int n = 0;
    *n_pre = 0;
    snprintf(key, sizeof key, "\"%s\": {", unit);
    if (!g_prelude || !(u = strstr(g_prelude, key)) || !(p = strstr(u, "\"lines\": [")))
    {
        return NULL;
    }
    p += strlen("\"lines\": [");
    for (;;)
    {
        while (*p == ' ' || *p == '\n' || *p == '\r' || *p == ',')
        {
            p++;
        }
        if (*p == ']')
        {
            break;
        }
        p++; /* the opening quote */
        if (p[-1] != '"' || !json_string(&p, &out))
        {
            free(out.p);
            *n_pre = -1;
            return NULL;
        }
        bput(&out, "\n", 1);
        /* the unit's line it replaces */
        while (s < end && *s != '\n')
        {
            s++;
        }
        if (s >= end)
        {
            free(out.p);
            *n_pre = -1;
            return NULL;
        }
        s++;
        n++;
    }
    bput(&out, s, (size_t)(end - s));
    *n_pre = n;
    *out_len = out.n;
    return out.p;
}

/* The unit's text with the listing quote taken off the lines units.<unit>.listing_quotes_removed of the prelude names
 * (1-based unit lines). The kernel matcher (kernel-match.py strip_listing_quotes, eleventh run) compiles the J units so:
 * the version J listings put a quote in front of the address column on the line after a MAC line with a quote
 * ('"072733   *98END=*'), the J corpus kept it, and our npl read it as NPL text. Every leading quote of such a line goes,
 * as in the matcher; a listed line that does not start with a quote is left. Returns a new text (the caller frees it)
 * and sets *n_done to the lines changed; NULL when the prelude names no line for the unit. */
static char *strip_listing_quotes(const char *prelude, const char *unit, const char *src, size_t slen, size_t *out_len,
                                  int *n_done)
{
    char key[32];
    const char *u, *q, *next, *s = src, *end = src + slen;
    Buf out = {0};
    int32_t line = 1;
    *n_done = 0;
    snprintf(key, sizeof key, "\"%s\": {", unit);
    if (!prelude || !(u = strstr(prelude, key)))
    {
        return NULL;
    }
    /* the field belongs to this unit only when it comes before the next unit's lines */
    next = strstr(u + strlen(key), "\"lines\": [");
    next = next ? strstr(next + 1, "\"lines\": [") : NULL;
    q = strstr(u, "\"listing_quotes_removed\": [");
    if (!q || (next && q > next))
    {
        return NULL;
    }
    q += strlen("\"listing_quotes_removed\": [");
    while (s < end)
    {
        const char *e = s;
        int32_t want;
        while (e < end && *e != '\n')
        {
            e++;
        }
        /* the next listed line: the list is in increasing order */
        for (;;)
        {
            const char *after;
            while (*q == ' ' || *q == '\n' || *q == '\r' || *q == ',')
            {
                q++;
            }
            want = 0;
            for (after = q; *after >= '0' && *after <= '9' && want < 10000000; after++)
            {
                want = want * 10 + (int32_t)(*after - '0');
            }
            if (after == q)
            {
                want = -1; /* the closing ] or a form this reader does not take */
                break;
            }
            if (want >= line)
            {
                break;
            }
            q = after;
        }
        if (want == line && s < e && *s == '"')
        {
            while (s < e && *s == '"')
            {
                s++;
            }
            (*n_done)++;
        }
        bput(&out, s, (size_t)(e - s) + (e < end ? 1 : 0));
        s = e + (e < end ? 1 : 0);
        line++;
    }
    if (!out.p)
    {
        bput(&out, "", 0);
    }
    *out_len = out.n;
    return out.p;
}

/* strip_listing_quotes on a small prelude: lines 2 and 4 listed, line 4 has two quotes, line 3 (not listed) keeps its
 * quote, line 5 is listed but has no quote, and the next unit's list is not read for a unit with none */
static void check_strip_listing_quotes(void)
{
    static const char pre[] = "{\"units\": {\n\"J01\": {\n\"lines\": [\n\"X\"\n],\n\"kinds\": {},\n"
                              "\"listing_quotes_removed\": [\n2,\n4,\n5\n]\n},\n\"J02\": {\n\"lines\": [\n],\n"
                              "\"kinds\": {}\n},\n\"J03\": {\n\"lines\": [\n],\n\"listing_quotes_removed\": [\n1\n]\n}\n}}";
    static const char src[] = "A\n\" *X=*\n\"B\n\"\" *Y=1\nC";
    static const char src2[] = "\"Q\n";
    size_t n = 0;
    int k = 0;
    char *t = strip_listing_quotes(pre, "J01", src, sizeof src - 1, &n, &k);
    if (!t || strcmp(t, "A\n *X=*\n\"B\n *Y=1\nC") || k != 2)
    {
        printf("FAIL: strip_listing_quotes J01 gave %s (%d lines)\n", t ? t : "(none)", k);
        g_fail++;
    }
    free(t);
    t = strip_listing_quotes(pre, "J02", src2, sizeof src2 - 1, &n, &k);
    if (t)
    {
        printf("FAIL: strip_listing_quotes J02 read J03's list: %s\n", t);
        g_fail++;
    }
    free(t);
}

/* ------------------------------------------------------------------ one unit */
typedef struct
{
    int routines, passed, passed_star, refused, src_error, failed;
    size_t orig_lines, same_lines, orig_lines_passed;
} Count;

static void one_unit(const char *dir, const char *unit, Count *tot)
{
    char path[1100];
    size_t slen = 0, nsl, nml;
    size_t *sl = NULL, *ml = NULL;
    char *src;
    npl_result a, pc;
    Buf pre = {0};
    size_t pre_lines = 0;
    Count c = {0};

    snprintf(path, sizeof path, "%s/%s.npl", dir, unit);
    src = read_file(path, &slen);
    if (!src)
    {
        printf("%s: missing (%s)\n", unit, path);
        g_fail++;
        return;
    }
    if (g_prelude)
    {
        size_t nl = 0;
        int npre;
        char *with = apply_prelude(src, slen, unit, &nl, &npre);
        if (npre < 0)
        {
            printf("%s: the prelude's lines cannot be read or the unit is shorter\n", unit);
            g_fail++;
            free(src);
            return;
        }
        if (!with)
        {
            printf("%s: the prelude has no entry for this unit, compiled as it is\n", unit);
        }
        else
        {
            free(src);
            src = with;
            slen = nl;
        }
        {
            /* the listing quotes of the J units, after the prelude's lines (the matcher made those lines from the
             * text with the quotes already off) */
            int nq = 0;
            char *unq = strip_listing_quotes(g_prelude, unit, src, slen, &nl, &nq);
            if (unq)
            {
                free(src);
                src = unq;
                slen = nl;
                printf("%s: listing quotes taken off %d lines\n", unit, nq);
            }
        }
    }
    if (npl_compile(src, slen, &a) < 0)
    {
        printf("%s: out of memory\n", unit);
        exit(2);
    }
    nsl = line_starts(src, slen, &sl);
    nml = line_starts(a.mac, a.mac_len, &ml);
    if (g_corpus && g_outdir)
    {
        /* the unit's whole MAC text, DIR/<unit>.mac: the corpus records' macl numbers are its lines */
        FILE *mf;
        snprintf(path, sizeof path, "%s/%s.mac", g_outdir, unit);
        mf = fopen(path, "wb");
        if (mf)
        {
            fwrite(a.mac, 1, a.mac_len, mf);
            fclose(mf);
        }
    }
    if (a.nlinemap + 1 < nml) /* the form feed at the end has no line end and no entry */
    {
        printf("%s: the line map has %zu lines, the MAC text %zu\n", unit, a.nlinemap, nml);
        g_fail++;
        goto done;
    }

    /* the global variables, declared by our compiler: their MAC lines go in front of every routine */
    {
        Buf p = {0};
        /* a name that does not compile as a declaration of its own (its record came from an error path) is left out:
         * the routines that use it then show it as a * line or are refused; dropped[s] marks it */
        char *dropped = (char *)calloc(a.nsyms + 1, 1);
        size_t *line_sym = (size_t *)malloc((a.nsyms + 1) * sizeof *line_sym);
        if (!dropped || !line_sym)
        {
            exit(2);
        }
        for (int round = 0;; round++)
        {
            size_t nl = 0;
            free(p.p);
            memset(&p, 0, sizeof p);
            for (size_t s = 0; s < a.nsyms; s++)
            {
                const npl_sym *y = &a.syms[s];
                if (!dropped[s] && y->kind == NPL_SYM_VAR && !y->routine[0] && !y->is_array &&
                    !y->is_pointer && y->words >= 1 && y->words <= 3)
                {
                    static const char *const T[] = {"", "INTEGER ", "DOUBLE ", "TRIPLE "};
                    bstr(&p, T[y->words]);
                    bstr(&p, y->name);
                    bstr(&p, "\n");
                    line_sym[nl++] = s;
                }
            }
            if (npl_compile(p.p ? p.p : "", p.n, &pc) < 0)
            {
                exit(2);
            }
            if (!pc.errors || round == 3)
            {
                break;
            }
            for (size_t d = 0; d < pc.ndiags; d++)
            {
                if (pc.diags[d].severity == NPL_DIAG_ERROR && pc.diags[d].line >= 1 &&
                    (size_t)pc.diags[d].line <= nl)
                {
                    dropped[line_sym[pc.diags[d].line - 1]] = 1;
                }
            }
            npl_result_free(&pc);
        }
        free(dropped);
        free(line_sym);
        if (pc.errors || pc.mac_len < 1 || pc.mac[0] != '\n')
        {
            printf("%s: the global declarations do not compile alone (%d errors)\n", unit, pc.errors);
            g_fail++;
            npl_result_free(&pc);
            free(p.p);
            goto done;
        }
        /* the declarations' lines: after the empty first line, up to the end lines %, )LINE, %, form feed */
        {
            const char *endm = strstr(pc.mac, "%\n)LINE\n%\n\f");
            if (!endm)
            {
                printf("%s: the global declarations' MAC text has no end lines\n", unit);
                g_fail++;
                npl_result_free(&pc);
                free(p.p);
                goto done;
            }
            bput(&pre, pc.mac, (size_t)(endm - pc.mac));
            for (const char *q = pc.mac + 1; q < endm; q++)
            {
                pre_lines += *q == '\n';
            }
        }
        npl_result_free(&pc);
        free(p.p);
    }

    for (size_t s = 0; s < a.nsyms; s++)
    {
        const npl_sym *y = &a.syms[s];
        size_t first = 0, last = 0, k;
        int have = 0, err = 0;
        const npl_diag *first_err = NULL;
        char names[64];
        Buf mini = {0}, onorm = {0}, gnorm = {0};
        npl_rev_ctx ctx;
        const char *ent[MAXENT];
        const char *r_status = "";
        char r_why[256] = "";
        char *r_text = NULL;
        size_t r_same = 0, r_of = 0;
        size_t nent = 0;
        npl_rev_result rv;
        if (y->kind != NPL_SYM_SUBR || y->end_line <= 0)
        {
            continue;
        }
        c.routines++;
        /* the names: the SUBR's entries written on its SUBR line, in column order */
        names[0] = 0;
        {
            int col = 0;
            for (;;)
            {
                const npl_sym *best = NULL;
                for (size_t e = 0; e < a.nsyms; e++)
                {
                    const npl_sym *z = &a.syms[e];
                    if (z->kind == NPL_SYM_ENTRY && z->line == y->line && z->col > col &&
                        (!best || z->col < best->col))
                    {
                        best = z;
                    }
                }
                if (!best)
                {
                    break;
                }
                if (names[0])
                {
                    strncat(names, ",", sizeof names - strlen(names) - 1);
                }
                strncat(names, best->name, sizeof names - strlen(names) - 1);
                col = best->col;
            }
        }
        /* the original lines, normalised */
        for (int ln = y->line; ln <= y->end_line && (size_t)ln <= nsl; ln++)
        {
            norm_line(src + sl[ln - 1], sl[ln] - 1 - sl[ln - 1], &onorm);
        }
        for (size_t d = 0; d < a.ndiags; d++)
        {
            if (a.diags[d].severity == NPL_DIAG_ERROR && a.diags[d].line >= y->line &&
                a.diags[d].line <= y->end_line)
            {
                if (!err)
                {
                    first_err = &a.diags[d];
                }
                err = 1;
            }
        }
        /* the routine's MAC lines: from the first line made from its source lines to its )FILL and )KILL lines */
        for (k = 0; k < nml && k < a.nlinemap; k++)
        {
            if (a.linemap[k] >= y->line && a.linemap[k] <= y->end_line + 1)
            {
                if (!have)
                {
                    first = k;
                }
                have = 1;
                last = k;
            }
        }
        if (g_corpus && !err && have)
        {
            /* the corpus: every source line of the routine with the MAC lines made from it, in MAC order */
            for (int ln = y->line; ln <= y->end_line && (size_t)ln <= nsl; ln++)
            {
                size_t ll = sl[ln] - 1 - sl[ln - 1];
                char *t = (char *)malloc(ll + 1);
                int nm = 0;
                if (!t)
                {
                    exit(2);
                }
                memcpy(t, src + sl[ln - 1], ll);
                t[ll] = 0;
                if (ll && t[ll - 1] == '\r')
                {
                    t[ll - 1] = 0;
                }
                fprintf(g_corpus, "{\"unit\": \"%s\", \"routine\": \"%s\", \"line\": %d, \"src\": ", unit, y->name, ln);
                json_put(g_corpus, t);
                /* the numbers (1-based) of the MAC lines, in the unit's MAC text DIR/<unit>.mac, that this line made */
                fprintf(g_corpus, ", \"macl\": [");
                nm = 0;
                for (k = first; k <= last; k++)
                {
                    if (a.linemap[k] == ln)
                    {
                        fprintf(g_corpus, "%s%zu", nm++ ? ", " : "", k + 1);
                    }
                }
                nm = 0;
                fprintf(g_corpus, "], \"mac\": [");
                for (k = first; k <= last; k++)
                {
                    if (a.linemap[k] == ln)
                    {
                        char *m = (char *)malloc(ml[k + 1] - ml[k]);
                        if (!m)
                        {
                            exit(2);
                        }
                        memcpy(m, a.mac + ml[k], ml[k + 1] - 1 - ml[k]);
                        m[ml[k + 1] - 1 - ml[k]] = 0;
                        fputs(nm++ ? ", " : "", g_corpus);
                        json_put(g_corpus, m);
                        free(m);
                    }
                }
                fprintf(g_corpus, "]}\n");
                free(t);
            }
        }
        if (err)
        {
            c.src_error++;
            {
                /* the kind of the first error: its code and plain text (the counts tell the prelude work what to fix) */
                char k[200];
                char *cut;
                snprintf(k, sizeof k, "source error %s %.150s", first_err->code, first_err->classic);
                if ((cut = strstr(k, "  -")) != NULL)
                {
                    *cut = 0; /* the element named, different in every message */
                }
                strncat(k, ":", sizeof k - strlen(k) - 1);
                count_kind(k);
                r_status = "not compiled";
                snprintf(r_why, sizeof r_why, "line %d: %s %s", first_err->line, first_err->code, first_err->message);
            }
            if (g_ref)
            {
                fprintf(g_ref, "%s %s: source error: the routine's lines have compile errors\n", unit,
                        y->name);
            }
        }
        else if (!have)
        {
            c.refused++;
            count_kind("no MAC lines");
            r_status = "refused";
            snprintf(r_why, sizeof r_why, "no MAC lines");
            if (g_ref)
            {
                fprintf(g_ref, "%s %s: no MAC lines: none of the text has its lines\n", unit, y->name);
            }
        }
        else
        {
            /* )FILL must be in the range, followed by the )KILL lines */
            size_t fill = first;
            while (fill <= last && !(ml[fill + 1] - 1 - ml[fill] == 5 && !memcmp(a.mac + ml[fill], ")FILL", 5)))
            {
                fill++;
            }
            if (fill > last)
            {
                c.refused++;
                count_kind("no FILL");
                r_status = "refused";
                snprintf(r_why, sizeof r_why, "no FILL: the routine's MAC lines have no )FILL");
                if (g_ref)
                {
                    fprintf(g_ref, "%s %s: no FILL: the routine's MAC lines have no )FILL\n", unit, y->name);
                }
                goto next;
            }
            last = fill;
            while (last + 1 < nml && ml[last + 2] - 1 - ml[last + 1] > 6 &&
                   !memcmp(a.mac + ml[last + 1], ")KILL ", 6))
            {
                last++;
            }
            /* the entries of the SUBRs before this one that its lines jump to or call through a literal, "(NAME": the
             * routine alone would not know them as entries (GO PIRET in U40). A SUBR naming them writes one )FILL line per
             * group (npl_rev_ctx). */
            nent = 0;
            for (size_t e = 0; e < a.nsyms && nent < MAXENT; e++)
            {
                const npl_sym *z = &a.syms[e];
                char pat[16];
                int seen = 0;
                if (z->kind != NPL_SYM_ENTRY || z->line >= y->line)
                {
                    continue;
                }
                snprintf(pat, sizeof pat, "(%s\n", z->name);
                for (size_t q = first; q <= last && !seen; q++)
                {
                    size_t ll = ml[q + 1] - ml[q];
                    seen = ll >= strlen(pat) &&
                           !memcmp(a.mac + ml[q] + ll - strlen(pat), pat, strlen(pat));
                }
                for (size_t k = 0; k < nent && seen; k++)
                {
                    seen = strcmp(ent[k], z->name) != 0;
                }
                if (seen)
                {
                    ent[nent++] = z->name;
                }
            }
            bput(&mini, pre.p, pre.n);
            for (size_t e = 0; e < nent; e += NPL_REV_ENTRY_GROUP)
            {
                bstr(&mini, ")FILL\n");
            }
            bput(&mini, a.mac + ml[first], ml[last + 1] - ml[first]);
            bstr(&mini, "%\n)LINE\n%\n\f");
            memset(&ctx, 0, sizeof ctx);
            ctx.outside_lines = pre_lines;
            ctx.subr_names = names[0] ? names : NULL;
            ctx.entries = ent;
            ctx.nentries = nent;
            if (getenv("NPLREV_UNITS_DUMP") && !strcmp(getenv("NPLREV_UNITS_DUMP"), y->name))
            {
                /* NPLREV_UNITS_DUMP=NAME: the routine's own MAC text into rev-dump.mac */
                FILE *df = fopen("rev-dump.mac", "wb");
                if (df)
                {
                    fwrite(mini.p, 1, mini.n, df);
                    fclose(df);
                }
            }
            if (npl_reverse_ctx(mini.p, mini.n, &ctx, &rv) < 0)
            {
                exit(2);
            }
            if (rv.refused)
            {
                c.refused++;
                count_kind(rv.reason);
                r_status = "refused";
                snprintf(r_why, sizeof r_why, "%s", rv.reason);
                if (g_ref)
                {
                    fprintf(g_ref, "%s %s: %s\n", unit, y->name, rv.reason);
                }
            }
            else
            {
                npl_result b;
                int same;
                npl_compile(rv.npl, rv.npl_len, &b);
                same = b.mac_len == mini.n && !memcmp(b.mac, mini.p, mini.n);
                npl_result_free(&b);
                if (!same)
                {
                    c.failed++;
                    r_status = "failed";
                    g_fail++;
                    printf("FAIL %s %s: the reversed text gives other MAC text\n", unit, y->name);
                }
                else
                {
                    /* the routine's own text: from its SUBR line, the last one (the stand-in SUBRs of other routines'
                     * entries come before it) */
                    const char *g = NULL, *q2 = rv.npl;
                    char **oa, **ga, *ka, *kb;
                    size_t no, ng, same_n;
                    char *ocopy, *gcopy;
                    while ((q2 = strstr(q2, "\nSUBR ")) != NULL)
                    {
                        g = ++q2;
                    }
                    g = g ? g : rv.npl;
                    if (rv.lines_star)
                    {
                        r_status = "npl with * lines";
                        c.passed_star++;
                    }
                    else
                    {
                        c.passed++;
                        r_status = "npl";
                    }
                    {
                        size_t gl = strlen(g), st = 0;
                        for (size_t q = 0; q <= gl; q++)
                        {
                            if (q == gl || g[q] == '\n')
                            {
                                norm_line(g + st, q - st, &gnorm);
                                st = q + 1;
                            }
                        }
                    }
                    ocopy = dup_text(onorm.p ? onorm.p : "");
                    gcopy = dup_text(gnorm.p ? gnorm.p : "");
                    no = split_norm(ocopy, &oa);
                    ng = split_norm(gcopy, &ga);
                    ka = (char *)malloc(no + 1);
                    kb = (char *)malloc(ng + 1);
                    same_n = lcs(oa, no, ga, ng, ka, kb);
                    c.same_lines += same_n;
                    r_same = same_n;
                    r_of = no;
                    r_text = dup_text(g);
                    c.orig_lines_passed += no;
                    if (no >= 3)
                    {
                        /* the texts with the unshared lines marked, for the side by side list */
                        Buf mo = {0}, mg = {0};
                        for (size_t q = 0; q < no; q++)
                        {
                            bstr(&mo, ka[q] ? "  " : "- ");
                            bstr(&mo, oa[q]);
                            bstr(&mo, "\n");
                        }
                        for (size_t q = 0; q < ng; q++)
                        {
                            bstr(&mg, kb[q] ? "  " : "+ ");
                            bstr(&mg, ga[q]);
                            bstr(&mg, "\n");
                        }
                        keep_worst((double)same_n / (double)no, unit, names[0] ? names : y->name,
                                   mo.p ? mo.p : "", mg.p ? mg.p : "");
                        free(mo.p);
                        free(mg.p);
                    }
                    free(ka);
                    free(kb);
                    free(oa);
                    free(ga);
                    free(ocopy);
                    free(gcopy);
                }
            }
            npl_rev_free(&rv);
        }
    next:
        {
            /* every original line counts for the unit's closeness, refused routines with none shared */
            size_t n = 0;
            for (size_t q = 0; q < onorm.n; q++)
            {
                n += onorm.p[q] == '\n';
            }
            c.orig_lines += n;
        }
        if (g_jsonl)
        {
            /* one record per routine for the kernel browser (tools/npl/reverse-units-json.py adds where it is) */
            fprintf(g_jsonl, "{\"unit\": \"%s\", \"names\": \"%s\", \"lines\": [%d, %d], \"status\": \"%s\", \"reason\": ", unit,
                    names[0] ? names : y->name, y->line, y->end_line, r_status);
            json_put(g_jsonl, r_why);
            fprintf(g_jsonl, ", \"same\": %zu, \"of\": %zu, \"npl\": ", r_same, r_of);
            json_put(g_jsonl, r_text ? r_text : "");
            fprintf(g_jsonl, "}\n");
        }
        free(r_text);
        free(mini.p);
        free(onorm.p);
        free(gnorm.p);
    }
    printf("%-4s routines %3d  all NPL %3d  with * lines %3d  refused %3d  source error %3d  failed %d  "
           "lines same %zu of %zu (reversed routines: of %zu)\n",
           unit, c.routines, c.passed, c.passed_star, c.refused, c.src_error, c.failed, c.same_lines,
           c.orig_lines, c.orig_lines_passed);
    if (g_units)
    {
        fprintf(g_units, "%s %d %d %d %d %d %d %zu %zu %zu\n", unit, c.routines, c.passed, c.passed_star,
                c.refused, c.src_error, c.failed, c.same_lines, c.orig_lines, c.orig_lines_passed);
    }
done:
    tot->routines += c.routines;
    tot->passed += c.passed;
    tot->passed_star += c.passed_star;
    tot->refused += c.refused;
    tot->src_error += c.src_error;
    tot->failed += c.failed;
    tot->same_lines += c.same_lines;
    tot->orig_lines += c.orig_lines;
    tot->orig_lines_passed += c.orig_lines_passed;
    free(pre.p);
    free(sl);
    free(ml);
    free(src);
    npl_result_free(&a);
}

int main(void)
{
    char base[768], du[1024], dj[1024], name[16], path[1100];
    const char *env = getenv("NPL_UNITS_DIR"), *outd = getenv("NPLREV_UNITS_OUT");
    Count tot = {0};
    int found = 0;
    FILE *probe;
    check_strip_listing_quotes();
    if (env)
    {
        snprintf(base, sizeof base, "%s", env);
    }
    else if (getenv("HOME"))
    {
        snprintf(base, sizeof base, "%s/npl-work", getenv("HOME"));
    }
    else
    {
        printf("NOT RUN: neither NPL_UNITS_DIR nor HOME is set\n");
        return 77;
    }
    snprintf(du, sizeof du, "%s/units", base);
    snprintf(dj, sizeof dj, "%s/junits", base);
    if (outd)
    {
        snprintf(path, sizeof path, "%s/refused.txt", outd);
        g_ref = fopen(path, "w");
        snprintf(path, sizeof path, "%s/units.txt", outd);
        g_units = fopen(path, "w");
        snprintf(path, sizeof path, "%s/routines.jsonl", outd);
        g_jsonl = fopen(path, "w");
        snprintf(path, sizeof path, "%s/corpus.jsonl", outd);
        g_corpus = fopen(path, "w");
        g_outdir = outd;
    }
    for (int set = 0; set < 2; set++)
    {
        const char *d = set ? dj : du;
        int last = set ? 25 : 45;
        snprintf(path, sizeof path, "%s/%c01.npl", d, set ? 'J' : 'U');
        probe = fopen(path, "rb");
        if (!probe)
        {
            printf("units %s: not there\n", d);
            continue;
        }
        fclose(probe);
        found++;
        {
            /* the prelude: NPLREV_PRELUDE_U / NPLREV_PRELUDE_J name a file, "none" the units as they are; the defaults are
             * the repository's prelude files, chosen on the results page */
            const char *pe = getenv(set ? "NPLREV_PRELUDE_J" : "NPLREV_PRELUDE_U");
            size_t plen = 0;
            if (pe && *pe)
            {
                snprintf(path, sizeof path, "%s", pe);
            }
            else
            {
                snprintf(path, sizeof path, "%s/%s", NPL_PRELUDE_DIR,
                         set ? NPL_PRELUDE_J : NPL_PRELUDE_U);
            }
            free(g_prelude);
            g_prelude = NULL;
            if (strcmp(path, "none"))
            {
                g_prelude = read_file(path, &plen);
                if (!g_prelude)
                {
                    printf("FAIL: cannot read the prelude %s\n", path);
                    g_fail++;
                    continue;
                }
            }
            printf("prelude for %s: %s\n", set ? "J" : "U", path);
        }
        for (int u = 1; u <= last; u++)
        {
            snprintf(name, sizeof name, "%c%02d", set ? 'J' : 'U', u);
            one_unit(d, name, &tot);
        }
    }
    free(g_prelude);
    g_prelude = NULL;
    if (!found)
    {
        printf("NOT RUN: the SINTRAN units are not in %s (units/, junits/)\n", base);
        return 77;
    }
    printf("total: routines %d, all NPL %d, with * lines %d, refused %d, source error %d, failed %d\n",
           tot.routines, tot.passed, tot.passed_star, tot.refused, tot.src_error, tot.failed);
    printf("total: original lines %zu, unchanged in the generated text %zu (%.1f%%); of the reversed routines' "
           "%zu lines %.1f%%\n",
           tot.orig_lines, tot.same_lines,
           tot.orig_lines ? 100.0 * (double)tot.same_lines / (double)tot.orig_lines : 0.0,
           tot.orig_lines_passed,
           tot.orig_lines_passed ? 100.0 * (double)tot.same_lines / (double)tot.orig_lines_passed : 0.0);
    for (int j = 0; j < g_nk; j++)
    {
        printf("not reversed, %s: %d\n", g_kinds[j].kind, g_kinds[j].n);
    }
    if (outd)
    {
        FILE *w;
        snprintf(path, sizeof path, "%s/worst.txt", outd);
        w = fopen(path, "w");
        for (int i = 0; w && i < g_nworst; i++)
        {
            fprintf(w, "=== %s %s: %.0f%% of the original lines unchanged\n--- original\n%s--- generated\n%s\n",
                    g_worst[i].unit, g_worst[i].name, 100.0 * g_worst[i].share, g_worst[i].orig,
                    g_worst[i].gen);
        }
        if (w)
        {
            fclose(w);
        }
    }
    for (int i = 0; i < g_nworst; i++)
    {
        free(g_worst[i].orig);
        free(g_worst[i].gen);
    }
    if (g_ref)
    {
        fclose(g_ref);
    }
    if (g_jsonl)
    {
        fclose(g_jsonl);
    }
    if (g_corpus)
    {
        fclose(g_corpus);
    }
    if (g_units)
    {
        fclose(g_units);
    }
    printf("%s\n", g_fail ? "FAILED" : "passed: every reversed routine compiles to its own MAC text");
    return g_fail ? 1 : 0;
}
