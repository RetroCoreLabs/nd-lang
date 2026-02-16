	.text
	.globl _main
	.globl csav
	.globl cret

_main:
	copy sl da
	jpl i [.word csav ]
	.word 076
	jmp i [.word cret ]
