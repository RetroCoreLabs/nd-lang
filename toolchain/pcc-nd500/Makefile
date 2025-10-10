# Top-level Makefile for PCC-ND500 Toolchain
# Builds all components and installs binaries to bin/

.PHONY: all compiler assembler linker tools clean install test help

# Build everything
all: compiler assembler linker tools
	@echo ""
	@echo "✓ Build complete! Binaries in bin/"
	@ls -lh bin/ | grep -E "^-" | awk '{print "  " $$9 " (" $$5 ")"}'

# Build compiler (cc, cc1, cc2, cpp)
compiler:
	@echo "Building compiler..."
	@$(MAKE) -C src/compiler
	@echo "✓ Compiler built and installed to bin/ (cc, cc1, cc2, cpp)"

# Build assembler
assembler:
	@echo "Building assembler..."
	@$(MAKE) -C src/as SANITIZE=1
	@echo "✓ Assembler built and installed to bin/as"

# Build linker  
linker:
	@echo "Building linker..."
	@$(MAKE) -C src/ld SANITIZE=1
	@echo "✓ Linker built and installed to bin/ld"

# Build tools (aoutdump, nd500-dis)
tools:
	@echo "Building tools..."
	@$(MAKE) -C tools
	@echo "✓ Tools built and installed to bin/"

# Install/update binaries (already done by component builds)
install: all
	@echo "All binaries installed in bin/"

# Run tests
test: all
	@echo "Running tool tests..."
	@$(MAKE) -C tests/tools test

# Clean everything
clean:
	@echo "Cleaning build artifacts..."
	@$(MAKE) -C src/compiler clean
	@$(MAKE) -C src/as clean
	@$(MAKE) -C src/ld clean
	@$(MAKE) -C tools clean
	@$(MAKE) -C tests/tools clean
	@echo "✓ Clean complete"

# Clean and rebuild
rebuild: clean all

# Help
help:
	@echo "PCC-ND500 Toolchain Build System"
	@echo ""
	@echo "Targets:"
	@echo "  make all        - Build everything (default)"
	@echo "  make compiler   - Build only compiler (cc, cc1, cc2, cpp)"
	@echo "  make assembler  - Build only assembler (as)"
	@echo "  make linker     - Build only linker (ld)"
	@echo "  make tools      - Build only tools (aoutdump, nd500-dis)"
	@echo "  make install    - Install all binaries to bin/"
	@echo "  make test       - Build all and run tests"
	@echo "  make clean      - Remove all build artifacts"
	@echo "  make rebuild    - Clean and rebuild everything"
	@echo "  make help       - Show this help"
	@echo ""
	@echo "Output:"
	@echo "  All binaries are installed to: bin/"
	@echo ""
	@echo "Components:"
	@echo "  - Compiler:     src/compiler/ → bin/cc, bin/cc1, bin/cc2, bin/cpp"
	@echo "  - Assembler:    src/as/       → bin/as"
	@echo "  - Linker:       src/ld/       → bin/ld"
	@echo "  - aoutdump:     tools/        → bin/aoutdump"
	@echo "  - nd500-dis:    tools/        → bin/nd500-dis"

