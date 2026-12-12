/* Test: If-Else Statements
 * Tests: if, else, nested if, else-if chains
 * Status: Basic functionality test
 */

int simple_if(x)
int x;
{
    int result;
    result = 0;

    if (x > 0)
        result = 1;

    return result;
}

int if_else(x)
int x;
{
    int result;

    if (x > 0)
        result = 1;
    else
        result = -1;

    return result;
}

int else_if_chain(x)
int x;
{
    int result;

    if (x < 0)
        result = -1;
    else if (x == 0)
        result = 0;
    else if (x < 10)
        result = 1;
    else
        result = 2;

    return result;
}

int nested_if(x, y)
int x, y;
{
    int result;
    result = 0;

    if (x > 0) {
        if (y > 0) {
            result = 1;
        } else {
            result = 2;
        }
    } else {
        if (y > 0) {
            result = 3;
        } else {
            result = 4;
        }
    }

    return result;
}

int main()
{
    int result;

    /* Simple if */
    result = simple_if(5);   /* Should be 1 */
    result = simple_if(-5);  /* Should be 0 */

    /* If-else */
    result = if_else(5);   /* Should be 1 */
    result = if_else(-5);  /* Should be -1 */

    /* Else-if chain */
    result = else_if_chain(-5);  /* Should be -1 */
    result = else_if_chain(0);   /* Should be 0 */
    result = else_if_chain(5);   /* Should be 1 */
    result = else_if_chain(15);  /* Should be 2 */

    /* Nested if */
    result = nested_if(5, 5);    /* Should be 1 */
    result = nested_if(5, -5);   /* Should be 2 */
    result = nested_if(-5, 5);   /* Should be 3 */
    result = nested_if(-5, -5);  /* Should be 4 */

    /* Complex conditions */
    if ((result > 0) && (result < 10))
        result = result * 2;

    return result;
}
