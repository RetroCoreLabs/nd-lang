/*
 * kb_system.c - the per-version system file (sintran-<v>-system.json). See kb_system.h and
 * docs/guide/tool-sintran-browser.md, section "The system file".
 *
 * Where each table is (all octal, word addresses; the carving session found and checked these
 * on 2026-12-13, and each is read again here from the bytes):
 *   RT table        044-S3IDPIT: word 004020 = first record, word 004323 = end; 22-word records
 *   device tables   044-S3IDPIT 004327: 32 table addresses, one per group of 100 devices; each
 *                   table is in the resident common code: count 100, then (input, output) blocks
 *   commands        3COMT (SYMBOL-1-LIST) in segment 003: 4 words, word 0 = name address,
 *                   word 2 = routine
 *   error texts     014-S3ERRP: a pointer table, one text per index
 *   field names     K05 segment 003, L07/M06 segment 071: name, signed offset, type, class;
 *                   ends with 177777
 * Not checked by the carving session (read here, meanings of the other words left null):
 *   kernel variables, service commands.
 */
#include "kb_system.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- per version ---------- */

typedef struct
{
    const char *ver;
    uint16_t rt_fptr, rt_eptr; /* words holding the first and end record address */
    uint16_t devtab;           /* 32 table addresses */
    uint16_t comt;             /* 3COMT, checked against SYMBOL-1-LIST */
    uint16_t errtab;
    int fld_in_003; /* 1: field names, kernel variables and service commands in segment 003 */
    uint16_t fld;   /* field name list */
    uint16_t kvar;  /* kernel variable list (first entry, MAXP) */
    uint16_t svc;   /* service command table */
    /* The command dispatcher in 003 after the 3COMT lookup (SINCO; L07 read word by word in
     * NDInsight .../L-VSX-500/re/command-processor/S3CP-PARSER/LOOKUP.md and
     * COMMAND-PROCESSOR-CARVE-2026-12-03.md section 1; the same words found in K05 and M06 by
     * searching for the record read, read again here 2026-12-13): cmd_read = the record read,
     * cmd_mon = the MON number test, cmd_call = the call of word 2. svc_call: the call of a
     * service command's word 2 (in 003 on K05, 071 on L07/M06). */
    uint16_t cmd_read, cmd_mon, cmd_call;
    uint16_t svc_call;
} sysver;

static const sysver sysvers[] = {
    {"K05", 0004020, 0004323, 0004327, 0045772, 0034264, 1, 0133126, 0131203, 0117735, 0045532,
     0045575, 0045606, 0122426},
    {"L07", 0004020, 0004323, 0004327, 0052077, 0034253, 0, 0055270, 0053324, 0042006, 0051641,
     0051704, 0051715, 0044500},
    {"M06", 0004020, 0004323, 0004327, 0057736, 0034253, 0, 0055466, 0053513, 0042161, 0057500,
     0057543, 0057554, 0044702},
};

/* RT record words (octal word numbers), proven by the carving session 2026-12-13 against
 * LIST-RT-DESCRIPTION on running K05/L07/M06 (TIMRT, STSIN, RTERR, TERMP, RTSLI, BAK01,
 * SPRT1, RWRT1): 2 initial priority, 10 start, 11 and 12 initial segments 1 and 2, 16 page
 * tables and ring; bit 0 of word 1 = background program, whose word 12 is set at start (BAK01:
 * 0 on disk, 1150/1072/1346 running). */
#define RT_W_STATUS 01u
#define RT_W_PRIO 02u
#define RT_W_START 010u
#define RT_W_SEG1 011u
#define RT_W_SEG2 012u
#define RT_W_INIPR 016u

#define RT_WORDS 22u /* 26 octal */
#define DEV_GROUPS 32u
#define DEV_PER_TABLE 0100u

static const sysver *sysver_find(const char *ver)
{
    size_t i;
    for (i = 0; i < sizeof(sysvers) / sizeof(sysvers[0]); i++)
    {
        if (strcmp(sysvers[i].ver, ver) == 0)
        {
            return &sysvers[i];
        }
    }
    return NULL;
}

static void add_oct(cJSON *o, const char *key, unsigned v)
{
    char buf[16];
    (void)snprintf(buf, sizeof(buf), "%06o", v & 0xFFFFu);
    cJSON_AddStringToObject(o, key, buf);
}

static cJSON *oct_str(unsigned v)
{
    char buf[16];
    (void)snprintf(buf, sizeof(buf), "%06o", v & 0xFFFFu);
    return cJSON_CreateString(buf);
}

/* signed offset as octal text: "0", "6", "-32" */
static void add_soct(cJSON *o, const char *key, uint16_t w)
{
    char buf[16];
    int v = w >= 0x8000u ? (int)w - 0x10000 : (int)w;
    if (v < 0)
    {
        (void)snprintf(buf, sizeof(buf), "-%o", (unsigned)-v);
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "%o", (unsigned)v);
    }
    cJSON_AddStringToObject(o, key, buf);
}

/* names of the symbols at addr; file NULL = the two kernel lists SYMBOL-1-LIST and
 * SYMBOL-2-LIST as {name, file} (the other lists - file system, ND-500, RT loader, XMSG - hold
 * small values of their own that would swamp low addresses), else names of that file stem */
static cJSON *names_at(const kb_symtab *t, uint16_t addr, const char *file)
{
    cJSON *a = cJSON_CreateArray();
    size_t first, n = kb_syms_at(t, addr, &first), i;
    for (i = 0; i < n; i++)
    {
        const kb_sym *s = &t->s[first + i];
        const char *sf = t->files[s->file];
        if (file ? strcmp(sf, file) != 0
                 : (strcmp(sf, "SYMBOL-1-LIST") != 0 && strcmp(sf, "SYMBOL-2-LIST") != 0))
        {
            continue;
        }
        if (file)
        {
            cJSON_AddItemToArray(a, cJSON_CreateString(s->name));
        }
        else
        {
            cJSON *o = cJSON_CreateObject();
            cJSON_AddStringToObject(o, "name", s->name);
            cJSON_AddStringToObject(o, "file", t->files[s->file]);
            cJSON_AddItemToArray(a, o);
        }
    }
    /* more than 8 names: the value is a small number (0, 1, ...) that many symbols share,
     * not a named address; null (notes[] says so) */
    if (file == NULL && cJSON_GetArraySize(a) > 8)
    {
        cJSON_Delete(a);
        return cJSON_CreateNull();
    }
    return a;
}

/* ---------- text ---------- */

int kb_text_at(const kb_image *img, uint16_t addr, char *buf, size_t bufsz, unsigned maxch)
{
    size_t o = 0;
    unsigned nch = 0;
    uint32_t a = addr;

    if (bufsz)
    {
        buf[0] = '\0';
    }
    while (nch < maxch)
    {
        uint16_t w;
        int k;
        if (a > 0xFFFFu || !kb_image_word(img, a, &w))
        {
            return 0;
        }
        for (k = 0; k < 2 && nch < maxch; k++)
        {
            unsigned c = k == 0 ? (unsigned)(w >> 8) : (unsigned)(w & 0xFFu);
            nch++;
            if (c == 047)
            {
                return 1;
            }
            if (c >= 040 && c <= 0176)
            {
                if (o + 1 < bufsz)
                {
                    buf[o++] = (char)c;
                    buf[o] = '\0';
                }
            }
            else if (o + 4 < bufsz)
            {
                (void)snprintf(buf + o, bufsz - o, "\\%03o", c);
                o += 4;
            }
        }
        a++;
    }
    return 0;
}

int kb_name_entry(const kb_image *img, uint16_t at, uint16_t w[4], char *name, size_t namesz)
{
    int i;
    if (namesz)
    {
        name[0] = '\0';
    }
    for (i = 0; i < 4; i++)
    {
        if (at + (uint32_t)i > 0xFFFFu || !kb_image_word(img, (uint32_t)at + (uint32_t)i, &w[i]))
        {
            return 0;
        }
    }
    return kb_text_at(img, w[0], name, namesz, 64);
}

/* ---------- links into the big file ---------- */

typedef struct
{
    uint16_t *start;
    const char **seg;
    size_t n;
    const cJSON *irqs;
} biglinks;

static uint16_t oct16(const char *s)
{
    return (uint16_t)strtoul(s, NULL, 8);
}

static void biglinks_init(biglinks *b, const cJSON *doc)
{
    const cJSON *rs = cJSON_GetObjectItemCaseSensitive(doc, "routines"), *r;
    size_t n = (size_t)cJSON_GetArraySize(rs), i = 0;
    memset(b, 0, sizeof(*b));
    b->irqs = cJSON_GetObjectItemCaseSensitive(doc, "interrupts");
    if (!n)
    {
        return;
    }
    b->start = malloc(n * sizeof(uint16_t));
    b->seg = malloc(n * sizeof(char *));
    if (!b->start || !b->seg)
    {
        free(b->start);
        free(b->seg);
        b->start = NULL;
        b->seg = NULL;
        return;
    }
    cJSON_ArrayForEach(r, rs)
    {
        const cJSON *st = cJSON_GetObjectItemCaseSensitive(r, "start");
        const cJSON *sg = cJSON_GetObjectItemCaseSensitive(r, "segment");
        if (!cJSON_IsString(st))
        {
            continue;
        }
        b->start[i] = oct16(st->valuestring);
        b->seg[i] = cJSON_IsString(sg) ? sg->valuestring : NULL;
        i++;
    }
    b->n = i;
}

