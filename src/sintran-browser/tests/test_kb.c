/*
 * test_kb.c - unit tests of sintran-browser on fixtures cut from the real carved images
 * (tests/sintran-browser; each fixture names its source in its first line).
 *     sintran_browser_tests            run everything
 *     sintran_browser_tests <text>     run the cases whose name contains <text>
 */
#include "ptest.h"
#include "kb.h"
#include "kb_system.h"

#include <stdlib.h>

int ptest_failed_checks;

static const char *fixture(const char *name)
{
    static char path[1024];
    (void)snprintf(path, sizeof(path), "%s/%s", KB_TEST_DATA_DIR, name);
    return path;
}

static int has_addr(const uint16_t *a, size_t n, uint16_t v)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        if (a[i] == v)
        {
            return 1;
        }
    }
    return 0;
}

/* Words classified the way the flow uses them; the words are from the L07 RTEXT fixture
 * and doc 31 note F. */
static void test_classify(void)
{
    CHECK_INT(kb_classify(0146142), KB_I_RETURN);      /* EXIT */
    CHECK_INT(kb_classify(0146542), KB_I_RETURN_SKIP); /* 032747 RADD AD1 CLD SL DP */
    CHECK_INT(kb_classify(0124004), KB_I_JMP);         /* 032705 JMP 4 */
    CHECK_INT(kb_classify(0125035), KB_I_JMP);         /* 032731 JMP I 35 */
    CHECK_INT(kb_classify(0135060), KB_I_JPL);         /* 032675 JPL I 60 */
    CHECK_INT(kb_classify(0142075), KB_I_SKIP);        /* 032704 SKP IF DA UEQ SX */
    CHECK_INT(kb_classify(0175365), KB_I_SKIP);        /* 032726 BSKP ONE 160 DA */
    CHECK_INT(kb_classify(0131014), KB_I_CJUMP);       /* 032733 JAZ 14 */
    CHECK_INT(kb_classify(0146152), KB_I_COMPUTED);    /* RADD CLD SA DP: P := A */
    CHECK_INT(kb_classify(0044043), KB_I_PLAIN);       /* LDA 43 */
    CHECK_INT(kb_classify(0153200), KB_I_PLAIN);       /* 032712 MON 200 */
}

/* RTEXT / PRTEX at L07 032673 (MON 0 and 134B worker): its end, its literal pool at 032750,
 * its calls, and the skip return of the routine at 032732. */
static int has_call(const kb_rset *rs, const kb_routine *r, uint16_t start)
{
    size_t i;
    for (i = 0; i < r->ncalls; i++)
    {
        if (rs->r[r->calls[i]].start == start)
        {
            return 1;
        }
    }
    return 0;
}

static void test_rtext_l07(void)
{
    kb_image img;
    kb_rset rs = {0};
    size_t ri, si;
    const kb_routine *r, *s;

    CHECK_INT(kb_image_load_text(&img, fixture("l07-rtext.txt"), "026-S3IMPIT"), 0);
    img.id = 1;
    ri = kb_rset_add(&rs, 032673, &img, NULL, -1, NULL, NULL);
    kb_flow_run(&rs);
    r = &rs.r[ri];
    CHECK_INT(r->ncode, 31);
    CHECK_INT(r->code[0], 032673);
    CHECK_INT(r->code[r->ncode - 1], 032731); /* JMP I 35: far jump to 032034 */
    CHECK_INT(r->ends_open, 0);
    /* the first literal of the pool is 032750; no code word at or after the subroutine */
    CHECK(r->ndata > 0);
    if (r->ndata > 0)
    {
        CHECK_INT(r->data[0], 032750);
    }
    CHECK(!has_addr(r->code, r->ncode, 032732));
    /* JPL targets: 032732 (twice), and through literals 132571, 010610, 011647, 011016 */
    CHECK_INT(r->ncalls, 5);
    CHECK(has_call(&rs, r, 032732));
    CHECK(has_call(&rs, r, 0132571));
    CHECK(has_call(&rs, r, 010610));
    CHECK(has_call(&rs, r, 011647));
    CHECK(has_call(&rs, r, 011016));
    CHECK_INT(r->njumps, 1);
    if (r->njumps)
    {
        CHECK_INT(rs.r[r->jumps_to[0]].start, 032034);
    }
    /* 032717 (JMP 5) is reached only by the return to L + 1 of the call at 032715 */
    CHECK(has_addr(r->code, r->ncode, 032717));

    si = kb_rset_find(&rs, &img, 032732);
    CHECK(si != (size_t)-1);
    if (si != (size_t)-1)
    {
        s = &rs.r[si];
        CHECK(s->img != NULL);
        CHECK_INT(s->returns_skip, 1);
        CHECK_INT(s->code[s->ncode - 1], 032747);
        CHECK_INT(s->ends_open, 0);
        CHECK(!has_addr(s->code, s->ncode, 032746)); /* after EXIT, not reached */
    }
    /* a call target outside the fixture is catalogued but not decoded */
    si = kb_rset_find(&rs, NULL, 010610);
    CHECK(si != (size_t)-1);
    if (si != (size_t)-1)
    {
        CHECK(rs.r[si].img == NULL);
    }
    kb_rset_free(&rs);
    kb_image_free(&img);
}

