/* Test: Increment and Decrement Operators
 * Tests: ++, -- (prefix and postfix)
 * Status: Basic functionality test
 */

int main()
{
    int x, y, result;

    /* Test postfix increment */
    x = 10;
    y = x++;  /* y should be 10, x should be 11 */

    /* Test prefix increment */
    x = 10;
    y = ++x;  /* y should be 11, x should be 11 */

    /* Test postfix decrement */
    x = 10;
    y = x--;  /* y should be 10, x should be 9 */

    /* Test prefix decrement */
    x = 10;
    y = --x;  /* y should be 9, x should be 9 */

    /* Increment in expression */
    x = 5;
    result = x++ + x++;  /* Should be 5 + 6 = 11, x becomes 7 */

    /* Prefix in expression */
    x = 5;
    result = ++x + ++x;  /* Should be 6 + 7 = 13, x becomes 7 */

    /* Mixed operations */
    x = 10;
    result = (x++ * 2) + (++x);  /* Should be 20 + 12 = 32 */

    return result;
}
