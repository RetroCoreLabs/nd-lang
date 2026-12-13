/*
 * covered.h - no real domain file may drop out of a test without a word.
 *
 * The tests that compare whole domain files read LISTS (tests/ndlink/whole/LIST,
 * tests/ndlink/order/LIST, tests/bytes/DOMAINS), and a line of a list that starts with "#"
 * is a comment. That made it possible to take a case out of a test by putting a "#" in
 * front of its line: three domains that ndlink did not write like the real linker were
 * once left out of ndlink_oracle that way, and the test stayed green.
 *
 * The real domain files themselves say which cases there are: every NAME.packed (and
 * NAME.real-domain) in the folders of the golden files is a case. The helpers here let a
 * test go through the FILES of a folder and ask its list for each name, so that a file
 * no live line names makes the test fail, by name. To take a case out, its golden file
 * has to be deleted - which shows in the folder and in the history - or the case stays in
 * the test and is red.
 *
 * <dirent.h> is POSIX, not C99; it is there on every system these tests are built on
 * (Linux, and MinGW on Windows).
 */
#ifndef NDLINK_TESTS_COVERED_H
#define NDLINK_TESTS_COVERED_H

#include <dirent.h>
#include <stddef.h>
#include <string.h>

/*
 * Call each(ctx, name) for every file of the folder `dir` whose name ends with `suffix`;
 * `name` is the file name without the suffix. Returns how many there were, or -1 if the
 * folder cannot be read.
 */
static int covered_each_file(const char *dir, const char *suffix,
                             void (*each)(void *ctx, const char *name), void *ctx)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    size_t sl = strlen(suffix);
    int n = 0;

    if (d == NULL)
    {
        return -1;
    }
    while ((e = readdir(d)) != NULL)
    {
        char name[256];
        size_t len = strlen(e->d_name);
        if (len <= sl || len - sl >= sizeof name || strcmp(e->d_name + len - sl, suffix) != 0)
        {
            continue;
        }
        memcpy(name, e->d_name, len - sl);
        name[len - sl] = '\0';
        each(ctx, name);
        n++;
    }
    closedir(d);
    return n;
}

/*
 * Does a LIVE line of the list `text` (`len` bytes) name `name`? A live line is one whose
 * first character is not '#'. The words of a line are parted by spaces; `first_word` says
 * which word must be the name, counted from 0. If `keyword` is not NULL the line must
 * start with that word (it is word 0). For a word that is a path ("be/BE06") the part
 * after the last '/' is compared.
 */
static int covered_live_line(const char *text, size_t len, const char *keyword, unsigned first_word,
                             const char *name)
{
    size_t pos = 0;
    size_t nl = strlen(name);

    while (pos < len)
    {
        size_t start = pos;
        size_t end;
        size_t p;
        size_t w0;
        unsigned word = 0;

        while (pos < len && text[pos] != '\n')
        {
            pos++;
        }
        end = pos;
        pos++;
        if (end > start && text[end - 1] == '\r')
        {
            end--;
        }
        if (start == end || text[start] == '#')
        {
            continue;
        }
        if (keyword != NULL)
        {
            size_t kl = strlen(keyword);
            if (end - start <= kl || strncmp(text + start, keyword, kl) != 0 ||
                text[start + kl] != ' ')
            {
                continue;
            }
        }
        p = start;
        for (;;)
        {
            while (p < end && text[p] == ' ')
            {
                p++;
            }
            if (p >= end)
            {
                break;
            }
            w0 = p;
            while (p < end && text[p] != ' ')
            {
                p++;
            }
            if (word == first_word)
            {
                size_t b = p;
                while (b > w0 && text[b - 1] != '/')
                {
                    b--;
                }
                if (p - b == nl && strncmp(text + b, name, nl) == 0)
                {
                    return 1;
                }
                break;
            }
            word++;
        }
    }
    return 0;
}

#endif /* NDLINK_TESTS_COVERED_H */
