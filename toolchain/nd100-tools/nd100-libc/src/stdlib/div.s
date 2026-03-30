# div.s - Integer division with remainder (split I/D safe)
#
# int div_quot(int numer, int denom)
# int div_rem(int numer, int denom)
# void div_r(int *result, int numer, int denom)
#
# Uses csav/cret frame to access args and scratch via B-indexed
# addressing. Software division via repeated subtraction.
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text

	# --- div_quot ---
	# Returns numer / denom

	.globl _div_quot
	.globl csav
	.globl cret
_div_quot:
	ldt [.word 06 ]
	copy sl da
	jpl i [.word csav ]
	.word 06
	jmp dq_body
dq_body:
	# B+2=numer  B+3=denom
	# B-2=|numer|  B-3=|denom|  B-4=sign  B-5=quotient

	# Initialize
	saa 0
	sta ,b -4	# sign = 0 (positive)
	sta ,b -5	# quotient = 0

	# Handle numer sign
	lda ,b 2	# numer
	sta ,b -2	# |numer| (may be negated below)
	skp da geq 0
	jmp dq_nn
	jmp dq_cn
dq_nn:
	radd cm1 cld ad1 sa da	# A = -numer
	sta ,b -2	# |numer|
	lda ,b -4
	rexo cm1 cld sa da	# flip sign
	sta ,b -4
dq_cn:
	# Handle denom sign
	lda ,b 3	# denom
	sta ,b -3	# |denom|
	skp da geq 0
	jmp dq_dn
	jmp dq_div
dq_dn:
	radd cm1 cld ad1 sa da	# A = -denom
	sta ,b -3	# |denom|
	lda ,b -4
	rexo cm1 cld sa da	# flip sign
	sta ,b -4
dq_div:
	# Unsigned division: |numer| / |denom|
	lda ,b -2	# A = |numer|
dq_lp:
	copy sa dd	# D = remainder
	lda ,b -3	# A = |denom|
	skp dd mgre sa	# skip if remainder >= denom
	jmp dq_dn2	# done
	rsub sa dd	# D = remainder - denom
	copy sd da
	sta ,b -2	# save remainder
	lda ,b -5
	rinc da
	sta ,b -5	# quotient++
	lda ,b -2	# reload remainder
	jmp dq_lp
dq_dn2:
	# Apply sign to quotient
	lda ,b -4	# sign flag
	jaz dq_pos
	lda ,b -5
	radd cm1 cld ad1 sa da	# A = -quotient
	jmp i [.word cret ]
dq_pos:
	lda ,b -5	# quotient
	jmp i [.word cret ]

	# --- div_rem ---
	# Returns numer % denom

	.globl _div_rem
_div_rem:
	ldt [.word 06 ]
	copy sl da
	jpl i [.word csav ]
	.word 06
	jmp dr_body
dr_body:
	# B+2=numer  B+3=denom
	# B-2=|numer|  B-3=|denom|  B-4=sign

	saa 0
	sta ,b -4	# sign = 0

	# Handle numer sign
	lda ,b 2	# numer
	sta ,b -2
	skp da geq 0
	jmp dr_nn
	jmp dr_cn
dr_nn:
	radd cm1 cld ad1 sa da
	sta ,b -2	# |numer|
	saa 01
	sta ,b -4	# sign = 1 (numer was negative)
dr_cn:
	# Handle denom sign
	lda ,b 3	# denom
	sta ,b -3
	skp da geq 0
	jmp dr_dn
	jmp dr_div
dr_dn:
	radd cm1 cld ad1 sa da
	sta ,b -3	# |denom|
dr_div:
	lda ,b -2	# A = |numer| (will become remainder)
dr_lp:
	copy sa dd	# D = current remainder
	lda ,b -3	# A = |denom|
	skp dd mgre sa
	jmp dr_dn2	# done
	rsub sa dd	# D = remainder - denom
	copy sd da
	jmp dr_lp
dr_dn2:
	# D = remainder, apply sign
	lda ,b -4	# sign flag
	jaz dr_pos
	copy sd da	# A = remainder
	radd cm1 cld ad1 sa da	# negate
	jmp i [.word cret ]
dr_pos:
	copy sd da	# A = remainder
	jmp i [.word cret ]

	# --- div_r ---
	# Stores quotient and remainder to result array

	.globl _div_r
_div_r:
	ldt [.word 010 ]
	copy sl da
	jpl i [.word csav ]
	.word 010
	jmp dvr_body
dvr_body:
	# B+2=result  B+3=numer  B+4=denom
	# B-2=|numer|  B-3=|denom|  B-4=nsign  B-5=qsign  B-6=quotient

	saa 0
	sta ,b -4	# nsign = 0
	sta ,b -5	# qsign = 0
	sta ,b -6	# quotient = 0

	# Handle numer sign
	lda ,b 3	# numer
	sta ,b -2
	skp da geq 0
	jmp dvr_nn
	jmp dvr_cn
dvr_nn:
	radd cm1 cld ad1 sa da
	sta ,b -2	# |numer|
	saa 01
	sta ,b -4	# nsign = 1
	sta ,b -5	# qsign = 1
dvr_cn:
	# Handle denom sign
	lda ,b 4	# denom
	sta ,b -3
	skp da geq 0
	jmp dvr_dn
	jmp dvr_go
dvr_dn:
	radd cm1 cld ad1 sa da
	sta ,b -3	# |denom|
	lda ,b -5
	rexo cm1 cld sa da
	sta ,b -5	# flip qsign
dvr_go:
	lda ,b -2	# A = |numer|
dvr_lp:
	copy sa dd
	lda ,b -3
	skp dd mgre sa
	jmp dvr_done
	rsub sa dd
	copy sd da
	sta ,b -2	# save remainder
	lda ,b -6
	rinc da
	sta ,b -6	# quotient++
	lda ,b -2
	jmp dvr_lp
dvr_done:
	# D = |remainder|, apply signs and store
	# Quotient sign
	lda ,b -5	# qsign
	jaz dvr_qp
	lda ,b -6
	radd cm1 cld ad1 sa da
	sta ,b -6	# -quotient
dvr_qp:
	# Remainder sign (same as numer)
	lda ,b -4	# nsign
	jaz dvr_rp
	copy sd da
	radd cm1 cld ad1 sa da
	copy sa dd	# D = -remainder
dvr_rp:
	# Store results: result[0] = quotient, result[1] = remainder
	lda ,b 2	# result pointer
	copy sa dx	# X = result pointer
	lda ,b -6	# quotient
	sta ,x 0	# result[0] = quotient
	copy sd da	# A = remainder
	sta ,x 1	# result[1] = remainder
	jmp i [.word cret ]