typedef struct
{
    kb_inputs in;
    int ok;
} fx;

static void fx_load(fx *f, const char *ver)
{
    char m[64], d[64];
    memset(f, 0, sizeof(*f));
    f->in.v = kb_version_find(ver);
    CHECK(f->in.v != NULL);
    if (!f->in.v)
    {
        return;
    }
    (void)snprintf(m, sizeof(m), "%c%c%c-mpit-route.txt", ver[0] + 32, ver[1], ver[2]);
    (void)snprintf(d, sizeof(d), "%c%c%c-dpit-route.txt", ver[0] + 32, ver[1], ver[2]);
    CHECK_INT(kb_image_load_text(&f->in.mpit, fixture(m), "026-S3IMPIT"), 0);
    CHECK_INT(kb_image_load_text(&f->in.dpit, fixture(d), "044-S3IDPIT"), 0);
    if (ver[0] == 'L')
    {
        CHECK_INT(kb_image_load_text(&f->in.rpit, fixture("l07-rpit-handlers.txt"), "025-S3IRPIT"),
                  0);
    }
    kb_inputs_link(&f->in);
    f->ok = 1;
}

static void fx_free(fx *f)
{
    kb_image_free(&f->in.mpit);
    kb_image_free(&f->in.dpit);
    kb_image_free(&f->in.rpit);
}

static void route_check(const char *ver, unsigned mon, uint16_t want_handler, int want_level,
                        int want_pt, const char *want_kind)
{
    fx f;
    kb_callinfo ci;
    cJSON *o, *kind;

    fx_load(&f, ver);
    if (!f.ok)
    {
        return;
    }
    o = kb_call_route(&f.in, mon, &ci);
    kind = cJSON_GetObjectItemCaseSensitive(o, "kind");
    CHECK(cJSON_IsString(kind));
    if (cJSON_IsString(kind))
    {
        CHECK_STR(kind->valuestring, want_kind);
    }
    CHECK_INT(ci.have_handler, 1);
    if (want_handler != 0) /* 0: handler not checked (no document gives it) */
    {
        CHECK_INT(ci.handler, want_handler);
    }
    CHECK_INT(ci.level, want_level);
    CHECK_INT(ci.pt, want_pt);
    cJSON_Delete(o);
    fx_free(&f);
}

/* MON 0 and 134B go to RTEXT through MFELL and MCTAB and stay on level 2 in MPIT (TYPET points
 * straight at RTEXT), MON 200B goes straight to XMSGY (NDInsight SINTRAN/OS documents 31, 34,
 * 35). */
static void test_routes(void)
{
    route_check("K05", 0, 026663, 2, 012, "MFELL");
    route_check("K05", 0134, 026663, 2, 012, "MFELL");
    route_check("K05", 0200, 010562, 14, -1, "direct");
    route_check("L07", 0, 032673, 2, 012, "MFELL");
    route_check("L07", 0134, 032673, 2, 012, "MFELL");
    route_check("L07", 0200, 007516, 14, -1, "direct");
    route_check("M06", 0, 033002, 2, 012, "MFELL");
    route_check("M06", 0134, 033002, 2, 012, "MFELL");
    route_check("M06", 0200, 010357, 14, -1, "direct");
    /* MON 261: level 1, page table 10 = MPPTA[261] (doc 35 section 5, measured on L07) */
    route_check("L07", 0261, 047125, 1, 010, "MFELL");
    /* MON 1 INBT: fast stub, level 4, page table 10 */
    route_check("K05", 1, 0, 4, 010, "fast stub");
    route_check("L07", 1, 032471, 4, 010, "fast stub");
    route_check("M06", 1, 0, 4, 010, "fast stub");
}

/* Class and class routines from TMCTA and TYPET (044-S3IDPIT), values read with od from
 * the carved images of all three versions. */
static void class_check(const char *ver, unsigned mon, unsigned cls, uint16_t rt, uint16_t bg)
{
    fx f;
    kb_callinfo ci;
    cJSON *o;
    fx_load(&f, ver);
    if (!f.ok)
    {
        return;
    }
    o = kb_call_route(&f.in, mon, &ci);
    CHECK_INT(ci.have_class, 1);
    CHECK_INT(ci.cls, cls);
    CHECK_INT(ci.rt, rt);
    CHECK_INT(ci.bg, bg);
    cJSON_Delete(o);
    fx_free(&f);
}

static void test_class(void)
{
    class_check("K05", 0, 021, 026663, 027304);
    class_check("L07", 0, 021, 032673, 033357);
    class_check("M06", 0, 021, 033002, 033565);
    class_check("K05", 0261, 1, 026365, 026243);
    class_check("L07", 0261, 1, 032376, 032247);
    class_check("M06", 0261, 1, 032505, 032356);
    class_check("L07", 0333, 033, 053276, 053276);
    class_check("L07", 0344, 036, 0126000, 0126000);
}

/* The handlers of MON 1 and MON 261 are read from 025-S3IRPIT, page table 10; 026-S3IMPIT has
 * other words at 032471 (010563). */
