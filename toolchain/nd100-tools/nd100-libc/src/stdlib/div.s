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
#   div_r:    arg0 (result) at B-076, arg1 (numer) at B-075, arg2 (denom) at B-074
#   div_quot: arg0 (numer) at B-076, arg1 (denom) at B-075
#   div_rem:  arg0 (numer) at B-076, arg1 (denom) at B-075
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
	lda ,b -076	# A = numer
	sta ,b -074	# scratch: numer
	lda ,b -075	# A = denom
	sta ,b -073	# scratch: denom
	# Track result sign: negative if signs differ
	stz ,b -072	# sign flag = 0 (positive)
	lda ,b -074	# numer
	skp da geq 0	# skip if numer >= 0
	jmp dq_nn	# numer negative
	jmp dq_cn	# numer positive, check denom
dq_nn:
	radd cm1 cld ad1 sa da	# A = -numer (make positive)
	sta ,b -074	# save |numer|
	lda ,b -072
	rexo cm1 cld sa da	# flip sign flag (A = ~A)
	sta ,b -072
dq_cn:
	lda ,b -073	# denom
	skp da geq 0
	jmp dq_dn
	jmp dq_div	# denom positive
dq_dn:
	radd cm1 cld ad1 sa da	# A = -denom
	sta ,b -073	# save |denom|
	lda ,b -072
	rexo cm1 cld sa da	# flip sign flag
	sta ,b -072
dq_div:
	# Unsigned division: |numer| / |denom|
	stz ,b -071	# quotient = 0
	lda ,b -074	# A = |numer|
dq_lp:
	copy sa dd	# D = remainder
	lda ,b -073	# A = |denom|
	skp dd mgre sa	# skip if D >= A (unsigned: remainder >= denom)
	jmp dq_dn2	# remainder < denom, done
	rsub sa dd	# D = D - A = remainder - denom
	copy sd da	# A = new remainder
	sta ,b -074	# save remainder
	lda ,b -071
	rinc da
	sta ,b -071	# quotient++
	lda ,b -074	# reload remainder
	jmp dq_lp
dq_dn2:
	# Apply sign to quotient
	lda ,b -072	# sign flag
	jaz dq_pos	# if 0, result is positive
	lda ,b -071	# quotient
	radd cm1 cld ad1 sa da	# A = -quotient
	exit
dq_pos:
	lda ,b -071	# quotient
	exit

	# --- div_rem ---
	# Returns numer % denom

	.globl _div_rem
_div_rem:
	lda ,b -076	# A = numer
	sta ,b -074	# scratch: numer
	lda ,b -075	# A = denom
	sta ,b -073	# scratch: denom
	# Track sign of remainder (same sign as numer)
	stz ,b -072	# sign flag
	lda ,b -074
	skp da geq 0
	jmp dr_nn
	jmp dr_cn
dr_nn:
	radd cm1 cld ad1 sa da
	sta ,b -074	# |numer|
	saa 01
	sta ,b -072	# sign = 1 (numer was negative)
dr_cn:
	lda ,b -073
	skp da geq 0
	jmp dr_dn
	jmp dr_div
dr_dn:
	radd cm1 cld ad1 sa da
	sta ,b -073	# |denom|
dr_div:
	lda ,b -074	# A = |numer| (will become remainder)
dr_lp:
	copy sa dd	# D = current remainder
	lda ,b -073	# A = |denom|
	skp dd mgre sa	# skip if remainder >= denom
	jmp dr_dn2	# done
	rsub sa dd	# D = remainder - denom
	copy sd da	# A = new remainder
	jmp dr_lp
dr_dn2:
	# D = remainder
	copy sd da	# A = remainder
	# Apply sign
	lda ,b -072	# sign flag
	jaz dr_pos
	copy sd da	# A = remainder
	radd cm1 cld ad1 sa da	# negate
	exit
dr_pos:
	copy sd da	# A = remainder
	exit

	# --- div_r ---
	# Stores quotient and remainder to result array

	.globl _div_r
_div_r:
	# Read all args before using any scratch slots
	# arg0=result at B-076, arg1=numer at B-075, arg2=denom at B-074
	lda ,b -074	# denom (read before any scratch writes)
	sta ,b -071	# scratch: denom
	lda ,b -075	# numer
	sta ,b -072	# scratch: numer
	lda ,b -076	# result pointer
	sta ,b -070	# scratch: result pointer
	# Do unsigned division (simplified: assume positive for now)
	# Handle signs
	stz ,b -067	# numer sign
	stz ,b -066	# quot sign
	lda ,b -072	# numer
	skp da geq 0
	jmp dvr_nn
	jmp dvr_cn
dvr_nn:
	radd cm1 cld ad1 sa da
	sta ,b -072	# |numer|
	saa 01
	sta ,b -067	# numer was negative
	sta ,b -066	# quot sign flipped
dvr_cn:
	lda ,b -071	# denom
	skp da geq 0
	jmp dvr_dn
	jmp dvr_go
dvr_dn:
	radd cm1 cld ad1 sa da
	sta ,b -071	# |denom|
	lda ,b -066
	rexo cm1 cld sa da
	sta ,b -066	# flip quot sign
dvr_go:
	stz ,b -065	# quotient = 0
	lda ,b -072	# A = |numer|
dvr_lp:
	copy sa dd
	lda ,b -071
	skp dd mgre sa
	jmp dvr_done
	rsub sa dd
	copy sd da
	sta ,b -072	# save remainder
	lda ,b -065
	rinc da
	sta ,b -065	# quotient++
	lda ,b -072
	jmp dvr_lp
dvr_done:
	# D = |remainder|, apply signs and store
	# Quotient sign
	lda ,b -066
	jaz dvr_qp
	lda ,b -065
	radd cm1 cld ad1 sa da
	sta ,b -065	# -quotient
dvr_qp:
	# Remainder sign (same as numer)
	lda ,b -067
	jaz dvr_rp
	copy sd da
	radd cm1 cld ad1 sa da
	copy sa dd	# D = -remainder
dvr_rp:
	# Store results: result[0] = quotient, result[1] = remainder
	lda ,b -070	# A = result pointer
	copy sa dx	# X = result pointer (for X-relative STA)
	lda ,b -065	# A = quotient
	sta ,x 0	# result[0] = quotient
	copy sd da	# A = remainder
	sta ,x 1	# result[1] = remainder
	exit