static void biglinks_free(biglinks *b)
{
    free(b->start);
    free(b->seg);
}

/* [{start, segment}] of the routines in the big file that start at addr in segment seg (the
 * image the entry was decided to run in), or null; *found += 1 when there is one */
static cJSON *routine_targets(const biglinks *b, uint16_t addr, const char *seg, size_t *found)
{
    cJSON *a = NULL;
    size_t i;
    for (i = 0; i < b->n; i++)
    {
        if (b->start[i] == addr && b->seg[i] && seg && strcmp(b->seg[i], seg) == 0)
        {
            cJSON *o = cJSON_CreateObject();
            if (!a)
            {
                a = cJSON_CreateArray();
            }
            add_oct(o, "start", addr);
            if (b->seg[i])
            {
                cJSON_AddStringToObject(o, "segment", b->seg[i]);
            }
            else
            {
                cJSON_AddNullToObject(o, "segment");
            }
            cJSON_AddItemToArray(a, o);
        }
    }
    if (a)
    {
        (*found)++;
        return a;
    }
    return cJSON_CreateNull();
}

/* [{level, code}] of the interrupts in the big file whose device block is blk, or null */
static cJSON *block_interrupts(const biglinks *b, uint16_t blk, size_t *found)
{
    cJSON *a = NULL;
    const cJSON *e;
    cJSON_ArrayForEach(e, b->irqs)
    {
        const cJSON *bk = cJSON_GetObjectItemCaseSensitive(e, "block");
        const cJSON *lv = cJSON_GetObjectItemCaseSensitive(e, "level");
        const cJSON *cd = cJSON_GetObjectItemCaseSensitive(e, "code");
        if (cJSON_IsString(bk) && oct16(bk->valuestring) == blk)
        {
            cJSON *o = cJSON_CreateObject();
            if (!a)
            {
                a = cJSON_CreateArray();
            }
            cJSON_AddItemToObject(o, "level", cJSON_Duplicate(lv, 1));
            cJSON_AddItemToObject(o, "code", cJSON_Duplicate(cd, 1));
            cJSON_AddItemToArray(a, o);
        }
    }
    if (a)
    {
        (*found)++;
        return a;
    }
    return cJSON_CreateNull();
}

/* ---------- where the RT, command and service command routines run ---------- */

void kb_rt_inipr(uint16_t w, unsigned *pt, unsigned *apt, unsigned *ring)
{
    *pt = (w >> 11) & 017u;
    *apt = (w >> 7) & 017u;
    *ring = w & 3u;
}

/* every word of want[] equals the image at at.. */
static int words_are(const kb_image *img, uint32_t at, const uint16_t *want, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        uint16_t w;
        if (!kb_image_word(img, at + i, &w) || w != want[i])
        {
            return 0;
        }
    }
    return 1;
}

int kb_cmd_dispatch_check(const kb_image *s003, const char *ver, uint16_t *mask)
{
    const sysver *sv = sysver_find(ver);
    /* BSET ZRO SSPTM; AAX 1; LDF ,X 0; BSET ONE SSPTM; STF ,B -200 */
    static const uint16_t rd[] = {0174000, 0173401, 0036000, 0174200, 0030600};
    /* LDA ,B -200; JAF 3; JPL I ,B -177 */
    static const uint16_t call[] = {0044600, 0131403, 0135601};
    /* SAT -1; SKP IF DA EQL ST; JMP 6; LDX ,B -177 (the S3FS branch) */
    static const uint16_t fs[] = {0171377, 0140065, 0124006, 0054601};
    uint16_t lda, andw, jaf, m;
    if (!sv || !words_are(s003, sv->cmd_read, rd, 5) || !words_are(s003, sv->cmd_call, call, 3) ||
        !words_are(s003, (uint32_t)sv->cmd_call + 4, fs, 4))
    {
        return 0;
    }
    /* LDA ,B -177; AND <P-relative literal>; JAF 7 */
    if (!kb_image_word(s003, sv->cmd_mon, &lda) || lda != 0044601 ||
        !kb_image_word(s003, (uint32_t)sv->cmd_mon + 1, &andw) || (andw & 0177400u) != 0070000 ||
        (andw & 0200u) != 0 || !kb_image_word(s003, (uint32_t)sv->cmd_mon + 2, &jaf) ||
        jaf != 0131407 ||
        !kb_image_word(s003, (uint32_t)sv->cmd_mon + 1 + (andw & 0177u), &m) || m == 0)
    {
        return 0;
    }
    *mask = m;
    return 1;
}

int kb_svc_dispatch_check(const kb_image *img, const char *ver)
{
    const sysver *sv = sysver_find(ver);
    /* BSET ZRO SSPTM; LDX ,X 2; BSET ONE SSPTM; JPL ,X 0 */
    static const uint16_t call[] = {0174000, 0056002, 0174200, 0136000};
    return sv && words_are(img, sv->svc_call, call, 4);
}

kb_cmdkind kb_command_kind(uint16_t w1, uint16_t w2, uint16_t mask)
{
    /* the order of the dispatcher's tests (L07 051652, 051704, 051715, 051721) */
    if (w2 == 0)
    {
        return KB_CMD_UNUSED;
    }
    if ((w2 & mask) == 0)
    {
        return KB_CMD_MON;
    }
    if (w1 == 0)
    {
        return KB_CMD_ROUTINE;
    }
    if (w1 == 0177777u)
    {
        return KB_CMD_FILSYS;
    }
    return KB_CMD_NONE;
}

static kb_xseed *xseed_new(kb_xseeds *x, char kind, unsigned index, uint16_t addr)
{
    kb_xseed *e;
    if (x->n == x->cap)
    {
        size_t nc = x->cap ? x->cap * 2 : 256;
        kb_xseed *ns = realloc(x->s, nc * sizeof(kb_xseed));
        if (!ns)
        {
            return NULL;
        }
        x->s = ns;
        x->cap = nc;
    }
    e = &x->s[x->n++];
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    e->index = index;
    e->addr = addr;
    e->pt = -1;
    return e;
}

/* the address is a word of img itself (not of a lower image) */
static int in_image(const kb_image *img, uint16_t a)
{
    uint16_t w;
    return img && img->words && a >= img->load && kb_image_word(img, a, &w);
}

/* Measured live by the carving session 2026-12-13 on K05, L07 and M06 (15 of 15, and a check
 * with a wrong page table stayed silent): PCR 045606 (level 1, page table 11) at the dispatcher
 * call (K05 045610, L07 051717, M06 057556), the service command call (122426, 044500, 044702)
 * and in the routines (DATCL, LIST-TIME-QUEUE, LIST-SERVICE-COMMANDS, ...), the code there equal
 * to the carved image; word 1 = 177777: PCR 021606 (level 1, page table 4) in 006-S3FS (K05
 * LIST-DIRECTORIES-ENTERED stopped at 131322 holding 174020, the word of the 006 image). */
static const char src_cmd[] =
    "3COMT word 1 = 0, called by JPL I ,B -177 in the dispatcher of 003: level 1, page table 11 "
    "(PCR 045606 measured live on K05, L07 and M06 at the call and in the routines)";
static const char src_svc[] =
    "service command, called by JPL ,X 0 in the segment that holds the table: level 1, page "
    "table 11 (PCR 045606 measured live on K05, L07 and M06)";
static const char src_fs[] =
    "3COMT word 1 = 177777: word 2 is the routine, in 006-S3FS: level 1, page table 4 (PCR "
    "021606 measured live on K05, L07 and M06)";
static const char src_rt[] = "RT word 16 bits 14-11 (proven against LIST-RT-DESCRIPTION on "
                             "running systems by the carving session)";

static void rt_seeds(const kb_inputs *in, const sysver *sv, const cJSON *segnames,
                     kb_segload_fn load, void *ctx, kb_xseeds *out)
{
    uint16_t first = 0, end = 0;
    long n = kb_rt_bounds(&in->dpit, sv->rt_fptr, sv->rt_eptr, &first, &end), i;
    for (i = 0; n > 0 && i < n; i++)
    {
        uint16_t ra = (uint16_t)(first + (unsigned)i * RT_WORDS), st, s1, ip;
        unsigned pt, apt, ring;
        kb_xseed *e;
        const kb_image *view = NULL, *img = NULL;
        if (!kb_image_word(&in->dpit, (uint32_t)ra + RT_W_START, &st) ||
            !kb_image_word(&in->dpit, (uint32_t)ra + RT_W_SEG1, &s1) ||
            !kb_image_word(&in->dpit, (uint32_t)ra + RT_W_INIPR, &ip))
        {
            continue;
        }
        e = xseed_new(out, 'R', (unsigned)i, st);
        if (!e)
        {
            return;
        }
        kb_rt_inipr(ip, &pt, &apt, &ring);
        (void)apt;
        (void)ring;
        if (st == 0)
        {
            e->why = "start word is 0";
            continue;
        }
        switch (pt)
        {
        case 010:
        case 012:
        case 4:
            view = kb_pt_image(in, (int)pt);
            img = view ? kb_view_image(view, st) : NULL;
            if (!img)
            {
                e->why = "the start is not in any image of its page table";
            }
            break;
        case 011:
            if (s1 == 0)
            {
                e->why = "page table 11 and segment 1 is 0";
                break;
            }
            view = load ? load(ctx, s1) : NULL;
            if (!view)
            {
                e->why = "page table 11: segment 1 has no carved image";
                break;
            }
            if (!kb_segment_disk_name(segnames, view->name))
            {
                e->why = "page table 11: the carve of segment 1 does not agree with the pack "
                         "(load address or length)";
                view = NULL;
                break;
            }
            img = in_image(view, st) ? view : NULL;
            if (!img)
            {
                e->why = "page table 11: the start is not in segment 1";
            }
            break;
        default:
            e->why = "page table in word 16 is not 4, 10, 11 or 12: no image known for it";
            break;
        }
        if (img)
        {
            e->img = img;
            e->view = view;
            e->pt = (int)pt;
            e->pt_source = src_rt;
            (void)snprintf(e->what, sizeof(e->what), "RT program %lo (record %06o) start", i,
                           (unsigned)ra);
        }
    }
}

