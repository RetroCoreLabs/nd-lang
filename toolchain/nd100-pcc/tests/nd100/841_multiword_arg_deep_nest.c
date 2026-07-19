/*
 * Deeply nested calls, each passing multi-word (long and char*)
 * arguments, so every level's saved return address must survive the
 * next level's outgoing-argument staging.  A single mis-staged 2-word
 * argument overwriting a saved return slot corrupts the unwinding and
 * crashes.  Returns 0 on success, else a nonzero level marker.
 */

char buf[16];

long
level4(l, cp)
long l;
char *cp;
{
	return l + *cp;
}

long
level3(l, cp)
long l;
char *cp;
{
	return level4(l + 1L, cp) + 1L;
}

long
level2(l, cp)
long l;
char *cp;
{
	return level3(l + 10L, cp) + 10L;
}

long
level1(l, cp)
long l;
char *cp;
{
	return level2(l + 100L, cp) + 100L;
}

main()
{
	long r;

	buf[2] = 7;
	r = level1(1000L, buf + 2);
	/* 1000 +100+10+1 (adds on the way down) = 1111; + buf[2]=7 => 1118;
	 * + 1 +10 +100 (adds on the way back up) = 1229. */
	if (r != 1229L)
		return 1;
	return 0;
}
