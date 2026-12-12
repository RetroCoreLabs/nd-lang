/* Test: UMUL with absolute-address struct member (op 23 fix) */
/* Reproducer for u.u_error = function() in BSD kernel */
struct user { int x[10]; char u_error; };
int f();
test()
{
	(*(struct user *)0xE400).u_error = f();
	return (*(struct user *)0xE400).u_error;
}
int f() { return 42; }
int main()
{
	int r;
	r = test();
	if (r != 42) return 1;
	return 0;
}