/* index of every entry of a 4-word name table, as command_table walks it */
static cJSON *command_table(const kb_inputs *in, const kb_image *img, uint16_t at, int is_comt,
                            int comab_end,
                            const biglinks *bl, size_t *count, size_t *linked, cJSON *src,
                            const char *key);

static void table_seeds(const kb_inputs *in, const kb_image *img, uint16_t at, char kind,
                        uint16_t mask, int checked, kb_xseeds *out)
{
    biglinks none;
    size_t cnt = 0, lk = 0;
    cJSON *tmp = cJSON_CreateObject();
    cJSON *arr, *o;
    unsigned i = 0;
    memset(&none, 0, sizeof(none));
    arr = command_table(in, img, at, 0, kind == 'C', &none, &cnt, &lk, tmp, "x");
    cJSON_ArrayForEach(o, arr)
    {
        const cJSON *wa = cJSON_GetObjectItemCaseSensitive(o, "words");
        uint16_t w1 = oct16(cJSON_GetArrayItem(wa, 1)->valuestring);
        uint16_t w2 = oct16(cJSON_GetArrayItem(wa, 2)->valuestring);
        kb_xseed *e = xseed_new(out, kind, i, w2);
        const cJSON *nm = cJSON_GetObjectItemCaseSensitive(o, "name");
        int filsys = 0;
        if (!e)
        {
            break;
        }
        if (!checked)
        {
            e->why = kind == 'C' ? "the dispatcher words in 003 are not as expected"
                                 : "the service command call words are not as expected";
        }
        else if (kind == 'C')
        {
            switch (kb_command_kind(w1, w2, mask))
            {
            case KB_CMD_UNUSED:
                e->why = "word 2 is 0: COMMAND NOT IMPLEMENTED";
                break;
            case KB_CMD_MON:
                e->why = "word 2 is a MON number, run by EXR in the dispatcher: not a routine";
                break;
            case KB_CMD_FILSYS:
                filsys = 1; /* word 2 is the routine, in 006-S3FS (page table 4) */
                break;
            case KB_CMD_NONE:
                e->why = "word 1 is neither 0 nor 177777 and word 2 is not a MON number: the "
                         "dispatcher runs nothing";
                break;
            case KB_CMD_ROUTINE:
            default:
                break;
            }
        }
        else if (w2 == 0)
        {
            e->why = "word 2 is 0";
        }
        if (!e->why && filsys)
        {
            const kb_image *v4 = kb_pt_image(in, 4);
            const kb_image *i4 = v4 ? kb_view_image(v4, w2) : NULL;
            if (i4 && i4 == v4)
            {
                e->img = i4;
                e->view = v4;
                e->pt = 4;
                e->level = 1;
                e->pt_source = src_fs;
                (void)snprintf(e->what, sizeof(e->what), "command %s",
                               cJSON_IsString(nm) ? nm->valuestring : "(no name)");
            }
            else
            {
                e->why = "word 1 is 177777: word 2 is not a word of 006-S3FS";
            }
        }
        else if (!e->why)
        {
            if (in_image(img, w2))
            {
                e->img = img;
                e->view = img;
                e->pt = 011;
                e->level = 1;
                e->pt_source = kind == 'C' ? src_cmd : src_svc;
                (void)snprintf(e->what, sizeof(e->what), "%s %s", kind == 'C' ? "command" :
                                                                  "service command",
                               cJSON_IsString(nm) ? nm->valuestring : "(no name)");
            }
            else
            {
                e->why = "not a word of the segment the calling code is in: which "
                         "segment that page table holds there is not proven";
            }
        }
        i++;
    }
    cJSON_Delete(arr);
    cJSON_Delete(tmp);
}

void kb_system_seeds(const kb_inputs *in, const kb_sysimages *si, const cJSON *segnames,
                     kb_segload_fn load, void *ctx, kb_xseeds *out)
{
    const sysver *sv = sysver_find(in->v->ver);
    const kb_image *fimg;
    uint16_t mask = 0;
    int cmd_ok;
    if (!sv)
    {
        return;
    }
    fimg = sv->fld_in_003 ? &si->s003 : &si->s071;
    rt_seeds(in, sv, segnames, load, ctx, out);
    cmd_ok = kb_cmd_dispatch_check(&si->s003, in->v->ver, &mask);
    table_seeds(in, &si->s003, sv->comt, 'C', mask, cmd_ok, out);
    table_seeds(in, fimg, sv->svc, 'S', 0, kb_svc_dispatch_check(fimg, in->v->ver), out);
}

void kb_xseeds_free(kb_xseeds *x)
{
    free(x->s);
    memset(x, 0, sizeof(*x));
}

const kb_xseed *kb_xseeds_find(const kb_xseeds *x, char kind, unsigned index)
{
    size_t i;
    for (i = 0; x && i < x->n; i++)
    {
        if (x->s[i].kind == kind && x->s[i].index == index)
        {
            return &x->s[i];
        }
    }
    return NULL;
}

/* page table and level of an entry's routine, as kb_system_seeds decided them (null when the
 * routine is not used: a MON number, word 2 0, ...; *_why_null names the reason) */
static void add_run_fields(cJSON *o, const kb_inputs *in, char kind, unsigned index)
{
    const kb_xseed *e = kb_xseeds_find(in->xseeds, kind, index);
    if (e && e->img && e->pt >= 0)
    {
        char b[16];
        (void)snprintf(b, sizeof(b), "%o", (unsigned)e->pt);
        cJSON_AddStringToObject(o, "page_table_number", b);
        cJSON_AddNumberToObject(o, "level", e->level);
        cJSON_AddStringToObject(o, "page_table_source", e->pt_source ? e->pt_source : "");
        cJSON_AddNullToObject(o, "page_table_why_null");
    }
    else
    {
        cJSON_AddNullToObject(o, "page_table_number");
        cJSON_AddNullToObject(o, "level");
        cJSON_AddNullToObject(o, "page_table_source");
        cJSON_AddStringToObject(o, "page_table_why_null",
                                e && e->why ? e->why : "no routine decided for this entry");
    }
}

/* routine link of one entry: targets in the decided image, or null and why_key = the reason */
static void add_link(cJSON *o, const kb_inputs *in, const biglinks *bl, char kind, unsigned index,
                     const char *key, const char *why_key, size_t *linked, size_t *nwhy)
{
    const kb_xseed *e = kb_xseeds_find(in->xseeds, kind, index);
    if (e && e->img)
    {
        cJSON *t = routine_targets(bl, e->addr, e->img->name, linked);
        cJSON_AddItemToObject(o, key, t);
        if (cJSON_IsNull(t))
        {
            cJSON_AddStringToObject(o, why_key, "entry given to the big file, not found there");
            (*nwhy)++;
        }
        else
        {
            cJSON_AddNullToObject(o, why_key);
        }
        return;
    }
    cJSON_AddNullToObject(o, key);
    cJSON_AddStringToObject(o, why_key, e && e->why ? e->why : "not decided");
    (*nwhy)++;
}

/* counts[reason] += 1 for a string reason */
static void count_reason(cJSON *counts, const cJSON *reason)
{
    cJSON *c;
    if (!cJSON_IsString(reason))
    {
        return;
    }
    c = cJSON_GetObjectItemCaseSensitive(counts, reason->valuestring);
    if (c)
    {
        cJSON_SetNumberValue(c, c->valuedouble + 1);
    }
    else
    {
        cJSON_AddNumberToObject(counts, reason->valuestring, 1);
    }
}

/* ---------- real-time programs ---------- */

long kb_rt_bounds(const kb_image *dpit, uint16_t fptr, uint16_t eptr, uint16_t *first,
                  uint16_t *end)
{
    if (!kb_image_word(dpit, fptr, first) || !kb_image_word(dpit, eptr, end) || *end < *first ||
        (unsigned)(*end - *first) % RT_WORDS != 0)
    {
        return -1;
    }
    return (long)((unsigned)(*end - *first) / RT_WORDS);
}

/* RT description field names whose offsets are taken from SYMBOL-1-LIST (the symbol list is
 * one name space: a value says where a field of that name is, not that it belongs to the RT
 * description; STADR is backed by the start addresses below) */
static const char *const rt_fields[] = {"STATU", "DTIM1", "DTIM2", "DTINT", "STADR", "SEGM1",
                                        "SEGM2", "WLINK", "INIPR", "ACTPR", "BRESL", "RSEGM"};

