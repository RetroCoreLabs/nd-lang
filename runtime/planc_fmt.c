/*
 * planc_fmt.c - the runtime's own text formatting for its messages (planc_format).
 *
 * Why not snprintf: a .snx program (docs/snx-format.md) may import nothing but the one
 * monitor-call door, and the vfprintf of wasi-libc refers to its stderr stream, whose
 * code imports the WASI calls fd_write, fd_seek and fd_close (measured with wasm-ld
 * --trace-symbol, wasi-sdk 25). The host build uses the same routine, so both builds
 * write the same messages and the unit tests check the one routine both use.
 *
 * Only what the runtime's messages need: %s, %u, %X, %o and %%, each with an `unsigned`
 * argument (a `const char *` for %s), no widths and no length letters. Any other
 * conversion stops the program by name, never a guessed output.
 */
#include "planc_rt.h"

#include <stdarg.h>
#include <stddef.h>

/* Puts one byte into the text if there is room; counts it either way. */
static void put(char *text, size_t size, size_t *n, char c)
{
    if (*n + 1u < size)
    {
        text[*n] = c;
    }
    (*n)++;
}

static void put_number(char *text, size_t size, size_t *n, unsigned value, unsigned base)
{
    static const char digit[] = "0123456789ABCDEF";
    char back[24]; /* 32 bits in octal are 11 digits */
    int k = 0;
    do
    {
        back[k++] = digit[value % base];
        value /= base;
    } while (value != 0u);
    while (k > 0)
    {
        put(text, size, n, back[--k]);
    }
}

size_t planc_format(char *text, size_t size, const char *format, ...)
{
    va_list ap;
    size_t n = 0;
    const char *f;

    va_start(ap, format);
    for (f = format; *f; f++)
    {
        if (*f != '%')
        {
            put(text, size, &n, *f);
            continue;
        }
        f++;
        switch (*f)
        {
        case 's':
        {
            const char *s = va_arg(ap, const char *);
            while (*s)
            {
                put(text, size, &n, *s++);
            }
            break;
        }
        case 'u':
            put_number(text, size, &n, va_arg(ap, unsigned), 10u);
            break;
        case 'X':
            put_number(text, size, &n, va_arg(ap, unsigned), 16u);
            break;
        case 'o':
            put_number(text, size, &n, va_arg(ap, unsigned), 8u);
            break;
        case '%':
            put(text, size, &n, '%');
            break;
        default:
            va_end(ap);
            planc_stop("planc_format: a conversion it does not have (it has %s %u %X %o %%)");
            return 0; /* not reached */
        }
    }
    va_end(ap);
    if (size > 0u)
    {
        text[n < size ? n : size - 1u] = '\0';
    }
    return n;
}
