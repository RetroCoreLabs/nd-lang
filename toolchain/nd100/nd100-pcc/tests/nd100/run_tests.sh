#!/bin/sh
#
# Run ND100 compiler output tests.
#
# Each test consists of:
#   <name>.c         - C source file
#   <name>.expected  - expected assembly output
#   <name>.flags     - optional file with extra ccom flags (one line)
#   <name>.xfail     - optional, marks expected compile failure
#   <name>.rc        - optional, expected exit code for run level (default: 0)
#   <name>.preprocess - optional, run cpp before ccom
#   <name>.linklibs  - optional, extra linker flags for run level (e.g. -L path -lc)
#   <name>.input     - optional, stdin for emulator (default: /dev/null)
#
# Default flags: -xuchar
#
# Testing levels:
#   compile  - compare assembly output against .expected (default)
#   assemble - also assemble to a.out
#   run      - also run on nd100x emulator
#
# Usage:
#   ./run_tests.sh [options] [testname ...]
#
# Options:
#   --level=compile|assemble|run   Set testing level (default: compile)
#   --verbose                      Show diff output on failure
#   --quiet                        Only show summary
#   --no-compare                   Skip .expected comparison, go straight to
#                                  assemble/run (useful during development)
#   --valgrind                     Run ccom under valgrind --leak-check=full
#   --valgrind-as                  Run assembler under valgrind --leak-check=full
#
# Environment variables:
#   CCOM  - path to ccom binary
#   AS    - path to nd100 assembler
#   LD    - path to nd100 linker
#   EMU   - path to nd100x emulator
#

CCOM="${CCOM:-../../cc/ccom/nd100-nd-bsd-ccom}"
CC2="${CC2:-../../cc/ccom/nd100-nd-bsd-cc2}"
CPP="${CPP:-../../cc/cpp/nd100-nd-bsd-cpp}"
AS="${AS:-$HOME/repos/norsk_data/nd100-as/nd100-as}"
LD="${LD:-$HOME/repos/nd100-tools/nd100-ld/nd100-ld}"
EMU="${EMU:-$HOME/repos/nd100x/build/bin/nd100x}"

LEVEL="compile"
VERBOSE=1
QUIET=0
NO_COMPARE=0
USE_VALGRIND=0
USE_VALGRIND_AS=0
VALGRIND="valgrind --leak-check=full --errors-for-leak-kinds=definite"
VG_ERRORS=0

PASS=0
FAIL=0
XFAIL=0
XPASS=0
SKIP=0
ERRORS=""
SCRIPTDIR="$(cd "$(dirname "$0")" && pwd)"

# Parse options
while [ $# -gt 0 ]; do
	case "$1" in
	--level=*)
		LEVEL="${1#--level=}"
		shift
		;;
	--verbose)
		VERBOSE=1
		shift
		;;
	--quiet)
		QUIET=1
		VERBOSE=0
		shift
		;;
	--no-compare)
		NO_COMPARE=1
		shift
		;;
	--valgrind)
		USE_VALGRIND=1
		shift
		;;
	--valgrind-as)
		USE_VALGRIND_AS=1
		shift
		;;
	-*)
		echo "Unknown option: $1" >&2
		exit 1
		;;
	*)
		break
		;;
	esac
done

cd "$SCRIPTDIR"

if [ ! -x "$CCOM" ]; then
	echo "ERROR: ccom not found at $CCOM"
	echo "Build first with: make"
	exit 1
fi

if [ "$LEVEL" = "assemble" ] || [ "$LEVEL" = "run" ]; then
	if [ ! -x "$AS" ]; then
		echo "WARNING: assembler not found at $AS"
		echo "Assemble/run level tests will be skipped."
		echo ""
	fi
fi

if [ "$LEVEL" = "run" ]; then
	if [ ! -x "$LD" ]; then
		echo "WARNING: linker not found at $LD"
		echo "Run level tests will be skipped."
		echo ""
	fi
	if [ ! -x "$EMU" ]; then
		echo "WARNING: emulator not found at $EMU"
		echo "Run level tests will be skipped."
		echo ""
	fi
fi

