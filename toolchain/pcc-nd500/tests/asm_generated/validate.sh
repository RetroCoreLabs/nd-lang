#!/bin/bash
# ND-500 Test Suite - Validation Script
# Validates test results and verifies correctness

set -e

# ========================================
# Configuration
# ========================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"
REPORTS_DIR="$SCRIPT_DIR/reports"
# Scratch dump/disassembly text goes in this script's own work subdir
# (a subdir, so it does not wipe the run_tests.sh output in work/)
WORK_DIR="$SCRIPT_DIR/work/validate"
DUMP_TXT="$WORK_DIR/dump.txt"
DIS_TXT="$WORK_DIR/dis.txt"
TIMESTAMP=$(date +"%Y%m%d_%H%M%S")

# Tools
DUMP="$SCRIPT_DIR/../../bin/nd500-dump"
DIS="$SCRIPT_DIR/../../bin/nd500-dis"

# Phases
PHASES=("phase1_basic" "phase2_intermediate" "phase3_advanced" "phase4_complex")

# Counters
TOTAL_VALIDATED=0
VALIDATION_PASSED=0
VALIDATION_FAILED=0

# ========================================
# Setup
# ========================================

mkdir -p "$REPORTS_DIR"

# Start each run with an empty work dir (output is left for inspection)
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"

VALIDATION_LOG="$REPORTS_DIR/validation_$TIMESTAMP.log"
VALIDATION_REPORT="$REPORTS_DIR/validation_report_$TIMESTAMP.txt"

echo "=========================================" | tee "$VALIDATION_LOG"
echo "ND-500 Test Validation" | tee -a "$VALIDATION_LOG"
echo "=========================================" | tee -a "$VALIDATION_LOG"
echo "Started: $(date)" | tee -a "$VALIDATION_LOG"
echo "" | tee -a "$VALIDATION_LOG"

# ========================================
# Helper Functions
# ========================================

log() {
    echo "$@" | tee -a "$VALIDATION_LOG"
}

log_only() {
    echo "$@" >> "$VALIDATION_LOG"
}

validate_binary() {
    local bin_file="$1"
    local test_name=$(basename "$bin_file" .bin)

    log_only "Validating: $bin_file"

    # Check 1: Binary exists and is not empty
    if [ ! -f "$bin_file" ] || [ ! -s "$bin_file" ]; then
        log "  ✗ FAIL: Binary missing or empty: $test_name"
        return 1
    fi

    # Check 2: nd500-dump can read it
    if ! "$DUMP" -a "$bin_file" > "$DUMP_TXT" 2>&1; then
        log "  ✗ FAIL: Cannot dump binary: $test_name"
        cat "$DUMP_TXT" >> "$VALIDATION_LOG"
        rm -f "$DUMP_TXT"
        return 1
    fi

    # Check 3: Contains .text section
    if ! grep -q "\.text" "$DUMP_TXT"; then
        log "  ✗ FAIL: No .text section: $test_name"
        rm -f "$DUMP_TXT"
        return 1
    fi

    # Check 4: nd500-dis can disassemble it
    if ! "$DIS" -x "$bin_file" > "$DIS_TXT" 2>&1; then
        log "  ✗ FAIL: Cannot disassemble: $test_name"
        cat "$DIS_TXT" >> "$VALIDATION_LOG"
        rm -f "$DUMP_TXT" "$DIS_TXT"
        return 1
    fi

    # Check 5: Contains _start or _error labels (test structure)
    if ! grep -qE "(_start|_error)" "$DIS_TXT"; then
        log "  ⚠ WARN: No standard test labels: $test_name"
    fi

    # Check 6: Verify opcodes are valid (sample check)
    local invalid_opcodes=$(grep -c "invalid" "$DIS_TXT" || true)
    if [ "$invalid_opcodes" -gt 0 ]; then
        log "  ✗ FAIL: Contains invalid opcodes: $test_name ($invalid_opcodes found)"
        rm -f "$DUMP_TXT" "$DIS_TXT"
        return 1
    fi

    # Clean up
    rm -f "$DUMP_TXT" "$DIS_TXT"

    log "  ✓ PASS: $test_name"
    return 0
}

