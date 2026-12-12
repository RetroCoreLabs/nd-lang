/*
 * kb_yaml.c - a narrow reader for the MON call YAMLs (NDInsight Developer/MON/calls).
 *
 * Only what the browser shows is read: the top-level keys octal, name, short_names,
 * description and parameters (a list of maps; their keys name, type, io, description).
 * Scalar forms read: plain (with indented continuation lines), 'single quoted',
 * "double quoted" (escapes \n \t \" \\), and the block forms |, |-, >, >-. A list is
 * "- item" lines or [] / [a, b]. Any other form is not guessed at: the field is left out
 * and a warning names it.
 */
#include "kb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    char **l; /* lines, without the newline */
    int n;
} lines_t;

static int indent_of(const char *s)
{
    int i = 0;
    while (s[i] == ' ')
    {
        i++;
    }
    return i;
}

static int blank(const char *s)
{
    return s[indent_of(s)] == '\0';
}

/* A growing string. */
typedef struct
{
    char *s;
    size_t n, cap;
} sbuf;

static void sb_add(sbuf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap)
    {
        size_t nc = (b->n + n + 1) * 2;
        char *ns = realloc(b->s, nc);
        if (!ns)
        {
            return;
        }
        b->s = ns;
        b->cap = nc;
    }
    memcpy(b->s + b->n, s, n);
    b->n += n;
    b->s[b->n] = '\0';
}

static void sb_trim_newlines(sbuf *b)
{
    while (b->n && b->s[b->n - 1] == '\n')
    {
        b->s[--b->n] = '\0';
    }
}

/* Read a scalar that starts at text v (after "key: ") on line *i; the key is at column
 * kind. Continuation lines are those after *i with indent > kind. *i is left on the last
 * line used. Returns a malloc'd string or NULL (form not read). */
static char *scalar(const lines_t *L, int *i, const char *v, int kind)
{
    sbuf b = {0};

    if (v[0] == '|' || v[0] == '>')
    {
        int folded = v[0] == '>';
        int strip = v[1] == '-';
        int bi = -1, j, prev_blank = 0, first = 1;
        if (v[1] != '\0' && v[1] != '-')
        {
            return NULL; /* |+ or an indent indicator: not read */
        }
        for (j = *i + 1; j < L->n; j++)
        {
            const char *s = L->l[j];
            if (blank(s))
            {
                sb_add(&b, "\n", 1);
                prev_blank = 1;
                continue;
            }
            if (indent_of(s) <= kind)
            {
                break;
            }
            if (bi < 0)
            {
                bi = indent_of(s);
            }
            if (!first && !prev_blank)
            {
                /* literal keeps the newline; folded turns it into a space, except for
                 * more-indented lines, which keep it */
                sb_add(&b, folded && indent_of(s) == bi ? " " : "\n", 1);
            }
            sb_add(&b, s + (indent_of(s) < bi ? indent_of(s) : bi),
                   strlen(s + (indent_of(s) < bi ? indent_of(s) : bi)));
            first = 0;
            prev_blank = 0;
            *i = j;
        }
        /* "-" strips every final newline; without it one final newline is kept */
        sb_trim_newlines(&b);
        if (!strip)
        {
            sb_add(&b, "\n", 1);
        }
        return b.s ? b.s : calloc(1, 1);
    }
    if (v[0] == '\'' || v[0] == '"')
    {
        char q = v[0];
        const char *p = v + 1;
        int j = *i, after_blank = 0;
        for (;;)
        {
            while (*p)
            {
                if (*p == q)
                {
                    if (q == '\'' && p[1] == '\'')
                    {
                        sb_add(&b, "'", 1);
                        p += 2;
                        continue;
                    }
                    *i = j;
                    return b.s ? b.s : calloc(1, 1);
                }
                if (q == '"' && *p == '\\' && p[1])
                {
                    char c = p[1] == 'n' ? '\n' : p[1] == 't' ? '\t' : p[1];
                    sb_add(&b, &c, 1);
                    p += 2;
                    continue;
                }
                sb_add(&b, p, 1);
                p++;
            }
            /* the quoted text goes on on the next line: the line break folds to a space */
            j++;
            if (j >= L->n)
            {
                free(b.s);
                return NULL;
            }
            if (blank(L->l[j]))
            {
                sb_add(&b, "\n", 1);
                p = "";
                after_blank = 1;
                continue;
            }
            if (!after_blank)
            {
                sb_add(&b, " ", 1); /* a single line break folds to a space */
            }
            after_blank = 0;
            p = L->l[j] + indent_of(L->l[j]);
        }
    }
    /* plain scalar */
    {
        int j;
        size_t n = strlen(v);
        while (n && v[n - 1] == ' ')
        {
            n--;
        }
        sb_add(&b, v, n);
        for (j = *i + 1; j < L->n; j++)
        {
            const char *s = L->l[j];
            const char *t;
            if (blank(s) || indent_of(s) <= kind)
            {
                break;
            }
            t = s + indent_of(s);
            if (t[0] == '-' && t[1] == ' ')
            {
                break;
            }
            sb_add(&b, " ", 1);
            sb_add(&b, t, strlen(t));
            *i = j;
        }
        return b.s ? b.s : calloc(1, 1);
    }
}

