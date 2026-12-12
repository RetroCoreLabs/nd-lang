/* Char member at offset 0 in struct at absolute address.
 * byte_off = 0, should fold to ICON base directly.
 */

struct s0 {
	char first;
	int second;
};

int main()
{
	(*(struct s0 *)0100).first = 55;
	(*(struct s0 *)0100).second = 200;

	if ((*(struct s0 *)0100).first != 55) return 1;
	if ((*(struct s0 *)0100).second != 200) return 2;
	return 0;
}
