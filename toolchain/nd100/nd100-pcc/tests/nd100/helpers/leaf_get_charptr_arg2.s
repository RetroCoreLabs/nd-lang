# leaf_get_charptr_arg2 - hand-written leaf routine for test 779_indirect_leaf_charptr.
#
# int leaf_get_charptr_arg2(cp, n) returns n. A char * argument takes two words
# on the ND-100 (word address and byte flag), so n is at [X+2].
# The arguments start at B - (NNN + 1), NNN from [B-1] (the 7-instruction arg
# access prolog, docs/old/bsd-kernel-frame-update-prompt.md).
#
# Source written from the disassembly of the object the test was first run with
# (that object had no source); assembled with nd100-as -u it gives the same 8 words.

	.text
	.globl _leaf_get_charptr_arg2
_leaf_get_charptr_arg2:
	lda ,b -1		# A = caller's NNN
	rinc da			# A = NNN + 1
	copy sa dt		# T = NNN + 1
	copy sb da		# A = B
	rsub st da		# A = B - (NNN + 1) = arg base
	copy sa dx		# X = arg base
	lda ,x 2		# A = the int after the two-word char *
	exit
