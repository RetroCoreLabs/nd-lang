/*
 * kb_build.c - the MON call routes and the JSON document for one SINTRAN version.
 *
 * Call route (NDInsight SINTRAN/OS/31-MON-CALL-HANDLER-TABLE.md "How to read this table",
 * and 34-MON-CALL-DISPATCH-K05-L07-M06.md for K05 and M06): the level-14 code jumps
 * through GOTAB, 256 words in 026-S3IMPIT at symbol MGOTA. A slot is
 *   - MFELL: the call goes to level 2 (CALLP) and its handler is MCTAB[n], 256 words in
 *     044-S3IDPIT at symbol MCTAB;
 *   - a fast stub: LDA (the routine word) and JMP to IOB14, which starts level 4 at that word
 *     (the last stub, M377, is the LDA alone and runs on into IOB14);
 *   - anything else: a handler run straight from level 14 (MONERR, XMSGY, ...).
 * Every one of these shapes is checked here against the bytes; the level is given only when
 * the bytes match (MFELL: 146165 153427 . 153422; IOB14: 153442 first).
 *
 * Level and page table of an MFELL call (35-MON-CALL-LEVEL-AND-PAGE-TABLE.md sections 2-4;
 * the tables are read here from 044-S3IDPIT, one byte per call, even number = left byte):
 *   class = TMCTA[n]; class routines RT = TYPET[2 class], background = TYPET[2 class + 1]
 *   (which of the pair is RT is inferred in doc 35 from the symbol BACKG); ILMER = illegal.
 *   - a class routine that is the handler itself (MON 0, 134, 135) or DIREX: level 2,
 *     page table 12 (MPIT);
 *   - class 33 and 36 (MON 333, 344; a reading of doc 35 section 6, see own_entry_class): the
 *     class routine is entered on level 2 in page table 12; the path on is not followed;
 *   - all others: level 1, page table MPPTA[n].
 * Fast calls: level 4, page table 10 (RPIT), doc 35 section 1.
 * Image of a page table (doc 35 section 4): 4 006-S3FS, 5 050-S3I5PIT, 10 025-S3IRPIT,
 * 12 026-S3IMPIT; below the image's load address the resident common code; 7 the common code.
 */
#include "kb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const kb_version versions[] = {
    /* GOTAB, MCTAB, MFELL: doc 34 table "read from" (K05, M06) and doc 31 (L07).
     * TYPET, TMCTA, MPPTA: doc 35 section 3, and the symbols of the same names in
     * SYMBOL-1-LIST of each version (checked 2026-12-12). */
    {"K05", "K-VSX-500", 045754, 005545, 046632, "symbol MFELL in SYMBOL-2-LIST", 005245, 005345,
     006145,
     {0145344, 0145513, 0145535, 0146044}, {0147, 022, 0156, 0156},
     {0145713, 0145727, 0145763, 0146035}, 062056, 045124, 045266},
    {"L07", "L-VSX-500", 071233, 005620, 072114, "doc 31 (072114, read from the L07 bytes)", 005310,
     005420, 006220,
     {0153414, 0077637, 0153563, 0154075}, {0147, 022, 0205, 0205},
     {0153770, 0077661, 0154012, 0154066}, 0103626, 075306, 075450},
    {"M06", "M-VSX-500", 072047, 005604, 072730,
     "not a symbol: taken as MFELL because it is GOTAB[0] and GOTAB[3], the slots that hold "
     "MFELL in K05 and L07 (doc 34)",
     005274, 005404, 006204,
     {0155732, 0077425, 0156101, 0156334}, {0147, 022, 0156, 0156},
     {0156257, 0077447, 0156275, 0156325}, 0104604, 0103054, 0103216},
};

const kb_version *kb_version_find(const char *ver)
{
    size_t i;
    for (i = 0; i < sizeof(versions) / sizeof(versions[0]); i++)
    {
        if (strcmp(versions[i].ver, ver) == 0)
        {
            return &versions[i];
        }
    }
    return NULL;
}

void kb_inputs_link(kb_inputs *in)
{
    in->mpit.id = 1;
    in->rpit.id = 2;
    in->fpit.id = 3;
    in->pit5.id = 4;
    in->dpit.id = 5;
    in->resident.id = 6;
    in->ipit.id = 7;
    in->ipit.low = &in->resident;
    in->mpit.low = &in->resident;
    in->rpit.low = &in->resident;
    in->fpit.low = &in->resident;
    in->pit5.low = &in->resident;
    in->resident.low = NULL;
}

const kb_image *kb_pt_image(const kb_inputs *in, int pt)
{
    const kb_image *img = NULL;
    switch (pt)
    {
    case 4:
        img = &in->fpit;
        break;
    case 5:
        img = &in->pit5;
        break;
    case 7:
        img = &in->resident; /* doc 35 section 4: MON 45-47, handlers in the common code */
        break;
    case 010:
        img = &in->rpit;
        break;
    case 012:
        img = &in->mpit;
        break;
    case 015:
        img = &in->ipit; /* doc 36 section 2: level 11 on L07 and M06 */
        break;
    default:
        break;
    }
    return img && img->words ? img : NULL;
}

static const char *pt_name(int pt)
{
    switch (pt)
    {
    case 4:
        return "4 FPIT";
    case 5:
        return "5 5PIT";
    case 7:
        return "7 DPIT";
    case 010:
        return "10 RPIT";
    case 012:
        return "12 MPIT";
    default:
        return NULL;
    }
}

/* Where the code of a table entry is read when its page table is not known: 026-S3IMPIT
 * inside its range, else the resident common code. */
static const kb_image *fallback_image(const kb_inputs *in, uint16_t addr)
{
    if (addr >= in->mpit.load && addr - in->mpit.load < in->mpit.count)
    {
        return &in->mpit;
    }
    return &in->resident;
}

static void add_oct(cJSON *o, const char *key, unsigned v)
{
    char buf[16];
    (void)snprintf(buf, sizeof(buf), "%06o", v);
    cJSON_AddStringToObject(o, key, buf);
}

static cJSON *sym_names(const kb_symtab *t, uint16_t addr)
{
    cJSON *a = cJSON_CreateArray();
    size_t first, n, k;
    if (addr == 0)
    {
        return a; /* doc 31 step 4: the value 0 is never resolved (data offsets) */
    }
    n = kb_syms_at(t, addr, &first);
    for (k = 0; k < n; k++)
    {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "name", t->s[first + k].name);
        cJSON_AddStringToObject(o, "file", t->files[t->s[first + k].file]);
        cJSON_AddItemToArray(a, o);
    }
    return a;
}

static void label_text(const kb_symtab *t, uint16_t addr, char *buf, size_t bufsz)
{
    size_t first, n, k, len = 0;
    buf[0] = '\0';
    if (addr == 0)
    {
        return;
    }
    n = kb_syms_at(t, addr, &first);
    for (k = 0; k < n && len + 9 < bufsz; k++)
    {
        int m = snprintf(buf + len, bufsz - len, "%s%s", k ? " " : "", t->s[first + k].name);
        if (m < 0)
        {
            break;
        }
        len += (size_t)m;
    }
}

/* "page table not known; code taken from <segment>", sized from the name so it is never cut */
static void add_taken_from(cJSON *o, const kb_image *img)
{
    static const char pre[] = "page table not known; code taken from ";
    size_t n = sizeof(pre) + strlen(img->name);
    char *wb = malloc(n);
    if (wb != NULL)
    {
        (void)snprintf(wb, n, "%s%s", pre, img->name);
        cJSON_AddStringToObject(o, "warning", wb);
        free(wb);
    }
}

static int table_byte(const kb_inputs *in, uint16_t table, unsigned n, unsigned *b)
{
    uint16_t w;
    if (!kb_image_word(&in->dpit, (uint32_t)table + n / 2, &w))
    {
        return 0;
    }
    *b = (n & 1) ? (w & 0377u) : (unsigned)(w >> 8);
    return 1;
}

static long sym1(const kb_inputs *in, const char *name)
{
    return kb_syms_value(&in->syms, name, "SYMBOL-1-LIST");
}

/* Classes whose routine doc 35 section 6 reads as the call's own routine, entered on level 2
 * in MPIT with the path on not followed: class 33 (MUDMA, MON 333) and class 36 (no name,
 * MON 344). The class numbers were checked in TMCTA of K05, L07 and M06 (2026-12-12). This
 * is a reading from that document, not derived here. */
static int own_entry_class(unsigned cls)
{
    return cls == 033 || cls == 036;
}

