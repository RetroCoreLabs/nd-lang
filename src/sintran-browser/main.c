/*
 * main.c - the sintran-browser command.
 *
 *   sintran-browser --ndinsight <NDInsight folder> --version K05|L07|M06 -o <out.json>
 *                   [--running <running-interrupts.json>]
 *                   [--disk-segments <disk-segments-<v>.txt> --system-out <system.json>]
 *
 * Writes the data for the SINTRAN kernel browser page (NDInsight MkDocs site): MON call
 * routes, symbols, and every routine reached from the call tables with its disassembly.
 * Page: docs/guide/tool-sintran-browser.md.
 */
#include "kb.h"
#include "kb_system.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
    fprintf(stderr, "usage: sintran-browser --ndinsight <dir> --version K05|L07|M06 -o <out>\n"
                    "  Reads the carved SINTRAN images, symbols and MON call YAMLs of one\n"
                    "  version from an NDInsight checkout and writes one JSON file.\n"
                    "  --disk-segments <file> --system-out <file>: also write the system file\n"
                    "  (RT programs, devices, commands, error texts, ...) and add the pack's\n"
                    "  segment names to the big file.\n");
}

static int ends_with(const char *s, const char *tail)
{
    size_t a = strlen(s), b = strlen(tail);
    return a >= b && strcmp(s + a - b, tail) == 0;
}

static int load_segment(kb_image *img, const char *segdir, const char *stem)
{
    char bin[1024], meta[1024];
    uint32_t load;
    (void)snprintf(bin, sizeof(bin), "%s/%s.bin", segdir, stem);
    (void)snprintf(meta, sizeof(meta), "%s/%s.meta.json", segdir, stem);
    if (kb_meta_load_address(meta, &load) != 0)
    {
        return -1;
    }
    return kb_image_load_bin(img, bin, load, stem);
}

static int load_seginfo(kb_inputs *in, const char *segdir)
{
    DIR *d = opendir(segdir);
    struct dirent *e;
    size_t cap = 0;

    if (!d)
    {
        fprintf(stderr, "sintran-browser: cannot open %s\n", segdir);
        return -1;
    }
    while ((e = readdir(d)) != NULL)
    {
        char path[1024];
        FILE *f;
        char *txt;
        long n;
        cJSON *j, *la, *sz, *sf;
        kb_seginfo *sg;
        if (!ends_with(e->d_name, ".meta.json"))
        {
            continue;
        }
        if (snprintf(path, sizeof(path), "%s/%s", segdir, e->d_name) >= (int)sizeof(path))
        {
            continue; /* path too long */
        }
        f = fopen(path, "rb");
        if (!f)
        {
            continue;
        }
        if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
        {
            fclose(f);
            continue;
        }
        txt = malloc((size_t)n + 1);
        if (!txt || fread(txt, 1, (size_t)n, f) != (size_t)n)
        {
            free(txt);
            fclose(f);
            continue;
        }
        fclose(f);
        txt[n] = '\0';
        j = cJSON_Parse(txt);
        free(txt);
        if (!j)
        {
            continue;
        }
        if (in->nsegs == cap)
        {
            size_t nc = cap ? cap * 2 : 64;
            kb_seginfo *ns = realloc(in->segs, nc * sizeof(kb_seginfo));
            if (!ns)
            {
                cJSON_Delete(j);
                break;
            }
            in->segs = ns;
            cap = nc;
        }
        sg = &in->segs[in->nsegs];
        memset(sg, 0, sizeof(*sg));
        (void)snprintf(sg->name, sizeof(sg->name), "%.*s",
                       (int)(strlen(e->d_name) - strlen(".meta.json")), e->d_name);
        la = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(j, "load_address"),
                                              "oct");
        sz = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(j, "size"), "words");
        sf = cJSON_GetObjectItemCaseSensitive(j, "symbol_file");
        if (cJSON_IsString(la) && cJSON_IsNumber(sz))
        {
            sg->has_load = 1;
            sg->load = (uint32_t)strtoul(la->valuestring, NULL, 8);
            sg->words = (uint32_t)sz->valuedouble;
        }
        if (cJSON_IsString(sf))
        {
            (void)snprintf(sg->symbol_file, sizeof(sg->symbol_file), "%s", sf->valuestring);
        }
        in->nsegs++;
        cJSON_Delete(j);
    }
    closedir(d);
    return 0;
}

static int seginfo_cmp(const void *a, const void *b)
{
    return strcmp(((const kb_seginfo *)a)->name, ((const kb_seginfo *)b)->name);
}

