# Top-level Makefile for PCC-ND500 Toolchain
# Builds all components and installs binaries to bin/

# Installation configuration
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
TOOLPREFIX ?= nd500-

# Export for sub-makes
export PREFIX BINDIR TOOLPREFIX

.PHONY: all libaout compiler assembler linker tools nd500-dump nd500-dis nd500-opcodes nd500-splitseg clean install install-system uninstall-system test help

# Build everything
all: libaout compiler assembler linker tools
	@echo ""
	@echo "✓ Build complete! Binaries in bin/"
	@ls -lh bin/ | grep -E "^-" | awk '{print "  " $$9 " (" $$5 ")"}'

# Build shared a.out library (needed by tools)
libaout:
	@echo "Building libaout..."
	@$(MAKE) -C src/lib/aout
	@echo "✓ libaout.a built in src/lib/aout/"

# Build compiler (nd500-cc, nd500-cc1, nd500-cc2, nd500-cpp)
compiler:
	@echo "Building compiler..."
	@$(MAKE) -C src/compiler
	@echo "✓ Compiler built and installed to bin/ (nd500-cc, nd500-cc1, nd500-cc2, nd500-cpp)"

# Build assembler
assembler:
	@echo "Building assembler..."
	@$(MAKE) -C src/nd500-as SANITIZE=1
	@echo "✓ Assembler built and installed to bin/nd500-as"

# Build linker  
linker:
	@echo "Building linker..."
	@$(MAKE) -C src/nd500-ld SANITIZE=1
	@echo "✓ Linker built and installed to bin/nd500-ld"

# Build tools (nd500-dump, nd500-opcodes, nd500-dis, nd500-splitseg, nd500-gentest)
# Note: nd500-dis depends on nd500-opcodes (generates nd500_instructions.h)
# Note: nd500-dump and nd500-dis depend on libaout
tools: libaout nd500-dump nd500-opcodes nd500-dis nd500-splitseg nd500-gentest

nd500-dump: libaout
	@echo "Building nd500-dump..."
	@$(MAKE) -C src/nd500-dump
	@echo "✓ nd500-dump built and installed to bin/"

nd500-opcodes:
	@echo "Building nd500-opcodes..."
	@$(MAKE) -C src/nd500-opcodes
	@echo "✓ nd500-opcodes built and installed to bin/"

nd500-dis: libaout nd500-opcodes
	@echo "Building nd500-dis..."
	@$(MAKE) -C src/nd500-dis
	@echo "✓ nd500-dis built and installed to bin/"

nd500-splitseg:
	@echo "Building nd500-splitseg..."
	@$(MAKE) -C src/nd500-splitseg
	@echo "✓ nd500-splitseg built and installed to bin/"

nd500-gentest:
	@echo "Building nd500-gentest..."
	@$(MAKE) -C src/nd500-gentest
	@echo "✓ nd500-gentest built and installed to bin/"

# Install/update binaries (already done by component builds)
install: all
	@echo "All binaries installed in bin/"

# Install to system
install-system: all
	@echo "Installing to $(BINDIR)..."
	@mkdir -p $(BINDIR)
	@install -m 755 bin/$(TOOLPREFIX)cc $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)cc1 $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)cc2 $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)cpp $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)as $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)ld $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)dump $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)dis $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)opcodes $(BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)splitseg $(BINDIR)/
	@echo "✓ Installed to $(BINDIR)/"
	@echo "  $(TOOLPREFIX){cc,cc1,cc2,cpp,as,ld,dump,dis,opcodes,splitseg}"

# Uninstall from system
uninstall-system:
	@echo "Removing from $(BINDIR)..."
	@rm -f $(BINDIR)/$(TOOLPREFIX)cc
	@rm -f $(BINDIR)/$(TOOLPREFIX)cc1
	@rm -f $(BINDIR)/$(TOOLPREFIX)cc2
	@rm -f $(BINDIR)/$(TOOLPREFIX)cpp
	@rm -f $(BINDIR)/$(TOOLPREFIX)as
	@rm -f $(BINDIR)/$(TOOLPREFIX)ld
	@rm -f $(BINDIR)/$(TOOLPREFIX)dump
	@rm -f $(BINDIR)/$(TOOLPREFIX)dis
	@rm -f $(BINDIR)/$(TOOLPREFIX)opcodes
	@rm -f $(BINDIR)/$(TOOLPREFIX)splitseg
	@echo "✓ Uninstalled"

# Run tests
test: all
	@echo "Running tool tests..."
	@$(MAKE) -C tests/tools test

# Clean everything
clean:
	@echo "Cleaning build artifacts..."
	@$(MAKE) -C src/lib/aout clean
	@$(MAKE) -C src/compiler clean
	@$(MAKE) -C src/nd500-as clean
	@$(MAKE) -C src/nd500-ld clean
	@$(MAKE) -C src/nd500-dump clean
	@$(MAKE) -C src/nd500-dis clean
	@$(MAKE) -C src/nd500-opcodes clean
	@$(MAKE) -C src/nd500-splitseg clean
	@$(MAKE) -C src/nd500-gentest clean
	@$(MAKE) -C tests/tools clean
	@echo "✓ Clean complete"

# Clean and rebuild
rebuild: clean all

# Help
help:
	@echo "PCC-ND500 Toolchain Build System"
	@echo ""
	@echo "Targets:"
	@echo "  make all            - Build everything (default)"
	@echo "  make compiler       - Build only compiler (cc, cc1, cc2, cpp)"
	@echo "  make assembler      - Build only assembler (nd500-as)"
	@echo "  make linker         - Build only linker (nd500-ld)"
	@echo "  make tools          - Build only tools (nd500-dump, nd500-dis, nd500-opcodes, nd500-splitseg)"
	@echo "  make install        - Install all binaries to bin/"
	@echo "  make install-system - Install tools to /usr/local/bin (requires sudo)"
	@echo "  make uninstall-system - Remove tools from /usr/local/bin (requires sudo)"
	@echo "  make test           - Build all and run tests"
	@echo "  make clean          - Remove all build artifacts"
	@echo "  make rebuild        - Clean and rebuild everything"
	@echo "  make help           - Show this help"
	@echo ""
	@echo "Output:"
	@echo "  All binaries are installed to: bin/"
	@echo ""
	@echo "Components:"
	@echo "  - Compiler:      src/compiler/      → bin/cc, bin/cc1, bin/cc2, bin/cpp"
	@echo "  - Assembler:     src/nd500-as/      → bin/nd500-as"
	@echo "  - Linker:        src/nd500-ld/      → bin/nd500-ld"
	@echo "  - nd500-dump:    src/nd500-dump/    → bin/nd500-dump"
	@echo "  - nd500-dis:     src/nd500-dis/     → bin/nd500-dis"
	@echo "  - nd500-opcodes:  src/nd500-opcodes/  → bin/nd500-opcodes (instruction metadata)"
	@echo "  - nd500-splitseg: src/nd500-splitseg/ → bin/nd500-splitseg (PSEG/DSEG splitter)"
	@echo "  - Python tools:   tools/              → Helper scripts"

