/* charptr indexed by char member at various struct offsets */
/* Tests CLASSB pressure with nested UMUL through PCONV */
struct s0 { char c; };
struct s1 { int a; char c; };
struct s3 { int a; int b; int c; char d; };
struct s7 { int a; char *p; char *q; int b; short c; char f; };

char buf[10];

int test0(sp) struct s0 *sp; { return buf[sp->c]; }
int test1(sp) struct s1 *sp; { return buf[sp->c]; }
int test3(sp) struct s3 *sp; { return buf[sp->d]; }
int test7(sp) struct s7 *sp; { return buf[sp->f]; }

int main()
{
	struct s0 v0;
	struct s1 v1;
	struct s3 v3;
	struct s7 v7;
	char *p;

	p = buf;
	*p = 10; *(p+1) = 20; *(p+2) = 30;
	*(p+3) = 40; *(p+4) = 50;

	v0.c = 2;
	if (test0(&v0) != 30) return 1;

	v1.c = 0;
	if (test1(&v1) != 10) return 2;

	v3.d = 3;
	if (test3(&v3) != 40) return 3;

	v7.f = 4;
	if (test7(&v7) != 50) return 4;

	return 0;
}
