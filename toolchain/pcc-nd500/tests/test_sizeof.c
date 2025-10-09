/* Test: sizeof Operator
 * Tests: sizeof for various types and expressions
 * Status: Basic functionality test
 */

struct point {
    int x;
    int y;
};

struct mixed {
    char c;
    int i;
    short s;
};

int sizeof_basic_types()
{
    int result;

    /* Basic type sizes (ND-500 specific) */
    result = sizeof(char);   /* Should be 1 byte */
    result = sizeof(short);  /* Should be 2 bytes (16-bit) */
    result = sizeof(int);    /* Should be 4 bytes (32-bit) */
    result = sizeof(long);   /* Should be 4 bytes (32-bit) */

    /* Note: On ND-500, sizeof(int) == sizeof(long) == 4 */

    return result;
}

int sizeof_pointers()
{
    int result;

    result = sizeof(int *);    /* Should be 4 bytes (32-bit pointer) */
    result = sizeof(char *);   /* Should be 4 bytes (or 5 for byte ptr?) */
    result = sizeof(short *);  /* Should be 4 bytes */

    return result;
}

int sizeof_arrays()
{
    int arr[10];
    char buf[20];
    int result;

    result = sizeof(arr);  /* Should be 10 * 4 = 40 bytes */
    result = sizeof(buf);  /* Should be 20 bytes */

    /* Array element count */
    result = sizeof(arr) / sizeof(arr[0]);  /* Should be 10 */
    result = sizeof(buf) / sizeof(buf[0]);  /* Should be 20 */

    return result;
}

int sizeof_structs()
{
    struct point p;
    struct mixed m;
    int result;

    result = sizeof(struct point);  /* Should be 8 (two ints) */

    /* Mixed struct (may have padding) */
    result = sizeof(struct mixed);  /* Implementation-dependent */

    result = sizeof(p);  /* Should be same as sizeof(struct point) */

    return result;
}

int sizeof_expressions()
{
    int x, y;
    int result;

    x = 42;

    /* sizeof of expression */
    result = sizeof(x);       /* Should be 4 */
    result = sizeof(x + y);   /* Should be 4 (int + int = int) */
    result = sizeof(x * 2);   /* Should be 4 */

    /* sizeof does NOT evaluate expression */
    result = sizeof(x++);  /* x is NOT incremented! */
    /* x should still be 42 */

    return result;
}

int array_loop_with_sizeof()
{
    int arr[5], i, sum;
    int count;

    arr[0] = 10;
    arr[1] = 20;
    arr[2] = 30;
    arr[3] = 40;
    arr[4] = 50;

    count = sizeof(arr) / sizeof(arr[0]);

    sum = 0;
    for (i = 0; i < count; i = i + 1)
        sum = sum + arr[i];

    return sum;  /* Should be 150 */
}

int main()
{
    int result;

    /* Test sizeof basic types */
    result = sizeof_basic_types();  /* Should be 4 */

    /* Test sizeof pointers */
    result = sizeof_pointers();  /* Should be 4 */

    /* Test sizeof arrays */
    result = sizeof_arrays();  /* Should be 20 */

    /* Test sizeof structs */
    result = sizeof_structs();  /* Should be 8 or more */

    /* Test sizeof expressions */
    result = sizeof_expressions();  /* Should be 4 */

    /* Test practical use of sizeof */
    result = array_loop_with_sizeof();  /* Should be 150 */

    return result;
}
