/*
 * kb_flow.c - follow the code flow of a routine from its entry.
 *
 * Instruction groups are the ones nd100_disasm decodes (nd100-tools nd100-dis/decode.c,
 * extract_opcode): the top 5 bits pick the group. Memory reference format: bits 10, 9, 8
 * are X, I, B (decode.c relmode_str), bits 7-0 a signed displacement. With X = 0 and
 * B = 0 the address is P-relative: P + d, or with I the word at P + d holds the address.
 *
 * What the flow does with each kind of word:
 *   JMP P-relative          -> the target only
 *   JMP I P-relative        -> the target is the word at P + d (the literal); that word is
 *                              marked data. This is a far jump (the NPL GO FAR form): the
 *                              routine ends there and the target is catalogued as a routine
 *                              of its own (a tail jump, listed in jumps_to). A literal of 0
 *                              is not followed (resident data cells read 0 on disk).
 *   JMP with X or B         -> not followed (target computed at run time)
 *   JPL (same addressing)   -> a call: the target becomes a routine of its own; the flow
 *                              goes on at P + 1. It goes on at P + 2 as well when the called
 *                              routine has a return to L + 1 (146542, RADD AD1 CLD SL DP).
 *                              A call that never returns is not detected.
 *   JAP JAN JAZ JAF JPC JNC JXZ JXN -> P + d and P + 1
 *   SKP, BSKP, MIN          -> P + 1 and P + 2 (the next word may be skipped)
 *   EXIT (146142, P := L)   -> a return
 *   146542 (P := L + 1)     -> a return to L + 1
 *   LEAVE, ELEAV            -> a return
 *   other register ops with destination P -> not followed
 *   any other memory reference P-relative -> the word at P + d is marked data
 *   a word nd100_disasm does not know -> the path stops, noted
 *   a word that is 000000   -> the path stops, noted (see the comment where it is tested)
 * Where the flow may go: when the routine's page table is known (view set), every address
 * the page table maps - its main image from the load address up, the resident common code
 * below it (kb_view_image); a JPL or JMP I target is then decoded in that page table and
 * inherits it. When the page table is not known, the flow stays inside the routine's own
 * image, and a target outside it is noted as a call or jump into another page table or
 * segment and not decoded. A jump (or fall-through) to
 * the entry of another known routine is a tail jump: noted, not followed.
 */
#include "kb.h"
#include "decode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KB_CAP_WORDS 8192 /* a routine larger than this is cut and marked capped */

void kb_disasm(uint16_t w, char *buf, int bufsz)
{
    nd100_disasm(w, buf, bufsz, CPU_ND100);
}

kb_iclass kb_classify(uint16_t w)
{
    uint16_t top5 = (uint16_t)(w & 0174000);
    char txt[64];

    switch (top5)
    {
    case 0124000:
        return KB_I_JMP;
    case 0134000:
        return KB_I_JPL;
    case 0130000:
        return KB_I_CJUMP;
    case 0040000: /* MIN: add one, skip the next word if the result is 0 */
        return KB_I_SKIP;
    case 0140000:
        if ((w & 0300) == 0) /* decode.c extract_opcode: the SKP form */
        {
            return KB_I_SKIP;
        }
        if (w == 0140136 || w == 0140137) /* LEAVE, ELEAV */
        {
            return KB_I_RETURN;
        }
        break;
    case 0144000: /* register operations, 144000-147777 */
        if ((w & 0177700) >= 0147400)
        {
            break; /* NOOP forms in decode.c */
        }
        if ((w & 07) == 2) /* destination P */
        {
            if (w == 0146142)
            {
                return KB_I_RETURN; /* EXIT = COPY SL DP */
            }
            if (w == 0146542)
            {
                return KB_I_RETURN_SKIP; /* RADD AD1 CLD SL DP: P := L + 1 */
            }
            return KB_I_COMPUTED;
        }
        break;
    case 0174000:
        if ((w & 0177000) == 0175000) /* BSKP ZRO/ONE/BCM/BAC */
        {
            return KB_I_SKIP;
        }
        break;
    default:
        break;
    }
    kb_disasm(w, txt, (int)sizeof(txt));
    if (txt[0] == '\0')
    {
        return KB_I_UNDEF;
    }
    return KB_I_PLAIN;
}