static cJSON *rt_table(const kb_inputs *in, const sysver *sv, const biglinks *bl, cJSON *cnt,
                       cJSON *src)
{
    cJSON *arr = cJSON_CreateArray(), *flds = cJSON_CreateObject();
    uint16_t first = 0, end = 0;
    long n = kb_rt_bounds(&in->dpit, sv->rt_fptr, sv->rt_eptr, &first, &end), i;
    long stadr = kb_syms_value(&in->syms, "STADR", "SYMBOL-1-LIST");
    long offs[sizeof(rt_fields) / sizeof(rt_fields[0])];
    size_t f, nlinked = 0, nsym = 0, nany = 0, nstart = 0, nwhy = 0;
    cJSON *why = cJSON_CreateObject();

    for (f = 0; f < sizeof(rt_fields) / sizeof(rt_fields[0]); f++)
    {
        offs[f] = kb_syms_value(&in->syms, rt_fields[f], "SYMBOL-1-LIST");
        if (offs[f] >= 0 && offs[f] < (long)RT_WORDS)
        {
            char b[24];
            (void)snprintf(b, sizeof(b), "%o", (unsigned)offs[f]);
            cJSON_AddStringToObject(flds, rt_fields[f], b);
        }
        else
        {
            cJSON_AddNullToObject(flds, rt_fields[f]);
            offs[f] = -1;
        }
    }
    add_oct(src, "rt_first_word", sv->rt_fptr);
    add_oct(src, "rt_end_word", sv->rt_eptr);
    if (n >= 0)
    {
        add_oct(src, "rt_first", first);
        add_oct(src, "rt_end", end);
    }
    cJSON_AddStringToObject(src, "rt_record_words", "26");
    cJSON_AddItemToObject(src, "rt_field_offsets_from_symbol_list", flds);
    if (stadr < 0 || stadr >= (long)RT_WORDS)
    {
        stadr = -1;
    }
    for (i = 0; n > 0 && i < n; i++)
    {
        uint16_t ra = (uint16_t)(first + (unsigned)i * RT_WORDS), w[RT_WORDS];
        cJSON *o = cJSON_CreateObject(), *wa = cJSON_CreateArray(), *fo = cJSON_CreateObject();
        unsigned k;
        int have = 1;
        for (k = 0; k < RT_WORDS; k++)
        {
            if (kb_image_word(&in->dpit, (uint32_t)ra + k, &w[k]))
            {
                cJSON_AddItemToArray(wa, oct_str(w[k]));
            }
            else
            {
                have = 0;
                cJSON_AddItemToArray(wa, cJSON_CreateNull());
            }
        }
        {
            char b[24];
            (void)snprintf(b, sizeof(b), "%lo", (unsigned long)i);
            cJSON_AddStringToObject(o, "record", b);
        }
        add_oct(o, "address", ra);
        cJSON_AddItemToObject(o, "names", names_at(&in->syms, ra, "SYMBOL-2-LIST"));
        cJSON_AddItemToObject(o, "words", wa);
        for (f = 0; f < sizeof(rt_fields) / sizeof(rt_fields[0]); f++)
        {
            if (offs[f] >= 0 && have)
            {
                cJSON_AddItemToObject(fo, rt_fields[f], oct_str(w[offs[f]]));
            }
            else
            {
                cJSON_AddNullToObject(fo, rt_fields[f]);
            }
        }
        cJSON_AddItemToObject(o, "fields", fo);
        if (stadr >= 0 && have)
        {
            cJSON *sn = names_at(&in->syms, w[stadr], NULL);
            add_oct(o, "start", w[stadr]);
            nsym += cJSON_GetArraySize(sn) ? 1u : 0u;
            {
                size_t f0;
                nany += kb_syms_at(&in->syms, w[stadr], &f0) ? 1u : 0u;
            }
            cJSON_AddItemToObject(o, "start_names", sn);
            add_link(o, in, bl, 'R', (unsigned)i, "start_routine", "start_routine_why_null",
                     &nlinked, &nwhy);
            count_reason(why, cJSON_GetObjectItemCaseSensitive(o, "start_routine_why_null"));
            nstart++;
        }
        else
        {
            cJSON_AddNullToObject(o, "start");
            cJSON_AddNullToObject(o, "start_names");
            cJSON_AddNullToObject(o, "start_routine");
            cJSON_AddStringToObject(o, "start_routine_why_null", "record not read");
        }
        if (have)
        {
            unsigned pt, apt, ring;
            char b[24];
            kb_rt_inipr(w[RT_W_INIPR], &pt, &apt, &ring);
            add_oct(o, "priority", w[RT_W_PRIO]);
            add_oct(o, "segment_1", w[RT_W_SEG1]);
            cJSON_AddBoolToObject(o, "background", (w[RT_W_STATUS] & 1u) != 0);
            if ((w[RT_W_STATUS] & 1u) && w[RT_W_SEG2] == 0)
            {
                /* a background program's word 12 is filled at start (BAK01) */
                cJSON_AddStringToObject(o, "segment_2", "set at start");
            }
            else
            {
                add_oct(o, "segment_2", w[RT_W_SEG2]);
            }
            (void)snprintf(b, sizeof(b), "%o", pt);
            cJSON_AddStringToObject(o, "page_table", b);
            (void)snprintf(b, sizeof(b), "%o", apt);
            cJSON_AddStringToObject(o, "alternative_page_table", b);
            (void)snprintf(b, sizeof(b), "%o", ring);
            cJSON_AddStringToObject(o, "ring", b);
        }
        else
        {
            cJSON_AddNullToObject(o, "priority");
            cJSON_AddNullToObject(o, "segment_1");
            cJSON_AddNullToObject(o, "background");
            cJSON_AddNullToObject(o, "segment_2");
            cJSON_AddNullToObject(o, "page_table");
            cJSON_AddNullToObject(o, "alternative_page_table");
            cJSON_AddNullToObject(o, "ring");
        }
        cJSON_AddItemToArray(arr, o);
    }
    cJSON_AddItemToObject(cnt, "rt_start_why_null", why);
    cJSON_AddNumberToObject(cnt, "rt_programs", n >= 0 ? (double)n : 0);
    cJSON_AddNumberToObject(cnt, "rt_start_is_a_kernel_symbol", (double)nsym);
    cJSON_AddNumberToObject(cnt, "rt_start_is_a_symbol_any_list", (double)nany);
    cJSON_AddNumberToObject(cnt, "rt_start_in_routines", (double)nlinked);
    cJSON_AddNumberToObject(cnt, "rt_start_not_in_routines", (double)(nstart - nlinked));
    if (n < 0)
    {
        cJSON_AddStringToObject(src, "rt_error",
                                "the first/end words are missing or the length is not a whole "
                                "number of 26-word records");
    }
    return arr;
}

/* ---------- logical devices ---------- */

int kb_device_blocks(const kb_image *dpit, const kb_image *res, uint16_t devtab, unsigned dev,
                     uint16_t *in, uint16_t *out, uint16_t *count)
{
    uint16_t t;
    unsigned g = dev / DEV_PER_TABLE, e = dev % DEV_PER_TABLE;
    if (g >= DEV_GROUPS || !kb_image_word(dpit, (uint32_t)devtab + g, &t) ||
        !kb_image_word(res, t, count))
    {
        return -1;
    }
    if (*count != DEV_PER_TABLE)
    {
        return 0;
    }
    if (!kb_image_word(res, (uint32_t)t + 1 + 2 * e, in) ||
        !kb_image_word(res, (uint32_t)t + 2 + 2 * e, out))
    {
        return -1;
    }
    return 1;
}

