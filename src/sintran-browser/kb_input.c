/*
 * kb_input.c - reading the inputs: carved images, carver meta files, symbol files.
 *
 * Image format (NDInsight tools/sintran-segment-carver, segment .meta.json "byte_order":
 * "big-endian"): 16-bit words, high byte first. Word address of byte offset k is
 * load + k/2.
 * Symbol files (SINTRAN/NPL-SOURCE/SYMBOLS/<ver>/<file>.SYMB.TXT): one "NAME=oooooo" per line,
 * the name right-aligned in 5 columns, the value 6 octal digits.
 */
#include "kb.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;

    if (!f)
    {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    buf = malloc((size_t)n + 1);
    if (!buf)
    {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    buf[n] = '\0';
    *len = (size_t)n;
    return buf;
}

/* Cut the text at the next newline: returns the start of the line after it, or NULL. */
static char *cut_line(char *line)
{
    char *nl = strchr(line, '\n');

    if (!nl)
    {
        return NULL;
    }
    *nl = '\0';
    if (nl > line && nl[-1] == '\r')
    {
        nl[-1] = '\0';
    }
    return nl + 1;
}

int kb_image_load_bin(kb_image *img, const char *path, uint32_t load, const char *name)
{
    size_t len = 0;
    size_t i;
    unsigned char *b = (unsigned char *)read_file(path, &len);

    memset(img, 0, sizeof(*img));
    if (!b)
    {
        fprintf(stderr, "sintran-browser: cannot read %s\n", path);
        return -1;
    }
    img->count = (uint32_t)(len / 2);
    img->words = malloc(sizeof(uint16_t) * (img->count ? img->count : 1));
    if (!img->words)
    {
        free(b);
        return -1;
    }
    for (i = 0; i < img->count; i++)
    {
        img->words[i] = (uint16_t)((b[2 * i] << 8) | b[2 * i + 1]);
    }
    free(b);
    img->load = load;
    (void)snprintf(img->name, sizeof(img->name), "%s", name);
    return 0;
}

int kb_meta_load_address(const char *meta_path, uint32_t *load)
{
    size_t len = 0;
    char *txt = read_file(meta_path, &len);
    cJSON *j, *la, *oct;
    int rc = -1;

    if (!txt)
    {
        fprintf(stderr, "sintran-browser: cannot read %s\n", meta_path);
        return -1;
    }
    j = cJSON_Parse(txt);
    free(txt);
    la = cJSON_GetObjectItemCaseSensitive(j, "load_address");
    oct = cJSON_GetObjectItemCaseSensitive(la, "oct");
    if (cJSON_IsString(oct))
    {
        *load = (uint32_t)strtoul(oct->valuestring, NULL, 8);
        rc = 0;
    }
    else
    {
        fprintf(stderr, "sintran-browser: no load_address.oct in %s\n", meta_path);
    }
    cJSON_Delete(j);
    return rc;
}

int kb_image_load_text(kb_image *img, const char *path, const char *name)
{
    size_t len = 0;
    char *txt = read_file(path, &len);
    uint32_t lo = 0xFFFFFFFFu, hi = 0;
    int pass;

    memset(img, 0, sizeof(*img));
    if (!txt)
    {
        fprintf(stderr, "sintran-browser: cannot read %s\n", path);
        return -1;
    }
    /* Pass 0 finds the address range, pass 1 fills the words. */
    for (pass = 0; pass < 2; pass++)
    {
        char *copy = malloc(len + 1);
        char *line, *next;
        if (!copy)
        {
            free(txt);
            return -1;
        }
        memcpy(copy, txt, len + 1);
        for (line = copy; line; line = next)
        {
            unsigned long a, w;
            char *e1, *e2;
            next = cut_line(line);
            while (*line == ' ' || *line == '\t')
            {
                line++;
            }
            if (*line == '#' || *line == '\0')
            {
                continue;
            }
            a = strtoul(line, &e1, 8);
            w = strtoul(e1, &e2, 8);
            if (e1 == line || e2 == e1 || a > 0xFFFF || w > 0xFFFF)
            {
                fprintf(stderr, "sintran-browser: %s: bad line '%s'\n", path, line);
                free(copy);
                free(txt);
                kb_image_free(img);
                return -1;
            }
            if (pass == 0)
            {
                lo = a < lo ? (uint32_t)a : lo;
                hi = a > hi ? (uint32_t)a : hi;
            }
            else
            {
                img->words[a - img->load] = (uint16_t)w;
                img->have[a - img->load] = 1;
            }
        }
        free(copy);
        if (pass == 0)
        {
            if (lo > hi)
            {
                free(txt);
                fprintf(stderr, "sintran-browser: %s: no words\n", path);
                return -1;
            }
            img->load = lo;
            img->count = hi - lo + 1;
            img->words = calloc(img->count, sizeof(uint16_t));
            img->have = calloc(img->count, 1);
            if (!img->words || !img->have)
            {
                free(txt);
                kb_image_free(img);
                return -1;
            }
        }
    }
    free(txt);
    (void)snprintf(img->name, sizeof(img->name), "%s", name);
    return 0;
}

int kb_image_word(const kb_image *img, uint32_t addr, uint16_t *w)
{
    uint32_t i;

    if (!img || !img->words || addr < img->load || addr - img->load >= img->count)
    {
        return 0;
    }
    i = addr - img->load;
    if (img->have && !img->have[i])
    {
        return 0;
    }
    *w = img->words[i];
    return 1;
}

void kb_image_free(kb_image *img)
{
    free(img->words);
    free(img->have);
    img->words = NULL;
    img->have = NULL;
    img->count = 0;
}

/* ---------- symbols ---------- */

void kb_syms_add(kb_symtab *t, const char *name, uint16_t addr, const char *file)
{
    int fi;

    for (fi = 0; fi < t->nfiles; fi++)
    {
        if (strcmp(t->files[fi], file) == 0)
        {
            break;
        }
    }
    if (fi == t->nfiles)
    {
        if (t->nfiles == KB_MAX_SYMFILES)
        {
            fprintf(stderr, "sintran-browser: more than %d symbol files\n", KB_MAX_SYMFILES);
            return;
        }
        (void)snprintf(t->files[fi], sizeof(t->files[fi]), "%s", file);
        t->nfiles++;
    }
    if (t->n == t->cap)
    {
        size_t nc = t->cap ? t->cap * 2 : 4096;
        kb_sym *ns = realloc(t->s, nc * sizeof(kb_sym));
        if (!ns)
        {
            return;
        }
        t->s = ns;
        t->cap = nc;
    }
    t->s[t->n].addr = addr;
    (void)snprintf(t->s[t->n].name, sizeof(t->s[t->n].name), "%s", name);
    t->s[t->n].file = (uint8_t)fi;
    t->n++;
}

static int sym_cmp(const void *a, const void *b)
{
    const kb_sym *x = a, *y = b;
    if (x->addr != y->addr)
    {
        return x->addr < y->addr ? -1 : 1;
    }
    if (x->file != y->file)
    {
        return x->file < y->file ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

void kb_syms_sort(kb_symtab *t)
{
    if (t->n)
    {
        qsort(t->s, t->n, sizeof(kb_sym), sym_cmp);
    }
}

static int name_cmp(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static void load_one_symfile(kb_symtab *t, const char *path, const char *stem)
{
    size_t len = 0;
    char *txt = read_file(path, &len);
    char *line, *next;

    if (!txt)
    {
        fprintf(stderr, "sintran-browser: cannot read %s\n", path);
        return;
    }
    for (line = txt; line; line = next)
    {
        char *eq, *n0, *n1;
        int i, ok = 1;
        next = cut_line(line);
        eq = strchr(line, '=');
        if (!eq)
        {
            continue;
        }
        n0 = line;
        n1 = eq;
        while (n0 < eq && *n0 == ' ')
        {
            n0++;
        }
        while (n1 > n0 && n1[-1] == ' ')
        {
            n1--;
        }
        for (i = 1; i <= 6; i++)
        {
            if (eq[i] < '0' || eq[i] > '7')
            {
                ok = 0;
                break;
            }
        }
        if (ok && n1 > n0 && n1 - n0 <= 7)
        {
            char nm[8];
            (void)snprintf(nm, sizeof(nm), "%.*s", (int)(n1 - n0), n0);
            kb_syms_add(t, nm, (uint16_t)strtoul(eq + 1, NULL, 8), stem);
        }
    }
    free(txt);
}

int kb_syms_load_dir(kb_symtab *t, const char *dir)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    char *names[64];
    int nn = 0, k;

    memset(t, 0, sizeof(*t));
    if (!d)
    {
        fprintf(stderr, "sintran-browser: cannot open %s\n", dir);
        return -1;
    }
    while ((e = readdir(d)) != NULL && nn < 64)
    {
        size_t l = strlen(e->d_name);
        if (l > 9 && strcmp(e->d_name + l - 9, ".SYMB.TXT") == 0)
        {
            names[nn] = malloc(l + 1);
            if (names[nn])
            {
                memcpy(names[nn], e->d_name, l + 1);
                nn++;
            }
        }
    }
    closedir(d);
    /* Sorted file order, so the output does not depend on the directory order. */
    qsort(names, (size_t)nn, sizeof(char *), name_cmp);
    for (k = 0; k < nn; k++)
    {
        char path[1024], stem[48];
        (void)snprintf(path, sizeof(path), "%s/%s", dir, names[k]);
        (void)snprintf(stem, sizeof(stem), "%.*s", (int)(strlen(names[k]) - 9), names[k]);
        load_one_symfile(t, path, stem);
        free(names[k]);
    }
    kb_syms_sort(t);
    return 0;
}

size_t kb_syms_at(const kb_symtab *t, uint16_t addr, size_t *first)
{
    size_t lo = 0, hi = t->n, n = 0;

    while (lo < hi)
    {
        size_t mid = (lo + hi) / 2;
        if (t->s[mid].addr < addr)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }
    *first = lo;
    while (lo + n < t->n && t->s[lo + n].addr == addr)
    {
        n++;
    }
    return n;
}

long kb_syms_value(const kb_symtab *t, const char *name, const char *file)
{
    size_t i;

    for (i = 0; i < t->n; i++)
    {
        if (strcmp(t->s[i].name, name) == 0 && (!file || strcmp(t->files[t->s[i].file], file) == 0))
        {
            return t->s[i].addr;
        }
    }
    return -1;
}

void kb_syms_free(kb_symtab *t)
{
    free(t->s);
    memset(t, 0, sizeof(*t));
}

cJSON *kb_running_load(const char *path, const char *ver)
{
    size_t len = 0;
    char *txt = read_file(path, &len);
    cJSON *all, *v = NULL;
    if (!txt)
    {
        fprintf(stderr, "sintran-browser: cannot read %s\n", path);
        return NULL;
    }
    all = cJSON_Parse(txt);
    free(txt);
    if (!all)
    {
        fprintf(stderr, "sintran-browser: %s is not JSON\n", path);
        return NULL;
    }
    v = cJSON_DetachItemFromObjectCaseSensitive(all, ver);
    cJSON_Delete(all);
    if (!cJSON_IsArray(cJSON_GetObjectItemCaseSensitive(v, "interrupts")))
    {
        fprintf(stderr, "sintran-browser: %s has no %s.interrupts\n", path, ver);
        cJSON_Delete(v);
        return NULL;
    }
    return v;
}
