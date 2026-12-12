/* Test: switch/case with function pointer constant labels */
/* Bug A: case ((int(*)())0) must compile as case 0 */

int (*signals[4])();

int test(sig) int sig; {
	switch ((int)signals[sig]) {
	case ((int (*)())0): return 10;
	case ((int (*)())1): return 20;
	default: return 30;
	}
}

int main()
{
	signals[0] = (int (*)())0;
	signals[1] = (int (*)())1;
	signals[2] = (int (*)())99;
	if (test(0) != 10) return 1;
	if (test(1) != 20) return 2;
	if (test(2) != 30) return 3;
	return 0;
}
