/* charptr: assign from postinc + second deref */
int t131(p) char *p; { int a; a = *p++ + *p; return a; }

int main()
{
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	/* order undefined, just test compilation */
	t131(buf);
	return 0;
}
