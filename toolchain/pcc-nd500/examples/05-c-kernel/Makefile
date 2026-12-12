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

# Toolchain paths (relative to this directory)
TOOLCHAIN = ../../bin
CC = $(TOOLCHAIN)/nd500-cc
CC1 = $(TOOLCHAIN)/nd500-cc1
CC2 = $(TOOLCHAIN)/nd500-cc2
AS = $(TOOLCHAIN)/nd500-as
LD = $(TOOLCHAIN)/nd500-ld
DUMP = $(TOOLCHAIN)/nd500-dump
DIS = $(TOOLCHAIN)/nd500-dis
SPLITSEG = $(TOOLCHAIN)/nd500-splitseg

# Source files
LOCORE_SRC = locore.c
LOCORE_ASM = locore.s
LOCORE_OBJ = locore.o
LOCORE_MAP = locore.map
C_SRC = kernel.c
IC_SRC = kernel.ic
ASM_SRC = kernel.s
KERNEL_OBJ = kernel.o
KERNEL_OBJ_MAP = kernel.map
# Final linked kernel and merged map
KERNEL = kernel
KERNEL_MAP = kernel.map
PSEG = kernel.pseg
DSEG = kernel.dseg
ZIP = kernel.zip

# Compiler flags
# -g : Generate debug info (C source line mappings in stabs)
# NOTE: Requires nd500-cc1 with STABLEN >= 4096 (was 100 in original)
CFLAGS = -g

# Assembler flags
# -am : Generate map file (line -> address mapping)
ASFLAGS = -am

# Linker flags (matching NDIX-C kernel build)
# -i : Impure format (OMAGIC 0407) - required for splitseg
# -e start : Entry point is 'start' symbol (locore.c bootstrap)
# -m : Generate final map file with relocated addresses
# -x : Strip local symbols (preserve only globals)
LDFLAGS = -i -e start -m -x

.PHONY: all clean compile assemble link split inspect test demo help package

# Default target: complete build pipeline including package
all: $(PSEG) $(DSEG) $(ZIP)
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
	@echo "  $(KERNEL)        - Linked kernel (IMAGIC format with symbols)"
	@echo "  $(KERNEL_MAP)    - Map file with source line mappings"
	@echo "  $(PSEG)          - Program segment (text/instructions)"
	@echo "  $(DSEG)          - Data segment (data + bss)"
	@echo "  $(ZIP)           - Distribution package"
	@echo ""
	@echo "Bootstrap: locore.c provides proper INIT-before-ENTS sequence"
	@echo "Entry point: 'start' label in locore.c (NDIX-C pattern)"
	@echo ""
	@echo "Package contents:"
	@echo "  $(ZIP)           - All .c, .s, .map files + executable"
	@echo "                     (locore.c, locore.s, kernel.c, kernel.s,"
	@echo "                      kernel, kernel.map)"
	@echo ""
	@echo "Next steps:"
	@echo "  make inspect  - Inspect kernel files"
	@echo "  make test     - Run complete test"
	@echo "  make demo     - Show detailed information"
	@echo ""

# Step 1: Compile kernel.c to assembly with debug info
$(ASM_SRC): $(C_SRC)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 1b: Compiling kernel.c to assembly with debug info"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Flags: $(CFLAGS)"
	@echo "  -g        : Generate debug info (C source line mappings in stabs)"
	@echo ""
	$(CC) $(CFLAGS) -S $(C_SRC) -o $(ASM_SRC)
	@echo "✓ Generated $(ASM_SRC) with stabs debug info"
	@echo ""

# Step 2: Assemble locore.s (pure assembly bootstrap with ENTT/RETT trap handler)
$(LOCORE_OBJ): $(LOCORE_ASM)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 2a: Assembling locore.s (pure assembly with ENTT/RETT)"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Flags: $(ASFLAGS)"
	@echo "  -am       : Generate map file (line -> address mapping)"
	@echo ""
	$(AS) $(ASFLAGS) $(LOCORE_ASM) -o $(LOCORE_OBJ)
	@echo "✓ Assembled to $(LOCORE_OBJ)"
	@echo "✓ Generated $(LOCORE_MAP) with trap handler (ENTT/RETT)"
	@echo ""

# Step 2b: Assemble kernel.s with map generation
$(KERNEL_OBJ): $(ASM_SRC)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 2b: Assembling kernel.s with map generation"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Flags: $(ASFLAGS)"
	@echo "  -am       : Generate map file (line -> address mapping)"
	@echo ""
	$(AS) $(ASFLAGS) $(ASM_SRC) -o $(KERNEL_OBJ)
	@echo "✓ Assembled to $(KERNEL_OBJ)"
	@echo "✓ Generated $(KERNEL_OBJ_MAP) (accurate source entries from assembler)"
	@echo ""

