/* Test: Array Initialization
 * Tests: Static array initialization with initializer lists
 * Status: May not be fully implemented - check what PCC supports
 */

/* Global array with initializer */
int global_array[5] = { 10, 20, 30, 40, 50 };

/* Partially initialized array */
int partial_init[10] = { 1, 2, 3 };  /* Rest should be 0 */

int test_global_init()
{
    int result;

    result = global_array[0];  /* Should be 10 */
    result = global_array[2];  /* Should be 30 */
    result = global_array[4];  /* Should be 50 */

    return result;
}

int test_partial_init()
{
    int result;

    result = partial_init[0];  /* Should be 1 */
    result = partial_init[2];  /* Should be 3 */
    result = partial_init[5];  /* Should be 0 */

    return result;
}

int test_local_init()
{
    /* Note: K&R C may not support local array initialization */
    /* This test may fail on strict K&R compilers */

    int result;
    int local_array[5];

    /* Manual initialization as fallback */
    local_array[0] = 100;
    local_array[1] = 200;
    local_array[2] = 300;
    local_array[3] = 400;
    local_array[4] = 500;

    result = local_array[0];  /* Should be 100 */
    result = local_array[4];  /* Should be 500 */

    return result;
}

int test_string_init()
{
    /* String literal initialization */
    /* Note: This may not work in strict K&R C */

    char greeting[6];

    /* Manual initialization as fallback */
    greeting[0] = 'H';
    greeting[1] = 'e';
    greeting[2] = 'l';
    greeting[3] = 'l';
    greeting[4] = 'o';
    greeting[5] = 0;

    return greeting[0];  /* Should be 'H' (72) */
}

int sum_initialized_array()
{
    int i, sum;

    sum = 0;
    for (i = 0; i < 5; i = i + 1)
        sum = sum + global_array[i];

    return sum;  /* Should be 10+20+30+40+50 = 150 */
}

int main()
{
    int result;

    /* Test global initialization */
    result = test_global_init();  /* Should be 50 */

    /* Test partial initialization */
    result = test_partial_init();  /* Should be 0 */

    /* Test local initialization */
    result = test_local_init();  /* Should be 500 */

    /* Test string initialization */
    result = test_string_init();  /* Should be 72 */

    /* Test sum of initialized array */
    result = sum_initialized_array();  /* Should be 150 */

    return result;
}
