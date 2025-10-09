/* Test: Basic Pointer Operations
 * Tests: Pointer declarations, address-of, dereference
 * Status: Basic functionality test
 */

int simple_pointer()
{
    int x, *p, result;

    x = 42;
    p = &x;  /* p points to x */
    result = *p;  /* Dereference: should be 42 */

    return result;
}

int pointer_modify()
{
    int x, *p;

    x = 10;
    p = &x;
    *p = 42;  /* Modify x through pointer */

    return x;  /* Should be 42 */
}

int pointer_swap(a, b)
int *a, *b;
{
    int temp;

    temp = *a;
    *a = *b;
    *b = temp;

    return 0;
}

int pointer_arithmetic_int()
{
    int arr[5], *p, result;

    arr[0] = 10;
    arr[1] = 20;
    arr[2] = 30;
    arr[3] = 40;
    arr[4] = 50;

    p = arr;  /* Point to first element */
    result = *p;  /* Should be 10 */

    p = p + 1;  /* Move to second element */
    result = *p;  /* Should be 20 */

    p = p + 2;  /* Move to fourth element */
    result = *p;  /* Should be 40 */

    return result;
}

int pointer_comparison()
{
    int x, y, *p1, *p2, result;

    x = 10;
    y = 20;

    p1 = &x;
    p2 = &x;

    /* Test equality */
    if (p1 == p2)
        result = 1;
    else
        result = 0;
    /* result should be 1 */

    p2 = &y;

    /* Test inequality */
    if (p1 != p2)
        result = 2;
    else
        result = 0;
    /* result should be 2 */

    return result;
}

int null_pointer()
{
    int *p;

    p = 0;  /* NULL pointer */

    if (p == 0)
        return 42;
    else
        return 0;
}

int main()
{
    int result, a, b;

    /* Test simple pointer */
    result = simple_pointer();  /* Should be 42 */

    /* Test pointer modification */
    result = pointer_modify();  /* Should be 42 */

    /* Test pointer swap */
    a = 10;
    b = 20;
    pointer_swap(&a, &b);
    result = a;  /* Should be 20 */
    result = b;  /* Should be 10 */

    /* Test pointer arithmetic with ints */
    result = pointer_arithmetic_int();  /* Should be 40 */

    /* Test pointer comparison */
    result = pointer_comparison();  /* Should be 2 */

    /* Test null pointer */
    result = null_pointer();  /* Should be 42 */

    return result;
}
