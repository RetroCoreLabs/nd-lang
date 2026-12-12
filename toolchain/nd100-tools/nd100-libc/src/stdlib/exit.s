# exit.s - Program termination (leaf, hand-optimized)
#
# void exit(int status)
# void abort(void)
#
# On bare-metal ND-100, exit and abort halt the processor.
# Infinite loop after halt for safety.
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl _exit
	.globl _abort
_exit:
_abort:
ex1:
	halt
	jmp ex1		# safety: loop on halt
