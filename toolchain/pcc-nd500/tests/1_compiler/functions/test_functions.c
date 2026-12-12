/* Test: Basic Function Calls
 * Tests: Function definitions, calls, return values
 * Status: Basic functionality test (NOTE: Blocked by CP-2 for complex cases)
 */

/* Simple function with no parameters */
int get_constant()
{
    return 42;
}

/* Function with single parameter */
int double_it(x)
int x;
{
    return x * 2;
}

/* Function with multiple parameters */
int add(a, b)
int a, b;
{
    return a + b;
}

/* Function with three parameters */
int add_three(a, b, c)
int a, b, c;
{
    return a + b + c;
}

/* Function calling another function */
int add_and_double(a, b)
int a, b;
{
    int sum;
    sum = add(a, b);
    return double_it(sum);
}

/* Function with local variables */
int complex_calc(x, y)
int x, y;
{
    int temp1, temp2, result;

    temp1 = x * 2;
    temp2 = y * 3;
    result = temp1 + temp2;

    return result;
}

/* Function with multiple return points */
int abs_value(x)
int x;
{
    if (x < 0)
        return -x;
    return x;
}

/* Void-like function (returns nothing useful) */
int do_nothing()
{
    int x;
    x = 42;
    return 0;
}

int main()
{
    int result;

    /* Test simple function call */
    result = get_constant();  /* Should be 42 */

    /* Test single parameter */
    result = double_it(21);  /* Should be 42 */

    /* Test two parameters */
    result = add(10, 32);  /* Should be 42 */

    /* Test three parameters */
    result = add_three(10, 20, 12);  /* Should be 42 */

    /* Test nested calls */
    result = add_and_double(10, 11);  /* Should be 42 */

    /* Test complex calculation */
    result = complex_calc(7, 8);  /* Should be 38 */

    /* Test multiple returns */
    result = abs_value(-42);  /* Should be 42 */
    result = abs_value(42);   /* Should be 42 */

    /* Test void-like function */
    result = do_nothing();  /* Should be 0 */

    return result;
}
