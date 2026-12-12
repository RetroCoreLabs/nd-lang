/* Partially initialized char array - tests .space padding */
/* Requires assembler fix for [.word label+offset] in .data segment */
char buf[30] = "Hello";

int main()
{
	if (buf[0] != 72) return 1;
	if (buf[4] != 111) return 2;
	if (buf[10] != 0) return 3;
	if (buf[29] != 0) return 4;
	return 0;
}
