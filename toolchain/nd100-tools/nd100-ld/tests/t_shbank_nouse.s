#
# t_shbank_nouse.s -- links with --shared-bank but uses NONE of the
# bank's symbols.  Must succeed (unused imports are OK, like unused
# -l libraries).
#
	.text
	.globl start
start:
	saa	0
	exit
