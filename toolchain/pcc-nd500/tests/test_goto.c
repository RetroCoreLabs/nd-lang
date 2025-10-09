/* Test: Goto and Labels
 * Tests: goto statements, labels
 * Status: Basic functionality test
 */

int simple_goto()
{
    int result;
    result = 0;

    goto skip;
    result = 42;  /* This should be skipped */

skip:
    result = result + 10;
    return result;  /* Should be 10 */
}

int forward_jump(n)
int n;
{
    int result;
    result = 0;

    if (n < 0)
        goto negative;

    result = n;
    goto done;

negative:
    result = -n;

done:
    return result;  /* Absolute value */
}

int backward_jump(n)
int n;
{
    int i, sum;
    i = 0;
    sum = 0;

loop:
    sum = sum + i;
    i = i + 1;
    if (i <= n)
        goto loop;

    return sum;  /* Sum from 0 to n */
}

int nested_goto(x, y)
int x, y;
{
    int result;
    result = 0;

    if (x < 0)
        goto error;

    if (y < 0)
        goto error;

    result = x + y;
    goto done;

error:
    result = -1;

done:
    return result;
}

int break_with_goto(n)
int n;
{
    int i, j, sum;
    i = 0;
    sum = 0;

outer:
    if (i >= n)
        goto done;

    j = 0;

inner:
    if (j >= n)
        goto next_i;

    sum = sum + 1;

    /* Break out of both loops if sum exceeds 10 */
    if (sum > 10)
        goto done;

    j = j + 1;
    goto inner;

next_i:
    i = i + 1;
    goto outer;

done:
    return sum;
}

int main()
{
    int result;

    /* Simple goto */
    result = simple_goto();  /* Should be 10 */

    /* Forward jump */
    result = forward_jump(5);   /* Should be 5 */
    result = forward_jump(-5);  /* Should be 5 */

    /* Backward jump (loop) */
    result = backward_jump(10);  /* Should be 55 */

    /* Nested goto */
    result = nested_goto(5, 10);   /* Should be 15 */
    result = nested_goto(-5, 10);  /* Should be -1 */
    result = nested_goto(5, -10);  /* Should be -1 */

    /* Break with goto */
    result = break_with_goto(5);  /* Should be 11 */

    return result;
}
