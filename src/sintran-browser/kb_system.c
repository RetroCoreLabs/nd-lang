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
} sysver;

static const sysver sysvers[] = {
    {"K05", 0004020, 0004323, 0004327, 0045772, 0034264, 1, 0133126, 0131203, 0117735},
    {"L07", 0004020, 0004323, 0004327, 0052077, 0034253, 0, 0055270, 0053324, 0042006},
    {"M06", 0004020, 0004323, 0004327, 0057736, 0034253, 0, 0055466, 0053513, 0042161},
};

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

/* [{start, segment}] of the routines in the big file that start at addr, or null; *found += 1
 * when there is one */
static cJSON *routine_targets(const biglinks *b, uint16_t addr, size_t *found)
{
    cJSON *a = NULL;
    size_t i;
    for (i = 0; i < b->n; i++)
    {
        if (b->start[i] == addr)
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
    size_t f, nlinked = 0, nsym = 0, nany = 0, nstart = 0;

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
            cJSON_AddItemToObject(o, "start_routine", routine_targets(bl, w[stadr], &nlinked));
            nstart++;
        }
        else
        {
            cJSON_AddNullToObject(o, "start");
            cJSON_AddNullToObject(o, "start_names");
            cJSON_AddNullToObject(o, "start_routine");
        }
        cJSON_AddNullToObject(o, "priority");
        cJSON_AddNullToObject(o, "page_table");
        cJSON_AddItemToArray(arr, o);
    }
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
 * at a text ending in ', or the entry reaches the lowest name text seen. A name word 177777
 * followed by another entry is an entry without a name (L07 054077, before PRINT-ERROR-LOG);
 * a name word 177777 followed by no entry ends the table (K05 047752, L07 054127). */
static cJSON *command_table(const kb_inputs *in, const kb_image *img, uint16_t at, int is_comt,
                            const biglinks *bl, size_t *count, size_t *linked, cJSON *src,
                            const char *key)
{
    cJSON *arr = cJSON_CreateArray();
    uint32_t a = at, lowest = 0x10000u;
    size_t i = 0;
    const char *why = "";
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
            cJSON_AddItemToObject(o, "routine_targets", routine_targets(bl, w[2], linked));
            cJSON_AddNullToObject(o, "parameter_list");
            cJSON_AddNullToObject(o, "class");
        }
        cJSON_AddItemToArray(arr, o);
        a += 4;
        i++;
    }
    *count = i;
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
        cJSON_AddNullToObject(o, "code");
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
                           "says how many of them are a symbol address. priority and the page "
                           "table in INIPR are not proven and stay null."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Commands: word 2 is the routine (checked by the carving "
                                  "session); word 1 (parameter list) and word 3 (class) are not "
                                  "proven and stay null; words[] holds all four."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Error texts: index is the place in the pointer table. Which "
                                  "error code each index is is not proven: code is null."));
    cJSON_AddItemToArray(
        notes, cJSON_CreateString("Kernel variables and service commands: not checked by the "
                                  "carving session. Read here as 4-word entries with a name text "
                                  "ending in '; words other than the name and (kernel variables) "
                                  "the address are given raw."));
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
    cJSON_AddItemToObject(doc, "commands", command_table(in, &si->s003, sv->comt, 1, &bl, &ncom,
                                                         &ncoml, src, "commands"));
    cJSON_AddNumberToObject(cnt, "commands", (double)ncom);
    cJSON_AddNumberToObject(cnt, "command_routines_in_routines", (double)ncoml);
    cJSON_AddNumberToObject(cnt, "command_routines_not_in_routines", (double)(ncom - ncoml));
    cJSON_AddItemToObject(doc, "error_texts", error_texts(&si->s014, sv, cnt, src));
    cJSON_AddItemToObject(doc, "field_names", field_names(fimg, sv->fld, cnt, src));
    cJSON_AddItemToObject(doc, "kernel_variables", kernel_vars(in, fimg, sv->kvar, cnt, src));
    add_oct(src, "service_commands", sv->svc);
    cJSON_AddStringToObject(src, "service_commands_segment", fimg->name);
    cJSON_AddItemToObject(doc, "service_commands", command_table(in, fimg, sv->svc, 0, &bl, &nsvc,
                                                                 &nsvcl, src, "service_commands"));
    cJSON_AddNumberToObject(cnt, "service_commands", (double)nsvc);
    {
        cJSON *so = cJSON_AddObjectToObject(src, "segment_names");
        cJSON_AddStringToObject(so, "from",
                                "ndtool --segments, saved in tests/sintran-browser/"
                                "disk-segments-<version>.txt");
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
