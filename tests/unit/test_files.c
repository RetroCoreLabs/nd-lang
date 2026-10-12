/*
 * test_files.c - reading test data, and the $INCLUDE look-up the tests give the front end.
 */
#include "ptest.h"
#include "planc.h"

#include <ctype.h>
#include <stdlib.h>

char *test_read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)n + 1);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (buf) {
        buf[n] = 0;
        *len = (size_t)n;
    }
    return buf;
}

/* Turns a SINTRAN file name as written after $INCLUDE into a host file name and reads it
 * from the directory given as `user`:
 *     (TCP-IP)SLIB:IMPT   ->  SLIB.IMPT      the "(user)" part is dropped
 *     XMP-B02:DEFS        ->  XMP-B02.DEFS
 *     SCREEN              ->  SCREEN.SYMB    the default type is SYMB (RM 10695)
 * Letters are upper-cased, as SINTRAN does.
 *
 * Must stay in step with find_include() in src/driver/plancc.c, which turns a name the
 * same way for the compiler (there with a list of -I directories). If the two differ, a
 * source can pass the tests and fail in the compiler, or the other way round.
 *
 * Differences from SINTRAN that the tests live with: the "(user)" part is dropped, so
 * every file is looked for in the one directory given - there is no "own user first, then
 * SYSTEM". The front end asks for the names file of MONITOR_CALL through this function
 * too, as "(SYSTEM)MON-CALL-NAMES:DATA", which becomes MON-CALL-NAMES.DATA in `user`
 * (docs/measurements/backend-2026-10-11.md 1.19).
 *
 * A file that is not there gives NULL; the front end then reports an error of its own and
 * reads on (the real compiler stops with a SINTRAN error, probe PRE05). */
planc_source *test_include(void *user, const char *name)
{
    const char *dir = user;
    char file[300], path[1400];
    size_t n = 0, len;
    int has_type = 0;
    char *text;
    planc_source *src;

    if (name[0] == '(') {
        const char *close = strchr(name, ')');
        if (close)
            name = close + 1;
    }
    for (; *name && n < sizeof file - 6; name++) {
        if (*name == ':') {
            file[n++] = '.';
            has_type = 1;
        } else
            file[n++] = (char)toupper((unsigned char)*name);
    }
    file[n] = 0;
    if (!has_type)
        strcat(file, ".SYMB");
    snprintf(path, sizeof path, "%s/%s", dir, file);
    text = test_read_file(path, &len);
    if (!text)
        return NULL;
    src = planc_source_from_buffer(file, text, len);
    free(text);
    return src;
}
