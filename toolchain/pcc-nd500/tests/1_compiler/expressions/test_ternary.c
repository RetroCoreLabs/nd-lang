/* Test: Ternary Operator (?:)
 * Tests: Conditional expression operator
 * Status: Basic functionality test
 */

int simple_ternary(x)
int x;
{
    int result;

    result = (x > 0) ? 1 : -1;

    return result;
}

int nested_ternary(x)
int x;
{
    int result;

    /* Nested ternary (less readable but valid) */
    result = (x < 0) ? -1 : ((x == 0) ? 0 : 1);

    return result;
}

int ternary_in_expression(a, b)
int a, b;
{
    int result;

    /* Ternary as part of larger expression */
    result = ((a > b) ? a : b) * 2;

    return result;
}

int ternary_with_function_calls(x)
int x;
{
    int result;

    /* Ternary selecting between expressions */
    result = (x > 10) ? (x * 2) : (x + 10);

    return result;
}

int abs_value(x)
int x;
{
    /* Classic use case: absolute value */
    return (x < 0) ? -x : x;
}

int max(a, b)
int a, b;
{
    /* Maximum of two values */
    return (a > b) ? a : b;
}

int min(a, b)
int a, b;
{
    /* Minimum of two values */
    return (a < b) ? a : b;
}

int sign(x)
int x;
{
    /* Sign function: -1, 0, or 1 */
    return (x < 0) ? -1 : ((x > 0) ? 1 : 0);
}

int main()
{
    int result;

    /* Test simple ternary */
    result = simple_ternary(5);   /* Should be 1 */
    result = simple_ternary(-5);  /* Should be -1 */

    /* Test nested ternary */
    result = nested_ternary(-5);  /* Should be -1 */
    result = nested_ternary(0);   /* Should be 0 */
    result = nested_ternary(5);   /* Should be 1 */

    /* Test ternary in expression */
    result = ternary_in_expression(10, 5);  /* Should be 20 */
    result = ternary_in_expression(5, 10);  /* Should be 20 */

    /* Test ternary with function calls */
    result = ternary_with_function_calls(15);  /* Should be 30 */
    result = ternary_with_function_calls(5);   /* Should be 15 */

    /* Test utility functions */
    result = abs_value(-42);  /* Should be 42 */
    result = abs_value(42);   /* Should be 42 */

    result = max(10, 20);  /* Should be 20 */
    result = max(30, 15);  /* Should be 30 */

    result = min(10, 20);  /* Should be 10 */
    result = min(30, 15);  /* Should be 15 */

    result = sign(-42);  /* Should be -1 */
    result = sign(0);    /* Should be 0 */
    result = sign(42);   /* Should be 1 */

    return result;
}