static int load_resident(kb_image *img, const char *resdir)
{
    DIR *d = opendir(resdir);
    struct dirent *e;
    char found[512] = "";

    if (!d)
    {
        fprintf(stderr, "sintran-browser: cannot open %s\n", resdir);
        return -1;
    }
    /* K05 and L07: SINTRAN-DATA_commoncode.bin, M06: SINTRAN-M-DATA_commoncode.bin
     * (tools/sintran-segment-carver/EXTRACTING-RESIDENT-CODE.md section 4: base 0) */
    while ((e = readdir(d)) != NULL)
    {
        if (ends_with(e->d_name, "DATA_commoncode.bin"))
        {
            (void)snprintf(found, sizeof(found), "%s", e->d_name);
        }
    }
    closedir(d);
    if (!found[0])
    {
        fprintf(stderr, "sintran-browser: no *DATA_commoncode.bin in %s\n", resdir);
        return -1;
    }
    {
        char path[1024], name[64];
        if (snprintf(path, sizeof(path), "%s/%s", resdir, found) >= (int)sizeof(path))
        {
            fprintf(stderr, "sintran-browser: path too long in %s\n", resdir);
            return -1;
        }
        (void)snprintf(name, sizeof(name), "resident %.*s", (int)(strlen(found) - 4), found);
        return kb_image_load_bin(img, path, 0, name);
    }
}

/* Load the carved segment whose file name starts with the 3-digit number num ("003"). */
static int load_segment_number(kb_image *img, const kb_inputs *in, const char *segdir,
                               const char *num)
{
    size_t i;
    for (i = 0; i < in->nsegs; i++)
    {
        if (strncmp(in->segs[i].name, num, 3) == 0 && in->segs[i].name[3] == '-')
        {
            return load_segment(img, segdir, in->segs[i].name);
        }
    }
    fprintf(stderr, "sintran-browser: no carved segment %s in %s\n", num, segdir);
    return -1;
}

/* Carved segments by number for kb_system_seeds (an RT program's own segment 1): the images
 * already loaded are given back as they are, others are loaded once and get ids from 11 up. */
typedef struct
{
    kb_inputs *in;
    kb_sysimages *si;
    const char *segdir;
    kb_image extra[KB_MAX_IMAGES - 11];
    unsigned num[KB_MAX_IMAGES - 11];
    int n;
} segcache;

static const kb_image *segcache_load(void *ctx, unsigned num)
{
    segcache *c = ctx;
    char nb[8];
    int i;
    struct
    {
        unsigned num;
        const kb_image *img;
    } known[] = {{03, &c->si->s003}, {06, &c->in->fpit}, {014, &c->si->s014},
                 {025, &c->in->rpit}, {026, &c->in->mpit}, {044, &c->in->dpit},
                 {050, &c->in->pit5}, {066, &c->in->ipit}, {071, &c->si->s071}};
    for (i = 0; i < (int)(sizeof(known) / sizeof(known[0])); i++)
    {
        if (known[i].num == num)
        {
            return known[i].img->words ? known[i].img : NULL;
        }
    }
    for (i = 0; i < c->n; i++)
    {
        if (c->num[i] == num)
        {
            return c->extra[i].words ? &c->extra[i] : NULL;
        }
    }
    if (c->n >= (int)(sizeof(c->num) / sizeof(c->num[0])) || num > 0777)
    {
        return NULL;
    }
    i = c->n++;
    c->num[i] = num;
    memset(&c->extra[i], 0, sizeof(c->extra[i]));
    (void)snprintf(nb, sizeof(nb), "%03o", num);
    for (size_t k = 0; k < c->in->nsegs; k++)
    {
        if (strncmp(c->in->segs[k].name, nb, 3) == 0 && c->in->segs[k].name[3] == '-')
        {
            char bin[1024], meta[1024];
            uint32_t load;
            (void)snprintf(bin, sizeof(bin), "%s/%s.bin", c->segdir, c->in->segs[k].name);
            (void)snprintf(meta, sizeof(meta), "%s/%s.meta.json", c->segdir,
                           c->in->segs[k].name);
            if (kb_meta_load_address(meta, &load) == 0 &&
                kb_image_load_bin(&c->extra[i], bin, load, c->in->segs[k].name) == 0)
            {
                c->extra[i].id = 11 + i;
                return &c->extra[i];
            }
            break;
        }
    }
    return NULL;
}

