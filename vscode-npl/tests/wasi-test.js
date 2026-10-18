// wasi-test.js - the npl compiler built for WebAssembly (WASI) against the golden files of the probes.
//
//   node tests/wasi-test.js --wasm npl.wasm       (made by scripts/build-wasm.sh with Emscripten 4.0.8)
//
// Plain C with files and standard I/O, so nothing in npl needs a thread, a socket or a directory read. For 100 probes the wasm
// program must write the MAC text and the console text of the real compiler byte for byte (tests/npl/probes/NAME.mac and .diag), and
// the language server (--lsp) must answer initialize and publish the diagnostics of a text over standard input and output.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');

const i = process.argv.indexOf('--wasm');
if (i < 0) {
    console.log('usage: node tests/wasi-test.js --wasm npl.wasm');
    process.exit(2);
}
const wasm = path.resolve(process.argv[i + 1]);
const runner = path.join(__dirname, 'wasi-run.js');
const probes = path.join(__dirname, '..', '..', 'tests', 'npl', 'probes');

let checks = 0;
let failed = 0;
function check(cond, text) {
    checks++;
    if (!cond) {
        failed++;
        console.log('FAIL ' + text);
    }
}

const work = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-wasi-'));
// the probes in OPEN differ from the real compiler on purpose (tests/npl/probes/OPEN names the cause of each)
const open = new Set(fs.readFileSync(path.join(probes, 'OPEN'), 'utf8').split(/\r?\n/).map((l) => l.split(' ')[0]).filter((l) => l !== ''));
const names = fs.readdirSync(probes).filter((n) => n.endsWith('.npl') && !open.has(n.replace(/\.npl$/, '')) && fs.existsSync(path.join(probes, n.replace(/\.npl$/, '.mac')))).sort();
let done = 0;
for (let k = 0; k < names.length && done < 100; k += Math.max(1, Math.floor(names.length / 100))) {
    const base = names[k].replace(/\.npl$/, '');
    // the text on standard input, the MAC text on standard output, the messages on standard error
    const r = spawnSync(process.execPath, ['--no-warnings', runner, wasm, work, '-'], { input: fs.readFileSync(path.join(probes, names[k])), maxBuffer: 1 << 26 });
    check(r.error === undefined, base + ': ' + (r.error && r.error.message));
    const mac = r.stdout;
    const diag = r.stderr;
    check(mac.equals(fs.readFileSync(path.join(probes, base + '.mac'))), base + ': the MAC text differs from the real compiler');
    check(diag.equals(fs.readFileSync(path.join(probes, base + '.diag'))), base + ': the console text differs from the real compiler');
    done++;
}
check(done >= 90, 'only ' + done + ' probes were run');

// the language server over standard input and output
function frame(o) {
    const b = Buffer.from(JSON.stringify(o), 'utf8');
    return Buffer.concat([Buffer.from('Content-Length: ' + b.length + '\r\n\r\n'), b]);
}
const text = 'SUBR S\nIF A=1 THEN\nDO\nFI\nOD\nFI\nRBUS\n';
const input = Buffer.concat([
    frame({ jsonrpc: '2.0', id: 1, method: 'initialize', params: {} }),
    frame({ jsonrpc: '2.0', method: 'textDocument/didOpen', params: { textDocument: { uri: 'file:///a.npl', languageId: 'npl', version: 1, text } } }),
    frame({ jsonrpc: '2.0', id: 2, method: 'textDocument/documentSymbol', params: { textDocument: { uri: 'file:///a.npl' } } }),
    frame({ jsonrpc: '2.0', id: 3, method: 'shutdown' }),
    frame({ jsonrpc: '2.0', method: 'exit' }),
]);
const lsp = spawnSync(process.execPath, ['--no-warnings', runner, wasm, work, '--lsp'], { input });
const out = lsp.stdout;
const messages = [];
for (let at = 0; at < out.length;) {
    const split = out.indexOf('\r\n\r\n', at);
    if (split < 0) break;
    const n = Number(/Content-Length: (\d+)/i.exec(out.slice(at, split).toString())[1]);
    messages.push(JSON.parse(out.slice(split + 4, split + 4 + n).toString('utf8')));
    at = split + 4 + n;
}
const init = messages.find((m) => m.id === 1);
check(init && init.result.capabilities.documentSymbolProvider === true, 'the wasm language server did not answer initialize');
const pub = messages.find((m) => m.method === 'textDocument/publishDiagnostics');
check(pub && pub.params.diagnostics.length === 3 && pub.params.diagnostics[0].code === 'NPL011', 'the wasm language server did not publish the three diagnostics of the text');
const sym = messages.find((m) => m.id === 2);
check(sym && Array.isArray(sym.result) && sym.result.some((s) => s.name === 'S'), 'the wasm language server did not answer documentSymbol');
check(lsp.status === 0, 'the wasm language server did not end clean (status ' + lsp.status + ')');

fs.rmSync(work, { recursive: true, force: true });
console.log(checks + ' checks, ' + failed + ' failed (the wasm program: ' + fs.statSync(wasm).size + ' bytes)');
process.exit(failed ? 1 : 0);
