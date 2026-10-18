/*
 * json.c - the JSON reader and writer and the growing text buffer. See json.h.
 */
#include "json.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- growing text buffer ----------------------------------------------------------- */

static char sbuf_empty[1] = "";

void sbuf_init(sbuf *b)
{
    /* Points at a shared empty string until the first byte is added, so that `data` can
     * always be read as a C string. sbuf_free and sbuf_take know this address. */
    b->data = sbuf_empty;
    b->len = 0;
    b->cap = 0;
    b->failed = 0;
}

void sbuf_free(sbuf *b)
{
    if (b->data != sbuf_empty)
    {
        free(b->data);
    }
    sbuf_init(b);
}

/* Makes room for `more` bytes and the NUL after them. Returns 0 if it cannot. */
static int sbuf_room(sbuf *b, size_t more)
{
    size_t need;
    size_t cap;
    char *nd;

    if (b->failed)
    {
        return 0;
    }
    if (more > (size_t)-1 - b->len - 1)
    { /* the sum would not fit in a size_t */
        b->failed = 1;
        return 0;
    }
    need = b->len + more + 1;
    if (need <= b->cap)
    {
        return 1;
    }
    cap = b->cap ? b->cap : 256;
    while (cap < need)
    {
        if (cap > (size_t)-1 / 2)
        {
            cap = need;
            break;
        }
        cap *= 2;
    }
    nd = (char *)realloc(b->data == sbuf_empty ? NULL : b->data, cap);
    if (nd == NULL)
    {
        b->failed = 1;
        return 0;
    }
    b->data = nd;
    b->cap = cap;
    b->data[b->len] = 0;
    return 1;
}

void sbuf_add(sbuf *b, const char *text, size_t len)
{
    if (len == 0 || !sbuf_room(b, len))
    {
        return;
    }
    memcpy(b->data + b->len, text, len);
    b->len += len;
    b->data[b->len] = 0;
}

void sbuf_adds(sbuf *b, const char *text)
{
    sbuf_add(b, text, strlen(text));
}

void sbuf_addc(sbuf *b, char c)
{
    sbuf_add(b, &c, 1);
}

void sbuf_addf(sbuf *b, const char *format, ...)
{
    va_list ap;
    int n;

    /* First ask how long the text is, then write it into the room made for it. */
    va_start(ap, format);
    n = vsnprintf(NULL, 0, format, ap);
    va_end(ap);
    if (n < 0)
    {
        b->failed = 1;
        return;
    }
    if (n == 0 || !sbuf_room(b, (size_t)n))
    {
        return;
    }
    va_start(ap, format);
    vsnprintf(b->data + b->len, (size_t)n + 1, format, ap);
    va_end(ap);
    b->len += (size_t)n;
}

char *sbuf_take(sbuf *b, size_t *len)
{
    char *out;

    if (b->failed)
    {
        sbuf_free(b);
        return NULL;
    }
    if (b->data == sbuf_empty)
    {
        out = (char *)malloc(1);
        if (out != NULL)
        {
            out[0] = 0;
        }
    }
    else
    {
        out = b->data;
    }
    if (len != NULL)
    {
        *len = b->len;
    }
    b->data = sbuf_empty; /* the caller owns the memory now */
    sbuf_init(b);
    return out;
}

/* ---- writer ------------------------------------------------------------------------ */

/* LIMIT: bytes from 80 hex up are copied as they are (json.h says so for the reader;
 * the same holds here). The callers write file names, message texts and declaration
 * lines of the front end. If one of those ever holds a byte with the parity bit of a
 * SINTRAN text file still on it, what goes out is not UTF-8 and so not JSON an editor
 * must take. Whether the front end takes the parity bit off every text it hands out
 * (planc_symbol_info.type_text is cut out of the source) was not checked from here. */