validate_test_structure() {
    local test_file="$1"
    local test_name=$(basename "$test_file" .s)

    log_only "Checking structure: $test_file"

    # Check for required elements in source
    local has_start=$(grep -c "^_start:" "$test_file" || true)
    local has_error=$(grep -c "^_error:" "$test_file" || true)
    local has_success=$(grep -c "^_success:" "$test_file" || true)

    local structure_ok=true

    if [ "$has_start" -eq 0 ]; then
        log_only "  Missing _start label: $test_name"
        structure_ok=false
    fi

    if [ "$has_error" -eq 0 ]; then
        log_only "  Missing _error label: $test_name"
        structure_ok=false
    fi

    if [ "$has_success" -eq 0 ]; then
        log_only "  Missing _success label: $test_name"
        structure_ok=false
    fi

    if [ "$structure_ok" = false ]; then
        log "  ⚠ WARN: Incomplete test structure: $test_name"
        return 1
    fi

    return 0
}

# ========================================
# Main Validation Loop
# ========================================

for phase in "${PHASES[@]}"; do
    phase_dir="$SCRIPT_DIR/$phase"

    log ""
    log "========================================="
    log "Validating Phase: $phase"
    log "========================================="

    if [ ! -d "$phase_dir" ]; then
        log "  ⊘ SKIP: Phase not implemented"
        continue
    fi

    # Find all binaries
    bin_files=$(find "$phase_dir" -name "test_*.bin" -type f 2>/dev/null | sort)

    if [ -z "$bin_files" ]; then
        log "  ⊘ SKIP: No binaries found (run 'make test' first)"
        continue
    fi

    phase_validated=0
    phase_passed=0
    phase_failed=0

    for bin_file in $bin_files; do
        ((phase_validated++))
        ((TOTAL_VALIDATED++))

        # Also validate source structure if available
        src_file="${bin_file%.bin}.s"
        if [ -f "$src_file" ]; then
            validate_test_structure "$src_file"
        fi

        # Validate binary
        if validate_binary "$bin_file"; then
            ((phase_passed++))
            ((VALIDATION_PASSED++))
        else
            ((phase_failed++))
            ((VALIDATION_FAILED++))
        fi
    done

    log ""
    log "Phase Validation Results:"
    log "  Validated: $phase_validated"
    log "  Passed:    $phase_passed"
    log "  Failed:    $phase_failed"

    if [ $phase_failed -eq 0 ]; then
        log "  Status:    ✓ ALL VALID"
    else
        log "  Status:    ✗ VALIDATION ERRORS"
    fi
done

# ========================================
# Summary
# ========================================

log ""
log "========================================="
log "Validation Summary"
log "========================================="
log "Total Validated: $TOTAL_VALIDATED"
log "Passed:          $VALIDATION_PASSED"
log "Failed:          $VALIDATION_FAILED"
log ""

if [ $TOTAL_VALIDATED -eq 0 ]; then
    log "Status: ⊘ NOTHING TO VALIDATE"
    log "(Run 'make test' to generate binaries first)"
    exit_code=2
elif [ $VALIDATION_FAILED -eq 0 ]; then
    log "Status: ✓ ALL VALIDATIONS PASSED"
    exit_code=0
else
    log "Status: ✗ VALIDATION FAILURES"
    exit_code=1
fi

log ""
log "Finished: $(date)"
log "========================================="

# ========================================
# Validation Report
# ========================================

cat > "$VALIDATION_REPORT" << EOF
ND-500 Test Validation Report
Generated: $(date)

Summary:
  Total Validated: $TOTAL_VALIDATED
  Passed:          $VALIDATION_PASSED  ($(( TOTAL_VALIDATED > 0 ? (VALIDATION_PASSED * 100 / TOTAL_VALIDATED) : 0 ))%)
  Failed:          $VALIDATION_FAILED  ($(( TOTAL_VALIDATED > 0 ? (VALIDATION_FAILED * 100 / TOTAL_VALIDATED) : 0 ))%)

Status: $([ $VALIDATION_FAILED -eq 0 ] && echo "PASSED" || echo "FAILED")

Validation Criteria:
  ✓ Binary file exists and is not empty
  ✓ nd500-dump can parse binary
  ✓ Contains .text section
  ✓ nd500-dis can disassemble binary
  ✓ No invalid opcodes detected
  ✓ Test structure contains _start, _success, _error labels

See $VALIDATION_LOG for detailed log.
EOF

cat "$VALIDATION_REPORT"

exit $exit_code