static int write_json(const cJSON *doc, const char *out)
{
    char *txt = cJSON_PrintUnformatted(doc);
    FILE *f;
    if (!txt)
    {
        fprintf(stderr, "sintran-browser: out of memory writing JSON\n");
        return -1;
    }
    f = fopen(out, "wb");
    if (!f || fputs(txt, f) < 0 || fclose(f) != 0)
    {
        fprintf(stderr, "sintran-browser: cannot write %s\n", out);
        free(txt);
        return -1;
    }
    free(txt);
    return 0;
}

static int yaml_cmp(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static cJSON *load_yamls(const char *dir)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    cJSON *arr = cJSON_CreateArray();
    char **names = NULL;
    size_t n = 0, cap = 0, i;

    if (!d)
    {
        fprintf(stderr, "sintran-browser: cannot open %s (no manual text)\n", dir);
        return arr;
    }
    while ((e = readdir(d)) != NULL)
    {
        size_t l = strlen(e->d_name);
        if (!ends_with(e->d_name, ".yaml"))
        {
            continue;
        }
        if (n == cap)
        {
            char **nn;
            cap = cap ? cap * 2 : 512;
            nn = realloc(names, cap * sizeof(char *));
            if (!nn)
            {
                break;
            }
            names = nn;
        }
        names[n] = malloc(l + 1);
        if (names[n])
        {
            memcpy(names[n], e->d_name, l + 1);
            n++;
        }
    }
    closedir(d);
    if (n)
    {
        qsort(names, n, sizeof(char *), yaml_cmp);
    }
    for (i = 0; i < n; i++)
    {
        char path[1024];
        const char *warn = NULL;
        cJSON *o;
        if (snprintf(path, sizeof(path), "%s/%s", dir, names[i]) >= (int)sizeof(path))
        {
            free(names[i]);
            continue; /* path too long */
        }
        o = kb_yaml_read_call(path, &warn);
        if (o)
        {
            cJSON *oc = cJSON_GetObjectItemCaseSensitive(o, "octal");
            if (cJSON_IsString(oc))
            {
                /* "0B" -> "0B" kept; the B is how the YAML writes octal */
                size_t ol = strlen(oc->valuestring);
                if (ol == 0 || (oc->valuestring[ol - 1] != 'B' && oc->valuestring[ol - 1] != 'b'))
                {
                    warn = warn ? warn : "octal value without B";
                }
            }
            if (warn)
            {
                cJSON_AddStringToObject(o, "read_warning", warn);
                fprintf(stderr, "sintran-browser: %s: %s\n", names[i], warn);
            }
            cJSON_AddItemToArray(arr, o);
        }
        free(names[i]);
    }
    free(names);
    return arr;
}

