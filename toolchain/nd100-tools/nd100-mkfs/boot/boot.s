# boot.s - ND-100 SMD disk boot block
#
# Loaded at address 0 by the emulator's SMD bootstrap mechanism
# (4 sectors = 2048 words from LBA 0 to physical address 0).
#
# Reads payload (text+data) from disk sectors 4+ into memory
# at param_load_addr, then jumps to the payload entry point.
#
# Parameters at labeled offsets are patched by mkboot:
#   param_load_addr  - DMA target address (default 04000)
#   param_word_count - words to read (patched by mkboot)
#   param_entry      - jump target (patched by mkboot)
#   param_sector     - starting disk sector (default 4)
#   param_head       - starting head (default 0)
#   param_cyl        - starting cylinder (default 0)
#
# SMD controller IOX addresses (base 01540):
#   01541 - Load Core Address (flip-flop: 1st=HI8, 2nd=LO16)
#   01543 - Load Block Address I/II (mux selects I vs II)
#   01544 - Read Status Register (also resets flip-flops)
#   01545 - Load Control Word
#   01547 - Load Word Counter (flip-flop: 1st=HI8, 2nd=LO16)
#
# Copyright (c) 2026, Ronny Hansen
# BSD 3-Clause License. See LICENSE.

	.text
	.globl start
start:
	piof			# disable memory management and interrupts

	# Print "Boot" message via console IOX 0305/0306
	saa 0102		# 'B' (66 decimal)
	jpl putch
	saa 0157		# 'o' (111 decimal)
	jpl putch
	saa 0157		# 'o'
	jpl putch
	saa 0164		# 't' (116 decimal)
	jpl putch
	saa 012			# '\n' (10 decimal)
	jpl putch

	# --- SMD disk read ---

	# Device clear (CWR bit 4 = 020)
	saa 020
	iox 01545

	# Read status to reset flip-flops
	iox 01544

	# Block Address I: (head << 8) | sector
	# CWR mux bit (15) is 0 after device clear
	lda param_head
	sha zin 010		# A = head << 8
	add param_sector	# A = (head << 8) + sector
	iox 01543		# load Block Address I

	# Set CWR mux bit (bit 15) for Block Address II
	lda cwr_mux
	iox 01545

	# Block Address II: cylinder
	lda param_cyl
	iox 01543		# load Block Address II

	# Clear mux bit
	saa 0
	iox 01545

	# Read status to reset flip-flops before address/counter load
	iox 01544

	# Core Address (flip-flop: 1st write = HI 8 bits, 2nd = LO 16 bits)
	saa 0			# HI 8 bits = 0 (address < 64KW)
	iox 01541		# 1st write: HI
	lda param_load_addr
	iox 01541		# 2nd write: LO (load address)

	# Word Counter (flip-flop: 1st write = HI 8 bits, 2nd = LO 16 bits)
	saa 0			# HI 8 bits = 0 (count < 64KW)
	iox 01547		# 1st write: HI
	lda param_word_count
	iox 01547		# 2nd write: LO (word count)

	# Save entry point for later jump
	lda param_entry
	sta entry_addr

	# GO - M0 Read Transfer (CWR bit 2 = active, op bits 11-14 = 0)
	saa 04
	iox 01545

	# Poll until controller is no longer active (status bit 2 = 0)
poll:
	iox 01544		# A = status register
	copy sa dd		# D = status (save for error check)
	saa 04			# A = bit 2 mask (active)
	rand sd da		# A = status & 04
	skp da eql		# skip if A == 0 (not active, done)
	jmp poll		# still active, loop

	# Check for hardware error (status bit 4 = 020)
	saa 020			# A = bit 4 mask
	rand sd da		# A = saved_status & 020
	skp da eql		# skip if A == 0 (no error)
	jmp error

	# Print "OK" and newline
	saa 0117		# 'O' (79 decimal)
	jpl putch
	saa 0113		# 'K' (75 decimal)
	jpl putch
	saa 012			# '\n'
	jpl putch

	# Jump to payload entry point
	jmp i entry_addr

error:
	# Print "E!" on error
	saa 0105		# 'E' (69 decimal)
	jpl putch
	saa 041			# '!' (33 decimal)
	jpl putch
	saa 012			# '\n'
	jpl putch
	halt
	jmp error

# -----------------------------------------------------------------
# putch - Print character in A via console IOX
# Uses L register for return address (call with jpl putch)
# -----------------------------------------------------------------
putch:
	sta chtmp
pc1:
	iox 0306		# A = output status
	copy sa dd		# D = status
	saa 010			# A = 8 (bit 3 mask = ready)
	rand sd da		# A = status & 8
	skp da ueq		# skip if A != 0 (ready, UEQ=unequal)
	jmp pc1			# not ready, poll again
	lda chtmp		# A = saved character
	iox 0305		# write char to terminal
	exit			# return via L

chtmp:	.word 0

# -----------------------------------------------------------------
# Parameters - patched by mkboot via symbol table lookup
# -----------------------------------------------------------------
	.globl param_load_addr
	.globl param_word_count
	.globl param_entry
	.globl param_sector
	.globl param_head
	.globl param_cyl

param_load_addr:  .word 04000	# DMA target word address
param_word_count: .word 0	# words to read (patched)
param_entry:      .word 04000	# entry point (patched)
param_sector:     .word 4	# starting sector
param_head:       .word 0	# starting head
param_cyl:        .word 0	# starting cylinder

# Private storage
entry_addr:       .word 0	# jump target (copied from param_entry)
cwr_mux:          .word 0100000	# CWR mux bit (bit 15 = 0x8000)
