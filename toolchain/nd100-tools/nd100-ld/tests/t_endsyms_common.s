# t_endsyms_common.s - Common symbol affects _end
.text
.globl start
.globl _common_var
start:
	halt

	.comm _common_var, 4