static void test_rpit_image(void)
{
    fx f;
    const kb_image *v;
    uint16_t w = 0;
    fx_load(&f, "L07");
    if (!f.ok)
    {
        return;
    }
    v = kb_pt_image(&f.in, 010);
    CHECK(v == &f.in.rpit);
    CHECK(kb_view_image(v, 032471) == &f.in.rpit);
    CHECK(kb_image_word(kb_view_image(v, 032471), 032471, &w));
    CHECK_INT(w, 0153616);
    CHECK(kb_image_word(kb_view_image(v, 047125), 047125, &w));
    CHECK_INT(w, 0135050);
    CHECK(kb_pt_image(&f.in, 012) == &f.in.mpit);
    CHECK(kb_pt_image(&f.in, 3) == NULL);
    fx_free(&f);
}
/* The manual text of one real call YAML: a quoted description over several lines with
 * blank lines, a short-name list and three parameters. */
static void test_yaml(void)
{
    const char *warn = NULL;
    cJSON *o = kb_yaml_read_call(fixture("101B_DelayStart.yaml"), &warn);
    cJSON *p, *d;

    CHECK(o != NULL);
    if (!o)
    {
        return;
    }
    CHECK(warn == NULL);
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(o, "octal")->valuestring, "101B");
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(o, "name")->valuestring, "DelayStart");
    CHECK_INT(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(o, "short")), 1);
    CHECK_STR(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(o, "short"), 0)->valuestring,
              "SET");
    d = cJSON_GetObjectItemCaseSensitive(o, "description");
    CHECK_STR(d->valuestring,
              "Starts an RT program after a specified time. The RT program is put in the time "
              "queue. It is moved to the execution queue after the specified period.\n\n- RT "
              "programs already in the time queue are reinserted according to the new "
              "specifications.\n- AdjustClock and @CLADJ do not affect the specified period.\n- "
              "A period less than or equal to 0 moves the RT program to the execution queue the "
              "next time the basic time unit counter is incremented.");
    p = cJSON_GetObjectItemCaseSensitive(o, "parameters");
    CHECK_INT(cJSON_GetArraySize(p), 3);
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(p, 2), "name")->valuestring,
              "UnitType");
    CHECK_STR(
        cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(p, 0), "description")->valuestring,
        "Address of the RT description. Use 0 for the calling program.");
    cJSON_Delete(o);
}

/* ---------- device interrupts (NDInsight SINTRAN/OS/36-DEVICE-INTERRUPTS-AND-BREAKPOINTS.md) */

/* The interrupts[] object for level + code, or NULL. */
static cJSON *irq_find(cJSON *doc, int level, const char *code)
{
    cJSON *e;
    cJSON_ArrayForEach(e, cJSON_GetObjectItemCaseSensitive(doc, "interrupts"))
    {
        if (cJSON_GetObjectItemCaseSensitive(e, "level")->valueint == level &&
            strcmp(cJSON_GetObjectItemCaseSensitive(e, "code")->valuestring, code) == 0)
        {
            return e;
        }
    }
    return NULL;
}

/* The entry_of texts of the routine at start, joined by "|", or "" when there is none. */
static const char *entry_of_text(cJSON *doc, const char *start)
{
    static char buf[1024];
    cJSON *r, *e;
    buf[0] = '\0';
    cJSON_ArrayForEach(r, cJSON_GetObjectItemCaseSensitive(doc, "routines"))
    {
        if (strcmp(cJSON_GetObjectItemCaseSensitive(r, "start")->valuestring, start) == 0)
        {
            cJSON_ArrayForEach(e, cJSON_GetObjectItemCaseSensitive(r, "entry_of"))
            {
                size_t l = strlen(buf);
                (void)snprintf(buf + l, sizeof(buf) - l, "%s%s", l ? "|" : "", e->valuestring);
            }
        }
    }
    return buf;
}

static cJSON *irq_doc(kb_inputs *in, kb_rset *rs, const char *ver, const char *m, const char *d)
{
    memset(in, 0, sizeof(*in));
    memset(rs, 0, sizeof(*rs));
    in->v = kb_version_find(ver);
    CHECK_INT(kb_image_load_text(&in->mpit, fixture(m), "026-S3IMPIT"), 0);
    CHECK_INT(kb_image_load_text(&in->dpit, fixture(d), "044-S3IDPIT"), 0);
    if (ver[0] == 'L')
    {
        CHECK_INT(kb_image_load_text(&in->ipit, fixture("l07-irq-ipit.txt"), "066-S3IIPIT"), 0);
        in->running = kb_running_load(fixture("running-interrupts.json"), "L07");
        CHECK(in->running != NULL);
    }
    return kb_build(in, rs);
}

/* L07: the clock (level 13, code 1, block 042400) goes on at 071153, read from B-1; code 150
 * is an HDLC slot with a placeholder block (001754) and is not followed; the HDLC request
 * table and the HDLC 1 blocks give the routines of doc 36 section 5. */
