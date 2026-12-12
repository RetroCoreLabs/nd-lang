/* Test: Preprocessor Conditional Compilation
 * Tests: #ifdef, #ifndef, #if, #else, #elif, #endif
 * Status: Basic functionality test
 */

/* Define some flags for testing */
#define FEATURE_A
#undef FEATURE_B
#define VERSION 2

/* Test #ifdef */
int test_ifdef()
{
    int result;

#ifdef FEATURE_A
    result = 1;  /* This should be compiled */
#else
    result = 0;
#endif

    return result;  /* Should be 1 */
}

/* Test #ifndef */
int test_ifndef()
{
    int result;

#ifndef FEATURE_B
    result = 2;  /* This should be compiled (FEATURE_B not defined) */
#else
    result = 0;
#endif

    return result;  /* Should be 2 */
}

/* Test #if with expressions */
int test_if_expression()
{
    int result;

#if VERSION == 1
    result = 1;
#else
# if VERSION == 2
    result = 2;  /* This should be compiled */
# else
    result = 0;
# endif
#endif

    return result;  /* Should be 2 */
}

/* Test nested conditionals */
int test_nested()
{
    int result;

#ifdef FEATURE_A
    #ifdef FEATURE_B
        result = 1;
    #else
        result = 2;  /* This should be compiled */
    #endif
#else
    result = 0;
#endif

    return result;  /* Should be 2 */
}

/* Test #if with arithmetic */
int test_if_arithmetic()
{
    int result;

#if (VERSION * 10) > 15
    result = 42;  /* This should be compiled (2 * 10 = 20 > 15) */
#else
    result = 0;
#endif

    return result;  /* Should be 42 */
}

/* Test defined() operator */
int test_defined_operator()
{
    int result;

#if defined(FEATURE_A)
    result = 10;  /* This should be compiled */
#else
    result = 0;
#endif

#if defined(FEATURE_B)
    result = 0;
#else
    result = result + 32;  /* This should be compiled, result = 42 */
#endif

    return result;  /* Should be 42 */
}

/* Test complex conditions */
int test_complex_conditions()
{
    int result;

#if defined(FEATURE_A) && !defined(FEATURE_B)
    result = 100;  /* This should be compiled */
#else
    result = 0;
#endif

    return result;  /* Should be 100 */
}

/* Conditional function definition */
#ifdef FEATURE_A
int conditional_func()
{
    return 42;
}
#else
int conditional_func()
{
    return 0;
}
#endif

int main()
{
    int result;

    /* Test #ifdef */
    result = test_ifdef();  /* Should be 1 */

    /* Test #ifndef */
    result = test_ifndef();  /* Should be 2 */

    /* Test #if expressions */
    result = test_if_expression();  /* Should be 2 */

    /* Test nested conditionals */
    result = test_nested();  /* Should be 2 */

    /* Test #if arithmetic */
    result = test_if_arithmetic();  /* Should be 42 */

    /* Test defined() operator */
    result = test_defined_operator();  /* Should be 42 */

    /* Test complex conditions */
    result = test_complex_conditions();  /* Should be 100 */

    /* Test conditional function */
    result = conditional_func();  /* Should be 42 */

    return result;
}
