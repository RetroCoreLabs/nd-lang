/* Test: PCONV from negated long to char* (caddr_t) */
/* Bug: "Cannot generate code, node op PCONV" when casting -(long_expr) to char* */

typedef char *caddr_t;

struct u_struct {
	int u_ssize;
};

struct u_struct u;

int sink;

void test()
{
	caddr_t cp;

	u.u_ssize = 3;
	cp = (caddr_t)(-((long)(u.u_ssize) << 11));
	sink = (int)cp;
}

int main()
{
	test();
	return 7;
}
