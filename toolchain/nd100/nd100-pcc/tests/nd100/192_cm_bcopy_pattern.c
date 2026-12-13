/* Two charptrs as function args */
struct iob { int _cnt; char *_ptr; };

int grab(ptr, cnt)
char *ptr;
int cnt;
{
	return cnt;
}

int main()
{
	struct iob io;
	char src[4];
	io._cnt = 3;
	io._ptr = src;
	if (grab(io._ptr, io._cnt) != 3) return 1;
	return 0;
}