static void test_irq_l07(void)
{
    kb_inputs in;
    kb_rset rs;
    cJSON *doc = irq_doc(&in, &rs, "L07", "l07-irq-mpit.txt", "l07-irq-dpit.txt");
    cJSON *e = irq_find(doc, 13, "000001"), *h, *b;

    CHECK(e != NULL);
    if (e)
    {
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "block")->valuestring, "042400");
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "continue_at")->valuestring, "071153");
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "segment")->valuestring, "026-S3IMPIT");
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "page_table_number")->valuestring, "12");
    }
    CHECK_STR(entry_of_text(doc, "071153"), "level 13 interrupt, block 042400 (block - 1 on "
                                            "disk)|level 13 interrupt, read on a running L07");
    e = irq_find(doc, 13, "000150");
    CHECK(e != NULL);
    if (e)
    {
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "block")->valuestring, "001754");
        CHECK(cJSON_IsNull(cJSON_GetObjectItemCaseSensitive(e, "continue_at")));
    }
    h = cJSON_GetObjectItemCaseSensitive(doc, "hdlc");
    e = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(h, "requests"), 1);
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "address")->valuestring, "103713");
    CHECK(cJSON_IsString(cJSON_GetObjectItemCaseSensitive(e, "goes_through")));
    b = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(h, "blocks"), 1);
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(b, "B-1")->valuestring, "104636");
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(b, "B+72")->valuestring, "105433");
    CHECK_STR(entry_of_text(doc, "104636"), "level 13, HDLC 1 input: the address in B-1|level 13 "
                                            "interrupt, read on a running L07");
    CHECK_STR(entry_of_text(doc, "104331"), "HDLC request 6: send, XMSG entry");
    CHECK_STR(entry_of_text(doc, "105133"),
              "HDLC request 0: reset the card|HDLC request 3: reset the card");
    /* driver addresses read on a running L07: disk and floppy follow a JPL I to ID11
     * (032002); terminal 1 output follows a JPL I to the stub 055720, whose JMP I 43 reaches
     * ID10 (033537) with L unchanged. All three are added. */
    CHECK_STR(entry_of_text(doc, "056125"), "level 11 interrupt, disk (SMD)");
    CHECK_STR(entry_of_text(doc, "047535"), "level 11 interrupt, floppy 1");
    CHECK_STR(entry_of_text(doc, "056726"), "level 10 interrupt, terminal 1 output");
    b = cJSON_GetObjectItemCaseSensitive(doc, "interrupts_running_machine");
    CHECK_INT(cJSON_GetArraySize(b), 3);
    CHECK(cJSON_IsTrue(
        cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(b, 0), "check_passed")));
    CHECK(cJSON_IsTrue(
        cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(b, 1), "check_passed")));
    /* running L07 (running-interrupts.json): each entry carries what the running system had,
     * and the addresses measured at block - 1 are decoded from the address, with the word
     * before reported (055725: after 055724 JMP I 43, not a call) */
    e = irq_find(doc, 13, "000001");
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(e, "running"),
                                               "continue_at")
                  ->valuestring,
              "071153");
    CHECK(strstr(entry_of_text(doc, "055725"), "level 10 interrupt, read on a running L07") !=
          NULL);
    {
        cJSON *r, *hit = NULL;
        cJSON_ArrayForEach(r, cJSON_GetObjectItemCaseSensitive(
                                  cJSON_GetObjectItemCaseSensitive(doc, "running_system"),
                                  "entries"))
        {
            if (strcmp(cJSON_GetObjectItemCaseSensitive(r, "continue_at")->valuestring,
                       "055725") == 0)
            {
                hit = r;
            }
        }
        CHECK(hit != NULL);
        if (hit)
        {
            CHECK_STR(cJSON_GetObjectItemCaseSensitive(hit, "word_before")->valuestring,
                      "125043");
        }
    }
    cJSON_Delete(doc);
    kb_rset_free(&rs);
    kb_image_free(&in.mpit);
    kb_image_free(&in.ipit);
    cJSON_Delete(in.running);
    kb_image_free(&in.dpit);
}

/* K05: codes 140444 and 140445 are in ITE10, the level 10 list of pairs at 145713 (loaded by
 * the LDX at 027513), which ends in 177777 at 145725; both blocks go on at 146740 (B-1). */
static void test_irq_k05_pairs(void)
{
    kb_inputs in;
    kb_rset rs;
    cJSON *doc = irq_doc(&in, &rs, "K05", "k05-irq-mpit.txt", "k05-irq-dpit.txt");
    cJSON *e = irq_find(doc, 10, "140445"), *t;

    CHECK(e != NULL);
    if (e)
    {
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "found_in")->valuestring, "pair list");
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "block")->valuestring, "105220");
        CHECK_STR(cJSON_GetObjectItemCaseSensitive(e, "continue_at")->valuestring, "146740");
    }
    t = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(doc, "interrupt_tables"), 0);
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(t, "pair_list")->valuestring, "145713");
    CHECK_STR(cJSON_GetObjectItemCaseSensitive(t, "pair_list_end")->valuestring, "145725");
    CHECK_STR(entry_of_text(doc, "146740"),
              "level 10 interrupt, block 105063 (block - 1 on disk)|level 10 interrupt, block "
              "105220 (block - 1 on disk)");
    cJSON_Delete(doc);
    kb_rset_free(&rs);
    kb_image_free(&in.mpit);
    kb_image_free(&in.dpit);
}

