/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* main.c - the npl program, the NPL compiler on the command line and in the editor:
 *   npl [--messages=classic|modern|json] [--list=OUT.list] [--map=OUT.map] IN.npl [OUT.mac [OUT.diag [OUT.map]]]
 *       (IN.npl - means standard input; with no OUT.mac the MAC text goes to standard output and the messages to standard error)
 *   npl --tokens IN.npl  the tokens of the lexer as JSON, nothing compiled
 *   npl --list-errors
 *   npl --help           the usage text on standard output, exit 0
 *   npl --grammar       the words of NPL as JSON, from the compiler's own tables (for the editor colouring)
 *   npl --lsp            the editor mode: the language server on standard input and output (src/npl_lsp)
 * Writes the MAC text to OUT.mac (or standard output) and the console text to OUT.diag (or
 * standard error). Files are written in binary mode, so the text is the same on every host.
 *
 * --messages chooses the form of the console text (the MAC text is the same in every form):
 *   classic  the text of the real compiler NPL-1896D, byte for byte. This is the default and the form the tests compare.
 *   modern   one line per message: file:line:col: error: plain words [code; NPL-1896D: the real text], and "n errors".
 *            The shape of gcc output, so an editor (VS Code problem matcher) and make-style tools can read it.
 *   json     a JSON array, one object per message, with the code, the severity, the range, both texts: for the editor
 *            extension and for other tools.
 * --list=FILE writes the listing, the second file of the real compiler's @DEV (NAME.LIST): the source lines with each
 *   message after the line where it was found.
 * --list-errors prints the table of messages: code, text of the real compiler, plain text. */
#include "npl.h"
#include "npl_lsp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    FORM_CLASSIC,
    FORM_MODERN,
    FORM_JSON
};

static void json_string(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++)
    {
        unsigned char ch = (unsigned char)*s;
        if (ch == '"' || ch == '\\')
        {
            fputc('\\', f);
            fputc(ch, f);
        }
        else if (ch < 0x20)
        {
            fprintf(f, "\\u%04x", ch);
        }
        else
        {
            fputc(ch, f);
        }
    }
    fputc('"', f);
}

static void write_json(FILE *f, const char *file, const npl_result *res)
{
    fputs("[\n", f);
    for (size_t i = 0; i < res->ndiags; i++)
    {
        const npl_diag *d = &res->diags[i];
        fputs("  {\"file\": ", f);
        json_string(f, file);
        fprintf(f, ", \"severity\": \"%s\"",
                d->severity == NPL_DIAG_ERROR     ? "error"
                : d->severity == NPL_DIAG_WARNING ? "warning"
                                                  : "note");
        fputs(", \"code\": ", f);
        json_string(f, d->code);
        fprintf(f, ", \"line\": %d, \"column\": %d, \"endLine\": %d, \"endColumn\": %d", d->line,
                d->col, d->end_line, d->end_col);
        fputs(", \"message\": ", f);
        json_string(f, d->message);
        fputs(", \"classic\": ", f);
        json_string(f, d->classic);
        fputs(", \"routine\": ", f);
        json_string(f, d->routine);
        fputs(", \"element\": ", f);
        json_string(f, d->element);
        fputs(i + 1 < res->ndiags ? "},\n" : "}\n", f);
    }
    fputs("]\n", f);
}

static void list_errors(void)
{
    for (size_t i = 0; i < npl_error_count(); i++)
    {
        npl_error_info e;
        npl_error_info_at(i, &e);
        printf("%s\t%s\t%s\n", e.code, e.classic, e.plain);
    }
}

/* The usage text: on standard output for --help, on standard error when no file name is given. */
static void usage(FILE *f)
{
    fputs("usage: npl [--messages=classic|modern|json] [--list=OUT.list] [--map=OUT.map] IN.npl\n"
          "           [OUT.mac [OUT.diag [OUT.map]]]\n"
          "       (IN.npl - is standard input; with no OUT.mac the MAC text goes to standard\n"
          "       output and the messages to standard error)\n"
          "       npl --tokens IN.npl    the tokens of the lexer as JSON, nothing compiled\n"
          "       npl --list-errors      the table of messages: code, real text, plain text\n"
          "       npl --grammar          the words of NPL as JSON\n"
          "       npl --lsp              the language server on standard input and output\n"
          "       npl --help             this text\n",
          f);
}

