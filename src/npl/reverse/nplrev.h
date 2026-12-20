/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* nplrev.h - reverse NPL: MAC text as the NPL compiler writes it, back to NPL source (docs/npl/reverse-npl.md).
 *
 * The forward compiler writes one MAC instruction per NPL operation, so the reverse is the forward compiler's tables
 * (npl.h, npl_mem_form_at and the others) read backwards, plus forms measured in the probes (each rule names its probe).
 * A line with no known NPL form is written as a `*` line (the source had a MAC line there anyway). Where the structure
 * cannot be rebuilt (a compiler label that is not an IF, text outside a SUBR) the whole text is refused by name.
 *
 * Every result is proved before it is given out: the NPL text is compiled again with npl_compile and must give the
 * same MAC text, line for line. If it does not, the text is refused ("round trip: ...") - nothing unproved is written.
 */
#ifndef NPLREV_H
#define NPLREV_H

#include <stddef.h>

typedef struct
{
    char *npl; /* the NPL text (owned), or NULL when refused */
    size_t npl_len;
    int refused;      /* 1: no NPL text; reason says why */
    char reason[200]; /* "kind: detail"; the kind is the word before the colon */
    int lines_npl;    /* MAC lines given an NPL form */
    int lines_star;   /* MAC lines written as `*` lines */
} npl_rev_result;

/* Reverse one MAC text (the whole output of one compile). Returns 0 with NPL text, 1 when refused, -1 when memory ran out. */
int npl_reverse(const char *mac, size_t len, npl_rev_result *out);

/* What the MAC text cannot say, given by the caller (the unit round trip, tests/npl/test_nplrev_units.c):
 * outside_lines: the first lines after the leading empty line are declarations outside any SUBR (global names); they come
 *                back as declarations before the first SUBR and stay known as variables in every SUBR, or the text is
 *                refused ("outside text");
 * subr_names:    the names of the first SUBR ("NAME" or "N1,N2"), from a symbol list; NULL: RV1, RV2, ...
 * entries:       entry names of SUBRs the text does not hold (in a unit: the SUBRs before the routine). After the
 *                declarations the MAC text has one )FILL line per group of ENTRY_GROUP names: a SUBR that only names
 *                them writes nothing else (measured 2026-12-19), and the names come back as GO NAME / CALL NAME.
 * Set the fields not used to 0 (memset the struct). */
enum
{
    NPL_REV_ENTRY_GROUP = 6
};
/* words:         1: the MAC text was written from ND-100 words (tools/npl/disk-reverse.py), not by the compiler. It has
 *                no compiler marks: no )KILL lines, and its labels are either names from a symbol list or anonymous
 *                labels written ,nnnn. An anonymous label becomes an IF, ELSE, DO or WHILE only when the code shape
 *                is the forward compiler's (the label is used by that one jump, it lies ahead inside the enclosing
 *                part); any other becomes a user label Lnnnn (the octal digits without leading zeros), its jumps
 *                GO Lnnnn or IF cond GO Lnnnn, and a `*` line names it the same way. The outside lines are
 *                NAME=octal (a value from the symbol list) and come back as `*NAME=octal` lines before the first
 *                SUBR. Statements on the register just used join it as one chain (A:=L=:V), a register copy takes
 *                the form the sources write more often for its pair, COPY Dy is y:=0. The proof is not the MAC text (the compiler writes its own labels and )KILL lines): the NPL
 *                text must compile without errors here, and the caller compares the assembled words. */
typedef struct
{
    size_t outside_lines;
    const char *subr_names;
    const char *const *entries;
    size_t nentries;
    int words;
} npl_rev_ctx;
int npl_reverse_ctx(const char *mac, size_t len, const npl_rev_ctx *ctx, npl_rev_result *out);
void npl_rev_free(npl_rev_result *r);

#endif
