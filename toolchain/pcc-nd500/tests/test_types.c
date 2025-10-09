/* Test: Data Types
 * Tests: int, char, short, long, unsigned variants
 * Status: Basic functionality test
 */

int test_int()
{
    int x, y, result;

    x = 42;
    y = -42;

    result = x;   /* Should be 42 */
    result = y;   /* Should be -42 */

    return result;
}

int test_char()
{
    char c1, c2;
    int result;

    c1 = 'A';
    c2 = 65;  /* Same as 'A' */

    result = c1;  /* Should be 65 */
    result = c2;  /* Should be 65 */

    /* Char arithmetic */
    c1 = 'A' + 1;
    result = c1;  /* Should be 66 ('B') */

    return result;
}

int test_short()
{
    short s1, s2;
    int result;

    s1 = 100;
    s2 = -100;

    result = s1;  /* Should be 100 */
    result = s2;  /* Should be -100 */

    /* Short arithmetic */
    result = s1 + s2;  /* Should be 0 */

    return result;
}

int test_long()
{
    long l1, l2;
    int result;

    l1 = 100000;
    l2 = -100000;

    /* Long arithmetic */
    result = l1 + l2;  /* Should be 0 */

    return result;
}

int test_unsigned()
{
    unsigned int u1, u2;
    int result;

    u1 = 42;
    u2 = 100;

    result = u1;  /* Should be 42 */
    result = u2;  /* Should be 100 */

    /* Unsigned arithmetic (no negative) */
    u1 = 10;
    u2 = 5;
    result = u1 - u2;  /* Should be 5 */

    return result;
}

int test_unsigned_char()
{
    unsigned char uc;
    int result;

    uc = 200;
    result = uc;  /* Should be 200 (not negative) */

    uc = 255;
    result = uc;  /* Should be 255 */

    return result;
}

int test_mixed_types()
{
    int i;
    char c;
    short s;
    int result;

    i = 100;
    c = 10;
    s = 5;

    /* Mixed arithmetic (promoted to int) */
    result = i + c;    /* Should be 110 */
    result = i + s;    /* Should be 105 */
    result = c + s;    /* Should be 15 */

    return result;
}

int test_type_range()
{
    char c;
    short s;
    int i;
    int result;

    /* Max values (approximate) */
    c = 127;    /* Max signed char */
    s = 32767;  /* Max signed short (16-bit) */

    result = c;  /* Should be 127 */
    result = s;  /* Should be 32767 */

    /* Min values */
    c = -128;    /* Min signed char */
    s = -32768;  /* Min signed short (16-bit) */

    result = c;  /* Should be -128 */
    result = s;  /* Should be -32768 */

    return result;
}

int main()
{
    int result;

    /* Test basic types */
    result = test_int();           /* Should be -42 */
    result = test_char();          /* Should be 66 */
    result = test_short();         /* Should be 0 */
    result = test_long();          /* Should be 0 */
    result = test_unsigned();      /* Should be 5 */
    result = test_unsigned_char(); /* Should be 255 */

    /* Test mixed types */
    result = test_mixed_types();   /* Should be 15 */

    /* Test type ranges */
    result = test_type_range();    /* Should be -32768 */

    return result;
}
