/* Test: Comma Operator
 * Tests: Expression sequencing with comma
 * Status: Basic functionality test
 */

int simple_comma()
{
    int x, y, result;

    /* Comma operator evaluates left-to-right, returns rightmost */
    result = (x = 10, y = 20, x + y);

    return result;  /* Should be 30 */
}

int comma_in_assignment()
{
    int x, y, result;

    /* Comma in assignment */
    result = (x = 5, y = 10, x * y);

    return result;  /* Should be 50 */
}

int comma_with_side_effects()
{
    int x, y, result;

    x = 1;
    y = 2;

    /* Multiple side effects in one expression */
    result = (x = x + 1, y = y + 2, x + y);
    /* x becomes 2, y becomes 4, result is 6 */

    return result;  /* Should be 6 */
}

int comma_in_condition()
{
    int x, y, result;

    x = 5;
    y = 10;

    /* Comma in if condition (result is rightmost value) */
    if (x = 1, y = 2, y > x)
        result = 42;
    else
        result = 0;

    return result;  /* Should be 42 */
}

int comma_in_loop()
{
    int i, j, sum;

    sum = 0;

    /* Multiple loop variables with comma */
    for (i = 0, j = 10; i < 5; i = i + 1, j = j - 1) {
        sum = sum + i + j;
    }

    return sum;
}

int comma_in_function_call()
{
    int x, y, result;

    /* Comma before function arguments (needs parentheses) */
    x = 10;
    y = 20;

    /* The comma operator has lower precedence than function call */
    /* So we need to be careful */
    result = (x = 5, y = 10, x + y);

    return result;  /* Should be 15 */
}

int nested_comma()
{
    int a, b, c, result;

    /* Nested comma expressions */
    result = (a = 1, (b = 2, (c = 3, a + b + c)));

    return result;  /* Should be 6 */
}

int comma_with_increment()
{
    int x, y, result;

    x = 5;
    y = 10;

    /* Comma with increment operators */
    result = (x++, y++, x + y);
    /* x becomes 6, y becomes 11, result is 17 */

    return result;  /* Should be 17 */
}

int main()
{
    int result;

    /* Test simple comma */
    result = simple_comma();  /* Should be 30 */

    /* Test comma in assignment */
    result = comma_in_assignment();  /* Should be 50 */

    /* Test comma with side effects */
    result = comma_with_side_effects();  /* Should be 6 */

    /* Test comma in condition */
    result = comma_in_condition();  /* Should be 42 */

    /* Test comma in loop */
    result = comma_in_loop();  /* Should be sum of sequence */

    /* Test comma in function context */
    result = comma_in_function_call();  /* Should be 15 */

    /* Test nested comma */
    result = nested_comma();  /* Should be 6 */

    /* Test comma with increment */
    result = comma_with_increment();  /* Should be 17 */

    return result;
}
