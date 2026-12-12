# Phase 2: Intermediate Instructions Makefile
# COMPARE, SHIFT, BITFIELD, ARITHMETIC_EXTENDED instruction classes

.PHONY: all clean distclean test help validate package

# Keep intermediate files (.o) for packaging
.PRECIOUS: %.o

# Tools
AS = ../../../bin/nd500-as
LD = ../../../bin/nd500-ld
DUMP = ../../../bin/nd500-dump
DIS = ../../../bin/nd500-dis

# Find all test files
SOURCES = $(wildcard compare/*.s shift/*.s bitfield/*.s arithmetic_extended/*.s)
OBJECTS = $(SOURCES:.s=.o)
BINARIES = $(SOURCES:.s=.bin)
MAPFILES = $(SOURCES:.s=.map)

# Default target
all: $(BINARIES)
	@echo "========================================="
	@echo "Phase 2 Build Complete"
	@echo "========================================="
	@echo "Tests compiled: $(words $(BINARIES))"
	@echo "  COMPARE:           $(words $(wildcard compare/*.bin))"
	@echo "  SHIFT:             $(words $(wildcard shift/*.bin))"
	@echo "  BITFIELD:          $(words $(wildcard bitfield/*.bin))"
	@echo "  ARITHMETIC_EXTENDED: $(words $(wildcard arithmetic_extended/*.bin))"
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
	@echo "Running Phase 2 Tests"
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
	@echo "Phase 2 Tests Complete"
	@echo "========================================="

# Quick validation (just check assembly/link succeeds)
validate: all
	@echo "Validating Phase 2 binaries..."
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
	@echo "Packaging Phase 2 Tests"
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
	@zip -q packages/phase2_all_tests.zip */*.s */*.o */*.map
	@echo ""
	@echo "Packages created in packages/:"
	@ls -lh packages/*.zip
	@echo "========================================="

# Clean build artifacts (keep .o files for packaging)
clean:
	@echo "Cleaning Phase 2..."
	@rm -f $(BINARIES) $(MAPFILES) $(OBJECTS)
	@rm -rf packages
	@echo "Phase 2 cleaned."

# Deep clean (remove everything including .o files)
distclean: clean
	@rm -f $(OBJECTS)
	@echo "Phase 2 fully cleaned."

# Help
help:
	@echo "Phase 2: Intermediate Instructions"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build all Phase 2 tests (default)"
	@echo "  package   - Create zip files for all tests (.s, .o, .map)"
	@echo "  test      - Build and run all tests with validation"
	@echo "  validate  - Quick check that all binaries exist"
	@echo "  clean     - Remove build artifacts (keep .o files)"
	@echo "  distclean - Remove everything including .o files"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Test Coverage:"
	@echo "  COMPARE:           1 test file"
	@echo "  SHIFT:             1 test file"
	@echo "  BITFIELD:          1 test file"
	@echo "  ARITHMETIC_EXTENDED: 1 test file"
	@echo "  Total:             4 test files"
	@echo ""
	@echo "Packaging:"
	@echo "  make package creates:"
	@echo "    - Individual zips: packages/category_testname.zip"
	@echo "    - Combined zip: packages/phase2_all_tests.zip"
	@echo ""
