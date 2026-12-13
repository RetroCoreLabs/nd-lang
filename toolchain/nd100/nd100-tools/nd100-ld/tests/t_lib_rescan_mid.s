# t_lib_rescan_mid.s - middle object for library rescan test
# Defines _helper, references _libfunc (in library)
	.text
	.globl _helper
	.globl _libfunc
_helper:
	jmp [.word _libfunc]
	halt
