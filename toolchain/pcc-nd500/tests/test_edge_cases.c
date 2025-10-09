/* Test: Edge Cases and Corner Cases
 * Tests: Overflow, underflow, boundary conditions
 * Status: Basic functionality test
 */

int integer_overflow()
{
    int x, y, result;

    /* Note: This causes undefined behavior in C */
    /* But we test what the compiler does */

    x = 0x7FFFFFFF;  /* Max positive 32-bit int */
    y = x + 1;       /* Overflow to negative */

    result = y;  /* Will be 0x80000000 (most negative int) */

    return result;
}

int integer_underflow()
{
    int x, y, result;

    x = 0x80000000;  /* Most negative 32-bit int (or -2147483648) */
    y = x - 1;       /* Underflow */

    result = y;  /* Will be 0x7FFFFFFF (max positive) */

    return result;
}

int division_by_one()
{
    int x, result;

    x = 42;
    result = x / 1;  /* Should be 42 */

    return result;
}

int modulo_by_one()
{
    int x, result;

    x = 42;
    result = x % 1;  /* Should be 0 */

    return result;
}

int zero_operations()
{
    int x, result;

    x = 0;

    result = x + 0;  /* Should be 0 */
    result = x - 0;  /* Should be 0 */
    result = x * 0;  /* Should be 0 */
    result = x * 42; /* Should be 0 */
    result = 42 * x; /* Should be 0 */

    /* Division by zero - undefined behavior, skip */
    /* result = 42 / x; */

    return result;
}

int negative_modulo()
{
    int x, y, result;

    /* Modulo with negative numbers */
    x = 10;
    y = 3;

    result = x % y;    /* Should be 1 */
    result = (-x) % y; /* Implementation-dependent */
    result = x % (-y); /* Implementation-dependent */

    return result;
}

int shift_edge_cases()
{
    int x, result;

    x = 1;

    /* Shift by 0 */
    result = x << 0;  /* Should be 1 */
    result = x >> 0;  /* Should be 1 */

    /* Large shifts (may be undefined for >= 32) */
    result = x << 31;  /* Shift to sign bit */
    result = x >> 31;  /* Shift all the way right */

    return result;
}

int comparison_edge_cases()
{
    int x, y, result;

    x = 0;
    y = 0;

    /* Equal zeros */
    result = (x == y);  /* Should be 1 */
    result = (x <= y);  /* Should be 1 */
    result = (x >= y);  /* Should be 1 */
    result = (x < y);   /* Should be 0 */
    result = (x > y);   /* Should be 0 */

    /* Compare with itself */
    x = 42;
    result = (x == x);  /* Should be 1 */
    result = (x != x);  /* Should be 0 */
    result = (x < x);   /* Should be 0 */

    return result;
}

int null_pointer_comparison()
{
    int *p1, *p2;
    int result;

    p1 = 0;
    p2 = 0;

    /* Compare null pointers */
    result = (p1 == p2);  /* Should be 1 */
    result = (p1 == 0);   /* Should be 1 */
    result = (p2 != 0);   /* Should be 0 */

    return result;
}

int empty_string()
{
    char buf[10];
    char *p;
    int result;

    /* Empty string */
    buf[0] = 0;

    p = buf;
    result = (*p == 0);  /* Should be 1 (true) */

    return result;
}

int main()
{
    int result;

    /* Test overflow/underflow (undefined behavior) */
    /* result = integer_overflow(); */
    /* result = integer_underflow(); */

    /* Test division/modulo edge cases */
    result = division_by_one();  /* Should be 42 */
    result = modulo_by_one();    /* Should be 0 */

    /* Test zero operations */
    result = zero_operations();  /* Should be 0 */

    /* Test negative modulo */
    result = negative_modulo();  /* Implementation-dependent */

    /* Test shift edge cases */
    result = shift_edge_cases();  /* Implementation-dependent */

    /* Test comparison edge cases */
    result = comparison_edge_cases();  /* Should be 0 */

    /* Test null pointer comparison */
    result = null_pointer_comparison();  /* Should be 0 */

    /* Test empty string */
    result = empty_string();  /* Should be 1 */

    return result;
}