/* ---------- the system file (kb_system.c); fixtures sys-<v>-*.txt, disk-segments-<v>.txt ---------- */

/* the sample values the carving session checked on 2026-12-13, per version */
typedef struct
{
    const char *v;
    long rt_records;
    uint16_t rt_first, timrt;
    uint16_t dev1_in, dev1100_in;
    uint16_t comt, recover;
    uint16_t errtab;
    const char *fld_seg; /* fixture holding the field names and kernel variables */
    uint16_t fld, kvar, maxp;
} sys_sample;

static const sys_sample sys_samples[] = {
    {"k05", 298, 0060467, 0060617, 0024352, 0012675, 0045772, 0063227, 0034264, "s003", 0133126,
     0131203, 0004427},
    {"l07", 348, 0012071, 0012221, 0053607, 0031550, 0052077, 0070134, 0034253, "s071", 0055270,
     0053324, 0004437},
    {"m06", 460, 0012146, 0012276, 0060023, 0036465, 0057736, 0076050, 0034253, "s071", 0055466,
     0053513, 0004437},
};

static int sys_load(kb_image *img, const char *v, const char *what)
{
    char name[64];
    (void)snprintf(name, sizeof(name), "sys-%s-%s.txt", v, what);
    return kb_image_load_text(img, fixture(name), name);
}

/* RT table: 22-word records from the words at 004020 and 004323; TIMRT (SYMBOL-2-LIST) is
 * record 4 */
static void test_sys_rt(void)
{
    size_t i;
    for (i = 0; i < sizeof(sys_samples) / sizeof(sys_samples[0]); i++)
    {
        const sys_sample *s = &sys_samples[i];
        kb_image d;
        uint16_t first = 0, end = 0;
        CHECK_INT(sys_load(&d, s->v, "dpit"), 0);
        CHECK_INT(kb_rt_bounds(&d, 0004020, 0004323, &first, &end), s->rt_records);
        CHECK_INT(first, s->rt_first);
        CHECK_INT(end, s->rt_first + s->rt_records * 22);
        CHECK_INT(s->timrt, first + 4 * 22);
        kb_image_free(&d);
    }
}

/* Logical devices: table addresses at 004327 (044-S3IDPIT), tables in the resident code */
static void test_sys_devices(void)
{
    size_t i;
    for (i = 0; i < sizeof(sys_samples) / sizeof(sys_samples[0]); i++)
    {
        const sys_sample *s = &sys_samples[i];
        kb_image d, r;
        uint16_t in = 0, out = 0, cnt = 0;
        CHECK_INT(sys_load(&d, s->v, "dpit"), 0);
        CHECK_INT(sys_load(&r, s->v, "res"), 0);
        CHECK_INT(kb_device_blocks(&d, &r, 0004327, 1, &in, &out, &cnt), 1);
        CHECK_INT(in, s->dev1_in);
        CHECK_INT(kb_device_blocks(&d, &r, 0004327, 01100, &in, &out, &cnt), 1);
        CHECK_INT(in, s->dev1100_in);
        CHECK_INT(out, 0);
        /* group 1 (devices 100-177): count is not 100, skipped */
        CHECK_INT(kb_device_blocks(&d, &r, 0004327, 0100, &in, &out, &cnt), 0);
        CHECK(cnt != 0100);
        if (i == 0)
        {
            /* K05 groups 33 and 35 too */
            CHECK_INT(kb_device_blocks(&d, &r, 0004327, 03300, &in, &out, &cnt), 0);
            CHECK_INT(kb_device_blocks(&d, &r, 0004327, 03500, &in, &out, &cnt), 0);
        }
        kb_image_free(&d);
        kb_image_free(&r);
    }
}

/* Commands: 3COMT entry 0 = RECOVER, word 2 its routine */
static void test_sys_commands(void)
{
    size_t i;
    for (i = 0; i < sizeof(sys_samples) / sizeof(sys_samples[0]); i++)
    {
        const sys_sample *s = &sys_samples[i];
        kb_image c;
        uint16_t w[4];
        char name[64];
        CHECK_INT(sys_load(&c, s->v, "s003"), 0);
        CHECK_INT(kb_name_entry(&c, s->comt, w, name, sizeof(name)), 1);
        CHECK(strcmp(name, "RECOVER") == 0);
        CHECK_INT(w[2], s->recover);
        CHECK_INT(kb_name_entry(&c, (uint16_t)(s->comt + 4), w, name, sizeof(name)), 1);
        CHECK(strcmp(name, "CONTINUE") == 0);
        kb_image_free(&c);
    }
}

