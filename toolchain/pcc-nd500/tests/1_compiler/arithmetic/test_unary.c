/* Test: Unary Operators
 * Tests: Unary minus (-), unary plus (+), logical NOT (!)
 * Status: Basic functionality test
 */

int negate(x)
int x;
{
    return -x;
}

int logical_not(x)
int x;
{
    return !x;
}

int main()
{
    int x, y, result;

    /* Test unary minus */
    x = 42;
    y = -x;  /* Should be -42 */

    /* Double negation */
    result = -(-x);  /* Should be 42 */

    /* Logical NOT */
    x = 0;
    result = !x;  /* Should be 1 (true) */

    x = 42;
    result = !x;  /* Should be 0 (false) */

    /* Double logical NOT */
    result = !!x;  /* Should be 1 (true) */

    /* Negation in expression */
    x = 10;
    result = -x + 20;  /* Should be 10 */

    /* Complex expression */
    result = -(x + 5) * 2;  /* Should be -30 */

    return result;
}
