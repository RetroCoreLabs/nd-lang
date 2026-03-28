/*
 * crt0_helper.c - C startup helper for ND-100
 *
 * Called by crt0.s after minimal frame setup.
 * Being PCC-compiled, this gets a csav prologue which
 * makes all [.word] references split I/D safe (PTM=1).
 *
 * Calls exit(main(argc, argv, envp)) to ensure stdio
 * buffers are flushed on program termination.
 */

int main();
int exit();

_start2(initial_b)
int initial_b;
{
	int argc;
	int *argv;

	argc = *(int *)initial_b;
	argv = (int *)(initial_b + 1);
	exit(main(argc, argv, 0));
}
