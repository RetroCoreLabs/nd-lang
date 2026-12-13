# Top-level Makefile for PCC-ND500 Toolchain
# Builds all components and installs binaries to bin/

# Installation configuration
PREFIX ?= /usr/local
TOOLPREFIX ?= nd500-

# BINDIR: For local builds, use ./bin; for 'make install', use $(PREFIX)/bin
# Don't export BINDIR - let sub-makefiles set their own paths
BINDIR ?= $(shell pwd)/bin
INSTALL_BINDIR ?= $(PREFIX)/bin

# bin/ is not kept in git (it holds only build output); the sub-makes copy into it.
$(shell mkdir -p $(BINDIR))

# Export for sub-makes
export PREFIX TOOLPREFIX

.PHONY: all libaout libdom libnrf libdesc compiler assembler linker tools nd500-dump nd500-dis nd500-opcodes nd500-splitseg nd500-symorder nd500-mkfs nd500-mkproto clean install uninstall test help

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

# Build shared DOM library (needed by nd500-dis)
libdom:
	@echo "Building libdom..."
	@$(MAKE) -C src/lib/dom
	@echo "✓ libdom.a built in src/lib/dom/"

# Build shared NRF library (relocatable object format - not yet wired into a tool, see TODO.md)
libnrf:
	@echo "Building libnrf..."
	@$(MAKE) -C src/lib/nrf
	@echo "✓ libnrf.a built in src/lib/nrf/"

# Build shared DESC library (old-format domain index - not yet wired into a tool, see TODO.md)
libdesc:
	@echo "Building libdesc..."
	@$(MAKE) -C src/lib/desc
	@echo "✓ libdesc.a built in src/lib/desc/"

# Build compiler (nd500-cc, nd500-cc1, nd500-cc2, nd500-cpp)
compiler:
	@echo "Building compiler..."
	@$(MAKE) -C src/compiler
	@echo "✓ Compiler built and installed to bin/ (nd500-cc, nd500-cc1, nd500-cc2, nd500-cpp)"

# Build assembler
assembler:
	@echo "Building assembler..."
	@$(MAKE) -C src/nd500-as
	@echo "✓ Assembler built and installed to bin/nd500-as"

# Build linker
linker:
	@echo "Building linker..."
	@$(MAKE) -C src/nd500-ld
	@echo "✓ Linker built and installed to bin/nd500-ld"

# Build tools (nd500-dump, nd500-opcodes, nd500-dis, nd500-splitseg, nd500-symorder, nd500-gentest)
# Note: nd500-dis depends on nd500-opcodes (generates nd500_instructions.h)
# Note: nd500-dump depends on libaout
# Note: nd500-dis depends on libaout and libdom
tools: libaout libdom libnrf libdesc nd500-dump nd500-opcodes nd500-dis nd500-splitseg nd500-symorder nd500-gentest nd500-mkfs nd500-mkproto

nd500-dump: libaout libnrf libdesc
	@echo "Building nd500-dump..."
	@$(MAKE) -C src/nd500-dump
	@echo "✓ nd500-dump built and installed to bin/"

nd500-opcodes:
	@echo "Building nd500-opcodes..."
	@$(MAKE) -C src/nd500-opcodes
	@echo "✓ nd500-opcodes built and installed to bin/"

nd500-dis: libaout libdom libnrf nd500-opcodes
	@echo "Building nd500-dis..."
	@$(MAKE) -C src/nd500-dis
	@echo "✓ nd500-dis built and installed to bin/"

nd500-splitseg:
	@echo "Building nd500-splitseg..."
	@$(MAKE) -C src/nd500-splitseg
	@echo "✓ nd500-splitseg built and installed to bin/"

nd500-symorder:
	@echo "Building nd500-symorder..."
	@$(MAKE) -C src/nd500-symorder
	@echo "✓ nd500-symorder built and installed to bin/"

nd500-gentest:
	@echo "Building nd500-gentest..."
	@$(MAKE) -C src/nd500-gentest
	@echo "✓ nd500-gentest built and installed to bin/"