/* Error texts: 014-S3ERRP pointer table, index 46, 56, 341 */
static void test_sys_errors(void)
{
    size_t i;
    for (i = 0; i < sizeof(sys_samples) / sizeof(sys_samples[0]); i++)
    {
        const sys_sample *s = &sys_samples[i];
        kb_image e;
        char t[128];
        CHECK_INT(sys_load(&e, s->v, "errp"), 0);
        CHECK_INT(kb_error_text(&e, s->errtab, 046, t, sizeof(t)), 1);
        CHECK(strcmp(t, "NO SUCH USER NAME") == 0);
        CHECK_INT(kb_error_text(&e, s->errtab, 056, t, sizeof(t)), 1);
        CHECK(strcmp(t, "NO SUCH FILE NAME") == 0);
        CHECK_INT(kb_error_text(&e, s->errtab, 0341, t, sizeof(t)), 1);
        CHECK(strcmp(t, "AMBIGUOUS COMMAND") == 0);
        /* an index the fixture does not hold is not read */
        CHECK_INT(kb_error_text(&e, s->errtab, 047, t, sizeof(t)), 0);
        kb_image_free(&e);
    }
}

/* Field names (RESLINK 0, RTRES 1, MFUNC 6) and the kernel variable MAXP */
static void test_sys_fields(void)
{
    size_t i;
    for (i = 0; i < sizeof(sys_samples) / sizeof(sys_samples[0]); i++)
    {
        const sys_sample *s = &sys_samples[i];
        kb_image f;
        uint16_t w[4];
        char name[64];
        CHECK_INT(sys_load(&f, s->v, s->fld_seg), 0);
        CHECK_INT(kb_name_entry(&f, s->fld, w, name, sizeof(name)), 1);
        CHECK(strcmp(name, "RESLINK") == 0);
        CHECK_INT(w[1], 0);
        CHECK_INT(kb_name_entry(&f, (uint16_t)(s->fld + 4), w, name, sizeof(name)), 1);
        CHECK(strcmp(name, "RTRES") == 0);
        CHECK_INT(w[1], 1);
        CHECK_INT(kb_name_entry(&f, (uint16_t)(s->fld + 6 * 4), w, name, sizeof(name)), 1);
        CHECK(strcmp(name, "MFUNC") == 0);
        CHECK_INT(w[1], 6);
        CHECK_INT(kb_name_entry(&f, s->kvar, w, name, sizeof(name)), 1);
        CHECK(strcmp(name, "MAXP") == 0);
        CHECK_INT(w[1], s->maxp);
        kb_image_free(&f);
    }
}

/* Segment names from the saved ndtool --segments listings; joined to a carved file only when
 * the load address and page count agree (carved values from the .meta.json files) */
static void test_sys_segnames(void)
{
    kb_disksegs l, m;
    kb_seginfo sg[4];
    cJSON *a;
    const kb_diskseg *ds;

    CHECK_INT(kb_disksegs_load(&l, fixture("disk-segments-l07.txt")), 0);
    CHECK_INT(kb_disksegs_load(&m, fixture("disk-segments-m06.txt")), 0);
    CHECK(strcmp(l.image, "SMD0-L.IMG") == 0);
    ds = kb_disksegs_find(&l, 076);
    CHECK(ds && strcmp(ds->name, "S3XMSGP") == 0 && ds->base == 0120000 && ds->pages == 24);
    ds = kb_disksegs_find(&l, 077);
    CHECK(ds && strcmp(ds->name, "S3XMSGD") == 0);
    ds = kb_disksegs_find(&l, 0122);
    CHECK(ds && strcmp(ds->name, "S3SEVMS") == 0);
    ds = kb_disksegs_find(&l, 0134);
    CHECK(ds && ds->name[0] == '\0');
    ds = kb_disksegs_find(&l, 0136);
    CHECK(ds && ds->name[0] == '\0');
    ds = kb_disksegs_find(&m, 0122);
    CHECK(ds && strcmp(ds->name, "S3SPWRS") == 0);
    ds = kb_disksegs_find(&m, 0123);
    CHECK(ds && strcmp(ds->name, "S3IPWRS") == 0);
    ds = kb_disksegs_find(&m, 0134);
    CHECK(ds && strcmp(ds->name, "XMSGCMD") == 0);
    ds = kb_disksegs_find(&m, 0136);
    CHECK(ds && strcmp(ds->name, "ENCOSE0") == 0);

    /* M06 carved 076-S3XMK: load 102000, 31 pages = disk; 134-SNA3270: load 0, 113 pages,
     * disk 43 pages: not joined */
    memset(sg, 0, sizeof(sg));
    (void)snprintf(sg[0].name, sizeof(sg[0].name), "076-S3XMK");
    sg[0].has_load = 1;
    sg[0].load = 0102000;
    sg[0].words = 31 * 1024;
    (void)snprintf(sg[1].name, sizeof(sg[1].name), "134-SNA3270");
    sg[1].has_load = 1;
    sg[1].load = 0;
    sg[1].words = 113 * 1024;
    (void)snprintf(sg[2].name, sizeof(sg[2].name), "122-S3SEVMS");
    sg[2].has_load = 1;
    sg[2].load = 030000;
    sg[2].words = 52 * 1024;
    a = kb_segment_names(sg, 3, &m);
    CHECK(kb_segment_disk_name(a, "076-S3XMK") &&
          strcmp(kb_segment_disk_name(a, "076-S3XMK"), "S3XMSGP") == 0);
    CHECK(kb_segment_disk_name(a, "122-S3SEVMS") &&
          strcmp(kb_segment_disk_name(a, "122-S3SEVMS"), "S3SPWRS") == 0);
    CHECK(kb_segment_disk_name(a, "134-SNA3270") == NULL);
    /* -v listing: word 6 (SGSTA) read; L07 006 S3FS 062001, 003 S3CP 162000, 001 with no
     * flag column 161000 (ring 1), 032 S3RTACC 000000 */
    ds = kb_disksegs_find(&l, 006);
    CHECK(ds && ds->has_sgsta && ds->sgsta == 0062001 && strcmp(ds->flags, "5OK") == 0);
    ds = kb_disksegs_find(&l, 003);
    CHECK(ds && ds->has_sgsta && ds->sgsta == 0162000);
    ds = kb_disksegs_find(&l, 001);
    CHECK(ds && ds->has_sgsta && ds->sgsta == 0161000 && ds->flags[0] == '\0');
    ds = kb_disksegs_find(&l, 032);
    CHECK(ds && ds->has_sgsta && ds->sgsta == 0 && ds->flags[0] == '\0');
    {
        const cJSON *o = cJSON_GetArrayItem(a, 0), *f; /* M06 076, SGSTA 162000 */
        CHECK(strcmp(cJSON_GetObjectItemCaseSensitive(o, "disk_sgsta")->valuestring,
                     "162000") == 0);
        f = cJSON_GetObjectItemCaseSensitive(o, "disk_sgsta_fields");
        CHECK(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f, "write_permit")));
        CHECK(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f, "read_permit")));
        CHECK(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(f, "fetch_permit")));
        CHECK(cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(f, "written_in_page")));
        CHECK_INT((int)cJSON_GetObjectItemCaseSensitive(f, "ring")->valuedouble, 2);
    }
    cJSON_Delete(a);
    kb_disksegs_free(&l);
    kb_disksegs_free(&m);
}

