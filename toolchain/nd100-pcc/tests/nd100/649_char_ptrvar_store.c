/* Regression guard: char member through pointer variable must still
 * use the charptr path (cptr_add + sbyt). Only constant-address
 * access should be folded to direct sta/lda.
 */

struct rec {
	int x;
	char tag;
	int y;
};

void set_tag(p, v)
struct rec *p;
int v;
{
	p->tag = v;
}

int get_tag(p)
struct rec *p;
{
	return p->tag;
}

int main()
{
	struct rec r;

	r.x = 10;
	r.tag = 0;
	r.y = 20;

	set_tag(&r, 88);
	if (get_tag(&r) != 88) return 1;

	set_tag(&r, 0);
	if (get_tag(&r) != 0) return 2;

	if (r.x != 10) return 3;
	if (r.y != 20) return 4;

	return 0;
}
