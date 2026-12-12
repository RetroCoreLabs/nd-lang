/*
 * unsigned long / and %, including dividends and divisors of 2^31 and
 * more, /= and %=, and signed long next to it.
 *
 * Found while clearing open items: unsigned long / used the signed
 * helper __ldiv (wrong at 2^31 and above), and unsigned long % was
 * rewritten in clocal() to a call of "ulmod", which exists nowhere
 * (link failure; two in one function crashed ccom).  lib/nd100/__ldiv.s
 * now also provides __uldiv and __ulrem, and table.c selects them for
 * TULONG.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

unsigned long ua, ub, uq, ur;
long sa, sb, sq, sr;

main()
{
	ua = 3000000000L;
	ub = 7L;
	uq = ua / ub;
	ur = ua % ub;
	if (uq != 428571428L || ur != 4L)
		return 1;
	ua = 4294967295L;
	ub = 65536L;
	if (ua / ub != 65535L || ua % ub != 65535L)
		return 2;
	ua = 4294967295L;
	ub = 3000000000L;
	if (ua / ub != 1L || ua % ub != 1294967295L)
		return 3;
	ua = 2147483648L;
	ub = 2147483649L;
	if (ua / ub != 0L || ua % ub != 2147483648L)
		return 4;
	ua = 4000000000L;
	ub = 4000000000L;
	if (ua / ub != 1L || ua % ub != 0L)
		return 5;
	ua = 12345L;
	ub = 4000000000L;
	if (ua / ub != 0L || ua % ub != 12345L)
		return 6;
	ua = 4000000000L;
	ua /= 3L;
	if (ua != 1333333333L)
		return 7;
	ua = 4000000000L;
	ua %= 7L;
	if (ua != 3L)
		return 8;
	ua = 4000000000L;
	if (ua / 10 != 400000000L)
		return 9;
	sa = -100000L;
	sb = 300L;
	sq = sa / sb;
	sr = sa % sb;
	if (sq != -333L || sr != -100L)
		return 10;
	sa = 100000L;
	sb = -86400L;
	if (sa % sb != 13600L || sa / sb != -1L)
		return 11;
	return 0;
}
