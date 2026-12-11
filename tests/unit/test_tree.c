/*
 * test_tree.c - the syntax tree planc_root() hands out, for good and for broken sources.
 *
 * docs/frontend-design.md 8: the parser must never crash or hang, and must always give a
 * tree. Two kinds of broken source are fed to planc_analyse():
 *   1. every prefix of a set of real probe programs from tests/oracle (a file cut short
 *      at each byte), for the ND-500 and for the ND-100;
 *   2. random mixes of the language's own words: the reserved words, the operators and
 *      the compiler commands from the front end's tables (planc_keyword_name,
 *      planc_op_name, planc_command_name), with names, numbers, strings and line ends.
 * For each, the tree is walked and checked (check_tree): the root is a FILE node, every
 * node has a known kind and a token inside the token list, no child is NULL, and no node
 * is reached twice (so no node hangs in two places and the walk cannot loop).
 * The lexer has the same kind of test for random bytes (lexer.never_crashes_on_any_bytes).
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

/* ---- the checks on one tree ------------------------------------------------------------ */

/* An open-addressing set of node addresses, to see a node reached twice. */
typedef struct
{
    const void **slot;
    size_t cap; /* a power of two */
    size_t n;
} ptr_set;

static size_t ptr_hash(const void *p, size_t cap)
{
    uintptr_t v = (uintptr_t)p;
    v ^= v >> 17;
    v *= (uintptr_t)0x9E3779B97F4A7C15ull;
    return (size_t)(v >> 7) & (cap - 1);
}

/* Returns 0 when p was in the set already. */
static int ptr_set_add(ptr_set *s, const void *p)
{
    size_t i;
    if ((s->n + 1) * 2 > s->cap)
    {
        ptr_set bigger;
        size_t k;
        bigger.cap = s->cap ? s->cap * 2 : 256;
        bigger.n = 0;
        bigger.slot = calloc(bigger.cap, sizeof *bigger.slot);
        for (k = 0; k < s->cap; k++)
        {
            if (s->slot[k])
            {
                ptr_set_add(&bigger, s->slot[k]);
            }
        }
        free(s->slot);
        *s = bigger;
    }
    for (i = ptr_hash(p, s->cap); s->slot[i]; i = (i + 1) & (s->cap - 1))
    {
        if (s->slot[i] == p)
        {
            return 0;
        }
    }
    s->slot[i] = p;
    s->n++;
    return 1;
}

typedef struct
{
    ptr_set seen;
    size_t ntokens;
    size_t faults;
    size_t errors; /* PLANC_NODE_ERROR nodes met */
    const char *what;
} tree_check;

static void fault(tree_check *c, const char *text)
{
    if (c->faults++ == 0)
    {
        printf("    %s: %s\n", c->what, text);
    }
}

static planc_walk_answer check_node(const planc_node *n, uint32_t depth, void *ctx)
{
    tree_check *c = ctx;
    size_t k;
    size_t nk;
    (void)depth;
    if (!ptr_set_add(&c->seen, n))
    {
        fault(c, "a node is reached twice");
        return PLANC_WALK_SKIP_KIDS; /* its children were checked the first time */
    }
    if ((unsigned)planc_node_get_kind(n) >= (unsigned)PLANC_NODE_KIND_COUNT)
    {
        fault(c, "a node of no known kind");
    }
    if (planc_node_get_kind(n) == PLANC_NODE_ERROR)
    {
        c->errors++;
    }
    if (planc_node_token(n) >= c->ntokens)
    {
        fault(c, "a node starts past the token list");
    }
    nk = planc_node_kid_count(n);
    for (k = 0; k < nk; k++)
    {
        if (!planc_node_kid(n, k))
        {
            fault(c, "a NULL child");
        }
    }
    if (planc_node_kid(n, nk) != NULL)
    {
        fault(c, "a child past the count");
    }
    return PLANC_WALK_ON;
}

