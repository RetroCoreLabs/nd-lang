int leaf_get_charptr_arg2();

int
main()
{
    int (*fp)();
    int r1, r2;
    static int data[4];

    data[0] = 0x4142;

    r1 = leaf_get_charptr_arg2((char *)data, 77);
    if (r1 != 77) return 1;

    fp = leaf_get_charptr_arg2;
    r2 = (*fp)((char *)data, 77);
    if (r2 != 77) return 2;

    if (r1 != r2) return 3;

    return 21;
}
