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
# Uses caller stack: B-50 through B-43
#
# Algorithm:
#   1. Record signs, make both operands absolute
#   2. 2-step unsigned division using RDIV:
#      Step 1: RDIV(0:abs_MSW, abs_divisor) -> q_hi, r_hi
#      Step 2: Overflow-safe halving trick for r_hi:abs_LSW
#   3. Quotient = q_hi:q_lo
#   4. Negate result if signs differ
#
# ND-100 RDIV is SIGNED: quotient must fit in [-32768, 32767].
# Step 2 can produce quotients up to 65535 (unsigned), causing
# overflow and a Z-error trap (IIC=5).  We use the halving trick:
#   1. Save bit 0 of abs_LSW
#   2. Halve 32-bit value (r_hi:abs_LSW) >> 1 using SAD ZIN SHR 1
#   3. RDIV the halved value (quotient <= 32767, no overflow)
#   4. Double quotient and remainder, add back bit 0
#   5. If remainder >= divisor: quotient += 1

	.text
	.globl __ldiv
__ldiv:
	# Save inputs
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
	sta ,b -47		# B-47 = q_hi

	# Step 2 (overflow-safe): (r_hi * 65536 + abs_LSW) / divisor
	# Using halving trick to keep RDIV quotient <= 32767

	# Save r_hi
	copy sd da		# A = r_hi
	sta ,b -46		# B-46 = r_hi

	# Save bit 0 of abs_LSW
	lda ,b -49		# A = abs_LSW
	copy sa dd		# D = abs_LSW
	saa 01			# A = 1
	rand sa dd		# D = abs_LSW & 1 = bit0
	copy sd da		# A = bit0
	sta ,b -45		# B-45 = bit0

	# Form A:D = r_hi : abs_LSW, then halve with SAD
	lda ,b -49		# A = abs_LSW
	copy sa dd		# D = abs_LSW
	lda ,b -46		# A = r_hi
	# A:D = r_hi : abs_LSW (32-bit value)
	sad zin shr 1		# A:D = (r_hi:abs_LSW) >> 1

	# RDIV: halved dividend / divisor
	# Max quotient = ((divisor-1)*65536 + 65535) / 2 / divisor < 32768
	ldt ,b -48		# T = abs_divisor
	rdiv st da		# A = half_q, D = half_rem

	# Save half_q and half_rem
	sta ,b -43		# B-43 = half_q
	copy sd da		# A = half_rem
	sta ,b -46		# B-46 = half_rem (reuse slot)

	# Compute remainder = half_rem * 2 + bit0
	sha zin 1		# A = half_rem * 2
	copy sa dd		# D = half_rem * 2
	lda ,b -45		# A = bit0
	radd sd da		# A = half_rem * 2 + bit0 = raw_remainder

	# Compute q_lo = half_q * 2
	copy sa dt		# T = raw_remainder (save)
	lda ,b -43		# A = half_q
	sha zin 1		# A = half_q * 2 = q_lo (tentative)
	sta ,b -43		# B-43 = q_lo

	# If raw_remainder >= divisor: q_lo++
	copy st da		# A = raw_remainder
	copy sa dt		# T = raw_remainder
	lda ,b -48		# A = divisor
	skp dt mgre sa		# skip if remainder >= divisor (unsigned)
	jmp __ldiv_step2_done
	# Adjust: q_lo += 1
	lda ,b -43		# A = q_lo
	rinc da			# A = q_lo + 1
	sta ,b -43		# save adjusted q_lo

__ldiv_step2_done:
	# q_hi at B-47, q_lo at B-43
	# Move q_lo to B-46 for sign logic below
	lda ,b -43
	sta ,b -46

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
