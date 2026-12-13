/* Test: Function Parameters
 * Tests: Various parameter passing scenarios
 * Status: Basic functionality test (NOTE: Blocked by CP-2 for full testing)
 */

/* No parameters */
int no_params()
{
    return 42;
}

/* Single parameter */
int one_param(a)
int a;
{
    return a + 1;
}

/* Two parameters */
int two_params(a, b)
int a, b;
{
    return a + b;
}

/* Three parameters */
int three_params(a, b, c)
int a, b, c;
{
    return a + b + c;
}

/* Four parameters */
int four_params(a, b, c, d)
int a, b, c, d;
{
    return a + b + c + d;
}

/* Five parameters */
int five_params(a, b, c, d, e)
int a, b, c, d, e;
{
    return a + b + c + d + e;
}

/* Parameters are passed by value */
int modify_param(x)
int x;
{
    x = x + 10;  /* This should not affect caller's variable */
    return x;
}

/* Complex parameter expression */
int complex_params(a, b, c)
int a, b, c;
{
    int result;
    result = (a * b) + (c / 2);
    return result;
}

/* Nested function calls with parameters */
int call_with_result(x)
int x;
{
    return two_params(x, one_param(x));
}

int main()
{
    int result, x;

    /* Test no parameters */
    result = no_params();  /* Should be 42 */

    /* Test one parameter */
    result = one_param(41);  /* Should be 42 */

    /* Test two parameters */
    result = two_params(20, 22);  /* Should be 42 */

    /* Test three parameters */
    result = three_params(10, 20, 12);  /* Should be 42 */

    /* Test four parameters */
    result = four_params(10, 10, 11, 11);  /* Should be 42 */

    /* Test five parameters */
    result = five_params(8, 8, 8, 9, 9);  /* Should be 42 */

    /* Test pass by value */
    x = 32;
    result = modify_param(x);  /* Should be 42 */
    /* x should still be 32, not 42 */

    /* Test complex parameters */
    result = complex_params(4, 10, 4);  /* Should be 42 */

    /* Test nested calls */
    result = call_with_result(10);  /* Should be 10 + (10+1) = 21 */

    /* Test parameter expressions */
    result = two_params(10 + 5, 20 + 7);  /* Should be 42 */
    result = three_params(1 * 10, 2 * 10, 3 * 4);  /* Should be 42 */

    return result;
}