nd500-mkfs:
	@echo "Building nd500-mkfs..."
	@$(MAKE) -C src/nd500-mkfs
	@echo "✓ nd500-mkfs built and installed to bin/"

nd500-mkproto:
	@echo "Building nd500-mkproto..."
	@$(MAKE) -C src/nd500-mkproto
	@echo "✓ nd500-mkproto built and installed to bin/"

# Install to system (requires sudo for /usr/local)
install: all
	@echo "Installing to $(INSTALL_BINDIR)..."
	@mkdir -p $(INSTALL_BINDIR)
	@install -m 755 bin/$(TOOLPREFIX)cc $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)cc1 $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)cc2 $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)cpp $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)as $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)ld $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)dump $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)dis $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)opcodes $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)splitseg $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)symorder $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)mkfs $(INSTALL_BINDIR)/
	@install -m 755 bin/$(TOOLPREFIX)mkproto $(INSTALL_BINDIR)/
	@echo "✓ Installed to $(INSTALL_BINDIR)/"
	@echo "  $(TOOLPREFIX){cc,cc1,cc2,cpp,as,ld,dump,dis,opcodes,splitseg,symorder,mkfs,mkproto}"

# Uninstall from system
uninstall:
	@echo "Removing from $(INSTALL_BINDIR)..."
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)cc
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)cc1
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)cc2
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)cpp
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)as
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)ld
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)dump
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)dis
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)opcodes
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)splitseg
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)symorder
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)mkfs
	@rm -f $(INSTALL_BINDIR)/$(TOOLPREFIX)mkproto
	@echo "✓ Uninstalled"

# Run tests
test: all
	@echo "Running tool tests..."
	@$(MAKE) -C tests/tools test

# Clean everything
clean:
	@echo "Cleaning build artifacts..."
	@$(MAKE) -C src/lib/aout clean
	@$(MAKE) -C src/lib/dom clean
	@$(MAKE) -C src/lib/nrf clean
	@$(MAKE) -C src/lib/desc clean
	@$(MAKE) -C src/compiler clean
	@$(MAKE) -C src/nd500-as clean
	@$(MAKE) -C src/nd500-ld clean
	@$(MAKE) -C src/nd500-dump clean
	@$(MAKE) -C src/nd500-dis clean
	@$(MAKE) -C src/nd500-opcodes clean
	@$(MAKE) -C src/nd500-splitseg clean
	@$(MAKE) -C src/nd500-symorder clean
	@$(MAKE) -C src/nd500-gentest clean
	@$(MAKE) -C src/nd500-mkfs clean
	@$(MAKE) -C src/nd500-mkproto clean
	@$(MAKE) -C tests clean
	@echo "✓ Clean complete"

# Clean and rebuild
rebuild: clean all

# Help
help:
	@echo "PCC-ND500 Toolchain Build System"
	@echo ""
	@echo "Targets:"
	@echo "  make all       - Build everything (default)"
	@echo "  make compiler  - Build only compiler (nd500-cc, nd500-cc1, nd500-cc2, nd500-cpp)"
	@echo "  make assembler - Build only assembler (nd500-as)"
	@echo "  make linker    - Build only linker (nd500-ld)"
	@echo "  make tools     - Build only tools (nd500-dump, nd500-dis, nd500-opcodes, nd500-splitseg, nd500-symorder)"
	@echo "  make test      - Build all and run tests"
	@echo "  make install   - Install to system (default: /usr/local/bin, use PREFIX= to override)"
	@echo "  make uninstall - Remove from system"
	@echo "  make clean     - Remove all build artifacts"
	@echo "  make rebuild   - Clean and rebuild everything"
	@echo "  make help      - Show this help"
	@echo ""
	@echo "Installation:"
	@echo "  sudo make install                    # Install to /usr/local/bin"
	@echo "  make install PREFIX=\$$HOME/.local    # Install to ~/.local/bin (no sudo needed)"
	@echo "  make install PREFIX=/opt/nd500       # Install to /opt/nd500/bin"
	@echo ""
	@echo "Build Output:"
	@echo "  bin/nd500-{cc,cc1,cc2,cpp,as,ld,dump,dis,opcodes,splitseg,symorder,gentest}"

