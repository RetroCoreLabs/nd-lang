int ret_zero() { return 0; }
int ret_one() { return 1; }

main() {
    if (ret_zero())
        return 1;
    if (!ret_one())
        return 2;
    return 42;
}
