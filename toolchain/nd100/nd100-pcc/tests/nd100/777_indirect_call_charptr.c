int Lflg;

int other_func(s, n)
    char *s;
    int n;
{
    return n + 1;
}

int get_arg2(s, n)
    char *s;
    int n;
{
    return n;
}

int get_both(s, n)
    char *s;
    int n;
{
    int c;
    c = *s;
    return c + n;
}

int
gstat(fp, file, statarg)
    int *fp;
    char *file;
    int statarg;
{
    int (*statf)();
    int r;

    statf = Lflg ? other_func : get_arg2;

    r = get_arg2(file, statarg);
    if (r != statarg) return 1;

    r = (*statf)(file, statarg);
    if (r != statarg) return 2;

    return 0;
}

int
main()
{
    static int data[4];
    int r;

    data[0] = 0x4142;
    Lflg = 0;

    r = gstat(data, (char *)data, 99);
    if (r != 0) return r;

    return 21;
}
