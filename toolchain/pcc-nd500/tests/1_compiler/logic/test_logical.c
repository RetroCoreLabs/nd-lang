/* Test: Logical Operations
 * Tests: &&, ||, ! operators
 * Status: Basic functionality test
 */

int logical_and(a, b)
int a, b;
{
    return a && b;
}

int logical_or(a, b)
int a, b;
{
    return a || b;
}

int logical_not(x)
int x;
{
    return !x;
}

int main()
{
    int x, y, result;

    /* Test logical AND */
    x = 1;
    y = 1;
    result = logical_and(x, y);  /* Should be 1 (true) */

    x = 1;
    y = 0;
    result = logical_and(x, y);  /* Should be 0 (false) */

    x = 0;
    y = 0;
    result = logical_and(x, y);  /* Should be 0 (false) */

    /* Test logical OR */
    x = 1;
    y = 1;
    result = logical_or(x, y);  /* Should be 1 (true) */

    x = 1;
    y = 0;
    result = logical_or(x, y);  /* Should be 1 (true) */

    x = 0;
    y = 0;
    result = logical_or(x, y);  /* Should be 0 (false) */

    /* Test logical NOT */
    x = 0;
    result = logical_not(x);  /* Should be 1 (true) */

    x = 42;
    result = logical_not(x);  /* Should be 0 (false) */

    /* Complex expression */
    x = 5;
    y = 10;
    result = (x > 0) && (y < 20);  /* Should be 1 (true) */

    result = (x < 0) || (y > 5);  /* Should be 1 (true) */

    /* De Morgan's laws */
    result = !(x && y);  /* Should be equivalent to !x || !y */
    result = !(x || y);  /* Should be equivalent to !x && !y */

    return result;
}
