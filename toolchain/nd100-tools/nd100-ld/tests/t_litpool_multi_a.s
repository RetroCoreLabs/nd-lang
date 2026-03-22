# t_litpool_multi_a.s - Multiple literal pool references to externals
# Tests that several [.word _sym] entries in one function all resolve
# correctly when linked with a file defining those symbols.
# Assemble with -u.
	.text
	.globl start
	.globl _alpha
	.globl _beta
	.globl _gamma
start:
	jpl i [.word _alpha]
	jpl i [.word _beta]
	jpl i [.word _gamma]
	jmp done
# literal pool emitted after jmp:
# [0] .word _alpha  (UNDEXT)
# [1] .word _beta   (UNDEXT)
# [2] .word _gamma  (UNDEXT)
done:
	halt
