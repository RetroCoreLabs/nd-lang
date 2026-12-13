/*
 * Fix #81: shx instruction does not exist on ND-100
 * Large caller frame (>= 64 words) + charptr pre-increment in callee
 * Previously emitted shx zin 01 instead of sha zin 01
 */

static char *
build(s1)
register char *s1;
{
	register char *s;
	char buf[4];

	s = buf;
	while (*s1 && *s1 != ':')
		*s++ = *s1++;
	*s = '\0';
	return (*s1 ? ++s1 : 0);
}

int main()
{
	char *ptrs[64]; /* >= 64 words triggers spill path */
	char *cp;

	ptrs[0] = 0;

	cp = build("ab:cd");
	if (cp == 0) return 1;
	if (*cp != 'c') return 2;

	cp = build("ef");
	if (cp != 0) return 3;

	return 0;
}