static cJSON *devices(const kb_inputs *in, const sysver *sv, const biglinks *bl, cJSON *cnt,
                      cJSON *src, cJSON **tables_out)
{
    cJSON *arr = cJSON_CreateArray(), *tabs = cJSON_CreateArray();
    unsigned g;
    size_t nuse = 0, nlink = 0, nrefused = 0, nempty = 0;
    add_oct(src, "device_tables", sv->devtab);
    cJSON_AddStringToObject(src, "device_tables_segment", in->dpit.name);
    cJSON_AddStringToObject(src, "device_tables_held_in", in->resident.name);
    for (g = 0; g < DEV_GROUPS; g++)
    {
        uint16_t t, c;
        cJSON *to = cJSON_CreateObject();
        char gb[24];
        (void)snprintf(gb, sizeof(gb), "%o", g);
        cJSON_AddStringToObject(to, "group", gb);
        if (!kb_image_word(&in->dpit, (uint32_t)sv->devtab + g, &t))
        {
            cJSON_AddNullToObject(to, "table");
            cJSON_AddStringToObject(to, "status", "table address not in the image");
            cJSON_AddItemToArray(tabs, to);
            nrefused++;
            continue;
        }
        add_oct(to, "table", t);
        if (t == 0)
        {
            cJSON_AddNullToObject(to, "count");
            cJSON_AddStringToObject(to, "status", "no table (address 0)");
            cJSON_AddItemToArray(tabs, to);
            nempty++;
            continue;
        }
        if (!kb_image_word(&in->resident, t, &c))
        {
            cJSON_AddNullToObject(to, "count");
            cJSON_AddStringToObject(to, "status", "skipped: table not in the resident image");
            cJSON_AddItemToArray(tabs, to);
            nrefused++;
            continue;
        }
        add_oct(to, "count", c);
        if (c != DEV_PER_TABLE)
        {
            cJSON_AddStringToObject(to, "status", "skipped: count is not 100");
            cJSON_AddItemToArray(tabs, to);
            nrefused++;
            continue;
        }
        cJSON_AddStringToObject(to, "status", "read");
        cJSON_AddItemToArray(tabs, to);
        {
            unsigned e;
            for (e = 0; e < DEV_PER_TABLE; e++)
            {
                uint16_t ib, ob, cc;
                unsigned dev = g * DEV_PER_TABLE + e;
                cJSON *o;
                if (kb_device_blocks(&in->dpit, &in->resident, sv->devtab, dev, &ib, &ob, &cc) !=
                        1 ||
                    (ib == 0 && ob == 0))
                {
                    continue;
                }
                o = cJSON_CreateObject();
                {
                    char db[24];
                    (void)snprintf(db, sizeof(db), "%o", dev);
                    cJSON_AddStringToObject(o, "device", db);
                }
                if (ib)
                {
                    add_oct(o, "input_block", ib);
                    cJSON_AddItemToObject(o, "input_block_names", names_at(&in->syms, ib, NULL));
                    cJSON_AddItemToObject(o, "input_interrupts", block_interrupts(bl, ib, &nlink));
                }
                else
                {
                    cJSON_AddNullToObject(o, "input_block");
                    cJSON_AddNullToObject(o, "input_block_names");
                    cJSON_AddNullToObject(o, "input_interrupts");
                }
                if (ob)
                {
                    add_oct(o, "output_block", ob);
                    cJSON_AddItemToObject(o, "output_block_names", names_at(&in->syms, ob, NULL));
                    cJSON_AddItemToObject(o, "output_interrupts",
                                          block_interrupts(bl, ob, &nlink));
                }
                else
                {
                    cJSON_AddNullToObject(o, "output_block");
                    cJSON_AddNullToObject(o, "output_block_names");
                    cJSON_AddNullToObject(o, "output_interrupts");
                }
                cJSON_AddItemToArray(arr, o);
                nuse++;
            }
        }
    }
    cJSON_AddNumberToObject(cnt, "devices", (double)nuse);
    cJSON_AddNumberToObject(cnt, "device_blocks_with_interrupts", (double)nlink);
    cJSON_AddNumberToObject(cnt, "device_tables_skipped", (double)nrefused);
    cJSON_AddNumberToObject(cnt, "device_groups_without_table", (double)nempty);
    *tables_out = tabs;
    return arr;
}

/* ---------- name tables ---------- */

/* Commands (3COMT) and service commands: 4-word entries until the name word does not point
 * at a text ending in ', or the entry reaches the lowest name text seen.
 * comab_end (3COMT): the first record whose word 0 is 177777 ends the table. That is the rule of
 * the walk in COMAB / ABLOO, which SINCO (the command line) and RECOVER call; no other walk of
 * 3COMT is known (the only word 052077 in L07 003 is name text, at 034731):
 * LDA ,X 0; SAT -1; SKP IF DA UEQ ST; JMP to the return (A := B-200 ...; JMP I ,B -36) -
 * K05 076040-076044 (return 076077), L07 035365-035371 (035424), M06 035414-035420 (035453),
 * the same words in all three (read in the carved
 * 003 images 2026-12-13; NDInsight L-VSX-500 re/command-processor/ITEM2-NAME-COMPARE-COMAB.md
 * section 4). The records after it (L07 054103 on) are never reached by that walk.
 * Service commands (not comab_end): a name word 177777 followed by another entry is an entry
 * without a name; one followed by no entry ends the table. The walk of that table is not read. */
static cJSON *command_table(const kb_inputs *in, const kb_image *img, uint16_t at, int is_comt,
                            int comab_end,
                            const biglinks *bl, size_t *count, size_t *linked, cJSON *src,
                            const char *key)
{
    cJSON *arr = cJSON_CreateArray();
    uint32_t a = at, lowest = 0x10000u;
    size_t i = 0;
    const char *why = "";
    size_t nwhy = 0;
    char name[160];
    *count = 0;
    for (;;)
    {
        uint16_t w[4];
        cJSON *o, *wa;
        int k, unnamed;
        if (a >= lowest)
        {
            why = "reached the first name text";
            break;
        }
        if (comab_end && kb_image_word(img, a, &w[0]) && w[0] == 0177777u)
        {
            why = "177777: COMAB stops at the first record whose word 0 is 177777";
            break;
        }
        if (kb_image_word(img, a, &w[0]) && w[0] == 0177777u)
        {
            uint16_t nw[4];
            char nn[8];
            if (a + 4 >= lowest || !kb_name_entry(img, (uint16_t)(a + 4), nw, nn, sizeof(nn)) ||
                !kb_image_word(img, a + 1, &w[1]) || !kb_image_word(img, a + 2, &w[2]) ||
                !kb_image_word(img, a + 3, &w[3]))
            {
                why = "177777 with no entry after it";
                break;
            }
            unnamed = 1;
        }
        else if (!kb_name_entry(img, (uint16_t)a, w, name, sizeof(name)))
        {
            why = "name word does not point at a text ending in '";
            break;
        }
        else
        {
            unnamed = 0;
        }
        if (!unnamed && w[0] < lowest)
        {
            lowest = w[0];
        }
        o = cJSON_CreateObject();
        {
            char b[24];
            (void)snprintf(b, sizeof(b), "%o", (unsigned)i);
            cJSON_AddStringToObject(o, "index", b);
        }
        add_oct(o, "address", (unsigned)a);
        if (unnamed)
        {
            cJSON_AddNullToObject(o, "name");
            cJSON_AddNullToObject(o, "name_address");
        }
        else
        {
            cJSON_AddStringToObject(o, "name", name);
            add_oct(o, "name_address", w[0]);
        }
        wa = cJSON_CreateArray();
        for (k = 0; k < 4; k++)
        {
            cJSON_AddItemToArray(wa, oct_str(w[k]));
        }
        cJSON_AddItemToObject(o, "words", wa);
        if (is_comt)
        {
            add_oct(o, "routine", w[2]);
            cJSON_AddItemToObject(o, "routine_names", names_at(&in->syms, w[2], NULL));
            add_link(o, in, bl, 'C', (unsigned)i, "routine_targets", "routine_why_null", linked,
                     &nwhy);
            add_run_fields(o, in, 'C', (unsigned)i);
            if (w[2] != 0 && (w[2] & 0177400u) == 0)
            {
                /* the dispatcher's mask (kb_cmd_dispatch_check) is 177400 in all three */
                add_oct(o, "mon", w[2]);
            }
            else
            {
                cJSON_AddNullToObject(o, "mon");
            }
            cJSON_AddNullToObject(o, "parameter_list");
            cJSON_AddNullToObject(o, "class");
        }
        else
        {
            add_oct(o, "routine", w[2]);
            cJSON_AddItemToObject(o, "routine_names", names_at(&in->syms, w[2], NULL));
            add_link(o, in, bl, 'S', (unsigned)i, "routine_targets", "routine_why_null", linked,
                     &nwhy);
            add_run_fields(o, in, 'S', (unsigned)i);
        }
        cJSON_AddItemToArray(arr, o);
        a += 4;
        i++;
    }
    *count = i;
    (void)nwhy;
    {
        char k2[48];
        (void)snprintf(k2, sizeof(k2), "%s_end", key);
        add_oct(src, k2, (unsigned)a);
        (void)snprintf(k2, sizeof(k2), "%s_end_reason", key);
        cJSON_AddStringToObject(src, k2, why);
    }
    return arr;
}

int kb_error_text(const kb_image *errp, uint16_t tab, unsigned index, char *buf, size_t bufsz)
{
    uint16_t p;
    if ((uint32_t)tab + index > 0xFFFFu || !kb_image_word(errp, (uint32_t)tab + index, &p))
    {
        if (bufsz)
        {
            buf[0] = '\0';
        }
        return 0;
    }
    return kb_text_at(errp, p, buf, bufsz, 200);
}

static cJSON *error_texts(const kb_image *errp, const sysver *sv, cJSON *cnt, cJSON *src)
{
    cJSON *arr = cJSON_CreateArray();
    uint32_t lowest = 0x10000u;
    unsigned i;
    const char *why = "";
    char txt[320];
    add_oct(src, "error_table", sv->errtab);
    cJSON_AddStringToObject(src, "error_table_segment", errp->name);
    for (i = 0;; i++)
    {
        uint16_t p;
        cJSON *o;
        if ((uint32_t)sv->errtab + i >= lowest)
        {
            why = "reached the first text";
            break;
        }
        if (!kb_image_word(errp, (uint32_t)sv->errtab + i, &p))
        {
            why = "pointer not in the image";
            break;
        }
        if (p == 0)
        {
            why = "pointer word 0";
            break;
        }
        if (!kb_error_text(errp, sv->errtab, i, txt, sizeof(txt)))
        {
            why = "pointer does not point at a text ending in '";
            break;
        }
        if (p < lowest)
        {
            lowest = p;
        }
        o = cJSON_CreateObject();
        {
            char b[24];
            (void)snprintf(b, sizeof(b), "%o", i);
            cJSON_AddStringToObject(o, "index", b);
        }
        add_oct(o, "text_address", p);
        cJSON_AddStringToObject(o, "text", txt);
        /* index 21-377 is the error code: 230 texts per version equal the code list of
         * ND-860228-2 (carving session 2026-12-13); other indexes are not proven */
        if (i >= 021 && i <= 0377)
        {
            char cb[24];
            (void)snprintf(cb, sizeof(cb), "%o", i);
            cJSON_AddStringToObject(o, "code", cb);
        }
        else
        {
            cJSON_AddNullToObject(o, "code");
        }
        cJSON_AddItemToArray(arr, o);
    }
    add_oct(src, "error_table_end", (unsigned)(sv->errtab + i));
    cJSON_AddStringToObject(src, "error_table_end_reason", why);
    cJSON_AddNumberToObject(cnt, "error_texts", (double)i);
    return arr;
}

