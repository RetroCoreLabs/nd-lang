# ND-500 Assembly Test Suite - Master Makefile
# Builds and tests all phases of the instruction test suite

.PHONY: all clean test validate coverage help
.PHONY: phase1 phase2 phase3 phase4
.PHONY: setup reports

# ========================================
# Configuration
# ========================================

# Tools (relative to this directory)
AS        = ../../bin/nd500-as
LD        = ../../bin/nd500-ld
DUMP      = ../../bin/nd500-dump
DIS       = ../../bin/nd500-dis
GENTEST   = ../../bin/nd500-gentest
OPCODES   = ../../bin/nd500-opcodes

# Directories
PHASE1_DIR    = phase1_basic
PHASE2_DIR    = phase2_intermediate
PHASE3_DIR    = phase3_advanced
PHASE4_DIR    = phase4_complex
COMMON_DIR    = common
REPORTS_DIR   = reports

# Instruction metadata
JSON_FILE = work/instructions.json

# ========================================
# Main Targets
# ========================================

all: setup phase1
	@echo ""
	@echo "========================================="
	@echo "ND-500 Test Suite Build Complete"
	@echo "========================================="
	@echo "Current Status:"
	@echo "  Phase 1: $(shell [ -d $(PHASE1_DIR) ] && echo 'Built' || echo 'Not built')"
	@echo "  Phase 2: $(shell [ -d $(PHASE2_DIR) ] && echo 'Built' || echo 'Not built')"
	@echo "  Phase 3: $(shell [ -d $(PHASE3_DIR) ] && echo 'Built' || echo 'Not built')"
	@echo "  Phase 4: $(shell [ -d $(PHASE4_DIR) ] && echo 'Built' || echo 'Not built')"
	@echo ""
	@echo "Run 'make test' to execute all tests"
	@echo "Run 'make help' for more options"

# Setup directories and infrastructure
setup:
	@echo "=== Setting up test infrastructure ==="
	@mkdir -p $(REPORTS_DIR)
	@mkdir -p $(PHASE1_DIR)
	@echo "Setup complete"

# ========================================
# Phase Targets
# ========================================

phase1: setup
	@echo ""
	@echo "========================================="
	@echo "Building Phase 1: Basic Instructions"
	@echo "========================================="
	@if [ -f $(PHASE1_DIR)/Makefile ]; then \
		$(MAKE) -C $(PHASE1_DIR); \
	else \
		echo "Error: $(PHASE1_DIR)/Makefile not found"; \
		echo "Run 'make generate-phase1' first"; \
		exit 1; \
	fi

phase2: setup
	@echo ""
	@echo "========================================="
	@echo "Building Phase 2: Intermediate Instructions"
	@echo "========================================="
	@if [ -f $(PHASE2_DIR)/Makefile ]; then \
		$(MAKE) -C $(PHASE2_DIR); \
	else \
		echo "Phase 2 not yet implemented"; \
		exit 1; \
	fi

phase3: setup
	@echo ""
	@echo "========================================="
	@echo "Building Phase 3: Advanced Instructions"
	@echo "========================================="
	@if [ -f $(PHASE3_DIR)/Makefile ]; then \
		$(MAKE) -C $(PHASE3_DIR); \
	else \
		echo "Phase 3 not yet implemented"; \
		exit 1; \
	fi

phase4: setup
	@echo ""
	@echo "========================================="
	@echo "Building Phase 4: Complex Instructions"
	@echo "========================================="
	@if [ -f $(PHASE4_DIR)/Makefile ]; then \
		$(MAKE) -C $(PHASE4_DIR); \
	else \
		echo "Phase 4 not yet implemented"; \
		exit 1; \
	fi

# ========================================
# Test Execution
# ========================================

test: all
	@echo ""
	@echo "========================================="
	@echo "Running Test Suite"
	@echo "========================================="
	@if [ -x ./run_tests.sh ]; then \
		./run_tests.sh; \
	else \
		echo "Error: run_tests.sh not found or not executable"; \
		echo "Run 'make generate-scripts' to create test scripts"; \
		exit 1; \
	fi

# ========================================
# Validation and Reporting
# ========================================

