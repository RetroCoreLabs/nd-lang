# cptr_norm - normalize two byte pointers for comparison
#
# On entry: AD=ptr1 (A=word,D=byte), TX=ptr2 (T=word,X=byte). L=return.
# On exit:  AD=normalized ptr1, TX=normalized ptr2.
# Algorithm: new_W = W + B/2, new_B = B & 1
# Bug #106: uses .comm scratch instead of fixed B-60..B-62.

	.text
	.globl cptr_norm
cptr_norm:
	sta i [.word __cpn_w1]		# save word_addr_1
	copy sd da
	sta i [.word __cpn_b1]		# save byte_offset_1
	# Normalize TX: T' = T + X/2, X' = X & 1
	copy sx da			# A = byte2
	sha -1				# A = byte2 >> 1
	radd st da			# A = word2 + byte2/2
	copy sa dt			# T = normalized word2
	saa 01
	rand sx da			# A = byte2 & 1
	copy sa dx			# X = normalized byte2
	# Normalize AD
	lda i [.word __cpn_b1]		# A = byte1
	copy sa dd			# D = byte1
	saa 01
	rand sd da			# A = byte1 & 1
	sta i [.word __cpn_nd]		# save new_D
	lda i [.word __cpn_b1]		# A = byte1
	sha -1				# A = byte1 / 2
	ldd i [.word __cpn_w1]		# D = word1
	radd sd da			# A = word1 + byte1/2
	ldd i [.word __cpn_nd]		# D = byte1 & 1
	exit

	.comm __cpn_w1, 1
	.comm __cpn_b1, 1
	.comm __cpn_nd, 1
