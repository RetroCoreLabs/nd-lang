/* Test: Do-While Loops
 * Tests: do-while loops (execute at least once)
 * Status: Basic functionality test
 */

int sum_to_n(n)
int n;
{
    int sum, i;
    sum = 0;
    i = 1;

    do {
        sum = sum + i;
        i = i + 1;
    } while (i <= n);

    return sum;
}

int execute_once()
{
    int result;
    result = 0;

    /* This should execute once even though condition is false */
    do {
        result = 42;
    } while (0);

    return result;  /* Should be 42 */
}

int test_break(n)
int n;
{
    int i, sum;
    i = 0;
    sum = 0;

    do {
        if (i >= n)
            break;
        sum = sum + i;
        i = i + 1;
    } while (1);

    return sum;
}

int test_continue(n)
int n;
{
    int i, sum;
    i = 0;
    sum = 0;

    do {
        i = i + 1;
        if (i % 2 == 0)
            continue;
        sum = sum + i;
    } while (i < n);

    return sum;  /* Sum of odd numbers */
}

int main()
{
    int result;

    /* Simple do-while */
    result = sum_to_n(10);  /* Should be 55 */

    /* Execute at least once */
    result = execute_once();  /* Should be 42 */

    /* Break statement */
    result = test_break(5);  /* Should be 0+1+2+3+4 = 10 */

    /* Continue statement */
    result = test_continue(10);  /* Should be 1+3+5+7+9 = 25 */

    /* Compare with while: do-while always executes once */
    result = 0;
    do {
        result = 99;
    } while (result < 0);
    /* result should be 99, not 0 */

    return result;
}
