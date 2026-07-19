char buf[8];
char *cp[4];
int idx;
int calls;

feed()
{
	return (calls++ == 0);
}

main()
{
	idx = 0;
	cp[idx] = &buf[4];
	while (feed()) {
		cp[idx]--;
		if (cp[idx] < buf)
			cp[idx] = &buf[7];
	}
	return (cp[idx] - buf);
}
