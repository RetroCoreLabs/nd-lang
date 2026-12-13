# leaf_get_arg2 - hand-written leaf routine for tests 778_indirect_leaf_int.
#
# int leaf_get_arg2(a, b) returns b. A leaf has no csav frame of its own, so it
# finds the caller's argument block from the caller's frame: [B-1] holds the
# caller's NNN (stored by csav), and the arguments start at B - (NNN + 1)
# (the 7-instruction arg access prolog, docs/old/bsd-kernel-frame-update-prompt.md).
# arg0 = [X+0], arg1 = [X+1].
#
# Source written from the disassembly of the object the test was first run with
# (that object had no source); assembled with nd100-as -u it gives the same 8 words.

	.text
	.globl _leaf_get_arg2
_leaf_get_arg2:
	lda ,b -1		# A = caller's NNN
	rinc da			# A = NNN + 1
	copy sa dt		# T = NNN + 1
	copy sb da		# A = B
	rsub st da		# A = B - (NNN + 1) = arg base
	copy sa dx		# X = arg base
	lda ,x 1		# A = second argument
	exit
