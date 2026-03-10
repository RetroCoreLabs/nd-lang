/* Static struct with long member - runtime assignment */
struct fs {
	int a;
	long b;
	int c;
};

static struct fs myfs;

int main()
{
	myfs.a = 1;
	myfs.b = 100;
	myfs.c = 3;
	if (myfs.a != 1) return 1;
	if (myfs.b != 100) return 2;
	if (myfs.c != 3) return 3;
	return 0;
}
