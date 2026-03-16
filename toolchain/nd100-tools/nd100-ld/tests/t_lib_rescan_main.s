# t_lib_rescan_main.s - main program for library rescan test
# Defines start, references _helper (defined in a later .o file)
	.text
	.globl start
	.globl _helper
start:
	jmp [.word _helper]
	halt
