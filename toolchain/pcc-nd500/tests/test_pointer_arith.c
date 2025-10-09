/* Test: Pointer Arithmetic
 * Tests: Pointer addition, subtraction, difference
 * Status: Basic functionality test
 */

int pointer_addition()
{
    int arr[10], *p, result;

    arr[0] = 100;
    arr[1] = 101;
    arr[2] = 102;
    arr[5] = 105;

    p = arr;
    result = *p;  /* Should be 100 */

    result = *(p + 1);  /* Should be 101 */
    result = *(p + 2);  /* Should be 102 */
    result = *(p + 5);  /* Should be 105 */

    return result;
}

int pointer_subtraction()
{
    int arr[10], *p, result;

    arr[5] = 55;
    arr[4] = 44;
    arr[3] = 33;

    p = &arr[5];
    result = *p;  /* Should be 55 */

    result = *(p - 1);  /* Should be 44 */
    result = *(p - 2);  /* Should be 33 */

    return result;
}

int pointer_difference()
{
    int arr[10], *p1, *p2, diff;

    p1 = &arr[0];
    p2 = &arr[5];

    diff = p2 - p1;  /* Should be 5 */

    return diff;
}

int array_pointer_equivalence()
{
    int arr[5], result;

    arr[0] = 10;
    arr[1] = 20;
    arr[2] = 30;
    arr[3] = 40;
    arr[4] = 50;

    /* arr[i] is equivalent to *(arr + i) */
    result = *(arr + 0);  /* Should be 10 */
    result = *(arr + 1);  /* Should be 20 */
    result = *(arr + 4);  /* Should be 50 */

    /* Also equivalent: i[arr] */
    result = 2[arr];  /* Should be 30 */

    return result;
}

int pointer_increment()
{
    int arr[5], *p, result;

    arr[0] = 10;
    arr[1] = 20;
    arr[2] = 30;

    p = arr;

    result = *p++;  /* Post-increment: use then move, should be 10 */
    result = *p;    /* Should be 20 */

    result = *++p;  /* Pre-increment: move then use, should be 30 */

    return result;
}

int pointer_decrement()
{
    int arr[5], *p, result;

    arr[0] = 10;
    arr[1] = 20;
    arr[2] = 30;

    p = &arr[2];

    result = *p--;  /* Post-decrement: use then move, should be 30 */
    result = *p;    /* Should be 20 */

    result = *--p;  /* Pre-decrement: move then use, should be 10 */

    return result;
}

int main()
{
    int result;

    /* Test pointer addition */
    result = pointer_addition();  /* Should be 105 */

    /* Test pointer subtraction */
    result = pointer_subtraction();  /* Should be 33 */

    /* Test pointer difference */
    result = pointer_difference();  /* Should be 5 */

    /* Test array-pointer equivalence */
    result = array_pointer_equivalence();  /* Should be 30 */

    /* Test pointer increment */
    result = pointer_increment();  /* Should be 30 */

    /* Test pointer decrement */
    result = pointer_decrement();  /* Should be 10 */

    return result;
}