/* Analyses one source and checks its tree. Returns the number of faults found. */
static size_t check_tree(const char *what, const char *text, size_t len, int machine)
{
    planc_options opt;
    planc_source *src = planc_source_from_buffer("TREE", text, len);
    planc_result *res;
    const planc_node *root;
    tree_check c;
    size_t walked;
    memset(&opt, 0, sizeof opt);
    opt.target_machine = machine;
    opt.data_layout = machine;
    res = planc_analyse(src, &opt);
    memset(&c, 0, sizeof c);
    c.what = what;
    planc_tokens(res, &c.ntokens);
    root = planc_root(res);
    if (!root)
    {
        fault(&c, "no tree");
    }
    else
    {
        if (planc_node_get_kind(root) != PLANC_NODE_FILE)
        {
            fault(&c, "the root is no FILE node");
        }
        walked = planc_walk(res, check_node, &c);
        if (!c.faults && walked != c.seen.n)
        {
            fault(&c, "the walk count differs from the nodes seen");
        }
    }
    free(c.seen.slot);
    planc_free(res);
    planc_source_free(src);
    return c.faults;
}

/* ---- the cases --------------------------------------------------------------------------- */

static char *slurp(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;
    if (!f)
    {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)n + 1);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (buf)
    {
        buf[n] = 0;
        *len = (size_t)n;
    }
    return buf;
}

/* A walk of a small good program: the nodes in the order planc_walk gives them, with
 * their depth (docs/algorithms.md 5.2 names the routine that makes each). */
typedef struct
{
    char out[1024];
    size_t len;
} shape_buf;

static planc_walk_answer add_shape(const planc_node *n, uint32_t depth, void *ctx)
{
    shape_buf *b = ctx;
    int w = snprintf(b->out + b->len, sizeof b->out - b->len, "%s%u%s", b->len ? " " : "",
                     (unsigned)depth, planc_node_kind_name(planc_node_get_kind(n)));
    if (w > 0 && (size_t)w < sizeof b->out - b->len)
    {
        b->len += (size_t)w;
    }
    return PLANC_WALK_ON;
}

static void t_walk_order(void)
{
    static const char text[] = "MODULE m\n"
                               "INTEGER : a\n"
                               "ROUTINE VOID,VOID : p\n"
                               "  3 =: a\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    planc_source *src = planc_source_from_buffer("WALK", text, sizeof text - 1);
    planc_result *res = planc_analyse(src, NULL);
    shape_buf b;
    size_t ndiag;
    memset(&b, 0, sizeof b);
    planc_diagnostics(res, &ndiag);
    CHECK_INT(ndiag, 0);
    CHECK_INT(planc_walk(res, add_shape, &b), 9);
    CHECK_STR(b.out, "0FILE 1MODULE 2DECL 2ROUTINE 3BLOCK 4EXPR 5STORE 6INT 6NAME");
    planc_free(res);
    planc_source_free(src);
}

static planc_walk_answer stop_at_second(const planc_node *n, uint32_t depth, void *ctx)
{
    size_t *count = ctx;
    (void)n;
    (void)depth;
    return ++*count == 2 ? PLANC_WALK_STOP : PLANC_WALK_SKIP_KIDS;
}

static void t_walk_skip_and_stop(void)
{
    static const char text[] = "MODULE m\nINTEGER : a\nENDMODULE\n";
    planc_source *src = planc_source_from_buffer("WALK", text, sizeof text - 1);
    planc_result *res = planc_analyse(src, NULL);
    size_t count = 0;
    /* the root says SKIP_KIDS, so the walk ends after one node */
    CHECK_INT(planc_walk(res, stop_at_second, &count), 1);
    planc_free(res);
    planc_source_free(src);
}

static void t_no_tree_when_lexer_only(void)
{
    static const char text[] = "MODULE m\nENDMODULE\n";
    planc_source *src = planc_source_from_buffer("LEX", text, sizeof text - 1);
    planc_options opt;
    planc_result *res;
    memset(&opt, 0, sizeof opt);
    opt.lexer_only = 1;
    res = planc_analyse(src, &opt);
    CHECK(planc_root(res) == NULL);
    CHECK_INT(planc_walk(res, add_shape, NULL), 0);
    planc_free(res);
    planc_source_free(src);
}

