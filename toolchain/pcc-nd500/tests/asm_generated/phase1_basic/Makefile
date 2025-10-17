# Phase 1: Basic Instructions Makefile
# MOVE, ARITHMETIC, LOGICAL instruction classes

.PHONY: all clean test help

# Tools
AS = ../../../bin/nd500-as
LD = ../../../bin/nd500-ld
DUMP = ../../../bin/nd500-dump
DIS = ../../../bin/nd500-dis

# Find all test files
SOURCES = $(wildcard move/*.s arithmetic/*.s logical/*.s)
OBJECTS = $(SOURCES:.s=.o)
BINARIES = $(SOURCES:.s=.bin)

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

# Compile .s -> .o
%.o: %.s
	@echo "Assembling $<..."
	@$(AS) $< -o $@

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

# Clean build artifacts
clean:
	@echo "Cleaning Phase 1..."
	@rm -f $(OBJECTS) $(BINARIES)
	@echo "Phase 1 cleaned."

# Help
help:
	@echo "Phase 1: Basic Instructions"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build all Phase 1 tests (default)"
	@echo "  test      - Build and run all tests with validation"
	@echo "  validate  - Quick check that all binaries exist"
	@echo "  clean     - Remove all build artifacts"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Test Coverage:"
	@echo "  MOVE:       5 test files (constant, memory, register, sizes, addressing)"
	@echo "  ARITHMETIC: 6 test files (add, sub, incr/decr, neg, compare, abs)"
	@echo "  LOGICAL:    5 test files (and, or, xor, not, combined)"
	@echo "  Total:      16 test files"
	@echo ""
