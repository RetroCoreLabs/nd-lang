	.text
	.globl start
	.globl _common_buf

# Test common symbol allocation:
# _common_buf is declared as an undefined external with a non-zero
# value, which the linker treats as a BSS size request (common block).

start:
	lda ,b 0
	halt

	.comm _common_buf, 8
