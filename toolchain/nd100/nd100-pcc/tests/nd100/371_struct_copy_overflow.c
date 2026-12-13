/* Test: struct copy with B-relative offsets > 127 */
/* Bug 018: large struct copy in functions with big frames */
struct big { int data[130]; };
struct big global;
test()
{
	struct big local;
	int i;
	for (i = 0; i < 130; i++)
		local.data[i] = i + 1;
	global = local;
	if (global.data[0] != 1) return 1;
	if (global.data[129] != 130) return 2;
	return 0;
}
int main() { return test(); }
