/* Test: Array Operations
 * Tests: Array declarations, indexing, initialization
 * Status: Basic functionality test
 */

int simple_array()
{
    int arr[5];
    int result;

    arr[0] = 10;
    arr[1] = 20;
    arr[2] = 30;
    arr[3] = 40;
    arr[4] = 50;

    result = arr[0];  /* Should be 10 */
    result = arr[2];  /* Should be 30 */
    result = arr[4];  /* Should be 50 */

    return result;
}

int array_loop()
{
    int arr[5];
    int i, sum;

    /* Initialize array */
    for (i = 0; i < 5; i = i + 1)
        arr[i] = i * 10;

    /* Sum array elements */
    sum = 0;
    for (i = 0; i < 5; i = i + 1)
        sum = sum + arr[i];

    return sum;  /* Should be 0+10+20+30+40 = 100 */
}

int array_parameter(arr, size)
int arr[];
int size;
{
    int i, sum;

    sum = 0;
    for (i = 0; i < size; i = i + 1)
        sum = sum + arr[i];

    return sum;
}

int array_modify(arr, size, value)
int arr[];
int size, value;
{
    int i;

    for (i = 0; i < size; i = i + 1)
        arr[i] = value;

    return 0;
}

int char_array()
{
    char buf[10];
    int i, result;

    buf[0] = 'H';
    buf[1] = 'e';
    buf[2] = 'l';
    buf[3] = 'l';
    buf[4] = 'o';
    buf[5] = 0;

    result = buf[0];  /* Should be 'H' (72) */
    result = buf[4];  /* Should be 'o' (111) */

    return result;
}

int main()
{
    int result;
    int numbers[5];
    int i;

    /* Test simple array */
    result = simple_array();  /* Should be 50 */

    /* Test array with loop */
    result = array_loop();  /* Should be 100 */

    /* Test array as parameter */
    for (i = 0; i < 5; i = i + 1)
        numbers[i] = i + 1;
    result = array_parameter(numbers, 5);  /* Should be 15 */

    /* Test array modification */
    array_modify(numbers, 5, 42);
    result = numbers[0];  /* Should be 42 */
    result = numbers[4];  /* Should be 42 */

    /* Test char array */
    result = char_array();  /* Should be 111 ('o') */

    /* Test computed index */
    numbers[0] = 100;
    numbers[1] = 200;
    numbers[2] = 300;
    i = 1;
    result = numbers[i];  /* Should be 200 */
    result = numbers[i + 1];  /* Should be 300 */

    return result;
}
