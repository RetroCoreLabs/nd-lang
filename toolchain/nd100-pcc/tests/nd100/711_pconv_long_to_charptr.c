/* Test: PCONV from negated long to char* (caddr_t) */
/* Bug: "Cannot generate code, node op PCONV" when casting -(long_expr) to char* */

typedef char *caddr_t;

int rdwri();

struct u_struct {
	int u_ssize;
};

extern struct u_struct u;

void test()
{
	int ip;

	rdwri(0, ip, (caddr_t)(-((long)(u.u_ssize) << 11)),
	      (long)(u.u_ssize) << 11, 0, 0, 0, 0);
}
