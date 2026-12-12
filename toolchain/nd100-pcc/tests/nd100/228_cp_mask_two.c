/* charptr: two masked dereferences */
int t103(p) char *p; { return (*p++ & 0377) + (*p & 0377); }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	/* order undefined, just test compilation */
	t103(buf);
	return 0;
}