/* Level and page table of an MFELL call from TMCTA, TYPET and MPPTA (see the top). */
static void mfell_class(const kb_inputs *in, unsigned mon, cJSON *o, kb_callinfo *ci)
{
    const kb_version *v = in->v;
    unsigned cls, ptb;
    uint16_t rt = 0, bg = 0;
    long direx = sym1(in, "DIREX");

    if (!table_byte(in, v->tmcta, mon, &cls) ||
        !kb_image_word(&in->dpit, (uint32_t)v->typet + 2u * cls, &rt) ||
        !kb_image_word(&in->dpit, (uint32_t)v->typet + 2u * cls + 1u, &bg))
    {
        cJSON_AddStringToObject(o, "class_note", "TMCTA or TYPET not in the image");
        return;
    }
    ci->have_class = 1;
    ci->cls = cls;
    ci->rt = rt;
    ci->bg = bg;
    if (ci->have_handler && (rt == ci->handler || bg == ci->handler))
    {
        ci->level = 2;
        ci->pt = 012;
        ci->pt_source = "TYPET points straight at the handler: level 2, page table 12 (doc 35 "
                        "sections 1 and 6)";
    }
    else if ((direx >= 0 && rt == (uint16_t)direx) || (direx >= 0 && bg == (uint16_t)direx))
    {
        ci->level = 2;
        ci->pt = 012;
        ci->pt_source = "class routine DIREX: level 2, page table 12 (doc 35 section 1)";
    }
    else if (own_entry_class(cls))
    {
        ci->level = 2;
        ci->entry_own = 1;
        ci->pt = 012;
        ci->pt_source = "doc 35 section 6 reads this class routine as entered on level 2 "
                        "in page table 12 (doc 35 section 6); how it reaches the handler is "
                        "not followed";
    }
    else if (table_byte(in, v->mppta, mon, &ptb) && pt_name((int)ptb))
    {
        ci->level = 1;
        ci->pt = (int)ptb;
        ci->pt_source = "MPPTA[n] (044-S3IDPIT), handed to level 1 by SWAPP (doc 35 section 2)";
    }
    else
    {
        ci->pt_source = "MPPTA[n] is not a page table with a known image";
    }
    if (table_byte(in, v->mppta, mon, &ptb))
    {
        cJSON_AddNumberToObject(o, "mppta", ptb);
    }
}

cJSON *kb_call_route(const kb_inputs *in, unsigned mon, kb_callinfo *ci)
{
    const kb_version *v = in->v;
    cJSON *o = cJSON_CreateObject();
    uint16_t g, mc;

    memset(ci, 0, sizeof(*ci));
    ci->pt = -1;
    if (!kb_image_word(&in->mpit, (uint32_t)v->gotab + mon, &g))
    {
        cJSON_AddStringToObject(o, "kind", "not known");
        cJSON_AddStringToObject(o, "note", "GOTAB word not in the image");
        return o;
    }
    add_oct(o, "gotab", g);
    if (kb_image_word(&in->dpit, (uint32_t)v->mctab + mon, &mc))
    {
        add_oct(o, "mctab", mc);
    }
    else
    {
        cJSON_AddNullToObject(o, "mctab");
    }
    if (g == v->mfell)
    {
        uint16_t w0 = 0, w1 = 0, w3 = 0;
        cJSON_AddStringToObject(o, "kind", "MFELL");
        cJSON_AddStringToObject(o, "mfell_source", v->mfell_note);
        if (kb_image_word(&in->mpit, g, &w0) && kb_image_word(&in->mpit, (uint32_t)g + 1, &w1) &&
            kb_image_word(&in->mpit, (uint32_t)g + 3, &w3) && w0 == 0146165 && w1 == 0153427 &&
            w3 == 0153422)
        {
            cJSON_AddStringToObject(o, "level_source",
                                    "MFELL bytes: 146165, 153427 (IRW level 2 X), ., 153422 "
                                    "(IRW level 2 P), as doc 31 note F: level 2 first");
        }
        else
        {
            cJSON_AddStringToObject(o, "level_source",
                                    "MFELL bytes are not the shape of doc 31 note F: level "
                                    "not given");
            return o;
        }
        if (kb_image_word(&in->dpit, (uint32_t)v->mctab + mon, &mc) && mc != 0)
        {
            ci->handler = mc;
            ci->have_handler = 1;
            cJSON_AddStringToObject(o, "handler_from", "MCTAB[n]");
        }
        else
        {
            cJSON_AddStringToObject(o, "handler_from", "MCTAB[n] is 0: handler not known");
        }
        mfell_class(in, mon, o, ci);
        return o;
    }
    {
        uint16_t s0 = 0, s1 = 0, iob = 0, iw = 0, rw = 0;
        int stub = 0;
        if (kb_image_word(&in->mpit, g, &s0) && kb_image_word(&in->mpit, (uint32_t)g + 1, &s1) &&
            (s0 & 0177400) == 0044000) /* LDA P-relative, direct */
        {
            if ((s1 & 0177400) == 0124000) /* JMP P-relative, direct */
            {
                iob = (uint16_t)(g + 1 + (signed char)(s1 & 0377));
            }
            else
            {
                iob = (uint16_t)(g + 1); /* the LDA runs on into the next word (M377) */
            }
            if (kb_image_word(&in->mpit, iob, &iw) && iw == 0153442 &&
                kb_image_word(&in->mpit, (uint16_t)(g + (signed char)(s0 & 0377)), &rw))
            {
                stub = 1;
            }
        }
        if (stub)
        {
            cJSON_AddStringToObject(o, "kind", "fast stub");
            add_oct(o, "stub", g);
            add_oct(o, "iob14", iob);
            cJSON_AddStringToObject(o, "level_source",
                                    "stub LDA + JMP to a routine whose first word is 153442 "
                                    "(IRW level 4 P), as IOB14 in doc 31 note F");
            ci->handler = rw;
            ci->have_handler = 1;
            ci->level = 4;
            ci->pt = 010;
            ci->pt_source = "the fast calls run on level 4 in page table 10 (doc 35 section 1)";
            cJSON_AddStringToObject(o, "handler_from", "the word the stub's LDA loads (level 4 P)");
            return o;
        }
    }
    cJSON_AddStringToObject(o, "kind", "direct");
    cJSON_AddStringToObject(o, "level_source", "GOTAB jumps straight to it from level 14");
    ci->handler = g;
    ci->have_handler = 1;
    ci->level = 14;
    cJSON_AddStringToObject(o, "handler_from", "GOTAB[n]");
    return o;
}

static cJSON *yaml_for(const kb_inputs *in, unsigned mon)
{
    cJSON *y;
    char want[16];
    (void)snprintf(want, sizeof(want), "%oB", mon);
    cJSON_ArrayForEach(y, in->yamls)
    {
        cJSON *oc = cJSON_GetObjectItemCaseSensitive(y, "octal");
        if (cJSON_IsString(oc) && strcmp(oc->valuestring, want) == 0)
        {
            return y;
        }
    }
    return NULL;
}

/* Seeds: which table entry made a routine, at what level. */
typedef struct
{
    size_t ri;
    char what[96];
    int level;
} seed;

typedef struct
{
    seed *s;
    size_t n, cap;
} seedlist;

static void seed_add(seedlist *l, size_t ri, const char *what, int level)
{
    if (ri == (size_t)-1)
    {
        return;
    }
    if (l->n == l->cap)
    {
        size_t nc = l->cap ? l->cap * 2 : 256;
        seed *ns = realloc(l->s, nc * sizeof(seed));
        if (!ns)
        {
            return;
        }
        l->s = ns;
        l->cap = nc;
    }
    l->s[l->n].ri = ri;
    (void)snprintf(l->s[l->n].what, sizeof(l->s[l->n].what), "%s", what);
    l->s[l->n].level = level;
    l->n++;
}

/* Add a table entry as a routine: in its page table when known, else by the fallback rule. */
static size_t add_entry_routine(const kb_inputs *in, kb_rset *rs, uint16_t addr, int pt,
                                const char *pt_source)
{
    const kb_image *view = pt >= 0 ? kb_pt_image(in, pt) : NULL;
    const kb_image *img = view ? kb_view_image(view, addr) : NULL;
    if (view && img)
    {
        return kb_rset_add(rs, addr, img, view, pt, pt_source, NULL);
    }
    if (view && !img)
    {
        return kb_rset_add(rs, addr, NULL, NULL, -1, NULL,
                           "the address is not in any image of its page table");
    }
    return kb_rset_add(rs, addr, fallback_image(in, addr), NULL, -1, NULL, NULL);
}

