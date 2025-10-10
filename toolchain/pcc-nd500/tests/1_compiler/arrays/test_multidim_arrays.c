/* Test: Multidimensional Arrays
 * Tests: 2D arrays, 3D arrays, nested indexing
 * Status: Basic functionality test
 */

int simple_2d_array()
{
    int matrix[3][3];
    int result;

    /* Initialize matrix */
    matrix[0][0] = 11;
    matrix[0][1] = 12;
    matrix[0][2] = 13;

    matrix[1][0] = 21;
    matrix[1][1] = 22;
    matrix[1][2] = 23;

    matrix[2][0] = 31;
    matrix[2][1] = 32;
    matrix[2][2] = 33;

    /* Access elements */
    result = matrix[0][0];  /* Should be 11 */
    result = matrix[1][1];  /* Should be 22 */
    result = matrix[2][2];  /* Should be 33 */

    return result;
}

int sum_2d_array()
{
    int matrix[3][3];
    int i, j, sum;

    /* Initialize matrix */
    for (i = 0; i < 3; i = i + 1)
        for (j = 0; j < 3; j = j + 1)
            matrix[i][j] = (i * 10) + j;

    /* Sum all elements */
    sum = 0;
    for (i = 0; i < 3; i = i + 1)
        for (j = 0; j < 3; j = j + 1)
            sum = sum + matrix[i][j];

    return sum;
}

int array_3d()
{
    int cube[2][2][2];
    int result;

    /* Initialize 3D array */
    cube[0][0][0] = 111;
    cube[0][0][1] = 112;
    cube[0][1][0] = 121;
    cube[0][1][1] = 122;
    cube[1][0][0] = 211;
    cube[1][0][1] = 212;
    cube[1][1][0] = 221;
    cube[1][1][1] = 222;

    /* Access elements */
    result = cube[0][0][0];  /* Should be 111 */
    result = cube[1][1][1];  /* Should be 222 */
    result = cube[0][1][0];  /* Should be 121 */

    return result;
}

int matrix_diagonal()
{
    int matrix[4][4];
    int i, sum;

    /* Initialize matrix */
    for (i = 0; i < 4; i = i + 1) {
        matrix[i][i] = i + 1;  /* Diagonal */
    }

    /* Sum diagonal */
    sum = 0;
    for (i = 0; i < 4; i = i + 1)
        sum = sum + matrix[i][i];

    return sum;  /* Should be 1+2+3+4 = 10 */
}

int char_2d_array()
{
    char strings[3][10];
    int result;

    /* First string */
    strings[0][0] = 'H';
    strings[0][1] = 'i';
    strings[0][2] = 0;

    /* Second string */
    strings[1][0] = 'B';
    strings[1][1] = 'y';
    strings[1][2] = 'e';
    strings[1][3] = 0;

    result = strings[0][0];  /* Should be 'H' (72) */
    result = strings[1][2];  /* Should be 'e' (101) */

    return result;
}

int main()
{
    int result;

    /* Test simple 2D array */
    result = simple_2d_array();  /* Should be 33 */

    /* Test sum of 2D array */
    result = sum_2d_array();  /* Should be sum of 0-8 repeated pattern */

    /* Test 3D array */
    result = array_3d();  /* Should be 121 */

    /* Test matrix diagonal */
    result = matrix_diagonal();  /* Should be 10 */

    /* Test 2D char array */
    result = char_2d_array();  /* Should be 101 ('e') */

    return result;
}
