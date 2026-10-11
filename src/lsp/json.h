/*
 * json.h - a small JSON reader and writer, and the growing text buffer both tools print into.
 *
 * Written for the language server (JSON-RPC messages) and for the --format json output of
 * the linter. Plain C99, nothing but the C library.
 *
 * The grammar is RFC 8259. What this reader does with the corners:
 *   - the text must be ONE value with nothing but blanks after it;
 *   - strings are handed out as UTF-8. A \uXXXX escape is turned into UTF-8; a pair of
 *     surrogate escapes (😀) becomes one four-byte character; a surrogate that
 *     stands alone becomes U+FFFD, the replacement character;
 *   - \u0000 is kept: a string has a length beside its text, and the text has a NUL after
 *     it as well, so strings without a NUL inside can be used as C strings;
 *   - bytes from 80 hex up inside a string are copied as they are. They are NOT checked
 *     for being well-formed UTF-8;
 *   - a number is kept twice: as a host double, and as the text that was written, so
 *     that a JSON-RPC id can be sent back exactly as it came;
 *   - arrays and objects may be nested JSON_MAX_DEPTH deep, then the text is refused.
 *     The limit keeps a line of ten thousand "[" from using up the stack;
 *   - an object may hold the same key twice; json_get gives the first.
 */
#ifndef PLANC_JSON_H
#define PLANC_JSON_H

#include <stddef.h>

/* ---- growing text buffer ----------------------------------------------------------- */

/* Text that grows as it is added to. `data` always ends with a NUL that is not counted
 * in `len` (after sbuf_init it is the empty string). If the memory runs out, `failed`
 * is set, the text stays as it was, and every later call does nothing. */
typedef struct {
    char  *data;
    size_t len, cap;
    int    failed;
} sbuf;

void sbuf_init(sbuf *b);
void sbuf_free(sbuf *b);
void sbuf_add(sbuf *b, const char *text, size_t len);
void sbuf_adds(sbuf *b, const char *text);              /* a C string */
void sbuf_addc(sbuf *b, char c);
void sbuf_addf(sbuf *b, const char *format, ...);       /* as printf */
/* Hands the text over to the caller (to be freed with free) and empties the buffer.
 * NULL if the buffer had failed. */
char *sbuf_take(sbuf *b, size_t *len);

/* ---- writer ------------------------------------------------------------------------ */

/* Adds the text as a JSON string, with the quotes: " and \ get a backslash, the control
 * characters below 20 hex are written as \n \r \t \b \f or \u00XX, DEL (7F hex) as
 * \u007F, and everything else is copied as it is. */
void json_write_string(sbuf *b, const char *text, size_t len);
void json_write_cstring(sbuf *b, const char *text);

/* ---- reader ------------------------------------------------------------------------ */

#define JSON_MAX_DEPTH 100

typedef enum {
    JSON_NULL, JSON_BOOL, JSON_NUMBER, JSON_STRING, JSON_ARRAY, JSON_OBJECT
} json_type;

typedef struct json_value json_value;
struct json_value {
    json_type    type;
    int          boolean;     /* JSON_BOOL: 0 or 1                                      */
    double       number;      /* JSON_NUMBER                                            */
    char        *string;      /* JSON_STRING: the text; JSON_NUMBER: as it was written  */
    size_t       string_len;
    json_value **items;       /* JSON_ARRAY: the elements; JSON_OBJECT: the values      */
    char       **keys;        /* JSON_OBJECT: the key of each value                     */
    size_t       count;
};

/* Reads one JSON text. Returns the value, to be freed with json_free, or NULL. When it
 * returns NULL, *error (if error is not NULL) points at a fixed text that says what was
 * wrong and *error_at (if not NULL) is the byte offset where reading stopped. */
json_value *json_parse(const char *text, size_t len, const char **error, size_t *error_at);
void        json_free(json_value *v);

/* The value of a key of an object, or NULL if v is not an object or has no such key. */
const json_value *json_get(const json_value *v, const char *key);
/* The text of a string value, or NULL if v is NULL or not a string. */
const char *json_str(const json_value *v);
/* 1 if v is a number without a fraction that fits in a long; *out is then its value. */
int json_integer(const json_value *v, long *out);

#endif /* PLANC_JSON_H */
