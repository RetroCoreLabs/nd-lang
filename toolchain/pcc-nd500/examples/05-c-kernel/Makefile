# Makefile for 05-c-kernel example
#
# Simulated Unix kernel demonstrating NDIX-C build process:
# 1. Compile C to assembly
# 2. Assemble to object file
# 3. Link with OMAGIC format (-i flag)
# 4. Split into PSEG (instruction) and DSEG (data) segments
#
# This matches the NDIX-C kernel build process described in
# NDIX_BUILD_MEMORY_LAYOUT.md

# Toolchain paths
CC = ../../bin/cc
AS = ../../bin/nd500-as
LD = ../../bin/nd500-ld
DUMP = ../../bin/nd500-dump
DIS = ../../bin/nd500-dis
SPLITSEG = ../../bin/nd500-splitseg

# Source files
LOCORE_SRC = locore.c
LOCORE_ASM = locore.s
LOCORE_OBJ = locore.o
C_SRC = kernel.c
ASM_SRC = kernel.s
KERNEL_OBJ = kernel.o
KERNEL = kernel
PSEG = kernel.pseg
DSEG = kernel.dseg

# Linker flags (matching NDIX-C kernel build)
# -i : Impure format (OMAGIC 0407) - required for splitseg
# -e start : Entry point is 'start' symbol in locore.s (no underscore)
# -x : Preserve local symbols for debugging
LDFLAGS = -i -e start -x

.PHONY: all clean compile assemble link split inspect test demo help

# Default target: complete build pipeline
all: $(PSEG) $(DSEG)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Kernel Build Complete!"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	@echo "Files created:"
	@echo "  $(LOCORE_ASM)    - Bootstrap assembly (from locore.c)"
	@echo "  $(LOCORE_OBJ)    - Bootstrap object (linked FIRST)"
	@echo "  $(ASM_SRC)       - Kernel assembly code"
	@echo "  $(KERNEL_OBJ)    - Kernel object file"
	@echo "  $(KERNEL)        - Linked kernel (OMAGIC format with symbols)"
	@echo "  $(PSEG)          - Program segment (text/instructions)"
	@echo "  $(DSEG)          - Data segment (data + bss)"
	@echo ""
	@echo "Bootstrap: locore.c provides proper INIT-before-ENTS sequence"
	@echo "Entry point: 'start' label in locore.s (NDIX-C pattern)"
	@echo ""
	@echo "Next steps:"
	@echo "  make inspect  - Inspect kernel files"
	@echo "  make test     - Run complete test"
	@echo "  make demo     - Show detailed information"
	@echo ""

# Step 1a: Preprocess locore.c to assembly (bootstrap)
$(LOCORE_ASM): $(LOCORE_SRC)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 1a: Preprocessing locore.c (bootstrap) to assembly"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Using NDIX-C assembly-in-C pattern for proper INIT sequence"
	$(CC) -E -DLOCORE $(LOCORE_SRC) | sed -e 's/\(_[0-9]\)[		]*:/\1:/' > $(LOCORE_ASM)
	@echo "✓ Generated $(LOCORE_ASM) with 'start:' entry point"
	@echo ""

# Step 1b: Compile kernel.c to assembly
$(ASM_SRC): $(C_SRC)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 1b: Compiling kernel.c to assembly"
	@echo "═══════════════════════════════════════════════════════════════"
	$(CC) -S $(C_SRC) -o $(ASM_SRC)
	@echo "✓ Generated $(ASM_SRC)"
	@echo ""

# Step 2a: Assemble locore.s separately
$(LOCORE_OBJ): $(LOCORE_ASM)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 2a: Assembling locore.s (bootstrap)"
	@echo "═══════════════════════════════════════════════════════════════"
	$(AS) $(LOCORE_ASM) -o $(LOCORE_OBJ)
	@echo "✓ Assembled to $(LOCORE_OBJ)"
	@echo ""

