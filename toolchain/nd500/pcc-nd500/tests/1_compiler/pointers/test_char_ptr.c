/* Test: Character Pointers (Byte Pointers)
 * Tests: char* operations, string manipulation
 * Status: BLOCKED by CP-1 (Byte pointer implementation)
 *
 * NOTE: This test will likely FAIL until CP-1 is complete!
 * ND-100 uses 17-bit byte pointers (16-bit word + 1-bit byte offset)
 * which requires special normalization in local2.c and table.c
 */

int char_pointer_basic()
{
    char c, *p;

    c = 'A';
    p = &c;

    return *p;  /* Should be 'A' (65) */
}

int string_length(s)
char *s;
{
    int len;
    len = 0;

    while (*s != 0) {
        len = len + 1;
        s = s + 1;
    }

    return len;
}

int string_copy(dest, src)
char *dest, *src;
{
    while (*src != 0) {
        *dest = *src;
        dest = dest + 1;
        src = src + 1;
    }
    *dest = 0;  /* Null terminator */

    return 0;
}

int char_array_access()
{
    char buf[10];
    char *p;
    int result;

    buf[0] = 'H';
    buf[1] = 'i';
    buf[2] = 0;

    p = buf;
    result = *p;  /* Should be 'H' (72) */

    p = p + 1;
    result = *p;  /* Should be 'i' (105) */

    return result;
}

int char_pointer_increment()
{
    char buf[5], *p;
    int result;

    buf[0] = 'A';
    buf[1] = 'B';
    buf[2] = 'C';
    buf[3] = 'D';
    buf[4] = 0;

    p = buf;

    result = *p++;  /* Should be 'A', then p moves to buf[1] */
    result = *p++;  /* Should be 'B', then p moves to buf[2] */
    result = *p;    /* Should be 'C' */

    return result;
}

int char_assignment()
{
    char buf[10];
    char *p;

    p = buf;
    *p++ = 'H';
    *p++ = 'i';
    *p = 0;

    /* buf should now contain "Hi" */
    return buf[0];  /* Should be 'H' */
}

int main()
{
    int result;
    char buffer[20];
    char source[10];

    /* Test basic char pointer */
    result = char_pointer_basic();  /* Should be 65 ('A') */

    /* Test char array access */
    result = char_array_access();  /* Should be 105 ('i') */

    /* Test char pointer increment */
    result = char_pointer_increment();  /* Should be 67 ('C') */

    /* Test char assignment */
    result = char_assignment();  /* Should be 72 ('H') */

    /* NOTE: The following tests may fail until CP-1 is complete */

    /* Test string length */
    /* result = string_length("Hello"); */  /* Should be 5 - DISABLED */

    /* Test string copy */
    /* string_copy(buffer, "Test"); */  /* DISABLED */

    return result;
}