int main(int argc, char **argv)
{
    const char *root = NULL, *ver = NULL, *out = NULL, *running = NULL;
    const char *diskseg = NULL, *sysout = NULL;
    kb_sysimages si;
    kb_disksegs disk;
    cJSON *segnames = NULL;
    kb_inputs in;
    kb_rset rs;
    kb_xseeds xs = {0};
    segcache *cache = NULL;
    char segdir[1024], dir[1024];
    cJSON *doc, *cnt;
    int i;

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--ndinsight") == 0 && i + 1 < argc)
        {
            root = argv[++i];
        }
        else if (strcmp(argv[i], "--version") == 0 && i + 1 < argc)
        {
            ver = argv[++i];
        }
        else if (strcmp(argv[i], "--running") == 0 && i + 1 < argc)
        {
            running = argv[++i];
        }
        else if (strcmp(argv[i], "--disk-segments") == 0 && i + 1 < argc)
        {
            diskseg = argv[++i];
        }
        else if (strcmp(argv[i], "--system-out") == 0 && i + 1 < argc)
        {
            sysout = argv[++i];
        }
        else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
        {
            out = argv[++i];
        }
        else
        {
            usage();
            return 2;
        }
    }
    if (!root || !ver || !out || (!diskseg) != (!sysout))
    {
        usage();
        return 2;
    }
    memset(&in, 0, sizeof(in));
    memset(&rs, 0, sizeof(rs));
    memset(&si, 0, sizeof(si));
    memset(&disk, 0, sizeof(disk));
    in.v = kb_version_find(ver);
    if (!in.v)
    {
        fprintf(stderr, "sintran-browser: unknown version %s (K05, L07, M06)\n", ver);
        return 2;
    }
    (void)snprintf(segdir, sizeof(segdir), "%s/tools/sintran-segment-carver/versions/%s/segments",
                   root, in.v->carve);
    if (load_segment(&in.mpit, segdir, "026-S3IMPIT") != 0 ||
        load_segment(&in.dpit, segdir, "044-S3IDPIT") != 0 ||
        load_segment(&in.rpit, segdir, "025-S3IRPIT") != 0 ||
        load_segment(&in.fpit, segdir, "006-S3FS") != 0 ||
        load_segment(&in.pit5, segdir, "050-S3I5PIT") != 0)
    {
        return 1;
    }
    /* level 11 runs in page table 15 (066-S3IIPIT) on L07 and M06 only (doc 36 section 2) */
    if (strcmp(in.v->ver, "K05") != 0 && load_segment(&in.ipit, segdir, "066-S3IIPIT") != 0)
    {
        return 1;
    }
    (void)snprintf(dir, sizeof(dir), "%s/tools/sintran-segment-carver/versions/%s/resident", root,
                   in.v->carve);
    if (load_resident(&in.resident, dir) != 0)
    {
        return 1;
    }
    if (load_seginfo(&in, segdir) != 0)
    {
        return 1;
    }
    if (in.nsegs)
    {
        qsort(in.segs, in.nsegs, sizeof(kb_seginfo), seginfo_cmp);
    }
    (void)snprintf(dir, sizeof(dir), "%s/SINTRAN/NPL-SOURCE/SYMBOLS/%s", root, ver);
    if (kb_syms_load_dir(&in.syms, dir) != 0)
    {
        return 1;
    }
    (void)snprintf(dir, sizeof(dir), "%s/Developer/MON/calls", root);
    in.yamls = load_yamls(dir);

    if (running && (in.running = kb_running_load(running, in.v->ver)) == NULL)
    {
        return 1;
    }
    if (sysout)
    {
        /* segment 071 holds the field names on L07 and M06 only; K05 has them in 003 */
        if (kb_disksegs_load(&disk, diskseg) != 0 ||
            load_segment_number(&si.s003, &in, segdir, "003") != 0 ||
            load_segment_number(&si.s014, &in, segdir, "014") != 0 ||
            (strcmp(in.v->ver, "K05") != 0 &&
             load_segment_number(&si.s071, &in, segdir, "071") != 0))
        {
            return 1;
        }
        segnames = kb_segment_names(in.segs, in.nsegs, &disk);
        /* the RT, command and service command routines as entries of the big file */
        si.s003.id = 8;
        si.s071.id = 9;
        si.s014.id = 10;
        kb_inputs_link(&in);
        cache = calloc(1, sizeof(*cache));
        if (!cache)
        {
            return 1;
        }
        cache->in = &in;
        cache->si = &si;
        cache->segdir = segdir;
        kb_system_seeds(&in, &si, segnames, segcache_load, cache, &xs);
        in.xseeds = &xs;
    }
    doc = kb_build(&in, &rs);
    if (sysout)
    {
        cJSON *sys = kb_system_build(&in, &si, doc, segnames, &disk);
        char *c;
        if (!sys || write_json(sys, sysout) != 0)
        {
            return 1;
        }
        c = cJSON_PrintUnformatted(cJSON_GetObjectItemCaseSensitive(sys, "counts"));
        printf("%s %s: %s\n", ver, sysout, c ? c : "");
        free(c);
        cJSON_Delete(sys);
        /* second step: the pack's segment names into the big file */
        kb_segment_names_apply(doc, segnames);
    }
    if (write_json(doc, out) != 0)
    {
        return 1;
    }
    cnt = cJSON_GetObjectItemCaseSensitive(doc, "counts");
    {
        char *c = cJSON_PrintUnformatted(cnt);
        printf("%s %s: %s\n", ver, out, c ? c : "");
        free(c);
    }
    cJSON_Delete(doc);
    cJSON_Delete(segnames);
    kb_disksegs_free(&disk);
    kb_image_free(&si.s003);
    kb_image_free(&si.s014);
    kb_image_free(&si.s071);
    if (cache)
    {
        for (i = 0; i < cache->n; i++)
        {
            kb_image_free(&cache->extra[i]);
        }
        free(cache);
    }
    kb_xseeds_free(&xs);
    cJSON_Delete(in.yamls);
    cJSON_Delete(in.running);
    kb_rset_free(&rs);
    kb_syms_free(&in.syms);
    kb_image_free(&in.mpit);
    kb_image_free(&in.dpit);
    kb_image_free(&in.rpit);
    kb_image_free(&in.fpit);
    kb_image_free(&in.pit5);
    kb_image_free(&in.resident);
    kb_image_free(&in.ipit);
    free(in.segs);
    return 0;
}