/* The text after "key:" on a line that starts (after indent) with key, or NULL. */
static const char *key_value(const char *s, const char *key)
{
    size_t k = strlen(key);
    const char *t = s + indent_of(s);
    if (strncmp(t, key, k) != 0 || t[k] != ':')
    {
        return NULL;
    }
    t += k + 1;
    while (*t == ' ')
    {
        t++;
    }
    return t;
}

/* A list at key column kind: "[]", "[a, b]" on the key line, or "- x" lines after it
 * at indent >= kind. Items are plain or quoted scalars. */
static cJSON *str_list(const lines_t *L, int *i, const char *v, int kind, const char **warn)
{
    cJSON *a = cJSON_CreateArray();
    int j;

    if (v[0] == '[')
    {
        const char *p = v + 1;
        while (*p && *p != ']')
        {
            const char *e = p;
            char tmp[256];
            while (*e && *e != ',' && *e != ']')
            {
                e++;
            }
            while (*p == ' ')
            {
                p++;
            }
            if (e > p)
            {
                size_t n = (size_t)(e - p);
                while (n && p[n - 1] == ' ')
                {
                    n--;
                }
                (void)snprintf(tmp, sizeof(tmp), "%.*s", (int)n, p);
                cJSON_AddItemToArray(a, cJSON_CreateString(tmp));
            }
            p = *e == ',' ? e + 1 : e;
        }
        return a;
    }
    if (v[0] != '\0')
    {
        *warn = "short_names: a form that is not a list";
        return a;
    }
    for (j = *i + 1; j < L->n; j++)
    {
        const char *s = L->l[j];
        const char *t = s + indent_of(s);
        char *item;
        int jj = j;
        if (blank(s))
        {
            continue;
        }
        if (indent_of(s) < kind || t[0] != '-' || t[1] != ' ')
        {
            break;
        }
        item = scalar(L, &jj, t + 2, indent_of(s));
        if (item)
        {
            cJSON_AddItemToArray(a, cJSON_CreateString(item));
            free(item);
        }
        else
        {
            *warn = "short_names: an item form not read";
        }
        j = jj;
        *i = j;
    }
    return a;
}

