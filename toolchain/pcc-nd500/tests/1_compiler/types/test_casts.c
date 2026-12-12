/* Test: Type Casts
 * Tests: Explicit type conversions
 * Status: Basic functionality test
 */

int int_to_char()
{
    int i;
    char c;
    int result;

    i = 321;
    c = (char) i;  /* Truncate to char */

    result = c;  /* Should be 65 (321 & 0xFF in 8-bit) */

    return result;
}

int char_to_int()
{
    char c;
    int i;

    c = 'A';
    i = (int) c;  /* Promote to int */

    return i;  /* Should be 65 */
}

int int_to_pointer()
{
    int i, *p, result;

    i = 42;
    p = (int *) &i;

    result = *p;  /* Should be 42 */

    return result;
}

int pointer_to_int()
{
    int x, *p;
    int addr;

    x = 42;
    p = &x;

    /* Cast pointer to int (get address) */
    /* Note: This is implementation-dependent */
    addr = (int) p;

    /* Can't really test the value, just check it compiles */
    return 0;
}

int upcast_downcast()
{
    long l;
    int i;
    short s;
    int result;

    /* Upcast: short -> int -> long */
    s = 100;
    i = (int) s;
    l = (long) i;

    result = (int) l;  /* Should be 100 */

    /* Downcast: long -> int -> short */
    l = 200;
    i = (int) l;
    s = (short) i;

    result = (int) s;  /* Should be 200 */

    return result;
}

int unsigned_cast()
{
    int i;
    unsigned int u;
    int result;

    /* Negative to unsigned */
    i = -1;
    u = (unsigned int) i;
    /* u should be large positive value (all bits set) */

    /* Unsigned to signed */
    u = 42;
    i = (int) u;
    result = i;  /* Should be 42 */

    return result;
}

int pointer_cast()
{
    int i, *ip;
    char *cp;
    int result;

    i = 0x12345678;
    ip = &i;

    /* Cast int* to char* */
    cp = (char *) ip;

    /* Access through char pointer (implementation-dependent) */
    /* On big-endian ND-100, first byte might be 0x12 */

    result = 0;  /* Just test that it compiles */

    return result;
}

int main()
{
    int result;

    /* Test basic casts */
    result = int_to_char();     /* Should be 65 */
    result = char_to_int();     /* Should be 65 */
    result = int_to_pointer();  /* Should be 42 */
    result = pointer_to_int();  /* Should be 0 */

    /* Test upcast/downcast */
    result = upcast_downcast();  /* Should be 200 */

    /* Test unsigned casts */
    result = unsigned_cast();  /* Should be 42 */

    /* Test pointer casts */
    result = pointer_cast();  /* Should be 0 */

    return result;
}