validate: test
	@echo ""
	@echo "========================================="
	@echo "Validating Test Results"
	@echo "========================================="
	@if [ -x ./validate.sh ]; then \
		./validate.sh; \
	else \
		echo "Error: validate.sh not found or not executable"; \
		exit 1; \
	fi

coverage: validate
	@echo ""
	@echo "========================================="
	@echo "Generating Coverage Report"
	@echo "========================================="
	@if [ -x ./generate_coverage.sh ]; then \
		./generate_coverage.sh > $(REPORTS_DIR)/coverage_summary.md; \
		cat $(REPORTS_DIR)/coverage_summary.md; \
	else \
		echo "Coverage report generator not yet implemented"; \
		exit 1; \
	fi

# ========================================
# Quick Tests (Individual Phases)
# ========================================

test-phase1: phase1
	@echo "Testing Phase 1..."
	@$(MAKE) -C $(PHASE1_DIR) test

test-phase2: phase2
	@echo "Testing Phase 2..."
	@$(MAKE) -C $(PHASE2_DIR) test

test-phase3: phase3
	@echo "Testing Phase 3..."
	@$(MAKE) -C $(PHASE3_DIR) test

test-phase4: phase4
	@echo "Testing Phase 4..."
	@$(MAKE) -C $(PHASE4_DIR) test

# ========================================
# Test Generation
# ========================================

# Generate instruction metadata JSON
generate-json:
	@echo "=== Generating Instruction Metadata ==="
	@mkdir -p work
	@$(OPCODES) -f json -o $(JSON_FILE)
	@echo "Generated $(JSON_FILE)"

# Generate Phase 1 test structure and Makefiles
generate-phase1: generate-json
	@echo "=== Generating Phase 1 Test Structure ==="
	@mkdir -p $(PHASE1_DIR)/move
	@mkdir -p $(PHASE1_DIR)/arithmetic
	@mkdir -p $(PHASE1_DIR)/logical
	@echo "Phase 1 directories created"
	@echo "Next: Create Phase 1 Makefile and test files"

# Regenerate all tests from JSON (when nd500-gentest supports phases)
regenerate: generate-json
	@echo "=== Regenerating All Test Files ==="
	@echo "Note: This requires nd500-gentest to support phased generation"
	@if [ -f $(JSON_FILE) ]; then \
		echo "Generating tests from $(JSON_FILE)..."; \
		echo "WARNING: This will overwrite existing tests!"; \
		read -p "Continue? [y/N] " -n 1 -r; \
		echo ""; \
		if [[ $$REPLY =~ ^[Yy]$$ ]]; then \
			$(GENTEST) $(JSON_FILE) $(PHASE1_DIR); \
		fi; \
	else \
		echo "Error: $(JSON_FILE) not found"; \
		echo "Run 'make generate-json' first"; \
	fi

# ========================================
# Cleanup
# ========================================

