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
# Uses caller stack: B-50 through B-44
#
# Algorithm:
#   Same as __ldiv but returns remainder instead of quotient.
#   Remainder sign follows the dividend sign (C convention).

	.text
	.globl __lrem
__lrem:
	# Save inputs
	sta ,b -50		# B-50 = dividend MSW
	std ,b -49		# B-49 = dividend LSW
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
	rclr da
	ldd ,b -50		# D = abs_MSW
	ldt ,b -48		# T = abs_divisor
	rdiv st da		# A = q_hi, D = r_hi

	# Step 2: r_hi:abs_LSW / abs_divisor
	copy sd da		# A = r_hi
	ldd ,b -49		# D = abs_LSW
	rdiv st da		# A = q_lo, D = remainder

	# Remainder is in D (always 0..divisor-1, fits in 16 bits)
	# Result as long: A=0, D=remainder (unsigned)

	# === Apply sign: remainder follows dividend sign ===
	lda ,b -44
	skp da ueq 0		# skip if dividend_was_negative != 0
	jmp __lrem_pos		# dividend was positive

	# Negate remainder (16-bit value in D)
	skp dd eql 0		# skip if remainder == 0
	jmp __lrem_pos		# remainder 0 stays 0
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
