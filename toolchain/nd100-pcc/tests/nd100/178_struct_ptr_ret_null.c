/* Test struct pointer return - null */
struct foo { int a; };
struct foo *test() { return 0; }
int main() { return test() == 0 ? 0 : 1; }
