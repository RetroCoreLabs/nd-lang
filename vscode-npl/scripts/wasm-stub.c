/* wasm-stub.c - part of the WebAssembly build of npl (scripts/build-wasm.sh).
 *
 * With ALLOW_MEMORY_GROWTH Emscripten's standalone wasm imports env.emscripten_notify_memory_growth, a function a WASI host does
 * not have (the engine inside VS Code, wasmtime, node:wasi all have only wasi_snapshot_preview1). Defining it here as an empty
 * function removes the import: the module then asks the host for nothing but WASI. */
void emscripten_notify_memory_growth(int memory_index)
{
    (void)memory_index;
}
