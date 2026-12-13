/* Static struct with all long members - global and local static */
struct fs {
	long x;
	long y;
	long z;
};

static struct fs g = { 1000, 2000, 3000 };

int f()
{
	static struct fs local_fs = { 10, 20, 30 };
	if (local_fs.x != 10) return 1;
	if (local_fs.y != 20) return 2;
	if (local_fs.z != 30) return 3;
	return 0;
}

int main()
{
	int r;
	r = f();
	if (r != 0) return r;
	if (g.x != 1000) return 4;
	if (g.y != 2000) return 5;
	if (g.z != 3000) return 6;
	return 0;
}
