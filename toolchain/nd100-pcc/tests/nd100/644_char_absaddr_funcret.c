/* Store function return value to char member at absolute address.
 * This is the exact u.u_error = namei() pattern from the kernel.
 */

struct user {
	int pad[10];
	char u_error;
	int u_uid;
};

int get_error()
{
	return 14;
}

int check_error()
{
	return (*(struct user *)0200).u_error;
}

int main()
{
	(*(struct user *)0200).u_error = 0;
	if (check_error() != 0) return 1;

	(*(struct user *)0200).u_error = get_error();
	if (check_error() != 14) return 2;

	/* overwrite and verify */
	(*(struct user *)0200).u_error = 7;
	if (check_error() != 7) return 3;

	return 0;
}
