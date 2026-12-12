/* Test: Bitwise Operations
 * Tests: &, |, ^, ~ operators
 * Status: Basic functionality test
 */

int bit_and(a, b)
int a, b;
{
    return a & b;
}

int bit_or(a, b)
int a, b;
{
    return a | b;
}

int bit_xor(a, b)
int a, b;
{
    return a ^ b;
}

int bit_not(x)
int x;
{
    return ~x;
}

int main()
{
    int x, y, result;

    /* Test bitwise AND */
    x = 0xFF;
    y = 0x0F;
    result = bit_and(x, y);  /* Should be 0x0F */

    /* Test bitwise OR */
    x = 0xF0;
    y = 0x0F;
    result = bit_or(x, y);  /* Should be 0xFF */

    /* Test bitwise XOR */
    x = 0xFF;
    y = 0x0F;
    result = bit_xor(x, y);  /* Should be 0xF0 */

    /* Test bitwise NOT */
    x = 0;
    result = bit_not(x);  /* Should be -1 (all bits set) */

    /* Complex expression */
    x = 0xAA;
    y = 0x55;
    result = (x & y) | (x ^ y);  /* Should be x ^ y = 0xFF */

    /* Mask operations */
    x = 0x12345678;
    result = x & 0xFF;  /* Should be 0x78 */

    /* Set bits */
    x = 0x1000;
    result = x | 0x0100;  /* Should be 0x1100 */

    /* Toggle bits */
    x = 0xFF;
    result = x ^ 0x0F;  /* Should be 0xF0 */

    return result;
}
