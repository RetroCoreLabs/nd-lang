/* Test: For Loops
 * Tests: for loops, break, continue
 * Status: Basic functionality test
 */

int sum_to_n(n)
int n;
{
    int sum, i;
    sum = 0;

    for (i = 1; i <= n; i = i + 1) {
        sum = sum + i;
    }

    return sum;
}

int count_even(n)
int n;
{
    int count, i;
    count = 0;

    for (i = 0; i <= n; i = i + 2) {
        count = count + 1;
    }

    return count;
}

int test_break(n)
int n;
{
    int i, sum;
    sum = 0;

    for (i = 0; i < n; i = i + 1) {
        if (i == 5)
            break;
        sum = sum + i;
    }

    return sum;  /* Should stop at i=5 */
}

int test_continue(n)
int n;
{
    int i, sum;
    sum = 0;

    for (i = 0; i < n; i = i + 1) {
        if (i % 2 == 0)
            continue;
        sum = sum + i;
    }

    return sum;  /* Sum of odd numbers */
}

int nested_for(n)
int n;
{
    int i, j, sum;
    sum = 0;

    for (i = 0; i < n; i = i + 1) {
        for (j = 0; j < n; j = j + 1) {
            sum = sum + 1;
        }
    }

    return sum;  /* Should be n * n */
}

int empty_parts()
{
    int i, sum;
    i = 0;
    sum = 0;

    /* For loop with empty init */
    for (; i < 5; i = i + 1)
        sum = sum + i;

    /* For loop with empty condition (infinite loop with break) */
    i = 0;
    for (;;) {
        if (i >= 3)
            break;
        sum = sum + i;
        i = i + 1;
    }

    return sum;
}

int main()
{
    int result;

    /* Simple for loop */
    result = sum_to_n(10);  /* Should be 55 */

    /* Count even numbers */
    result = count_even(10);  /* Should be 6 (0,2,4,6,8,10) */

    /* Break statement */
    result = test_break(10);  /* Should be 0+1+2+3+4 = 10 */

    /* Continue statement */
    result = test_continue(10);  /* Should be 1+3+5+7+9 = 25 */

    /* Nested for */
    result = nested_for(4);  /* Should be 16 */

    /* Empty parts */
    result = empty_parts();  /* Should be 13 */

    return result;
}