static cJSON *field_names(const kb_image *img, uint16_t at, cJSON *cnt, cJSON *src)
{
    cJSON *arr = cJSON_CreateArray();
    uint32_t a = at;
    size_t n = 0;
    const char *why = "177777";
    char name[96];
    add_oct(src, "field_names", at);
    cJSON_AddStringToObject(src, "field_names_segment", img->name);
    for (;;)
    {
        uint16_t w[4];
        cJSON *o;
        if (!kb_image_word(img, a, &w[0]))
        {
            why = "word not in the image";
            break;
        }
        if (w[0] == 0177777u)
        {
            break;
        }
        if (!kb_name_entry(img, (uint16_t)a, w, name, sizeof(name)))
        {
            why = "name word does not point at a text ending in '";
            break;
        }
        o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "name", name);
        add_oct(o, "name_address", w[0]);
        add_soct(o, "offset", w[1]);
        add_oct(o, "type", w[2]);
        add_oct(o, "class", w[3]);
        cJSON_AddItemToArray(arr, o);
        a += 4;
        n++;
    }
    add_oct(src, "field_names_end", (unsigned)a);
    cJSON_AddStringToObject(src, "field_names_end_reason", why);
    cJSON_AddNumberToObject(cnt, "field_names", (double)n);
    return arr;
}

static cJSON *kernel_vars(const kb_inputs *in, const kb_image *img, uint16_t at, cJSON *cnt,
                          cJSON *src)
{
    cJSON *arr = cJSON_CreateArray();
    uint32_t a = at;
    size_t n = 0, nsame = 0;
    const char *why = "177777";
    char name[96];
    add_oct(src, "kernel_variables", at);
    cJSON_AddStringToObject(src, "kernel_variables_segment", img->name);
    for (;;)
    {
        uint16_t w[4];
        cJSON *o, *wa, *nm;
        int k;
        size_t first, ns, q;
        if (!kb_image_word(img, a, &w[0]))
        {
            why = "word not in the image";
            break;
        }
        if (w[0] == 0177777u)
        {
            break;
        }
        if (!kb_name_entry(img, (uint16_t)a, w, name, sizeof(name)))
        {
            why = "name word does not point at a text ending in '";
            break;
        }
        o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "name", name);
        add_oct(o, "name_address", w[0]);
        add_oct(o, "address", w[1]);
        nm = names_at(&in->syms, w[1], NULL);
        cJSON_AddItemToObject(o, "address_names", nm);
        wa = cJSON_CreateArray();
        for (k = 0; k < 4; k++)
        {
            cJSON_AddItemToArray(wa, oct_str(w[k]));
        }
        cJSON_AddItemToObject(o, "words", wa);
        /* does a symbol at the address carry the first 5 characters of the name? */
        ns = kb_syms_at(&in->syms, w[1], &first);
        for (q = 0; q < ns; q++)
        {
            if (strncmp(in->syms.s[first + q].name, name, 5) == 0)
            {
                nsame++;
                break;
            }
        }
        cJSON_AddItemToArray(arr, o);
        a += 4;
        n++;
    }
    add_oct(src, "kernel_variables_end", (unsigned)a);
    cJSON_AddStringToObject(src, "kernel_variables_end_reason", why);
    cJSON_AddNumberToObject(cnt, "kernel_variables", (double)n);
    cJSON_AddNumberToObject(cnt, "kernel_variables_symbol_same_name", (double)nsame);
    return arr;
}

/* ---------- segment names ---------- */

int kb_disksegs_load(kb_disksegs *d, const char *path)
{
    FILE *f = fopen(path, "r");
    char line[512];
    int table = 0;
    size_t cap = 0;

    memset(d, 0, sizeof(*d));
    if (!f)
    {
        fprintf(stderr, "sintran-browser: cannot read %s\n", path);
        return -1;
    }
    while (fgets(line, sizeof(line), f))
    {
        unsigned num, pages, sf, madr;
        char name[16], base[16], dp[16], flags[16];
        int nf;
        if (strncmp(line, "# image:", 8) == 0)
        {
            (void)sscanf(line + 8, " %63s", d->image);
            continue;
        }
        if (strncmp(line, "# read:", 7) == 0)
        {
            (void)sscanf(line + 7, " %31s", d->read);
            continue;
        }
        if (strncmp(line, "# sha1:", 7) == 0)
        {
            (void)sscanf(line + 7, " %47s", d->sha1);
            continue;
        }
        if (strncmp(line, " seg  name", 10) == 0)
        {
            table = 1;
            continue;
        }
        if (!table)
        {
            continue;
        }
        flags[0] = '\0';
        nf = sscanf(line, " %o %15s %15s %u %u %u %15s %15s", &num, name, base, &pages, &sf,
                    &madr, dp, flags);
        if (nf < 7)
        {
            continue; /* the closing text lines */
        }
        if (strcmp(flags, "SEGLI") == 0)
        {
            flags[0] = '\0'; /* no flag: the -v record words follow the disk page */
        }
        if (kb_disksegs_find(d, num))
        {
            continue; /* printed twice: keep the first */
        }
        if (d->n == cap)
        {
            size_t nc = cap ? cap * 2 : 128;
            kb_diskseg *ns = realloc(d->s, nc * sizeof(kb_diskseg));
            if (!ns)
            {
                fclose(f);
                return -1;
            }
            d->s = ns;
            cap = nc;
        }
        {
            kb_diskseg *s = &d->s[d->n++];
            memset(s, 0, sizeof(*s));
            s->num = num;
            if (strcmp(name, "-") != 0)
            {
                (void)snprintf(s->name, sizeof(s->name), "%s", name);
            }
            s->base = (uint16_t)strtoul(base, NULL, 8);
            s->pages = pages;
            s->madr = madr;
            (void)snprintf(s->disk_page, sizeof(s->disk_page), "%s", dp);
            (void)snprintf(s->flags, sizeof(s->flags), "%s", nf >= 8 ? flags : "");
            {
                /* ndtool -v: "SGSTA 162000" (norskdata-ndfs ndfs-c/src/sintran_segments.c reads
                 * it at byte 12 of the record, word 6) */
                const char *g = strstr(line, " SGSTA ");
                unsigned v;
                if (g && sscanf(g + 7, "%o", &v) == 1 && v <= 0177777u)
                {
                    s->has_sgsta = 1;
                    s->sgsta = (uint16_t)v;
                }
            }
        }
    }
    fclose(f);
    if (!d->n)
    {
        fprintf(stderr, "sintran-browser: %s: no segment lines\n", path);
        return -1;
    }
    return 0;
}

void kb_disksegs_free(kb_disksegs *d)
{
    free(d->s);
    memset(d, 0, sizeof(*d));
}

const kb_diskseg *kb_disksegs_find(const kb_disksegs *d, unsigned num)
{
    size_t i;
    for (i = 0; i < d->n; i++)
    {
        if (d->s[i].num == num)
        {
            return &d->s[i];
        }
    }
    return NULL;
}

/* "076-S3XMK" -> 076 and "S3XMK"; 0 if there is no 3-digit octal prefix */
static int carved_number(const char *file, unsigned *num, const char **rest)
{
    if (strlen(file) < 4 || file[3] != '-' || file[0] < '0' || file[0] > '7' || file[1] < '0' ||
        file[1] > '7' || file[2] < '0' || file[2] > '7')
    {
        return 0;
    }
    *num = (unsigned)((file[0] - '0') * 64 + (file[1] - '0') * 8 + (file[2] - '0'));
    *rest = file + 4;
    return 1;
}

/* Word 6 (SGSTA) of a segment's 8-word segment table record, raw and decoded.
 * Proven, all from NDInsight (read only):
 *  - SGSTA = 6 in SYMBOL-1-LIST of K05, L07 and M06; ndtool reads byte 12 of the record.
 *  - SINTRAN copies it as the page's protect word into the core map (IP-P2-SEGADM.NPL 041144
 *    "GET PROTECT ENTRY FROM SEGMENT ENTRY", RP-P2-MONCALLS.NPL 102015
 *    "TOSEG.SGSTATUS=:CMMELEMENT.PROTECT") and masks the low 9 bits as status bits
 *    (IP-P2-SEGADM.NPL 036620 "A/\777 ... MASK STATUS-BITS").
 *  - Bit names from SYMBOL-1-LIST (same values in K05, L07, M06): 5WPM 17, 5RPM 16, 5FPM 15,
 *    5WIP 14, 5PGU 13 (octal bit numbers): the page table entry bits of the ND-100 Reference
 *    Manual ND-06.014.2A (bits 15-13 write/read/fetch permitted, 12 written in page, 11 page used).
 *  - Bits 10-9 = protection ring: RP-P2-SEGADM.NPL 067027 "IF A/\3000><0 GO ERRRIL % ILLEGAL
 *    RING" and 071146 "IF A SHZ -11/\3><0 ... % RING ><0 ?", on SGSTA; the same bits are the ring
 *    in the manual's page table entry.
 *  - Status bits: 5NCLS(EG) 0 ("THIS SEGMENT SHOULD NOT BE CLEARED OUT NOW", IP-P2-SEGADM.NPL
 *    035264), 5FIX 1 ("SET SEGMENT FIXED", RP-P2-MONCALLS.NPL 077213), 5SPTF(IXED) 3 ("IF
 *    SEGMENT IS FIXED IN PIT", IP-P2-SEGADM.NPL 035714). The NPL source is version L (not L07
 *    exactly, NPL-SOURCE/README.md); the bit values are read from each version's list. */