static int in_list(const uint16_t *a, size_t n, uint16_t v)
{
    size_t lo = 0, hi = n;
    while (lo < hi)
    {
        size_t m = (lo + hi) / 2;
        if (a[m] < v)
        {
            lo = m + 1;
        }
        else
        {
            hi = m;
        }
    }
    return lo < n && a[lo] == v;
}

static void target_text(uint16_t a, uint16_t w, const kb_routine *r, char *buf, size_t bufsz)
{
    int d = (int)(signed char)(w & 0377);
    uint16_t ptr = (uint16_t)(a + d), dw;
    uint16_t top5 = (uint16_t)(w & 0174000);
    int xb = (w & 02400) != 0, ind = (w & 01000) != 0;
    const kb_image *pimg = r->view ? kb_view_image(r->view, ptr) : r->img;

    buf[0] = '\0';
    if (top5 == 0130000)
    {
        (void)snprintf(buf, bufsz, "-> %06o", (unsigned)ptr);
        return;
    }
    if ((top5 <= 0124000 || top5 == 0134000) && !xb)
    {
        int jump = top5 == 0124000 || top5 == 0134000;
        if (ind)
        {
            if (pimg && kb_image_word(pimg, ptr, &dw))
            {
                (void)snprintf(buf, bufsz, "(%06o) = %06o", (unsigned)ptr, (unsigned)dw);
            }
            else
            {
                (void)snprintf(buf, bufsz, "(%06o) not in image", (unsigned)ptr);
            }
        }
        else
        {
            (void)snprintf(buf, bufsz, jump ? "-> %06o" : "= %06o", (unsigned)ptr);
        }
    }
}

/* [{start, segment}] for a list of routine indices */
static cJSON *targets_json(const kb_rset *rs, const uint32_t *idx, size_t n, cJSON *addrs)
{
    cJSON *a = cJSON_CreateArray();
    size_t k;
    for (k = 0; k < n; k++)
    {
        const kb_routine *t = &rs->r[idx[k]];
        cJSON *o = cJSON_CreateObject();
        char buf[16];
        (void)snprintf(buf, sizeof(buf), "%06o", (unsigned)t->start);
        cJSON_AddStringToObject(o, "start", buf);
        if (t->img)
        {
            cJSON_AddStringToObject(o, "segment", t->img->name);
        }
        else
        {
            cJSON_AddNullToObject(o, "segment");
        }
        cJSON_AddItemToArray(a, o);
        cJSON_AddItemToArray(addrs, cJSON_CreateString(buf));
    }
    return a;
}

static void add_pt_fields(cJSON *o, int pt, const char *src)
{
    /* 15 IPIT only comes from the interrupt rule (doc 36 section 2), never from MPPTA */
    /* 11: RT word 16 of an RT program, and (K05, measured) the command processor 003 on level 1 */
    const char *nm = pt == 015 ? "15 IPIT" : pt == 011 ? "11" : pt_name(pt);
    if (nm)
    {
        cJSON_AddStringToObject(o, "page_table", nm);
        char pb[8];
        (void)snprintf(pb, sizeof(pb), "%o", (unsigned)pt);
        cJSON_AddStringToObject(o, "page_table_number", pb);
        cJSON_AddStringToObject(o, "page_table_source", src ? src : "");
    }
    else
    {
        cJSON_AddNullToObject(o, "page_table");
        cJSON_AddNullToObject(o, "page_table_number");
        cJSON_AddNullToObject(o, "page_table_source");
    }
}

static cJSON *routine_json(const kb_inputs *in, const kb_rset *rs, size_t i, cJSON *entry_of,
                           int level, cJSON *called_by, cJSON *called_by_t)
{
    const kb_routine *r = &rs->r[i];
    cJSON *o = cJSON_CreateObject();
    cJSON *a, *addrs;
    size_t k;
    char buf[32];

    add_oct(o, "start", r->start);
    cJSON_AddItemToObject(o, "names", sym_names(&in->syms, r->start));
    cJSON_AddItemToObject(o, "entry_of", entry_of ? entry_of : cJSON_CreateArray());
    if (level > 0)
    {
        cJSON_AddNumberToObject(o, "level", level);
    }
    else
    {
        cJSON_AddNullToObject(o, "level");
    }
    cJSON_AddBoolToObject(o, "decoded", r->img != NULL);
    if (r->img)
    {
        cJSON_AddStringToObject(o, "segment", r->img->name);
    }
    else
    {
        cJSON_AddNullToObject(o, "segment");
        cJSON_AddStringToObject(o, "why_not_decoded", r->why_undecoded ? r->why_undecoded : "");
    }
    add_pt_fields(o, r->pt, r->pt_source);
    if (r->pt >= 0 && (pt_name(r->pt) || r->pt == 015 || r->pt == 011))
    {
        cJSON_AddNullToObject(o, "warning");
    }
    else if (r->img && r->view && r->pt < 0 && r->pt_source)
    {
        /* the image is decided by the calling code (command and service command routines);
         * the page table's number is not read */
        static const char pre[] = "page table number not known; image from the calling code: ";
        size_t n = sizeof(pre) + strlen(r->pt_source);
        char *wb = malloc(n);
        if (wb != NULL)
        {
            (void)snprintf(wb, n, "%s%s", pre, r->pt_source);
            cJSON_AddStringToObject(o, "warning", wb);
            free(wb);
        }
    }
    else if (r->img)
    {
        add_taken_from(o, r->img);
    }
    else
    {
        cJSON_AddStringToObject(o, "warning", "page table not known; not decoded");
    }
    if (r->ncode)
    {
        add_oct(o, "first", r->code[0]);
        add_oct(o, "end", r->code[r->ncode - 1]);
    }
    else
    {
        cJSON_AddNullToObject(o, "first");
        cJSON_AddNullToObject(o, "end");
    }
    cJSON_AddBoolToObject(o, "end_found", r->img && r->ends_open == 0 && !r->capped);
    cJSON_AddNumberToObject(o, "open_paths", r->ends_open);
    cJSON_AddBoolToObject(o, "capped", r->capped);
    cJSON_AddBoolToObject(o, "returns_to_l_plus_1", r->returns_skip);
    cJSON_AddNumberToObject(o, "code_words", (double)r->ncode);
    cJSON_AddNumberToObject(o, "data_words", (double)r->ndata);
    a = cJSON_AddArrayToObject(o, "data");
    for (k = 0; k < r->ndata; k++)
    {
        (void)snprintf(buf, sizeof(buf), "%06o", (unsigned)r->data[k]);
        cJSON_AddItemToArray(a, cJSON_CreateString(buf));
    }
    addrs = cJSON_AddArrayToObject(o, "calls");
    cJSON_AddItemToObject(o, "call_targets", targets_json(rs, r->calls, r->ncalls, addrs));
    cJSON_AddItemToObject(o, "called_by", called_by ? called_by : cJSON_CreateArray());
    cJSON_AddItemToObject(o, "called_by_targets", called_by_t ? called_by_t : cJSON_CreateArray());
    addrs = cJSON_AddArrayToObject(o, "jumps_to");
    cJSON_AddItemToObject(o, "jumps_to_targets", targets_json(rs, r->jumps_to, r->njumps, addrs));
    cJSON_AddItemToObject(o, "notes",
                          r->notes ? cJSON_Duplicate(r->notes, 1) : cJSON_CreateArray());
    /* Lines: every word from the lowest to the highest code or data word when that span is
     * small; otherwise only the code and data words. */
    a = cJSON_AddArrayToObject(o, "lines");
    if (r->img && (r->ncode || r->ndata))
    {
        uint16_t lo = r->ncode ? r->code[0] : r->data[0];
        uint16_t hi = r->ncode ? r->code[r->ncode - 1] : r->data[r->ndata - 1];
        uint32_t ad;
        int dense;
        if (r->ndata && r->data[0] < lo)
        {
            lo = r->data[0];
        }
        if (r->ndata && r->data[r->ndata - 1] > hi)
        {
            hi = r->data[r->ndata - 1];
        }
        dense = (uint32_t)(hi - lo) + 1 <= 2u * (r->ncode + r->ndata) + 64u;
        cJSON_AddBoolToObject(o, "lines_every_word", dense);
        for (ad = lo; ad <= hi; ad++)
        {
            uint16_t w;
            int isc = in_list(r->code, r->ncode, (uint16_t)ad);
            int isd = in_list(r->data, r->ndata, (uint16_t)ad);
            const kb_image *wi = r->view ? kb_view_image(r->view, (uint16_t)ad) : r->img;
            cJSON *l;
            char txt[64], lab[96], tgt[48];
            if (!dense && !isc && !isd)
            {
                continue;
            }
            if (!wi || !kb_image_word(wi, ad, &w))
            {
                continue;
            }
            l = cJSON_CreateObject();
            add_oct(l, "addr", ad);
            add_oct(l, "word", w);
            label_text(&in->syms, (uint16_t)ad, lab, sizeof(lab));
            cJSON_AddStringToObject(l, "label", lab);
            cJSON_AddStringToObject(l, "kind", isc ? "code" : isd ? "data" : "not reached");
            if (wi != r->img)
            {
                cJSON_AddStringToObject(l, "segment", wi->name);
            }
            if (isc)
            {
                kb_disasm(w, txt, (int)sizeof(txt));
                cJSON_AddStringToObject(l, "text", txt[0] ? txt : "(not an instruction)");
                target_text((uint16_t)ad, w, r, tgt, sizeof(tgt));
                cJSON_AddStringToObject(l, "target", tgt);
            }
            else
            {
                cJSON_AddStringToObject(l, "text", "");
                cJSON_AddStringToObject(l, "target", "");
            }
            cJSON_AddItemToArray(a, l);
        }
    }
    cJSON_AddNullToObject(o, "npl");
    return o;
}