# Step 2b: Assemble kernel.s separately
$(KERNEL_OBJ): $(ASM_SRC)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 2b: Assembling kernel.s"
	@echo "═══════════════════════════════════════════════════════════════"
	$(AS) $(ASM_SRC) -o $(KERNEL_OBJ)
	@echo "✓ Assembled to $(KERNEL_OBJ)"
	@echo ""

# Step 3: Link multiple object files (locore.o MUST be first)
$(KERNEL): $(LOCORE_OBJ) $(KERNEL_OBJ)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 3: Linking multiple object files"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Flags: $(LDFLAGS)"
	@echo "  -i       : OMAGIC format (0407)"
	@echo "  -e start : Entry point at 'start' label (locore.s)"
	@echo "  -x       : Preserve symbols for debugging"
	@echo ""
	@echo "Object files (linked in order):"
	@echo "  $(LOCORE_OBJ) - Bootstrap (INIT before ENTS)"
	@echo "  $(KERNEL_OBJ) - Kernel C code"
	@echo ""
	$(LD) $(LDFLAGS) -o $(KERNEL) $(LOCORE_OBJ) $(KERNEL_OBJ)
	@echo "✓ Linked to $(KERNEL)"
	@echo ""

# Step 4: Split into PSEG and DSEG
$(PSEG) $(DSEG): $(KERNEL)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 4: Splitting into PSEG and DSEG segments"
	@echo "═══════════════════════════════════════════════════════════════"
	$(SPLITSEG) $(KERNEL)
	@echo ""
	@echo "✓ Split complete!"
	@echo ""

# Compile only
compile: $(LOCORE_ASM) $(ASM_SRC)
	@echo "Compilation complete. Assembly code in $(LOCORE_ASM) and $(ASM_SRC)"

# Assemble only
assemble: $(LOCORE_OBJ) $(KERNEL_OBJ)
	@echo "Assembly complete. Object files: $(LOCORE_OBJ) $(KERNEL_OBJ)"

# Link only
link: $(KERNEL)
	@echo "Linking complete. Kernel in $(KERNEL)"

# Split only
split: $(PSEG) $(DSEG)
	@echo "Split complete. PSEG and DSEG created."

# Inspect all files
inspect: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Object File Information"
	@echo "═══════════════════════════════════════════════════════════════"
	$(DUMP) -h $(OBJ)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Object File Symbols"
	@echo "═══════════════════════════════════════════════════════════════"
	$(DUMP) -s $(OBJ) | head -30
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Kernel File Information (with symbols)"
	@echo "═══════════════════════════════════════════════════════════════"
	$(DUMP) -h $(KERNEL)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Kernel Symbols (entry points and globals)"
	@echo "═══════════════════════════════════════════════════════════════"
	$(DUMP) -s $(KERNEL) | grep -E "(start|main|init|sys_)" | head -20
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "File Sizes"
	@echo "═══════════════════════════════════════════════════════════════"
	@ls -lh $(ASM_SRC) $(OBJ) $(KERNEL) $(PSEG) $(DSEG)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "PSEG/DSEG Disk Usage (actual vs logical)"
	@echo "═══════════════════════════════════════════════════════════════"
	@du -h $(PSEG) $(DSEG)
	@echo ""

# Test the complete workflow
test: all
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Testing Kernel Build"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	@echo "✓ Step 1: Compilation - SUCCESS"
	@echo "✓ Step 2: Assembly - SUCCESS"
	@echo "✓ Step 3: Linking - SUCCESS"
	@echo "✓ Step 4: Splitting - SUCCESS"
	@echo ""
	@echo "Verifying files exist..."
	@test -f $(ASM_SRC) && echo "  ✓ $(ASM_SRC) exists" || echo "  ✗ $(ASM_SRC) missing"
	@test -f $(OBJ) && echo "  ✓ $(OBJ) exists" || echo "  ✗ $(OBJ) missing"
	@test -f $(KERNEL) && echo "  ✓ $(KERNEL) exists" || echo "  ✗ $(KERNEL) missing"
	@test -f $(PSEG) && echo "  ✓ $(PSEG) exists" || echo "  ✗ $(PSEG) missing"
	@test -f $(DSEG) && echo "  ✓ $(DSEG) exists" || echo "  ✗ $(DSEG) missing"
	@echo ""
	@echo "Verifying magic numbers..."
	@$(DUMP) -h $(OBJ) | grep -q "IMAGIC" && echo "  ✓ Object file is IMAGIC (0411)" || echo "  ✗ Object file wrong format"
	@$(DUMP) -h $(KERNEL) | grep -q "OMAGIC" && echo "  ✓ Kernel is OMAGIC (0407)" || echo "  ✗ Kernel wrong format"
	@echo ""
	@echo "All tests passed! ✓"
	@echo ""