/* ---------- routine set ---------- */


const kb_image *kb_view_image(const kb_image *view, uint16_t addr)
{
    uint16_t w;
    const kb_image *img;

    if (!view)
    {
        return NULL;
    }
    img = addr >= view->load ? view : view->low;
    return kb_image_word(img, addr, &w) ? img : NULL;
}

static uint32_t key_of(const kb_image *img, uint16_t start)
{
    uint32_t id = img ? (uint32_t)img->id : 0u;
    return (id % KB_MAX_IMAGES) * 65536u + start;
}

size_t kb_rset_find(const kb_rset *s, const kb_image *img, uint16_t start)
{
    uint32_t k = key_of(img, start);
    if (!s->index || s->index[k] == 0)
    {
        return (size_t)-1;
    }
    return (size_t)s->index[k] - 1;
}

size_t kb_rset_add(kb_rset *s, uint16_t start, const kb_image *img, const kb_image *view, int pt,
                   const char *pt_source, const char *why_undecoded)
{
    size_t i = kb_rset_find(s, img, start);
    kb_routine *r;

    if (i != (size_t)-1)
    {
        /* a page table learned later fills one that was not known */
        if (s->r[i].pt < 0 && pt >= 0)
        {
            s->r[i].pt = pt;
            s->r[i].view = view;
            s->r[i].pt_source = pt_source;
        }
        return i;
    }
    if (s->n == s->cap)
    {
        size_t nc = s->cap ? s->cap * 2 : 256;
        kb_routine *nr = realloc(s->r, nc * sizeof(kb_routine));
        if (!nr)
        {
            return (size_t)-1;
        }
        s->r = nr;
        s->cap = nc;
    }
    if (!s->index)
    {
        s->index = calloc((size_t)KB_MAX_IMAGES * 65536u, sizeof(uint32_t));
        if (!s->index)
        {
            return (size_t)-1;
        }
    }
    s->index[key_of(img, start)] = (uint32_t)(s->n + 1);
    r = &s->r[s->n];
    memset(r, 0, sizeof(*r));
    r->start = start;
    r->img = img;
    r->view = img ? view : NULL;
    r->pt = pt;
    r->pt_source = pt_source;
    r->why_undecoded = img ? NULL : why_undecoded;
    return s->n++;
}

static void routine_clear(kb_routine *r)
{
    free(r->code);
    free(r->data);
    free(r->calls);
    free(r->jumps_to);
    cJSON_Delete(r->notes);
    r->code = r->data = NULL;
    r->calls = r->jumps_to = NULL;
    r->ncode = r->ndata = r->ncalls = r->njumps = 0;
    r->notes = NULL;
    r->ends_open = 0;
    r->returns_skip = 0;
    r->returns_unknown = 0;
    r->capped = 0;
}

void kb_rset_free(kb_rset *s)
{
    size_t i;
    for (i = 0; i < s->n; i++)
    {
        routine_clear(&s->r[i]);
    }
    free(s->r);
    free(s->index);
    memset(s, 0, sizeof(*s));
}

/* ---------- one routine ---------- */

typedef struct
{
    uint16_t *a;
    size_t n, cap;
} u16list;

static void ul_push(u16list *l, uint16_t v)
{
    if (l->n == l->cap)
    {
        size_t nc = l->cap ? l->cap * 2 : 64;
        uint16_t *na = realloc(l->a, nc * sizeof(uint16_t));
        if (!na)
        {
            return;
        }
        l->a = na;
        l->cap = nc;
    }
    l->a[l->n++] = v;
}

typedef struct
{
    uint32_t *a;
    size_t n, cap;
} u32list;

static void ri_push_unique(u32list *l, size_t v)
{
    size_t i;
    if (v == (size_t)-1)
    {
        return;
    }
    for (i = 0; i < l->n; i++)
    {
        if (l->a[i] == (uint32_t)v)
        {
            return;
        }
    }
    if (l->n == l->cap)
    {
        size_t nc = l->cap ? l->cap * 2 : 16;
        uint32_t *na = realloc(l->a, nc * sizeof(uint32_t));
        if (!na)
        {
            return;
        }
        l->a = na;
        l->cap = nc;
    }
    l->a[l->n++] = (uint32_t)v;
}

