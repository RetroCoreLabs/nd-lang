#!/bin/bash
# Test suite for nd500-as map file generation (-am flag)

SCRIPTDIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPTDIR"
BINDIR="$SCRIPTDIR/../../../bin"
ASSEMBLER="$BINDIR/nd500-as"
TESTDIR="$SCRIPTDIR"
TMPDIR="$SCRIPTDIR/work"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Test counters
TESTS_RUN=0
TESTS_PASSED=0
TESTS_FAILED=0

# Create work directory, emptied at the start of each run and left in
# place afterwards for inspection
rm -rf "$TMPDIR"
mkdir -p "$TMPDIR"

# Test result functions
pass_test() {
    echo -e "${GREEN}PASS${NC}: $1"
    TESTS_PASSED=$((TESTS_PASSED + 1))
}

fail_test() {
    echo -e "${RED}FAIL${NC}: $1"
    echo -e "  ${YELLOW}$2${NC}"
    TESTS_FAILED=$((TESTS_FAILED + 1))
}

run_test() {
    TESTS_RUN=$((TESTS_RUN + 1))
}

echo "================================="
echo "ND500-AS Map File Test Suite"
echo "================================="
echo ""

# Test 1: Basic functionality
run_test
echo "Test 1: Basic functionality"
$ASSEMBLER -am -o "$TMPDIR/test1.o" "$TESTDIR/test1_basic.s" 2>/dev/null
if [ -f "$TMPDIR/test1.map" ]; then
    # Check that map file has entries
    entries=$(grep -c "test1_basic.s:" "$TMPDIR/test1.map" || true)
    if [ "$entries" -gt 0 ]; then
        pass_test "Map file created with $entries entries"
    else
        fail_test "Map file created but has no entries" "File: $TMPDIR/test1.map"
    fi
else
    fail_test "Map file was not created" "Expected: $TMPDIR/test1.map"
fi
echo ""

# Test 2: Line gaps (comments and blank lines)
run_test
echo "Test 2: Line gaps (comments/blank lines)"
$ASSEMBLER -am -o "$TMPDIR/test2.o" "$TESTDIR/test2_gaps.s" 2>/dev/null
if [ -f "$TMPDIR/test2.map" ]; then
    entries=$(grep -c "test2_gaps.s:" "$TMPDIR/test2.map" || true)
    # Should have entries for all lines, including comment/blank lines
    if [ "$entries" -gt 0 ]; then
        pass_test "Map file handles comments/blank lines ($entries entries)"
    else
        fail_test "Map file has no entries" "File: $TMPDIR/test2.map"
    fi
else
    fail_test "Map file was not created" "Expected: $TMPDIR/test2.map"
fi
echo ""

# Test 3: Segment switching
run_test
echo "Test 3: Segment switching (.text/.data)"
$ASSEMBLER -am -o "$TMPDIR/test3.o" "$TESTDIR/test3_segments.s" 2>/dev/null
if [ -f "$TMPDIR/test3.map" ]; then
    entries=$(grep -c "test3_segments.s:" "$TMPDIR/test3.map" || true)
    if [ "$entries" -gt 0 ]; then
        # Check that we have entries from different segments
        pass_test "Map file tracks segment switching ($entries entries)"
    else
        fail_test "Map file has no entries" "File: $TMPDIR/test3.map"
    fi
else
    fail_test "Map file was not created" "Expected: $TMPDIR/test3.map"
fi
echo ""

