/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* test_nplrev.c - unit tests of reverse NPL (src/npl/reverse, docs/npl/reverse-npl.md).
 *
 * The proof of a reversed text is the round trip: the NPL text it gives, compiled again, writes the same MAC text.
 * The probe test takes the MAC text the REAL compiler wrote (tests/npl/probes/NAME.mac, from the ND-100 oracle lane)
 * for every probe of MANIFEST that compiled without errors and is not in OPEN, reverses it, compiles the result with our
 * compiler and compares it with the real compiler's text. A reversed text that does not give the same MAC text is a
 * failure; a refused text is counted by the kind of its reason and printed, never passed as reversed.
 */
#include "npl.h"
#include "nplrev.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NPL_TEST_DATA_DIR
#error "NPL_TEST_DATA_DIR must be defined by the build"
#endif

static int g_fail, g_checks;

#define CHECK(cond, ...)                                                                           \
    do                                                                                             \
    {                                                                                              \
        g_checks++;                                                                                \
        if (!(cond))                                                                               \
        {                                                                                          \
            g_fail++;                                                                              \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                            \
            printf(__VA_ARGS__);                                                                   \
            printf("\n");                                                                          \
        }                                                                                          \
    } while (0)

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *b;
    long n;
    if (!f)
    {
        return NULL;
    }
    n = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    if (n < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    b = (char *)malloc((size_t)n + 1);
    if (b == NULL)
    {
        fclose(f);
        return NULL;
    }
    if (fread(b, 1, (size_t)n, f) != (size_t)n)
    {
        fclose(f);
        free(b);
        return NULL;
    }
    fclose(f);
    b[n] = 0;
    *len = (size_t)n;
    return b;
}

/* compile src, reverse its MAC text; 1 when the reversed text compiles to the same MAC text */
static int round_trip(const char *src, npl_rev_result *rv)
{
    npl_result a, b;
    int same = 0;
    memset(rv, 0, sizeof *rv);
    if (npl_compile(src, strlen(src), &a) != 0)
    {
        npl_result_free(&a);
        return 0;
    }
    if (npl_reverse(a.mac, a.mac_len, rv) == 0)
    {
        npl_compile(rv->npl, rv->npl_len, &b);
        same = b.mac_len == a.mac_len && memcmp(a.mac, b.mac, a.mac_len) == 0;
        npl_result_free(&b);
    }
    npl_result_free(&a);
    return same;
}

/* Small texts, each a rule of the reverse: every line must come back as NPL, none as a `*` line. */
static void test_forms(void)
{
    static const char *const SRC[] = {
        "SUBR S\nA:=A+1\nRBUS\n",                                      /* COPY SA DA AD1 (A01) */
        "SUBR S\nINTEGER V\nA:=V\nA=:V\nA+V\nA-V\nT:=V\nX=:V\nRBUS\n", /* the MEM_MN table */
        "SUBR S\nT:=-1\nA-3\nX:=5\nA+12\nRBUS\n",                      /* SAx and AAx */
        "SUBR S\nA:=T\nA+T\nA-X\nRBUS\n",                              /* COPY and RADD/RSUB */
        "SUBR S\nIF A=0 THEN EXIT FI\nRBUS\n",                         /* JUMP_FORM (C01) */
        "SUBR S\nIF A=0 THEN A:=1 ELSE A:=2 FI\nRBUS\n",               /* ELSE (C02) */
        "SUBR S\nIF A<T THEN EXIT FI\nRBUS\n",                         /* REL_FORM */
        "SUBR S\nL1:\nX:=5\nGO L1\nRBUS\n",                            /* a label and GO */
        "SUBR S\nA:=1\nRBUS\nSUBR S2\nA:=2\nRBUS\n",                   /* two SUBRs */
        "SUBR S\nINTEGER 9AB\nA:=9AB\nRBUS\n",          /* a name starting with a digit (U02 9FLER) */
        "SUBR S\nINTEGER IOF\nA:=IOF\nRBUS\n",          /* a MAC word as a name: ,IOF (U02) */
        "SUBR S\nDO\nWHILE A=0\nA:=A+1\nOD\nRBUS\n",    /* DO, WHILE, OD (do_do, do_while_body, do_od) */
        "SUBR S\nDO\nWHILE A<T\nIF X=0 THEN EXIT FI\nOD\nRBUS\n", /* WHILE by REL_FORM, an IF inside */
        "SUBR S\nDO\nA:=A+1\nDO\nWHILE T=0\nOD\nOD\nRBUS\n",      /* two DOs, one inside the other */
        "SUBR S\nINTEGER V\nFOR V DO\nA:=A+1\nOD\nRBUS\n",      /* FOR V DO: MIN V at OD (do_for, do_od) */
        "SUBR S\nIF A=30 OR A=31 OR A=32 THEN EXIT FI\nRBUS\n",   /* OR: TRUE tests to the body (U06 TLPRI) */
        "SUBR S\nIF A=5 THEN EXIT FI\nRBUS\n",                    /* a small number in the test: SAT 5 */
        "SUBR S\nDO\nWHILE A=0 OR T=0\nA:=A+1\nOD\nRBUS\n",       /* WHILE with OR (Y79) */
        "SUBR S\nB:=5\nB:=-3\nT:=-3\nX:=-200\nRBUS\n",            /* SAB, negative SAx (real NPL: L13, RA01) */
    };
    for (size_t i = 0; i < sizeof SRC / sizeof SRC[0]; i++)
    {
        npl_rev_result rv;
        int same = round_trip(SRC[i], &rv);
        CHECK(same, "form %zu does not round trip (%s)", i,
              rv.refused ? rv.reason : "different MAC text");
        CHECK(rv.lines_star == 0, "form %zu: %d lines written as * lines", i, rv.lines_star);
        CHECK(rv.lines_npl > 0, "form %zu: no line reversed", i);
        npl_rev_free(&rv);
    }
}

/* A MAC line with no NPL form comes back as a `*` line, and the text still round trips. */
static void test_star_line(void)
{
    npl_rev_result rv;
    int same = round_trip("SUBR S\n*IOX 300\nA:=1\nRBUS\n", &rv);
    CHECK(same, "IOX line does not round trip (%s)", rv.refused ? rv.reason : "different MAC text");
    CHECK(rv.lines_star == 1, "IOX: %d * lines, want 1", rv.lines_star);
    CHECK(rv.npl && strstr(rv.npl, "*IOX") != NULL, "IOX: no * line in the result");
    npl_rev_free(&rv);
}

/* Declarations outside the SUBRs, told by the caller (npl_reverse_ctx), come back outside, with the routine's name. */
static void test_outside(void)
{
    static const char SRC[] = "INTEGER G\nINTEGER IOF\nSUBR AB,CD\nAB:\nA:=G\nCD:\nA=:IOF\nRBUS\n";
    npl_result a, b;
    npl_rev_result rv;
    npl_rev_ctx ctx;
    int same = 0;
    memset(&rv, 0, sizeof rv);
    npl_compile(SRC, sizeof SRC - 1, &a);
    memset(&ctx, 0, sizeof ctx);
    ctx.outside_lines = 2;
    ctx.subr_names = "AB,CD";
    if (npl_reverse_ctx(a.mac, a.mac_len, &ctx, &rv) == 0)
    {
        npl_compile(rv.npl, rv.npl_len, &b);
        same = b.mac_len == a.mac_len && memcmp(a.mac, b.mac, a.mac_len) == 0;
        npl_result_free(&b);
    }
    CHECK(same, "outside declarations do not round trip (%s)", rv.refused ? rv.reason : "different");
    CHECK(rv.npl && !strncmp(rv.npl, "INTEGER G\nINTEGER IOF\nSUBR AB,CD\n", 33),
          "outside declarations: not in front of SUBR AB,CD");
    CHECK(rv.lines_star == 0, "outside declarations: %d * lines", rv.lines_star);
    npl_rev_free(&rv);
    npl_result_free(&a);
}

/* The text, not only the round trip: a small number stays in its test, an OR chain stays one condition. */
static void test_text(void)
{
    static const struct
    {
        const char *src, *want;
    } T[] = {
        {"SUBR S\nIF A=5 THEN EXIT FI\nRBUS\n", "\nIF A=5 THEN\n"},
        {"SUBR S\nIF A=0 GO L1\nA:=1\nL1:\nEXIT\nRBUS\n", "\nIF A=0 GO L1\n"}, /* IF .. GO (U06 TLPRI) */
        {"SUBR S\nDO\nWHILE A=0 OR T=0\nA:=A+1\nOD\nRBUS\n", "\nWHILE A=0 OR T=0\n"},
        {"SUBR S\nIF A=30 OR A=31 OR A=32 THEN EXIT FI\nRBUS\n", "\nIF A=30 OR A=31 OR A=32 THEN\n"},
    };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++)
    {
        npl_rev_result rv;
        int same = round_trip(T[i].src, &rv);
        CHECK(same && rv.npl && strstr(rv.npl, T[i].want) != NULL, "text %zu: want \"%s\", got:\n%s", i,
              T[i].want, rv.npl ? rv.npl : rv.reason);
        npl_rev_free(&rv);
    }
}

