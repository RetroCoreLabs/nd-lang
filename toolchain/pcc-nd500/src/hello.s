# pcc2 : Version: 3.4
	.data
LL0:
	.text
_main:
	ents	$LFU1
	w stz b.16	#k1
	w move $L14,b.20+LFU1	#c2
	call _printf,$0	#h1
L12:
	ret
	.set LFU1, 20
	.data
L14:
	.asciz	"hello world\n"
	.globl	_main
