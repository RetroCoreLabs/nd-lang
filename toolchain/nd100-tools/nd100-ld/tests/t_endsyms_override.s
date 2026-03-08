# t_endsyms_override.s - User defines _end explicitly
.text
.globl start
.globl _end
start:
	halt
_end:
	.word 0x4242
