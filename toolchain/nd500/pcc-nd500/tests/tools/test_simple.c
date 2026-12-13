/*
 * Simple test program for toolchain validation
 * Uses K&R C syntax (pre-ANSI, 1988)
 */

int add(a, b)
int a, b;
{
    return a + b;
}

int subtract(a, b)
int a, b;
{
    return a - b;
}

int multiply(a, b)
int a, b;
{
    return a * b;
}

int divide(a, b)
int a, b;
{
    return a / b;
}

int modulo(a, b)
int a, b;
{
    return a % b;
}

int main()
{
    int x, y, z, w, v, result;

    x = add(10, 20);
    y = subtract(20, 10);
    z = multiply(10, 5);
    w = divide(20, 4);
    v = modulo(20, 7);

    result = (x + y) * 2 - 10;
    result = x * 3 + y / 2 - 5;

    return result;
}

