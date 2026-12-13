/* Test: Complex Assignment Operators
 * Tests: +=, -=, *=, /=, %=, &=, |=, ^=, <<=, >>=
 * Status: Basic functionality test
 */

int test_add_assign()
{
    int x, result;

    x = 10;
    x += 5;  /* Same as x = x + 5 */

    result = x;  /* Should be 15 */

    return result;
}

int test_sub_assign()
{
    int x, result;

    x = 20;
    x -= 8;  /* Same as x = x - 8 */

    result = x;  /* Should be 12 */

    return result;
}

int test_mul_assign()
{
    int x, result;

    x = 6;
    x *= 7;  /* Same as x = x * 7 */

    result = x;  /* Should be 42 */

    return result;
}

int test_div_assign()
{
    int x, result;

    x = 84;
    x /= 2;  /* Same as x = x / 2 */

    result = x;  /* Should be 42 */

    return result;
}

int test_mod_assign()
{
    int x, result;

    x = 47;
    x %= 5;  /* Same as x = x % 5 */

    result = x;  /* Should be 2 */

    return result;
}

int test_and_assign()
{
    int x, result;

    x = 0xFF;
    x &= 0x0F;  /* Same as x = x & 0x0F */

    result = x;  /* Should be 0x0F (15) */

    return result;
}

int test_or_assign()
{
    int x, result;

    x = 0xF0;
    x |= 0x0F;  /* Same as x = x | 0x0F */

    result = x;  /* Should be 0xFF (255) */

    return result;
}

int test_xor_assign()
{
    int x, result;

    x = 0xFF;
    x ^= 0x0F;  /* Same as x = x ^ 0x0F */

    result = x;  /* Should be 0xF0 (240) */

    return result;
}

int test_left_shift_assign()
{
    int x, result;

    x = 5;
    x <<= 2;  /* Same as x = x << 2 */

    result = x;  /* Should be 20 */

    return result;
}

int test_right_shift_assign()
{
    int x, result;

    x = 80;
    x >>= 2;  /* Same as x = x >> 2 */

    result = x;  /* Should be 20 */

    return result;
}

int test_chained_assign()
{
    int x, y, z, result;

    /* Chained assignment (right-to-left) */
    x = y = z = 42;

    result = x;  /* Should be 42 */
    result = y;  /* Should be 42 */
    result = z;  /* Should be 42 */

    return result;
}

int test_complex_expression()
{
    int x, y, result;

    x = 10;
    y = 5;

    /* Complex assignment in expression */
    result = (x += 5) + (y *= 2);
    /* x becomes 15, y becomes 10, result is 25 */

    return result;  /* Should be 25 */
}

int main()
{
    int result;

    /* Test arithmetic assignments */
    result = test_add_assign();  /* Should be 15 */
    result = test_sub_assign();  /* Should be 12 */
    result = test_mul_assign();  /* Should be 42 */
    result = test_div_assign();  /* Should be 42 */
    result = test_mod_assign();  /* Should be 2 */

    /* Test bitwise assignments */
    result = test_and_assign();  /* Should be 15 */
    result = test_or_assign();   /* Should be 255 */
    result = test_xor_assign();  /* Should be 240 */

    /* Test shift assignments */
    result = test_left_shift_assign();   /* Should be 20 */
    result = test_right_shift_assign();  /* Should be 20 */

    /* Test chained assignment */
    result = test_chained_assign();  /* Should be 42 */

    /* Test complex expression */
    result = test_complex_expression();  /* Should be 25 */

    return result;
}