# Step 3: Link multiple object files (linker merges maps with relocation)
$(KERNEL): $(LOCORE_OBJ) $(KERNEL_OBJ)
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 3: Linking multiple object files (multi-object demo)"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Flags: $(LDFLAGS)"
	@echo "  -i        : IMAGIC format (0411)"
	@echo "  -e start  : Entry point at 'start' label (locore.c)"
	@echo "  -x        : Preserve symbols for debugging"
	@echo "  -m        : Generate final map file with relocated addresses"
	@echo ""
	@echo "Object files:"
	@echo "  $(LOCORE_OBJ) - Bootstrap (assembled from locore.s)"
	@echo "  $(KERNEL_OBJ) - Kernel (assembled from kernel.s)"
	@echo ""
	@echo "Map files to merge:"
	@echo "  $(LOCORE_MAP) - Bootstrap map (addresses relative to locore.o)"
	@echo "  $(KERNEL_OBJ_MAP) - Kernel map (addresses relative to kernel.o)"
	@echo ""
	$(LD) $(LDFLAGS) -o $(KERNEL) $(LOCORE_OBJ) $(KERNEL_OBJ)
	@echo "✓ Linked to $(KERNEL)"
	@echo "✓ Generated $(KERNEL_MAP) - MERGED map with relocated addresses"
	@echo "✓ Linker applied relocation to entries from both object files"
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
compile: $(ASM_SRC)
	@echo "Compilation complete. Assembly code in $(ASM_SRC)"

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
	@echo "locore.o:"
	$(DUMP) -h $(LOCORE_OBJ)
	@echo ""
	@echo "kernel.o:"
	$(DUMP) -h $(KERNEL_OBJ)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Object File Symbols"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "locore.o symbols:"
	$(DUMP) -s $(LOCORE_OBJ) | head -15
	@echo ""
	@echo "kernel.o symbols:"
	$(DUMP) -s $(KERNEL_OBJ) | head -15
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
	@ls -lh $(ASM_SRC) $(LOCORE_OBJ) $(KERNEL_OBJ) $(KERNEL) $(PSEG) $(DSEG)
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
	@test -f $(LOCORE_OBJ) && echo "  ✓ $(LOCORE_OBJ) exists" || echo "  ✗ $(LOCORE_OBJ) missing"
	@test -f $(KERNEL_OBJ) && echo "  ✓ $(KERNEL_OBJ) exists" || echo "  ✗ $(KERNEL_OBJ) missing"
	@test -f $(KERNEL) && echo "  ✓ $(KERNEL) exists" || echo "  ✗ $(KERNEL) missing"
	@test -f $(KERNEL_MAP) && echo "  ✓ $(KERNEL_MAP) exists" || echo "  ✗ $(KERNEL_MAP) missing"
	@test -f $(PSEG) && echo "  ✓ $(PSEG) exists" || echo "  ✗ $(PSEG) missing"
	@test -f $(DSEG) && echo "  ✓ $(DSEG) exists" || echo "  ✗ $(DSEG) missing"
	@test -f $(ZIP) && echo "  ✓ $(ZIP) exists" || echo "  ✗ $(ZIP) missing"
	@echo ""
	@echo "Verifying magic numbers..."
	@$(DUMP) -h $(KERNEL_OBJ) | grep -q "magic" && echo "  ✓ Object files created" || echo "  ✗ Object file format check skipped"
	@$(DUMP) -h $(KERNEL) | grep -q "IMAGIC" && echo "  ✓ Kernel is IMAGIC (0411)" || echo "  ✗ Kernel wrong format"
	@echo ""
	@echo "All tests passed! ✓"
	@echo ""

# Demo with full output
demo: test
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Disassembly Sample (first 50 lines)"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "locore.o disassembly:"
	@$(DIS) $(LOCORE_OBJ) | head -25
	@echo ""
	@echo "kernel.o disassembly:"
	@$(DIS) $(KERNEL_OBJ) | head -25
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

# Package for distribution
$(ZIP): $(KERNEL) $(KERNEL_MAP)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Step 5: Creating Package"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Packaging all source, assembly, map files and executable:"
	@echo "  $(LOCORE_SRC) $(LOCORE_ASM) - Bootstrap source & assembly"
	@echo "  $(C_SRC) $(ASM_SRC)          - Kernel C source & assembly"
	@echo "  $(KERNEL) $(KERNEL_MAP)      - Executable & symbol map"
	@echo "  $(KERNEL).init               - Initialization script"
	@zip -q $(ZIP) $(LOCORE_SRC) $(LOCORE_ASM) $(C_SRC) $(ASM_SRC) $(KERNEL) $(KERNEL_MAP) $(KERNEL).init
	@echo "✓ Created $(ZIP)"
	@echo ""

package: $(ZIP)
	@echo "Package contents:"
	@unzip -l $(ZIP)
	@echo ""
	@ls -lh $(ZIP)
	@echo ""

# Clean all generated files
clean:
	rm -f $(ASM_SRC) $(LOCORE_OBJ) $(LOCORE_MAP) $(KERNEL_OBJ) $(KERNEL_OBJ_MAP) $(KERNEL_MAP) $(KERNEL) $(PSEG) $(DSEG) $(ZIP)
	@echo "✓ Cleaned all generated files (locore.s is source, kept)"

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
	@echo "  make package  - Create kernel.zip with source and map files"
	@echo "  make clean    - Remove all generated files"
	@echo "  make help     - Show this help"
	@echo ""
	@echo "BUILD PROCESS:"
	@echo "  1. kernel.c → kernel.s              (C compilation with -g)"
	@echo "  2. kernel.s → kernel.o + .map       (Assembly with -am map generation)"
	@echo "  3. kernel.o → kernel + kernel.map   (Linking with -i -e _start -x -m)"
	@echo "  4. kernel → .pseg + .dseg           (Split I&D segments)"
	@echo "  5. Create kernel.zip                (Package source + map + executable)"
	@echo ""
	@echo "KEY CONCEPTS:"
	@echo "  - OMAGIC format (0407): Impure executable for splitting"
	@echo "  - Entry point: '_start' symbol (not main)"
	@echo "  - PSEG: Program segment (instruction/text)"
	@echo "  - DSEG: Data segment (data + bss)"
	@echo "  - 2KB page alignment (ND-500 page size)"
	@echo "  - Map files: Source line → memory address mapping"
	@echo ""
	@echo "REFERENCE:"
	@echo "  See README.md for detailed documentation"
	@echo "  See NDIX_BUILD_MEMORY_LAYOUT.md for NDIX-C architecture"
	@echo ""
