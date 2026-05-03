# __ldiv - signed long (32-bit) division
#
# On entry: AD=dividend, TX=divisor. L=return.
# On exit:  AD=quotient.
# Clobbers: T, X
#
# Bug #106: scratch at stkcallpos (dynamic, via B[-1]).
# Two .comm words used for input save during scratch setup.
# NON-REENTRANT during setup (4 instructions). For kernel
# use, ensure interrupt handlers don't call __ldiv concurrently.
#
# Scratch layout (X-relative, 8 words at stkcallpos):
#   +0=div_MSW +1=div_LSW +2=divisor +3=q_hi
#   +4=r_hi/half_rem +5=bit0 +6=neg_count +7=half_q/q_lo

	.text
	.globl __ldiv
__ldiv:
	# Save inputs to .comm (non-reentrant window)
	sta i [.word __ldiv_sa]
	copy sx da
	sta i [.word __ldiv_sx]
	# Compute X = stkcallpos = B - (NNN + 1)
	lda ,b -1
	rinc da
	copy sb dx
	rsub sa dx		# X = scratch base
	# Move inputs to scratch
	lda i [.word __ldiv_sa]
	sta ,x 0		# dividend MSW
	copy sd da		# D still has dividend LSW
	sta ,x 1		# dividend LSW
	lda i [.word __ldiv_sx]
	sta ,x 2		# divisor
	rclr da
	sta ,x 6		# neg_count = 0

	# === Make dividend absolute ===
	lda ,x 0
	skp da lst 0
	jmp __ldiv_dp
	lda ,x 6
	rinc da
	sta ,x 6
	rclr da
	copy sa dd
	lda ,x 1
	rsub sa dd
	copy sd da
	sta ,x 1
	skp da eql 0
	jmp __ldiv_d_nc
	rclr da
	copy sa dd
	lda ,x 0
	rsub sa dd
	copy sd da
	sta ,x 0
	jmp __ldiv_dp
__ldiv_d_nc:
	lda ,x 0
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 0

__ldiv_dp:
	# === Make divisor absolute ===
	lda ,x 2
	skp da lst 0
	jmp __ldiv_do_div
	lda ,x 6
	rinc da
	sta ,x 6
	rclr da
	copy sa dd
	lda ,x 2
	rsub sa dd
	copy sd da
	sta ,x 2

__ldiv_do_div:
	# Step 1: 0:abs_MSW / abs_divisor
	lda ,x 0
	copy sa dd
	rclr da
	ldt ,x 2
	rdiv st da		# A=q_hi, D=r_hi
	sta ,x 3		# q_hi

	# Save r_hi
	copy sd da
	sta ,x 4

	# Save bit 0 of abs_LSW
	lda ,x 1
	copy sa dd
	saa 01
	rand sa dd
	copy sd da
	sta ,x 5		# bit0

	# Halve r_hi:abs_LSW
	lda ,x 1
	copy sa dd
	lda ,x 4
	sad zin shr 1

	# RDIV halved / divisor
	ldt ,x 2
	rdiv st da		# A=half_q, D=half_rem
	sta ,x 7		# half_q
	copy sd da
	sta ,x 4		# half_rem

	# remainder = half_rem*2 + bit0
	sha zin 1
	copy sa dd
	lda ,x 5
	radd sd da

	# q_lo = half_q * 2
	copy sa dt		# T = raw_remainder
	lda ,x 7
	sha zin 1
	sta ,x 7		# q_lo

	# If remainder >= divisor: q_lo++
	copy st da
	copy sa dt
	lda ,x 2
	skp dt mgre sa
	jmp __ldiv_s2done
	lda ,x 7
	rinc da
	sta ,x 7

__ldiv_s2done:
	lda ,x 7
	sta ,x 4		# q_lo -> slot 4

	# === Apply sign ===
	lda ,x 6
	rdcr da
	skp da eql 0
	jmp __ldiv_pos

	# Negate quotient
	lda ,x 4
	skp da eql 0
	jmp __ldiv_rn_nc
	rclr da
	copy sa dd
	lda ,x 3
	rsub sa dd
	copy sd da
	rclr dd
	exit

__ldiv_rn_nc:
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 4
	lda ,x 3
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	copy sa dt
	lda ,x 4
	copy sa dd
	copy st da
	exit

__ldiv_pos:
	lda ,x 4
	copy sa dd
	lda ,x 3
	exit

	.comm __ldiv_sa, 1
	.comm __ldiv_sx, 1
