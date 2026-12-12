/* Test: Comparison Operations
 * Tests: ==, !=, <, >, <=, >= operators
 * Status: Basic functionality test
 */

int equal(a, b)
int a, b;
{
    return a == b;
}

int not_equal(a, b)
int a, b;
{
    return a != b;
}

int less_than(a, b)
int a, b;
{
    return a < b;
}

int greater_than(a, b)
int a, b;
{
    return a > b;
}

int less_equal(a, b)
int a, b;
{
    return a <= b;
}

int greater_equal(a, b)
int a, b;
{
    return a >= b;
}

int main()
{
    int x, y, result;

    /* Test equality */
    x = 10;
    y = 10;
    result = equal(x, y);  /* Should be 1 (true) */

    y = 20;
    result = equal(x, y);  /* Should be 0 (false) */

    /* Test inequality */
    result = not_equal(x, y);  /* Should be 1 (true) */

    y = 10;
    result = not_equal(x, y);  /* Should be 0 (false) */

    /* Test less than */
    x = 5;
    y = 10;
    result = less_than(x, y);  /* Should be 1 (true) */
    result = less_than(y, x);  /* Should be 0 (false) */
    result = less_than(x, x);  /* Should be 0 (false) */

    /* Test greater than */
    result = greater_than(y, x);  /* Should be 1 (true) */
    result = greater_than(x, y);  /* Should be 0 (false) */
    result = greater_than(x, x);  /* Should be 0 (false) */

    /* Test less or equal */
    result = less_equal(x, y);  /* Should be 1 (true) */
    result = less_equal(x, x);  /* Should be 1 (true) */
    result = less_equal(y, x);  /* Should be 0 (false) */

    /* Test greater or equal */
    result = greater_equal(y, x);  /* Should be 1 (true) */
    result = greater_equal(x, x);  /* Should be 1 (true) */
    result = greater_equal(x, y);  /* Should be 0 (false) */

    /* Complex comparisons */
    x = 5;
    y = 10;
    result = (x < y) && (y < 20);  /* Should be 1 */
    result = (x >= 0) && (x <= 10);  /* Should be 1 */

    return result;
}
