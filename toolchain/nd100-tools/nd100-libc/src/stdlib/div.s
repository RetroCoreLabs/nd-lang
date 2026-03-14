# div.s - Integer division with remainder (leaf, hand-optimized)
#
# void div_r(int *result, int numer, int denom)
# int div_quot(int numer, int denom)
# int div_rem(int numer, int denom)
#
# Uses software division since ND-100 has no single RDIV instruction
# for signed integer division in the basic instruction set.
#
# Division algorithm: repeated subtraction with sign handling.
#
# On entry (leaf convention):
#   L = return address
#   B = caller's frame pointer
#   div_quot: arg0 (numer) at arg_base+0, arg1 (denom) at arg_base+1
#   div_rem:  arg0 (numer) at arg_base+0, arg1 (denom) at arg_base+1
#   div_r:    arg0 (result) at arg_base+0, arg1 (numer) at arg_base+1,
#             arg2 (denom) at arg_base+2
#     where arg_base = B - (NNN + 1), NNN = MEM[B-1]
#
# div_r returns: void (stores to result[0]=quot, result[1]=rem)
# div_quot returns: quotient in A
# div_rem returns: remainder in A
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- div_quot ---
	# Returns numer / denom

	.globl _div_quot
_div_quot:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load args to .data scratch
	lda ,x 0	# numer
	sta i Ldq_num
	lda ,x 1	# denom
	sta i Ldq_den
	# Track result sign: negative if signs differ
	stz i Ldq_sign	# sign flag = 0 (positive)
	lda i Ldq_num	# numer
	skp da geq 0	# skip if numer >= 0
	jmp dq_nn	# numer negative
	jmp dq_cn	# numer positive, check denom
dq_nn:
	radd cm1 cld ad1 sa da	# A = -numer (make positive)
	sta i Ldq_num	# save |numer|
	lda i Ldq_sign
	rexo cm1 cld sa da	# flip sign flag (A = ~A)
	sta i Ldq_sign
dq_cn:
	lda i Ldq_den	# denom
	skp da geq 0
	jmp dq_dn
	jmp dq_div	# denom positive
dq_dn:
	radd cm1 cld ad1 sa da	# A = -denom
	sta i Ldq_den	# save |denom|
	lda i Ldq_sign
	rexo cm1 cld sa da	# flip sign flag
	sta i Ldq_sign
dq_div:
	# Unsigned division: |numer| / |denom|
	stz i Ldq_quot	# quotient = 0
	lda i Ldq_num	# A = |numer|
dq_lp:
	copy sa dd	# D = remainder
	lda i Ldq_den	# A = |denom|
	skp dd mgre sa	# skip if D >= A (unsigned: remainder >= denom)
	jmp dq_dn2	# remainder < denom, done
	rsub sa dd	# D = D - A = remainder - denom
	copy sd da	# A = new remainder
	sta i Ldq_num	# save remainder
	lda i Ldq_quot
	rinc da
	sta i Ldq_quot	# quotient++
	lda i Ldq_num	# reload remainder
	jmp dq_lp
dq_dn2:
	# Apply sign to quotient
	lda i Ldq_sign	# sign flag
	jaz dq_pos	# if 0, result is positive
	lda i Ldq_quot	# quotient
	radd cm1 cld ad1 sa da	# A = -quotient
	exit
dq_pos:
	lda i Ldq_quot	# quotient
	exit

Ldq_num:  .word dq_num
Ldq_den:  .word dq_den
Ldq_sign: .word dq_sign
Ldq_quot: .word dq_quot

	# --- div_rem ---
	# Returns numer % denom

	.globl _div_rem
_div_rem:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load args to .data scratch
	lda ,x 0	# numer
	sta i Ldr_num
	lda ,x 1	# denom
	sta i Ldr_den
	# Track sign of remainder (same sign as numer)
	stz i Ldr_sign	# sign flag
	lda i Ldr_num
	skp da geq 0
	jmp dr_nn
	jmp dr_cn
dr_nn:
	radd cm1 cld ad1 sa da
	sta i Ldr_num	# |numer|
	saa 01
	sta i Ldr_sign	# sign = 1 (numer was negative)
