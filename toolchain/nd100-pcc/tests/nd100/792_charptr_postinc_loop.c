/* *p++ = variable inside while loop (shell word-reading pattern) */
int buf[20];

fill(data, n)
	int *data;
	int n;
{
	char *p;
	int i;
	int c;

	p = (char *)buf;
	i = 0;
	while (i < n) {
		c = data[i];
		*p++ = c;
		i = i + 1;
	}
	return (int)p - (int)(char *)buf;
}

main()
{
	int data[5];
	data[0] = 72;
	data[1] = 101;
	data[2] = 108;
	data[3] = 108;
	data[4] = 111;
	return fill(data, 5);
}
