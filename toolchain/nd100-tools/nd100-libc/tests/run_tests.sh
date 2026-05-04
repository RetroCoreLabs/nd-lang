#!/bin/sh
# run_tests.sh - Run ND-100 libc tests
#
# Usage: ./run_tests.sh [options] [test_name]
#   -i    Also run each test as 0411 (split I/D)
#   -I    Only run split I/D (0411) tests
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

CRT_OBJS="$BUILDDIR/crt/crt0.o $BUILDDIR/crt/crt0_helper.o $BUILDDIR/crt/csav.o $BUILDDIR/crt/cret.o"
CRT_OBJS="$CRT_OBJS $BUILDDIR/crt/__lsh.o $BUILDDIR/crt/__rsh.o $BUILDDIR/crt/__ursh.o"
CRT_OBJS="$CRT_OBJS $BUILDDIR/crt/cptr_add.o $BUILDDIR/crt/cptr_sub.o"

PASS=0
FAIL=0
SKIP=0

# Tests that expect a halt (non-zero exit) instead of normal exit
EXPECT_HALT="test_stack_overflow"

# Parse options
RUN_0407=1
RUN_0411=0
while [ "${1:-}" = "-i" ] || [ "${1:-}" = "-I" ]; do
	case "$1" in
		-i) RUN_0411=1 ;;
		-I) RUN_0411=1; RUN_0407=0 ;;
	esac
	shift
done

# Compile a test source to .o (shared between 0407 and 0411 runs)
compile_test() {
	name="$1"
	src="$SCRIPTDIR/${name}.c"

	if [ ! -f "$src" ]; then
		return 1
	fi

	# Preprocess
	$CPP $CPPFLAGS "$src" "$BUILDDIR/${name}.i" 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (preprocess error)"
		FAIL=$((FAIL + 1))
		return 1
	fi

	# Compile (ccom reads .i, outputs asm to stdout)
	$CC $CFLAGS "$BUILDDIR/${name}.i" | sed '/^[[:space:]]*\.file/d' > "$BUILDDIR/${name}.s" 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (compile error)"
		FAIL=$((FAIL + 1))
		return 1
	fi

	# Assemble
	$AS $ASFLAGS -o "$BUILDDIR/${name}.o" "$BUILDDIR/${name}.s" 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $name (assemble error)"
		FAIL=$((FAIL + 1))
		return 1
	fi

	return 0
}

# Link and run a test in the specified mode
# Usage: link_and_run name mode
#   mode: "0407" or "0411"
link_and_run() {
	name="$1"
	mode="$2"

	if [ "$mode" = "0411" ]; then
		suffix="_splitid"
		ldflags="-i"
		label="$name [0411]"
		# Split I/D: use crt0_splitid (sets up MMU page tables)
		crt_objs="$BUILDDIR/crt/crt0_splitid.o $BUILDDIR/crt/crt0_helper.o"
		crt_objs="$crt_objs $BUILDDIR/crt/csav.o $BUILDDIR/crt/cret.o"
		crt_objs="$crt_objs $BUILDDIR/crt/__lsh.o $BUILDDIR/crt/__rsh.o $BUILDDIR/crt/__ursh.o"
		crt_objs="$crt_objs $BUILDDIR/crt/cptr_add.o $BUILDDIR/crt/cptr_sub.o"
	else
		suffix=""
		ldflags=""
		label="$name"
		crt_objs="$CRT_OBJS"
	fi

	# Link
	$LD $ldflags -o "$BUILDDIR/${name}${suffix}.out" \
		$crt_objs "$BUILDDIR/${name}.o" \
		-L "$LIBDIR" -lc 2>/dev/null
	if [ $? -ne 0 ]; then
		echo "FAIL  $label (link error)"
		FAIL=$((FAIL + 1))
		return
	fi

	# Run
	echo "=== $label ==="
	timeout 10 $EMU -b aout -i "$BUILDDIR/${name}${suffix}.out" < /dev/null
	rc=$?
	echo ""

	# Tests listed in EXPECT_HALT expect non-zero exit (csav halt).
	# Zero exit means the overflow check didn't fire = regression.
	case " $EXPECT_HALT " in
	*" $name "*)
		if [ $rc -ne 0 ]; then
			echo "PASS  $label (halt detected)"
			PASS=$((PASS + 1))
		else
			echo "FAIL  $label (expected halt, got exit 0)"
			FAIL=$((FAIL + 1))
		fi
		;;
	*)
		if [ $rc -eq 0 ]; then
			echo "PASS  $label"
			PASS=$((PASS + 1))
		else
			echo "FAIL  $label (exit code $rc)"
			FAIL=$((FAIL + 1))
		fi
		;;
	esac
}

# Run a test in configured modes (0407 and/or 0411)
run_test() {
	name="$1"
	src="$SCRIPTDIR/${name}.c"

	if [ ! -f "$src" ]; then
		echo "SKIP  $name (source not found)"
		SKIP=$((SKIP + 1))
		return
	fi

	compile_test "$name" || return

	if [ $RUN_0407 -eq 1 ]; then
		link_and_run "$name" "0407"
	fi
	if [ $RUN_0411 -eq 1 ]; then
		link_and_run "$name" "0411"
	fi
}

# Build library first
echo "Building library..."
(cd "$PROJDIR" && make) || { echo "Build failed"; exit 1; }
echo ""

if [ $RUN_0407 -eq 1 ] && [ $RUN_0411 -eq 1 ]; then
	echo "Running tests in both 0407 and 0411 (split I/D) modes"
elif [ $RUN_0411 -eq 1 ]; then
	echo "Running tests in 0411 (split I/D) mode only"
else
	echo "Running tests in 0407 mode (use -i for split I/D)"
fi
echo ""

# Run tests
if [ -n "${1:-}" ]; then
	run_test "$1"
else
	for src in "$SCRIPTDIR"/test_*.c; do
		name="$(basename "$src" .c)"
		run_test "$name"
	done
fi

echo ""
echo "Results: $PASS passed, $FAIL failed, $SKIP skipped"
[ $FAIL -eq 0 ] || exit 1
