# Makefile for 04-c-math example
#
# NOTE: PCC compiler is not yet ready for use
# The 'cc' binary expects compiler passes in /lib/pcc1 and /lib/pcc2
# but they are in ../../bin/cc1 and ../../bin/cc2
#
# WORKAROUNDS:
# 1. Install PCC system-wide (requires root)
# 2. Use assembly directly (works now)
# 3. Wait for PCC configuration fixes
#

# Toolchain paths
AS = ../../bin/nd500-as
LD = ../../bin/nd500-ld
CC = ../../bin/cc
CC1 = ../../bin/cc1
CC2 = ../../bin/cc2
DUMP = ../../bin/nd500-dump
DIS = ../../bin/nd500-dis

# Source files
C_SRC = math.c
ASM_SRC = math.s
OBJ = math.o
BIN = math

.PHONY: all clean asm info install-pcc compile test demo link try-link

# Default target compiles and assembles (linking requires C library)
all: $(OBJ)
	@echo "✓ Compiled $(C_SRC) → $(ASM_SRC) → $(OBJ)"
	@echo ""
	@echo "Object file created successfully!"
	@echo "  • Inspect:     make compile"
	@echo "  • Try linking: make try-link (may fail - needs C library)"

# Compile C to assembly (step 1)
$(ASM_SRC): $(C_SRC)
	@echo "Compiling $(C_SRC) to assembly..."
	$(CC) -S $(C_SRC) -o $(ASM_SRC)
	@echo "✓ Generated $(ASM_SRC)"

# Assemble to object (step 2)
$(OBJ): $(ASM_SRC)
	@echo "Assembling $(ASM_SRC)..."
	$(AS) $(ASM_SRC) -o $(OBJ)
	@echo "✓ Assembled to $(OBJ)"

# Try to link to executable (step 3) - will fail without C library
try-link: $(OBJ)
	@echo "Attempting to link $(OBJ)..."
	@echo "⚠️  NOTE: This will fail if there are undefined C library functions"
	@echo ""
	@$(LD) -e _main $(OBJ) -o $(BIN) 2>&1 && \
		echo "✓ Linked successfully to $(BIN)" || \
		(echo ""; \
		 echo "❌ Linking failed (as expected - undefined symbols)"; \
		 echo ""; \
		 echo "   The program calls C library functions like _write()"; \
		 echo "   which are not available without a C library."; \
		 echo ""; \
		 echo "   However, the object file $(OBJ) was successfully created!"; \
		 echo "   You can:"; \
		 echo "     • Disassemble it:  make compile"; \
		 echo "     • Inspect headers: nd500-dump -h $(OBJ)"; \
		 echo "     • View symbols:    nd500-dump -s $(OBJ)"; \
		 echo "")

# Build target (for backwards compatibility)
$(BIN): $(OBJ)
	@$(MAKE) try-link

# Compile and inspect
compile: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Object File Information"
	@echo "═══════════════════════════════════════════════════════════════"
	$(DUMP) -h $(OBJ)
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Disassembly"
	@echo "═══════════════════════════════════════════════════════════════"
	$(DIS) $(OBJ)

# Test the complete workflow
test: compile
	@echo ""
	@echo "✓ Compilation workflow complete!"
	@echo ""
	@echo "Files created:"
	@echo "  $(ASM_SRC) - Generated assembly"
	@echo "  $(OBJ)     - Object file"

# Demo with full output
demo: test
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "Generated Assembly Code"
	@echo "═══════════════════════════════════════════════════════════════"
	@head -30 $(ASM_SRC)

# Show PCC configuration information
info:
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "PCC Configuration Status"
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	@echo "PCC Components:"
	@echo "  Compiler driver: $(CC)"
	@ls -lh $(CC) 2>/dev/null || echo "  ❌ Not found"
	@echo ""
	@echo "  Pass 1 (expected): /lib/pcc1"
	@ls -lh /lib/pcc1 2>/dev/null || echo "  ❌ Not found"
	@echo "  Pass 1 (actual):   $(CC1)"
	@ls -lh $(CC1) 2>/dev/null || echo "  ❌ Not found"
	@echo ""
	@echo "  Pass 2 (expected): /lib/pcc2"
	@ls -lh /lib/pcc2 2>/dev/null || echo "  ❌ Not found"
	@echo "  Pass 2 (actual):   $(CC2)"
	@ls -lh $(CC2) 2>/dev/null || echo "  ❌ Not found"
	@echo ""
	@echo "Hardcoded paths in cc:"
	@strings $(CC) | grep "/lib/pcc" || echo "  (checking...)"
	@echo ""
	@echo "SOLUTION: Run 'make install-pcc' to install system-wide"
	@echo "          Or manually write assembly in math.s"
	@echo ""

# Install PCC system-wide (requires root)
install-pcc:
	@echo "Installing PCC compiler passes to /lib/..."
	@echo "This requires sudo privileges"
	@echo ""
	sudo ln -sf $(realpath $(CC1)) /lib/pcc1
	sudo ln -sf $(realpath $(CC2)) /lib/pcc2
	@echo ""
	@echo "✅ PCC passes installed to /lib/"
	@echo ""
	@echo "Verify:"
	@ls -l /lib/pcc1 /lib/pcc2
	@echo ""
	@echo "Now you can use: $(CC) $(C_SRC)"
	@echo ""

# Assemble from assembly source (this works!)
asm: $(ASM_SRC)
	@echo "Assembling $(ASM_SRC)..."
	$(AS) $(ASM_SRC) -o $(OBJ)
	@echo "✅ Assembled to $(OBJ)"
	@echo ""
	@echo "Inspect object file:"
	$(DUMP) -h $(OBJ)
	@echo ""
	@echo "Disassemble:"
	$(DIS) $(OBJ)

# Try to compile C directly (if PCC is installed)
try-compile: $(C_SRC)
	@echo "Attempting to compile $(C_SRC)..."
	@echo ""
	@if [ -f /lib/pcc1 ] && [ -f /lib/pcc2 ]; then \
		echo "✅ PCC passes found, compiling..."; \
		$(CC) -c $(C_SRC) -o $(OBJ) && echo "✅ Success!" || echo "❌ Failed"; \
	else \
		echo "❌ PCC not installed"; \
		echo ""; \
		echo "Run: make install-pcc"; \
		echo ""; \
		exit 1; \
	fi

clean:
	rm -f $(OBJ) $(BIN) $(ASM_SRC)
	@echo "✓ Cleaned $(OBJ), $(BIN), $(ASM_SRC)"

# Help
help:
	@echo "PCC C Compiler Example Makefile"
	@echo ""
	@echo "PROBLEM: PCC expects compiler passes in /lib/ but they're in bin/"
	@echo ""
	@echo "TARGETS:"
	@echo "  all           - Show status (default)"
	@echo "  info          - Show PCC configuration"
	@echo "  install-pcc   - Install PCC to /lib/ (requires sudo)"
	@echo "  try-compile   - Try to compile C file (if PCC installed)"
	@echo "  asm           - Assemble from .s file (works now)"
	@echo "  clean         - Remove generated files"
	@echo ""
	@echo "RECOMMENDED WORKFLOW:"
	@echo "  1. Run: make install-pcc (one time, requires sudo)"
	@echo "  2. Run: make try-compile"
	@echo ""
	@echo "OR:"
	@echo "  1. Write assembly manually in math.s"
	@echo "  2. Run: make asm"
	@echo ""

