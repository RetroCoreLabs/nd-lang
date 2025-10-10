/* Test: Preprocessor #include
 * Tests: File inclusion (if system headers are available)
 * Status: Basic functionality test
 *
 * NOTE: This test may fail if system headers are not available
 * PCC-ND500 is targeting a custom environment
 */

/* Try to include a test header */
/* #include "test_header.h" */

/* Define our own simple "header" via macros */
#define HEADER_CONSTANT 42
#define HEADER_FUNC(x) ((x) * 2)

int test_include_simulation()
{
    int result;

    /* Use "included" definitions */
    result = HEADER_CONSTANT;  /* Should be 42 */
    result = HEADER_FUNC(21);  /* Should be 42 */

    return result;
}

/* Multiple inclusion guard pattern (common pattern) */
#ifndef TEST_MULTI_INCLUDE_H
#define TEST_MULTI_INCLUDE_H

#define GUARDED_VALUE 100

#endif  /* TEST_MULTI_INCLUDE_H */

int test_include_guard()
{
    int result;

    result = GUARDED_VALUE;  /* Should be 100 */

    return result;
}

int main()
{
    int result;

    /* Test simulated include */
    result = test_include_simulation();  /* Should be 42 */

    /* Test include guard pattern */
    result = test_include_guard();  /* Should be 100 */

    return result;
}
