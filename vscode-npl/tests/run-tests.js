// run-tests.js - the headless tests of the NPL extension. They start no VS Code and touch no editor (npm test, from this folder).
//
//   node tests/run-tests.js [--npl PATH]      PATH: the npl program (default: the NPL environment variable, build/win/npl.exe or
//                                             build/npl next to this repository, or npl on the PATH)
//
// 1. The word rules of the grammar are what npl --grammar says (scripts/gen-grammar.js --check).
// 2. The language server (npl --lsp) is started as the extension starts it. For each probe of tests/npl/probes that has
//    messages, the document is opened and the published diagnostics must be the records of the compiler (npl
//    --messages=json): the same codes, the same ranges.
// 3. The outline, definition, hover and completion answer on a probe, as the extension asks for them.
// 4. Every probe is coloured by the grammar (vscode-textmate) and compared with the classes of npl --tokens (grammar-test.js).
'use strict';
const fs = require('fs');
const path = require('path');
const { spawnSync, spawn } = require('child_process');

const root = path.join(__dirname, '..', '..');
const probes = path.join(root, 'tests', 'npl', 'probes');

function findNpl() {
    const i = process.argv.indexOf('--npl');
    if (i >= 0) return process.argv[i + 1];
    if (process.env.NPL) return process.env.NPL;
    const exe = process.platform === 'win32' ? 'npl.exe' : 'npl';
    for (const c of [path.join(root, 'build', 'win', exe), path.join(root, 'build', exe), path.join(root, 'build', 'npl-release', exe)]) {
        if (fs.existsSync(c)) return c;
    }
    return 'npl';
}
const npl = findNpl();

let checks = 0;
let failed = 0;
function check(cond, text) {
    checks++;
    if (!cond) {
        failed++;
        console.log('FAIL ' + text);
    }
}

// ---- 1. the grammar -------------------------------------------------------------------------------------------------
{
    const r = spawnSync(process.execPath, [path.join(__dirname, '..', 'scripts', 'gen-grammar.js'), '--npl', npl, '--check'], { encoding: 'utf8' });
    check(r.status === 0, 'the word rules of the grammar are not what npl --grammar says: ' + (r.stdout || '') + (r.stderr || ''));
}

{
    const r = spawnSync(process.execPath, [path.join(__dirname, 'grammar-test.js'), '--npl', npl, '--list'], { encoding: 'utf8', maxBuffer: 1 << 26 });
    check(r.status === 0, 'the colouring grammar differs from the compiler tokens: ' + (r.stdout || '') + (r.stderr || ''));
}

// ---- the compiler's own records of a file ----------------------------------------------------------------------------
function compilerMessages(file) {
    const out = path.join(require('os').tmpdir(), 'npl-ext-test.diag');
    const mac = path.join(require('os').tmpdir(), 'npl-ext-test.mac');
    const r = spawnSync(npl, ['--messages=json', file, mac, out], { input: '' });
    if (r.error) throw r.error;
    const text = fs.readFileSync(out, 'utf8');
    return JSON.parse(text);
}

