/*
 * Simple test program for toolchain validation
 */

int add(int a, int b) {
    return a + b;
}

int subtract(int a, int b) {
    return a - b;
}

int main() {
    int x = add(5, 3);
    int y = subtract(10, 4);
    return x + y;
}

