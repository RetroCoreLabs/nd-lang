// wasi-run.js - runs a WASI program with node (the stand-in for the WebAssembly engine inside VS Code, phase 9 step 3 of
// docs/plan-npl-mac-editor.md):  node wasi-run.js PROGRAM.wasm DIR arg...
// DIR is the one folder the program can see, as /work. Standard input, output and error are those of this process.
'use strict';
const fs = require('fs');
const { WASI } = require('node:wasi');

const [wasmFile, dir, ...args] = process.argv.slice(2);
const wasi = new WASI({ version: 'preview1', args: ['npl', ...args], env: {}, preopens: { '/work': dir }, returnOnExit: true });
WebAssembly.compile(fs.readFileSync(wasmFile)).then((module) => WebAssembly.instantiate(module, wasi.getImportObject())).then((instance) => {
    process.exitCode = wasi.start(instance);
});
