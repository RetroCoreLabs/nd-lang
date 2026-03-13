/*
 * Fix #82: char* dereference with post-increment
 * while (*s) cnputc(*s++);
 * char pointer is 2-word (T=word addr, X=byte index)
 * post-increment must advance byte pointer correctly
 */

int output[8];
int outpos;

void cnputc(c)
int c;
{
	output[outpos] = c;
	outpos = outpos + 1;
}

void print(s)
char *s;
{
	while (*s)
		cnputc(*s++);
}

int main()
{
	int i;
	outpos = 0;
	print("Hello");
	/* H=72 e=101 l=108 l=108 o=111 */
	if (outpos != 5) return 1;
	if (output[0] != 72) return 2;
	if (output[1] != 101) return 3;
	if (output[2] != 108) return 4;
	if (output[3] != 108) return 5;
	if (output[4] != 111) return 6;
	return 0;
}
