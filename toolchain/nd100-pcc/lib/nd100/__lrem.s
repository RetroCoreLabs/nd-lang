# __lrem - signed long (32-bit) modulo (remainder)
#
# Called via:
#   jpl i [.word __lrem ]
#
# On entry:
#   AD = dividend (A=MSW, D=LSW)
#   TX = divisor  (T=MSW, X=LSW) - from SCONV int->long
#   L  = return address
#
# On exit:
#   AD = remainder (A=MSW, D=LSW)
#
# Clobbers: T, X
# Uses caller stack: B-50 through B-45
#
# Algorithm:
#   Same as __ldiv but returns remainder instead of quotient.
#   Remainder sign follows the dividend sign (C convention).
#
# ND-100 RDIV is SIGNED: quotient must fit in [-32768, 32767].
# Step 2 can produce quotients up to 65535 (unsigned), causing
# overflow and a Z-error trap (IIC=5).  We use the halving trick:
#   1. Save bit 0 of abs_LSW
#   2. Halve 32-bit value (r_hi:abs_LSW) >> 1 using SAD ZIN SHR 1
#   3. RDIV the halved value (quotient <= 32767, no overflow)
#   4. Double remainder, add back bit 0
#   5. If remainder >= divisor, subtract divisor

	.text
	.globl __lrem
__lrem:
	# Save inputs
	sta ,b -50		# B-50 = dividend MSW (A)
	copy sd da
	sta ,b -49		# B-49 = dividend LSW (was in D)
	copy sx da
	sta ,b -48		# B-48 = divisor (16-bit value from X)
	rclr da
	sta ,b -44		# B-44 = dividend_was_negative (0 = no)

	# === Make dividend absolute ===
	lda ,b -50
	skp da lst 0		# skip next if MSW < 0 (negative)
	jmp __lrem_dp		# positive, skip
	# Dividend is negative
	saa 01
	sta ,b -44		# mark dividend negative
	# Negate 32-bit dividend
	rclr da
	copy sa dd
	lda ,b -49
	rsub sa dd		# D = -LSW
	copy sd da
	sta ,b -49
	skp da eql 0
	jmp __lrem_d_nc
	# Carry: negate MSW
	rclr da
	copy sa dd
	lda ,b -50
	rsub sa dd
	copy sd da
	sta ,b -50
	jmp __lrem_dp
__lrem_d_nc:
	# No carry: MSW = ~MSW
	lda ,b -50
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,b -50

__lrem_dp:
	# === Make divisor absolute (sign doesn't affect remainder) ===
	lda ,b -48
	skp da lst 0
	jmp __lrem_do_div
	# Negate divisor
	copy sa dd
	rclr da
	rsub sd da
	sta ,b -48

__lrem_do_div:
	# === 2-step unsigned division ===

	# Step 1: 0:abs_MSW / abs_divisor
	lda ,b -50		# A = abs_MSW
	copy sa dd		# D = abs_MSW
	rclr da			# A = 0
	ldt ,b -48		# T = abs_divisor
	rdiv st da		# A = q_hi, D = r_hi
	# q_hi not needed for remainder, only r_hi matters

	# Step 2 (overflow-safe): (r_hi * 65536 + abs_LSW) mod divisor
	# Using halving trick to keep RDIV quotient <= 32767

	# Save r_hi
	copy sd da		# A = r_hi
	sta ,b -47		# B-47 = r_hi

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
	lda ,b -47		# A = r_hi
	# A:D = r_hi : abs_LSW (32-bit value)
	sad zin shr 1		# A:D = (r_hi:abs_LSW) >> 1

	# RDIV: halved dividend / divisor
	ldt ,b -48		# T = abs_divisor
	rdiv st da		# A = half_q (unused), D = half_rem

	# Compute remainder = half_rem * 2 + bit0
	copy sd da		# A = half_rem
	sha zin 1		# A = half_rem * 2
	copy sa dd		# D = half_rem * 2
	lda ,b -45		# A = bit0
	radd sd da		# A = half_rem * 2 + bit0 = raw remainder

	# If raw_remainder >= divisor, subtract divisor
	copy sa dt		# T = raw_remainder
	lda ,b -48		# A = divisor
	skp dt mgre sa		# skip if remainder >= divisor (unsigned)
	jmp __lrem_rem_ok
	# remainder >= divisor: subtract divisor
	copy st da		# A = raw_remainder
	ldt ,b -48		# T = divisor
	rsub st da		# A = raw_remainder - divisor
	copy sa dd		# D = adjusted remainder
	jmp __lrem_sign

__lrem_rem_ok:
	copy st da		# A = raw_remainder (was in T)
	copy sa dd		# D = remainder

__lrem_sign:
	# D = unsigned remainder (fits in 16 bits)

	# === Apply sign: remainder follows dividend sign ===
	lda ,b -44
	skp da ueq 0		# skip if dividend_was_negative != 0
	jmp __lrem_pos		# dividend was positive

	# Negate remainder (16-bit value in D)
	skp dd ueq 0		# skip if remainder != 0 (negate it)
	jmp __lrem_pos		# remainder is 0, no negation needed
	rclr da
	rsub sd da		# A = -remainder
	copy sa dd		# D = -remainder
	rclr da
	rdcr da			# A = 0xFFFF (sign extend MSW for negative)
	exit

__lrem_pos:
	rclr da			# A = 0 (MSW for positive remainder)
	# D already has remainder
	exit