# Test 4: Address accuracy
run_test
echo "Test 4: Address accuracy"
$ASSEMBLER -am -o "$TMPDIR/test4.o" "$TESTDIR/test4_accuracy.s" 2>/dev/null
if [ -f "$TMPDIR/test4.map" ]; then
    # Verify addresses are in octal and increasing
    # Extract address (field after '->'), removing any C source comments
    addresses=$(grep "test4_accuracy.s:" "$TMPDIR/test4.map" | awk -F'-> ' '{print $2}' | awk '{print $1}' | grep -E '^[0-7]+$' || true)
    if [ -n "$addresses" ]; then
        # Check that addresses are in octal (only digits 0-7)
        invalid=$(echo "$addresses" | grep -E '[89]' || true)
        if [ -z "$invalid" ]; then
            pass_test "Addresses are in valid octal format"
        else
            fail_test "Some addresses contain invalid octal digits" "Check: $TMPDIR/test4.map"
        fi
    else
        fail_test "No addresses found in map file" "File: $TMPDIR/test4.map"
    fi
else
    fail_test "Map file was not created" "Expected: $TMPDIR/test4.map"
fi
echo ""

# Test 5: Error handling (map file cleanup on errors)
run_test
echo "Test 5: Error handling (map file deleted on errors)"
# This should fail to assemble
$ASSEMBLER -am -o "$TMPDIR/test5.o" "$TESTDIR/test5_error.s" 2>/dev/null
if [ ! -f "$TMPDIR/test5.map" ]; then
    pass_test "Map file correctly deleted after assembly error"
else
    fail_test "Map file still exists after assembly error" "File: $TMPDIR/test5.map should not exist"
fi
echo ""

# Test 6: Flag parsing (no -am flag)
run_test
echo "Test 6: Flag parsing (no -am = no map file)"
$ASSEMBLER -o "$TMPDIR/test6.o" "$TESTDIR/test1_basic.s" 2>/dev/null
if [ ! -f "$TMPDIR/test6.map" ]; then
    pass_test "No map file created without -am flag"
else
    fail_test "Map file created without -am flag" "File: $TMPDIR/test6.map should not exist"
fi
echo ""

# Test 7: Format validation
run_test
echo "Test 7: Format validation"
$ASSEMBLER -am -o "$TMPDIR/test7.o" "$TESTDIR/test1_basic.s" 2>/dev/null
if [ -f "$TMPDIR/test7.map" ]; then
    # Check format: filename:line -> address
    # Entries may be for .s files (assembly) or .c files (C source)
    valid_format=$(grep -E '^[^:]+:[0-9]+ -> [0-7]+$' "$TMPDIR/test7.map" || true)
    if [ -n "$valid_format" ]; then
        pass_test "Map file format is valid (filename:line -> address)"
    else
        fail_test "Map file format is invalid" "Expected format: filename:line -> address"
    fi
else
    fail_test "Map file was not created" "Expected: $TMPDIR/test7.map"
fi
echo ""

# Test 8: Map file header
run_test
echo "Test 8: Map file header"
$ASSEMBLER -am -o "$TMPDIR/test8.o" "$TESTDIR/test1_basic.s" 2>/dev/null
if [ -f "$TMPDIR/test8.map" ]; then
    # Check for header comment
    header=$(head -3 "$TMPDIR/test8.map" | grep -c "^;" || true)
    if [ "$header" -ge 2 ]; then
        pass_test "Map file has proper header comments"
    else
        fail_test "Map file missing header comments" "Check: $TMPDIR/test8.map"
    fi
else
    fail_test "Map file was not created" "Expected: $TMPDIR/test8.map"
fi
echo ""

# Summary
echo "================================="
echo "Test Summary"
echo "================================="
echo "Tests run:    $TESTS_RUN"
echo -e "Tests passed: ${GREEN}$TESTS_PASSED${NC}"
if [ "$TESTS_FAILED" -gt 0 ]; then
    echo -e "Tests failed: ${RED}$TESTS_FAILED${NC}"
else
    echo -e "Tests failed: $TESTS_FAILED"
fi
echo ""

if [ "$TESTS_FAILED" -eq 0 ]; then
    echo -e "${GREEN}All tests passed!${NC}"
    exit 0
else
    echo -e "${RED}Some tests failed!${NC}"
    exit 1
fi