static void t_kind_names(void)
{
    int k;
    for (k = 0; k < PLANC_NODE_KIND_COUNT; k++)
    {
        CHECK(planc_node_kind_name((planc_node_kind)k)[0] != 0);
    }
    CHECK_STR(planc_node_kind_name(PLANC_NODE_KIND_COUNT), "");
    CHECK_STR(planc_node_kind_name(PLANC_NODE_LIST), "LIST");
}

/* The messages of one source on one machine, "line text|line text|...". */
static void messages_of(const char *text, int machine, char *out, size_t cap)
{
    planc_options opt;
    planc_source *src = planc_source_from_buffer("FT", text, strlen(text));
    planc_result *res;
    const planc_diag *d;
    size_t n;
    size_t i;
    size_t len = 0;
    memset(&opt, 0, sizeof opt);
    opt.target_machine = machine;
    opt.data_layout = machine;
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &n);
    out[0] = 0;
    for (i = 0; i < n; i++)
    {
        int w = snprintf(out + len, cap - len, "%s%u %s", len ? "|" : "", (unsigned)d[i].line,
                         d[i].text);
        if (w > 0 && (size_t)w < cap - len)
        {
            len += (size_t)w;
        }
    }
    planc_free(res);
    planc_source_free(src);
}

/* A condition word where a statement of an inner list starts ends that list. Before, the
 * parser read the word again forever (found by random_words_give_a_tree). The texts are
 * what PLANC-500 G and PLANC-100 F printed for probes FT01 to FT03
 * (docs/measurements/condition-word-in-inner-list-2026-12-11.md). */
static void t_condition_word_ends_inner_list(void)
{
    static const char *const src[3] = {
        "MODULE m\nINTEGER ARRAY : stack(0:100)\nROUTINE VOID,VOID : p\nINTEGER : a\n"
        "IF a = 1 THEN OVERFLOW\nENDIF\n1 =: a\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:100)\nROUTINE VOID,VOID : p\nINTEGER : a\n"
        "DO OVERFLOW\nENDDO\n1 =: a\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:100)\nROUTINE VOID,VOID : p\nINTEGER : a\n"
        "IF a = 1 THEN 1 =: ROUTINEERROR\nENDIF\n1 =: a\nENDROUTINE\nENDMODULE\n"};
    static const char *const want[3] = {
        "5 EXPECTS \"ENDIF\" ILLEGAL SYNTAX \"OVERFLOW\"|5 ILLEGAL SYNTAX \"OVERFLOW\"|"
        "6 ILLEGAL SYNTAX \"ENDIF\"",
        "5 EXPECTS \"ENDDO\" ILLEGAL SYNTAX \"OVERFLOW\"|5 ILLEGAL SYNTAX \"OVERFLOW\"|"
        "6 ILLEGAL SYNTAX \"ENDDO\"",
        "5 ILLEGAL OPERAND FOR STORE OPERATOR \"ROUTINEERR\"|"
        "5 EXPECTS \"ENDIF\" ILLEGAL SYNTAX \"ROUTINEERR\"|5 ILLEGAL SYNTAX \"ROUTINEERR\"|"
        "6 ILLEGAL SYNTAX \"ENDIF\""};
    int i;
    for (i = 0; i < 3; i++)
    {
        char got[1024];
        messages_of(src[i], 500, got, sizeof got);
        CHECK_STR(got, want[i]);
        messages_of(src[i], 100, got, sizeof got);
        CHECK_STR(got, want[i]);
    }
    /* the shortest form the random test found; its messages are checked by probe
     * tests/oracle/exp FT04 (BUGS.md B13, closed) */
    CHECK_INT(check_tree("FOR OVERFLOW", "FOR OVERFLOW", 12, 500), 0);
    CHECK_INT(check_tree("FOR OVERFLOW", "FOR OVERFLOW", 12, 100), 0);
}

/* Real probe programs of several groups, none with $INCLUDE. */
static const char *const prefix_files[] = {
    "be/FR10",   "be/BE09",    "be/CO01",   "dcl/PKW01", "exp/TYP07", "filelib/M02",
    "pre/ASP62", "gen/GEN27", "lex/LEX87", "file/FI09", "traps/TRAP2", NULL};