# Build test list
if [ $# -gt 0 ]; then
	TESTS="$@"
else
	TESTS=""
	for f in *.c; do
		[ -f "$f" ] && TESTS="$TESTS ${f%.c}"
	done
fi

TMPDIR=$(mktemp -d)
trap "rm -rf $TMPDIR" EXIT

# Pre-assemble runtime library objects for run-level tests
RT_OBJS=""
if [ "$LEVEL" = "run" ] && [ -x "$AS" ] && [ -x "$LD" ]; then
	RTDIR="$SCRIPTDIR/../../lib/nd100"
	RT_FAIL=0
	for rt in crt0 csav cret __lsh __rsh __ursh __llsh __lrsh __lursh cptr_sub cptr_add cptr_norm __lmul __ldiv __lrem; do
		$AS -u -o "$TMPDIR/${rt}.o" "$RTDIR/${rt}.s" 2>"$TMPDIR/rt_stderr"
		if [ $? -ne 0 ]; then
			echo "ERROR: failed to assemble runtime ${rt}.s"
			cat "$TMPDIR/rt_stderr"
			RT_FAIL=1
		fi
		RT_OBJS="$RT_OBJS $TMPDIR/${rt}.o"
	done
	if [ $RT_FAIL -ne 0 ]; then
		echo "Cannot continue: runtime assembly failed"
		exit 1
	fi
fi

for t in $TESTS; do
	if [ ! -f "${t}.c" ]; then
		SKIP=$((SKIP + 1))
		[ $QUIET -eq 0 ] && echo "SKIP  ${t} (no source file)"
		continue
	fi
	IS_XFAIL=0
	XFAIL_REASON=""
	if [ -f "${t}.xfail" ]; then
		IS_XFAIL=1
		XFAIL_REASON="$(cat "${t}.xfail")"
	fi

	IS_COMPILE_FAIL=0
	if [ -f "${t}.compile_fail" ]; then
		IS_COMPILE_FAIL=1
	fi

	if [ ! -f "${t}.expected" ] && [ $IS_XFAIL -eq 0 ] && \
	    [ $IS_COMPILE_FAIL -eq 0 ]; then
		SKIP=$((SKIP + 1))
		[ $QUIET -eq 0 ] && echo "SKIP  ${t} (no expected output)"
		continue
	fi

	if [ -f "${t}.flags" ]; then
		FLAGS="$(cat "${t}.flags")"
	else
		FLAGS="-xuchar"
	fi

	# Preprocess if .preprocess marker exists
	CCOM_INPUT="${t}.c"
	if [ -f "${t}.preprocess" ]; then
		CPP_FLAGS=""
		if [ -s "${t}.preprocess" ]; then
			CPP_FLAGS="$(cat "${t}.preprocess")"
		fi
		$CPP $CPP_FLAGS "${t}.c" 2>"$TMPDIR/cpp_stderr" \
			> "$TMPDIR/${t}.i"
		if [ $? -ne 0 ]; then
			FAIL=$((FAIL + 1))
			ERRORS="${ERRORS} ${t}"
			echo "FAIL  ${t} (preprocess error)"
			if [ $VERBOSE -eq 1 ]; then
				cat "$TMPDIR/cpp_stderr" | head -5
			fi
			continue
		fi
		CCOM_INPUT="$TMPDIR/${t}.i"
	fi

	# Compile level: run ccom, then pipe through cc2
	if [ $USE_VALGRIND -eq 1 ]; then
		$VALGRIND --log-file="$TMPDIR/vg_ccom" $CCOM $FLAGS "$CCOM_INPUT" >"$TMPDIR/ccom_out" 2>"$TMPDIR/stderr"
		COMPILE_RC=$?
		VG_RC=0
		if grep -q "ERROR SUMMARY: [^0]" "$TMPDIR/vg_ccom" 2>/dev/null; then
			VG_RC=1
		fi
		if [ $VG_RC -eq 1 ]; then
			VG_ERRORS=$((VG_ERRORS + 1))
			echo "VLEAK ${t} (valgrind found memory errors in ccom)"
			if [ $VERBOSE -eq 1 ]; then
				grep -E "==" "$TMPDIR/vg_ccom" | tail -20
			fi
		fi
	else
		$CCOM $FLAGS "$CCOM_INPUT" >"$TMPDIR/ccom_out" 2>"$TMPDIR/stderr"
		COMPILE_RC=$?
	fi

	# Pipe through cc2 peephole optimizer if compile succeeded
	if [ $COMPILE_RC -eq 0 ] && [ -s "$TMPDIR/ccom_out" ]; then
		ACTUAL="$($CC2 < "$TMPDIR/ccom_out" 2>"$TMPDIR/cc2err")"
		if [ $? -ne 0 ]; then
			FAIL=$((FAIL + 1))
			ERRORS="${ERRORS} ${t}"
			echo "FAIL  ${t} (cc2 error)"
			if [ $VERBOSE -eq 1 ]; then
				cat "$TMPDIR/cc2err" | head -5
			fi
			continue
		fi
	else
		ACTUAL=""
	fi

	# Compile-fail test: compile MUST fail (negative test for diagnostics).
	if [ $IS_COMPILE_FAIL -eq 1 ]; then
		if [ $COMPILE_RC -ne 0 ]; then
			PASS=$((PASS + 1))
			[ $QUIET -eq 0 ] && echo "PASS  ${t} (compile failed as expected)"
		else
			FAIL=$((FAIL + 1))
			ERRORS="${ERRORS} ${t}"
			echo "FAIL  ${t} (expected compile failure but it succeeded)"
		fi
		continue
	fi

	if [ $IS_XFAIL -eq 1 ]; then
		if [ $COMPILE_RC -ne 0 ] || [ -z "$ACTUAL" ]; then
			XFAIL=$((XFAIL + 1))
			[ $QUIET -eq 0 ] && echo "XFAIL ${t} (${XFAIL_REASON})"
			continue
		fi
		# Check if output matches expected (if .expected exists)
		if [ -f "${t}.expected" ]; then
			EXPECTED="$(cat "${t}.expected")"
			if [ "$ACTUAL" != "$EXPECTED" ]; then
				XFAIL=$((XFAIL + 1))
				[ $QUIET -eq 0 ] && echo "XFAIL ${t} (${XFAIL_REASON})"
				continue
			fi
		fi
		# Unexpected pass
		XPASS=$((XPASS + 1))
		echo "XPASS ${t} (expected failure but passed!)"
		continue
	fi

	# Not XFAIL - check for compile failure
	if [ $COMPILE_RC -ne 0 ]; then
		FAIL=$((FAIL + 1))
		ERRORS="${ERRORS} ${t}"
		echo "FAIL  ${t} (compile error)"
		if [ $VERBOSE -eq 1 ]; then
			cat "$TMPDIR/stderr" | head -5
		fi
		continue
	fi

	if [ $NO_COMPARE -eq 0 ]; then
		EXPECTED="$(cat "${t}.expected")"
		if [ "$ACTUAL" != "$EXPECTED" ]; then
			FAIL=$((FAIL + 1))
			ERRORS="${ERRORS} ${t}"
			echo "FAIL  ${t}"
			if [ $VERBOSE -eq 1 ]; then
				diff -u "${t}.expected" - <<EOF
$ACTUAL
EOF
			fi
			continue
		fi
	fi

	# Compile passed
	if [ "$LEVEL" = "compile" ]; then
		PASS=$((PASS + 1))
		[ $QUIET -eq 0 ] && echo "PASS  ${t}"
		continue
	fi

	# Assemble level
	if [ ! -x "$AS" ]; then
		SKIP=$((SKIP + 1))
		[ $QUIET -eq 0 ] && echo "SKIP  ${t} (no assembler)"
		continue
	fi

	printf '%s\n' "$ACTUAL" > "$TMPDIR/${t}.s"
	AS_INPUT="$TMPDIR/${t}.s"
	if [ $USE_VALGRIND_AS -eq 1 ]; then
		$VALGRIND --log-file="$TMPDIR/vg_as" $AS -u -o "$TMPDIR/${t}.o" "$AS_INPUT" 2>"$TMPDIR/as_stderr"
		AS_RC=$?
		VG_RC=0
		if grep -q "ERROR SUMMARY: [^0]" "$TMPDIR/vg_as" 2>/dev/null; then
			VG_RC=1
		fi
		if [ $VG_RC -eq 1 ]; then
			VG_ERRORS=$((VG_ERRORS + 1))
			echo "VLEAK ${t} (valgrind found memory errors in assembler)"
			if [ $VERBOSE -eq 1 ]; then
				grep -E "==" "$TMPDIR/vg_as" | tail -20
			fi
		fi
	else
		$AS -u -o "$TMPDIR/${t}.o" "$AS_INPUT" 2>"$TMPDIR/as_stderr"
		AS_RC=$?
	fi

	if [ $AS_RC -ne 0 ]; then
		FAIL=$((FAIL + 1))
		ERRORS="${ERRORS} ${t}"
		echo "FAIL  ${t} (assemble error)"
		if [ $VERBOSE -eq 1 ]; then
			cat "$TMPDIR/as_stderr" | head -5
		fi
		continue
	fi

	if [ "$LEVEL" = "assemble" ]; then
		PASS=$((PASS + 1))
		[ $QUIET -eq 0 ] && echo "PASS  ${t}"
		continue
	fi

	# Run level: link test object with runtime, then execute
	if [ ! -x "$LD" ]; then
		SKIP=$((SKIP + 1))
		[ $QUIET -eq 0 ] && echo "SKIP  ${t} (no linker)"
		continue
	fi
	if [ ! -x "$EMU" ]; then
		SKIP=$((SKIP + 1))
		[ $QUIET -eq 0 ] && echo "SKIP  ${t} (no emulator)"
		continue
	fi

	EXTRA_LIBS=""
	if [ -f "${t}.linklibs" ]; then
		# .linklibs name files as toolchain/nd100/<tool>/...; TOOLCHAIN_DIR is the folder that
		# holds nd100-pcc and its sibling tools (nd100-tools): three levels up from here unless
		# set. In the source tree that is toolchain/nd100, in a build the work folder. The whole
		# prefix "toolchain/nd100/" is replaced, so the folder's own name does not matter.
		EXTRA_LIBS="$(sed "s#toolchain/nd100/#${TOOLCHAIN_DIR:-$(cd ../../.. && pwd)}/#g" "${t}.linklibs")"
	fi

	$LD -o "$TMPDIR/${t}.out" $RT_OBJS "$TMPDIR/${t}.o" $EXTRA_LIBS 2>"$TMPDIR/ld_stderr"
	LD_RC=$?
	if [ $LD_RC -ne 0 ]; then
		FAIL=$((FAIL + 1))
		ERRORS="${ERRORS} ${t}"
		echo "FAIL  ${t} (link error)"
		if [ $VERBOSE -eq 1 ]; then
			cat "$TMPDIR/ld_stderr" | head -5
		fi
		continue
	fi

	EMU_INPUT="/dev/null"
	if [ -f "${t}.input" ]; then
		EMU_INPUT="${t}.input"
	fi

	timeout 10 $EMU -b aout -i "$TMPDIR/${t}.out" < "$EMU_INPUT" > "$TMPDIR/emu_out" 2>&1
	EMU_RC=$?

	# Expected exit code: from .rc file, or 0 if none
	if [ -f "${t}.rc" ]; then
		EXPECT_RC="$(cat "${t}.rc")"
	else
		EXPECT_RC=0
	fi

	if [ $EMU_RC -ne $EXPECT_RC ]; then
		FAIL=$((FAIL + 1))
		ERRORS="${ERRORS} ${t}"
		echo "FAIL  ${t} (exit code $EMU_RC, expected $EXPECT_RC)"
		continue
	fi

	PASS=$((PASS + 1))
	[ $QUIET -eq 0 ] && echo "PASS  ${t}"
done

echo ""
TOTAL=$((PASS + FAIL + XFAIL + XPASS + SKIP))
echo "Results: $PASS passed, $FAIL failed, $XFAIL xfail, $XPASS xpass, $SKIP skipped (total: $TOTAL)"
if [ $VG_ERRORS -gt 0 ]; then
	echo "Valgrind: $VG_ERRORS tests had memory errors"
fi
if [ $XPASS -gt 0 ]; then
	echo "Note: $XPASS tests unexpectedly passed (XPASS)"
fi
if [ $FAIL -gt 0 ]; then
	echo "Failed:${ERRORS}"
	exit 1
fi
exit 0
