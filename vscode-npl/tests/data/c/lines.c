int twice(a)
int a;
{
    return a * 2;
}

int sum(n)
int n;
{
    int i, t;
    t = 0;
    for (i = 1; i <= n; i++) {

        if (t > 10)
            t = t - 1;
        else
            t = t + twice(i);
    }
    while (t > 100)
        t = t / 2;
    return t;
}