static void add_sgsta(cJSON *o, const kb_diskseg *ds)
{
    cJSON *f;
    unsigned w, other;
    if (!ds || !ds->has_sgsta)
    {
        cJSON_AddNullToObject(o, "disk_sgsta");
        cJSON_AddNullToObject(o, "disk_sgsta_fields");
        cJSON_AddStringToObject(o, "disk_sgsta_why_null",
                                ds ? "the saved listing has no record words (not ndtool -v)"
                                   : "segment number not on the pack");
        return;
    }
    w = ds->sgsta;
    add_oct(o, "disk_sgsta", w);
    f = cJSON_AddObjectToObject(o, "disk_sgsta_fields");
    cJSON_AddBoolToObject(f, "write_permit", (w >> 15) & 1u);
    cJSON_AddBoolToObject(f, "read_permit", (w >> 14) & 1u);
    cJSON_AddBoolToObject(f, "fetch_permit", (w >> 13) & 1u);
    cJSON_AddBoolToObject(f, "written_in_page", (w >> 12) & 1u);
    cJSON_AddBoolToObject(f, "page_used", (w >> 11) & 1u);
    cJSON_AddNumberToObject(f, "ring", (double)((w >> 9) & 3u));
    add_oct(f, "status_bits", w & 0777u);
    cJSON_AddBoolToObject(f, "not_cleared_out_5NCLSEG", w & 1u);
    cJSON_AddBoolToObject(f, "fixed_5FIX", (w >> 1) & 1u);
    cJSON_AddBoolToObject(f, "fixed_in_page_table_5SPTFIXED", (w >> 3) & 1u);
    other = w & 0777u & ~013u;
    if (other)
    {
        add_oct(f, "status_bits_unnamed", other);
        cJSON_AddStringToObject(f, "status_bits_unnamed_why",
                                "no symbol for these bits is found used on SGSTA in the NPL "
                                "source; meaning not proven");
    }
    else
    {
        cJSON_AddNullToObject(f, "status_bits_unnamed");
    }
}

cJSON *kb_segment_names(const kb_seginfo *segs, size_t nsegs, const kb_disksegs *d)
{
    cJSON *arr = cJSON_CreateArray();
    size_t i;
    unsigned num;
    unsigned char seen[512];
    memset(seen, 0, sizeof(seen));
    for (i = 0; i < nsegs; i++)
    {
        const kb_seginfo *sg = &segs[i];
        const char *rest;
        const kb_diskseg *ds;
        cJSON *o;
        char b[24];
        int agree;
        if (!carved_number(sg->name, &num, &rest))
        {
            continue;
        }
        seen[num & 511u] = 1;
        ds = kb_disksegs_find(d, num);
        o = cJSON_CreateObject();
        (void)snprintf(b, sizeof(b), "%03o", num);
        cJSON_AddStringToObject(o, "number", b);
        cJSON_AddStringToObject(o, "carved_file", sg->name);
        cJSON_AddStringToObject(o, "carved_name", rest);
        if (sg->has_load)
        {
            add_oct(o, "carved_load", sg->load);
            cJSON_AddNumberToObject(o, "carved_pages", (double)(sg->words / 1024u));
        }
        else
        {
            cJSON_AddNullToObject(o, "carved_load");
            cJSON_AddNullToObject(o, "carved_pages");
        }
        agree = ds && sg->has_load && sg->load == ds->base && sg->words == ds->pages * 1024u;
        if (ds)
        {
            if (agree && ds->name[0])
            {
                cJSON_AddStringToObject(o, "disk_name", ds->name);
            }
            else
            {
                cJSON_AddNullToObject(o, "disk_name");
            }
            cJSON_AddStringToObject(o, "disk_name_as_printed", ds->name[0] ? ds->name : "-");
            add_oct(o, "disk_base", ds->base);
            cJSON_AddNumberToObject(o, "disk_pages", (double)ds->pages);
            cJSON_AddNumberToObject(o, "disk_madr", (double)ds->madr);
            cJSON_AddStringToObject(o, "disk_page", ds->disk_page);
            cJSON_AddStringToObject(o, "disk_flags", ds->flags);
            add_sgsta(o, ds);
        }
        else
        {
            cJSON_AddNullToObject(o, "disk_name");
            cJSON_AddNullToObject(o, "disk_name_as_printed");
            cJSON_AddNullToObject(o, "disk_base");
            cJSON_AddNullToObject(o, "disk_pages");
            cJSON_AddNullToObject(o, "disk_madr");
            cJSON_AddNullToObject(o, "disk_page");
            cJSON_AddNullToObject(o, "disk_flags");
            add_sgsta(o, NULL);
        }
        cJSON_AddBoolToObject(o, "agree", agree);
        if (!ds)
        {
            cJSON_AddStringToObject(o, "note", "segment number not on the pack");
        }
        else if (!agree)
        {
            cJSON_AddStringToObject(o, "note",
                                    "start address or length differ: the carved file is from "
                                    "another state of the pack; names not joined");
        }
        else if (!ds->name[0])
        {
            cJSON_AddStringToObject(o, "note", "the pack has no name for this segment");
        }
        else if (strcmp(ds->name, rest) != 0)
        {
            cJSON_AddStringToObject(o, "note", "the carved file name differs from the pack's name");
        }
        else
        {
            cJSON_AddNullToObject(o, "note");
        }
        cJSON_AddItemToArray(arr, o);
    }
    for (i = 0; i < d->n; i++)
    {
        const kb_diskseg *ds = &d->s[i];
        cJSON *o;
        char b[24];
        if (seen[ds->num & 511u])
        {
            continue;
        }
        o = cJSON_CreateObject();
        (void)snprintf(b, sizeof(b), "%03o", ds->num);
        cJSON_AddStringToObject(o, "number", b);
        cJSON_AddNullToObject(o, "carved_file");
        cJSON_AddNullToObject(o, "carved_name");
        cJSON_AddNullToObject(o, "carved_load");
        cJSON_AddNullToObject(o, "carved_pages");
        if (ds->name[0])
        {
            cJSON_AddStringToObject(o, "disk_name", ds->name);
        }
        else
        {
            cJSON_AddNullToObject(o, "disk_name");
        }
        cJSON_AddStringToObject(o, "disk_name_as_printed", ds->name[0] ? ds->name : "-");
        add_oct(o, "disk_base", ds->base);
        cJSON_AddNumberToObject(o, "disk_pages", (double)ds->pages);
        cJSON_AddNumberToObject(o, "disk_madr", (double)ds->madr);
        cJSON_AddStringToObject(o, "disk_page", ds->disk_page);
        cJSON_AddStringToObject(o, "disk_flags", ds->flags);
        add_sgsta(o, ds);
        cJSON_AddBoolToObject(o, "agree", 0);
        cJSON_AddStringToObject(o, "note", "not carved");
        cJSON_AddItemToArray(arr, o);
    }
    return arr;
}

const char *kb_segment_disk_name(const cJSON *segnames, const char *carved)
{
    const cJSON *o;
    cJSON_ArrayForEach(o, segnames)
    {
        const cJSON *cf = cJSON_GetObjectItemCaseSensitive(o, "carved_file");
        const cJSON *dn = cJSON_GetObjectItemCaseSensitive(o, "disk_name");
        if (cJSON_IsString(cf) && strcmp(cf->valuestring, carved) == 0)
        {
            return cJSON_IsString(dn) ? dn->valuestring : NULL;
        }
    }
    return NULL;
}

void kb_segment_names_apply(cJSON *bigdoc, const cJSON *segnames)
{
    cJSON *rs = cJSON_GetObjectItemCaseSensitive(bigdoc, "routines"), *r;
    cJSON_ArrayForEach(r, rs)
    {
        const cJSON *sg = cJSON_GetObjectItemCaseSensitive(r, "segment");
        const char *dn = cJSON_IsString(sg) ? kb_segment_disk_name(segnames, sg->valuestring)
                                            : NULL;
        if (dn)
        {
            cJSON_AddStringToObject(r, "segment_disk_name", dn);
        }
        else
        {
            cJSON_AddNullToObject(r, "segment_disk_name");
        }
    }
    cJSON_AddItemToObject(bigdoc, "segments", cJSON_Duplicate(segnames, 1));
}

/* ---------- the whole file ---------- */

