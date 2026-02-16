#!/bin/sh
# run_tests.sh - Run ND-100 libc tests
#
# Usage: ./run_tests.sh [test_name]
# If no test_name given, runs all tests.

SCRIPTDIR="$(cd "$(dirname "$0")" && pwd)"
PROJDIR="$(dirname "$SCRIPTDIR")"
REPOROOT="$(dirname "$PROJDIR")"

CPP="${CPP:-$HOME/repos/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp}"
CC="${CC:-$HOME/repos/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom}"
AS="${AS:-$HOME/repos/norsk_data/nd100-as/as}"
LD="${LD:-$REPOROOT/nd100-ld/nd100-ld}"
EMU="${EMU:-$HOME/repos/nd100x/build/bin/nd100x}"

BUILDDIR="$PROJDIR/build"
LIBDIR="$PROJDIR/lib"

CPPFLAGS="-I $PROJDIR/include"
CFLAGS="-xuchar"
ASFLAGS="-u"

CRT_OBJS="$BUILDDIR/crt/crt0.o $BUILDDIR/crt/csav.o $BUILDDIR/crt/cret.o"
CRT_OBJS="$CRT_OBJS $BUILDDIR/crt/__lsh.o $BUILDDIR/crt/__rsh.o $BUILDDIR/crt/__ursh.o"
CRT_OBJS="$CRT_OBJS $BUILDDIR/crt/cptr_add.o $BUILDDIR/crt/cptr_sub.o"

PASS=0
FAIL=0

run_test() {
	name="$1"
	src="$SCRIPTDIR/${name}.c"

	if [ ! -f "$src" ]; then
		echo "SKIP  $name (source not found)"
		return
	fi

	# Preprocess
	$CPP $CPPFLAGS "$src" "$BUILDDIR/${name}.i" 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (preprocess error)"
		FAIL=$((FAIL + 1))
		return
	fi

	# Compile (ccom reads .i, outputs asm to stdout)
	$CC $CFLAGS "$BUILDDIR/${name}.i" | sed '/^[[:space:]]*\.file/d' > "$BUILDDIR/${name}.s" 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (compile error)"
		FAIL=$((FAIL + 1))
		return
	fi

	# Assemble
	$AS $ASFLAGS -o "$BUILDDIR/${name}.o" "$BUILDDIR/${name}.s" 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (assemble error)"
		FAIL=$((FAIL + 1))
		return
	fi

	# Link
	$LD -o "$BUILDDIR/${name}.out" \
		$CRT_OBJS "$BUILDDIR/${name}.o" \
		-L "$LIBDIR" -lc 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (link error)"
		FAIL=$((FAIL + 1))
		return
	fi

	# Run
	echo "=== $name ==="
	timeout 10 $EMU -b aout -i "$BUILDDIR/${name}.out" < /dev/null
	rc=$?
	echo ""

	if [ $rc -eq 0 ]; then
		echo "PASS  $name"
		PASS=$((PASS + 1))
	else
		echo "FAIL  $name (exit code $rc)"
		FAIL=$((FAIL + 1))
	fi
}

# Build library first
echo "Building library..."
(cd "$PROJDIR" && make) || { echo "Build failed"; exit 1; }
echo ""

# Run tests
if [ -n "$1" ]; then
	run_test "$1"
else
	for src in "$SCRIPTDIR"/test_*.c; do
		name="$(basename "$src" .c)"
		run_test "$name"
	done
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ] || exit 1
