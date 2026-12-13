int leaf_get_arg2();

int
main()
{
    int (*fp)();
    int r1, r2;

    r1 = leaf_get_arg2(42, 99);
    if (r1 != 99) return 1;

    fp = leaf_get_arg2;
    r2 = (*fp)(42, 99);
    if (r2 != 99) return 2;

    if (r1 != r2) return 3;

    return 21;
}