static void t_every_prefix_gives_a_tree(void)
{
    int f;
    for (f = 0; prefix_files[f]; f++)
    {
        char path[1024];
        char what[128];
        size_t len = 0;
        size_t cut;
        size_t faults = 0;
        char *text;
        snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, prefix_files[f]);
        text = slurp(path, &len);
        if (!text)
        {
            printf("    cannot read %s\n", path);
            ptest_failed_checks++;
            continue;
        }
        for (cut = 0; cut <= len; cut++)
        {
            snprintf(what, sizeof what, "%s cut at byte %zu, ND-500", prefix_files[f], cut);
            faults += check_tree(what, text, cut, 500);
            snprintf(what, sizeof what, "%s cut at byte %zu, ND-100", prefix_files[f], cut);
            faults += check_tree(what, text, cut, 100);
        }
        CHECK_INT(faults, 0);
        free(text);
    }
}

/* The words the random mixes are made of, besides the front end's own tables. */
static const char *const extra_words[] = {
    "A",  "B",     "X1",      "0",       "7",    "12B",   "1.5",  "#A",    "'ab'", "''",
    "\n", "\n",    "\n",      ";",       "(",    ")",     ",",    ":",     ".",    "?",
    "%",  "% c\n", "INTEGER", "BOOLEAN", "REAL", "BYTES", "VOID", "ARRAY", "$",    "&\n",
    NULL};

static void t_random_words_give_a_tree(void)
{
    const char *words[512];
    size_t nwords = 0;
    unsigned seed = 4711;
    int round;
    int i;
    size_t faults = 0;
    for (i = 1; nwords < 200 && planc_keyword_name((planc_keyword)i)[0]; i++)
    {
        words[nwords++] = planc_keyword_name((planc_keyword)i);
    }
    for (i = 1; nwords < 350 && planc_op_name((planc_op)i)[0]; i++)
    {
        words[nwords++] = planc_op_name((planc_op)i);
    }
    for (i = 0; nwords < 450 && planc_command_name((size_t)i, NULL); i++)
    {
        static char cmds[100][40];
        if (i >= 100)
        {
            break;
        }
        snprintf(cmds[i], sizeof cmds[i], "\n$%s", planc_command_name((size_t)i, NULL));
        words[nwords++] = cmds[i];
    }
    for (i = 0; extra_words[i] && nwords < 512; i++)
    {
        words[nwords++] = extra_words[i];
    }
    CHECK(nwords > 100);
    for (round = 0; round < 6000; round++)
    {
        char buf[1024];
        char what[64];
        size_t len = 0;
        int n;
        int w;
        seed = seed * 1103515245u + 12345u;
        n = (int)((seed >> 16) % 48);
        for (w = 0; w < n; w++)
        {
            const char *word;
            size_t wl;
            seed = seed * 1103515245u + 12345u;
            word = words[(seed >> 16) % nwords];
            wl = strlen(word);
            if (len + wl + 1 >= sizeof buf)
            {
                break;
            }
            memcpy(buf + len, word, wl);
            len += wl;
            buf[len++] = ' ';
        }
        buf[len] = 0;
        snprintf(what, sizeof what, "random round %d", round);
        faults += check_tree(what, buf, len, (round & 1) ? 100 : 500);
    }
    CHECK_INT(faults, 0);
}

const ptest_case tree_cases[] = {
    {"tree.walk_order", t_walk_order},
    {"tree.walk_skip_and_stop", t_walk_skip_and_stop},
    {"tree.no_tree_when_lexer_only", t_no_tree_when_lexer_only},
    {"tree.kind_names", t_kind_names},
    {"tree.condition_word_ends_inner_list", t_condition_word_ends_inner_list},
    {"tree.every_prefix_gives_a_tree", t_every_prefix_gives_a_tree},
    {"tree.random_words_give_a_tree", t_random_words_give_a_tree},
    {NULL, NULL}};