/* Entries of other SUBRs, told by the caller: JMP I (NAME comes back GO NAME (U40 GO PIRET), JPL I (NAME CALL NAME. */
static void test_entries(void)
{
    static const char SRC[] = "SUBR PIRET,XA\nRBUS\nSUBR CH\nCH:\nGO PIRET\nCALL XA\nRBUS\n";
    static const char *const ENT[] = {"PIRET", "XA"};
    npl_result a, b;
    npl_rev_result rv;
    npl_rev_ctx ctx;
    int same = 0;
    memset(&rv, 0, sizeof rv);
    memset(&ctx, 0, sizeof ctx);
    npl_compile(SRC, sizeof SRC - 1, &a);
    ctx.subr_names = "CH";
    ctx.entries = ENT;
    ctx.nentries = 2;
    if (npl_reverse_ctx(a.mac, a.mac_len, &ctx, &rv) == 0)
    {
        npl_compile(rv.npl, rv.npl_len, &b);
        same = b.mac_len == a.mac_len && memcmp(a.mac, b.mac, a.mac_len) == 0;
        npl_result_free(&b);
    }
    CHECK(same, "entries of other SUBRs do not round trip (%s)", rv.refused ? rv.reason : "different");
    CHECK(rv.npl && strstr(rv.npl, "\nGO PIRET\n") != NULL, "entries: no GO PIRET");
    CHECK(rv.lines_star == 0, "entries: %d * lines", rv.lines_star);
    npl_rev_free(&rv);
    npl_result_free(&a);
}

/* Text outside a SUBR is refused by name, never guessed. */
static void test_refuse(void)
{
    npl_rev_result rv;
    static const char MAC[] = "GARBAGE\n";
    int rc = npl_reverse(MAC, sizeof MAC - 1, &rv);
    CHECK(rc == 1 && rv.refused && rv.npl == NULL, "text outside a SUBR is not refused");
    npl_rev_free(&rv);
}

#define MAXKINDS 32
static void test_probes(void)
{
    char path[512];
    size_t mlen = 0, olen = 0;
    char *manifest, *open_list, *p;
    int n_tried = 0, n_full = 0, n_part = 0, n_refused = 0, n_skip = 0;
    long l_npl = 0, l_star = 0;
    char kinds[MAXKINDS][48];
    int kind_n[MAXKINDS];
    int nk = 0;

    snprintf(path, sizeof path, "%s/npl/probes/MANIFEST", NPL_TEST_DATA_DIR);
    manifest = read_file(path, &mlen);
    CHECK(manifest != NULL, "cannot read %s", path);
    if (!manifest)
    {
        return;
    }
    snprintf(path, sizeof path, "%s/npl/probes/OPEN", NPL_TEST_DATA_DIR);
    open_list = read_file(path, &olen);

    for (p = manifest; *p;)
    {
        char name[64];
        size_t k = 0, ml = 0, dl = 0;
        char *mac, *diag;
        while (*p && *p != '\n' && *p != '\r' && k < sizeof name - 1)
        {
            name[k++] = *p++;
        }
        name[k] = 0;
        while (*p == '\n' || *p == '\r')
        {
            p++;
        }
        if (!k)
        {
            continue;
        }
        if (open_list)
        {
            /* a probe in OPEN: our compiler does not yet write the real compiler's text */
            char *q = strstr(open_list, name);
            if (q && (q == open_list || q[-1] == '\n') && (q[k] == '\n' || q[k] == '\r' || !q[k]))
            {
                n_skip++;
                continue;
            }
        }
        snprintf(path, sizeof path, "%s/npl/probes/%s.mac", NPL_TEST_DATA_DIR, name);
        mac = read_file(path, &ml);
        snprintf(path, sizeof path, "%s/npl/probes/%s.diag", NPL_TEST_DATA_DIR, name);
        diag = read_file(path, &dl);
        if (!mac || !diag || !strstr(diag, "\n0 ERRORS DETECTED"))
        {
            n_skip++; /* the real compiler found errors: no source to come back to */
        }
        else
        {
            npl_rev_result rv;
            n_tried++;
            if (npl_reverse(mac, ml, &rv) == 0)
            {
                npl_result b;
                int same;
                npl_compile(rv.npl, rv.npl_len, &b);
                same = b.mac_len == ml && memcmp(b.mac, mac, ml) == 0;
                CHECK(same, "%s: reversed text does not give the real MAC text", name);
                npl_result_free(&b);
                l_npl += rv.lines_npl;
                l_star += rv.lines_star;
                if (rv.lines_star == 0)
                {
                    n_full++;
                }
                else
                {
                    n_part++;
                }
            }
            else
            {
                char kind[48];
                size_t c = strcspn(rv.reason, ":");
                int j;
                n_refused++;
                if (c >= sizeof kind)
                {
                    c = sizeof kind - 1;
                }
                memcpy(kind, rv.reason, c);
                kind[c] = 0;
                for (j = 0; j < nk && strcmp(kinds[j], kind); j++)
                {
                }
                if (j == nk && nk < MAXKINDS)
                {
                    snprintf(kinds[nk], sizeof kinds[nk], "%s", kind);
                    kind_n[nk++] = 0;
                }
                if (j < nk)
                {
                    kind_n[j]++;
                }
                if (getenv("NPLREV_VERBOSE"))
                {
                    printf("  refused %s: %s\n", name, rv.reason);
                }
            }
            npl_rev_free(&rv);
        }
        free(mac);
        free(diag);
    }
    printf("reverse: %d probes tried (%d skipped: errors or OPEN): %d all NPL, %d with * lines, %d "
           "refused\n",
           n_tried, n_skip, n_full, n_part, n_refused);
    printf("reverse: in the reversed texts %ld MAC lines came back as NPL, %ld as * lines\n", l_npl,
           l_star);
    for (int j = 0; j < nk; j++)
    {
        printf("reverse: refused, %s: %d\n", kinds[j], kind_n[j]);
    }
    free(manifest);
    free(open_list);
}

/* ctx.words: MAC text written from words (tools/npl/disk-reverse.py) has no compiler marks. Each case is one rule; the
 * same text read without ctx.words is refused or gives other text (the reading before the rule), which is how each was seen
 * failing first. */
