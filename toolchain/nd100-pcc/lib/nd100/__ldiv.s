# __ldiv / __lrem - signed long (32-bit) division and remainder
# __uldiv / __ulrem - unsigned long (32-bit) division and remainder
#
# All four entry points live in this one source file and share a single
# file-local divide core (__dm_core), so the __lrem symbol is provided from
# here; __lrem.s is intentionally empty.  __dm_mode bit0 = remainder,
# bit1 = unsigned (no sign handling).
#
# On entry: A:D=dividend (A=MSW, D=LSW), T:X=divisor (T=MSW, X=LSW). L=return.
# On exit:  A:D=result (quotient for __ldiv, remainder for __lrem).
# Clobbers: T, X.
#
# Full 32-bit / 32-bit division via shift-subtract. The previous version used
# RDIV (32/16) and ignored the divisor MSW (T), giving wrong results for any
# divisor > 16 bits (e.g. SECS_PER_DAY = 86400), and it mishandled the sign of
# a negative divisor. This version computes correct signs for both operands:
# the quotient sign is the XOR of the operand signs and the remainder takes the
# sign of the dividend (C semantics, a % -b == a % b). Handles the whole signed
# 32-bit range except 0x80000000 (INT32_MIN), whose two's-complement absolute
# value overflows.
#
# Bug #106: scratch sits well below the caller frame (B-(NNN+20)), keeping the
# routine reentrant. Three .comm words are used only during the short setup
# window before the scratch base is computed.
#
# Scratch layout (X-relative, 10 words):
#   +0=rem_hi +1=rem_lo +2=q_hi +3=q_lo +4=div_hi +5=div_lo
#   +6=quot_neg +7=count +8=carry_lo +9=carry_hi
#   (+ separate __dm_rem_neg .comm)
# carry_hi is the bit shifted out of rem_hi: with an unsigned divisor of
# 2^31 or more, rem << 1 can pass 2^32, and then rem > divisor always.

	.text
	.globl __ldiv
__ldiv:
	sta i [.word __dm_sa]		# dividend MSW
	rclr da
	sta i [.word __dm_mode]		# mode 0 = quotient
	jmp __dm_core

	.globl __lrem
__lrem:
	sta i [.word __dm_sa]		# dividend MSW
	saa 01
	sta i [.word __dm_mode]		# mode 1 = remainder
	jmp __dm_core

	.globl __uldiv
__uldiv:
	sta i [.word __dm_sa]		# dividend MSW
	saa 02
	sta i [.word __dm_mode]		# mode 2 = unsigned quotient
	jmp __dm_core

	.globl __ulrem
__ulrem:
	sta i [.word __dm_sa]		# dividend MSW
	saa 03
	sta i [.word __dm_mode]		# mode 3 = unsigned remainder
	jmp __dm_core

__dm_core:
	# regs now: D=dividend LSW, T=divisor MSW, X=divisor LSW
	copy sx da
	sta i [.word __dm_sx]		# divisor LSW
	# X = scratch base = B - (NNN + 20), clear of caller locals/linkage
	lda ,b -1
	aaa 024
	copy sb dx
	rsub sa dx
	copy sd da
	sta ,x 3			# q_lo = dividend LSW
	lda i [.word __dm_sa]
	sta ,x 2			# q_hi = dividend MSW
	copy st da
	sta ,x 4			# div_hi = divisor MSW
	lda i [.word __dm_sx]
	sta ,x 5			# div_lo = divisor LSW

	# === signs; make dividend and divisor absolute ===
	rclr da
	sta ,x 6			# quot_neg = 0
	sta ,x 0			# rem_hi = 0
	sta ,x 1			# rem_lo = 0
	sta i [.word __dm_rem_neg]	# rem_neg = 0
	# unsigned (mode bit1): operands are already absolute
	lda i [.word __dm_mode]
	bskp zro 010 da			# bit1 == 0 -> signed, skip the jmp
	jmp __dm_vpos
	# dividend sign -> rem_neg and quot_neg both toggle
	lda ,x 2
	jap __dm_dpos
	saa 01
	sta i [.word __dm_rem_neg]	# remainder follows dividend sign
	lda ,x 6
	rinc da
	sta ,x 6			# quot_neg ^= dividend sign
	rclr da
	copy sa dd
	lda ,x 3
	rsub sa dd			# D = -q_lo
	copy sd da
	sta ,x 3
	skp da eql 0
	jmp __dm_dn_nc
	rclr da
	copy sa dd
	lda ,x 2
	rsub sa dd
	copy sd da
	sta ,x 2
	jmp __dm_dpos