dr_cn:
	lda i Ldr_den
	skp da geq 0
	jmp dr_dn
	jmp dr_div
dr_dn:
	radd cm1 cld ad1 sa da
	sta i Ldr_den	# |denom|
dr_div:
	lda i Ldr_num	# A = |numer| (will become remainder)
dr_lp:
	copy sa dd	# D = current remainder
	lda i Ldr_den	# A = |denom|
	skp dd mgre sa	# skip if remainder >= denom
	jmp dr_dn2	# done
	rsub sa dd	# D = remainder - denom
	copy sd da	# A = new remainder
	jmp dr_lp
dr_dn2:
	# D = remainder
	copy sd da	# A = remainder
	# Apply sign
	lda i Ldr_sign	# sign flag
	jaz dr_pos
	copy sd da	# A = remainder
	radd cm1 cld ad1 sa da	# negate
	exit
dr_pos:
	copy sd da	# A = remainder
	exit

Ldr_num:  .word dr_num
Ldr_den:  .word dr_den
Ldr_sign: .word dr_sign

	# --- div_r ---
	# Stores quotient and remainder to result array

	.globl _div_r
_div_r:
	# Dynamic arg access
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx	# X = arg base
	# Load args to .data scratch
	lda ,x 0	# result pointer
	sta i Lvr_res
	lda ,x 1	# numer
	sta i Lvr_num
	lda ,x 2	# denom
	sta i Lvr_den
	# Handle signs
	stz i Lvr_nsign	# numer sign
	stz i Lvr_qsign	# quot sign
	lda i Lvr_num	# numer
	skp da geq 0
	jmp dvr_nn
	jmp dvr_cn
dvr_nn:
	radd cm1 cld ad1 sa da
	sta i Lvr_num	# |numer|
	saa 01
	sta i Lvr_nsign	# numer was negative
	sta i Lvr_qsign	# quot sign flipped
dvr_cn:
	lda i Lvr_den	# denom
	skp da geq 0
	jmp dvr_dn
	jmp dvr_go
dvr_dn:
	radd cm1 cld ad1 sa da
	sta i Lvr_den	# |denom|
	lda i Lvr_qsign
	rexo cm1 cld sa da
	sta i Lvr_qsign	# flip quot sign
dvr_go:
	stz i Lvr_quot	# quotient = 0
	lda i Lvr_num	# A = |numer|
dvr_lp:
	copy sa dd
	lda i Lvr_den
	skp dd mgre sa
	jmp dvr_done
	rsub sa dd
	copy sd da
	sta i Lvr_num	# save remainder
	lda i Lvr_quot
	rinc da
	sta i Lvr_quot	# quotient++
	lda i Lvr_num
	jmp dvr_lp
dvr_done:
	# D = |remainder|, apply signs and store
	# Quotient sign
	lda i Lvr_qsign
	jaz dvr_qp
	lda i Lvr_quot
	radd cm1 cld ad1 sa da
	sta i Lvr_quot	# -quotient
dvr_qp:
	# Remainder sign (same as numer)
	lda i Lvr_nsign
	jaz dvr_rp
	copy sd da
	radd cm1 cld ad1 sa da
	copy sa dd	# D = -remainder
dvr_rp:
	# Store results: result[0] = quotient, result[1] = remainder
	lda i Lvr_res	# A = result pointer
	copy sa dx	# X = result pointer (for X-relative STA)
	lda i Lvr_quot	# A = quotient
	sta ,x 0	# result[0] = quotient
	copy sd da	# A = remainder
	sta ,x 1	# result[1] = remainder
	exit

Lvr_res:   .word vr_res
Lvr_num:   .word vr_num
Lvr_den:   .word vr_den
Lvr_nsign: .word vr_nsign
Lvr_qsign: .word vr_qsign
Lvr_quot:  .word vr_quot

	.data
dq_num:	 .word 0
dq_den:	 .word 0
dq_sign: .word 0
dq_quot: .word 0
dr_num:	 .word 0
dr_den:	 .word 0
dr_sign: .word 0
vr_res:	 .word 0
vr_num:	 .word 0
vr_den:	 .word 0
vr_nsign: .word 0
vr_qsign: .word 0
vr_quot: .word 0