static cJSON *class_routine_json(const kb_inputs *in, uint16_t addr, long ilmer, int is_handler)
{
    cJSON *o = cJSON_CreateObject();
    add_oct(o, "addr", addr);
    cJSON_AddItemToObject(o, "names", sym_names(&in->syms, addr));
    cJSON_AddBoolToObject(o, "illegal", ilmer >= 0 && addr == (uint16_t)ilmer);
    cJSON_AddBoolToObject(o, "is_handler", is_handler);
    return o;
}

/* ---------- device interrupts (NDInsight SINTRAN/OS/36-DEVICE-INTERRUPTS-AND-BREAKPOINTS.md) ----
 *
 * Level 10 + k reads the ident code of the device, and the word at ITB1k[code - 1] is the
 * device block (0 = no device). Codes above the table size are in a list of (code, block)
 * pairs right after the table, ended by 177777. The word at block - 1 (in 044-S3IDPIT) is
 * where the driver goes on. Levels 10, 12, 13 and K05 level 11 run in page table 12
 * (026-S3IMPIT); level 11 on L07 and M06 runs in page table 15 (066-S3IIPIT), and its table
 * is in that image too (doc 36 sections 2-3; checked against the bytes 2026-12-13).
 *
 * On disk many block - 1 words are 0 or 1 (set when the driver first waits) and the HDLC
 * entries hold placeholder blocks that SINTRAN fills in at start (doc 36 section 3). Only a
 * block - 1 word that lies inside the level's own image is followed as code. */

#define KB_IRQ_MAX_SEEN 256

typedef struct
{
    uint16_t blk[KB_IRQ_MAX_SEEN];
    size_t n;
} irq_seen;

static int irq_seen_add(irq_seen *s, uint16_t b)
{
    size_t i;
    for (i = 0; i < s->n; i++)
    {
        if (s->blk[i] == b)
        {
            return 0;
        }
    }
    if (s->n < KB_IRQ_MAX_SEEN)
    {
        s->blk[s->n++] = b;
    }
    return 1;
}

static int in_own_image(const kb_image *img, uint16_t a)
{
    return img && img->words && a >= img->load && (uint32_t)(a - img->load) < img->count;
}

/* Page table of an interrupt level: 15 for level 11 when 066-S3IIPIT is loaded (L07, M06),
 * else 12. */
static int irq_pt(const kb_inputs *in, int level)
{
    return level == 11 && in->ipit.words ? 015 : 012;
}

/* Short name of a device block for entry_of: HDLC 1 by the version table, else the first
 * symbol at the address, else the octal address. */
static void block_label(const kb_inputs *in, uint16_t b, char *buf, size_t bufsz)
{
    size_t first;
    if (b == in->v->hdlc_out)
    {
        (void)snprintf(buf, bufsz, "HDLC 1 output");
    }
    else if (b == in->v->hdlc_in)
    {
        (void)snprintf(buf, bufsz, "HDLC 1 input");
    }
    else if (kb_syms_at(&in->syms, b, &first))
    {
        (void)snprintf(buf, bufsz, "%s", in->syms.s[first].name);
    }
    else
    {
        (void)snprintf(buf, bufsz, "block %06o", (unsigned)b);
    }
}

/* The entry of the running system (in->running) for level + code, or NULL. */
static const cJSON *running_find(const kb_inputs *in, int level, unsigned code)
{
    const cJSON *e;
    char cb[16];
    (void)snprintf(cb, sizeof(cb), "%06o", code);
    cJSON_ArrayForEach(e, cJSON_GetObjectItemCaseSensitive(in->running, "interrupts"))
    {
        const cJSON *l = cJSON_GetObjectItemCaseSensitive(e, "level");
        const cJSON *c = cJSON_GetObjectItemCaseSensitive(e, "code");
        if (cJSON_IsNumber(l) && l->valueint == level && cJSON_IsString(c) &&
            strcmp(c->valuestring, cb) == 0)
        {
            return e;
        }
    }
    return NULL;
}

static uint16_t oct16(const char *s)
{
    return (uint16_t)strtoul(s, NULL, 8);
}

/* Driver addresses measured at block - 1 on a running system: each distinct (level, address)
 * is decoded from the address itself, in the level's image (doc 36 section 2); the word
 * before it is reported, not required to be a call. An address outside that image is
 * refused by name. Returns {image, read, entries[], refused[]} or NULL. */
static cJSON *kb_running_seeds(const kb_inputs *in, kb_rset *rs, seedlist *seeds)
{
    cJSON *o, *ents, *refused;
    const cJSON *e;
    irq_seen *seen;
    char what[96], src[80];

    if (!in->running)
    {
        return NULL;
    }
    seen = calloc(4, sizeof(irq_seen));
    if (!seen)
    {
        return NULL;
    }
    o = cJSON_CreateObject();
    cJSON_AddItemToObject(
        o, "image", cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(in->running, "image"), 1));
    cJSON_AddItemToObject(
        o, "read", cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(in->running, "read"), 1));
    ents = cJSON_AddArrayToObject(o, "entries");
    refused = cJSON_AddArrayToObject(o, "refused");
    (void)snprintf(src, sizeof(src), "read at block - 1 on a running %s", in->v->ver);
    cJSON_ArrayForEach(e, cJSON_GetObjectItemCaseSensitive(in->running, "interrupts"))
    {
        const cJSON *l = cJSON_GetObjectItemCaseSensitive(e, "level");
        const cJSON *c = cJSON_GetObjectItemCaseSensitive(e, "continue_at");
        int level, pt;
        const kb_image *view;
        uint16_t a, wb = 0;
        cJSON *r;
        char dis[64];
        if (!cJSON_IsNumber(l) || l->valueint < 10 || l->valueint > 13 || !cJSON_IsString(c))
        {
            continue;
        }
        level = l->valueint;
        a = oct16(c->valuestring);
        if (!irq_seen_add(&seen[level - 10], a))
        {
            continue;
        }
        pt = irq_pt(in, level);
        view = kb_pt_image(in, pt);
        r = cJSON_CreateObject();
        cJSON_AddNumberToObject(r, "level", level);
        add_oct(r, "continue_at", a);
        if (!in_own_image(view, a))
        {
            cJSON_AddStringToObject(r, "why",
                                    view ? "not inside the level's image"
                                         : "the level's image is not loaded");
            cJSON_AddStringToObject(r, "segment", view ? view->name : "");
            cJSON_AddItemToArray(refused, r);
            continue;
        }
        cJSON_AddStringToObject(r, "segment", view->name);
        if (kb_image_word(view, (uint32_t)a - 1u, &wb))
        {
            add_oct(r, "word_before", wb);
            kb_disasm(wb, dis, (int)sizeof(dis));
            cJSON_AddStringToObject(r, "word_before_text", dis);
        }
        else
        {
            cJSON_AddNullToObject(r, "word_before");
            cJSON_AddNullToObject(r, "word_before_text");
        }
        (void)snprintf(what, sizeof(what), "level %d interrupt, read on a running %s", level,
                       in->v->ver);
        seed_add(seeds,
                 kb_rset_add(rs, a, view, view, pt, "interrupt level (doc 36 section 2)", NULL),
                 what, level);
        cJSON_AddItemToArray(ents, r);
    }
    cJSON_AddStringToObject(o, "source", src);
    free(seen);
    return o;
}