void json_write_string(sbuf *b, const char *text, size_t len)
{
    size_t i;
    size_t run = 0; /* run = start of the stretch that needs no escape */

    sbuf_addc(b, '"');
    for (i = 0; i < len; i++)
    {
        unsigned char c = (unsigned char)text[i];
        const char *esc = NULL;
        char hex[8];

        switch (c)
        {
        case '"':
            esc = "\\\"";
            break;
        case '\\':
            esc = "\\\\";
            break;
        case '\n':
            esc = "\\n";
            break;
        case '\r':
            esc = "\\r";
            break;
        case '\t':
            esc = "\\t";
            break;
        case '\b':
            esc = "\\b";
            break;
        case '\f':
            esc = "\\f";
            break;
        default:
            if (c < 0x20 || c == 0x7F)
            {
                snprintf(hex, sizeof hex, "\\u%04X", (unsigned)c);
                esc = hex;
            }
            break;
        }
        if (esc != NULL)
        {
            sbuf_add(b, text + run, i - run);
            sbuf_adds(b, esc);
            run = i + 1;
        }
    }
    sbuf_add(b, text + run, len - run);
    sbuf_addc(b, '"');
}

void json_write_cstring(sbuf *b, const char *text)
{
    json_write_string(b, text, strlen(text));
}

/* ---- reader ------------------------------------------------------------------------ */

typedef struct
{
    const char *text;
    size_t len;
    size_t pos;
    const char *error; /* the first thing that was wrong, or NULL */
} reader;

static json_value *read_value(reader *r, int depth);

static void fail(reader *r, const char *why)
{
    if (r->error == NULL)
    {
        r->error = why;
    }
}

/* Blanks between values: space, tab, line feed, carriage return (RFC 8259 section 2). */
static void skip_blanks(reader *r)
{
    while (r->pos < r->len)
    {
        char c = r->text[r->pos];
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
        {
            break;
        }
        r->pos++;
    }
}

static json_value *new_value(reader *r, json_type type)
{
    json_value *v = (json_value *)calloc(1, sizeof *v);
    if (v == NULL)
    {
        fail(r, "out of memory");
    }
    else
    {
        v->type = type;
    }
    return v;
}

void json_free(json_value *v)
{
    size_t i;

    if (v == NULL)
    {
        return;
    }
    for (i = 0; i < v->count; i++)
    {
        json_free(v->items[i]);
        if (v->keys != NULL)
        {
            free(v->keys[i]);
        }
    }
    free(v->items);
    free(v->keys);
    free(v->string);
    free(v);
}

/* The four hex digits of a \u escape. Returns the number, or -1. */
static long read_hex4(reader *r)
{
    long v = 0;
    int i;

    if (r->len - r->pos < 4)
    {
        return -1;
    }
    for (i = 0; i < 4; i++)
    {
        char c = r->text[r->pos + (size_t)i];
        int d;
        if (c >= '0' && c <= '9')
        {
            d = c - '0';
        }
        else if (c >= 'a' && c <= 'f')
        {
            d = c - 'a' + 10;
        }
        else if (c >= 'A' && c <= 'F')
        {
            d = c - 'A' + 10;
        }
        else
        {
            return -1;
        }
        v = (v * 16) + d;
    }
    r->pos += 4;
    return v;
}

