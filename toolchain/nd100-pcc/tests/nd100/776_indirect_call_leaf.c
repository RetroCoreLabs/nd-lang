int get_second(a, b)
    int a, b;
{
    return b;
}

int get_first(a, b)
    int a, b;
{
    return a;
}

int get_charptr_arg2(s, n)
    char *s;
    int n;
{
    return n;
}

int
main()
{
    int (*fp)();
    int r;
    static int data[4];

    data[0] = 0x4142;

    fp = get_second;
    r = (*fp)(42, 99);
    if (r != 99) return 1;

    fp = get_first;
    r = (*fp)(42, 99);
    if (r != 42) return 2;

    r = get_second(42, 99);
    if (r != 99) return 3;

    fp = get_second;
    r = (*fp)(42, 99);
    if (r != r) return 4;

    fp = get_charptr_arg2;
    r = (*fp)((char *)data, 77);
    if (r != 77) return 5;

    r = get_charptr_arg2((char *)data, 88);
    if (r != 88) return 6;

    fp = get_charptr_arg2;
    r = (*fp)((char *)data, 88);
    if (r != 88) return 7;

    return 21;
}
