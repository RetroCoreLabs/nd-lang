# __ldiv - signed long (32-bit) division
#
# Called via:
#   jpl i [.word __ldiv ]
#
# On entry:
#   AD = dividend (A=MSW, D=LSW)
#   TX = divisor  (T=MSW, X=LSW) - from SCONV int->long
#   L  = return address
#
# On exit:
#   AD = quotient (A=MSW, D=LSW)
#
# Clobbers: T, X
# Uses caller stack: B-50 through B-44
#
# Algorithm:
#   1. Record signs, make both operands absolute
#   2. 2-step unsigned division using RDIV:
#      Step A: RDIV(0:abs_MSW, abs_divisor) -> q_hi, r_hi
#      Step B: RDIV(r_hi:abs_LSW, abs_divisor) -> q_lo, remainder
#   3. Quotient = q_hi:q_lo
#   4. Negate result if signs differ

	.text
	.globl __ldiv
__ldiv:
	# Save inputs (NOTE: std is double-word, stores A AND D)
	sta ,b -50		# B-50 = dividend MSW (A)
	copy sd da
	sta ,b -49		# B-49 = dividend LSW (was in D)
	copy sx da
	sta ,b -48		# B-48 = divisor (16-bit value from X)
	rclr da
	sta ,b -44		# B-44 = negate_count (0 = positive)

	# === Make dividend absolute ===
	lda ,b -50
	skp da lst 0		# skip next if MSW < 0 (negative)
	jmp __ldiv_dp		# MSW >= 0, already positive
	# Dividend is negative: increment negate count
	lda ,b -44
	rinc da
	sta ,b -44
	# Negate 32-bit: first negate LSW
	rclr da
	copy sa dd		# D = 0
	lda ,b -49		# A = LSW
	rsub sa dd		# D = 0 - LSW = -LSW
	copy sd da
	sta ,b -49		# save negated LSW
	# If original LSW was 0 (-LSW is also 0): MSW = -MSW
	skp da eql 0		# skip if -LSW == 0
	jmp __ldiv_d_nc
	# Carry case: negate MSW
	rclr da
	copy sa dd
	lda ,b -50
	rsub sa dd		# D = -MSW
	copy sd da
	sta ,b -50
	jmp __ldiv_dp
__ldiv_d_nc:
	# No carry: MSW = ~MSW = -(MSW+1)
	lda ,b -50
	rinc da
	copy sa dd
	rclr da
	rsub sd da		# A = -(MSW+1) = ~MSW
	sta ,b -50

__ldiv_dp:
	# === Make divisor absolute ===
	lda ,b -48
	skp da lst 0		# skip if divisor < 0
	jmp __ldiv_do_div	# positive, skip
	# Negate divisor and increment count
	lda ,b -44
	rinc da
	sta ,b -44
	rclr da
	copy sa dd
	lda ,b -48
	rsub sa dd		# D = -divisor
	copy sd da
	sta ,b -48

__ldiv_do_div:
	# === 2-step unsigned division ===
	# All values now non-negative
	# Step 1: 0:abs_MSW / abs_divisor
	lda ,b -50		# A = abs_MSW
	copy sa dd		# D = abs_MSW
	rclr da			# A = 0
	ldt ,b -48		# T = abs_divisor
	rdiv st da		# A = q_hi, D = r_hi
	sta ,b -47		# save q_hi

	# Step 2: r_hi:abs_LSW / abs_divisor
	# T still = abs_divisor (RDIV doesn't clobber T)
	copy sd da		# A = r_hi
	copy sa dx		# save r_hi in X
	lda ,b -49		# A = abs_LSW
	copy sa dd		# D = abs_LSW
	copy sx da		# A = r_hi (restore)
	rdiv st da		# A = q_lo, D = remainder
	sta ,b -46		# save q_lo

	# === Apply sign ===
	# negate_count: 0=positive, 1=negate, 2=positive
	lda ,b -44
	rdcr da			# A = count - 1
	skp da eql 0		# skip if was 1 (need negate)
	jmp __ldiv_pos		# was 0 or 2 (positive)

	# Negate 32-bit quotient (q_hi:q_lo)
	lda ,b -46		# A = q_lo (LSW)
	skp da eql 0
	jmp __ldiv_rn_nc
	# LSW is 0: only negate MSW
	rclr da
	copy sa dd
	lda ,b -47
	rsub sa dd		# D = -q_hi
	copy sd da		# A = -q_hi (MSW)
	rclr dd			# D = 0 (LSW)
	exit

__ldiv_rn_nc:
	# LSW non-zero: MSW = ~q_hi, LSW = -q_lo
	copy sa dd		# D = q_lo
	rclr da
	rsub sd da		# A = -q_lo
	sta ,b -46		# save -q_lo
	lda ,b -47		# A = q_hi
	rinc da
	copy sa dd
	rclr da
	rsub sd da		# A = ~q_hi = -(q_hi+1)
	copy sa dt		# T = ~q_hi (save)
	lda ,b -46		# A = -q_lo
	copy sa dd		# D = -q_lo
	copy st da		# A = ~q_hi (restore)
	exit

__ldiv_pos:
	lda ,b -46		# A = q_lo (LSW)
	copy sa dd		# D = q_lo
	lda ,b -47		# A = q_hi (MSW)
	exit
