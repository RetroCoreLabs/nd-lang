# Makefile for PCC-ND500 Tool Tests
# Tests aoutdump and nd500-dis through complete toolchain workflow

.PHONY: all test clean help

# Default target
all: test

# Run all tests
test:
	@echo "Running PCC-ND500 tool tests..."
	@./run_tests.sh

# Clean test artifacts
clean:
	rm -rf work/
	@echo "Test artifacts cleaned"

# Help
help:
	@echo "PCC-ND500 Tool Test Suite"
	@echo ""
	@echo "Targets:"
	@echo "  make test   - Run all tests (default)"
	@echo "  make clean  - Remove test artifacts"
	@echo "  make help   - Show this help"
	@echo ""
	@echo "Tests validate:"
	@echo "  - C compilation to assembly"
	@echo "  - Assembly to object file"
	@echo "  - aoutdump header inspection"
	@echo "  - aoutdump symbol extraction"
	@echo "  - aoutdump relocation display"
	@echo "  - nd500-dis disassembly"
	@echo "  - Linking (if runtime available)"
	@echo "  - Tool error handling"