/* parameters: "- name: x" items at indent >= 0, item keys at the indent of "name". */
static cJSON *param_list(const lines_t *L, int *i, const char *v, const char **warn)
{
    cJSON *a = cJSON_CreateArray();
    cJSON *cur = NULL;
    int item_kind = -1, j;

    if (strcmp(v, "[]") == 0)
    {
        return a;
    }
    if (v[0] != '\0')
    {
        *warn = "parameters: a form that is not a block list";
        return a;
    }
    for (j = *i + 1; j < L->n; j++)
    {
        const char *s = L->l[j];
        const char *t = s + indent_of(s);
        const char *colon;
        char key[64];
        char *val;
        int col;
        if (blank(s))
        {
            continue;
        }
        if (indent_of(s) == 0 && !(t[0] == '-' && t[1] == ' '))
        {
            break; /* next top-level key */
        }
        if (t[0] == '-' && t[1] == ' ')
        {
            cur = cJSON_CreateObject();
            cJSON_AddItemToArray(a, cur);
            col = indent_of(s) + 2;
            item_kind = col;
            t += 2;
        }
        else
        {
            col = indent_of(s);
        }
        if (!cur || col != item_kind)
        {
            *i = j;
            continue; /* a deeper key inside an item: not shown */
        }
        colon = strchr(t, ':');
        if (!colon || colon - t >= (long)sizeof(key))
        {
            *warn = "parameters: a line without a key";
            *i = j;
            continue;
        }
        (void)snprintf(key, sizeof(key), "%.*s", (int)(colon - t), t);
        colon++;
        while (*colon == ' ')
        {
            colon++;
        }
        if (strcmp(key, "name") == 0 || strcmp(key, "type") == 0 || strcmp(key, "io") == 0 ||
            strcmp(key, "description") == 0)
        {
            int jj = j;
            val = scalar(L, &jj, colon, col);
            if (val)
            {
                cJSON_AddStringToObject(cur, key, val);
                free(val);
            }
            else
            {
                *warn = "parameters: a value form not read";
            }
            j = jj;
        }
        *i = j;
    }
    return a;
}

cJSON *kb_yaml_read_call(const char *path, const char **warn)
{
    FILE *f = fopen(path, "rb");
    lines_t L = {0};
    char buf[8192];
    int cap = 0, i;
    cJSON *o;
    const char *slash;

    *warn = NULL;
    if (!f)
    {
        return NULL;
    }
    while (fgets(buf, sizeof(buf), f))
    {
        size_t n = strlen(buf);
        while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r'))
        {
            buf[--n] = '\0';
        }
        if (L.n == cap)
        {
            char **nl;
            cap = cap ? cap * 2 : 256;
            nl = realloc(L.l, sizeof(char *) * (size_t)cap);
            if (!nl)
            {
                break;
            }
            L.l = nl;
        }
        L.l[L.n] = malloc(n + 1);
        if (!L.l[L.n])
        {
            break;
        }
        memcpy(L.l[L.n], buf, n + 1);
        L.n++;
    }
    fclose(f);

    o = cJSON_CreateObject();
    for (i = 0; i < L.n; i++)
    {
        const char *s = L.l[i], *v;
        if (indent_of(s) != 0 || s[0] == '#')
        {
            continue;
        }
        if ((v = key_value(s, "octal")) != NULL || (v = key_value(s, "name")) != NULL ||
            (v = key_value(s, "description")) != NULL)
        {
            char key[16];
            char *val;
            (void)snprintf(key, sizeof(key), "%.*s", (int)(strchr(s, ':') - s), s);
            val = scalar(&L, &i, v, 0);
            if (val)
            {
                cJSON_AddStringToObject(o, key, val);
                free(val);
            }
            else
            {
                *warn = "a top-level value form not read";
            }
        }
        else if ((v = key_value(s, "short_names")) != NULL)
        {
            cJSON_AddItemToObject(o, "short", str_list(&L, &i, v, 0, warn));
        }
        else if ((v = key_value(s, "parameters")) != NULL)
        {
            cJSON_AddItemToObject(o, "parameters", param_list(&L, &i, v, warn));
        }
    }
    slash = strrchr(path, '/');
    cJSON_AddStringToObject(o, "file", slash ? slash + 1 : path);
    for (i = 0; i < L.n; i++)
    {
        free(L.l[i]);
    }
    free(L.l);
    return o;
}
