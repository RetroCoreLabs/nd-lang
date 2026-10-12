/*
 * test_files.c - reading test data, and the $INCLUDE look-up the tests give the front end.
 */
#include "ptest.h"
#include "planc.h"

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

/* The $INCLUDE look-up of the unit tests: planc_include_find of the front-end library
 * (src/fe/planc.h) with the one directory given as `user` - the same function the
 * compiler driver, the linter and the language server use (BUGS.md A12, closed
 * 2026-10-12; this file used to have its own copy of the name mapping).
 *     (TCP-IP)SLIB:IMPT   ->  DIR/TCP-IP/SLIB.IMPT, then DIR/SLIB.IMPT
 *     XMP-B02:DEFS        ->  DIR/XMP-B02.DEFS, then DIR/SYSTEM/XMP-B02.DEFS
 *     SCREEN              ->  ... SCREEN.SYMB    the default type is SYMB (RM 10695)
 * The front end asks for the names file of MONITOR_CALL through this function too, as
 * "(SYSTEM)MON-CALL-NAMES:DATA" (docs/measurements/backend-2026-10-11.md 1.19).
 *
 * A file that is not there gives NULL; the front end then reports an error of its own and
 * reads on (the real compiler stops with a SINTRAN error, probe PRE05). */
static char *read_for_include(void *ctx, const char *path, size_t *len)
{
    (void)ctx;
    return test_read_file(path, len);
}

planc_source *test_include(void *user, const char *name)
{
    const char *dir = user;
    return planc_include_find(name, (const char *const *)&dir, 1, read_for_include, NULL, NULL,
                              0);
}
