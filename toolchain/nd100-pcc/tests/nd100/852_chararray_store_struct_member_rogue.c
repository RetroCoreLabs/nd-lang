/*
 * The rogue pack.c kick_into_pack() / move.c one_move_rogue() pattern
 * (BSD port bug #107): a short struct member stored into a local char
 * buffer at n, n+1, n+2, n+3 after n = strlen(desc).
 *
 * Before the fix: "cannot color graph - COLORMAP() bug?".
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct object {
	short what;
	short ichar;
};

struct object objs[2];
char out[16];

slen(s)
char *s;
{
	int n;

	n = 0;
	while (s[n])
		n++;
	return n;
}

tag(obj)
struct object *obj;
{
	char desc[16];
	int n, i;

	desc[0] = 'o';
	desc[1] = 'b';
	desc[2] = 0;
	n = slen(desc);
	desc[n] = '(';
	desc[n+1] = obj->ichar;
	desc[n+2] = ')';
	desc[n+3] = 0;
	for (i = 0; i < 16; i++) {
		out[i] = desc[i];
		if (desc[i] == 0)
			break;
	}
}

main()
{
	objs[0].ichar = 'a';
	objs[1].ichar = 'q';

	tag(&objs[0]);
	if (out[0] != 'o' || out[1] != 'b' || out[2] != '(')
		return 1;
	if (out[3] != 'a')
		return 2;
	if (out[4] != ')' || out[5] != 0)
		return 3;

	tag(&objs[1]);
	if (out[3] != 'q')
		return 4;
	return 0;
}
