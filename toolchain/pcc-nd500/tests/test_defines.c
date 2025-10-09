/* Test: Preprocessor #define
 * Tests: Macro definitions, constants, function-like macros
 * Status: Basic functionality test
 */

/* Simple constant definitions */
#define FORTY_TWO 42
#define MAX_SIZE 100
#define TRUE 1
#define FALSE 0

/* Expression macros */
#define DOUBLE(x) ((x) * 2)
#define ADD(a, b) ((a) + (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* String-like macros */
#define SUCCESS 0
#define FAILURE -1

/* Nested macros */
#define QUAD(x) DOUBLE(DOUBLE(x))

/* Macro with side effects (dangerous!) */
#define INCREMENT(x) ((x) + 1)

int test_simple_defines()
{
    int result;

    result = FORTY_TWO;  /* Should be 42 */
    result = MAX_SIZE;   /* Should be 100 */
    result = TRUE;       /* Should be 1 */
    result = FALSE;      /* Should be 0 */

    return result;
}

int test_expression_macros()
{
    int x, y, result;

    x = 10;
    y = 20;

    result = DOUBLE(x);    /* Should be 20 */
    result = ADD(x, y);    /* Should be 30 */
    result = MAX(x, y);    /* Should be 20 */
    result = MIN(x, y);    /* Should be 10 */

    return result;
}

int test_nested_macros()
{
    int x, result;

    x = 5;
    result = QUAD(x);  /* Should be 20 (5 * 2 * 2) */

    return result;
}

int test_macro_in_expression()
{
    int result;

    /* Macros in complex expressions */
    result = DOUBLE(10) + DOUBLE(5);  /* Should be 30 */
    result = ADD(DOUBLE(5), INCREMENT(4));  /* Should be 15 */

    return result;
}

/* Conditional compilation with defines */
#define USE_FEATURE

int test_conditional_define()
{
    int result;

#ifdef USE_FEATURE
    result = 42;
#else
    result = 0;
#endif

    return result;  /* Should be 42 */
}

/* Undefine and redefine */
#undef FORTY_TWO
#define FORTY_TWO 84

int test_undef_redefine()
{
    int result;

    result = FORTY_TWO;  /* Should be 84 (redefined) */

    return result;
}

int main()
{
    int result;

    /* Test simple defines */
    result = test_simple_defines();  /* Should be 0 */

    /* Test expression macros */
    result = test_expression_macros();  /* Should be 10 */

    /* Test nested macros */
    result = test_nested_macros();  /* Should be 20 */

    /* Test macros in expressions */
    result = test_macro_in_expression();  /* Should be 15 */

    /* Test conditional defines */
    result = test_conditional_define();  /* Should be 42 */

    /* Test undef/redefine */
    result = test_undef_redefine();  /* Should be 84 */

    return result;
}