static int u16_cmp(const void *a, const void *b)
{
    uint16_t x = *(const uint16_t *)a, y = *(const uint16_t *)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

/* routine indices sorted by start address, then image id */
static const kb_rset *g_sort_set;
static int ri_cmp(const void *a, const void *b)
{
    const kb_routine *x = &g_sort_set->r[*(const uint32_t *)a];
    const kb_routine *y = &g_sort_set->r[*(const uint32_t *)b];
    int ix = x->img ? x->img->id : 0, iy = y->img ? y->img->id : 0;
    if (x->start != y->start)
    {
        return x->start < y->start ? -1 : 1;
    }
    return ix < iy ? -1 : ix > iy ? 1 : 0;
}

static void note(kb_routine *r, uint16_t at, const char *what, long target)
{
    cJSON *n = cJSON_CreateObject();
    char buf[16];
    if (!r->notes)
    {
        r->notes = cJSON_CreateArray();
    }
    (void)snprintf(buf, sizeof(buf), "%06o", (unsigned)at);
    cJSON_AddStringToObject(n, "at", buf);
    cJSON_AddStringToObject(n, "what", what);
    if (target >= 0)
    {
        (void)snprintf(buf, sizeof(buf), "%06o", (unsigned)target);
        cJSON_AddStringToObject(n, "target", buf);
    }
    cJSON_AddItemToArray(r->notes, n);
}

/* The image the routine reads addr from: its page table when known, else its own image. */
static const kb_image *word_image(const kb_routine *r, uint16_t addr)
{
    uint16_t w;
    if (r->view)
    {
        return kb_view_image(r->view, addr);
    }
    return kb_image_word(r->img, addr, &w) ? r->img : NULL;
}

/* Work state shared by the analyses of one run (one routine at a time). */
static uint8_t g_kind[65536];

typedef struct
{
    uint16_t at, from;
} work_item;

static const char k_inherit[] = "the page table of the routine that calls or jumps to it";

static void analyse(kb_rset *s, size_t ri)
{
    kb_routine *r = &s->r[ri];
    u16list code = {0}, data = {0};
    u32list calls = {0}, jumps = {0};
    work_item *stack = NULL;
    size_t sn = 0, scap = 0, i;

#define PUSH(a_, f_)                                                                               \
    do                                                                                             \
    {                                                                                              \
        if (sn == scap)                                                                            \
        {                                                                                          \
            size_t nc_ = scap ? scap * 2 : 256;                                                    \
            work_item *ns_ = realloc(stack, nc_ * sizeof(work_item));                              \
            if (!ns_)                                                                              \
            {                                                                                      \
                break;                                                                             \
            }                                                                                      \
            stack = ns_;                                                                           \
            scap = nc_;                                                                            \
        }                                                                                          \
        stack[sn].at = (uint16_t)(a_);                                                             \
        stack[sn].from = (uint16_t)(f_);                                                           \
        sn++;                                                                                      \
    } while (0)

    routine_clear(r);
    PUSH(r->start, r->start);
    while (sn > 0)
    {
        work_item it = stack[--sn];
        uint16_t a = it.at, w = 0, ptr;
        int d, xb, ind, have_target = 0;
        uint16_t target = 0;
        const kb_image *wimg;
        size_t other;
        kb_iclass c;

        if (g_kind[a] == KB_W_CODE)
        {
            continue;
        }
        wimg = word_image(r, a);
        if (!wimg || !kb_image_word(wimg, a, &w))
        {
            note(r, it.from,
                 r->view ? "target not in any image of this page table, not decoded"
                         : "target outside the image this routine is decoded from: a jump "
                           "into another page table or segment, not decoded",
                 a);
            r->ends_open++;
            continue;
        }
        other = kb_rset_find(s, wimg, a);
        if (other != (size_t)-1 && other != ri)
        {
            ri_push_unique(&jumps, other);
            continue;
        }
        if (g_kind[a] == KB_W_DATA)
        {
            note(r, it.from,
                 "the flow reaches a word marked data (a literal used by this "
                 "routine): path stopped there",
                 a);
            r->ends_open++;
            continue;
        }
        if (w == 0)
        {
            /* STZ 0: would store 0 into itself. Words the carve holds as 0 are resident data
             * cells or parts not in this image (EXTRACTING-RESIDENT-CODE.md: the 144000+ part
             * of the common-code image is 0), so 0 is never taken as code. */
            note(r, it.from, "path stopped: the word is 000000 in this image, not taken as code",
                 a);
            r->ends_open++;
            continue;
        }
        if (code.n >= KB_CAP_WORDS)
        {
            r->capped = 1;
            r->ends_open++;
            continue;
        }
        g_kind[a] = KB_W_CODE;
        ul_push(&code, a);
        c = kb_classify(w);
        d = (int)(signed char)(w & 0377);
        xb = (w & 02400) != 0; /* X (bit 10) or B (bit 8) */
        ind = (w & 01000) != 0;
        ptr = (uint16_t)(a + d);

        /* memory references: the words they use */
        if ((w & 0174000) <= 0124000 || (w & 0174000) == 0134000)
        {
            int is_jump = c == KB_I_JMP || c == KB_I_JPL;
            if (!xb)
            {
                if (!is_jump || ind)
                {
                    uint16_t dw;
                    const kb_image *pimg = word_image(r, ptr);
                    if (pimg && kb_image_word(pimg, ptr, &dw))
                    {
                        if (g_kind[ptr] == KB_W_CODE)
                        {
                            if (!is_jump)
                            {
                                note(r, a, "operand word is also reached as code", ptr);
                            }
                        }
                        else if (g_kind[ptr] != KB_W_DATA)
                        {
                            g_kind[ptr] = KB_W_DATA;
                            ul_push(&data, ptr);
                        }
                        if (is_jump && dw != 0)
                        {
                            target = dw;
                            have_target = 1;
                        }
                    }
                }
                else
                {
                    target = ptr;
                    have_target = 1;
                }
            }
        }

        switch (c)
        {
        case KB_I_PLAIN:
            if ((w & 0177700) == 0140600)
            {
                note(r, a, "EXR runs an instruction held in a register: not known here", -1);
            }
            PUSH(a + 1, a);
            break;
        case KB_I_SKIP:
            PUSH(a + 2, a);
            PUSH(a + 1, a);
            break;
        case KB_I_CJUMP:
            PUSH(a + 1, a);
            PUSH(ptr, a);
            break;
        case KB_I_JMP:
            if (xb)
            {
                note(r, a, "not followed: jump target computed at run time (,X or ,B)", -1);
                r->ends_open++;
            }
            else if (!have_target)
            {
                note(r, a,
                     "not followed: indirect jump through a literal that is 0 or not in "
                     "the image",
                     ptr);
                r->ends_open++;
            }
            else if (ind)
            {
                /* JMP I through a literal: a far jump (NPL GO FAR) - the routine is left;
                 * the target is catalogued as a routine of its own, in the same page table */
                const kb_image *timg = word_image(r, target);
                size_t ti;
                if (timg && !(timg == r->img && target == r->start))
                {
                    ti = kb_rset_add(s, target, timg, r->view, r->pt, k_inherit, NULL);
                    r = &s->r[ri];
                    ri_push_unique(&jumps, ti);
                }
                else if (!timg)
                {
                    ti = kb_rset_add(s, target, NULL, NULL, -1, NULL,
                                     "outside the image of the routine that jumps to it: a jump "
                                     "into another page table or segment, not decoded");
                    r = &s->r[ri];
                    ri_push_unique(&jumps, ti);
                    note(r, a,
                         "far jump to an address outside this image (another page table "
                         "or segment), not decoded",
                         target);
                }
            }
            else
            {
                PUSH(target, a);
            }
            break;
        case KB_I_JPL:
            if (xb)
            {
                note(r, a, "not followed: call target computed at run time (,X or ,B)", -1);
            }
            else if (!have_target)
            {
                note(r, a,
                     "not followed: indirect call through a literal that is 0 or not in "
                     "the image",
                     ptr);
            }
            else
            {
                const kb_image *timg = word_image(r, target);
                size_t ci;
                if (timg)
                {
                    ci = kb_rset_add(s, target, timg, r->view, r->pt, k_inherit, NULL);
                }
                else
                {
                    ci = kb_rset_add(s, target, NULL, NULL, -1, NULL,
                                     "outside the image of the routine that calls it: a call "
                                     "into another page table or segment, not decoded");
                }
                r = &s->r[ri]; /* kb_rset_add may move the array */
                ri_push_unique(&calls, ci);
                if (ci != (size_t)-1 && s->r[ci].done)
                {
                    if (s->r[ci].returns_skip)
                    {
                        PUSH(a + 2, a);
                    }
                    else if (s->r[ci].returns_unknown || !s->r[ci].img)
                    {
                        note(r, a,
                             "called routine's returns are not all known: a return to "
                             "the word after P + 1 is not followed",
                             target);
                    }
                }
            }
            PUSH(a + 1, a);
            break;
        case KB_I_RETURN:
            break;
        case KB_I_RETURN_SKIP:
            r->returns_skip = 1;
            break;
        case KB_I_COMPUTED:
            note(r, a, "not followed: P is set from a register", -1);
            r->ends_open++;
            break;
        case KB_I_UNDEF:
            note(r, a, "path stopped: not an instruction nd100_disasm knows", -1);
            r->ends_open++;
            break;
        }
    }
#undef PUSH

    /* reset the shared marks */
    for (i = 0; i < code.n; i++)
    {
        g_kind[code.a[i]] = KB_W_NONE;
    }
    for (i = 0; i < data.n; i++)
    {
        g_kind[data.a[i]] = KB_W_NONE;
    }
    if (code.n)
    {
        qsort(code.a, code.n, sizeof(uint16_t), u16_cmp);
    }
    if (data.n)
    {
        qsort(data.a, data.n, sizeof(uint16_t), u16_cmp);
    }
    g_sort_set = s;
    if (calls.n)
    {
        qsort(calls.a, calls.n, sizeof(uint32_t), ri_cmp);
    }
    if (jumps.n)
    {
        qsort(jumps.a, jumps.n, sizeof(uint32_t), ri_cmp);
    }
    r->code = code.a;
    r->ncode = code.n;
    r->data = data.a;
    r->ndata = data.n;
    r->calls = calls.a;
    r->ncalls = calls.n;
    r->jumps_to = jumps.a;
    r->njumps = jumps.n;
    r->returns_unknown = r->ends_open > 0;
    r->done = 1;
    free(stack);
}

/* A cheap fingerprint of the results, to see when nothing changes any more. */
static unsigned long signature(const kb_rset *s)
{
    unsigned long h = (unsigned long)s->n;
    size_t i;
    for (i = 0; i < s->n; i++)
    {
        const kb_routine *r = &s->r[i];
        h = h * 31u + (unsigned long)r->ncode;
        h = h * 31u + (unsigned long)r->ndata;
        h = h * 31u + (unsigned long)r->ncalls;
        h = h * 31u + (unsigned long)r->njumps;
        h = h * 31u + (unsigned long)r->returns_skip;
        h = h * 31u + (unsigned long)r->ends_open;
        h = h * 31u + (unsigned long)(r->pt + 1);
    }
    return h;
}

void kb_flow_run(kb_rset *s)
{
    unsigned long prev = 0;
    int pass;

    for (pass = 0; pass < 40; pass++)
    {
        size_t i;
        unsigned long sig;
        int more = 1;
        for (i = 0; i < s->n; i++) /* s->n grows while this runs */
        {
            if (s->r[i].img)
            {
                analyse(s, i);
            }
            else
            {
                s->r[i].done = 1;
            }
        }
        /* a tail jump to a routine with a return to L + 1 gives that return too */
        while (more)
        {
            more = 0;
            for (i = 0; i < s->n; i++)
            {
                size_t k;
                if (s->r[i].returns_skip)
                {
                    continue;
                }
                for (k = 0; k < s->r[i].njumps; k++)
                {
                    if (s->r[s->r[i].jumps_to[k]].returns_skip)
                    {
                        s->r[i].returns_skip = 1;
                        more = 1;
                        break;
                    }
                }
            }
        }
        sig = signature(s);
        if (pass > 0 && sig == prev)
        {
            return;
        }
        prev = sig;
    }
    fprintf(stderr, "sintran-browser: flow did not settle after 40 passes\n");
}
