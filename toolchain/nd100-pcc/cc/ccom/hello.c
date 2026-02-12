void
putch(int d)
{
	int tv;

	do {
		asm("iox 0306" : "=a"(tv));
	} while ((tv & 010) == 0);
	asm("iox 0305" : : "a"(d));
}

void
putstr(char *s)
{
	while (*s)
		putch(*s++);
}

main()
{
	putstr("Hello World\n");
}