/* 3COMT ends at the first record whose word 0 is 177777 (COMAB): L07 record 255 at 054073
 * is the last; the service command rule would go on to 054127 */
static void test_sys_comt_end(void)
{
    kb_inputs in;
    kb_image c;
    uint16_t end = 0;
    memset(&in, 0, sizeof(in));
    CHECK_INT(sys_load(&c, "l07", "comtend"), 0);
    CHECK_INT((int)kb_name_table_walk(&in, &c, 0054073, 1, &end), 1);
    CHECK_INT(end, 0054077);
    CHECK_INT((int)kb_name_table_walk(&in, &c, 0054073, 0, &end), 7);
    CHECK_INT(end, 0054127);
    kb_image_free(&c);
}

/* The command dispatcher in 003 and the service command call, read word by word: the check
 * passes on the real words of all three versions, the mask literal is 177400, and one changed
 * word makes it fail. */
static void test_sys_dispatch(void)
{
    static const char *const v[] = {"K05", "L07", "M06"};
    static const char *const fx[] = {"k05", "l07", "m06"};
    size_t i;
    for (i = 0; i < 3; i++)
    {
        kb_image d, s;
        uint16_t mask = 0;
        CHECK_INT(sys_load(&d, fx[i], "dispatch"), 0);
        CHECK_INT(kb_cmd_dispatch_check(&d, v[i], &mask), 1);
        CHECK_INT(mask, 0177400);
        if (i == 0)
        {
            /* K05: the service command call is in 003 too */
            CHECK_INT(kb_svc_dispatch_check(&d, v[i]), 1);
        }
        else
        {
            CHECK_INT(sys_load(&s, fx[i], "svc-call"), 0);
            CHECK_INT(kb_svc_dispatch_check(&s, v[i]), 1);
            /* the call words are not in 003 on L07/M06 */
            CHECK_INT(kb_svc_dispatch_check(&d, v[i]), 0);
            kb_image_free(&s);
        }
        /* JPL I ,B -177 changed: no longer the dispatcher */
        {
            uint32_t k;
            for (k = 0; k < d.count; k++)
            {
                if (d.words[k] == 0135601 && (!d.have || d.have[k]))
                {
                    d.words[k] = 0135600;
                }
            }
        }
        CHECK_INT(kb_cmd_dispatch_check(&d, v[i], &mask), 0);
        kb_image_free(&d);
    }
}

/* What the dispatcher does with 3COMT words 1 and 2 (L07 records: RECOVER, RT, CREATE-FILE) */
static void test_sys_cmdkind(void)
{
    CHECK_INT(kb_command_kind(0, 0070134, 0177400), KB_CMD_ROUTINE);
    CHECK_INT(kb_command_kind(0060227, 0100, 0177400), KB_CMD_MON);
    CHECK_INT(kb_command_kind(0177777, 0046200, 0177400), KB_CMD_FILSYS);
    CHECK_INT(kb_command_kind(0, 0, 0177400), KB_CMD_UNUSED);
    CHECK_INT(kb_command_kind(0060227, 0046200, 0177400), KB_CMD_NONE);
    /* a MON number wins over word 1 = 0, as in the code (051704 before 051715) */
    CHECK_INT(kb_command_kind(0, 0377, 0177400), KB_CMD_MON);
}