/* One ident: an interrupts[] object, and a seed when block - 1 is a code address of the
 * level's image (once per level and block). */
static void irq_entry(const kb_inputs *in, kb_rset *rs, seedlist *seeds, irq_seen *seen,
                      cJSON *list, int level, unsigned code, uint16_t blk, const char *found_in,
                      size_t *nfollowed)
{
    cJSON *o = cJSON_CreateObject();
    int pt = irq_pt(in, level);
    const kb_image *view = kb_pt_image(in, pt);
    uint16_t c = 0;
    char pb[8], what[96], lab[32];

    cJSON_AddNumberToObject(o, "level", level);
    add_oct(o, "code", code);
    add_oct(o, "block", blk);
    cJSON_AddItemToObject(o, "block_names", sym_names(&in->syms, blk));
    cJSON_AddStringToObject(o, "found_in", found_in);
    {
        const cJSON *re = running_find(in, level, code);
        if (re)
        {
            cJSON *ro = cJSON_AddObjectToObject(o, "running");
            cJSON_AddItemToObject(
                ro, "block", cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(re, "block"), 1));
            cJSON_AddItemToObject(
                ro, "continue_at",
                cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(re, "continue_at"), 1));
        }
        else
        {
            cJSON_AddNullToObject(o, "running");
        }
    }
    if ((level == 12 || level == 13) && code >= 0150 && code <= 0155)
    {
        /* HDLC slots: on disk the K05, L07 and M06 tables hold placeholder blocks here, one
         * every 453 words (read 2026-12-13); SINTRAN fills in the real blocks at start (doc 36
         * section 3: code 150 on L07 holds 001655 and 001754 on disk, 075306 and 075450 live) */
        cJSON_AddNullToObject(o, "continue_at");
        cJSON_AddNullToObject(o, "segment");
        cJSON_AddStringToObject(o, "note",
                                "HDLC slot: the block on disk is a placeholder, filled in when "
                                "SINTRAN starts (doc 36 section 3); see hdlc for the real blocks");
    }
    else if (!kb_image_word(&in->dpit, (uint32_t)blk - 1u, &c))
    {
        cJSON_AddNullToObject(o, "continue_at");
        cJSON_AddNullToObject(o, "segment");
        cJSON_AddStringToObject(o, "note",
                                "block - 1 is not in 044-S3IDPIT: a placeholder on disk, filled "
                                "in when SINTRAN starts (doc 36 section 3)");
    }
    else if (c == 0 || c == 1)
    {
        cJSON_AddNullToObject(o, "continue_at");
        cJSON_AddNullToObject(o, "segment");
        cJSON_AddStringToObject(o, "note", c == 0 ? "block - 1 is 000000 on disk: set at run time"
                                                  : "block - 1 is 000001 on disk: set at run time");
    }
    else if (in_own_image(view, c))
    {
        add_oct(o, "continue_at", c);
        cJSON_AddStringToObject(o, "segment", view->name);
        cJSON_AddNullToObject(o, "note");
        (*nfollowed)++;
        if (irq_seen_add(&seen[level - 10], blk))
        {
            block_label(in, blk, lab, sizeof(lab));
            (void)snprintf(what, sizeof(what), "level %d interrupt, %s (block - 1 on disk)", level,
                           lab);
            seed_add(seeds,
                     kb_rset_add(rs, c, view, view, pt, "interrupt level (doc 36 section 2)",
                                 NULL),
                     what, level);
        }
    }
    else
    {
        add_oct(o, "continue_at", c);
        cJSON_AddNullToObject(o, "segment");
        cJSON_AddStringToObject(o, "note",
                                "block - 1 is not an address inside the level's image: not "
                                "followed");
    }
    (void)snprintf(pb, sizeof(pb), "%o", (unsigned)pt);
    cJSON_AddStringToObject(o, "page_table_number", pb);
    cJSON_AddItemToArray(list, o);
}

/* Read the four ident tables and the HDLC request table; seed the routines. Returns the
 * interrupts[] array; *hdlc gets the HDLC object. */
static cJSON *kb_interrupts(const kb_inputs *in, kb_rset *rs, seedlist *seeds, cJSON **hdlc,
                            cJSON *tables, size_t *nfollowed)
{
    static const char *const hdlc_names[] = {"HDSTA", "SMCLE", "HDSIN", "SPSTA", "XSSND",
                                             "XSHDR", "XSSDA", "HDREC", "HOINT", "HIINT",
                                             "TRASE", "RECSE", "TYENT"};
    /* level per name: doc 36 section 5 table (0 = "12 or 13" or not given); TYENT: level 12,
     * terminal input (doc 36 section 4) */
    static const int hdlc_levels[] = {0, 0, 0, 0, 12, 13, 13, 13, 12, 13, 12, 13, 12};
    static const char hdlc_src[] = "page table 12, 026-S3IMPIT (doc 36 sections 2 and 5)";
    static const char *const req_what[8] = {
        "reset the card", "data", "reset one direction", "reset the card",
        "set up the card", "status", "send, XMSG entry", "receive, XMSG entry"};
    irq_seen *seen = calloc(4, sizeof(irq_seen));
    cJSON *list = cJSON_CreateArray();
    cJSON *h, *ents;
    const kb_image *mview = kb_pt_image(in, 012);
    int k;
    unsigned n;
    char what[96];

    *hdlc = NULL;
    if (!seen)
    {
        return list;
    }
    for (k = 0; k < 4; k++)
    {
        int level = 10 + k;
        const kb_image *timg = kb_pt_image(in, irq_pt(in, level));
        uint16_t tab = in->v->itb[k], size = in->v->itb_size[k], w, b;
        uint32_t a;
        cJSON *t = cJSON_CreateObject();
        int ended = 0;

        cJSON_AddNumberToObject(t, "level", level);
        add_oct(t, "table", tab);
        add_oct(t, "size", size);
        cJSON_AddStringToObject(t, "segment", timg ? timg->name : "");
        for (n = 0; n < size; n++)
        {
            if (timg && kb_image_word(timg, (uint32_t)tab + n, &w) && w != 0)
            {
                irq_entry(in, rs, seeds, seen, list, level, n + 1, w, "ident table", nfollowed);
            }
        }
        /* the level's own pair list (ITE1k, not the words after the table): pairs of (code,
         * block) up to the first code 177777; a pair with code 0 is an empty slot */
        add_oct(t, "pair_list", in->v->ite[k]);
        for (a = in->v->ite[k]; timg && kb_image_word(timg, a, &w); a += 2)
        {
            if (w == 0177777)
            {
                ended = 1;
                break;
            }
            if (w != 0 && kb_image_word(timg, a + 1, &b) && b != 0)
            {
                irq_entry(in, rs, seeds, seen, list, level, w, b, "pair list", nfollowed);
            }
        }
        if (ended)
        {
            add_oct(t, "pair_list_end", (unsigned)a);
        }
        else
        {
            cJSON_AddNullToObject(t, "pair_list_end");
            cJSON_AddStringToObject(t, "pair_list_note",
                                    "the list runs out of the image before a code 177777");
        }
        cJSON_AddItemToArray(tables, t);
    }
    free(seen);

    /* HDLC (doc 36 section 5): the request table, the two HDLC 1 blocks, the named routines */
    h = cJSON_CreateObject();
    add_oct(h, "request_table", in->v->hdlc_req);
    ents = cJSON_AddArrayToObject(h, "requests");
    for (n = 0; n < 8; n++)
    {
        uint16_t w = 0, i0 = 0;
        cJSON *e = cJSON_CreateObject();
        cJSON_AddNumberToObject(e, "request", n);
        cJSON_AddStringToObject(e, "what", req_what[n]);
        if (!kb_image_word(&in->mpit, (uint32_t)in->v->hdlc_req + n, &w))
        {
            cJSON_AddNullToObject(e, "address");
            cJSON_AddItemToArray(ents, e);
            continue;
        }
        add_oct(e, "address", w);
        /* entries 1 and 2: JMP I ,B 73 (125473) and JPL I ,B 72 (135472), read from the bytes */
        if (kb_image_word(&in->mpit, w, &i0) && (i0 == 0125473 || i0 == 0135472))
        {
            cJSON_AddStringToObject(e, "goes_through",
                                    i0 == 0125473 ? "JMP I ,B 73: the address in B+73"
                                                  : "JPL I ,B 72: the address in B+72");
        }
        else if (in_own_image(mview, w))
        {
            (void)snprintf(what, sizeof(what), "HDLC request %u: %s", n, req_what[n]);
            seed_add(seeds, kb_rset_add(rs, w, mview, mview, 012, hdlc_src, NULL),
                     what, 0);
        }
        cJSON_AddItemToArray(ents, e);
    }
    ents = cJSON_AddArrayToObject(h, "blocks");
    for (k = 0; k < 2; k++)
    {
        uint16_t blk = k == 0 ? in->v->hdlc_out : in->v->hdlc_in, io = 0, v;
        int level = k == 0 ? 12 : 13;
        const char *dir = k == 0 ? "output" : "input";
        static const int offs[3] = {-1, 072, 073};
        static const char *const offn[3] = {"B-1", "B+72", "B+73"};
        int q;
        cJSON *e = cJSON_CreateObject();
        cJSON_AddStringToObject(e, "device", k == 0 ? "HDLC 1 output" : "HDLC 1 input");
        add_oct(e, "block", blk);
        cJSON_AddItemToObject(e, "block_names", sym_names(&in->syms, blk));
        cJSON_AddNumberToObject(e, "level", level);
        if (!kb_image_word(&in->dpit, (uint32_t)blk - 3u, &io) || io != 0165640)
        {
            cJSON_AddStringToObject(e, "note", "B-3 is not IOX 1640 (165640): block not used");
            cJSON_AddItemToArray(ents, e);
            continue;
        }
        for (q = 0; q < 3; q++)
        {
            if (!kb_image_word(&in->dpit, (uint32_t)(blk + offs[q]), &v))
            {
                cJSON_AddNullToObject(e, offn[q]);
                continue;
            }
            add_oct(e, offn[q], v);
            if (in_own_image(mview, v))
            {
                (void)snprintf(what, sizeof(what), "level %d, HDLC 1 %s: the address in %s", level,
                               dir, offn[q]);
                seed_add(seeds, kb_rset_add(rs, v, mview, mview, 012, hdlc_src, NULL),
                         what, level);
            }
        }
        cJSON_AddItemToArray(ents, e);
    }
    for (n = 0; n < sizeof(hdlc_names) / sizeof(hdlc_names[0]); n++)
    {
        long v = kb_syms_value(&in->syms, hdlc_names[n], NULL);
        if (v >= 0 && in_own_image(mview, (uint16_t)v))
        {
            (void)snprintf(what, sizeof(what), "%s (named in doc 36 section %s)", hdlc_names[n],
                           n + 1 == sizeof(hdlc_names) / sizeof(hdlc_names[0]) ? "4" : "5");
            seed_add(seeds, kb_rset_add(rs, (uint16_t)v, mview, mview, 012, hdlc_src, NULL),
                     what, hdlc_levels[n]);
        }
    }
    *hdlc = h;
    return list;
}