cJSON *kb_system_build(const kb_inputs *in, const kb_sysimages *si, const cJSON *bigdoc,
                       const cJSON *segnames, const kb_disksegs *disk)
{
    const sysver *sv = sysver_find(in->v->ver);
    cJSON *doc = cJSON_CreateObject(), *src, *cnt, *tabs = NULL, *notes;
    const kb_image *fimg;
    biglinks bl;
    size_t ncom = 0, ncoml = 0, nsvc = 0, nsvcl = 0;
    long comt;

    if (!sv)
    {
        cJSON_Delete(doc);
        return NULL;
    }
    biglinks_init(&bl, bigdoc);
    fimg = sv->fld_in_003 ? &si->s003 : &si->s071;
    cJSON_AddStringToObject(doc, "version", in->v->ver);
    cJSON_AddStringToObject(doc, "generator", "nd-lang sintran-browser");
    src = cJSON_AddObjectToObject(doc, "sources");
    cJSON_AddStringToObject(src, "carve",
                            "tools/sintran-segment-carver/versions/<carve>/segments, resident");
    cJSON_AddStringToObject(src, "symbols", "SINTRAN/NPL-SOURCE/SYMBOLS/<version>/<file>.SYMB.TXT");
    cJSON_AddStringToObject(src, "big_file", "sintran-<version>.json of the same run (links)");
    notes = cJSON_AddArrayToObject(doc, "notes");
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("All numbers octal. null = not read from the bytes."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("*_names lists: symbols of SYMBOL-1-LIST and SYMBOL-2-LIST at "
                                  "the address; null when more than 8 share it (a small number "
                                  "such as 0 or 1, not a named address)."));
    cJSON_AddItemToArray(
        notes,
        cJSON_CreateString("RT records: names are SYMBOL-2-LIST symbols at the record address. "
                           "fields[] take their offsets from SYMBOL-1-LIST names (STADR 10, "
                           "SEGM1 11, SEGM2 12, INIPR 16, ...); the symbol list is one name space, "
                           "so an offset there is not proof that the word belongs to the RT "
                           "description. start = the STADR word; counts.rt_start_is_a_symbol_any_list "
                           "says how many of them are a symbol address. Words 2 (priority), 10 "
                           "(start), 11 and 12 (segments 1 and 2) and 16 (page tables, ring) are "
                           "proven against LIST-RT-DESCRIPTION on running systems; a background "
                           "program's word 12 of 0 is set at start. The start routine is decoded "
                           "in the image of the page table in word 16: 4 006-S3FS, 10 "
                           "025-S3IRPIT, 12 026-S3IMPIT, 11 the program's own segment 1 (only "
                           "when its carve agrees with the pack)."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Commands: what the dispatcher in 003 does with a record is "
                                  "read from its code (sources.command_dispatch_*): word 2 below "
                                  "400 is a MON number (mon), word 1 = 0 a routine called from "
                                  "003, 177777 a routine reached through FILSYS (not followed). "
                                  "word 1 as parameter list and word 3 as class stay null; "
                                  "words[] holds all four. routine_why_null says why a link is "
                                  "null."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Error texts: index is the place in the pointer table; for "
                                  "index 21-377 it is the error code (230 texts per version "
                                  "equal the code list of ND-860228-2), elsewhere code is null."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Kernel variables and service commands: not checked by the "
                                  "carving session. Read here as 4-word entries with a name text "
                                  "ending in '; words other than the name and (kernel variables) "
                                  "the address are given raw. A service command's word 2 is "
                                  "called by JPL ,X 0 in the segment that holds the table "
                                  "(sources.service_command_call); the condition before that "
                                  "call is not decoded."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Device blocks: input/output_interrupts are the interrupts[] "
                                  "entries of the big file with that block (level, ident code)."));
    cnt = cJSON_AddObjectToObject(doc, "counts");

    cJSON_AddItemToObject(doc, "rt_programs", rt_table(in, sv, &bl, cnt, src));
    {
        cJSON *dv = devices(in, sv, &bl, cnt, src, &tabs);
        cJSON_AddItemToObject(doc, "device_tables", tabs);
        cJSON_AddItemToObject(doc, "devices", dv);
    }
    comt = kb_syms_value(&in->syms, "3COMT", "SYMBOL-1-LIST");
    add_oct(src, "commands", sv->comt);
    cJSON_AddStringToObject(src, "commands_segment", si->s003.name);
    if (comt != (long)sv->comt)
    {
        cJSON_AddStringToObject(src, "commands_symbol_check",
                                "3COMT in SYMBOL-1-LIST differs from the table address");
    }
    else
    {
        cJSON_AddStringToObject(src, "commands_symbol_check", "3COMT in SYMBOL-1-LIST");
    }
    cJSON_AddItemToObject(doc, "commands", command_table(in, &si->s003, sv->comt, 1, 1, &bl, &ncom,
                                                         &ncoml, src, "commands"));
    cJSON_AddNumberToObject(cnt, "commands", (double)ncom);
    cJSON_AddNumberToObject(cnt, "command_routines_in_routines", (double)ncoml);
    cJSON_AddNumberToObject(cnt, "command_routines_not_in_routines", (double)(ncom - ncoml));
    cJSON_AddItemToObject(doc, "error_texts", error_texts(&si->s014, sv, cnt, src));
    cJSON_AddItemToObject(doc, "field_names", field_names(fimg, sv->fld, cnt, src));
    cJSON_AddItemToObject(doc, "kernel_variables", kernel_vars(in, fimg, sv->kvar, cnt, src));
    add_oct(src, "service_commands", sv->svc);
    cJSON_AddStringToObject(src, "service_commands_segment", fimg->name);
    cJSON_AddItemToObject(doc, "service_commands",
                          command_table(in, fimg, sv->svc, 0, 0, &bl, &nsvc, &nsvcl, src,
                                        "service_commands"));
    cJSON_AddNumberToObject(cnt, "service_commands", (double)nsvc);
    {
        /* null reasons of the command and service command routine links */
        cJSON *wc = cJSON_CreateObject(), *ws = cJSON_CreateObject(), *e;
        uint16_t mask = 0;
        cJSON_ArrayForEach(e, cJSON_GetObjectItemCaseSensitive(doc, "commands"))
        {
            count_reason(wc, cJSON_GetObjectItemCaseSensitive(e, "routine_why_null"));
        }
        cJSON_ArrayForEach(e, cJSON_GetObjectItemCaseSensitive(doc, "service_commands"))
        {
            count_reason(ws, cJSON_GetObjectItemCaseSensitive(e, "routine_why_null"));
        }
        cJSON_AddItemToObject(cnt, "command_routine_why_null", wc);
        cJSON_AddNumberToObject(cnt, "service_command_routines_in_routines", (double)nsvcl);
        cJSON_AddNumberToObject(cnt, "service_command_routines_not_in_routines",
                                (double)(nsvc - nsvcl));
        cJSON_AddItemToObject(cnt, "service_command_routine_why_null", ws);
        if (kb_cmd_dispatch_check(&si->s003, in->v->ver, &mask))
        {
            add_oct(src, "command_dispatch_record_read", sv->cmd_read);
            add_oct(src, "command_dispatch_mon_test", sv->cmd_mon);
            add_oct(src, "command_dispatch_call", sv->cmd_call);
            add_oct(src, "command_dispatch_mon_mask", mask);
        }
        else
        {
            cJSON_AddStringToObject(src, "command_dispatch_call",
                                    "the dispatcher words are not as expected: no links");
        }
        if (kb_svc_dispatch_check(fimg, in->v->ver))
        {
            add_oct(src, "service_command_call", sv->svc_call);
        }
        else
        {
            cJSON_AddStringToObject(src, "service_command_call",
                                    "the call words are not as expected: no links");
        }
    }
    {
        cJSON *so = cJSON_AddObjectToObject(src, "segment_names");
        cJSON_AddStringToObject(so, "from",
                                "ndtool -v --segments, saved in tests/sintran-browser/"
                                "disk-segments-<version>.txt");
        cJSON_AddStringToObject(
            so, "sgsta",
            "disk_sgsta = word 6 of the segment table record as on the pack (SGSTA = 6 in "
            "SYMBOL-1-LIST). SINTRAN copies it into the core map as the protect word of the "
            "segment's pages. Fields: bits 15-11 5WPM 5RPM 5FPM 5WIP 5PGU (SYMBOL-1-LIST), the "
            "page table bits of the ND-100 Reference Manual; bits 10-9 ring (RP-P2-SEGADM.NPL "
            "067027, 071146); bits 8-0 status (IP-P2-SEGADM.NPL 036620): 0 5NCLSEG, 1 5FIX, "
            "3 5SPTFIXED; other status bits not named. The running system changes the word "
            "(5FIX is set at run time, RP-P2-MONCALLS.NPL 077213): this is the pack's copy.");
        cJSON_AddStringToObject(so, "image", disk->image);
        cJSON_AddStringToObject(so, "read", disk->read);
        cJSON_AddStringToObject(so, "sha1", disk->sha1);
        cJSON_AddStringToObject(so, "join_rule",
                                "a disk name is joined to a carved file only when the carved "
                                "load address and page count equal the disk base and pages");
    }
    cJSON_AddItemToObject(doc, "segments", cJSON_Duplicate(segnames, 1));
    cJSON_AddNumberToObject(cnt, "segments", cJSON_GetArraySize(segnames));
    biglinks_free(&bl);
    return doc;
}

size_t kb_name_table_walk(const kb_inputs *in, const kb_image *img, uint16_t at, int comab_end,
                          uint16_t *end)
{
    biglinks none;
    size_t cnt = 0, lk = 0;
    cJSON *src = cJSON_CreateObject();
    cJSON *arr;
    const cJSON *e;
    memset(&none, 0, sizeof(none));
    arr = command_table(in, img, at, 0, comab_end, &none, &cnt, &lk, src, "x");
    e = cJSON_GetObjectItemCaseSensitive(src, "x_end");
    if (end)
    {
        *end = cJSON_IsString(e) ? oct16(e->valuestring) : 0;
    }
    cJSON_Delete(arr);
    cJSON_Delete(src);
    return cnt;
}
