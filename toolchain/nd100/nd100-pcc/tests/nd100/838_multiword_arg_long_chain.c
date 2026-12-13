/*
 * 32-bit long arguments read from struct fields and passed through a
 * chain of calls.  Exercises 2-word (AD-pair) argument staging and
 * return-address integrity across nested calls.  Returns 0 on success,
 * else the first failing check number.
 */

struct rec {
	int tag;
	long lo;
	long hi;
};

long
addl(a, b)
long a;
long b;
{
	return a + b;
}

long
twice(a)
long a;
{
	return addl(a, a);
}

int
proc(r)
struct rec *r;
{
	long s, t;

	s = addl(r->lo, r->hi);
	t = twice(r->lo);
	if (s != 100000L + 200000L) return 1;
	if (t != 200000L) return 2;
	if (addl(s, t) != 500000L) return 3;
	return 0;
}

main()
{
	struct rec r;

	r.tag = 7;
	r.lo = 100000L;
	r.hi = 200000L;
	return proc(&r);
}
