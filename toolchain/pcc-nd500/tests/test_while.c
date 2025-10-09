/* Test: While Loops
 * Tests: while loops, break, continue
 * Status: Basic functionality test
 */

int sum_to_n(n)
int n;
{
    int sum, i;
    sum = 0;
    i = 1;

    while (i <= n) {
        sum = sum + i;
        i = i + 1;
    }

    return sum;
}

int count_down(n)
int n;
{
    int count;
    count = 0;

    while (n > 0) {
        count = count + 1;
        n = n - 1;
    }

    return count;
}

int test_break(n)
int n;
{
    int i, sum;
    i = 0;
    sum = 0;

    while (1) {
        if (i >= n)
            break;
        sum = sum + i;
        i = i + 1;
    }

    return sum;
}

int test_continue(n)
int n;
{
    int i, sum;
    i = 0;
    sum = 0;

    while (i < n) {
        i = i + 1;
        if (i % 2 == 0)
            continue;
        sum = sum + i;
    }

    return sum;  /* Sum of odd numbers */
}

int nested_while(n)
int n;
{
    int i, j, sum;
    i = 0;
    sum = 0;

    while (i < n) {
        j = 0;
        while (j < n) {
            sum = sum + 1;
            j = j + 1;
        }
        i = i + 1;
    }

    return sum;  /* Should be n * n */
}

int main()
{
    int result;

    /* Simple while loop */
    result = sum_to_n(10);  /* Should be 55 (1+2+...+10) */

    /* Count down */
    result = count_down(5);  /* Should be 5 */

    /* Break statement */
    result = test_break(5);  /* Should be 0+1+2+3+4 = 10 */

    /* Continue statement */
    result = test_continue(10);  /* Should be 1+3+5+7+9 = 25 */

    /* Nested while */
    result = nested_while(3);  /* Should be 9 */

    /* Empty while body */
    result = 10;
    while (result > 0)
        result = result - 1;
    /* result should be 0 */

    return result;
}
