/* Test: Recursive Functions
 * Tests: Recursion, stack frames
 * Status: Basic functionality test (NOTE: Blocked by CP-2 for correct behavior)
 */

/* Simple recursion: factorial */
int factorial(n)
int n;
{
    if (n <= 1)
        return 1;
    return n * factorial(n - 1);
}

/* Recursion with accumulator */
int factorial_acc(n, acc)
int n, acc;
{
    if (n <= 1)
        return acc;
    return factorial_acc(n - 1, n * acc);
}

/* Fibonacci sequence */
int fibonacci(n)
int n;
{
    if (n <= 1)
        return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Sum from 1 to n */
int sum_recursive(n)
int n;
{
    if (n <= 0)
        return 0;
    return n + sum_recursive(n - 1);
}

/* Count down */
int countdown(n)
int n;
{
    if (n <= 0)
        return 0;
    return 1 + countdown(n - 1);
}

/* Greatest Common Divisor (Euclidean algorithm) */
int gcd(a, b)
int a, b;
{
    if (b == 0)
        return a;
    return gcd(b, a % b);
}

/* Power function: x^n */
int power(x, n)
int x, n;
{
    if (n == 0)
        return 1;
    if (n == 1)
        return x;
    return x * power(x, n - 1);
}

int main()
{
    int result;

    /* Test factorial */
    result = factorial(5);  /* Should be 120 */
    result = factorial(0);  /* Should be 1 */
    result = factorial(1);  /* Should be 1 */

    /* Test factorial with accumulator */
    result = factorial_acc(5, 1);  /* Should be 120 */

    /* Test Fibonacci (careful: exponential time) */
    result = fibonacci(0);  /* Should be 0 */
    result = fibonacci(1);  /* Should be 1 */
    result = fibonacci(5);  /* Should be 5 (0,1,1,2,3,5) */
    result = fibonacci(7);  /* Should be 13 */

    /* Test sum */
    result = sum_recursive(10);  /* Should be 55 */

    /* Test countdown */
    result = countdown(5);  /* Should be 5 */

    /* Test GCD */
    result = gcd(48, 18);  /* Should be 6 */
    result = gcd(17, 5);   /* Should be 1 */

    /* Test power */
    result = power(2, 8);  /* Should be 256 */
    result = power(3, 3);  /* Should be 27 */
    result = power(5, 0);  /* Should be 1 */

    return result;
}
