#!/bin/bash
# Update root README.md with test results
# Run this after 'make test' to automatically update test status

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
RESULTS_FILE="$SCRIPT_DIR/test_results.txt"
README_FILE="$ROOT_DIR/README.md"

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}Updating README.md with test results...${NC}"

# Check if results file exists
if [ ! -f "$RESULTS_FILE" ]; then
    echo "Error: test_results.txt not found. Run 'make test' first."
    exit 1
fi

# Extract test statistics
# Use tr to remove any newlines or special characters
TOTAL=$(grep -c "^\[" "$RESULTS_FILE" 2>/dev/null | tr -d '\n\r' || echo "0")
PASSED=$(grep -c "^\[PASS\]" "$RESULTS_FILE" 2>/dev/null | tr -d '\n\r' || echo "0")
FAILED=$(grep -c "^\[FAIL\]" "$RESULTS_FILE" 2>/dev/null | tr -d '\n\r' || echo "0")
SKIPPED=$(grep -c "^\[SKIP\]" "$RESULTS_FILE" 2>/dev/null | tr -d '\n\r' || echo "0")

# Validate that we got numbers
[ -z "$TOTAL" ] && TOTAL=0
[ -z "$PASSED" ] && PASSED=0
[ -z "$FAILED" ] && FAILED=0
[ -z "$SKIPPED" ] && SKIPPED=0

# Calculate percentage
if [ "$TOTAL" -gt 0 ]; then
    PERCENT=$((PASSED * 100 / TOTAL))
else
    PERCENT=0
fi

# Determine badge color
if [ "$PERCENT" -eq 100 ]; then
    BADGE_COLOR="brightgreen"
elif [ "$PERCENT" -ge 80 ]; then
    BADGE_COLOR="green"
elif [ "$PERCENT" -ge 60 ]; then
    BADGE_COLOR="yellow"
elif [ "$PERCENT" -ge 40 ]; then
    BADGE_COLOR="orange"
else
    BADGE_COLOR="red"
fi

# Get timestamp
TIMESTAMP=$(date '+%Y-%m-%d %H:%M:%S')

# Create test results section (for Testing section)
TEST_RESULTS=$(cat <<EOF
### Test Results (Last Run: $TIMESTAMP)

| Status | Count |
|--------|-------|
| ✅ Passed | $PASSED |
| ❌ Failed | $FAILED |
| ⚠️ Skipped | $SKIPPED |
| **Total** | **$TOTAL** |
EOF
)

# Create top badges (for header section)
TOP_BADGES=$(cat <<EOF
[![License](https://img.shields.io/badge/license-Historical-blue.svg)](LICENSE)
[![Build Status](https://img.shields.io/badge/build-experimental-yellow.svg)]()
[![Tests](https://img.shields.io/badge/tests-$PASSED%2F$TOTAL%20passing-$BADGE_COLOR)](tests/)
[![Coverage](https://img.shields.io/badge/coverage-$PERCENT%25-$BADGE_COLOR)](tests/test_results.txt)
EOF
)

# Update top badges (lines 3-6)
if grep -q "^\[\!\[Tests\]" "$README_FILE"; then
    # Update existing top badges - replace lines 3-6
    perl -i -pe 'BEGIN{undef $/;} s/\[\!\[License\].*?\n\[\!\[Build Status\].*?\n\[\!\[Tests\].*?\n\[\!\[Coverage\].*?\n/'"$(echo "$TOP_BADGES" | sed 's/[\/&]/\\&/g')"'\n/smg' "$README_FILE"
    echo -e "${GREEN}✓ Updated top badges in README.md${NC}"
else
    # Insert top badges after Build Status badge
    sed -i '/^\[\!\[Build Status\]/a\'"$(echo "$TOP_BADGES" | grep -A1 'Tests' | sed 's/$/\\n/' | tr -d '\n')" "$README_FILE"
    echo -e "${GREEN}✓ Added top badges to README.md${NC}"
fi

# Update test results section (detailed table)
if grep -q "### Test Results (Last Run:" "$README_FILE"; then
    # Update existing section
    # Use perl for multi-line replacement
    perl -i -pe 'BEGIN{undef $/;} s/### Test Results \(Last Run:.*?\n\n(?:\|[^\n]*\n)+/'"$(echo "$TEST_RESULTS" | sed 's/[\/&]/\\&/g')"'\n\n/smg' "$README_FILE"
    echo -e "${GREEN}✓ Updated test results table in README.md${NC}"
else
    # Find the "### Running Tests" section and insert after closing ```
    if grep -q "### Running Tests" "$README_FILE"; then
        # Insert after the code block that ends with ```
        sed -i '/^```$/a\\n'"$(echo "$TEST_RESULTS" | sed 's/$/\\n/' | tr -d '\n')" "$README_FILE"
        echo -e "${GREEN}✓ Added test results table to README.md${NC}"
    else
        echo "Warning: Could not find '### Running Tests' section in README.md"
        echo "Test results not added automatically."
        exit 1
    fi
fi

echo ""
echo "Test Summary:"
echo "  Total:   $TOTAL"
echo "  Passed:  $PASSED ($PERCENT%)"
echo "  Failed:  $FAILED"
echo "  Skipped: $SKIPPED"
echo ""
echo -e "${GREEN}README.md has been updated with latest test results${NC}"
echo "Remember to commit the changes:"
echo "  git add README.md"
echo "  git commit -m 'chore: Update test results'"
