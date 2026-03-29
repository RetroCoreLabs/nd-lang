#!/bin/bash
# test_helpers.sh - Shared validation functions for nd100-ld test suite
#
# Source this from run_tests.sh:
#   source ./test_helpers.sh
#
# Uses nd100-dump for binary content validation.

# Paths to tools
AS=${AS:-toolchain/nd100-as/as}
LD=${LD:-../nd100-ld}
NDUMP=${NDUMP:-../../nd100-dump/nd100-dump}

# Path to nd100-libc CRT objects (built via make in nd100-libc/)
CRT_DIR=${CRT_DIR:-../../nd100-libc/build/crt}

# Test counters
PASS=0
FAIL=0
SKIP=0
TEST_NUM=0

# Temp directory for test outputs
TMPDIR=""

# --- Setup/Teardown ---

setup_tmpdir() {
    TMPDIR=$(mktemp -d /tmp/nd100-ld-test.XXXXXX)
}

cleanup_tmpdir() {
    if [ -n "$TMPDIR" ] && [ -d "$TMPDIR" ]; then
        rm -rf "$TMPDIR"
    fi
}

# --- Result reporting ---

pass() {
    PASS=$((PASS + 1))
    TEST_NUM=$((TEST_NUM + 1))
    printf "  PASS %3d: %s\n" "$TEST_NUM" "$1"
}

fail() {
    FAIL=$((FAIL + 1))
    TEST_NUM=$((TEST_NUM + 1))
    printf "  FAIL %3d: %s\n" "$TEST_NUM" "$1"
    if [ -n "${2:-}" ]; then
        echo "           $2"
    fi
}

skip_test() {
    SKIP=$((SKIP + 1))
    TEST_NUM=$((TEST_NUM + 1))
    printf "  SKIP %3d: %s\n" "$TEST_NUM" "$1"
}

report_results() {
    echo
    echo "=== Results: $PASS passed, $FAIL failed, $SKIP skipped ==="
    if [ $FAIL -gt 0 ]; then
        return 1
    fi
    return 0
}

# --- Assembly and linking wrappers ---

# Assemble a source file.
# Usage: assemble src.s out.o [extra_flags...]
# Returns: 0 on success, 1 on failure
assemble() {
    local src=$1
    local out=$2
    shift 2
    $AS "$@" -o "$out" "$src" 2>/dev/null
}

# Link and expect success.
# Usage: link_ok out.out [linker_args...]
# Returns: 0 on success, 1 on failure
link_ok() {
    local out=$1
    shift
    $LD -o "$out" "$@" 2>/dev/null
    return $?
}

# Link and expect failure. Captures stderr.
# Usage: link_fail out.out [linker_args...]
# Sets LINK_STDERR to the captured stderr.
# Returns: 0 if linker failed (as expected), 1 if it succeeded
link_fail() {
    local out=$1
    shift
    local stderr_file="$TMPDIR/_link_stderr.tmp"
    $LD -o "$out" "$@" 2>"$stderr_file"
    local rc=$?
    LINK_STDERR=$(cat "$stderr_file")
    if [ $rc -ne 0 ]; then
        return 0
    else
        return 1
    fi
}

# --- Header field extraction (via nd100-dump -h) ---

# Get a header field value from an a.out16 file.
# Usage: get_header file field
# Fields: a_text, a_data, a_bss (return decimal word count)
#         a_entry (return 7-digit octal string)
#         a_entry_hex (return 4-digit hex string)
#         a_flag (return decimal value)
#         a_syms (return decimal word count)
get_header() {
    local file=$1
    local field=$2
    local dump_out
    dump_out=$($NDUMP -h "$file" 2>/dev/null)

    case "$field" in
        a_text|a_data|a_bss|a_zp)
            echo "$dump_out" | grep "  $field " | \
                sed 's/.*= *\([0-9][0-9]*\) words.*/\1/'
            ;;
        a_syms)
            echo "$dump_out" | grep "  a_syms " | \
                sed 's/.*= *\([0-9][0-9]*\) words.*/\1/'
            ;;
        a_entry)
            echo "$dump_out" | grep "  a_entry" | \
                sed 's/.*= \([0-7]*\) .*/\1/'
            ;;
        a_entry_hex)
            echo "$dump_out" | grep "  a_entry" | \
                sed 's/.*(0x\([0-9A-Fa-f]*\)).*/\1/'
            ;;
        a_flag)
            echo "$dump_out" | grep "  a_flag " | \
                sed 's/.*= *\([0-9][0-9]*\) .*/\1/'
            ;;
        nsyms)
            # Extract number of symbols from a_syms line
            echo "$dump_out" | grep "  a_syms " | \
                sed 's/.*, \([0-9]*\) symbols.*/\1/'
            ;;
    esac
}

