#!/usr/bin/env bash
# build-wasm.sh - builds the npl compiler and its language server (npl --lsp) as one WebAssembly program for a WASI host.
#
#   source PATH/TO/emsdk/emsdk_env.sh
#   bash scripts/build-wasm.sh [OUT.wasm]              (default: bin/wasm/npl.wasm; checked with Emscripten 4.0.8)
#
# Plain C with standard input, output and error only: the program reads the NPL text from standard input (npl -), writes the MAC text to
# standard output and the messages to standard error, and the language server (npl --lsp) talks on standard input and output. The module
# imports nothing but wasi_snapshot_preview1 (args, fd_read, fd_write, fd_close, fd_seek, proc_exit): the stub removes the one import
# Emscripten adds for memory growth, and the 4 MB stack is needed (the default of 64 KB overflows in the compiler).
# vscode-npl/tests/wasi-test.js runs the result against the golden files of the probes (node:wasi) and over the language server.
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="${1:-$here/../bin/wasm/npl.wasm}"
command -v emcc >/dev/null 2>&1 || { echo "build-wasm: emcc not found; source emsdk_env.sh first" >&2; exit 2; }
mkdir -p "$(dirname "$out")"
cd "$root"
emcc -O2 -std=c99 -Isrc/npl -Isrc/npl_lsp -Isrc/lsp \
    src/npl/compiler/main.c src/npl/compiler/npl.c src/npl/lsp/npl_lsp.c src/planc/lsp/json.c src/planc/lsp/frame.c "$here/wasm-stub.c" \
    -sSTANDALONE_WASM=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=4194304 -o "$out"
echo "build-wasm: $out ($(wc -c < "$out") bytes)"
