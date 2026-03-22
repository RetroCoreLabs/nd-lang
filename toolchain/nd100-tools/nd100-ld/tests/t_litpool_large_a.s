# t_litpool_large_a.s - Literal pool test with large text base offset
# Linked with -T 010000 to push addresses into higher range.
# Tests that REL_UNDEXT resolves correctly with large absolute addresses.
# Assemble with -u.
	.text
	.globl start
	.globl _far_func
start:
	jpl i [.word _far_func]
	jmp done
# literal pool after jmp
done:
	halt
