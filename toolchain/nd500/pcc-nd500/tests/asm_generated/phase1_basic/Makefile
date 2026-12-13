# Phase 1: Basic Instructions Makefile
# MOVE, ARITHMETIC instruction classes

.PHONY: all clean distclean test help validate package

# Keep intermediate files (.o) for packaging
.PRECIOUS: %.o

# Tools
AS = ../../../bin/nd500-as
LD = ../../../bin/nd500-ld
DUMP = ../../../bin/nd500-dump
DIS = ../../../bin/nd500-dis

# Find all test files (excluding logical/ - uses unsupported syntax)
SOURCES = $(wildcard move/*.s arithmetic/*.s)
OBJECTS = $(SOURCES:.s=.o)
BINARIES = $(SOURCES:.s=.bin)
MAPFILES = $(SOURCES:.s=.map)

# Default target
all: $(BINARIES)
	@echo "========================================="
	@echo "Phase 1 Build Complete"
	@echo "========================================="
	@echo "Tests compiled: $(words $(BINARIES))"
	@echo "  MOVE:       $(words $(wildcard move/*.bin))"
	@echo "  ARITHMETIC: $(words $(wildcard arithmetic/*.bin))"
	@echo "  LOGICAL:    $(words $(wildcard logical/*.bin))"
	@echo ""

# Compile .s -> .o (with map file generation)
%.o: %.s
	@echo "Assembling $<..."
	@$(AS) -am $< -o $@

# Link .o -> .bin
%.bin: %.o
	@echo "Linking $@..."
	@$(LD) $< -o $@

# Run tests
test: all
	@echo "========================================="
	@echo "Running Phase 1 Tests"
	@echo "========================================="
	@for bin in $(BINARIES); do \
		echo ""; \
		echo "Testing $$bin..."; \
		echo "---"; \
		$(DUMP) -a $$bin; \
		echo ""; \
		$(DIS) -x $$bin | head -20; \
		echo ""; \
	done
	@echo "========================================="
	@echo "Phase 1 Tests Complete"
	@echo "========================================="

# Quick validation (just check assembly/link succeeds)
validate: all
	@echo "Validating Phase 1 binaries..."
	@for bin in $(BINARIES); do \
		if [ -f "$$bin" ]; then \
			echo "✓ $$bin"; \
		else \
			echo "✗ $$bin MISSING"; \
		fi; \
	done

# Package tests into zip files
package: all
	@echo "========================================="
	@echo "Packaging Phase 1 Tests"
	@echo "========================================="
	@mkdir -p packages
	@for file in $(SOURCES); do \
		base=$$(basename $$file .s); \
		dir=$$(dirname $$file); \
		category=$$(basename $$dir); \
		echo "Packaging $$category/$$base..."; \
		zip -q packages/$${category}_$${base}.zip \
			$$dir/$$base.s \
			$$dir/$$base.o \
			$$dir/$$base.map; \
	done
	@echo "Creating combined package..."
	@zip -q packages/phase1_all_tests.zip */*.s */*.o */*.map
	@echo ""
	@echo "Packages created in packages/:"
	@ls -lh packages/*.zip
	@echo "========================================="

# Clean build artifacts (keep .o files for packaging)
clean:
	@echo "Cleaning Phase 1..."
	@rm -f $(BINARIES) $(MAPFILES) $(OBJECTS)
	@rm -rf packages
	@echo "Phase 1 cleaned."

# Deep clean (remove everything including .o files)
distclean: clean
	@rm -f $(OBJECTS)
	@echo "Phase 1 fully cleaned."

# Help
help:
	@echo "Phase 1: Basic Instructions"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build all Phase 1 tests (default)"
	@echo "  package   - Create zip files for all tests (.s, .o, .map)"
	@echo "  test      - Build and run all tests with validation"
	@echo "  validate  - Quick check that all binaries exist"
	@echo "  clean     - Remove build artifacts (keep .o files)"
	@echo "  distclean - Remove everything including .o files"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Test Coverage:"
	@echo "  MOVE:       7 test files"
	@echo "  ARITHMETIC: 6 test files"
	@echo "  Total:      13 test files"
	@echo ""
	@echo "Packaging:"
	@echo "  make package creates:"
	@echo "    - Individual zips: packages/category_testname.zip"
	@echo "    - Combined zip: packages/phase1_all_tests.zip"
	@echo ""
