/* Bug: struct char initializer emits .byte pairs instead of .word */
struct sysent {
	char sy_narg;
	int (*sy_call)();
};

int nosys() { return 0; }
int read_fn() { return 1; }
int write_fn() { return 2; }

struct sysent sysent[] = {
	{0, nosys},
	{1, read_fn},
	{2, write_fn},
	{3, nosys},
};

int main()
{
	if (sysent[0].sy_narg != 0) return 1;
	if (sysent[1].sy_narg != 1) return 2;
	if (sysent[2].sy_narg != 2) return 3;
	if (sysent[3].sy_narg != 3) return 4;
	if (sysent[1].sy_call != read_fn) return 5;
	if (sysent[2].sy_call != write_fn) return 6;
	return 21;
}
