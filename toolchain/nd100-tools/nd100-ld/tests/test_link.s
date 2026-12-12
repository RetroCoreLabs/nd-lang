	.text
	.globl _main
	.globl csav
	.globl cret

_main:
	copy sl da
	jpl i [.word csav ]
	.word 076
	jmp i [.word cret ]

	# Stub _exit for crt0_helper (calls exit(main()) at startup).
	.globl _exit
_exit:
	exit
