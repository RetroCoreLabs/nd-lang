/* Test: Basic Arithmetic Operations
 * Tests: +, -, *, /, % operators
 * Status: Basic functionality test
 */

int add(a, b)
int a, b;
{
    return a + b;
}

int subtract(a, b)
int a, b;
{
    return a - b;
}

int multiply(a, b)
int a, b;
{
    return a * b;
}

int divide(a, b)
int a, b;
{
    return a / b;
}

int modulo(a, b)
int a, b;
{
    return a % b;
}

int main()
{
    int x, y, result;

    /* Test addition */
    x = 10;
    y = 20;
    result = add(x, y);  /* Should be 30 */

    /* Test subtraction */
    result = subtract(y, x);  /* Should be 10 */

    /* Test multiplication */
    result = multiply(x, 5);  /* Should be 50 */

    /* Test division */
    result = divide(y, 4);  /* Should be 5 */

    /* Test modulo */
    result = modulo(y, 7);  /* Should be 6 */

    /* Complex expression */
    result = (x + y) * 2 - 10;  /* Should be 50 */

    /* Mixed operations */
    result = x * 3 + y / 2 - 5;  /* Should be 35 */

    return result;
}
