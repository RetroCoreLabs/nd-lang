/*
 * planc_lint.c - the planc --lint command.
 *
 *     planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...
 *
 * Runs the front end on every FILE and prints each diagnostic as
 *
 *     file:line:column: error|warning: text [id]
 *
 * A diagnostic that carries the text of the real compiler is printed with that text
 * exactly as the front end library gives it. After the diagnostics of the front end
 * come the lint rules (ids L001...), which are described in docs/tools/lint-rules.md.
 *
 *   -I DIR            a directory to look for $INCLUDE files in. May be given more
 *                     than once. The directory of the source itself is always looked
 *                     in first. How a name after $INCLUDE becomes a host file name is
 *                     said at tool_include_file_name in lint.h.
 *   --target 100|500  what $TARGET-MACHINE gives (default 500).
 *   --format json     prints ONE JSON array for all files, each entry an object with
 *                     file, line, column, endLine, endColumn, severity ("error" or
 *                     "warning"), id, text and fromCompiler (true or false). Lines and
 *                     columns are 1-based and count bytes; the end is the position
 *                     just after the last character.
 *
 * Exit status: 0 no errors, 1 at least one error, 2 a file could not be read or the
 * arguments were wrong. A file that cannot be read does not stop the others.
 *
 * main() is in src/driver/planc.c (planc --lint); everything else is here so that the unit
 * tests can call it.
 *
 * WHERE THIS IS NOT THE COMPILER, on purpose:
 *   - no limit on chained ILLEGAL CHARACTER errors: every malformed token is printed,
 *     where planc and the real PLANC-500 G go quiet after the fourth (lint_analyse in
 *     lint.c has the decision and its evidence);
 *   - a missing $INCLUDE file is one error (F1003) and the rest of the source is still
 *     checked; the real compiler stops there (probe PRE05);
 *   - --target only says what $TARGET-MACHINE gives and which messages depend on it.
 *     The sizes stay the ND-500's (planc_options.data_layout is not set).
 * There is no option to get the compiler's behaviour back: for that, run planc.
 *
 * The text line format "file:line:column: severity: text [id]" and the JSON field
 * names are written down in docs/tools/lint-rules.md and checked by the unit tests
 * (tests/tools/test_lint.c), so they change in all three places or not at all. (The
 * VS Code extension does not read this output; it talks to the language server.)
 */
#include "lint.h"

#include <stdlib.h>
#include <string.h>

static const char usage[] =
    "usage: planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...\n";

int planc_lint_run(int argc, char **argv, sbuf *out, sbuf *err)
{
    tool_files dirs; /* only its directory list is used: the -I directories */
    lint_findings all;
    const char **paths;
    size_t npaths = 0;
    size_t p;
    size_t i;
    int target = 0;
    int json = 0;
    int a;
    int status = 0;
    int options_done = 0;

    tool_files_init(&dirs);
    lint_findings_init(&all);
    paths = (const char **)malloc((size_t)(argc > 0 ? argc : 1) * sizeof *paths);
    if (paths == NULL)
    {
        sbuf_adds(err, "planc --lint: out of memory\n");
        return 2;
    }

    for (a = 1; a < argc; a++)
    {
        const char *arg = argv[a];

        if (options_done || arg[0] != '-' || arg[1] == 0)
        {
            paths[npaths++] = arg;
        }
        else if (strcmp(arg, "--") == 0)
        {
            options_done = 1; /* what follows are file names, whatever they look like */
        }
        else if (strcmp(arg, "-I") == 0 && a + 1 < argc)
        {
            tool_files_add_dir(&dirs, argv[++a]);
        }
        else if (strncmp(arg, "-I", 2) == 0 && arg[2] != 0)
        {
            tool_files_add_dir(&dirs, arg + 2); /* -IDIR in one word */
        }
        else if (strcmp(arg, "--target") == 0 && a + 1 < argc &&
                 (strcmp(argv[a + 1], "100") == 0 || strcmp(argv[a + 1], "500") == 0))
        {
            /* the value is "100" or "500": checked in the test above */
            target = (strcmp(argv[++a], "100") == 0) ? 100 : 500;
        }
        else if (strcmp(arg, "--format") == 0 && a + 1 < argc &&
                 (strcmp(argv[a + 1], "text") == 0 || strcmp(argv[a + 1], "json") == 0))
        {
            json = strcmp(argv[++a], "json") == 0;
        }
        else
        {
            sbuf_adds(err, usage);
            status = 2;
            goto done;
        }
    }
    if (npaths == 0)
    {
        sbuf_adds(err, usage);
        status = 2;
        goto done;
    }

    for (p = 0; p < npaths; p++)
    {
        tool_files files;
        char dir[1024];
        char *text;
        size_t len = 0;
        size_t d;

        text = tool_read_file(paths[p], &len);
        if (text == NULL)
        {
            sbuf_addf(err, "planc --lint: cannot read %s\n", paths[p]);
            status = 2;
            continue;
        }
        /* Where $INCLUDE files are looked for: beside the source, then the -I
         * directories in the order they were given. */
        /* `dir` holds 1023 bytes; tool_dir_of cuts a longer directory without a word,
         * and the include files beside such a source are then not found. Not a limit
         * of PLANC or of SINTRAN - only of this buffer. */
        tool_files_init(&files);
        tool_dir_of(paths[p], dir, sizeof dir);
        tool_files_add_dir(&files, dir);
        for (d = 0; d < dirs.ndirs; d++)
        {
            tool_files_add_dir(&files, dirs.dirs[d]);
        }
        if (!lint_analyse(paths[p], text, len, &files, target, &all))
        {
            sbuf_adds(err, "planc --lint: out of memory\n");
            status = 2;
        }
        tool_files_free(&files);
        free(text);
    }

    if (json)
    {
        sbuf_addc(out, '[');
    }
    for (i = 0; i < all.n; i++)
    {
        const lint_finding *f = &all.v[i];
        const char *sev = f->severity == PLANC_SEV_ERROR ? "error" : "warning";

        if (f->severity == PLANC_SEV_ERROR && status == 0)
        {
            status = 1;
        }
        if (!json)
        {
            sbuf_addf(out, "%s:%lu:%lu: %s: %s [%s]\n", f->file, (unsigned long)f->line,
                      (unsigned long)f->column, sev, f->text, f->id);
            continue;
        }
        sbuf_adds(out, i ? ",\n " : "\n ");
        sbuf_adds(out, "{\"file\":");
        json_write_cstring(out, f->file);
        sbuf_addf(out, ",\"line\":%lu,\"column\":%lu,\"endLine\":%lu,\"endColumn\":%lu",
                  (unsigned long)f->line, (unsigned long)f->column, (unsigned long)f->end_line,
                  (unsigned long)f->end_column);
        sbuf_addf(out, ",\"severity\":\"%s\",\"id\":", sev);
        json_write_cstring(out, f->id);
        sbuf_adds(out, ",\"text\":");
        json_write_cstring(out, f->text);
        sbuf_addf(out, ",\"fromCompiler\":%s}", f->from_compiler ? "true" : "false");
    }
    if (json)
    {
        sbuf_adds(out, all.n ? "\n]\n" : "]\n");
    }
    if (out->failed)
    {
        sbuf_adds(err, "planc --lint: out of memory\n");
        status = 2;
    }

done:
    free(paths);
    lint_findings_free(&all);
    tool_files_free(&dirs);
    return status;
}