int main(int argc, char **argv)
{
    FILE *f;
    char *buf = NULL;
    size_t n = 0, cap = 0, r;
    npl_result res;
    npl_options opt;
    const char *av[8];
    int ac = 0, form = FORM_CLASSIC;
    const char *list_file = NULL; /* --list=FILE: the listing, as the real compiler's NAME.LIST */
    const char *map_file =
        NULL; /* --map=FILE: the line map, the fourth file name of the old form, with the messages left on standard error */
    int tokens = 0; /* --tokens: print the tokens of the lexer as JSON and compile nothing */
    memset(&opt, 0, sizeof opt);
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h"))
        {
            usage(stdout);
            return 0;
        }
        else if (!strcmp(argv[i], "--list-errors"))
        {
            list_errors();
            return 0;
        }
        else if (!strcmp(argv[i], "--lsp"))
        {
            return npl_lsp_serve();
        }
        else if (!strcmp(argv[i], "--grammar"))
        {
            char *g = npl_grammar_json();
            fputs(g, stdout);
            free(g);
            return 0;
        }
        else if (!strcmp(argv[i], "--tokens"))
        {
            tokens = 1;
        }
        else if (!strcmp(argv[i], "--messages=classic"))
        {
            form = FORM_CLASSIC;
        }
        else if (!strcmp(argv[i], "--messages=modern"))
        {
            form = FORM_MODERN;
        }
        else if (!strcmp(argv[i], "--messages=json"))
        {
            form = FORM_JSON;
        }
        else if (!strncmp(argv[i], "--list=", 7) && argv[i][7])
        {
            list_file = argv[i] + 7;
        }
        else if (!strncmp(argv[i], "--map=", 6) && argv[i][6])
        {
            map_file = argv[i] + 6;
        }
        else if (!strncmp(argv[i], "--", 2) && argv[i][2])
        {
            fprintf(stderr, "npl: unknown option %s\n", argv[i]);
            return 2;
        }
        else if (ac < 8)
        {
            av[ac++] = argv[i];
        }
    }
    if (ac < 1)
    {
        usage(stderr);
        return 2;
    }
    /* the name - is standard input: the program then needs no file system (the WebAssembly build reads, writes and reports through
     * standard input, output and error alone) */
    f = strcmp(av[0], "-") == 0 ? stdin : fopen(av[0], "rb");
    if (!f)
    {
        perror(av[0]);
        return 2;
    }
    for (;;)
    {
        if (n + 4096 > cap)
        {
            size_t ncap = cap ? cap * 2 : 65536;
            char *nbuf = (char *)realloc(buf, ncap);
            if (!nbuf)
            {
                fprintf(stderr, "npl: out of memory reading %s\n", av[0]);
                free(buf);
                return 2;
            }
            buf = nbuf;
            cap = ncap;
        }
        r = fread(buf + n, 1, cap - n, f);
        if (r == 0)
        {
            break;
        }
        n += r;
    }
    if (f != stdin)
    {
        fclose(f);
    }
    if (tokens)
    {
        char *t = npl_tokens_json(buf ? buf : "", n);
        fputs(t, stdout);
        free(t);
        free(buf);
        return 0;
    }
    opt.modern_messages = form == FORM_MODERN;
    opt.file_name = av[0];
    if (npl_compile_ex(buf ? buf : "", n, &opt, &res) < 0)
    {
        fprintf(stderr, "npl: out of memory compiling %s\n", av[0]);
        free(buf);
        return 2;
    }
    if (ac > 1)
    {
        f = fopen(av[1], "wb");
        if (!f)
        {
            perror(av[1]);
            return 2;
        }
        fwrite(res.mac, 1, res.mac_len, f);
        fclose(f);
    }
    else
    {
        fwrite(res.mac, 1, res.mac_len, stdout);
    }
    if (ac > 2)
    {
        f = fopen(av[2], "wb");
    }
    else
    {
        f = stderr;
    }
    if (!f)
    {
        perror(av[2]);
        return 2;
    }
    if (form == FORM_JSON)
    {
        write_json(f, av[0], &res);
    }
    else
    {
        fwrite(res.diag, 1, res.diag_len, f);
    }
    if (ac > 2)
    {
        fclose(f);
    }
    if (ac > 3 || map_file)
    {
        f = fopen(ac > 3 ? av[3] : map_file, "wb");
        if (f)
        {
            for (size_t i = 0; i < res.nlinemap; i++)
            {
                fprintf(f, "%d\n", res.linemap[i]);
            }
            fclose(f);
        }
    }
    if (list_file)
    {
        f = fopen(list_file, "wb");
        if (!f)
        {
            perror(list_file);
            return 2;
        }
        fwrite(res.list, 1, res.list_len, f);
        fclose(f);
    }
    npl_result_free(&res);
    free(buf);
    return res.errors ? 1 : 0;
}
