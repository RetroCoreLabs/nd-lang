/* Static struct with long member - static initializer */
struct fs {
	int a;
	long b;
	int c;
};

static struct fs myfs = { 1, 100, 3 };

int main()
{
	if (myfs.a != 1) return 1;
	if (myfs.b != 100) return 2;
	if (myfs.c != 3) return 3;
	return 0;
}
