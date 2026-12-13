# Phase 4: Complex Instructions Makefile
# STRING, DECIMAL, IO, SYNC, SYSTEM, CONTROL instruction classes

.PHONY: all clean distclean test help validate package

# Keep intermediate files (.o) for packaging
.PRECIOUS: %.o

# Tools
AS = ../../../bin/nd500-as
LD = ../../../bin/nd500-ld
DUMP = ../../../bin/nd500-dump
DIS = ../../../bin/nd500-dis

# Find all test files
SOURCES = $(wildcard string/*.s decimal/*.s io/*.s sync/*.s system/*.s control/*.s)
OBJECTS = $(SOURCES:.s=.o)
BINARIES = $(SOURCES:.s=.bin)
MAPFILES = $(SOURCES:.s=.map)

# Default target
all: $(BINARIES)
	@echo "========================================="
	@echo "Phase 4 Build Complete"
	@echo "========================================="
	@echo "Tests compiled: $(words $(BINARIES))"
	@echo "  STRING:  $(words $(wildcard string/*.bin))"
	@echo "  DECIMAL: $(words $(wildcard decimal/*.bin))"
	@echo "  IO:      $(words $(wildcard io/*.bin))"
	@echo "  SYNC:    $(words $(wildcard sync/*.bin))"
	@echo "  SYSTEM:  $(words $(wildcard system/*.bin))"
	@echo "  CONTROL: $(words $(wildcard control/*.bin))"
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
	@echo "Running Phase 4 Tests"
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
	@echo "Phase 4 Tests Complete"
	@echo "========================================="

# Quick validation (just check assembly/link succeeds)
validate: all
	@echo "Validating Phase 4 binaries..."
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
	@echo "Packaging Phase 4 Tests"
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
	@zip -q packages/phase4_all_tests.zip */*.s */*.o */*.map
	@echo ""
	@echo "Packages created in packages/:"
	@ls -lh packages/*.zip
	@echo "========================================="

# Clean build artifacts (keep .o files for packaging)
clean:
	@echo "Cleaning Phase 4..."
	@rm -f $(BINARIES) $(MAPFILES) $(OBJECTS)
	@rm -rf packages
	@echo "Phase 4 cleaned."

# Deep clean (remove everything including .o files)
distclean: clean
	@rm -f $(OBJECTS)
	@echo "Phase 4 fully cleaned."

# Help
help:
	@echo "Phase 4: Complex Instructions"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build all Phase 4 tests (default)"
	@echo "  package   - Create zip files for all tests (.s, .o, .map)"
	@echo "  test      - Build and run all tests with validation"
	@echo "  validate  - Quick check that all binaries exist"
	@echo "  clean     - Remove build artifacts (keep .o files)"
	@echo "  distclean - Remove everything including .o files"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Test Coverage:"
	@echo "  STRING:  1 test file"
	@echo "  DECIMAL: 1 test file"
	@echo "  IO:      1 test file"
	@echo "  SYNC:    1 test file"
	@echo "  SYSTEM:  1 test file"
	@echo "  CONTROL: 1 test file"
	@echo "  Total:   6 test files"
	@echo ""
	@echo "Packaging:"
	@echo "  make package creates:"
	@echo "    - Individual zips: packages/category_testname.zip"
	@echo "    - Combined zip: packages/phase4_all_tests.zip"
	@echo ""