/* RT word 16: DUMMY/TIMRT 041616 = page table 10, STSIN/RTERR 045616 = 11 */
static void test_sys_inipr(void)
{
    unsigned pt, apt, ring;
    kb_rt_inipr(0041616, &pt, &apt, &ring);
    CHECK_INT(pt, 010);
    CHECK_INT(apt, 7);
    CHECK_INT(ring, 2);
    kb_rt_inipr(0045616, &pt, &apt, &ring);
    CHECK_INT(pt, 011);
}

static const kb_image *no_segment(void *ctx, unsigned num)
{
    (void)ctx;
    (void)num;
    return NULL;
}

/* L07 RT records 0-4: TIMRT (page table 10) starts in 025-S3IRPIT; DUMMY's start is not in the
 * fixture's 025-S3IRPIT; STSIN and RTERR (page table 11) have no segment here. Commands:
 * RECOVER and CONTINUE (word 1 = 0) are routines in 003. */
static void test_sys_seeds(void)
{
    kb_inputs in;
    kb_sysimages si;
    kb_xseeds xs = {0};
    const kb_xseed *e;
    memset(&in, 0, sizeof(in));
    memset(&si, 0, sizeof(si));
    in.v = kb_version_find("L07");
    CHECK_INT(sys_load(&in.dpit, "l07", "dpit"), 0);
    CHECK_INT(sys_load(&in.rpit, "l07", "rpit"), 0);
    CHECK_INT(sys_load(&si.s003, "l07", "s003"), 0);
    CHECK_INT(sys_load(&si.s071, "l07", "s071"), 0);
    /* the dispatcher words are not in the s003 fixture: commands get no image */
    kb_inputs_link(&in);
    si.s003.id = 8;
    kb_system_seeds(&in, &si, NULL, no_segment, NULL, &xs);
    e = kb_xseeds_find(&xs, 'R', 4);
    CHECK(e && e->img == &in.rpit && e->addr == 0043526 && e->pt == 010);
    e = kb_xseeds_find(&xs, 'R', 0);
    CHECK(e && e->img == NULL && e->why && strstr(e->why, "not in any image"));
    e = kb_xseeds_find(&xs, 'R', 1);
    CHECK(e && e->img == NULL && e->why && strstr(e->why, "no carved image"));
    e = kb_xseeds_find(&xs, 'C', 0);
    CHECK(e && e->img == NULL && e->why && strstr(e->why, "dispatcher words"));
    kb_xseeds_free(&xs);
    kb_image_free(&si.s003);
    /* with the dispatcher words and RECOVER's first word: RECOVER and CONTINUE are entries;
     * CONTINUE's routine 070530 is not a word of the fixture */
    CHECK_INT(sys_load(&si.s003, "l07", "s003cmd"), 0);
    si.s003.id = 8;
    kb_system_seeds(&in, &si, NULL, no_segment, NULL, &xs);
    e = kb_xseeds_find(&xs, 'C', 0);
    CHECK(e && e->addr == 0070134 && e->img == &si.s003 && e->view == &si.s003 && e->pt == 011 &&
          e->level == 1);
    e = kb_xseeds_find(&xs, 'C', 1);
    CHECK(e && e->addr == 0070530 && e->img == NULL && e->why &&
          strstr(e->why, "not a word of the segment"));
    kb_xseeds_free(&xs);
    kb_image_free(&in.dpit);
    kb_image_free(&in.rpit);
    kb_image_free(&si.s003);
    kb_image_free(&si.s071);
}

static const ptest_case cases[] = {
    {"kb_sys_dispatch", test_sys_dispatch},
    {"kb_sys_cmdkind", test_sys_cmdkind},
    {"kb_sys_inipr", test_sys_inipr},
    {"kb_sys_seeds", test_sys_seeds},
    {"kb_classify", test_classify},
    {"kb_rtext_l07", test_rtext_l07},
    {"kb_routes", test_routes},
    {"kb_class", test_class},
    {"kb_rpit_image", test_rpit_image},
    {"kb_yaml", test_yaml},
    {"kb_irq_l07", test_irq_l07},
    {"kb_irq_k05_pairs", test_irq_k05_pairs},
    {"kb_sys_rt", test_sys_rt},
    {"kb_sys_devices", test_sys_devices},
    {"kb_sys_commands", test_sys_commands},
    {"kb_sys_errors", test_sys_errors},
    {"kb_sys_fields", test_sys_fields},
    {"kb_sys_segnames", test_sys_segnames},
    {"kb_sys_comt_end", test_sys_comt_end},
    {NULL, NULL},
};

int main(int argc, char **argv)
{
    const char *filter = argc > 1 ? argv[1] : NULL;
    int ran = 0, failed = 0;
    const ptest_case *c;

    for (c = cases; c->name; c++)
    {
        if (filter && !strstr(c->name, filter))
        {
            continue;
        }
        ptest_failed_checks = 0;
        c->fn();
        ran++;
        if (ptest_failed_checks)
        {
            failed++;
            printf("FAIL %s\n", c->name);
        }
    }
    printf("%d cases, %d passed, %d failed\n", ran, ran - failed, failed);
    return failed ? 1 : 0;
}
