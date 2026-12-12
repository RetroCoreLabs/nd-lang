/* Test: Shift Operations
 * Tests: <<, >> operators
 * Status: Basic functionality test
 */

int shift_left(x, n)
int x, n;
{
    return x << n;
}

int shift_right(x, n)
int x, n;
{
    return x >> n;
}

int main()
{
    int x, result;

    /* Test left shift */
    x = 1;
    result = shift_left(x, 0);  /* Should be 1 */
    result = shift_left(x, 1);  /* Should be 2 */
    result = shift_left(x, 2);  /* Should be 4 */
    result = shift_left(x, 3);  /* Should be 8 */

    /* Test right shift */
    x = 16;
    result = shift_right(x, 0);  /* Should be 16 */
    result = shift_right(x, 1);  /* Should be 8 */
    result = shift_right(x, 2);  /* Should be 4 */
    result = shift_right(x, 3);  /* Should be 2 */
    result = shift_right(x, 4);  /* Should be 1 */

    /* Multiply by powers of 2 */
    x = 5;
    result = x << 1;  /* Same as x * 2 = 10 */
    result = x << 2;  /* Same as x * 4 = 20 */
    result = x << 3;  /* Same as x * 8 = 40 */

    /* Divide by powers of 2 */
    x = 64;
    result = x >> 1;  /* Same as x / 2 = 32 */
    result = x >> 2;  /* Same as x / 4 = 16 */
    result = x >> 3;  /* Same as x / 8 = 8 */

    /* Complex expressions */
    x = 0xFF;
    result = (x << 8) | 0x00;  /* Should be 0xFF00 */

    x = 0x1234;
    result = (x >> 8) & 0xFF;  /* Extract high byte: should be 0x12 */

    return result;
}