/* Driver addresses read on a running machine (the block - 1 words are empty on disk). Each is
 * the word after a call to ID10 or ID11, so it is taken only when the word before it is a
 * JPL I (135000-135377, P-relative pointer) to that ID routine, straight or through a short
 * stub (reaches_id). ID10 and ID11 are not in the symbol lists; their addresses are from
 * doc 36 section 3. */
typedef struct
{
    const char *ver;
    int level;
    uint16_t addr;
    uint16_t id; /* ID10 / ID11 of that level, doc 36 section 3 */
    const char *what;
} live_entry;

static const live_entry live_entries[] = {
    {"L07", 10, 056726, 033537, "level 10 interrupt, terminal 1 output"},
    {"L07", 11, 056125, 032002, "level 11 interrupt, disk (SMD)"},
    {"L07", 11, 047535, 032002, "level 11 interrupt, floppy 1"},
};

/* 1 if a JPL to target ends up in the ID routine id with L unchanged: target is id itself,
 * or a stub of at most 8 words that go on to the next word without touching L (no jump, no
 * skip, no register operation with L as destination) and ends in JMP I through a P-relative
 * pointer (125000-125377) that holds id. L07 terminal 1 output: 055720 ION, COPY, LDX ,B 0,
 * STA ,X -1, 055724 JMP I 43 reading 055767 = 033537 (ID10). */
static int reaches_id(const kb_image *view, uint16_t target, uint16_t id)
{
    uint16_t a = target, w = 0, p = 0;
    int n;
    if (target == id)
    {
        return 1;
    }
    for (n = 0; n < 8; n++, a++)
    {
        if (!kb_image_word(view, a, &w))
        {
            return 0;
        }
        if ((w & 0177400) == 0125000)
        {
            uint16_t pa = (uint16_t)(a + (signed char)(w & 0377));
            return kb_image_word(view, pa, &p) && p == id;
        }
        if (kb_classify(w) != KB_I_PLAIN)
        {
            return 0;
        }
        if (w >= 0144000 && w <= 0147377 && (w & 7) == 4)
        {
            return 0; /* register operation into L (destination field 4) */
        }
    }
    return 0;
}

static cJSON *kb_live_entries(const kb_inputs *in, kb_rset *rs, seedlist *seeds)
{
    static const char src[] = "read on a running L07 (carving session)";
    cJSON *list = cJSON_CreateArray();
    size_t i;
    for (i = 0; i < sizeof(live_entries) / sizeof(live_entries[0]); i++)
    {
        const live_entry *le = &live_entries[i];
        int pt = irq_pt(in, le->level);
        const kb_image *view = kb_pt_image(in, pt);
        uint16_t j = 0, p = 0;
        uint32_t pa;
        cJSON *o;
        char pb[8];
        if (strcmp(le->ver, in->v->ver) != 0)
        {
            continue;
        }
        o = cJSON_CreateObject();
        cJSON_AddNumberToObject(o, "level", le->level);
        add_oct(o, "continue_at", le->addr);
        cJSON_AddStringToObject(o, "what", le->what);
        cJSON_AddStringToObject(o, "source", src);
        cJSON_AddStringToObject(o, "segment", view ? view->name : "");
        (void)snprintf(pb, sizeof(pb), "%o", (unsigned)pt);
        cJSON_AddStringToObject(o, "page_table_number", pb);
        if (view && in_own_image(view, le->addr) &&
            kb_image_word(view, (uint32_t)le->addr - 1u, &j) && (j & 0177400) == 0135000 &&
            (pa = (uint32_t)((le->addr - 1u + (signed char)(j & 0377)) & 0xFFFFu),
             kb_image_word(view, pa, &p)) &&
            reaches_id(view, p, le->id))
        {
            cJSON_AddBoolToObject(o, "check_passed", 1);
            seed_add(seeds, kb_rset_add(rs, le->addr, view, view, pt, src, NULL), le->what,
                     le->level);
        }
        else
        {
            cJSON_AddBoolToObject(o, "check_passed", 0);
            cJSON_AddStringToObject(o, "note",
                                    "the word before is not a JPL I that reaches the "
                                    "level's ID routine (straight or by a stub): not added");
        }
        cJSON_AddItemToArray(list, o);
    }
    return list;
}