__dm_dn_nc:
	lda ,x 2
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 2
__dm_dpos:
	# divisor sign -> quot_neg toggles (remainder unaffected)
	lda ,x 4
	jap __dm_vpos
	lda ,x 6
	rinc da
	sta ,x 6
	rclr da
	copy sa dd
	lda ,x 5
	rsub sa dd			# D = -div_lo
	copy sd da
	sta ,x 5
	skp da eql 0
	jmp __dm_vn_nc
	rclr da
	copy sa dd
	lda ,x 4
	rsub sa dd
	copy sd da
	sta ,x 4
	jmp __dm_vpos
__dm_vn_nc:
	lda ,x 4
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 4
__dm_vpos:

	# === shift-subtract loop, 32 iterations ===
	saa 040
	sta ,x 7			# count = 32
__dm_loop:
	lda ,x 2
	sha zin shr 017			# carry_lo = q_hi bit15
	sta ,x 8
	lda ,x 0
	sha zin shr 017			# carry_hi = rem_hi bit15
	sta ,x 9
	ldd ,x 2
	sad zin 1
	std ,x 2			# low 32 <<= 1
	ldd ,x 0
	sad zin 1
	std ,x 0			# rem <<= 1
	lda ,x 8
	jaz __dm_nocar
	lda ,x 1
	aaa 1
	sta ,x 1
__dm_nocar:
	# rem passed 2^32: it is above any divisor
	lda ,x 9
	jaz __dm_cmp
	jmp __dm_dosub
__dm_cmp:
	# compare rem >= divisor (unsigned 32-bit)
	lda ,x 4
	copy sa dt			# T = div_hi
	lda ,x 0			# A = rem_hi
	skp da ueq st
	jmp __dm_cmplo			# rem_hi == div_hi -> compare low
	skp da mgre st
	jmp __dm_nosub			# rem_hi < div_hi
	jmp __dm_dosub			# rem_hi > div_hi
__dm_cmplo:
	lda ,x 5
	copy sa dt			# T = div_lo
	lda ,x 1			# A = rem_lo
	skp da mgre st
	jmp __dm_nosub			# rem_lo < div_lo
__dm_dosub:
	lda ,x 5
	copy sa dt			# T = div_lo
	lda ,x 1			# A = rem_lo
	skp da mgre st
	jmp __dm_borrow			# rem_lo < div_lo -> borrow
	rsub st da			# rem_lo - div_lo
	sta ,x 1
	lda ,x 4
	copy sa dt
	lda ,x 0
	rsub st da			# rem_hi - div_hi
	sta ,x 0
	jmp __dm_qbit
__dm_borrow:
	rsub st da			# rem_lo - div_lo (wraps)
	sta ,x 1
	lda ,x 4
	copy sa dt
	lda ,x 0
	rsub st da			# rem_hi - div_hi
	rdcr da				# - borrow
	sta ,x 0
__dm_qbit:
	lda ,x 3
	aaa 1				# set quotient bit0
	sta ,x 3
__dm_nosub:
	lda ,x 7
	rdcr da
	sta ,x 7
	jaz __dm_done
	jmp __dm_loop
__dm_done:
	# === select result and apply sign ===
	lda i [.word __dm_mode]
	bskp one 0 da			# bit0 == 1 (remainder) -> skip the jmp
	jmp __dm_quot

	# --- remainder in (rem_hi:rem_lo) at x0:x1 ---
	lda i [.word __dm_rem_neg]
	jaz __dm_rem_ready
	rclr da
	copy sa dd
	lda ,x 1
	rsub sa dd			# D = -rem_lo
	copy sd da
	sta ,x 1
	skp da eql 0
	jmp __dm_rem_nc
	rclr da
	copy sa dd
	lda ,x 0
	rsub sa dd
	copy sd da
	sta ,x 0
	jmp __dm_rem_ready
__dm_rem_nc:
	lda ,x 0
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 0
__dm_rem_ready:
	ldd ,x 0			# A=rem_hi (MSW), D=rem_lo (LSW)
	exit

__dm_quot:
	# --- quotient in (q_hi:q_lo) at x2:x3 ---
	lda ,x 6
	bskp zro 0 da			# bit0==0 (even) -> positive
	jmp __dm_qneg
	jmp __dm_quot_ready
__dm_qneg:
	rclr da
	copy sa dd
	lda ,x 3
	rsub sa dd			# D = -q_lo
	copy sd da
	sta ,x 3
	skp da eql 0
	jmp __dm_q_nc
	rclr da
	copy sa dd
	lda ,x 2
	rsub sa dd
	copy sd da
	sta ,x 2
	jmp __dm_quot_ready
__dm_q_nc:
	lda ,x 2
	rinc da
	copy sa dd
	rclr da
	rsub sd da
	sta ,x 2
__dm_quot_ready:
	ldd ,x 2			# A=q_hi (MSW), D=q_lo (LSW)
	exit

	.comm __dm_sa, 1
	.comm __dm_sx, 1
	.comm __dm_mode, 1
	.comm __dm_rem_neg, 1
