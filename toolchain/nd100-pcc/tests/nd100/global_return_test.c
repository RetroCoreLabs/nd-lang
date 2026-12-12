static int global_var = 42;

static int
return_global()
{
	return global_var;
}

int
main()
{
	if (return_global() == 42) {
		return 0;
	}
	return 1;
}