cJSON *kb_build(kb_inputs *in, kb_rset *rs)
{
    cJSON *doc = cJSON_CreateObject();
    cJSON *calls = cJSON_CreateArray();
    cJSON *syms = cJSON_CreateArray();
    cJSON *routines = cJSON_CreateArray();
    cJSON *src, *notes, *cnt, *y;
    cJSON *irqs, *hdlc = NULL, *irq_tables = cJSON_CreateArray();
    cJSON *live;
    cJSON *runsys;
    size_t nirqf = 0;
    seedlist seeds = {0};
    cJSON **entry_of, **called_by, **called_by_t;
    int *level_of;
    unsigned mon;
    size_t i, k, nfound = 0, nend = 0, nnotf = 0, ndec = 0, npt = 0;
    uint16_t callp = 0;
    long ilmer = sym1(in, "ILMER");
    char what[96];
    static const char lvl2_src[] = "CALLP and the class routines run on level 2, which stays in "
                                   "page table 12 (doc 35 sections 1-3)";

    kb_inputs_link(in);
    cJSON_AddStringToObject(doc, "version", in->v->ver);
    cJSON_AddStringToObject(doc, "generator", "nd-lang sintran-browser");
    src = cJSON_AddObjectToObject(doc, "sources");
    cJSON_AddStringToObject(src, "gotab", "026-S3IMPIT at MGOTA");
    add_oct(src, "gotab_address", in->v->gotab);
    cJSON_AddStringToObject(src, "mctab", "044-S3IDPIT at MCTAB");
    add_oct(src, "mctab_address", in->v->mctab);
    add_oct(src, "typet_address", in->v->typet);
    add_oct(src, "tmcta_address", in->v->tmcta);
    add_oct(src, "mppta_address", in->v->mppta);
    add_oct(src, "mfell", in->v->mfell);
    cJSON_AddStringToObject(src, "mfell_source", in->v->mfell_note);
    add_oct(src, "mpit_load", in->mpit.load);
    cJSON_AddStringToObject(src, "code_image_rule",
                            "a routine with a known page table is read from that page table's "
                            "image (4 006-S3FS, 5 050-S3I5PIT, 10 025-S3IRPIT, 12 026-S3IMPIT; "
                            "below the image's load address and for 7 the resident common code; "
                            "doc 35 section 4). A routine whose page table is not known is read "
                            "from 026-S3IMPIT inside its range, else from the resident common "
                            "code, with a warning.");
    cJSON_AddStringToObject(src, "carve",
                            "tools/sintran-segment-carver/versions/<carve>/segments, resident");
    cJSON_AddStringToObject(src, "symbols", "SINTRAN/NPL-SOURCE/SYMBOLS/<version>/<file>.SYMB.TXT");
    cJSON_AddStringToObject(src, "manual", "Developer/MON/calls/<n>B_<name>.yaml");
    cJSON_AddStringToObject(src, "level_and_page_table",
                            "SINTRAN/OS/35-MON-CALL-LEVEL-AND-PAGE-TABLE.md; tables read here");
    cJSON_AddStringToObject(src, "disassembler",
                            "nd-lang toolchain/nd100/nd100-tools nd100-dis/decode.c, "
                            "ND-100 mode");
    notes = cJSON_AddArrayToObject(doc, "notes");
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Symbol names keep 5 characters; a name with the same value "
                                  "can be an unrelated symbol of another address space."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("After a JPL the flow goes on at the next word; a called "
                                  "routine that never returns is not detected."));
    cJSON_AddItemToArray(notes,
                         cJSON_CreateString("Routines are keyed by segment + start: the same "
                                            "address can be different code in different images."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Routines are seeded from GOTAB, MCTAB, the fast stubs, the "
                                  "class routines (TYPET), MFELL, CALLP, the device interrupt "
                                  "entries (doc 36: ident tables, HDLC request table and blocks, "
                                  "the routines named there), then every JPL and JMP I target, "
                                  "which inherits its caller's page table. Other bare symbols "
                                  "are not used as entries."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("RT and background in TYPET: which of the pair is which is "
                                  "inferred in doc 35 from the symbol BACKG."));

    for (mon = 0; mon < 0400; mon++)
    {
        kb_callinfo ci;
        cJSON *route = kb_call_route(in, mon, &ci);
        cJSON *c = cJSON_CreateObject();
        cJSON *yy = yaml_for(in, mon);
        cJSON *g, *gt;
        char buf[16];
        (void)snprintf(buf, sizeof(buf), "%o", mon);
        cJSON_AddStringToObject(c, "mon", buf);
        if (yy && cJSON_IsString(cJSON_GetObjectItemCaseSensitive(yy, "name")))
        {
            cJSON_AddStringToObject(c, "manual",
                                    cJSON_GetObjectItemCaseSensitive(yy, "name")->valuestring);
        }
        else
        {
            cJSON_AddNullToObject(c, "manual");
        }
        cJSON_AddItemToObject(c, "route", route);
        if (ci.have_class)
        {
            (void)snprintf(what, sizeof(what), "%o", ci.cls);
            cJSON_AddStringToObject(c, "class", what);
            cJSON_AddItemToObject(
                c, "rt_routine",
                class_routine_json(in, ci.rt, ilmer, ci.have_handler && ci.rt == ci.handler));
            cJSON_AddItemToObject(
                c, "background_routine",
                class_routine_json(in, ci.bg, ilmer, ci.have_handler && ci.bg == ci.handler));
            /* the class routines run on level 2 in MPIT */
            (void)snprintf(what, sizeof(what), "class %o RT routine (TYPET)", ci.cls);
            seed_add(&seeds, add_entry_routine(in, rs, ci.rt, 012, lvl2_src), what, 2);
            (void)snprintf(what, sizeof(what), "class %o background routine (TYPET)", ci.cls);
            seed_add(&seeds, add_entry_routine(in, rs, ci.bg, 012, lvl2_src), what, 2);
        }
        else
        {
            cJSON_AddNullToObject(c, "class");
            cJSON_AddNullToObject(c, "rt_routine");
            cJSON_AddNullToObject(c, "background_routine");
        }
        cJSON_AddBoolToObject(c, "class_routine_entered", ci.entry_own);
        if (ci.have_handler)
        {
            /* MON 333/344 shape: the handler's own page table is MPPTA[n], not proven */
            int hpt = ci.pt;
            const char *hsrc = ci.pt_source;
            const kb_image *view, *img;
            size_t hri;
            if (ci.entry_own)
            {
                cJSON *mp = cJSON_GetObjectItemCaseSensitive(route, "mppta");
                hpt = cJSON_IsNumber(mp) && pt_name(mp->valueint) ? mp->valueint : -1;
                hsrc = "MPPTA[n]; the call enters its class routine on level 2 and the path "
                       "from there to the handler was not followed";
            }
            add_oct(c, "handler", ci.handler);
            cJSON_AddItemToObject(c, "handler_symbols", sym_names(&in->syms, ci.handler));
            hri = add_entry_routine(in, rs, ci.handler, hpt, hsrc);
            (void)snprintf(what, sizeof(what), "MON %sB handler", buf);
            seed_add(&seeds, hri, what, ci.entry_own ? 0 : ci.level);
            view = hpt >= 0 ? kb_pt_image(in, hpt) : NULL;
            img = view ? kb_view_image(view, ci.handler) : fallback_image(in, ci.handler);
            if (img)
            {
                cJSON_AddStringToObject(c, "code_segment", img->name);
            }
            else
            {
                cJSON_AddNullToObject(c, "code_segment");
            }
            add_pt_fields(c, hpt, hsrc);
            if (pt_name(hpt))
            {
                cJSON_AddNullToObject(c, "warning");
            }
            else if (img)
            {
                add_taken_from(c, img);
            }
            else
            {
                cJSON_AddStringToObject(c, "warning", "page table not known; not decoded");
            }
            if (pt_name(hpt) && !img)
            {
                cJSON_ReplaceItemInObjectCaseSensitive(
                    c, "warning",
                    cJSON_CreateString("the handler address is not in any image of its page "
                                       "table"));
            }
        }
        else
        {
            cJSON_AddNullToObject(c, "handler");
            cJSON_AddItemToObject(c, "handler_symbols", cJSON_CreateArray());
            cJSON_AddNullToObject(c, "code_segment");
            add_pt_fields(c, ci.pt, ci.pt_source);
            cJSON_AddStringToObject(c, "warning", "handler not known");
        }
        if (ci.level)
        {
            cJSON_AddNumberToObject(c, "level", ci.level);
        }
        else
        {
            cJSON_AddNullToObject(c, "level");
        }
        g = cJSON_GetObjectItemCaseSensitive(route, "kind");
        gt = cJSON_GetObjectItemCaseSensitive(route, "gotab");
        if (cJSON_IsString(g) && strcmp(g->valuestring, "MFELL") != 0 && cJSON_IsString(gt) &&
            (!ci.have_handler || (uint16_t)strtoul(gt->valuestring, NULL, 8) != ci.handler))
        {
            /* the level-14 slot target itself is code too; page table not known */
            uint16_t ga = (uint16_t)strtoul(gt->valuestring, NULL, 8);
            (void)snprintf(what, sizeof(what), "MON %sB GOTAB slot (level 14)", buf);
            seed_add(&seeds, add_entry_routine(in, rs, ga, -1, NULL), what, 14);
        }
        cJSON_AddItemToObject(c, "yaml", yy ? cJSON_Duplicate(yy, 1) : cJSON_CreateNull());
        cJSON_AddItemToArray(calls, c);
    }
    /* MON numbers 400 and up from the YAMLs: not in GOTAB (doc 31 note D: the number is
     * masked to 8 bits) */
    cJSON_ArrayForEach(y, in->yamls)
    {
        cJSON *oc = cJSON_GetObjectItemCaseSensitive(y, "octal");
        unsigned long n;
        cJSON *c;
        char buf[32];
        if (!cJSON_IsString(oc))
        {
            continue;
        }
        n = strtoul(oc->valuestring, NULL, 8);
        if (n < 0400)
        {
            continue;
        }
        c = cJSON_CreateObject();
        (void)snprintf(buf, sizeof(buf), "%lo", n & 0xFFFFFul);
        cJSON_AddStringToObject(c, "mon", buf);
        if (cJSON_IsString(cJSON_GetObjectItemCaseSensitive(y, "name")))
        {
            cJSON_AddStringToObject(c, "manual",
                                    cJSON_GetObjectItemCaseSensitive(y, "name")->valuestring);
        }
        else
        {
            cJSON_AddNullToObject(c, "manual");
        }
        cJSON_AddNullToObject(c, "route");
        cJSON_AddNullToObject(c, "class");
        cJSON_AddNullToObject(c, "rt_routine");
        cJSON_AddNullToObject(c, "background_routine");
        cJSON_AddBoolToObject(c, "class_routine_entered", 0);
        cJSON_AddNullToObject(c, "handler");
        cJSON_AddItemToObject(c, "handler_symbols", cJSON_CreateArray());
        cJSON_AddNullToObject(c, "code_segment");
        add_pt_fields(c, -1, NULL);
        cJSON_AddStringToObject(c, "warning",
                                "numbers 400 and up do not go through GOTAB or MCTAB (doc 31 "
                                "note D); handler not known");
        cJSON_AddNullToObject(c, "level");
        cJSON_AddItemToObject(c, "yaml", cJSON_Duplicate(y, 1));
        cJSON_AddItemToArray(calls, c);
    }
    /* MFELL itself (level 14), and CALLP: the word MFELL's LDA (MFELL + 2) loads */
    seed_add(&seeds, add_entry_routine(in, rs, in->v->mfell, -1, NULL),
             "MFELL (GOTAB slot of the calls passed on to level 2)", 14);
    {
        uint16_t w2;
        if (kb_image_word(&in->mpit, (uint32_t)in->v->mfell + 2, &w2) &&
            (w2 & 0177400) == 0044000 &&
            kb_image_word(&in->mpit, (uint16_t)(in->v->mfell + 2 + (signed char)(w2 & 0377)),
                          &callp) &&
            callp != 0)
        {
            add_oct(src, "callp", callp);
            seed_add(&seeds, add_entry_routine(in, rs, callp, 012, lvl2_src),
                     "CALLP: the level 2 P that MFELL sets", 2);
        }
    }
    irqs = kb_interrupts(in, rs, &seeds, &hdlc, irq_tables, &nirqf);
    live = kb_live_entries(in, rs, &seeds);
    runsys = kb_running_seeds(in, rs, &seeds);
    /* RT program starts, command and service command routines (kb_system_seeds): only those
     * whose image was decided from the bytes */
    if (in->xseeds)
    {
        for (k = 0; k < in->xseeds->n; k++)
        {
            const kb_xseed *x = &in->xseeds->s[k];
            if (x->img)
            {
                seed_add(&seeds, kb_rset_add(rs, x->addr, x->img, x->view, x->pt, x->pt_source,
                                             NULL),
                         x->what, x->level);
            }
        }
    }

    kb_flow_run(rs);

    entry_of = calloc(rs->n ? rs->n : 1, sizeof(cJSON *));
    called_by = calloc(rs->n ? rs->n : 1, sizeof(cJSON *));
    called_by_t = calloc(rs->n ? rs->n : 1, sizeof(cJSON *));
    level_of = calloc(rs->n ? rs->n : 1, sizeof(int));
    if (!entry_of || !called_by || !called_by_t || !level_of)
    {
        free(entry_of);
        free(called_by);
        free(called_by_t);
        free(level_of);
        free(seeds.s);
        return doc;
    }
    for (k = 0; k < seeds.n; k++)
    {
        size_t t = seeds.s[k].ri;
        int lv = seeds.s[k].level;
        if (!entry_of[t])
        {
            entry_of[t] = cJSON_CreateArray();
        }
        cJSON_AddItemToArray(entry_of[t], cJSON_CreateString(seeds.s[k].what));
        if (lv)
        {
            if (level_of[t] && level_of[t] != lv)
            {
                level_of[t] = -1; /* entered on more than one level */
            }
            else if (level_of[t] != -1)
            {
                level_of[t] = lv;
            }
        }
    }
    free(seeds.s);
    for (i = 0; i < rs->n; i++)
    {
        for (k = 0; k < rs->r[i].ncalls; k++)
        {
            size_t t = rs->r[i].calls[k];
            cJSON *o = cJSON_CreateObject();
            char buf[16];
            if (!called_by[t])
            {
                called_by[t] = cJSON_CreateArray();
                called_by_t[t] = cJSON_CreateArray();
            }
            (void)snprintf(buf, sizeof(buf), "%06o", (unsigned)rs->r[i].start);
            cJSON_AddItemToArray(called_by[t], cJSON_CreateString(buf));
            cJSON_AddStringToObject(o, "start", buf);
            cJSON_AddStringToObject(o, "segment", rs->r[i].img ? rs->r[i].img->name : "");
            cJSON_AddItemToArray(called_by_t[t], o);
        }
    }
    for (i = 0; i < rs->n; i++)
    {
        const kb_routine *r = &rs->r[i];
        cJSON *n;
        nfound++;
        if (r->img)
        {
            ndec++;
        }
        if (r->pt >= 0)
        {
            npt++;
        }
        if (r->img && r->ends_open == 0 && !r->capped)
        {
            nend++;
        }
        cJSON_ArrayForEach(n, r->notes)
        {
            cJSON *wt = cJSON_GetObjectItemCaseSensitive(n, "what");
            if (cJSON_IsString(wt) && strncmp(wt->valuestring, "not followed", 12) == 0)
            {
                nnotf++;
            }
        }
        cJSON_AddItemToArray(routines, routine_json(in, rs, i, entry_of[i], level_of[i],
                                                    called_by[i], called_by_t[i]));
    }
    free(entry_of);
    free(called_by);
    free(called_by_t);
    free(level_of);

    /* symbols */
    for (i = 0; i < in->syms.n;)
    {
        uint16_t ad = in->syms.s[i].addr;
        size_t first, n = kb_syms_at(&in->syms, ad, &first), q;
        cJSON *o = cJSON_CreateObject(), *cov = cJSON_CreateArray();
        add_oct(o, "addr", ad);
        cJSON_AddItemToObject(o, "names", sym_names(&in->syms, ad));
        /* carved segments whose symbol file is one of these names' files and whose address
         * range holds the address: a fact about the ranges, not a claim the symbol is there */
        for (q = 0; q < in->nsegs; q++)
        {
            const kb_seginfo *sg = &in->segs[q];
            size_t z;
            int match = 0;
            if (!sg->has_load || ad < sg->load || ad - sg->load >= sg->words)
            {
                continue;
            }
            for (z = 0; z < n; z++)
            {
                if (strcmp(in->syms.files[in->syms.s[first + z].file], sg->symbol_file) == 0)
                {
                    match = 1;
                }
            }
            if (match)
            {
                cJSON_AddItemToArray(cov, cJSON_CreateString(sg->name));
            }
        }
        cJSON_AddItemToObject(o, "segments_in_range", cov);
        cJSON_AddNullToObject(o, "page_table");
        cJSON_AddItemToArray(syms, o);
        i = first + (n ? n : 1);
    }

    cnt = cJSON_AddObjectToObject(doc, "counts");
    cJSON_AddNumberToObject(cnt, "calls", cJSON_GetArraySize(calls));
    cJSON_AddNumberToObject(cnt, "symbols", cJSON_GetArraySize(syms));
    cJSON_AddNumberToObject(cnt, "routines", (double)nfound);
    cJSON_AddNumberToObject(cnt, "routines_decoded", (double)ndec);
    cJSON_AddNumberToObject(cnt, "routines_page_table_known", (double)npt);
    cJSON_AddNumberToObject(cnt, "routines_end_found", (double)nend);
    cJSON_AddNumberToObject(cnt, "not_followed", (double)nnotf);
    cJSON_AddNumberToObject(cnt, "interrupts", cJSON_GetArraySize(irqs));
    cJSON_AddNumberToObject(cnt, "interrupts_followed", (double)nirqf);
    cJSON_AddItemToObject(doc, "calls", calls);
    cJSON_AddItemToObject(doc, "symbols", syms);
    cJSON_AddItemToObject(doc, "routines", routines);
    cJSON_AddItemToObject(doc, "interrupt_tables", irq_tables);
    cJSON_AddItemToObject(doc, "interrupts", irqs);
    cJSON_AddItemToObject(doc, "interrupts_running_machine", live);
    cJSON_AddItemToObject(doc, "running_system", runsys ? runsys : cJSON_CreateNull());
    cJSON_AddItemToObject(doc, "hdlc", hdlc ? hdlc : cJSON_CreateNull());
    return doc;
}
