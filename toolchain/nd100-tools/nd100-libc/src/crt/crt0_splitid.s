# crt0_splitid.s - Bare-metal bootstrap for split I/D (0411) testing
#
# Runs at PIL 0 (ring 3). Sets up MMS-2 page tables so PIL 1
# (ring 2) has separate I-space and D-space, then runs the
# program at PIL 1.
#
# Emulator loads 0411:  text at phys 0, data at phys 0200000 (64K)
#
# Page tables:
#   PT 0: VPN 0..63 -> PPN 0..63   (fetch+read+write, ring 3)
#   PT 1: VPN 0..63 -> PPN 64..127 (read+write, ring 2)
#
# PCR: PIL 0 = PT0/ring3, PIL 1 = PT0+APT1/ring2, PIL 14 = PT0/ring3
# SEXI is machine-global. PTM set for PIL 1 only.
#
# All constants loaded from data-before-code block to avoid
# literal pool distance issues.

	.text
	.globl start
	.globl _start2

start:
	jmp boot_code

	# === Constants (data-before-code, P-relative accessible) ===
K_shadow_pt0:	.word 0174000		# PT 0 shadow RAM base
K_shadow_pt1:	.word 0174200		# PT 1 shadow RAM base
K_shadow_end:	.word 0174400		# end of PT 1
K_pte_ispace:	.word 0162000		# FPM+RPM+WPM, ring 2
K_pte_dspace:	.word 0142000		# WPM+RPM, ring 2
K_pcr_pil0:	.word 07		# PT=0, APT=0, level=0, ring 3, MMS2
K_pcr_pil14:	.word 0167		# PT=0, APT=0, level=14, ring 3, MMS2
K_pcr_pil1:	.word 0216		# PT=0, APT=1, level=1, ring 2, MMS2
K_pie:		.word 040003		# levels 0, 1, 14
K_iie:		.word 003776		# all internal interrupts except MON
K_panic14:	.word panic14		# panic handler address
K_panic_stk:	.word panic_stk		# panic stack address
K_start2:	.word _start2		# program entry
K_stack_top:	.word 01777		# top of D-space click 0

boot_code:
	# === Phase 0: Clear internal registers ===
	tra pes
	tra pcr			# clears PGS
	tra pea
	tra iic

	# === Phase 1: Enable SEXI (machine-global) ===
	sex

	# === Phase 2: Set PCR for PIL 0 BEFORE shadow RAM writes ===
	# The hardware uses PCR bit 2 (MMS-2 flag) to route
	# addresses 0xF800+ to 16PT shadow RAM. Without it,
	# writes miss shadow RAM and go to regular memory.
	lda K_pcr_pil0
	trr pcr			# PCR[0]: PT=0, ring 3, MMS2

	# === Phase 3: Clear page tables 0 and 1 ===
	lda K_shadow_pt0
	copy sa dx		# X = shadow RAM base
	saa 0
	copy sa dd		# A=0, D=0
pt_clr:
	std ,x 0		# clear 2 words
	rinc dx
	rinc dx
	lda K_shadow_end
	skp dx eql sa		# X == end? skip to exit
	jmp pt_clr_body
	jmp pt0_setup
pt_clr_body:
	saa 0
	copy sa dd
	jmp pt_clr

	# === Phase 4: Set up PT 0 (I-space + kernel) ===
	# FPM+RPM+WPM, ring 3 -> identity map PPN=VPN
pt0_setup:
	lda K_shadow_pt0
	copy sa dx		# X = PT 0 base
	saa 0
	copy sa dt		# T = VPN/PPN counter (0..63)
pt0_loop:
	lda K_pte_ispace	# A = PTE hi
	copy st dd		# D = PPN = VPN
	std ,x 0
	rinc dx
	rinc dx
	rinc dt
	saa 0100		# A = 64
	skp dt gre sa		# T >= 64? done
	jmp pt0_loop

	# === Phase 5: Set up PT 1 (D-space at phys 64K) ===
	# WPM+RPM, ring 2 -> PPN = VPN + 64
pt1_setup:
	lda K_shadow_pt1
	copy sa dx		# X = PT 1 base
	saa 0
	copy sa dt		# T = VPN counter (0..63)
pt1_loop:
	copy st da		# A = VPN
	aaa 0100		# A = VPN + 64 = PPN
	copy sa dd		# D = PPN
	lda K_pte_dspace	# A = PTE hi
	std ,x 0
	rinc dx
	rinc dx
	rinc dt
	saa 0100		# A = 64
	skp dt gre sa		# T >= 64? done
	jmp pt1_loop

	# === Phase 6: Set up PIL 14 (panic handler) ===
	lda K_panic14
	irw 0160 dp		# PIL 14 P
	lda K_panic_stk
	irw 0160 db		# PIL 14 B

	# === Phase 7: Set remaining PCRs ===
	lda K_pcr_pil14
	trr pcr			# PCR[14]: PT=0, ring 3
	lda K_pcr_pil1
	trr pcr			# PCR[1]: PT=0, APT=1, ring 2

	# === Phase 8: Set PTM in PIL 1 STS ===
	irr 010			# A = PIL 1 STS
	copy sa dt		# T = old STS
	saa 01
	rora st da		# A = STS | PTM
	irw 010			# PIL 1 STS

	# === Phase 9: Set PIL 1 registers ===
	lda K_stack_top
	irw 010 db		# PIL 1 B = stack top
	lda K_start2
	irw 010 dp		# PIL 1 P = _start2

	# === Phase 10: Set PIE and IIE ===
	lda K_pie
	trr pie			# PIE = exact value
	lda K_iie
	trr iie			# IIE = exact value

	# === Phase 11: Enable paging and run ===
	pon
	saa 02			# PID bit 1
	mst pid
	ion
	wait			# PIL 0 drops, PIL 1 runs

	# Program exited.
	pof
	halt

# === Panic handler for PIL 14 ===
# After halt: A=IIC, D=IIC, T=faulting PC, X=PGS
panic14:
	tra iic
	copy sa dd		# D = IIC
	tra pcr			# A = PGS
	copy sa dx		# X = PGS
	irr 010 dp		# A = PIL 1 P
	copy sa dt		# T = faulting PC
	tra pvl			# A = PVL
	copy sd da		# A = IIC
	pof
	halt

# Panic stack
	.data
	.space 64
panic_stk:
	.word 0