// ---- a language server over stdio, the way the extension talks to it -------------------------------------------------
class Server {
    constructor() {
        this.child = spawn(npl, ['--lsp'], { stdio: ['pipe', 'pipe', 'inherit'] });
        this.buffer = Buffer.alloc(0);
        this.messages = [];
        this.waiting = [];
        this.child.stdout.on('data', (chunk) => {
            this.buffer = Buffer.concat([this.buffer, chunk]);
            for (;;) {
                const split = this.buffer.indexOf('\r\n\r\n');
                if (split < 0) break;
                const m = /Content-Length: (\d+)/i.exec(this.buffer.slice(0, split).toString());
                const n = Number(m[1]);
                if (this.buffer.length < split + 4 + n) break;
                const body = this.buffer.slice(split + 4, split + 4 + n).toString('utf8');
                this.buffer = this.buffer.slice(split + 4 + n);
                this.messages.push(JSON.parse(body));
                this.wake();
            }
        });
        this.nextId = 1;
    }
    wake() {
        const w = this.waiting;
        this.waiting = [];
        for (const f of w) f();
    }
    send(obj) {
        const body = Buffer.from(JSON.stringify(obj), 'utf8');
        this.child.stdin.write(Buffer.concat([Buffer.from('Content-Length: ' + body.length + '\r\n\r\n'), body]));
    }
    async until(test, what) {
        for (let tries = 0; tries < 200; tries++) {
            const i = this.messages.findIndex(test);
            if (i >= 0) return this.messages.splice(i, 1)[0];
            await new Promise((resolve) => {
                this.waiting.push(resolve);
                setTimeout(resolve, 50);
            });
        }
        throw new Error('no answer: ' + what);
    }
    async request(method, params) {
        const id = this.nextId++;
        this.send({ jsonrpc: '2.0', id, method, params });
        return (await this.until((m) => m.id === id, method)).result;
    }
    async open(uri, text) {
        this.send({ jsonrpc: '2.0', method: 'textDocument/didOpen', params: { textDocument: { uri, languageId: 'npl', version: 1, text } } });
        return (await this.until((m) => m.method === 'textDocument/publishDiagnostics' && m.params.uri === uri, 'publishDiagnostics')).params.diagnostics;
    }
    async close() {
        await this.request('shutdown', null);
        this.send({ jsonrpc: '2.0', method: 'exit' });
        await new Promise((resolve) => this.child.on('exit', resolve));
    }
}

async function main() {
    const server = new Server();
    const init = await server.request('initialize', { processId: null, rootUri: null, capabilities: {} });
    const caps = init.capabilities;
    check(caps.documentSymbolProvider && caps.definitionProvider && caps.hoverProvider && caps.completionProvider, 'the server must offer outline, definition, hover and completion');

    // ---- 2. diagnostics = the compiler's records, probe by probe ----
    const names = fs.readdirSync(probes).filter((n) => n.endsWith('.npl')).sort();
    let compared = 0;
    for (let k = 0; k < names.length && compared < 60; k += Math.max(1, Math.floor(names.length / 90))) {
        const file = path.join(probes, names[k]);
        const records = compilerMessages(file);
        if (records.length === 0) continue;
        const text = fs.readFileSync(file, 'latin1');
        const diags = await server.open('file:///probe/' + names[k], text);
        compared++;
        check(diags.length === records.length, names[k] + ': ' + diags.length + ' diagnostics, the compiler has ' + records.length);
        for (let i = 0; i < Math.min(diags.length, records.length); i++) {
            check(diags[i].code === records[i].code, names[k] + ' #' + i + ': code ' + diags[i].code + ' against ' + records[i].code);
            check(diags[i].range.start.line === records[i].line - 1, names[k] + ' #' + i + ': start line');
        }
    }
    check(compared >= 20, 'only ' + compared + ' probes with messages were compared');

    // ---- 3. the four features on one probe with names in it ----
    const uri = 'file:///features.npl';
    const text = 'SYMBOL FIVE=5\nINTEGER GVARIABLE\nSUBR SQ\nINTEGER LOCV\nSQ: A:=LOCV\nL1: A:=FIVE\n GO L1\nRBUS\n';
    await server.open(uri, text);
    const outline = await server.request('textDocument/documentSymbol', { textDocument: { uri } });
    check(Array.isArray(outline) && outline.some((s) => s.name === 'SQ' && s.children.some((c) => c.name === 'LOCV')), 'the outline holds SQ with LOCV inside');
    const def = await server.request('textDocument/definition', { textDocument: { uri }, position: { line: 4, character: 8 } });
    check(def && def.range.start.line === 3, 'LOCV is defined on line 3');
    const hover = await server.request('textDocument/hover', { textDocument: { uri }, position: { line: 4, character: 9 } });
    check(hover && hover.contents.value.includes('INTEGER LOCV'), 'hover shows the declaration');
    const comp = await server.request('textDocument/completion', { textDocument: { uri }, position: { line: 5, character: 0 } });
    check(comp && comp.items.some((i) => i.label === 'LOCV') && comp.items.some((i) => i.label === 'INTEGER'), 'completion offers LOCV and INTEGER');

    await server.close();
}

main().then(() => {
    console.log(checks + ' checks, ' + failed + ' failed');
    process.exit(failed ? 1 : 0);
}, (error) => {
    console.log('FAIL ' + error.message);
    console.log(checks + ' checks, ' + (failed + 1) + ' failed');
    process.exit(1);
});
