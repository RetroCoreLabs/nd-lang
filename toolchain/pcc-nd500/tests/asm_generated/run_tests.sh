#!/bin/bash
# ND-500 Test Suite - Test Runner
# Executes all test phases and collects results

set -e  # Exit on error

# ========================================
# Configuration
# ========================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"
REPORTS_DIR="$SCRIPT_DIR/reports"
# .o and .bin files go under work/run_tests/<phase>/..., never next to the .s sources
WORK_DIR="$SCRIPT_DIR/work/run_tests"
TIMESTAMP=$(date +"%Y%m%d_%H%M%S")

# Tools
AS="$SCRIPT_DIR/../../bin/nd500-as"
LD="$SCRIPT_DIR/../../bin/nd500-ld"
DUMP="$SCRIPT_DIR/../../bin/nd500-dump"
DIS="$SCRIPT_DIR/../../bin/nd500-dis"

# Phases
PHASES=("phase1_basic" "phase2_intermediate" "phase3_advanced" "phase4_complex")

# Results
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0
SKIPPED_TESTS=0

# ========================================
# Setup
# ========================================

mkdir -p "$REPORTS_DIR"

# Start each run with an empty work dir (output is left for inspection)
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"

LOG_FILE="$REPORTS_DIR/test_run_$TIMESTAMP.log"
RESULTS_FILE="$REPORTS_DIR/test_results_$TIMESTAMP.txt"
FAILURES_FILE="$REPORTS_DIR/failures.log"

echo "=========================================" | tee "$LOG_FILE"
echo "ND-500 Test Suite - Test Runner" | tee -a "$LOG_FILE"
echo "=========================================" | tee -a "$LOG_FILE"
echo "Started: $(date)" | tee -a "$LOG_FILE"
echo "Log file: $LOG_FILE" | tee -a "$LOG_FILE"
echo "" | tee -a "$LOG_FILE"

# ========================================
# Helper Functions
# ========================================

log() {
    echo "$@" | tee -a "$LOG_FILE"
}

log_only() {
    echo "$@" >> "$LOG_FILE"
}

run_test() {
    local test_file="$1"
    local test_name=$(basename "$test_file" .s)
    local test_dir=$(dirname "$test_file")

    log_only "Testing: $test_file"

    # Output path mirrors the source path below SCRIPT_DIR, inside WORK_DIR
    local rel_path="${test_file#$SCRIPT_DIR/}"
    local out_base="$WORK_DIR/${rel_path%.s}"
    mkdir -p "$(dirname "$out_base")"

    # Assemble
    local obj_file="${out_base}.o"
    if ! "$AS" "$test_file" -o "$obj_file" 2>>"$LOG_FILE"; then
        log "  ✗ FAIL (assembly): $test_name"
        echo "$test_file: Assembly failed" >> "$FAILURES_FILE"
        return 1
    fi

    # Link
    local bin_file="${out_base}.bin"
    if ! "$LD" "$obj_file" -o "$bin_file" 2>>"$LOG_FILE"; then
        log "  ✗ FAIL (linking): $test_name"
        echo "$test_file: Linking failed" >> "$FAILURES_FILE"
        return 1
    fi

    # Validate opcode (basic check)
    if ! "$DUMP" -a "$bin_file" > /dev/null 2>>"$LOG_FILE"; then
        log "  ✗ FAIL (invalid binary): $test_name"
        echo "$test_file: Invalid binary format" >> "$FAILURES_FILE"
        return 1
    fi

    log "  ✓ PASS: $test_name"
    return 0
}

# ========================================
# Main Test Loop
# ========================================

echo "" > "$FAILURES_FILE"  # Clear failures log

for phase in "${PHASES[@]}"; do
    phase_dir="$SCRIPT_DIR/$phase"

    log ""
    log "========================================="
    log "Testing Phase: $phase"
    log "========================================="

    if [ ! -d "$phase_dir" ]; then
        log "  ⊘ SKIP: Phase not implemented"
        continue
    fi

    # Find all .s files in phase
    test_files=$(find "$phase_dir" -name "test_*.s" -type f 2>/dev/null | sort)

    if [ -z "$test_files" ]; then
        log "  ⊘ SKIP: No test files found"
        continue
    fi

    phase_total=0
    phase_passed=0
    phase_failed=0

    for test_file in $test_files; do
        ((phase_total++))
        ((TOTAL_TESTS++))

        if run_test "$test_file"; then
            ((phase_passed++))
            ((PASSED_TESTS++))
        else
            ((phase_failed++))
            ((FAILED_TESTS++))
        fi
    done

    log ""
    log "Phase Results:"
    log "  Total:  $phase_total"
    log "  Passed: $phase_passed"
    log "  Failed: $phase_failed"

    if [ $phase_failed -eq 0 ]; then
        log "  Status: ✓ ALL PASSED"
    else
        log "  Status: ✗ FAILURES DETECTED"
    fi
done

# ========================================
# Summary
# ========================================

log ""
log "========================================="
log "Test Suite Summary"
log "========================================="
log "Total Tests:   $TOTAL_TESTS"
log "Passed:        $PASSED_TESTS"
log "Failed:        $FAILED_TESTS"
log "Skipped:       $SKIPPED_TESTS"
log ""

if [ $TOTAL_TESTS -eq 0 ]; then
    log "Status: ⊘ NO TESTS FOUND"
    exit_code=2
elif [ $FAILED_TESTS -eq 0 ]; then
    log "Status: ✓ ALL TESTS PASSED"
    exit_code=0
else
    log "Status: ✗ TESTS FAILED"
    log ""
    log "Failed tests:"
    cat "$FAILURES_FILE" | tee -a "$LOG_FILE"
    exit_code=1
fi

log ""
log "Finished: $(date)"
log "========================================="

# ========================================
# Results File
# ========================================

cat > "$RESULTS_FILE" << EOF
ND-500 Test Suite Results
Generated: $(date)

Summary:
  Total Tests:   $TOTAL_TESTS
  Passed:        $PASSED_TESTS  ($(( TOTAL_TESTS > 0 ? (PASSED_TESTS * 100 / TOTAL_TESTS) : 0 ))%)
  Failed:        $FAILED_TESTS  ($(( TOTAL_TESTS > 0 ? (FAILED_TESTS * 100 / TOTAL_TESTS) : 0 ))%)
  Skipped:       $SKIPPED_TESTS

Status: $([ $FAILED_TESTS -eq 0 ] && echo "PASSED" || echo "FAILED")

See $LOG_FILE for detailed log.
EOF

cat "$RESULTS_FILE"

exit $exit_code