static void test_words(void)
{
    static const struct
    {
        const char *mac;
        size_t outside;
        const char *want; /* in the NPL text */
    } T[] = {
        /* an anonymous label named by one test only, ahead: IF .. THEN .. FI (JUMP_FORM: JAF is the jump on FALSE of A=0) */
        {"\n              EN=*\nJAF ,0001\nSAA 1\n              ,0001=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "IF A=0 THEN\nA:=1\nFI\n"},
        /* a label two jumps name: a user label L1, GO L1 and IF .. GO L1 */
        {"\n              EN=*\n              ,0001=*\nJAZ ,0001\nJMP ,0001\n)FILL\n%\n)LINE\n%\n\f", 0,
         "L1:\nIF A=0 GO L1\nGO L1\n"},
        /* a data word with a label (a label line, then one number): a local INTEGER, declared NAME=? in the SUBR's head
         * since a word before it uses it, and INTEGER NAME:=value at its place; the store is then NPL (measured with our
         * npl: INTEGER VV=?,L1=? / A:=L1; A=:VV / INTEGER L1:=5 / INTEGER VV:=0 gives the same five words as *LDA L1,
         * *STA VV, *5, INTEGER VV:=0) */
        {"\n              EN=*\nSTA ,0002\n              ,0002=*\n0\n)FILL\n%\n)LINE\n%\n\f", 0,
         "INTEGER L2=?\nEN:\nA=:L2\nINTEGER L2:=0\n"},
        {"\n              EN=*\nLDA ,0001\nSTA VV\nEXIT\n              ,0001=*\n5\nVV=*\n0\n)FILL\n%\n)LINE\n%\n\f", 0,
         "INTEGER L1=?,VV=?\nEN:\nA:=L1=:VV\nEXIT\nINTEGER L1:=5\nINTEGER VV:=0\n"},
        /* an outside line NAME=octal: the same as a * line before the SUBR */
        {"\nXY=123\n              EN=*\nJPL I (XY\n)FILL\n%\n)LINE\n%\n\f", 1, "*XY=123\nSUBR EN\nEN:\nCALL XY\n"},
        /* a data word that is an outside name: INTEGER POINTER L2:=SPUSH (real NPL-1896D, probe NA01 in probes-round20:
         * *SPUSH=3752; INTEGER POINTER QQ=?; CALL QQ; INTEGER POINTER QQ:=SPUSH is JPL I QQ, QQ=*, SPUSH; 006-S3FS
         * RUSPW "INTEGER POINTER L4:=3752") */
        {"\nSPUSH=3752\n              EN=*\nJPL I ,0002\nEXIT\n              ,0002=*\nSPUSH\n)FILL\n%\n)LINE\n%\n\f", 1,
         "CALL L2\nEXIT\nINTEGER POINTER L2:=SPUSH\n"},
        /* statements on the same register one after the other are one chain, as the sources write them
         * (MP-P2-PERF-SAMP.NPL "A:=L=:\"LREG\"", RP-P2-MSYSU.NPL "A:=L=:\"HOME\""): A:=L then A+2 is A:=L+2 */
        {"\n              EN=*\nCOPY SL DA\nAAA 2\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nA:=L+2\nEXIT\n"},
        /* but not +1: our npl compiles y:=x+1 to one word, COPY Sx Dy AD1 (measured for A:=L+1, X:=T+1, B:=X+1,
         * T:=A+1), so COPY then AAx 1 (GETFU commoncode 020672) stays two statements */
        {"\n              EN=*\nCOPY ST DX\nAAX 1\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nX:=T\nX+1\nEXIT\n"},
        /* a register copy as x=:y, the form the sources write more often (NDInsight SINTRAN NPL sources: 1479 x=:y,
         * 1309 y:=x), so that it chains: RP-P2-MSYSU.NPL "B=:X=:D" is COPY SB DX, COPY SB DD */
        {"\n              EN=*\nCOPY SB DX\nCOPY SB DD\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nB=:X=:D\nEXIT\n"},
        /* COPY with no source register is x:=0 (our compiler writes T:=0 as COPY DT) */
        {"\n              EN=*\nCOPY DT\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nT:=0\nEXIT\n"},
        /* a label between them ends the chain */
        {"\n              EN=*\nCOPY SL DA\n              ,0001=*\nAAA 1\nJMP ,0001\n)FILL\n%\n)LINE\n%\n\f", 0,
         "\nA:=L\nL1:\nA+1; GO L1\n"},
        /* a copy alone takes the form the sources write more often for its pair: L->A as A:=L (51:4) */
        {"\n              EN=*\nCOPY SL DA\nIOF\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nA:=L\n*IOF\n"},
        /* a jump to the SUBR's own name stays a * line (GO to an entry is JMP I (NAME) */
        {"\n              EN=*\nJMP EN\n)FILL\n%\n)LINE\n%\n\f", 0, "*JMP EN\n"},
        /* a DO: the start label named by the jump back only, the end label after it named by the WHILE only */
        {"\n              EN=*\n              ,0004=*\nJAF ,0007\nAAA 1\nJMP ,0004\n              ,0007=*\nEXIT\n)FILL\n%\n"
         ")LINE\n%\n\f",
         0, "DO\nWHILE A=0\nA+1\nOD\n"},
        /* the label after the jump back is read by a line before the loop (5XACT 026-S3IMPIT 132400 "LDT I ,0010"):
         * no DO, since OD writes no label and that line would name one the NPL text lacks (the word after the label is a
         * data word, a local declared in the head; LDT I reads through it, so it is an INTEGER POINTER, probe RB01) */
        {"\n              EN=*\nLDT I ,0007\n              ,0004=*\nAAA 1\nJMP ,0004\n              ,0007=*\n0\n)FILL\n"
         "%\n)LINE\n%\n\f",
         0, "T:=L7\nL4:\nA+1; GO L4\nINTEGER POINTER L7:=0\n"},
        /* a BSKP then JMP inside a loop to the label after the jump back is a WHILE with a BIT test (round 14; our npl:
         * DO WHILE A NBIT 12 A+1 OD gives these words; before the BIT rule it was L7: and GO lines, RDISK 006-S3FS 102054) */
        {"\n              EN=*\n              ,0004=*\nBSKP ZRO 120 DA\nJMP ,0007\nAAA 1\nJMP ,0004\n              ,0007=*\n"
         "EXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "DO\nWHILE A NBIT 12\nA+1\nOD\n"},
        /* SAA k then SKP SA DT is no test with a number (our npl: a number on the right is SAT k, SKP ST Dr; on the
         * left it goes into the right side's register): A:=100 stays a statement (SPCLO 006-S3FS 067633) */
        {"\n              EN=*\nSAA 100\nSKP SA DT GRE\nJMP ,0001\nAAA 1\n              ,0001=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "A:=100\n"},
        /* an OR chain's body label also named by a test before the chain (RMAGT 006-S3FS 123226: IF A=42 GO L3 ... A=36 OR
         * A=63) is no OR chain. Round 14: two IFs that end at the same word, the last test IF .. GO (our npl compiles this
         * text to these words, its labels ,0001 ,0002 ,0003 at one word); before, the label was written as L3 */
        {"\n              EN=*\nSAT 42\nSKP ST DA UEQ\nJMP ,0003\nAAA 2\nSAT 36\nSKP ST DA UEQ\nJMP ,0003\nSAT 63\n"
         "SKP ST DA EQL\nJMP ,0004\n              ,0003=*\nAAA 1\n              ,0004=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF A><36 THEN\nIF A><63 GO L4\nFI\nFI\nA+1\nL4:\n"},
        /* a jump back behind a skip is a test, not the OD (3OUTS 025-S3IRPIT 112671: SKP SA DT MGRE, JMP ,0001): no DO */
        {"\n              EN=*\n              ,0001=*\nAAA 1\nSKP SA DT MGRE\nJMP ,0001\n              ,0002=*\nEXIT\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "L1:\n"},
        /* round 13 (npl-decompile-corpus-2026-12-20.md, inventory): each template measured with our npl.
         * IF r rel c with c not a small number: LDT (c or LDT V, then SKP ST Dr cc, JMP (our npl: IF X>>=136000 THEN gives
         * LDT (136000, SKP ST DX MGRE, JMP ,0001; unit U43 GETBIT), and the IF may end at a named label (the label of
         * the next statement, GETBIT in U43): IF .. THEN .. FI and the label after it */
        {"\n              EN=*\nLDT (136000\nSKP ST DX MGRE\nJMP LB\nSAA 1\n              LB=*\nEXIT\n)FILL\n%\n)LINE\n"
         "%\n\f",
         0, "IF X>>=136000 THEN\nA:=1\nFI\nLB:\n"},
        {"\n              EN=*\nLDT VV\nSKP ST DX MGRE\nJMP ,0001\nSAA 1\n              ,0001=*\nEXIT\nVV=*\n0\n)FILL\n%\n"
         ")LINE\n%\n\f",
         0, "IF X>>=VV THEN\nA:=1\nFI\n"},
        /* one chain over a literal operation and an exchange (our npl: A=:T:=B/\176000:=:X/\1777 is COPY DT SA,
         * COPY SB DA, AND (176000, SWAP SX DA, AND (1777; unit U43 GETBIT) */
        {"\n              EN=*\nCOPY SA DT\nCOPY SB DA\nAND (176000\nSWAP SX DA\nAND (1777\nRADD SA DX\nCOPY ST DA\nEXIT\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "A=:T:=B/\\176000:=:X/\\1777\nX+A\nA:=T\n"},
        /* a literal load and add: A:=200 is LDA (200, A+300 is ADD (300 (our npl) */
        {"\n              EN=*\nLDA (200\nADD (300\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "A:=200+300\n"},
        /* a negative small number added: the words give AAA -5. The NPL text has the full 16-bit word, never a minus
         * sign (owner ruling 2026-12-22: the value may not be signed); our npl: A+177773 is AAA 177773, the same word */
        {"\n              EN=*\nAAA -5\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nA+177773\nEXIT\n"},
        /* the same word as our npl's MAC writes it */
        {"\n              EN=*\nAAA 177773\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "\nA+177773\nEXIT\n"},
        /* a data word with bit 15 set: the full 16-bit octal word */
        {"\n              EN=*\nLDA ,0001\nEXIT\n              ,0001=*\n140067\n)FILL\n%\n)LINE\n%\n\f", 0,
         ":=140067\n"},
        /* STZ V is 0=:V (our npl) */
        {"\n              EN=*\nSTZ ,0001\nEXIT\n              ,0001=*\n5\n)FILL\n%\n)LINE\n%\n\f", 0, "\n0=:L1\nEXIT\n"},
        /* MIN V (our npl) */
        {"\n              EN=*\nMIN ,0001\nEXIT\n              ,0001=*\n5\n)FILL\n%\n)LINE\n%\n\f", 0, "\nMIN L1\nEXIT\n"},
        /* bits: A BZERO 7 is BSET ZRO 70 DA, T BONE 1 is BSET ONE 10 DT; on one register they chain (our npl:
         * A BONE 2 BZERO 3 is BSET ONE DA 20, BSET ZRO DA 30) */
        {"\n              EN=*\nBSET ONE 20 DA\nBSET ZRO 30 DA\nBSET ONE 10 DT\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "\nA BONE 2 BZERO 3\nT BONE 1\nEXIT\n"},
        /* bit 0 of a register: after BONE/BZERO the plain number 0 is ILL. OPERATION on every register (real
         * NPL-1896D, probes BZ25 A BONE 0, BZ37 A BZERO 0); the quoted "0" is taken (BZ51 V BZERO "0" gives
         * BSET ZRO DT 0) */
        {"\n              EN=*\nBSET ONE 0 DA\nBSET ZRO 0 DT\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "\nA BONE \"0\"\nT BZERO \"0\"\nEXIT\n"},
        /* shifts (our npl): A SH 3 SHA 3; A SHZ -4 SHA ZIN SHR 4; A SHR -2 SHA ROT SHR 2; A SHL 3 SHA LIN 3;
         * AD SHZ -4 SAD ZIN SHR 4; T SH 5 SHT 5; D SHZ -14 SHD ZIN SHR 14 */
        {"\n              EN=*\nSHA 3\nSHA ZIN SHR 4\nSHA ROT SHR 2\nSHA LIN 3\nSAD ZIN SHR 4\nSHT 5\nSHD ZIN SHR 14\nEXIT\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "\nA SH 3 SHZ -4 SHR -2 SHL 3\nAD SHZ -4\nT SH 5\nD SHZ -14\nEXIT\n"},
        /* through B or X with no DISP name: a made DISP name per displacement, declared in the SUBR's head (our npl:
         * DISP 177756; INTEGER DM22; PSID, then A:=DM22 is LDA ,B DM22 and T:=X.D5 is LDT ,X D5; the words are
         * LDA -22,B and LDT 5,X) */
        {"\n              EN=*\nLDA -22,B\nLDT 5,X\nSTZ ,X\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "DISP 177756; INTEGER DM22; PSID\nDISP 5; INTEGER D5; PSID\nDISP 0; INTEGER D0; PSID\nEN:\nA:=DM22\nT:=X.D5\n"
         "0=:X.D0\nEXIT\n"},
        /* COPY AD1 Sx Dy (the words' order of the fields) is y:=x+1 (our npl, A:=L+1; unit J06 BBREC
         * "A:=L+1=:X.\"LRSA\""); COPY AD1 SL DP is EXITA (stmt.inc do_exit: EXIT AD1) */
        {"\n              EN=*\nCOPY AD1 SL DA\nCOPY AD1 SL DP\n)FILL\n%\n)LINE\n%\n\f", 0, "\nA:=L+1\nEXITA\n"},
        /* round 14. BIT tests and AND (our npl: IF T BIT 5 AND A BIT 7 THEN is BSKP ONE DT 50, JMP ,0001, BSKP ONE DA 70,
         * JMP ,0001; U43 TECHO 000055) */
        {"\n              EN=*\nBSKP ONE 50 DT\nJMP ,0001\nBSKP ONE 70 DA\nJMP ,0001\nSAA 1\n              ,0001=*\nEXIT\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "IF T BIT 5 AND A BIT 7 THEN\nA:=1\nFI\n"},
        /* ... OR and NBIT (our npl: IF A BIT 3 OR T NBIT 4 THEN is BSKP ZRO DA 30, JMP ,0002, BSKP ZRO DT 40, JMP ,0003) */
        {"\n              EN=*\nBSKP ZRO 30 DA\nJMP ,0002\nBSKP ZRO 40 DT\nJMP ,0003\n              ,0002=*\nSAA 2\n"
         "              ,0003=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF A BIT 3 OR T NBIT 4 THEN\nA:=2\nFI\n"},
        /* a load in the condition (our npl: IF X:=ECHOT><0 THEN is LDX ECHOT, JXZ ,0005; U43 TECHO) */
        {"\n              EN=*\nLDX VV\nJXZ ,0001\nSAA 4\n              ,0001=*\nEXIT\nVV=*\n0\n)FILL\n%\n)LINE\n%\n\f", 0,
         "IF X:=VV><0 THEN\nA:=4\nFI\n"},
        /* two IFs that end at the same word: one label in the words, IF inside IF (U43 TECHO ends five at one word) */
        {"\n              EN=*\nJAF ,0001\nSAA 1\nJXZ ,0001\nSAA 2\n              ,0001=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "IF A=0 THEN\nA:=1\nIF X><0 THEN\nA:=2\nFI\nFI\nEXIT\n"},
        /* a local a jump goes through is an INTEGER POINTER (U43 fault e; our npl: GO L2 is JMP I L2, A=:"L2" STA L2) */
        {"\n              EN=*\nCOPY SL DA\nSTA ,0002\nJMP I ,0002\n              ,0002=*\n0\n)FILL\n%\n)LINE\n%\n\f", 0,
         "INTEGER POINTER L2=?\nEN:\nA:=L=:\"L2\"; GO L2\nINTEGER POINTER L2:=0\n"},
        /* a test inside an IF that jumps to that IF's end label is no IF .. GO (the outer FI takes the label): it is read
         * from its SKP line as an IF of its own (J17 ICHAI; our npl: IF A>>T THEN T:=44; IF T>>A THEN EXIT FI FI gives
         * SKP SA DT MLST, JMP ,0001, SAT 44, SKP ST DA MLST, JMP ,0002, EXIT, labels ,0002 ,0001 at one word) */
        {"\n              EN=*\nSKP SA DT MLST\nJMP ,0004\nSAT 44\nSKP ST DA MLST\nJMP ,0004\nEXIT\n              ,0004=*\nION\n"
         "EXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF A>>T THEN\nT:=44\nIF T>>A THEN\nEXIT\nFI\nFI\n"},
        /* a test that jumps to the end label of an OUTER block (not the innermost open one) is IF .. GO, the label written
         * after the FIs: measured on the real NPL-1896D 2026-12-21 (006-S3FS probes-round12 RP04, the shape of SPACI
         * 047262): IF A=0 GO L6 inside two IFs whose ends are the same word as L6 gives JAZ L6, and ,0005 ,0001 L6=* at
         * one word, 0 errors, the real MAC 0 diagnostics */
        {"\n              EN=*\nSAA 1\nJAZ ,0001\nSAA 2\nJAZ ,0002\nSAA 3\nJAZ ,0001\nSAA 4\nJAZ ,0001\nSAA 5\nJMP ,0003\n"
         "              ,0002=*\nSAA 7\nJAZ ,0001\nJAP ,0004\nSAA 10\nJMP ,0005\n              ,0004=*\nJAZ ,0001\nSAX 1\n"
         "              ,0003=*\nAAA 1\n              ,0005=*\nSAA 177772\nEXIT\n              ,0001=*\nSAX 2\nJMP ,0003\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "A:=3\nIF A=0 GO L1\nA:=4\nIF A=0 GO L1\n"},
        /* a label named by an IF .. GO earlier, outside the IF that ends there: no IF .. THEN for it, the label is
         * written (U42 SNDRF: IF A><0 GO L11 then an IF ending at ,0011 lost L11 and failed the proof) */
        {"\n              EN=*\nJAZ ,0001\nJAF ,0002\nSAA 1\n              ,0001=*\nJXZ ,0002\nSAA 2\n              ,0002=*\n"
         "EXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF X=0 GO L2\nA:=2\nL2:\n"},
        /* tests that read both as an OR chain (on TRUE to the body label right after them, the last on FALSE) and as an
         * AND (on FALSE to that body label): the OR chain (U43 TBREA "A=17 OR .. OR A=32" failed the proof as AND) */
        {"\n              EN=*\nSAT 17\nSKP ST DA UEQ\nJMP ,0007\nSAT 20\nSKP ST DA UEQ\nJMP ,0007\nSAT 32\nSKP ST DA EQL\n"
         "JMP ,0010\n              ,0007=*\nAAA 1\n              ,0010=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF A=17 OR A=20 OR A=32 THEN\nA+1\nFI\n"},
        /* round 15, U43 TECHO: a load from a DISP field stays inside the condition (our npl: IF X:=DM11><6510 AND
         * X><6520 THEN is LDX ,B DM11, LDT (6510, SKP ST DX UEQ, JMP, LDT (6520, SKP ST DX UEQ, JMP) */
        {"\n              EN=*\nLDX -11,B\nLDT (6510\nSKP ST DX UEQ\nJMP ,0001\nLDT (6520\nSKP ST DX UEQ\nJMP ,0001\nAAA 1\n"
         "              ,0001=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF X:=DM11><6510 AND X><6520 THEN\nA+1\nFI\n"},
        /* round 15, U43 TECHO 000052-000114: ELSE whose end is also the end of the IF around it and of an AND of NBIT
         * tests in the ELSE part (our npl compiles this text to these words, its labels ,0005 ,0004 ,0001 at one word;
         * the source: IF X:=ECHOTAB><0 THEN .. IF A<0 THEN .. ELSE IF DFLAG NBIT 5SPEC AND A NBIT 5HDUP THEN) */
        {"\n              EN=*\nLDX -11,B\nJXZ ,0001\nJAP ,0002\nLDT (6510\nSKP ST DX UEQ\nJMP ,0003\nAAA 1\n"
         "              ,0003=*\nJMP ,0001\n              ,0002=*\nLDA -12,B\nBSKP ZRO 20 DA\nJMP ,0001\n"
         "BSKP ZRO 30 DA\nJMP ,0001\nAAA 2\n              ,0001=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF X:=DM11><0 THEN\nIF A<0 THEN\nIF X><6510 THEN\nA+1\nFI\nELSE\nIF DM12 NBIT 2 AND A NBIT 3 THEN\nA+2\nFI\nFI\nFI\n"},
        /* round 15, U45 CLE5S: a plain jump inside an IF to the IF's end label that is no ELSE jump is GO Ln, and the
         * label is written after FI (our npl: IF A=0 THEN A+1; GO L1; FI; L1: gives JAF ,0001, AAA 1, JMP L1, labels
         * ,0001 and L1 at one word) */
        {"\n              EN=*\nJAF ,0001\nAAA 1\nJMP ,0001\n              ,0001=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF A=0 THEN\nA+1; GO L1\nFI\nL1:\n"},
        /* round 15: a test against 0 with the sides exchanged, SKP Sr cc (our npl: IF A<=0 THEN is SKP SA GRE, JMP;
         * IF T>0 THEN is SKP ST LST, JMP; J20 BYTGE) */
        {"\n              EN=*\nSKP SA GRE\nJMP ,0001\nAAA 1\n              ,0001=*\nSKP ST LST\nJMP ,0002\nAAA 2\n"
         "              ,0002=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF A<=0 THEN\nA+1\nFI\nIF T>0 THEN\nA+2\nFI\n"},
        /* round 15: RADD with its flags first, as the words' decoder writes it (our npl: A- is COPY DA SA CM2, T-, is
         * COPY DT ST CM1, D+1 is RADD DD AD1, L-1 is RADD DL CM1) */
        {"\n              EN=*\nRADD CM2 CLD SA DA\nRADD CM1 CLD ST DT\nRADD AD1 DD\nRADD CM1 DL\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "A-\nT-,\nD+1\nL-1\n"},
        /* round 16, U43 TBREAK 000121-000126: an AND whose second test loads another variable first (our npl: IF X:=DM45
         * BIT 5 AND L1 BIT 7 THEN is LDX ,B DM45, BSKP ONE DX 50, JMP, LDA L1, BSKP ONE DA 70, JMP; the source: IF
         * X:=TINFO BIT 58BIT AND CHARN BIT 7 THEN), not two nested IFs */
        {"\n              EN=*\nLDX -45,B\nBSKP ONE 50 DX\nJMP ,0001\nLDA L1\nBSKP ONE 70 DA\nJMP ,0001\nAAA 1\n"
         "              ,0001=*\nEXIT\n              L1=*\n0\n)FILL\n%\n)LINE\n%\n\f",
         0, "IF X:=DM45 BIT 5 AND L1 BIT 7 THEN\nA+1\nFI\n"},
        /* round 16 layout: a GO after a plain statement is on its line (the training sources: 672 joined, 318 alone),
         * an EXIT stays on its own line (109 joined, 126 alone); our npl writes the same words for both layouts */
        {"\n              EN=*\n              ,0001=*\nAAA 1\nJMP ,0001\nSAA 2\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "L1:\nA+1; GO L1\nA:=2\nEXIT\n"},
        /* round 17: RAND and RORA with no fields (our npl: "CALL X; 0/\0" is JPL I (X, RAND; 0\/0 is RORA; J06 BDTOU
         * "CALL SNDBUF; 0/\0") */
        {"\n              EN=*\nJPL I (XY\nRAND\nRORA\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "CALL XY\n0/\\0\n0\\/0\n"},
        /* round 17: RADD ST DP and the JMP words after it (our npl: T GOSW L1,L2,L3 is RADD ST DP, JMP L1, JMP L2,
         * JMP L3; J08 HOSTI) */
        {"\n              EN=*\nRADD ST DP\nJMP ,0001\nJMP ,0002\nJMP ,0003\n              ,0001=*\nSAA 1\n"
         "              ,0002=*\nSAA 2\n              ,0003=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         0, "T GOSW L1,L2,L3\nL1:\nA:=1\nL2:\nA:=2\nL3:\nEXIT\n"},
        /* round 17: the K register (our npl: K:=1 is BSET ONE SSK, K:="0" BSET ZRO SSK, IF K THEN BSKP ONE SSK, JMP; the
         * words' decoder writes SSK as 20; J06 T1XEX). BSET ZRO is K:="0", never K:=0: the real NPL-1896D refuses the
         * bare 0 (ILL. OPERATION -K-, no word; probes FK01..FK27, 025-S3IRPIT on the real NPL 2026-12-25) */
        {"\n              EN=*\nBSET ONE 20\nBSET ZRO 20\nBSKP ONE 20\nJMP ,0001\nSAA 1\n              ,0001=*\nEXIT\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "K:=1\nK:=\"0\"\nIF K THEN\nA:=1\nFI\n"},
        /* 006-S3FS round 13: BSET ZRO 0 (written BSET) and BSET ONE 0 with no D field are 0 BZERO "0" and
         * 0 BONE "0" (real NPL-1896D, probe BS01 in probes-round13; 0 BZERO 0 with an unquoted 0 is ILL. OPERATION
         * there). The real sources write the same (0 BZERO "0", 0 BONE "0") */
        {"\n              EN=*\nBSET\nBSET ONE 0\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0, "0 BZERO \"0\"\n0 BONE \"0\"\n"},
        /* round 19: JMP I (NAME to an outside name that is not an entry: GO FAR NAME (our npl: JMP I (NAME, stmt.inc
         * 1670-1675; the name also goes into a )KILL line, which makes no word; J06 SETST "GO TSTOWFL", the made name
         * R36) */
        {"\nXY=123\n              EN=*\nSAA 1\nJMP I (XY\n)FILL\n%\n)LINE\n%\n\f", 1, "A:=1; GO FAR XY\n"},
        /* round 20: CALL FAR / GO FAR to a label of this SUBR (our npl, measured: "BB: A:=1; EXIT" and "CALL FAR BB;
         * GO FAR BB" give JPL I (,BB and JMP I (,BB; U41 SPLRE "CALL FAR STPOTTABLE", "GO FAR ESPLRE") */
        {"\n              ,0001=*\nSAA 1\nEXIT\n              EN=*\nJPL I (,0001\nJMP I (,0001\n)FILL\n%\n)LINE\n%\n\f",
         0, "CALL FAR L1; GO FAR L1\n"},
        /* 006-S3FS RV1 026706: a * line inside the ELSE part names the label that ends the IF (JAP ,0002 inside an IF
         * of the ELSE part); the label is written after FI, at the same word, as for GO (our npl: "FI" then "L2:" puts
         * both labels at one word). Before, *JAP L2 named a label the text lacked and assembled as 130000 */
        {"\n              EN=*\nJAF ,0001\nSAA 1\nJMP ,0002\n              ,0001=*\nJAF ,0003\nSAA 3\nJAP ,0002\n"
         "              ,0003=*\nSAA 2\n              ,0002=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         /* since round 12 (RP04: a test to an OUTER block's end is IF .. GO, JAP is IF A>=0 GO, RG07) the * line is
          * IF A>=0 GO L2; the label is still written after FI */
         0, "IF A>=0 GO L2\nFI\nA:=2\nFI\nL2:\nEXIT\n"},
        /* 006-S3FS SEPOB 056713 JMP to a word written as a number (171047): a label a jump names is no INTEGER (our
         * npl: GO to an INTEGER is "ILL. OPERATION"); the label stays a label and the word a * line */
        {"\n              EN=*\nJMP ,0001\n              ,0001=*\n171047\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "GO L1\nL1:\n*171047\n"},
        /* 006-S3FS join 157415-160067 (round 14): a JMP to the word after the jump back that is no test but a plain
         * GO (here behind A+3) is no WHILE of a DO; before, the jump back was read as OD, which writes the end label
         * with no name, and GO L76 named a label the text lacked (our mac gave JMP 0, word 124000 against 124060). The
         * label a jump names is written */
        {"\n              EN=*\n              ,0066=*\nLDA ,0001\nJAZ ,0077\nAAA 2\nJMP ,0077\nAAA 3\nJMP ,0076\n"
         "              ,0077=*\nAAA 1\nJMP ,0066\n              ,0076=*\nEXIT\n              ,0001=*\n5\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "GO L76\nL77:\nA+1; GO L66\nL76:\nEXIT\n"},
        /* the same jump as the jump of an ELSE (right before the label of an IF): NPL's ELSE jumps to its FI, which
         * inside a DO is the word of the jump back, never the word after it; read as DO .. IF .. ELSE .. FI .. OD the
         * jump landed one word early (our npl and mac, the words differ by 1) */
        {"\n              EN=*\n              ,0066=*\nLDA ,0001\nJAZ ,0077\nJMP ,0076\n              ,0077=*\nAAA 1\n"
         "JMP ,0066\n              ,0076=*\nEXIT\n              ,0001=*\n5\n)FILL\n%\n)LINE\n%\n\f",
         /* now L66 and an IF .. ELSE whose FI is the word after the jump back (our npl and mac: words equal) */
         0, "L66:\nIF A:=L1><0 THEN\nELSE\nA+1; GO L66\nFI\nEXIT\n"},
        /* 006-S3FS join 135075-135301: a POINTER local (AND I) loaded plain in a test is "NAME"; IF A=L1 was LDT I L1
         * (word 051042 against 050042). Our npl and real NPL-1896D (PT01, probes-round15): IF A="L1" is LDT L1 */
        {"\n              EN=*\nAND I ,0001\nLDT ,0001\nSKP ST DA EQL\nJMP ,0002\nSAA 1\n              ,0002=*\nEXIT\n"
         "              ,0001=*\n246\n)FILL\n%\n)LINE\n%\n\f",
         0, "A/\\L1\nIF A=\"L1\" THEN\n"},
        /* RADD with AD1 or ADC (real NPL-1896D, probes-round15: RA01 X+A+1 RADD SA DX AD1, RA07 X+D+1 RADD SD DX AD1,
         * RA02 T+A+C RADD SA DT ADC, RA03 A+T+C RADD ST DA ADC). RADD AD1 / ADC with no source is r+0+1 / r+0+C
         * (real NPL-1896D RA04 X+0+1 RADD DX AD1, RA05 A+0+1; our npl the same since the RQ probes, RQ01-RQ58) */
        {"\n              EN=*\nRADD AD1 SA DX\nRADD ADC ST DA\nRADD AD1 DX\nRADD ADC DT\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "X+A+1\nA+T+C\nX+0+1\nT+0+C\n"},
        /* any instruction through I makes the local a pointer of that register's width (real NPL-1896D, probes RB01,
         * RC01, RC03: A:=QQ is LDA I QQ with INTEGER POINTER QQ, AD=:PP STD I PP with DOUBLE POINTER PP, TAD:=TP
         * LDF I TP with TRIPLE POINTER TP, 0=:QQ STZ I QQ; 006-S3FS XWFIL LDA I, ACOPY STD I) */
        {"\n              EN=*\nLDA I ,0001\nEXIT\n              ,0001=*\n4004\n)FILL\n%\n)LINE\n%\n\f", 0,
         "INTEGER POINTER L1=?\nEN:\nA:=L1\nEXIT\nINTEGER POINTER L1:=4004\n"},
        {"\n              EN=*\nSTD I ,0001\nEXIT\n              ,0001=*\n147417\n)FILL\n%\n)LINE\n%\n\f", 0,
         "DOUBLE POINTER L1=?\nEN:\nAD=:L1\nEXIT\nDOUBLE POINTER L1:=147417\n"},
        {"\n              EN=*\nLDF I ,0001\nSTZ I ,0002\nEXIT\n              ,0001=*\n3752\n              ,0002=*\n5\n"
         ")FILL\n%\n)LINE\n%\n\f",
         0, "INTEGER POINTER L2=?\nTRIPLE POINTER L1=?\nEN:\nTAD:=L1\n0=:L2\nEXIT\nTRIPLE POINTER L1:=3752\n"},
        /* a two- or three-word register through B or X: a DOUBLE or TRIPLE DISP name, its own also when an INTEGER name
         * has the same displacement (real NPL-1896D, probes RB03, RC02: AD:=DD6 is LDD ,B DD6, AD=:X.DD6 STD ,X DD6,
         * TAD:=TT4 LDF ,B TT4, I6 and D6 both DISP 6; 006-S3FS DMULT STD 6,B / LDD 6,B) */
        {"\n              EN=*\nLDA 6,B\nSTD 6,B\nLDD 6,X\nLDF -4,B\nEXIT\n)FILL\n%\n)LINE\n%\n\f", 0,
         "DISP 6; INTEGER D6; PSID\nDISP 6; DOUBLE DD6; PSID\nDISP 177774; TRIPLE TDM4; PSID\nEN:\nA:=D6\nAD=:DD6\n"
         "AD:=X.DD6\nTAD:=TDM4\n"},
        /* through I with two widths: no pointer, the word stays INTEGER and the lines * lines */
        {"\n              EN=*\nLDA I ,0001\nSTD I ,0001\nEXIT\n              ,0001=*\n5\n)FILL\n%\n)LINE\n%\n\f", 0,
         "INTEGER L1=?\nEN:\n*LDA I L1"},
    };
    /* the decoder writes a small negative number signed, and SAB like SAA (006-S3FS: SAA -6, SAB 6; real NPL-1896D,
     * probe RA01: B:=-3 is SAB 177775, the same word as SAB -3). The NPL text has the full 16-bit word, never a minus
     * sign (owner ruling 2026-12-22); our npl: T:=177600 is SAT 177600, the same word as T:=-200 */
    static const struct
    {
        const char *mac;
        const char *want;
    } SA[] = {
        {"\n              EN=*\nSAA -6\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "A:=177772\n"},
        {"\n              EN=*\nSAB 6\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "B:=6\n"},
        {"\n              EN=*\nSAT -200\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "T:=177600\n"},
        /* SAx 0 is x:="0" (real NPL-1896D, probes E03, RZ01-RZ03 in probes-round17: A:="0", T:="0", X:="0" are SAA 0,
         * SAT 0, SAX 0; x:=0 is COPY Dx, RG01) */
        {"\n              EN=*\nSAA 0\nSAT 0\nSAX 0\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "A:=\"0\"\nT:=\"0\"\nX:=\"0\"\n"},
        /* the carry added: A:=A+C is COPY SA DA ADC (real NPL-1896D, probe SA01: D+T; A:=A+C is RADD ST DD, COPY SA
         * DA ADC; a bare A+C is ILL. OPERATION -C-; probe Y56 T:=A+C is COPY SA DT ADC); the decoder writes ADC
         * first (006-S3FS, 57 lines after RADD .. DD) */
        {"\n              EN=*\nRADD ST DD\nCOPY ADC SA DA\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "D+T\nA:=A+C\n"},
        /* no source register: D:=1 and D:=0+1 are COPY DD AD1 (real NPL-1896D, probes RJ03-RJ04 in the 006-S3FS
         * measurement folder, probes-round18) */
        {"\n              EN=*\nCOPY AD1 DD\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "D:=1\n"},
        /* no source register, the carry or 1 alone: r:=0+C is COPY Dr ADC and r:=0+1 is COPY Dr AD1 for A, D, T, L, X,
         * B (real NPL-1896D, probes RK01-RK14 in tests/npl/probes; our npl writes the same since it was fixed) */
        {"\n              EN=*\nCOPY ADC DA\nCOPY ADC DT\nCOPY AD1 DA\nCOPY AD1 DX\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "A:=0+C\nT:=0+C\nA:=0+1\nX:=0+1\n"},
        /* a DOUBLE / TRIPLE POINTER DISP field through B, and a DOUBLE / TRIPLE ARRAY DISP field indexed by X (real
         * NPL-1896D, probes SN10, SN12, SN32, SN33 in the 006-S3FS measurement folder, probes-round19: DISP 11; DOUBLE
         * POINTER DP; PSID, AD:=DP is LDD I,B and AD=:DP STD I,B; TAD:=FP of a DISP 167 pointer LDF I,B; AD:=DR(X) of a
         * DISP 12 DOUBLE ARRAY is LDD ,X ,B; TAD:=FR(X) LDF ,X ,B) */
        {"\n              EN=*\nLDD I 11,B\nSTD I 11,B\nLDF I 167,B\nLDD ,B ,X 12\nLDF ,B ,X 75\nEXIT\n)FILL\n%\n)LINE\n%"
         "\n\f",
         "DISP 11; DOUBLE POINTER QD11; PSID\nDISP 167; TRIPLE POINTER QT167; PSID\nDISP 12; DOUBLE ARRAY ED12(3); "
         "PSID\nDISP 75; TRIPLE ARRAY ET75(3); PSID\nEN:\nAD:=QD11\nAD=:QD11\nTAD:=QT167\nAD:=ED12(X)\nTAD:=ET75(X)\n"},
        /* GO through an INTEGER POINTER DISP field (real NPL-1896D, probe SN15, probes-round19: DISP 34; INTEGER POINTER
         * IP; PSID, GO IP is JMP I,B IP) */
        {"\n              EN=*\nLDA I 34,B\nJMP I 34,B\n)FILL\n%\n)LINE\n%\n\f",
         "DISP 34; INTEGER POINTER Q34; PSID\nEN:\nA:=Q34; GO Q34\n"},
        /* IF .. GO to an INTEGER POINTER: the jump on TRUE is JMP I (real NPL-1896D, probe SB01: INTEGER POINTER QQ,
         * IF A=73 GO QQ is SAT 73, SKP ST DA UEQ, JMP I QQ; 006-S3FS SEPST 042237) */
        {"\n              EN=*\nSAT 73\nSKP ST DA UEQ\nJMP I ,0001\nEXIT\n              ,0001=*\n4004\n"
         ")FILL\n%\n)LINE\n%\n\f",
         "IF A=73 GO L1\n"},
        /* an INTEGER POINTER DISP field through B (real NPL-1896D, probe SC01: DISP 1; INTEGER POINTER IP; PSID, then
         * A:=IP is LDA I,B IP, A=:IP STA I,B, X:=IP LDX I,B, MIN IP MIN I,B, CALL IP JPL I,B; A:=X.IP is ILL.
         * OPERATION, so only B; 006-S3FS LDA I 1,B) */
        {"\n              EN=*\nLDA I 1,B\nSTA I 1,B\nLDX I 1,B\nMIN I 1,B\nJPL I 1,B\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "DISP 1; INTEGER POINTER Q1; PSID\nEN:\nA:=Q1=:Q1\nX:=Q1\nMIN Q1\nCALL Q1\n"},
        /* the other one-word instructions through the same DISP pointer (real NPL-1896D, probes RH01, RH02: DISP 171;
         * INTEGER POINTER IP; PSID, T:=IP is LDT I,B IP, A-IP SUB I,B, A+IP ADD I,B, 0=:IP STZ I,B, T=:IP STT I,B,
         * A/\IP AND I,B; 0 errors; 006-S3FS LDT I 171,B 14 lines) */
        {"\n              EN=*\nLDT I 171,B\nSUB I 171,B\nADD I 171,B\nSTZ I 171,B\nSTT I 171,B\nAND I 171,B\n"
         "EXIT\n)FILL\n%\n)LINE\n%\n\f",
         "DISP 171; INTEGER POINTER Q171; PSID\nEN:\nT:=Q171\nA-Q171+Q171\n0=:Q171\nT=:Q171\nA/\\Q171\n"},
        /* through B and X: an INTEGER ARRAY DISP field indexed by X (real NPL-1896D, probe SD01: DISP 5; INTEGER ARRAY
         * DA(3); PSID, A:=DA(X) is LDA ,X ,B ,DA, MIN DA(X) MIN ,X ,B; 006-S3FS MIN ,B ,X 104) */
        {"\n              EN=*\nMIN ,B ,X 104\nLDT ,B ,X -10\nADD ,B ,X 104\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "DISP 104; INTEGER ARRAY E104(3); PSID\nDISP 177770; INTEGER ARRAY EM10(3); PSID\nEN:\nMIN E104(X)\n"
         "T:=EM10(X)\nA+E104(X)\n"},
        /* IF a OR b GO L: the TRUE tests jump to a label in front of the JMP to L (real NPL-1896D, probe SE01: IF A=100
         * OR A=56 GO L1 is SAT 100, SKP ST DA UEQ, JMP ,0001, SAT 56, SKP ST DA UEQ, ,0001=*, JMP L1; probe SB01 the
         * same with JMP I QQ; 006-S3FS 031336) */
        {"\n              EN=*\n              ,0002=*\nSAA 1\nSAT 100\nSKP ST DA UEQ\nJMP ,0001\nSAT 56\n"
         "SKP ST DA UEQ\n              ,0001=*\nJMP ,0002\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "IF A=100 OR A=56 GO L2\n"},
        {"\n              EN=*\nSAT 15\nSKP ST DA UEQ\nJMP ,0001\nSAT 20\nSKP ST DA UEQ\nJMP ,0001\nSAT 25\n"
         "SKP ST DA UEQ\n              ,0001=*\nJMP I ,0002\nEXIT\n              ,0002=*\n4004\n)FILL\n%\n)LINE\n%\n\f",
         "IF A=15 OR A=20 OR A=25 GO L2\n"},
        /* a test and a jump through an INTEGER POINTER local is IF .. GO with the pointer's name (real NPL-1896D, probe
         * SN01 in probes-round19: IF A BIT 17 GO QQ is BSKP ZRO DA 170, JMP I QQ; IF A NBIT 16 GO QQ BSKP ONE DA 160;
         * 006-S3FS 051451 "BSKP ZRO 170 DA, JMP I ,0022") */
        {"\n              EN=*\nBSKP ZRO 170 DA\nJMP I ,0002\nBSKP ONE 160 DA\nJMP I ,0002\nEXIT\n              ,0002=*\n"
         "4004\n)FILL\n%\n)LINE\n%\n\f",
         "IF A BIT 17 GO L2\nIF A NBIT 16 GO L2\n"},
        /* IF D=0 GO through a pointer (real NPL-1896D, probe SN25: IF D=0 GO LB is SKP DD UEQ, JMP LB; 006-S3FS 072620
         * "SKP DD UEQ, JMP I ,0027") */
        {"\n              EN=*\nSKP DD UEQ\nJMP I ,0002\nEXIT\n              ,0002=*\n4004\n)FILL\n%\n)LINE\n%\n\f",
         "IF D=0 GO L2\n"},
        /* IF A=0 / A=T GO FAR (real NPL-1896D, probes SN02, SN03: SKP DA UEQ / SKP ST DA UEQ, JMP I (QQ; 006-S3FS 026000
         * "SKP DA UEQ, JMP I (UNLQ", 061044 "SKP ST DA UEQ, JMP I (,0003") */
        {"\n              EN=*\nSKP DA UEQ\nJMP I (QQ\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "IF A=0 GO FAR QQ\n"},
        {"\n              EN=*\n              ,0003=*\nSKP ST DA UEQ\nJMP I (,0003\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "IF A=T GO FAR L3\n"},
        /* JNC back to a label is the OD of FOR X DO (real NPL-1896D, probes FX01-FX03 in probes-round20: X:=-20; A:=0;
         * FOR X DO A+1 OD is SAX 177760, COPY DA, ,0001=*, AAA 1, JNC ,0001; an IF inside ends at the JNC (FX02);
         * 006-S3FS MPYAT 033676 "JNC ,0004", with no label after it) */
        {"\n              EN=*\nSAX -20\nCOPY DA\n              ,0004=*\nAAA 1\nJNC ,0004\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "FOR X DO\nA+1\nOD\nEXIT\n"},
        {"\n              EN=*\nSAX -20\n              ,0001=*\nBSKP ONE 70 DA\nJMP ,0003\nAAA 1\n"
         "              ,0003=*\nJNC ,0001\nEXIT\n)FILL\n%\n)LINE\n%\n\f",
         "FOR X DO\nIF A BIT 7 THEN\nA+1\nFI\nOD\nEXIT\n"},
        /* COPY SA DA is A=:A (real NPL-1896D, probe XA01 in probes-round20: A=:A is COPY DA SA, the same word; A:=A
         * writes no word, RJ05; 006-S3FS 11664) */
        {"\n              EN=*\nCOPY SA DA\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "\nA=:A\nEXIT\n"},
        /* ... and nothing chains on it: A:=A=:T would lose the word, A:=A writes none (RJ05; U41 SGMTY 000272 failed
         * its proof with "A:=A=:T=:L") */
        {"\n              EN=*\nCOPY SA DA\nCOPY SA DT\nEXIT\n)FILL\n%\n)LINE\n%\n\f", "\nA=:A\nA=:T\nEXIT\n"},
        /* data words written as the real source writes them (owner 2026-12-22; NDInsight SINTRAN/NPL-SOURCE/NPL/
         * 5P-P2-MON60.NPL): a run of words no line names is one INTEGER ARRAY at its place (line 357 INTEGER ARRAY
         * PM104:=(5TM,5TMUNIT)), with no NAME=? in the head (006-S3FS RDISK had L4=?..L100=? on 8 lines, none named
         * before its place). Our npl: INTEGER ARRAY L4:=(54070,50070,140067) gives the words of three INTEGERs. */
        {"\n              EN=*\nEXIT\n              ,0001=*\n5\n              ,0002=*\n6\n              ,0003=*\n7\n)FILL\n%"
         "\n)LINE\n%\n\f",
         "SUBR EN\nEN:\nEXIT\nINTEGER ARRAY L1:=(5,6,7)\n"},
        /* ... a word named on a line before its place keeps NAME=? and its own INTEGER, and cuts the run */
        {"\n              EN=*\nLDA ,0002\nEXIT\n              ,0001=*\n5\n              ,0002=*\n6\n              ,0003=*\n7"
         "\n              ,0004=*\n10\n)FILL\n%\n)LINE\n%\n\f",
         "SUBR EN\nINTEGER L2=?\nEN:\nA:=L2\nEXIT\nINTEGER L1:=5\nINTEGER L2:=6\nINTEGER ARRAY L3:=(7,10)\n"},
        /* ... a word named only after its place needs no NAME=? (line 659 INTEGER INZPRT:=INZRTP is declared at its
         * place) */
        {"\n              EN=*\nJMP ,0003\n              ,0001=*\n5\n              ,0003=*\nLDA ,0001\nEXIT\n)FILL\n%\n)LINE"
         "\n%\n\f",
         "SUBR EN\nEN:\n"},
        /* ... nor one named before its place only quoted (line 428 A:="INZPRT", declared at line 659, no =? in the
         * file; our npl: A:="L2" before INTEGER L2:=7 gives LDA (L2 with or without INTEGER L2=?) */
        {"\n              EN=*\nLDA (,0001\nEXIT\n              ,0001=*\n5\n)FILL\n%\n)LINE\n%\n\f", "SUBR EN\nEN:\n"},
        /* ... and at most 12 values a line: the next line takes the name of its first word */
        {"\n              EN=*\nEXIT\n              ,0001=*\n1\n              ,0002=*\n2\n              ,0003=*\n3\n"
         "              ,0004=*\n4\n              ,0005=*\n5\n              ,0006=*\n6\n              ,0007=*\n7\n"
         "              ,0010=*\n10\n              ,0011=*\n11\n              ,0012=*\n12\n              ,0013=*\n13\n"
         "              ,0014=*\n14\n              ,0015=*\n15\n)FILL\n%\n)LINE\n%\n\f",
         "INTEGER ARRAY L1:=(1,2,3,4,5,6,7,10,11,12,13,14)\nINTEGER L15:=15\n"},
    };
    for (size_t i = 0; i < sizeof SA / sizeof SA[0]; i++)
    {
        npl_rev_ctx ctx;
        npl_rev_result rv;
        int rc;
        memset(&ctx, 0, sizeof ctx);
        ctx.subr_names = "EN";
        ctx.words = 1;
        rc = npl_reverse_ctx(SA[i].mac, strlen(SA[i].mac), &ctx, &rv);
        CHECK(rc == 0 && rv.npl && strstr(rv.npl, SA[i].want) != NULL, "words SA %zu: want \"%s\", got %s", i,
              SA[i].want, rc == 0 && rv.npl ? rv.npl : rv.reason);
        npl_rev_free(&rv);
    }
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++)
    {
        npl_rev_ctx ctx;
        npl_rev_result rv;
        int rc;
        memset(&ctx, 0, sizeof ctx);
        ctx.outside_lines = T[i].outside;
        ctx.subr_names = "EN";
        rc = npl_reverse_ctx(T[i].mac, strlen(T[i].mac), &ctx, &rv);
        CHECK(rc == 1 || !rv.npl || !strstr(rv.npl, T[i].want),
              "words %zu: read without ctx.words it already gives the text", i);
        npl_rev_free(&rv);
        ctx.words = 1;
        rc = npl_reverse_ctx(T[i].mac, strlen(T[i].mac), &ctx, &rv);
        CHECK(rc == 0 && rv.npl && strstr(rv.npl, T[i].want) != NULL, "words %zu: want \"%s\", got %s", i,
              T[i].want, rc == 0 && rv.npl ? rv.npl : rv.reason);
        npl_rev_free(&rv);
    }
    /* a SUBR line with many names is written whole: 006-S3FS MDLFI has 19 names (106063); the line was cut at 63
     * characters (char s[64]), so 9 names were lost from the SUBR line while npl-rev still took them as entries */
    {
        static const char NAMES[] = "MDLFI,UKPAR,UDDEV,USUNI,EWLIM,EDIER,CLTHI,DFCEN,UKFNC,UKTAB,NOVAL,MBDCN,ILADR,"
                                    "ILDWD,DTRER,AAAAA,BBBBB,CCCCC,DDDDD";
        static const char MAC[] = "\n              MDLFI=*\nEXIT\n)FILL\n%\n)LINE\n%\n\f";
        npl_rev_ctx ctx;
        npl_rev_result rv;
        int rc;
        memset(&ctx, 0, sizeof ctx);
        ctx.subr_names = NAMES;
        ctx.words = 1;
        rc = npl_reverse_ctx(MAC, strlen(MAC), &ctx, &rv);
        CHECK(rc == 0 && rv.npl && strstr(rv.npl, "SUBR MDLFI,UKPAR,") && strstr(rv.npl, ",DDDDD\n"),
              "a SUBR line of 19 names is written whole, got %s", rc == 0 && rv.npl ? rv.npl : rv.reason);
        npl_rev_free(&rv);
    }
    /* a SUBR name list longer than the 126-character line is written over lines between @ICR and @CR;, as the real
     * sources do (RP-P2-MONCALLS.NPL 3162-3165: @ICR, SUBR URT01,...,URT08, then 5 spaces URT09,...,UFELL; then @CR;);
     * the first line and each continuation at most 64 characters, the longest of the 8 such lists in the real sources
     * (CC-P2-N500.NPL 179). Our npl compiles it to the same words (npl.c cmd_wait, 58c3ec40d) */
    {
        static const char NAMES[] = "MDLFI,UKPAR,UDDEV,USUNI,EWLIM,EDIER,CLTHI,DFCEN,UKFNC,UKTAB,NOVAL,MBDCN,ILADR,"
                                    "ILDWD,DTRER,AAAAA,BBBBB,CCCCC,DDDDD,EEEEE,FFFFF,GGGGG";
        static const char SRC[] = "@ICR\nSUBR MDLFI,UKPAR,UDDEV,USUNI,EWLIM,EDIER,CLTHI,DFCEN,UKFNC,\n"
                                  "     UKTAB,NOVAL,MBDCN,ILADR,ILDWD,DTRER,AAAAA,BBBBB,CCCCC,\n"
                                  "     DDDDD,EEEEE,FFFFF,GGGGG;\n@CR;\nMDLFI:\nA:=1\nDDDDD:\nEXIT\nRBUS\n";
        static const char WANT[] = "@ICR\nSUBR MDLFI,UKPAR,UDDEV,USUNI,EWLIM,EDIER,CLTHI,DFCEN,UKFNC,\n"
                                   "     UKTAB,NOVAL,MBDCN,ILADR,ILDWD,DTRER,AAAAA,BBBBB,CCCCC,\n"
                                   "     DDDDD,EEEEE,FFFFF,GGGGG;\n@CR;\n";
        npl_result a, b;
        npl_rev_ctx ctx;
        npl_rev_result rv;
        int rc, same = 0;
        npl_compile(SRC, sizeof SRC - 1, &a);
        CHECK(a.mac_len > 0 && strstr(a.mac, "DDDDD=*") != NULL, "our npl: no MAC text for the @ICR SUBR list");
        memset(&ctx, 0, sizeof ctx);
        ctx.subr_names = NAMES;
        ctx.words = 1;
        rc = npl_reverse_ctx(a.mac, a.mac_len, &ctx, &rv);
        if (rc == 0 && rv.npl)
        {
            npl_compile(rv.npl, rv.npl_len, &b);
            same = b.mac_len == a.mac_len && memcmp(a.mac, b.mac, a.mac_len) == 0;
            npl_result_free(&b);
        }
        CHECK(rc == 0 && rv.npl && strstr(rv.npl, WANT) != NULL,
              "a SUBR list over 126 characters: want the @ICR form, got %s", rc == 0 && rv.npl ? rv.npl : rv.reason);
        CHECK(same, "a SUBR list over 126 characters: the words differ");
        npl_rev_free(&rv);
        npl_result_free(&a);
    }
}

int main(void)
{
    test_words();
    test_forms();
    test_star_line();
    test_outside();
    test_entries();
    test_text();
    test_refuse();
    test_probes();
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
