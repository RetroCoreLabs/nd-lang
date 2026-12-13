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

/* Stack limit for csav overflow check.
 * csav compares the new B against this value.
 * If B drops below stacklim, csav halts (stack overflow).
 * Set to end + 64 words margin above BSS.
 */
int stacklim = 0;

extern int end;

start2(initial_b)
int initial_b;
{
	int argc;
	int *argv;

	stacklim = (int)&end + 64;
	argc = *(int *)initial_b;
	argv = (int *)(initial_b + 1);
	exit(main(argc, argv, 0));
}
