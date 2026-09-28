#!/bin/bash
# Generate shields.io endpoint JSON for dynamic badges

# Badge files are written into this script's own folder, not the caller's cwd
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

PASS=$1
TOTAL=$2
FAIL=$3
COVERAGE=${4:-0}

# Prevent division by zero
if [ $TOTAL -eq 0 ]; then
    TOTAL=1
    PASS=0
fi

# Calculate percentage and color
PASS_PERCENT=$((PASS * 100 / TOTAL))

if [ $PASS_PERCENT -eq 100 ]; then
    COLOR="brightgreen"
elif [ $PASS_PERCENT -ge 90 ]; then
    COLOR="green"
elif [ $PASS_PERCENT -ge 70 ]; then
    COLOR="yellow"
elif [ $PASS_PERCENT -ge 50 ]; then
    COLOR="orange"
else
    COLOR="red"
fi

# Generate shields.io endpoint JSON
cat > "$SCRIPT_DIR/test-badge.json" << EOF
{
  "schemaVersion": 1,
  "label": "tests",
  "message": "$PASS/$TOTAL passing",
  "color": "$COLOR"
}
EOF

# Generate coverage badge (if coverage data available)
if [ $COVERAGE -gt 0 ]; then
    if [ $COVERAGE -ge 90 ]; then
        COV_COLOR="brightgreen"
    elif [ $COVERAGE -ge 70 ]; then
        COV_COLOR="green"
    elif [ $COVERAGE -ge 50 ]; then
        COV_COLOR="yellow"
    else
        COV_COLOR="red"
    fi
    
    cat > "$SCRIPT_DIR/coverage-badge.json" << EOF
{
  "schemaVersion": 1,
  "label": "coverage",
  "message": "${COVERAGE}%",
  "color": "$COV_COLOR"
}
EOF
fi

echo "Badge JSON files generated successfully"
echo "  - test-badge.json: $PASS/$TOTAL passing ($COLOR)"
if [ $COVERAGE -gt 0 ]; then
    echo "  - coverage-badge.json: ${COVERAGE}% ($COV_COLOR)"
fi