# --- Section word extraction (via nd100-dump -x) ---

# Get a word's hex value from the section dump.
# Usage: get_section_word file section addr
#   section: "TEXT" or "DATA"
#   addr: 6-digit octal address (e.g., "000002")
# Returns: 4-digit hex value (e.g., "C080")
get_section_word() {
    local file=$1
    local section=$2
    local addr=$3
    $NDUMP -x "$file" 2>/dev/null | awk -v sec="$section" -v addr="$addr" '
        /section:/ {
            in_sec = (index($0, sec " section") > 0)
            next
        }
        in_sec && NF >= 3 && $1 == addr {
            print $3
            exit
        }
    '
}

get_text_word() { get_section_word "$1" "TEXT" "$2"; }
get_data_word() { get_section_word "$1" "DATA" "$2"; }

# --- Raw binary extraction (for 0411 files nd100-dump can't read) ---

# Get the magic number from a binary file (octal).
# Usage: get_magic file
get_magic() {
    local file=$1
    od -A n -t o2 -N 2 "$file" | tr -d ' '
}

# Get a header field from the raw binary (16-bit LE words).
# Usage: get_raw_header file field_index
#   field_index: 0=magic, 1=text, 2=data, 3=bss, 4=syms, 5=entry
get_raw_header_word() {
    local file=$1
    local idx=$2
    dd if="$file" bs=2 skip="$idx" count=1 2>/dev/null | od -A n -t u2 | tr -d ' '
}

# Get a data word from a raw a.out binary by index.
# Computes file offset from header fields (handles padded text for 0411).
# Usage: get_raw_data_word file word_index
# Returns: 4-digit uppercase hex value
get_raw_data_word() {
    local file=$1
    local idx=$2
    local a_text
    a_text=$(get_raw_header_word "$file" 1)
    # Data starts at: header(8 words) + text(a_text words)
    local skip=$((8 + a_text + idx))
    dd if="$file" bs=2 skip="$skip" count=1 2>/dev/null | od -A n -t x2 | tr -d ' ' | tr 'a-f' 'A-F'
}

# --- Symbol table checks (via nd100-dump -s) ---

# Check if a symbol exists in the output file.
# Usage: check_symbol file name [type_pattern]
#   type_pattern: grep pattern for TypeName column (e.g., "TEXT|EXT")
# Returns: 0 if found, 1 if not
check_symbol() {
    local file=$1
    local name=$2
    local type_pattern=${3:-}
    local line
    # Match symbol name as last field on the line
    line=$($NDUMP -s "$file" 2>/dev/null | awk -v name="$name" 'NF >= 5 && $NF == name')
    if [ -z "$line" ]; then
        return 1
    fi
    if [ -n "$type_pattern" ]; then
        echo "$line" | grep -q "$type_pattern"
        return $?
    fi
    return 0
}

# Check that a symbol does NOT exist.
check_no_symbol() {
    local file=$1
    local name=$2
    ! check_symbol "$file" "$name"
}

# Get a symbol's value (7-digit octal).
# Usage: get_symbol_value file name
get_symbol_value() {
    local file=$1
    local name=$2
    $NDUMP -s "$file" 2>/dev/null | awk -v name="$name" 'NF >= 5 && $NF == name { print $2; exit }'
}

# Count symbols in the output file.
count_symbols() {
    local file=$1
    local count
    count=$($NDUMP -h "$file" 2>/dev/null | grep "a_syms" | \
        sed 's/.*, \([0-9]*\) symbols.*/\1/')
    echo "${count:-0}"
}

# --- Relocation checks (via nd100-dump -r) ---

# Check that text relocations have no relocated words (final executable).
check_no_text_relocs() {
    local file=$1
    $NDUMP -r "$file" 2>/dev/null | \
        sed -n '/Text relocations/,/Data relocations\|^$/p' | \
        grep -q "(no relocatable words)"
}

# Check that data relocations have no relocated words.
check_no_data_relocs() {
    local file=$1
    $NDUMP -r "$file" 2>/dev/null | \
        sed -n '/Data relocations/,/^$/p' | \
        grep -q "(no relocatable words)\|(none)"
}

# Check that the output has relocation entries (for -r output).
check_has_relocs() {
    local file=$1
    $NDUMP -r "$file" 2>/dev/null | grep -q "Total:"
}

# --- Map file checks ---

# Check if map file contains a pattern.
check_map_contains() {
    local mapfile=$1
    local pattern=$2
    grep -q "$pattern" "$mapfile" 2>/dev/null
}

# Check symbol at specific address in map.
check_map_symbol() {
    local mapfile=$1
    local addr=$2
    local name=$3
    grep "$addr" "$mapfile" 2>/dev/null | grep -q "$name"
}
