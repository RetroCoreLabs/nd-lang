# __lrem - signed long (32-bit) remainder
#
# On entry: AD=dividend, TX=divisor. L=return.
# On exit:  AD=remainder.
# Clobbers: T, X
# Bug #106: scratch at stkcallpos (dynamic).
# Scratch layout (X-relative, 7 words):
#   +0=div_MSW +1=div_LSW +2=divisor +3=r_hi +4=(unused)
#   +5=bit0 +6=div_was_neg

	.text
	.globl __lrem
__lrem:
	sta i [.word __lrem_sa]
	copy sx da
	sta i [.word __lrem_sx]
	lda ,b -1
	rinc da
	copy sb dx
	rsub sa dx		# X = scratch base
	lda i [.word __lrem_sa]
	sta ,x 0		# dividend MSW
	copy sd da
	sta ,x 1		# dividend LSW
	lda i [.word __lrem_sx]
	sta ,x 2		# divisor
	rclr da
	sta ,x 6		# div_was_neg = 0

	# Make dividend absolute
	lda ,x 0
	skp da lst 0
	jmp __lrem_dp
	saa 01
	sta ,x 6
	rclr da
	copy sa dd
	lda ,x 1
	rsub sa dd
	copy sd da
	sta ,x 1
	skp da eql 0
	jmp __lrem_d_nc
	rclr da
	copy sa dd
	lda ,x 0
	rsub sa dd
	copy sd da
	sta ,x 0
	jmp __lrem_dp
__lrem_d_nc:
	lda ,x 0
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 0

__lrem_dp:
	lda ,x 2
	skp da lst 0
	jmp __lrem_do_div
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 2

__lrem_do_div:
	lda ,x 0
	copy sa dd
	rclr da
	ldt ,x 2
	rdiv st da		# D=r_hi
	copy sd da
	sta ,x 3

	lda ,x 1
	copy sa dd
	saa 01
	rand sa dd
	copy sd da
	sta ,x 5		# bit0

	lda ,x 1
	copy sa dd
	lda ,x 3
	sad zin shr 1

	ldt ,x 2
	rdiv st da		# D=half_rem

	copy sd da
	sha zin 1
	copy sa dd
	lda ,x 5
	radd sd da		# A = raw remainder

	copy sa dt
	lda ,x 2
	skp dt mgre sa
	jmp __lrem_rem_ok
	copy st da
	ldt ,x 2
	rsub st da
	copy sa dd
	jmp __lrem_sign

__lrem_rem_ok:
	copy st da
	copy sa dd

__lrem_sign:
	lda ,x 6
	skp da ueq 0
	jmp __lrem_pos
	skp dd ueq 0
	jmp __lrem_pos
	rclr da
	rsub sd da
	copy sa dd
	rclr da
	rdcr da
	exit

__lrem_pos:
	rclr da
	exit

	.comm __lrem_sa, 1
	.comm __lrem_sx, 1