clean:
	@echo "=== Cleaning Test Suite ==="
	@[ -f $(PHASE1_DIR)/Makefile ] && $(MAKE) -C $(PHASE1_DIR) clean || true
	@[ -f $(PHASE2_DIR)/Makefile ] && $(MAKE) -C $(PHASE2_DIR) clean || true
	@[ -f $(PHASE3_DIR)/Makefile ] && $(MAKE) -C $(PHASE3_DIR) clean || true
	@[ -f $(PHASE4_DIR)/Makefile ] && $(MAKE) -C $(PHASE4_DIR) clean || true
	@rm -rf $(REPORTS_DIR)/*.log $(REPORTS_DIR)/*.txt
	@rm -rf work
	@echo "Clean complete"

distclean: clean
	@echo "=== Deep Clean (removing all generated files) ==="
	@rm -rf $(PHASE1_DIR) $(PHASE2_DIR) $(PHASE3_DIR) $(PHASE4_DIR)
	@rm -rf $(REPORTS_DIR)
	@rm -f $(JSON_FILE)
	@echo "Deep clean complete"

# ========================================
# Status and Information
# ========================================

status:
	@echo "========================================="
	@echo "ND-500 Test Suite Status"
	@echo "========================================="
	@echo ""
	@echo "Tools:"
	@echo "  Assembler:  $(shell [ -f $(AS) ] && echo '✓ Found' || echo '✗ Not found') ($(AS))"
	@echo "  Linker:     $(shell [ -f $(LD) ] && echo '✓ Found' || echo '✗ Not found') ($(LD))"
	@echo "  Dumper:     $(shell [ -f $(DUMP) ] && echo '✓ Found' || echo '✗ Not found') ($(DUMP))"
	@echo "  Disasm:     $(shell [ -f $(DIS) ] && echo '✓ Found' || echo '✗ Not found') ($(DIS))"
	@echo "  Opcodes:    $(shell [ -f $(OPCODES) ] && echo '✓ Found' || echo '✗ Not found') ($(OPCODES))"
	@echo "  Gentest:    $(shell [ -f $(GENTEST) ] && echo '✓ Found' || echo '✗ Not found') ($(GENTEST))"
	@echo ""
	@echo "Phases:"
	@echo "  Phase 1:    $(shell [ -d $(PHASE1_DIR) ] && echo '✓ Created' || echo '✗ Not created')"
	@echo "  Phase 2:    $(shell [ -d $(PHASE2_DIR) ] && echo '✓ Created' || echo '✗ Not created')"
	@echo "  Phase 3:    $(shell [ -d $(PHASE3_DIR) ] && echo '✓ Created' || echo '✗ Not created')"
	@echo "  Phase 4:    $(shell [ -d $(PHASE4_DIR) ] && echo '✓ Created' || echo '✗ Not created')"
	@echo ""
	@echo "Common Infrastructure:"
	@echo "  Header:     $(shell [ -f $(COMMON_DIR)/test_header.s ] && echo '✓ Present' || echo '✗ Missing')"
	@echo "  Footer:     $(shell [ -f $(COMMON_DIR)/test_footer.s ] && echo '✓ Present' || echo '✗ Missing')"
	@echo "  Macros:     $(shell [ -f $(COMMON_DIR)/test_macros.s ] && echo '✓ Present' || echo '✗ Missing')"
	@echo ""
	@echo "Documentation:"
	@echo "  Test Plan:  $(shell [ -f TEST_PLAN.md ] && echo '✓ Present' || echo '✗ Missing')"
	@echo "  Phases:     $(shell [ -f PHASES.md ] && echo '✓ Present' || echo '✗ Missing')"
	@echo ""
	@if [ -f $(REPORTS_DIR)/coverage_summary.md ]; then \
		echo "Latest Coverage:"; \
		tail -5 $(REPORTS_DIR)/coverage_summary.md; \
	else \
		echo "Coverage: No report generated yet"; \
	fi

# ========================================
# Help
# ========================================

help:
	@echo "========================================="
	@echo "ND-500 Assembly Test Suite - Make Targets"
	@echo "========================================="
	@echo ""
	@echo "Building:"
	@echo "  make all           - Build all implemented phases (currently Phase 1)"
	@echo "  make phase1        - Build Phase 1 (basic instructions)"
	@echo "  make phase2        - Build Phase 2 (intermediate) [not implemented]"
	@echo "  make phase3        - Build Phase 3 (advanced) [not implemented]"
	@echo "  make phase4        - Build Phase 4 (complex) [not implemented]"
	@echo ""
	@echo "Testing:"
	@echo "  make test          - Build and run all tests"
	@echo "  make test-phase1   - Run Phase 1 tests only"
	@echo "  make validate      - Validate test results"
	@echo "  make coverage      - Generate coverage report"
	@echo ""
	@echo "Generation:"
	@echo "  make generate-json    - Generate instruction metadata JSON"
	@echo "  make generate-phase1  - Create Phase 1 directory structure"
	@echo "  make regenerate       - Regenerate all tests from JSON [interactive]"
	@echo ""
	@echo "Maintenance:"
	@echo "  make clean         - Remove build artifacts (keep sources)"
	@echo "  make distclean     - Remove everything (full reset)"
	@echo "  make status        - Show current setup status"
	@echo "  make help          - Show this help message"
	@echo ""
	@echo "Quick Start:"
	@echo "  1. make generate-phase1  # Create structure"
	@echo "  2. make phase1           # Build Phase 1"
	@echo "  3. make test-phase1      # Run Phase 1 tests"
	@echo ""
	@echo "Documentation:"
	@echo "  TEST_PLAN.md - Comprehensive test strategy"
	@echo "  PHASES.md    - Phase status and progress tracking"
	@echo ""
	@echo "For more information, see TEST_PLAN.md"
