/*
 * grammar.c - planc_grammar_json: the words of PLANC as JSON, for "planc --grammar".
 *
 * Everything comes from the tables the lexer itself uses, so that the colouring grammar
 * of the editor (vscode/syntaxes/planc.tmLanguage.json, whose word rules are generated
 * from this output by vscode/scripts/gen-grammar.js) cannot call a word something the
 * compiler does not:
 *   keywords        kw_names of lexer.c, the reserved words of RM 3389-3407;
 *   operators       op_names of lexer.c that are not letters: the punctuation runs the
 *                   lexer takes as operators;
 *   wordOperators   op_names of lexer.c that are letters (ABS ... IN): predeclared names,
 *                   not reserved words (planc.h, the comment at planc_op);
 *   commands        the compiler commands of lexer.c ($IF, $INCLUDE, ...), with the
 *                   machine a command is not known on.
 * Case does not count in PLANC words ("caseSensitive": false).
 *
 *   messages        the table of messages (messages.c, plan C16): the fixed code, the form of
 *                   the real compiler's text and a plain sentence.
 *
 * LIMIT: the texts of the messages are still written where each message is made; the table
 * lists them (plan C16 is not done).
 */
#include "planc.h"

#include <stdlib.h>
#include <string.h>

typedef struct
{
    char *p;
    size_t len;
    size_t cap;
    int failed;
} gbuf;

static void add(gbuf *b, const char *s)
{
    size_t n = strlen(s);
    if (b->failed)
    {
        return;
    }
    if (b->len + n + 1 > b->cap)
    {
        size_t cap = (b->len + n + 1) * 2;
        char *np = (char *)realloc(b->p, cap);
        if (np == NULL)
        {
            b->failed = 1;
            return;
        }
        b->p = np;
        b->cap = cap;
    }
    memcpy(b->p + b->len, s, n + 1);
    b->len += n;
}

/* A JSON string. The words of the tables are printable ASCII; '"' and '\' are escaped
 * all the same. */
static void add_string(gbuf *b, const char *s)
{
    char one[2] = {0, 0};
    add(b, "\"");
    for (; *s; s++)
    {
        if (*s == '"' || *s == '\\')
        {
            add(b, "\\");
        }
        one[0] = *s;
        add(b, one);
    }
    add(b, "\"");
}

static int is_word(const char *s)
{
    return (s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z');
}

/* The operators that are words (want_words 1) or not (0), as a JSON list. */
static void add_operators(gbuf *b, int want_words)
{
    int i;
    int first = 1;
    add(b, "[");
    for (i = 1; i < PLANC_OP_COUNT; i++)
    {
        const char *name = planc_op_name((planc_op)i);
        if (name[0] == 0 || is_word(name) != want_words)
        {
            continue;
        }
        add(b, first ? "" : ", ");
        add_string(b, name);
        first = 0;
    }
    add(b, "]");
}

char *planc_grammar_json(void)
{
    gbuf b = {NULL, 0, 0, 0};
    const char *name;
    size_t i;
    int k;
    int not_on;

    add(&b, "{\n  \"language\": \"planc\",\n  \"caseSensitive\": false,\n  \"keywords\": [");
    for (k = 1; k < PLANC_KW_COUNT; k++)
    {
        add(&b, k > 1 ? ", " : "");
        add_string(&b, planc_keyword_name((planc_keyword)k));
    }
    add(&b, "],\n  \"operators\": ");
    add_operators(&b, 0);
    add(&b, ",\n  \"wordOperators\": ");
    add_operators(&b, 1);
    add(&b, ",\n  \"commands\": [");
    for (i = 0; (name = planc_command_name(i, &not_on)) != NULL; i++)
    {
        add(&b, i ? ",\n    " : "\n    ");
        add(&b, "{\"text\": ");
        add_string(&b, name);
        add(&b, not_on == 100 ? ", \"notOn\": 100}" : not_on == 500 ? ", \"notOn\": 500}" : "}");
    }
    add(&b, "\n  ],\n  \"messages\": [");
    {
        size_t n;
        size_t m;
        const planc_message *tab = planc_messages(&n);
        for (m = 0; m < n; m++)
        {
            add(&b, m ? ",\n    " : "\n    ");
            add(&b, "{\"code\": ");
            add_string(&b, tab[m].code);
            add(&b, ", \"real\": ");
            add_string(&b, tab[m].real);
            add(&b, ", \"plain\": ");
            add_string(&b, tab[m].plain);
            add(&b, "}");
        }
    }
    add(&b, "\n  ]\n}\n");
    if (b.failed)
    {
        free(b.p);
        return NULL;
    }
    return b.p;
}