/* Adds one character (a code point up to 10FFFF hex) as UTF-8. */
static void add_utf8(sbuf *b, unsigned long cp)
{
    if (cp < 0x80)
    {
        sbuf_addc(b, (char)cp);
    }
    else if (cp < 0x800)
    {
        sbuf_addc(b, (char)(0xC0 | (cp >> 6)));
        sbuf_addc(b, (char)(0x80 | (cp & 0x3F)));
    }
    else if (cp < 0x10000)
    {
        sbuf_addc(b, (char)(0xE0 | (cp >> 12)));
        sbuf_addc(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        sbuf_addc(b, (char)(0x80 | (cp & 0x3F)));
    }
    else
    {
        sbuf_addc(b, (char)(0xF0 | (cp >> 18)));
        sbuf_addc(b, (char)(0x80 | ((cp >> 12) & 0x3F)));
        sbuf_addc(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        sbuf_addc(b, (char)(0x80 | (cp & 0x3F)));
    }
}

/* Reads a string; r->pos is at the opening quote. Returns the text (to be freed) and
 * sets *out_len, or returns NULL after fail(). */
static char *read_string(reader *r, size_t *out_len)
{
    sbuf b;

    sbuf_init(&b);
    r->pos++; /* the opening quote */
    for (;;)
    {
        unsigned char c;

        if (r->pos >= r->len)
        {
            fail(r, "a string is not closed");
            break;
        }
        c = (unsigned char)r->text[r->pos++];
        if (c == '"')
        {
            char *out = sbuf_take(&b, out_len);
            if (out == NULL)
            {
                fail(r, "out of memory");
            }
            return out;
        }
        if (c < 0x20)
        {
            /* RFC 8259 section 7: control characters must be escaped. */
            r->pos--;
            fail(r, "a control character inside a string");
            break;
        }
        if (c != '\\')
        {
            sbuf_addc(&b, (char)c);
            continue;
        }
        if (r->pos >= r->len)
        {
            fail(r, "a string is not closed");
            break;
        }
        c = (unsigned char)r->text[r->pos++];
        switch (c)
        {
        case '"':
            sbuf_addc(&b, '"');
            break;
        case '\\':
            sbuf_addc(&b, '\\');
            break;
        case '/':
            sbuf_addc(&b, '/');
            break;
        case 'b':
            sbuf_addc(&b, '\b');
            break;
        case 'f':
            sbuf_addc(&b, '\f');
            break;
        case 'n':
            sbuf_addc(&b, '\n');
            break;
        case 'r':
            sbuf_addc(&b, '\r');
            break;
        case 't':
            sbuf_addc(&b, '\t');
            break;
        case 'u':
        {
            long hi = read_hex4(r);
            if (hi < 0)
            {
                fail(r, "\\u is not followed by four hex digits");
                goto bad;
            }
            if (hi >= 0xD800 && hi <= 0xDBFF)
            {
                /* A high surrogate: it is half of a character above FFFF hex, and the
                 * other half must follow as its own \u escape (RFC 8259 section 7). */
                size_t save = r->pos;
                long lo = -1;
                if (r->len - r->pos >= 2 && r->text[r->pos] == '\\' && r->text[r->pos + 1] == 'u')
                {
                    r->pos += 2;
                    lo = read_hex4(r);
                    if (lo < 0)
                    {
                        fail(r, "\\u is not followed by four hex digits");
                        goto bad;
                    }
                }
                if (lo >= 0xDC00 && lo <= 0xDFFF)
                {
                    add_utf8(&b, 0x10000UL + (((unsigned long)hi - 0xD800UL) << 10) +
                                     ((unsigned long)lo - 0xDC00UL));
                }
                else
                {
                    /* Alone: the replacement character, and what followed is read again
                     * as whatever it is. */
                    r->pos = save;
                    add_utf8(&b, 0xFFFDUL);
                }
            }
            else if (hi >= 0xDC00 && hi <= 0xDFFF)
            {
                add_utf8(&b, 0xFFFDUL); /* a low surrogate with no high one */
            }
            else
            {
                add_utf8(&b, (unsigned long)hi);
            }
            break;
        }
        default:
            r->pos--;
            fail(r, "an unknown escape after a backslash");
            goto bad;
        }
    }
bad:
    sbuf_free(&b);
    return NULL;
}

/* Reads a number (RFC 8259 section 6): -? int frac? exp? */
static json_value *read_number(reader *r)
{
    size_t start = r->pos;
    size_t n;
    json_value *v;

    if (r->pos < r->len && r->text[r->pos] == '-')
    {
        r->pos++;
    }
    if (r->pos < r->len && r->text[r->pos] == '0')
    {
        r->pos++; /* a leading zero stands alone */
    }
    else if (r->pos < r->len && r->text[r->pos] >= '1' && r->text[r->pos] <= '9')
    {
        while (r->pos < r->len && r->text[r->pos] >= '0' && r->text[r->pos] <= '9')
        {
            r->pos++;
        }
    }
    else
    {
        fail(r, "a number has no digits");
        return NULL;
    }
    if (r->pos < r->len && r->text[r->pos] == '.')
    {
        r->pos++;
        if (r->pos >= r->len || r->text[r->pos] < '0' || r->text[r->pos] > '9')
        {
            fail(r, "a number has no digits after its point");
            return NULL;
        }
        while (r->pos < r->len && r->text[r->pos] >= '0' && r->text[r->pos] <= '9')
        {
            r->pos++;
        }
    }
    if (r->pos < r->len && (r->text[r->pos] == 'e' || r->text[r->pos] == 'E'))
    {
        r->pos++;
        if (r->pos < r->len && (r->text[r->pos] == '+' || r->text[r->pos] == '-'))
        {
            r->pos++;
        }
        if (r->pos >= r->len || r->text[r->pos] < '0' || r->text[r->pos] > '9')
        {
            fail(r, "a number has no digits in its exponent");
            return NULL;
        }
        while (r->pos < r->len && r->text[r->pos] >= '0' && r->text[r->pos] <= '9')
        {
            r->pos++;
        }
    }
    v = new_value(r, JSON_NUMBER);
    if (v == NULL)
    {
        return NULL;
    }
    n = r->pos - start;
    v->string = (char *)malloc(n + 1);
    if (v->string == NULL)
    {
        fail(r, "out of memory");
        free(v);
        return NULL;
    }
    memcpy(v->string, r->text + start, n);
    v->string[n] = 0;
    v->string_len = n;
    v->number = strtod(v->string, NULL);
    return v;
}

/* Adds one element (and its key, for an object) to an array or object. Takes over
 * `item` and `key` whether it works or not. Returns 0 when out of memory. */
static int add_item(reader *r, json_value *v, char *key, json_value *item)
{
    json_value **ni;
    char **nk;

    ni = (json_value **)realloc(v->items, (v->count + 1) * sizeof *ni);
    if (ni == NULL)
    {
        goto oom;
    }
    v->items = ni;
    if (v->type == JSON_OBJECT)
    {
        nk = (char **)realloc(v->keys, (v->count + 1) * sizeof *nk);
        if (nk == NULL)
        {
            goto oom;
        }
        v->keys = nk;
        v->keys[v->count] = key;
    }
    v->items[v->count++] = item;
    return 1;
oom:
    fail(r, "out of memory");
    json_free(item);
    free(key);
    return 0;
}

static json_value *read_array(reader *r, int depth)
{
    json_value *v = new_value(r, JSON_ARRAY);

    if (v == NULL)
    {
        return NULL;
    }
    r->pos++; /* [ */
    skip_blanks(r);
    if (r->pos < r->len && r->text[r->pos] == ']')
    {
        r->pos++;
        return v;
    }
    for (;;)
    {
        json_value *item = read_value(r, depth + 1);
        if (item == NULL || !add_item(r, v, NULL, item))
        {
            break;
        }
        skip_blanks(r);
        if (r->pos < r->len && r->text[r->pos] == ',')
        {
            r->pos++;
            continue;
        }
        if (r->pos < r->len && r->text[r->pos] == ']')
        {
            r->pos++;
            return v;
        }
        fail(r, "expected , or ] in an array");
        break;
    }
    json_free(v);
    return NULL;
}

static json_value *read_object(reader *r, int depth)
{
    json_value *v = new_value(r, JSON_OBJECT);

    if (v == NULL)
    {
        return NULL;
    }
    r->pos++; /* { */
    skip_blanks(r);
    if (r->pos < r->len && r->text[r->pos] == '}')
    {
        r->pos++;
        return v;
    }
    for (;;)
    {
        char *key;
        size_t key_len;
        json_value *item;

        skip_blanks(r);
        if (r->pos >= r->len || r->text[r->pos] != '"')
        {
            fail(r, "expected a key in quotes in an object");
            break;
        }
        key = read_string(r, &key_len);
        if (key == NULL)
        {
            break;
        }
        skip_blanks(r);
        if (r->pos >= r->len || r->text[r->pos] != ':')
        {
            free(key);
            fail(r, "expected : after a key");
            break;
        }
        r->pos++;
        item = read_value(r, depth + 1);
        if (item == NULL)
        {
            free(key);
            break;
        }
        if (!add_item(r, v, key, item))
        {
            break;
        }
        skip_blanks(r);
        if (r->pos < r->len && r->text[r->pos] == ',')
        {
            r->pos++;
            continue;
        }
        if (r->pos < r->len && r->text[r->pos] == '}')
        {
            r->pos++;
            return v;
        }
        fail(r, "expected , or } in an object");
        break;
    }
    json_free(v);
    return NULL;
}

/* Reads the word (true, false, null) if it is next. */
static int read_word(reader *r, const char *word)
{
    size_t n = strlen(word);
    if (r->len - r->pos < n || memcmp(r->text + r->pos, word, n) != 0)
    {
        return 0;
    }
    r->pos += n;
    return 1;
}

static json_value *read_value(reader *r, int depth)
{
    json_value *v;
    char c;

    if (depth > JSON_MAX_DEPTH)
    {
        fail(r, "arrays and objects are nested too deep");
        return NULL;
    }
    skip_blanks(r);
    if (r->pos >= r->len)
    {
        fail(r, "the text ends where a value should be");
        return NULL;
    }
    c = r->text[r->pos];
    if (c == '{')
    {
        return read_object(r, depth);
    }
    if (c == '[')
    {
        return read_array(r, depth);
    }
    if (c == '"')
    {
        size_t n;
        char *s = read_string(r, &n);
        if (s == NULL)
        {
            return NULL;
        }
        v = new_value(r, JSON_STRING);
        if (v == NULL)
        {
            free(s);
            return NULL;
        }
        v->string = s;
        v->string_len = n;
        return v;
    }
    if (c == '-' || (c >= '0' && c <= '9'))
    {
        return read_number(r);
    }
    if (read_word(r, "true"))
    {
        v = new_value(r, JSON_BOOL);
        if (v != NULL)
        {
            v->boolean = 1;
        }
        return v;
    }
    if (read_word(r, "false"))
    {
        return new_value(r, JSON_BOOL);
    }
    if (read_word(r, "null"))
    {
        return new_value(r, JSON_NULL);
    }
    fail(r, "this is not the start of a value");
    return NULL;
}

json_value *json_parse(const char *text, size_t len, const char **error, size_t *error_at)
{
    reader r;
    json_value *v;

    r.text = text;
    r.len = len;
    r.pos = 0;
    r.error = NULL;
    v = read_value(&r, 0);
    if (v != NULL)
    {
        skip_blanks(&r);
        if (r.pos != r.len)
        {
            fail(&r, "there is text after the value");
            json_free(v);
            v = NULL;
        }
    }
    if (v == NULL)
    {
        if (error != NULL)
        {
            *error = r.error ? r.error : "not JSON";
        }
        if (error_at != NULL)
        {
            *error_at = r.pos;
        }
    }
    return v;
}

const json_value *json_get(const json_value *v, const char *key)
{
    size_t i;

    if (v == NULL || v->type != JSON_OBJECT)
    {
        return NULL;
    }
    for (i = 0; i < v->count; i++)
    {
        if (strcmp(v->keys[i], key) == 0)
        {
            return v->items[i];
        }
    }
    return NULL;
}

const char *json_str(const json_value *v)
{
    return v != NULL && v->type == JSON_STRING ? v->string : NULL;
}

int json_integer(const json_value *v, long *out)
{
    double d;

    if (v == NULL || v->type != JSON_NUMBER)
    {
        return 0;
    }
    d = v->number;
    /* The bounds are well inside every long, so the conversion below is defined. */
    if (!(d >= -2147483647.0 && d <= 2147483647.0) || d != (double)(long)d)
    {
        return 0;
    }
    *out = (long)d;
    return 1;
}
