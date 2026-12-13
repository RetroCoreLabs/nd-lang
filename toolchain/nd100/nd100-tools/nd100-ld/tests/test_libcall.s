	.text
	.globl start
	.globl _libfunc

# Calls _libfunc which is defined in libtest.a
start:
	jpl i [.word _libfunc]
	jmp i [.word start_done]

start_done:
	halt