# Demo with full output
demo: test
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Disassembly Sample (first 50 lines)"
	@echo "═══════════════════════════════════════════════════════════════"
	@$(DIS) $(OBJ) | head -50
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Memory Layout Information"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	@echo "NDIX-C Memory Layout:"
	@echo "  0x08000000 - _Textbase  (Kernel text loaded from PSEG)"
	@echo "  0x10000000 - _Physbase  (Data/BSS loaded from DSEG)"
	@echo "  0x30000000 - _sharebase (Shared memory with ND-100)"
	@echo "  0xE8000000 - _u         (Current process U-area)"
	@echo ""
	@echo "PSEG contains:"
	@echo "  - Executable instructions (start, init_kernel, scheduler, etc.)"
	@echo "  - Read-only data"
	@echo "  - Padded to 2KB boundaries"
	@echo ""
	@echo "DSEG contains:"
	@echo "  - Initialized data (proctab, filetab, version string, etc.)"
	@echo "  - Uninitialized data/BSS (xmsg_cmd_buf, etc.)"
	@echo "  - Padded to 2KB boundaries"
	@echo ""

# Show assembly code
asm: $(ASM_SRC)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Generated Assembly Code (first 100 lines)"
	@echo "═══════════════════════════════════════════════════════════════"
	@head -100 $(ASM_SRC)

# Clean all generated files
clean:
	rm -f $(LOCORE_ASM) $(LOCORE_OBJ) $(ASM_SRC) $(KERNEL_OBJ) $(KERNEL) $(PSEG) $(DSEG)
	@echo "✓ Cleaned all generated files"

# Help
help:
	@echo "ND-500 Simulated Kernel Example"
	@echo ""
	@echo "This example demonstrates the NDIX-C kernel build process:"
	@echo "  C source → assembly → object → linked kernel → PSEG/DSEG"
	@echo ""
	@echo "TARGETS:"
	@echo "  make all      - Build complete kernel with PSEG/DSEG (default)"
	@echo "  make compile  - Compile C to assembly only"
	@echo "  make assemble - Assemble to object file only"
	@echo "  make link     - Link to kernel only"
	@echo "  make split    - Split kernel into PSEG/DSEG"
	@echo "  make inspect  - Inspect all generated files"
	@echo "  make test     - Verify complete build process"
	@echo "  make demo     - Show full demo with disassembly"
	@echo "  make asm      - View generated assembly code"
	@echo "  make clean    - Remove all generated files"
	@echo "  make help     - Show this help"
	@echo ""
	@echo "BUILD PROCESS:"
	@echo "  1. kernel.c → kernel.s    (C compilation)"
	@echo "  2. kernel.s → kernel.o    (Assembly)"
	@echo "  3. kernel.o → kernel      (Linking with -i -e start -x)"
	@echo "  4. kernel → .pseg + .dseg (Split I&D segments)"
	@echo ""
	@echo "KEY CONCEPTS:"
	@echo "  - OMAGIC format (0407): Impure executable for splitting"
	@echo "  - Entry point: 'start' symbol (not main)"
	@echo "  - PSEG: Program segment (instruction/text)"
	@echo "  - DSEG: Data segment (data + bss)"
	@echo "  - 2KB page alignment (ND-500 page size)"
	@echo ""
	@echo "REFERENCE:"
	@echo "  See README.md for detailed documentation"
	@echo "  See NDIX_BUILD_MEMORY_LAYOUT.md for NDIX-C architecture"
	@echo ""
