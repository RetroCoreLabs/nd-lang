# crt0_splitid.s - Bare-metal bootstrap for split I/D (0411) testing
#
# Runs at PIL 0 (ring 3). Sets up MMS-2 page tables so PIL 1
# (ring 2) has separate I-space and D-space, then runs the
# program at PIL 1.
#
# Emulator loads 0411:  text at phys 0, data at phys 0200000 (64K)
#
# PT 0 (I-space): VPN 0..63 -> PPN 0..63 (fetch+read, ring 2)
# PT 1 (D-space): VPN 0..63 -> PPN 64..127 (read+write, ring 2)
#
# PIL 1: PT=0, APT=1, ring 2, PTM=1, SEXI=1
# PIL 14: panic handler (dumps IIC, PVL, PGS, faulting PC)

	.text
	.globl start
	.globl _start2

start:
	# === Phase 0: Clear internal registers ===
	# Clear internal registers: PES, PGS (via pcr), PEA, IIC
	tra pes			# read+clear PES
	tra pcr			# read+clear PGS (function code 03)
	tra pea			# read+clear PEA
	tra iic			# read+clear IIC

	# === Phase 1: Enable SEXI (MMS-2 extended, 16 page tables) ===
	sex

	# === Phase 2: Clear page tables 0 and 1 ===
	lda [.word 0174000]
	copy sa dx			# X = shadow RAM base (PT 0)
	saa 0
	copy sa dd			# D = counter
pt_clr:
	stz ,x 0
	rinc dx
	rinc dd
	lda [.word 0400]		# 256 words (2 PTs * 128 words)
	skp dd ueq sa			# skip if D == 256
	jmp pt_clr

	# === Phase 3: Set up PT 0 (I-space: text) ===
	# PTE hi: FPM(13)+RPM(14), ring 2 = 061000
	# PTE lo: PPN = VPN (identity map, text at phys 0)
	lda [.word 0174000]
	copy sa dx			# X = PT 0 base
	saa 0
	copy sa dd			# D = VPN counter
pt0_loop:
	lda [.word 061000]		# PTE hi: fetch+read, ring 2
	sta ,x 0
	copy sd da			# A = VPN = PPN
	sta ,x 1
	rinc dx
	rinc dx				# next PTE (2 words each)
	rinc dd				# next VPN
	saa 077
	skp dd gre sa			# skip if D > 63
	jmp pt0_loop
	jmp pt1_start			# flush literal pool

	# === Phase 4: Set up PT 1 (D-space: data at phys 64K) ===
pt1_start:
	# PTE hi: WPM(15)+RPM(14), ring 2 = 0141000
	# PTE lo: PPN = VPN + 64
	lda [.word 0174200]
	copy sa dx			# X = PT 1 base
	saa 0
	copy sa dd			# D = VPN counter
pt1_loop:
	lda [.word 0141000]		# PTE hi: read+write, ring 2
	sta ,x 0
	copy sd da			# A = VPN
	aaa 0100			# A = VPN + 64 = PPN
	sta ,x 1
	rinc dx
	rinc dx
	rinc dd
	saa 077
	skp dd gre sa
	jmp pt1_loop

	# === Phase 5: Set up PIL 14 (panic/trap handler) ===
	lda [.word panic14]
	irw 0160 dp			# PIL 14 P = panic handler
	lda [.word panic_stk]
	irw 0160 db			# PIL 14 B = panic stack

	# === Phase 6: Set up PIL 1 (user program) ===
	# First set PIL 1 PCR to ring 3 (for SEX privilege)
	saa 017				# level=1, MMS2, ring 3
	trr pcr

	# Trampoline: PIL 1 runs SEX then WAITs
	lda [.word sex_tramp]
	irw 010 dp			# PIL 1 P = trampoline

	# === Phase 7: Enable PIE for levels 0, 1, 14 ===
	# PIE bits: bit 0=PIL 0, bit 1=PIL 1, bit 14=PIL 14
	# 040003 = 0100 0000 0000 0011
	lda [.word 040003]
	mst pie				# PIE |= levels 0,1,14

	# === Phase 8: Enable IIE (internal interrupt sources) ===
	# Enable: MPV(1), PageFault(2), IllegalInst(3), ZError(4)
	# IIE bits 1-4 = 036 (octal) ... actually IIE = 003776
	# from kernel: IIE = 003776 (all internal interrupts except MON)
	lda [.word 003776]
	trr iie				# IIE = A

	# === Phase 9: Activate PIL 1 for SEX, WAIT for return ===
	saa 03				# PID bits 0+1
	mst pid
	ion				# enable interrupts
	wait				# PIL 0 drops -> PIL 1 SEX+WAIT -> PIL 0 resumes
	iof				# disable interrupts

	# === Phase 10: Set real PCR for PIL 1 ===
	# PT=0(I), APT=1(D), level=1, ring 2, MMS2
	# (0<<11)|(1<<7)|(1<<3)|4|2 = 0216
	lda [.word 0216]
	trr pcr

	# === Phase 11: Set PTM in PIL 1 STS ===
	irr 010				# A = PIL 1 STS
	copy sa dt			# T = old STS
	saa 01				# A = 1 (PTM bit)
	rora st da			# A = STS | 1
	irw 010				# PIL 1 STS = A

	# === Phase 12: Enable paging ===
	pon

	# === Phase 13: Set PIL 1 registers for program ===
	lda [.word 01777]
	irw 010 db			# PIL 1 B = top of D-space click 0

	lda [.word _start2]
	irw 010 dp			# PIL 1 P = program entry

	# === Phase 14: Start program at PIL 1 ===
	saa 02				# PID bit 1 = PIL 1
	mst pid
	ion
	wait				# PIL 0 drops, PIL 1 runs program

	# Program exited. Turn off paging and halt.
	pof				# disable paging
	halt

# === SEX trampoline for PIL 1 ===
sex_tramp:
	sex				# set SEXI in PIL 1 STS
	wait				# drop back to PIL 0

# === Panic handler for PIL 14 ===
# On entry: internal interrupt triggered PIL 14.
# Reads diagnostics into registers for DAP inspection, then halts.
#   A = IIC (interrupt cause)
#   D = PGS (page status)
#   T = faulting PC (PIL 1)
#   X = PVL (previous level info)
panic14:
	tra iic				# A = IIC code (clears IID)
	copy sa dd			# D = IIC (save)
	tra pcr				# A = PGS (page status, function 03)
	copy sa dx			# X = PGS (save)
	irr 010 dp			# A = PIL 1 P (faulting PC)
	copy sa dt			# T = faulting PC
	tra pvl				# A = PVL
	copy sd da			# A = IIC (for easy inspection)
	# Registers now: A=IIC, D=IIC, T=PC, X=PGS
	# DAP can read these. Turn off paging and halt.
	pof
	halt

# Panic stack (small, just for the handler)
	.data
	.space 64
panic_stk:
	.word 0
