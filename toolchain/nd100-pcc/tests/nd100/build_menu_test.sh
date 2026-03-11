#!/bin/sh
#
# Build and run the menu_test program on the ND-100 emulator.
#
# Usage:
#   ./build_menu_test.sh           - build and run with input file
#   ./build_menu_test.sh -i        - build and run interactively
#   ./build_menu_test.sh -c        - compile only (check assembly)
#   ./build_menu_test.sh -k        - build and save menu_test.out for manual run
#

SCRIPTDIR="$(cd "$(dirname "$0")" && pwd)"
PCCDIR="$SCRIPTDIR/../.."

CPP="$PCCDIR/cc/cpp/nd100-nd-bsd-cpp"
CCOM="$PCCDIR/cc/ccom/nd100-nd-bsd-ccom"
CC2="$PCCDIR/cc/ccom/nd100-nd-bsd-cc2"
AS="$HOME/repos/norsk_data/nd100-as/nd100-as"
LD="$HOME/repos/nd100-tools/nd100-ld/nd100-ld"
EMU="$HOME/repos/nd100x/build/bin/nd100x"
LIBC="$HOME/repos/nd100-tools/nd100-libc"

TMPDIR=$(mktemp -d)
trap "rm -rf $TMPDIR" EXIT

SRC="$SCRIPTDIR/menu_test.c"
INPUT="$SCRIPTDIR/menu_test.input"

INTERACTIVE=0
COMPILE_ONLY=0
KEEP=0
while [ $# -gt 0 ]; do
	case "$1" in
	-i) INTERACTIVE=1; shift ;;
	-c) COMPILE_ONLY=1; shift ;;
	-k) KEEP=1; shift ;;
	*) echo "Unknown option: $1"; exit 1 ;;
	esac
done

echo "=== Preprocessing ==="
$CPP -I"$LIBC/include" "$SRC" "$TMPDIR/menu_test.i"
if [ $? -ne 0 ]; then
	echo "FAIL: cpp error"
	exit 1
fi
echo "OK"

echo "=== Compiling ==="
$CCOM -xuchar "$TMPDIR/menu_test.i" 2>"$TMPDIR/ccom_err" | sed '/^[[:space:]]*\.file/d' > "$TMPDIR/menu_test_raw.s"
CCOM_RC=$?
if [ $CCOM_RC -ne 0 ]; then
	echo "FAIL: ccom error (exit $CCOM_RC)"
	cat "$TMPDIR/ccom_err"
	exit 1
fi

$CC2 < "$TMPDIR/menu_test_raw.s" > "$TMPDIR/menu_test.s" 2>"$TMPDIR/cc2_err"
if [ $? -ne 0 ]; then
	echo "FAIL: cc2 error"
	cat "$TMPDIR/cc2_err"
	exit 1
fi

LINES=$(wc -l < "$TMPDIR/menu_test.s")
echo "OK ($LINES lines of assembly)"

if [ $COMPILE_ONLY -eq 1 ]; then
	cat "$TMPDIR/menu_test.s"
	exit 0
fi

echo "=== Assembling ==="
$AS -u -o "$TMPDIR/menu_test.o" "$TMPDIR/menu_test.s" 2>"$TMPDIR/as_err"
if [ $? -ne 0 ]; then
	echo "FAIL: assembler error"
	cat "$TMPDIR/as_err"
	exit 1
fi
echo "OK"

echo "=== Linking ==="
$LD -o "$TMPDIR/menu_test.out" \
	"$LIBC/build/crt/crt0.o" \
	"$LIBC/build/crt/csav.o" \
	"$LIBC/build/crt/cret.o" \
	"$LIBC/build/crt/__lsh.o" \
	"$LIBC/build/crt/__rsh.o" \
	"$LIBC/build/crt/__ursh.o" \
	"$LIBC/build/crt/cptr_add.o" \
	"$LIBC/build/crt/cptr_sub.o" \
	"$TMPDIR/menu_test.o" \
	-L "$LIBC/lib" -lc 2>"$TMPDIR/ld_err"
if [ $? -ne 0 ]; then
	echo "FAIL: linker error"
	cat "$TMPDIR/ld_err"
	exit 1
fi
echo "OK"

if [ $KEEP -eq 1 ]; then
	OUTFILE="$SCRIPTDIR/menu_test.out"
	cp "$TMPDIR/menu_test.out" "$OUTFILE"
	echo "Output saved to: $OUTFILE"
	echo ""
	echo "Run interactively with:"
	echo "  $EMU -b aout -i $OUTFILE"
	exit 0
fi

echo "=== Running on ND-100 Emulator ==="
if [ $INTERACTIVE -eq 1 ]; then
	$EMU -b aout -i "$TMPDIR/menu_test.out"
	RC=$?
else
	timeout 30 $EMU -b aout -i "$TMPDIR/menu_test.out" < "$INPUT"
	RC=$?
fi

echo ""
echo "=== Result ==="
echo "Exit code: $RC"
if [ $INTERACTIVE -eq 0 ]; then
	if [ $RC -eq 21 ]; then
		echo "PASS (expected 21 operations)"
	else
		echo "FAIL (expected exit code 21, got $RC)"
		exit 1
	fi
fi
