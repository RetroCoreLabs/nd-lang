/*
 * test_lists.c - the lists of real domain files cannot hide a case.
 *
 * tests/ndlink/whole and tests/ndlink/order hold real domain files (NAME.packed) and a
 * LIST each; the oracle cases (test_oracle.c) link what a LIVE line of a LIST names and
 * compare the whole file. A line that starts with "#" is a comment. So a case could be
 * taken out of the test by commenting its line out - and three were, in the round the
 * corpus programs came in, to keep the test green while ndlink did not write those
 * domains like the real linker (the mark of the list routine, linkinfo.c lit_list).
 *
 * These cases go the other way round: they read the FOLDERS, and every NAME.packed there
 * must be named by a live line of the LIST of its folder. A golden file without a live
 * line fails the case by name. They need nothing outside the repository, so they are in
 * the part of the tests that always runs (ndlink_unit).
 */
#include <stdlib.h>

#include "covered.h"
#include "ntest.h"

struct folder_check
{
    const uint8_t *list;
    size_t list_len;
    const char *folder;
    unsigned files;
    unsigned missing;
};

static void packed_file_has_a_line(void *ctx, const char *name)
{
    struct folder_check *c = (struct folder_check *)ctx;
    c->files++;
    if (!covered_live_line((const char *)c->list, c->list_len, NULL, 0, name))
    {
        printf("    tests/ndlink/%s/%s.packed: no live line of tests/ndlink/%s/LIST names "
               "it (a line that starts with # does not count)\n",
               c->folder, name, c->folder);
        c->missing++;
    }
}

/* Every NAME.packed of tests/ndlink/`folder` is the first word of a live line of the LIST
 * there; `least` is the number of golden files the folder had when this was written (the
 * folders only grow). */
static void folder_is_covered(const char *folder, unsigned least)
{
    char path[1200];
    struct folder_check c;
    int n;

    memset(&c, 0, sizeof c);
    c.folder = folder;
    snprintf(path, sizeof path, "%s/LIST", folder);
    c.list = ntest_read_data(path, &c.list_len);
    CHECK(c.list != NULL);
    if (c.list == NULL)
    {
        return;
    }
    snprintf(path, sizeof path, "%s/%s", NDLINK_TEST_DATA_DIR, folder);
    n = covered_each_file(path, ".packed", packed_file_has_a_line, &c);
    CHECK(n >= 0);
    CHECK(c.files >= least);
    CHECK_HEX(c.missing, 0);
    free((void *)c.list);
}

static void whole_folder_is_covered(void)
{
    folder_is_covered("whole", 205);
}
static void order_folder_is_covered(void)
{
    folder_is_covered("order", 29);
}
static void sintran_folder_is_covered(void)
{
    folder_is_covered("sintran", 3);
}

/* The helper itself: a commented line is no line, a path counts by its last part, the
 * keyword and the word number are kept to. */
static void a_commented_line_names_nothing(void)
{
    static const char list[] = "# CHATARR none CHATARR\n"
                               "#   CHATVT planc CHATVT\n"
                               "CHATKT planc CHATKT\r\n"
                               "link LKA planc ndlink/order/LK02 ndlink/order/LK03\n"
                               "#link CHAT xmp+planc corpus/CHAT\n"
                               "be/BE06 a written difference\n"
                               "open CHAT BUGS.md C8: six instructions\n";
    size_t n = sizeof list - 1;

    CHECK(covered_live_line(list, n, NULL, 0, "CHATKT") == 1);
    CHECK(covered_live_line(list, n, NULL, 0, "CHATARR") == 0);
    CHECK(covered_live_line(list, n, NULL, 0, "CHATVT") == 0);
    CHECK(covered_live_line(list, n, NULL, 0, "CHAT") == 0); /* not a part of a name */
    CHECK(covered_live_line(list, n, "link", 1, "LKA") == 1);
    CHECK(covered_live_line(list, n, "link", 1, "CHAT") == 0); /* commented out        */
    CHECK(covered_live_line(list, n, "open", 1, "CHAT") == 1);
    CHECK(covered_live_line(list, n, "link", 1, "LK02") == 0); /* word 3, not word 1   */
    CHECK(covered_live_line(list, n, NULL, 0, "BE06") == 1);   /* "be/BE06"            */
    CHECK(covered_live_line(list, n, NULL, 0, "be") == 0);
}

const ntest_case lists_cases[] = {
    {"a line that is commented out names nothing", a_commented_line_names_nothing},
    {"every packed real domain of tests/ndlink/whole has a live line in its LIST",
     whole_folder_is_covered},
    {"every packed real domain of tests/ndlink/order has a live line in its LIST",
     order_folder_is_covered},
    {"every packed real domain of tests/ndlink/sintran has a live line in its LIST",
     sintran_folder_is_covered},
    {NULL, NULL}};
