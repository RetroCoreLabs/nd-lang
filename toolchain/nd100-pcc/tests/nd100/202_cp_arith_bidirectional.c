/* charptr: dereference at +i and -i */
int t14(p, i) char *p; int i; { return *(p+i) + *(p-i); }

int main()
{
	char buf[6];
	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	buf[3] = 40;
	buf[4] = 50;
	if (t14(&buf[2], 2) != 60) return 1;
	return 0;
}
