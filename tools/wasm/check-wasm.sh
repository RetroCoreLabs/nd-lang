#!/usr/bin/env bash
# check-wasm.sh - builds npl, mac and planc as WebAssembly (WASI) programs and checks that they write the same bytes as the
# native programs built from the same tree.
#
#   tools/wasm/check-wasm.sh WASI_SDK_DIR [WORK_DIR]
#
# WASI_SDK_DIR: an unpacked wasi-sdk (checked with wasi-sdk 25.0). WORK_DIR (default /tmp/ndl-wasm-check) holds the two builds
# and the outputs; it is deleted and made again.
#
# Why the WASI SDK and not Emscripten: a stand-alone Emscripten module opens only standard input, output and error
# (system/lib/standalone/standalone.c in Emscripten 4.0.8: __syscall_openat returns -EPERM for every other path), so planc and
# mac, which read and write files, cannot run there. wasi-libc opens files through the folders the host hands the program.
# setjmp/longjmp (the ND-500 back end, src/planc/be-nd500/emit.c) needs -mllvm -wasm-enable-sjlj and -lsetjmp (WebAssembly
# exception handling; node 20 runs it).
#
# What is compared: the native programs are checked against the real compilers by the other gates; this check proves the
# WebAssembly build gives the same answer, so nothing that works only on one host creeps in. It is a regression check between
# two builds of one source, not a check against the real compilers.
#   planc: every .PLNC of tests/oracle and tests/oracle100, for --target 100 and --target 500, the output file and the
#          messages on standard error.
#   mac:   every .mac of tests/npl/probes, the address listing (-L) and the messages.
#   npl:   every .npl of tests/npl/probes, the MAC text and the messages.
# Exit 0: all the same. 1: a difference (the first 20 are printed). 2: a tool is missing. 3: a build failed.
set -u
sdk="${1:-}"
work="${2:-/tmp/ndl-wasm-check}"
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
[ -n "$sdk" ] && [ -f "$sdk/share/cmake/wasi-sdk.cmake" ] || { echo "check-wasm: usage: check-wasm.sh WASI_SDK_DIR [WORK_DIR]" >&2; exit 2; }
command -v node >/dev/null 2>&1 || { echo "check-wasm: node not found" >&2; exit 2; }
command -v cmake >/dev/null 2>&1 || { echo "check-wasm: cmake not found" >&2; exit 2; }

rm -rf "$work"
mkdir -p "$work/files" "$work/out"
targets="planc_driver mac npl"
cmake -S "$root" -B "$work/native" -DCMAKE_BUILD_TYPE=Release >"$work/native.cfg" 2>&1 \
    && cmake --build "$work/native" -j8 --target $targets >"$work/native.log" 2>&1 \
    || { echo "check-wasm: the native build failed, see $work/native.log" >&2; exit 3; }
cmake -S "$root" -B "$work/wasi" -DCMAKE_TOOLCHAIN_FILE="$sdk/share/cmake/wasi-sdk.cmake" -DWASI_SDK_PREFIX="$sdk" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="-mllvm -wasm-enable-sjlj" \
    -DCMAKE_EXE_LINKER_FLAGS="-lsetjmp -Wl,-z,stack-size=4194304" >"$work/wasi.cfg" 2>&1 \
    && cmake --build "$work/wasi" -j8 --target $targets >"$work/wasi.log" 2>&1 \
    || { echo "check-wasm: the WebAssembly build failed, see $work/wasi.log" >&2; exit 3; }

runner="$root/vscode-npl/tests/wasi-run.js"
checks=0
failed=0
# one NAME KIND-FLAGS...: runs the native program and the WebAssembly one on the file $work/files/NAME with the same arguments,
# where @IN is the input and @OUT the output file, and compares the output file, standard output and standard error.
one() {
    local prog="$1" wasm="$2" name="$3"
    shift 3
    local nargs=() wargs=() a
    for a in "$@"; do
        nargs+=("$(printf '%s' "$a" | sed "s#@IN#$work/files/$name#; s#@OUT#$work/out/n.out#")")
        wargs+=("$(printf '%s' "$a" | sed "s#@IN#/work/files/$name#; s#@OUT#/work/out/w.out#")")
    done
    rm -f "$work/out/n.out" "$work/out/w.out"
    (cd "$work/files" && "$prog" "${nargs[@]}" >"$work/out/n.std" 2>"$work/out/n.err" </dev/null)
    echo "rc $?" >>"$work/out/n.std"
    node --no-warnings "$runner" "$wasm" "$work" "${wargs[@]}" >"$work/out/w.std" 2>"$work/out/w.err" </dev/null
    echo "rc $?" >>"$work/out/w.std"
    # the messages name the input by path; the two runs see it under different paths
    sed -i "s#$work/files/#F/#g; s#$work/out/n.out#OUT#g" "$work/out/n.std" "$work/out/n.err"
    sed -i "s#/work/files/#F/#g; s#/work/out/w.out#OUT#g" "$work/out/w.std" "$work/out/w.err"
    checks=$((checks + 1))
    local why=""
    cmp -s "$work/out/n.std" "$work/out/w.std" || why="$why standard-output"
    cmp -s "$work/out/n.err" "$work/out/w.err" || why="$why standard-error"
    if [ -f "$work/out/n.out" ] || [ -f "$work/out/w.out" ]; then
        cmp -s "$work/out/n.out" "$work/out/w.out" 2>/dev/null || why="$why output-file"
    fi
    if [ -n "$why" ]; then
        failed=$((failed + 1))
        [ "$failed" -le 20 ] && echo "DIFF $(basename "$prog") $name $*:$why"
    fi
}

for f in "$root"/tests/oracle/*.PLNC "$root"/tests/oracle100/*.PLNC; do
    [ -f "$f" ] || continue
    n="$(basename "$(dirname "$f")")-$(basename "$f")"
    cp "$f" "$work/files/$n"
    one "$work/native/planc" "$work/wasi/planc" "$n" --target 100 @IN -o @OUT
    one "$work/native/planc" "$work/wasi/planc" "$n" --target 500 @IN -o @OUT
done
for f in "$root"/tests/npl/probes/*.mac; do
    [ -f "$f" ] || continue
    n="$(basename "$f")"
    cp "$f" "$work/files/$n"
    one "$work/native/src/mac/mac" "$work/wasi/src/mac/mac" "$n" -L @OUT @IN
done
for f in "$root"/tests/npl/probes/*.npl; do
    [ -f "$f" ] || continue
    n="$(basename "$f")"
    cp "$f" "$work/files/$n"
    one "$work/native/npl" "$work/wasi/npl" "$n" @IN @OUT
done
echo "check-wasm: $checks runs compared, $failed differ"
[ "$checks" -gt 0 ] || exit 2
[ "$failed" -eq 0 ] || exit 1
exit 0
