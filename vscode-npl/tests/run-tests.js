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
// 5. The commands of the extension (src/tasks.ts, compiled to out/tasks.js): the command lines, the problem matcher pattern against
//    the real messages, and the chain compile -> assemble with the real npl and mac programs.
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

function findMac() {
    const i = process.argv.indexOf('--mac');
    if (i >= 0) return process.argv[i + 1];
    if (process.env.MAC) return process.env.MAC;
    const exe = process.platform === 'win32' ? 'mac.exe' : 'mac';
    for (const c of [path.join(root, 'build', 'win', 'src', 'mac', exe), path.join(root, 'build', 'src', 'mac', exe), path.join(root, 'build', 'npl-release', 'src', 'mac', exe)]) {
        if (fs.existsSync(c)) return c;
    }
    return 'mac';
}
const mac = findMac();

function findPlanc() {
    const i = process.argv.indexOf('--planc');
    if (i >= 0) return process.argv[i + 1];
    if (process.env.PLANC) return process.env.PLANC;
    const exe = process.platform === 'win32' ? 'planc.exe' : 'planc';
    for (const c of [path.join(root, 'build', 'win', exe), path.join(root, 'build', exe), path.join(root, 'build', 'npl-release', exe)]) {
        if (fs.existsSync(c)) return c;
    }
    return 'planc';
}
const planc = findPlanc();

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

{
    const r = spawnSync(process.execPath, [path.join(__dirname, '..', 'scripts', 'gen-mac-grammar.js'), '--mac', mac, '--check'], { encoding: 'utf8' });
    check(r.status === 0, 'the word rules of the MAC grammar are not what mac --grammar says: ' + (r.stdout || '') + (r.stderr || ''));
}

// ---- the WebAssembly build (scripts/build-wasm.sh), when there is one: NPL_WASM=npl.wasm or --wasm PATH
{
    const wi = process.argv.indexOf('--wasm');
    const wasm = wi >= 0 ? process.argv[wi + 1] : process.env.NPL_WASM;
    if (wasm) {
        const r = spawnSync(process.execPath, [path.join(__dirname, 'wasi-test.js'), '--wasm', wasm], { encoding: 'utf8', maxBuffer: 1 << 26 });
        check(r.status === 0, 'the WebAssembly build of npl differs from the real compiler: ' + (r.stdout || '') + (r.stderr || ''));
    } else {
        console.log('(no WebAssembly build given: NPL_WASM or --wasm; the WASI test was not run)');
    }
}

// ---- a debug session in nd100x (tests/dap-test.js), when an nd100x with the debugger is given: ND100X=PATH or --nd100x PATH
{
    const di = process.argv.indexOf('--nd100x');
    const nd = di >= 0 ? process.argv[di + 1] : process.env.ND100X;
    if (nd) {
        const r = spawnSync(process.execPath, [path.join(__dirname, 'dap-test.js'), '--npl', npl, '--mac', mac, '--nd100x', nd], { encoding: 'utf8', maxBuffer: 1 << 26 });
        check(r.status === 0, 'the debug session in nd100x failed: ' + (r.stdout || '') + (r.stderr || ''));
    } else {
        console.log('(no nd100x with the debugger given: ND100X or --nd100x; the debug test was not run)');
    }
}

// ---- a crash dump in the debugger (attribute "dump"): the command line, the requests, package.json; a dump opened for real
// (tests/dump-dap-test.js) with ND100X and ND100_DUMP, ND500X and ND500_DUMP (on Windows WSL_ in front, paths inside WSL)
{
    const run = require('../out/plancrun.js');
    const drive = (l) => l + ':';
    const mnt = (l) => '/' + 'mnt' + '/' + l;
    check(run.dumpMachine('NDDUMP 1 100 LED-NEW\n') === '100' && run.dumpMachine('NDDUMP 1 500\n') === '500' && run.dumpMachine('NDDUMP 1 1000') === undefined && run.dumpMachine('SUBR S') === undefined, 'the machine of a dump');
    const l = run.dumpCommand('/r/U/A-001.DUMP', '/b/nd500x', false, 4712);
    check(l.command === '/b/nd500x' && l.args.join(' ') === '--dump /r/U/A-001.DUMP --dap 4712', 'dump, Linux: ' + l.command + ' ' + l.args.join(' '));
    const w = run.dumpCommand(drive('E') + '\\r\\A-001.DUMP', '/b/nd100x', true, 4711);
    check(w.command === 'wsl.exe' && w.args.join(' ') === '-- /b/nd100x --dump ' + mnt('e') + '/r/A-001.DUMP --dap 4711', 'dump, Windows: ' + w.command + ' ' + w.args.join(' '));
    check(JSON.stringify(run.dumpAttachArguments(undefined, undefined, false, 'hex')) === '{"radix":"hex"}', 'dump attach, no map');
    const a = run.dumpAttachArguments(drive('E') + '\\p\\A.map', drive('E') + '\\p\\A.PLNC', true, 'octal');
    check(a.mapFile === mnt('e') + '/p/A.map' && a.sourceFile === mnt('e') + '/p/A.PLNC', 'dump attach with a map: ' + JSON.stringify(a));
    const q = run.dumpRequest({ type: 'request', command: 'launch', seq: 1, arguments: { dump: 'x', program: 'y' } }, { radix: 'octal' });
    check(q.command === 'attach' && JSON.stringify(q.arguments) === '{"radix":"octal"}', 'dump: launch goes out as attach: ' + JSON.stringify(q));
    check(run.dumpRequest({ type: 'request', command: 'threads', seq: 2 }, {}).command === 'threads', 'dump: another request is not changed');
    check(run.dumpAnswer({ type: 'response', command: 'attach' }, 'launch').command === 'launch' && run.dumpAnswer({ type: 'response', command: 'attach' }, 'attach').command === 'attach', 'dump: the answer names the request VS Code made');
    const pkg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8'));
    for (const [type, request] of [['npl', 'launch'], ['planc', 'attach']]) {
        const d = pkg.contributes.debuggers.find((x) => x.type === type);
        const c = d.configurationAttributes[request];
        check(c.properties.dump && c.properties.dump.type === 'string' && c.anyOf.some((x) => x.required.join() === 'dump') && c.required === undefined, 'debug type ' + type + ': the attribute dump, enough alone');
        check(d.configurationSnippets.some((s) => s.body.request === request && s.body.dump), 'debug type ' + type + ': a snippet with dump');
    }
    check(pkg.contributes.commands.some((c) => c.command === 'ndl.debug.dump'), 'command ndl.debug.dump is not contributed');
    check(pkg.contributes.customEditors.some((e) => e.viewType === 'ndl.dump' && e.selector.some((s) => s.filenamePattern === '*.DUMP')), 'opening a .DUMP file: no editor for it');
    check(run.dumpPage('A-001.DUMP', 'NDDUMP 1 500 <x>\nPROG', '500', 'u').includes('command:ndl.debug.dump?') && run.dumpPage('A', 'NDDUMP 1 500 <x>', '500', 'u').includes('&lt;x&gt;') && !run.dumpPage('A', 'SUBR', undefined, 'u').includes('command:ndl.debug.dump'), 'the page of a .DUMP file offers the debugger, for a dump only');
    for (const m of ['100', '500']) {
        const env = (n) => process.env[(process.platform === 'win32' ? 'WSL_' : '') + n];
        const emulator = env('ND' + m + 'X');
        const dump = env('ND' + m + '_DUMP');
        if (!emulator || !dump) {
            console.log('(a dump of the ND-' + m + ' not opened: ' + (process.platform === 'win32' ? 'WSL_' : '') + 'ND' + m + 'X and ND' + m + '_DUMP are needed)');
            continue;
        }
        const r = spawnSync(process.execPath, [path.join(__dirname, 'dump-dap-test.js'), '--emulator', emulator, '--dump', dump], { encoding: 'utf8', timeout: 60000 });
        check(r.status === 0, 'a dump of the ND-' + m + ' in the debugger: ' + (r.stdout || '') + (r.stderr || ''));
    }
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
    // program: the compiler to start with --lsp (npl, or planc for PLANC); language: the languageId of the files opened
    constructor(program = npl, language = 'npl') {
        this.language = language;
        this.child = spawn(program, ['--lsp'], { stdio: ['pipe', 'pipe', 'inherit'] });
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
    // the whole answer, with `error` when the server refused
    async requestRaw(method, params) {
        const id = this.nextId++;
        this.send({ jsonrpc: '2.0', id, method, params });
        return await this.until((m) => m.id === id, method);
    }
    async open(uri, text) {
        this.send({ jsonrpc: '2.0', method: 'textDocument/didOpen', params: { textDocument: { uri, languageId: this.language, version: 1, text } } });
        return (await this.until((m) => m.method === 'textDocument/publishDiagnostics' && m.params.uri === uri, 'publishDiagnostics')).params.diagnostics;
    }
    async close() {
        await this.request('shutdown', null);
        this.send({ jsonrpc: '2.0', method: 'exit' });
        await new Promise((resolve) => this.child.on('exit', resolve));
    }
}

// ---- 5. the commands of the extension ------------------------------------------------------------------------------------------------
function testTasks() {
    const tasks = require('../out/tasks.js');
    const tools = { npl, mac, nd100x: 'nd100x' };
    const c = tasks.buildCommand('compile', '/w/ex.npl', tools, { entry: '' });
    check(c.command === npl && c.args.join(' ') === '--messages=modern --map=/w/ex.map /w/ex.npl /w/ex.mac', 'compile command line: ' + c.args.join(' '));
    const a = tasks.buildCommand('assemble', '/w/ex.npl', tools, { entry: 'S' });
    check(a.args.join(' ') === '-b /w/ex.bpun -e S -S /w/ex.srcmap -n /w/ex.npl /w/ex.map /w/ex.mac', 'assemble command line: ' + a.args.join(' '));
    const am = tasks.buildCommand('assemble', '/w/prog.mac', tools, { entry: '' });
    check(am.args.join(' ') === '-b /w/prog.bpun -S /w/prog.srcmap /w/prog.mac', 'assemble of a MAC file: ' + am.args.join(' '));
    const r = tasks.buildCommand('run', '/w/ex.npl', tools, { entry: '' });
    check(r.command === 'nd100x' && r.args.join(' ') === '--boot=bpun --image=/w/ex.bpun', 'run command line: ' + r.args.join(' '));
    const d = tasks.debugCommand('/w/ex.bpun', 4711, 'nd100x');
    check(d.command === 'nd100x' && d.args.join(' ') === '--boot=bpun --image=/w/ex.bpun -d -p 4711', 'debug command line: ' + d.args.join(' '));
    check(tasks.nplDebugRadix(undefined, 'hex') === 'hex' && tasks.nplDebugRadix('decimal', 'hex') === 'decimal' && tasks.nplDebugRadix(undefined, undefined) === 'octal' && tasks.nplDebugRadix('roman', 'x') === 'octal', 'NPL debug radix: launch.json, then the setting, then octal');
    check(tasks.steps('run', 'x.npl').join() === 'compile,assemble,run' && tasks.steps('run', 'x.mac').join() === 'assemble,run' && tasks.steps('compile', 'x.mac').join() === 'compile', 'the steps of the commands');
    check(tasks.outputs('C:\\w\\ex.NPL').bpun === 'C:\\w\\ex.bpun', 'the outputs stand next to the source, with a Windows path');

    // the real programs: the messages of a probe with errors are read by the pattern, one for each record of the compiler
    const tmp = fs.mkdtempSync(path.join(require('os').tmpdir(), 'npl-task-'));
    const bad = fs.readdirSync(probes).find((n) => n.startsWith('Y237') && n.endsWith('.npl'));
    fs.copyFileSync(path.join(probes, bad), path.join(tmp, 'bad.npl'));
    const bc = tasks.buildCommand('compile', path.join(tmp, 'bad.npl'), tools, { entry: '' });
    const br = spawnSync(bc.command, bc.args, { encoding: 'utf8', input: '' });
    const lines = (br.stderr || '').split(/\r?\n/).filter((l) => l !== '');
    const matched = lines.filter((l) => tasks.MESSAGE_PATTERN.test(l));
    const records = compilerMessages(path.join(tmp, 'bad.npl'));
    check(records.length > 0 && matched.length === records.length, 'the problem pattern reads ' + matched.length + ' of ' + records.length + ' messages');
    check(matched.length > 0 && tasks.MESSAGE_PATTERN.exec(matched[0])[2] === String(records[0].line), 'the first message is on line ' + records[0].line);
    check(br.status !== 0, 'a compile with errors fails, so the chain stops');

    // the chain: a small program is compiled, assembled and the source map names the NPL lines
    const src = path.join(tmp, 'ex.npl');
    fs.writeFileSync(src, 'SUBR S\nS: A:=0\nL1: A:=A+1\nIF A<5 GO L1\n*MON 0\nRBUS\n');
    for (const step of ['compile', 'assemble']) {
        const cmd = tasks.buildCommand(step, src, tools, { entry: 'S' });
        const res = spawnSync(cmd.command, cmd.args, { encoding: 'utf8', input: '' });
        check(res.status === 0, step + ' failed: ' + (res.stdout || '') + (res.stderr || '') + (res.error ? res.error.message : ''));
    }
    const out = tasks.outputs(src);
    check(fs.existsSync(out.bpun) && fs.statSync(out.bpun).size > 0, 'no BPUN tape was written');
    check(fs.existsSync(out.srcmap) && fs.readFileSync(out.srcmap, 'utf8').includes('ex.npl:2 -> 000000'), 'the source map does not name line 2 of ex.npl at address 0');
    fs.rmSync(tmp, { recursive: true, force: true });
}

async function main() {
    testTasks();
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

    // ---- find references and rename (npl_lsp.c do_references, do_rename) on the saved file tests/data/npl/LINES.npl; the
    // places are read off the file by hand (line:character, both from 0)
    check(caps.referencesProvider && caps.renameProvider, 'the server offers find references and rename');
    const luri = 'file:///LINES.npl';
    await server.open(luri, fs.readFileSync(path.join(__dirname, 'data', 'npl', 'LINES.npl'), 'latin1'));
    const at = (a) => (Array.isArray(a) ? a.map((l) => l.range.start.line + ':' + l.range.start.character + '-' + l.range.end.character).join(' ') : String(a));
    const rv = await server.request('textDocument/references', { textDocument: { uri: luri }, position: { line: 7, character: 6 }, context: { includeDeclaration: true } });
    check(at(rv) === '1:8-9 5:5-6 7:6-7', 'NPL references of V in LINES.npl (from "MIN V"): ' + at(rv));
    const rt = await server.request('textDocument/references', { textDocument: { uri: luri }, position: { line: 10, character: 6 }, context: { includeDeclaration: true } });
    check(at(rt) === '2:14-17 10:5-8', 'NPL references of TAB in LINES.npl: ' + at(rt));
    const rl = await server.request('textDocument/references', { textDocument: { uri }, position: { line: 4, character: 8 }, context: { includeDeclaration: true } });
    check(at(rl) === '3:8-12 4:7-11', 'NPL references of the SUBR local LOCV: ' + at(rl));
    const rn = await server.request('textDocument/rename', { textDocument: { uri: luri }, position: { line: 5, character: 5 }, newName: 'COUNT' });
    const edits = rn && rn.changes && rn.changes[luri];
    check(Array.isArray(edits) && at(edits) === '1:8-9 5:5-6 7:6-7' && edits.every((e) => e.newText === 'COUNT'), 'NPL rename of V to COUNT edits its three places: ' + JSON.stringify(rn));
    // semantic colouring (npl_lsp.c do_semantic_tokens) on LINES.npl: the first tokens read by hand, and every token the same
    // place and length as npl --tokens gives
    const legend = caps.semanticTokensProvider && caps.semanticTokensProvider.legend && caps.semanticTokensProvider.legend.tokenTypes;
    check(Array.isArray(legend) && legend.includes('keyword') && legend.includes('variable'), 'the NPL server offers semantic colouring with a legend: ' + JSON.stringify(legend));
    const st = await server.request('textDocument/semanticTokens/full', { textDocument: { uri: luri } });
    const toks = [];
    for (let i = 0, l = 0, c = 0; st && i + 4 < st.data.length; i += 5) {
        l += st.data[i];
        c = st.data[i] ? st.data[i + 1] : c + st.data[i + 1];
        toks.push(l + ':' + c + '+' + st.data[i + 2] + '=' + legend[st.data[i + 3]]);
    }
    const head = toks.slice(0, 4).join(' ');
    check(head === '0:0+4=keyword 0:5+1=variable 1:0+7=type 1:8+1=variable', 'NPL semantic tokens of "SUBR S" and "INTEGER V": ' + head);
    check(toks.includes('5:2+1=property') && toks.includes('5:5+1=variable'), 'NPL semantic tokens: in "A:=V" A is a register, V a name: ' + toks.filter((t) => t.startsWith('5:')).join(' '));
    const lex = JSON.parse(spawnSync(npl, ['--tokens', path.join(__dirname, 'data', 'npl', 'LINES.npl')], { encoding: 'latin1' }).stdout || '[]');
    const lexPos = lex.map((k) => (k.line - 1) + ':' + k.col).join(' ');
    check(toks.map((t) => t.split('+')[0]).join(' ') === lexPos, 'NPL semantic tokens stand where npl --tokens has its tokens');

    for (const bad of ['TAB', 'INTEG', '9X', 'A']) {
        const e = await server.requestRaw('textDocument/rename', { textDocument: { uri: luri }, position: { line: 5, character: 5 }, newName: bad });
        check(e && e.error, 'NPL rename of V to ' + bad + ' is refused (a name already entered, a word, not a name, a register): ' + JSON.stringify(e));
    }

    await server.close();
}

// ---- 6. PLANC: the server planc --lsp gives the messages of planc --lint, probe by probe ----------------------------------------
// The extension starts planc --lsp (src/planc.ts). Both the server and --lint run the same front end, so on every probe the
// diagnostics must be the lint records: the same number, the same message code, the same start line.
async function plancChecks() {
    const dir = path.join(root, 'tests', 'oracle', 'pre');
    const server = new Server(planc, 'planc');
    const init = await server.request('initialize', { processId: null, rootUri: null, capabilities: {}, initializationOptions: { includePaths: [], messages: 'nd' } });
    check(init && init.capabilities, 'planc --lsp answers initialize');
    const names = fs.readdirSync(dir).filter((n) => n.endsWith('.PLNC')).sort();
    let compared = 0;
    for (let k = 0; k < names.length && compared < 40; k += Math.max(1, Math.floor(names.length / 120))) {
        const file = path.join(dir, names[k]);
        const r = spawnSync(planc, ['--lint', '--messages', 'nd', '--format', 'json', file], { encoding: 'latin1' });
        const records = JSON.parse(r.stdout || '[]').filter((x) => x.file === file || x.file.endsWith(names[k]));
        if (records.length === 0) continue;
        const diags = await server.open('file:///probe/' + names[k], fs.readFileSync(file, 'latin1'));
        compared++;
        check(diags.length === records.length, names[k] + ': ' + diags.length + ' diagnostics, planc --lint has ' + records.length);
        for (let i = 0; i < Math.min(diags.length, records.length); i++) {
            check(diags[i].range.start.line === records[i].line - 1, names[k] + ' #' + i + ': start line ' + (diags[i].range.start.line + 1) + ' against ' + records[i].line);
            check(String(diags[i].message).includes(records[i].text), names[k] + ' #' + i + ': text');
        }
    }
    check(compared >= 15, 'only ' + compared + ' PLANC probes with messages were compared');
    console.log('PLANC: ' + compared + ' probes compared with planc --lint (' + planc + ')');

    // find references and rename on a real probe, tests/oracle/dcl/DCL09.PLNC: i2 is declared on line 4 (1-based),
    // e1 and rl2 lie on it (lines 5, 6) and line 11 prints it; e1 is declared on line 5 and used on lines 9 and 10
    const dcl09 = path.join(root, 'tests', 'oracle', 'dcl', 'DCL09.PLNC');
    const uri = 'file:///probe/DCL09.PLNC';
    await server.open(uri, fs.readFileSync(dcl09, 'latin1'));
    const refs = await server.request('textDocument/references', { textDocument: { uri }, position: { line: 10, character: 14 }, context: { includeDeclaration: true } });
    const refLines = (refs || []).map((r) => r.range.start.line + 1 + ':' + (r.range.start.character + 1)).join(' ');
    check(refLines === '4:11 5:16 6:19 11:15', 'PLANC references of i2 in DCL09: ' + refLines);
    const ren = await server.request('textDocument/rename', { textDocument: { uri }, position: { line: 4, character: 10 }, newName: 'e9' });
    const edits = ren && ren.changes && ren.changes[uri] ? ren.changes[uri] : [];
    const renLines = edits.map((e) => e.range.start.line + 1 + ':' + (e.range.start.character + 1) + '=' + e.newText).join(' ');
    check(renLines === '5:11=e9 9:15=e9 10:6=e9', 'PLANC rename of e1 in DCL09: ' + renLines);

    // the whole workspace (server.c, ws_start): a second server on the folder tests/tools/data/ws, five tutorial programs
    // copied unchanged. T1501.PLNC includes T15INC1.SYMB, which declares boxes (line 3); T1501 line 6 uses it twice.
    {
        const wsDir = path.join(root, 'tests', 'tools', 'data', 'ws');
        const wsServer = new Server(planc, 'planc');
        const wsInit = await wsServer.request('initialize', { processId: null, rootUri: null, capabilities: {}, workspaceFolders: [{ name: 'ws', uri: require('url').pathToFileURL(wsDir).href }], initializationOptions: { includePaths: [], messages: 'nd' } });
        check(wsInit && wsInit.capabilities && wsInit.capabilities.workspaceSymbolProvider === true, 'planc --lsp offers workspace symbol search');
        const ws = await wsServer.request('workspace/symbol', { query: 'apples' });
        check(Array.isArray(ws) && ws.length === 1 && ws[0].location.uri.endsWith('/T1201.PLNC') && ws[0].location.range.start.line === 5, 'PLANC workspace symbol apples: ' + JSON.stringify(ws));
        const t1501 = require('url').pathToFileURL(path.join(wsDir, 'T1501.PLNC')).href;
        await wsServer.open(t1501, fs.readFileSync(path.join(wsDir, 'T1501.PLNC'), 'latin1'));
        const wr = await wsServer.request('textDocument/references', { textDocument: { uri: t1501 }, position: { line: 5, character: 41 }, context: { includeDeclaration: true } });
        const wrText = (wr || []).map((r) => path.basename(r.uri) + ':' + (r.range.start.line + 1) + ':' + (r.range.start.character + 1)).sort().join(' ');
        check(wrText === 'T1501.PLNC:6:42 T1501.PLNC:6:75 T15INC1.SYMB:3:11', 'PLANC references of boxes across T1501 and its included file: ' + wrText);
        const wn = await wsServer.request('textDocument/rename', { textDocument: { uri: t1501 }, position: { line: 5, character: 41 }, newName: 'crates' });
        check(wn && wn.changes && Object.keys(wn.changes).length === 2, 'PLANC rename of boxes changes two files: ' + JSON.stringify(wn));
        await wsServer.close();
    }

    // quick fixes on the tutorial program tests/tutorial/ch05/T0503.PLNC: the diagnostics go back as the server sent them
    // (with their data), and the server answers '<>' -> '><' on line 6 and '=<' -> '<=' on line 7, nothing else
    const t0503 = path.join(root, 'tests', 'tutorial', 'ch05', 'T0503.PLNC');
    const furi = 'file:///probe/T0503.PLNC';
    const fdiags = await server.open(furi, fs.readFileSync(t0503, 'latin1'));
    const acts = await server.request('textDocument/codeAction', { textDocument: { uri: furi }, range: { start: { line: 0, character: 0 }, end: { line: 0, character: 0 } }, context: { diagnostics: fdiags } });
    const fixText = (acts || []).map((a) => a.kind + ' ' + (a.edit.changes[furi] || []).map((e) => e.range.start.line + 1 + ':' + (e.range.start.character + 1) + '-' + (e.range.end.character + 1) + '=' + e.newText).join(',')).join(' ');
    check(fixText === 'quickfix 6:8-10=>< quickfix 7:8-10=<=', 'PLANC quick fixes of T0503: ' + fixText);

    // completion on a real probe, tests/oracle/be/BE15.PLNC, read by hand: on line 25 (inside ADD, inside NEST) the names
    // of ADD (k), of NEST declared before line 25 (m, acc, grid, add), of the module (stack, color, red .. pink, w, n,
    // p, slot, nest) and the reserved words; not la and lb (SLOT's), not v (P's), not twice (declared after line 25)
    const be15 = path.join(root, 'tests', 'oracle', 'be', 'BE15.PLNC');
    const curi = 'file:///probe/BE15.PLNC';
    await server.open(curi, fs.readFileSync(be15, 'latin1'));
    const cl = await server.request('textDocument/completion', { textDocument: { uri: curi }, position: { line: 24, character: 4 } });
    const labels = cl && Array.isArray(cl.items) ? cl.items.map((i) => i.label) : [];
    const has = (n) => labels.includes(n);
    const want = ['k', 'm', 'acc', 'grid', 'add', 'stack', 'color', 'red', 'pink', 'w', 'n', 'p', 'slot', 'nest', 'ROUTINE', 'ENDROUTINE', 'INTEGER'];
    const notWanted = ['la', 'lb', 'v', 'twice', 'main'];
    check(want.every(has) && !notWanted.some(has), 'PLANC completion in ADD of BE15 line 25: missing ' + want.filter((n) => !has(n)).join(',') + '; wrongly offered ' + notWanted.filter(has).join(','));
    const accItem = cl && cl.items.find((i) => i.label === 'acc');
    check(accItem && accItem.detail === 'INTEGER : acc', 'PLANC completion: acc shows its declaration: ' + JSON.stringify(accItem));
    const cm = await server.request('textDocument/completion', { textDocument: { uri: curi }, position: { line: 39, character: 0 } });
    const ml = cm && Array.isArray(cm.items) ? cm.items.map((i) => i.label) : [];
    check(ml.includes('twice') === false && ml.includes('acc') === false && ml.includes('nest') && ml.includes('main'), 'PLANC completion in MAIN (line 40): no names of NEST, but nest and main');

    // signature help on the real probe tests/oracle/be/BE01.PLNC (lines and characters from 0, read by hand)
    const be01 = path.join(root, 'tests', 'oracle', 'be', 'BE01.PLNC');
    const suri = 'file:///probe/BE01.PLNC';
    await server.open(suri, fs.readFileSync(be01, 'latin1'));
    const sig = async (l, c) => {
        const h = await server.request('textDocument/signatureHelp', { textDocument: { uri: suri }, position: { line: l, character: c } });
        return h ? h.signatures[0].label + ' #' + h.activeParameter : 'null';
    };
    const r3 = 'ROUTINE VOID,VOID (INTEGER,INTEGER,INTEGER) : r3(p,q,r)';
    const sb = 'ROUTINE VOID,INTEGER (INTEGER,INTEGER) : sub(p,q)';
    const cases = [
        [41, 7, r3 + ' #2'], // r3(1,g,|3)
        [45, 18, sb + ' #0'], // OUTPUT(1,'I8',sub(|3,10))
        [45, 10, 'null'], // inside the string of OUTPUT, a standard routine
        [54, 10, sb + ' #1'], // sub(sub(9,|1), ...): the inner call
        [54, 13, sb + ' #1'], // sub(sub(9,1), |sub(5,2)): the outer call
        [52, 9, 'ROUTINE VOID,INTEGER (INTEGER) : fact(n) #0'], // sub(fact(|4), 4 twice)
        [37, 2, 'null'], // r0, no brackets
    ];
    for (const [l, c, want] of cases) {
        const got = await sig(l, c);
        check(got === want, 'PLANC signature help in BE01 at ' + l + ':' + c + ': ' + got + ' (want ' + want + ')');
    }
    await server.close();
}

// ---- the live view of the MAC text (previewCommand, previewText) ------------------------------------------------------------------
{
    const tasks = require('../out/tasks.js');
    const run = (text) => {
        const c = tasks.previewCommand(npl);
        const r = spawnSync(c.command, c.args, { input: text, encoding: 'latin1' });
        return tasks.previewText(r.stdout || '', r.stderr || '');
    };
    const good = run('SUBR S\nINTEGER V\nA:=V\nRBUS\n');
    check(good === 'V=*;0\nLDA           V\n)FILL\n)KILL V\n', 'the preview of a good program is the MAC text without the empty first line and the %, )LINE, % end: ' + JSON.stringify(good));
    const bad = run('SUBR S\nA:=\nRBUS\n');
    check(/^% 2:\d+: error: /.test(bad) && bad.includes('NPL009') && bad.includes('\n)FILL\n'), 'the messages stand on top as % comment lines: ' + JSON.stringify(bad));
    check(run('') !== undefined, 'an empty text gives an answer');
    // the preview of a file equals what the compile command writes for it, except for the empty first line and the end lines
    const file = path.join(__dirname, '..', '..', 'tests', 'npl', 'tutorial', 'ch07', 'T0703.npl');
    const direct = spawnSync(npl, ['--messages=modern', file], { encoding: 'latin1' });
    check(run(fs.readFileSync(file, 'latin1')) === tasks.previewText(direct.stdout, ''), 'stdin and a file give the same MAC text');
}

// ---- hover text (src/hover.ts, data/*.json) --------------------------------------------------------------------------------------------

function hoverChecks() {
    const hover = require('../out/hover.js');
    const help = hover.loadHelp((name) => {
        try { return fs.readFileSync(path.join(__dirname, '..', 'data', name), 'utf8'); } catch { return undefined; }
    });
    const text = [')FILL', ')KILL V', 'V=*;0', 'S=*', "MSG,\t'HI'", 'LDA           V', '%'].join('\n');
    const at = (line, col, kind) => hover.hoverFor(text.split('\n')[line], col, text, kind || 'mac', help);

    const fill = at(0, 2);
    check(fill !== undefined && /\)FILL/.test(fill.markdown) && fill.start === 0 && fill.end === 5, 'hover on )FILL gives the command text, the range is the word');
    check(fill !== undefined && fill.markdown.length > 60, 'the text for )FILL is more than a name (' + (fill ? fill.markdown.length : 0) + ' characters)');
    const kill = at(1, 1);
    check(kill !== undefined && /\)KILL/.test(kill.markdown), 'hover on )KILL gives the command text');
    const v = at(2, 0);
    check(v !== undefined && /symbol of this program/.test(v.markdown) && /line 3/.test(v.markdown), 'hover on V=*;0 says V is a symbol defined on line 3: ' + (v && JSON.stringify(v.markdown)));
    const eq = at(2, 1);
    check(eq !== undefined && /\bsymbol|definition|defines|equal/i.test(eq.markdown), 'hover on = gives the sign text');
    const none = hover.hoverFor('', 0, text, 'mac', help);
    check(none === undefined, 'nothing is shown on an empty line');
    const noData = hover.hoverFor(')FILL', 1, text, 'mac', hover.EMPTY_HELP);
    check(noData !== undefined && /MAC command/.test(noData.markdown), 'without data files a ) command still gets a line, no failure');

    // MAC outline, definition, references, rename (src/macrefs.ts) on the saved NPL output tests/data/npl/LINES.mac;
    // the answers are read off the file by hand (line:column, lines from 1)
    {
        const mr = require('../out/macrefs.js');
        const mtext = fs.readFileSync(path.join(__dirname, 'data', 'npl', 'LINES.mac'), 'latin1');
        const pos = (a) => a.map((u) => u.name + '@' + (u.line + 1) + ':' + u.start).join(' ');
        const outline = pos(mr.macDefinitions(mtext));
        check(outline === 'V@2:0 TAB@3:0 ,0001@16:14 ,0003@20:14 ,0002@23:14 ,0004@25:14 ,0005@32:14', 'MAC outline of LINES.mac: ' + outline);
        const rv = pos(mr.macUses(mtext, 'V'));
        check(rv === 'V@2:0 V@17:14 V@21:14 V@34:6', 'MAC references of V in LINES.mac (also in )KILL): ' + rv);
        const rt = pos(mr.macUses(mtext, 'TAB'));
        check(rt === 'TAB@3:0 TAB@29:14 TAB@34:8', 'MAC references of TAB in LINES.mac ("(TAB" after ",X I"): ' + rt);
        const r1 = pos(mr.macUses(mtext, ',0001'));
        check(r1 === ',0001@16:14 ,0001@22:14 ,0001@35:6', 'MAC references of ,0001 in LINES.mac: ' + r1);
        check(mr.macUses(mtext, 'LDA').length === 0 && mr.macUses(mtext, ',X').length === 0, 'MAC: LDA and ,X are defined nowhere in the file, so no references (LDA ,X is no label: a blank before the comma)');
        const at21 = mr.macNameAt(mtext, 20, 15);
        const dv = at21 && mr.macDefinitionOf(mtext, at21.name);
        check(dv && dv.line === 1 && dv.start === 0, 'MAC: the definition of V from "MIN V" on line 21 is line 2: ' + JSON.stringify(dv));
        check(mr.macDefinitionOf('RBLOAD=5\nLDA BLOAD\n', 'BLOAD') && mr.macDefinitionOf('RBLOAD=5\nLDA BLOAD\n', 'BLOAD').name === 'RBLOAD',
            'MAC: a symbol is known by its last five characters (BLOAD is RBLOAD, mac_symtab.c sym_norm)');
        const lab = pos(mr.macDefinitions("MSG,\t'HI'\nX=1;Y=2 % Z=3\nLDA Y\n"));
        check(lab === 'MSG@1:0 X@2:0 Y@2:4', 'MAC: NAME, is a label, ; starts a statement, nothing after %: ' + lab);
        check(mr.macRenameOk(mtext, 'V', 'W') && !mr.macRenameOk(mtext, 'V', 'TAB') && !mr.macRenameOk(mtext, 'V', 'LDA') && !mr.macRenameOk(mtext, 'V', 'LONGER')
            && !mr.macRenameOk(mtext, 'V', '12') && !mr.macRenameOk(mtext, 'LDA', 'W'),
            'MAC rename: a free name is taken; a name of the file, more than five characters, a number and a symbol not defined here are refused');
        // errors while typing (macProblems on what the real build of our mac says with -u): none on LINES.mac; on a text with
        // two undefined operands and an undefined instruction and operand, each name marked on its own line
        {
            const tmp = fs.mkdtempSync(path.join(require('os').tmpdir(), 'mac-check-test-'));
            const said = (t) => {
                const f = path.join(tmp, 'T.mac');
                fs.writeFileSync(f, t, 'latin1');
                const r = spawnSync(mac, ['-u', f], { encoding: 'latin1' });
                return mr.macProblems((r.stdout || '') + (r.stderr || ''), f, t).map((p) => (p.line + 1) + ':' + p.start + '-' + p.end + (p.error ? ' E ' : ' W ') + p.message).sort().join(' | ');
            };
            const good = said(mtext);
            check(good === '', 'MAC errors while typing: none on LINES.mac: ' + good);
            const bad = said('V=*;0\nLDA W\nSAT ZZ\nFOO BAR\n)FILL\n');
            check(bad === '2:4-5 E undefined operand: W | 3:4-6 E undefined operand: ZZ | 4:0-3 W undefined: FOO | 4:4-7 W undefined: BAR',
                'MAC errors while typing: the undefined operands W (line 2) and ZZ (line 3) are errors at the name, FOO and BAR undefined: ' + bad);
            fs.rmSync(tmp, { recursive: true, force: true });
        }
        // completion (macCompletions): the commands and permanent symbols of the help data and the symbols of LINES.mac, once each
        {
            const mc = mr.macCompletions(mtext, Object.keys(help.symbols), Object.keys(help.commands));
            const kd = (n) => (mc.find((c) => c.label === n) || {}).kind;
            check(kd(')FILL') === 'command' && kd('LDA') === 'symbol' && kd('V') === 'defined' && kd(',0001') === 'defined' && kd('TAB') === 'defined',
                'MAC completion offers )FILL, LDA, V, ,0001 and TAB: ' + [kd(')FILL'), kd('LDA'), kd('V'), kd(',0001'), kd('TAB')].join(','));
            check(mc.length === Object.keys(help.symbols).length + Object.keys(help.commands).length + 7, 'MAC completion: the help words and the 7 symbols of LINES.mac: ' + mc.length);
        }
        // the MAC listing tests/data/npl/LINES.lst (mac -L): the symbol column (82) defines, the statement column (91) is read
        const ltext = fs.readFileSync(path.join(__dirname, 'data', 'npl', 'LINES.lst'), 'latin1');
        const lout = pos(mr.macDefinitions(ltext, 'listing'));
        check(lout === 'V@3:82 TAB@4:82 ,0001@17:91 ,0003@21:91 ,0002@24:91 ,0004@26:91 ,0005@33:91', 'MAC listing outline of LINES.lst: ' + lout);
        const lv = pos(mr.macUses(ltext, 'V', 'listing'));
        check(lv === 'V@3:82 V@18:98 V@22:98 V@35:97', 'MAC listing references of V in LINES.lst (no word, address or ascii column): ' + lv);
        const lt = pos(mr.macUses(ltext, 'TAB', 'listing'));
        check(lt === 'TAB@4:82 TAB@30:108 TAB@35:99', 'MAC listing references of TAB in LINES.lst: ' + lt);
        const ld = mr.macDefinitionOf(ltext, 'V', 'listing');
        check(ld && ld.line === 2 && ld.start === 82, 'MAC listing: V is defined in the symbol column of row 3: ' + JSON.stringify(ld));
    }

    // the listing: columns, words, symbols
    const lst = [
        'source           addr    emitted words (octal)                     ascii          symbol   statement',
        '---------------- ------  ----------------------------------------- -------------- -------- ---------',
        'live.mac:2       000000  000000                                                   V        =*;0',
        'live.mac:3       000001                                                           S        =*',
        'live.mac:4       000001  044377                                                            LDA    V',
        'live.mac:20      000014  044105 046114 047454 020116 042055 030460 |HELLO, ND-10|          \'HELLO, ND-100\'',
        '                 000022  030047                                    |0\'|'
    ].join('\n');
    const L = (line, col) => hover.hoverFor(lst.split('\n')[line], col, lst, 'listing', help);
    const h1 = L(0, 3);
    check(h1 !== undefined && /source/.test(h1.markdown), 'hover on the column name source explains it');
    const h2 = L(0, 20);
    check(h2 !== undefined && /addr/.test(h2.markdown), 'hover on the column name addr explains it');
    const w = L(4, 26);
    check(w !== undefined && /044377/.test(w.markdown) && /decimal 18687/.test(w.markdown), 'hover on an octal word gives decimal: ' + (w && JSON.stringify(w.markdown)));
    const w2 = L(5, 34);
    check(w2 !== undefined && /046114/.test(w2.markdown) && /'L'/.test(w2.markdown), 'hover on 046114 shows its two characters');
    const s = L(3, 85);
    check(s !== undefined && /\*\*S\*\*/.test(s.markdown) && /000001/.test(s.markdown), 'hover on the symbol S in the label column says where it is defined: ' + (s && JSON.stringify(s.markdown)));
    const stmt = L(4, lst.split('\n')[4].indexOf('LDA') + 1);
    check(stmt === undefined || /LDA/.test(stmt.markdown), 'hover on LDA in the listing does not fail');
    const c = L(6, 27);
    check(c !== undefined && /000022|030047/.test(c.markdown), 'hover on a continuation row word works');

    // NPL and PLANC
    const n = hover.hoverNpl('INTEGER V', 3, help);
    check(n === undefined || /INTEGER/.test(n.markdown), 'hover on an NPL keyword does not fail');
    check(hover.hoverNpl('A:=V % INTEGER here', 14, help) === undefined, 'no hover inside an NPL comment');
    check(hover.hoverPlanc('ROUTINE R', 2, help) === undefined || true, 'hover on a PLANC keyword does not fail');

    // quick fixes (src/fixes.ts)
    const { fixFor } = require('../out/fixes.js');
    const src = ['SUBR S', 'S: E:=2213', 'EXIT', 'RBUS'];
    const f1 = fixFor('NPL002', src, 1, 3);
    check(f1 !== undefined && f1.kind === 'insert' && f1.line === 1 && f1.text === 'INTEGER E\n', 'NPL002 on E: declare INTEGER E after the SUBR line: ' + JSON.stringify(f1));
    check(fixFor('NPL002', ['SUBR S', 'S: GO LBL', 'RBUS'], 1, 7) === undefined, 'no declare fix for a jump target (GO LBL)');
    check(fixFor('NPL002', ['SUBR S', 'S: CALL SUB1', 'RBUS'], 1, 9) === undefined, 'no declare fix for a called routine');
    check(fixFor('NPL002', ['SUBR S', 'S: A:=TAB(1)', 'RBUS'], 1, 6) === undefined, 'no declare fix for an array use TAB(1)');
    check(fixFor('NPL002', ['A:=Q9'], 0, 3) === undefined, 'no declare fix outside a SUBR');
    const f2 = fixFor('NPL002', ['SUBR S', ' INTEGER V', ' S: A:=Z9', ' RBUS', ' SUBR T', ' T: A:=Y8', ' RBUS'], 5, 7);
    check(f2 !== undefined && f2.line === 5 && f2.text === ' INTEGER Y8\n', 'the declaration goes into the routine the error is in (the second SUBR), with its indentation: ' + JSON.stringify(f2));
    const f3 = fixFor('NPL010', ['SUBR S', 'S: A:=1', 'FI', 'RBUS'], 2, 0);
    check(f3 !== undefined && f3.kind === 'delete-line' && f3.line === 2, 'NPL010 on a line with only FI: remove the line');
    check(fixFor('NPL010', ['SUBR S', 'S: A:=1; FI', 'RBUS'], 1, 9) === undefined, 'no remove fix when the FI shares its line with a statement');
    check(fixFor('NPL001', src, 1, 3) === undefined, 'no fix for an error that has none');
}


// ---- 7. PLANC: run on PC: the command line the extension builds (src/plancrun.ts), run on probes with a real output -------------------
// planc-run compiles the probe to C, builds it and runs it; what it prints is compared with NAME.out, what the REAL PLANC-500
// program printed on the ND-500, the way tests/host/e2e_host.c compares (carriage returns out, one line feed added at the end).
// Twice: with planc-run's own runtime (the build tree), and with a folder laid out as in the package (runtime/planc_rt.h and
// runtime/libplanc.a).
function runOnPcChecks() {
    const run = require('../out/plancrun.js');
    const exe = process.platform === 'win32' ? '.exe' : '';
    const build = path.dirname(planc);
    const runProgram = path.join(build, 'src', 'planc', 'run', 'planc-run' + exe);
    const lib = path.join(build, 'src', 'planc', 'runtime', 'libplanc.a');
    if (!fs.existsSync(runProgram) || !fs.existsSync(lib)) {
        console.log('(no planc-run or libplanc.a beside ' + planc + '; PLANC: run on PC was not tested)');
        return;
    }
    const pkg = fs.mkdtempSync(path.join(require('os').tmpdir(), 'planc-pkg-'));
    fs.mkdirSync(path.join(pkg, 'runtime'));
    fs.copyFileSync(path.join(root, 'src', 'planc', 'runtime', 'planc_rt.h'), path.join(pkg, 'runtime', 'planc_rt.h'));
    fs.copyFileSync(lib, path.join(pkg, 'runtime', 'libplanc.a'));
    check(run.bundledRuntime(pkg) === path.join(pkg, 'runtime'), 'the runtime folder of a package is found');
    check(run.bundledRuntime(path.join(pkg, 'runtime')) === undefined, 'a folder without runtime/ has no runtime');
    const cc = process.env.CC || 'gcc';
    // the program runs in a folder of its own: libplanc makes USERS.JSON, the SINTRAN users, where it runs
    const work = fs.mkdtempSync(path.join(require('os').tmpdir(), 'planc-run-'));
    for (const runtime of [undefined, run.bundledRuntime(pkg)]) {
        for (const probe of ['BE01', 'BE02']) {
            const src = path.join(root, 'tests', 'oracle', 'be', probe + '.PLNC');
            const line = run.runOnHostCommand(src, [], { run: runProgram, planc, cc, runtime });
            check(line.args[line.args.length - 1] === src && line.args.includes('-I'), probe + ': the source is last, its folder is given with -I');
            const r = spawnSync(line.command, line.args, { cwd: work, input: 'EXIT\n', encoding: 'latin1' });
            const want = fs.readFileSync(path.join(root, 'tests', 'oracle', 'be', probe + '.out'), 'latin1');
            const got = (r.stdout || '').replace(/\r/g, '') + '\n';
            check(r.status === 0 && got === want, probe + ' (runtime ' + (runtime || 'of the build') + '): printed what the real ND-500 program printed; status ' + r.status + ' ' + (r.stderr || ''));
        }
    }
    check(!fs.existsSync(path.join(process.cwd(), 'USERS.JSON')), 'run on PC left USERS.JSON in the folder the tests run in');
    fs.rmSync(work, { recursive: true, force: true });
    fs.rmSync(pkg, { recursive: true, force: true });
}

// ---- 8. PLANC: run on ND-500: the command line (src/plancrun.ts), and a real run where the tools are given ----------------------
// The run needs nd500-as and nd500x, which are built for Linux. On Windows the planc-run of a build inside WSL is started
// through wsl.exe; the test runs it when PLANC_RUN_WSL names it (a Linux path), with WSL_ND500X, WSL_SINTRAN_ROOT and WSL_NDLINK_PLANC_LIB
// (Linux paths too) given on its command line. On Linux it runs when ND500X, SINTRAN_ROOT and NDLINK_PLANC_LIB are set. What it
// prints must be NAME.out exactly, as in the gate src/ndtools/ndlink/tests/e2e_nd500.c.
function runOn500Checks() {
    const run = require('../out/plancrun.js');
    // the example paths are put together from pieces, so that no drive path or mount path stands in this file
    // (tools/check-paths.sh): drive('E') is the drive E with its colon, mnt('e') the folder WSL mounts it at
    const drive = (l) => l + ':';
    const mnt = (l) => '/' + 'mnt' + '/' + l;
    check(run.wslPath(drive('E') + '\\Dev\\a b\\X.PLNC') === mnt('e') + '/Dev/a b/X.PLNC', 'wslPath: a drive path');
    check(run.wslPath(drive('c') + '/x/y') === mnt('c') + '/x/y', 'wslPath: a drive path with slashes, the letter in lower case');
    check(run.wslPath('/srv/u/x') === '/srv/u/x', 'wslPath: a Linux path stays');
    const w = run.runOn500Command(drive('E') + '\\p\\T.PLNC', [], { run: '/b/planc-run', nd500x: '/e/nd500x', libraries: ['/l/MON.NRF'], inputs: ['42'] }, true);
    check(w.command === 'wsl.exe' && w.args[0] === '--' && w.args[1] === '/b/planc-run', 'Windows: planc-run is started through wsl.exe');
    check(w.args.join(' ') === '-- /b/planc-run --on 500 --nd500x /e/nd500x -l /l/MON.NRF --input 42 -I ' + mnt('e') + '/p ' + mnt('e') + '/p/T.PLNC', 'Windows: the arguments, the source as a WSL path: ' + w.args.join(' '));
    const l = run.runOn500Command('/p/T.PLNC', [], { run: '/b/planc-run', libraries: [], inputs: [] }, false);
    check(l.command === '/b/planc-run' && l.args.join(' ') === '--on 500 -I /p /p/T.PLNC', 'Linux: planc-run as it is: ' + l.args.join(' '));
    // a run in a terminal of its own (PLANC: run on ND-500): with no fixed lines the program reads that terminal (--terminal); with
    // fixed lines it reads those and --terminal is not given (planc-run refuses the two together)
    const t5 = run.runOn500Command('/p/T.PLNC', [], { run: '/b/planc-run', libraries: [], inputs: [], terminal: true }, false);
    check(t5.args.join(' ') === '--on 500 --terminal -I /p /p/T.PLNC', 'ND-500, the terminal: ' + t5.args.join(' '));
    const f5 = run.runOn500Command('/p/T.PLNC', [], { run: '/b/planc-run', libraries: [], inputs: ['42'], terminal: true }, false);
    check(f5.args.join(' ') === '--on 500 --input 42 -I /p /p/T.PLNC', 'ND-500, fixed lines win over the terminal: ' + f5.args.join(' '));

    const windows = process.platform === 'win32';
    const runProgram = windows ? process.env.PLANC_RUN_WSL : path.join(path.dirname(planc), 'src', 'planc', 'run', 'planc-run');
    // on Windows the Linux paths come from WSL_ND500X, WSL_ND100X ...: the plain names (ND100X) are the Windows programs other
    // checks of this file use (the NPL debug test)
    const env = (n) => process.env[(windows ? 'WSL_' : '') + n] || '';
    if (!runProgram || !env('ND500X') || !env('SINTRAN_ROOT') || !env('NDLINK_PLANC_LIB')) {
        console.log('(run on ND-500 not run: ' + (windows ? 'PLANC_RUN_WSL, WSL_' : '') + 'ND500X, SINTRAN_ROOT and NDLINK_PLANC_LIB are needed)');
        return;
    }
    for (const probe of ['BE01', 'BE02']) {
        const src = path.join(root, 'tests', 'oracle', 'be', probe + '.PLNC');
        const line = run.runOn500Command(src, [], { run: runProgram, nd500x: env('ND500X'), sintranRoot: env('SINTRAN_ROOT'), plancLib: env('NDLINK_PLANC_LIB'), libraries: [], inputs: [] }, windows);
        const r = spawnSync(line.command, line.args, { encoding: 'latin1' });
        const want = fs.readFileSync(path.join(root, 'tests', 'oracle', 'be', probe + '.out'), 'latin1');
        check(r.status === 0 && r.stdout === want, probe + ' on the ND-500: printed what the real compiler' + "'" + 's program printed; status ' + r.status + ' ' + (r.stderr || ''));
    }
    // the program reads what comes on planc-run's standard input (--terminal): tests/run/LIVE1.PLNC reads a number and prints it
    // twice. The ctest planc_run_terminal_500 gives the line only after the prompt has come; here it is there from the start.
    {
        const src = path.join(root, 'tests', 'run', 'LIVE1.PLNC');
        const line = run.runOn500Command(src, [], { run: runProgram, nd500x: env('ND500X'), sintranRoot: env('SINTRAN_ROOT'), plancLib: env('NDLINK_PLANC_LIB'), libraries: [], inputs: [], terminal: true }, windows);
        const r = spawnSync(line.command, line.args, { encoding: 'latin1', input: '21\n' });
        check(r.status === 0 && r.stdout === 'NUMBER? 42\n\n', 'LIVE1 on the ND-500 read 21 from the terminal; status ' + r.status + ' [' + r.stdout + '] ' + (r.stderr || ''));
    }
    console.log('PLANC: run on ND-500 ran BE01 and BE02' + (windows ? ' through wsl.exe' : ''));
}

// ---- 9. PLANC: run on ND-100: the command line, and a real run where the tools are given -------------------------------------
// As for the ND-500: on Windows through wsl.exe with PLANC_RUN_WSL; WSL_ND100X and WSL_ND100_IMAGE name the emulator and the pack image
// (Linux paths). One SINTRAN boot per run (about 20 to 30 seconds, measured 2026-11-02). What it prints must be NAME.out of
// tests/oracle100 exactly, as in the gate src/planc/be-nd100/tests/e2e_nd100.c.
function runOn100Checks() {
    const run = require('../out/plancrun.js');
    const drive = (l) => l + ':';
    const mnt = (l) => '/' + 'mnt' + '/' + l;
    const w = run.runOn100Command(drive('E') + '\\p\\HELLO.PLNC', [], { run: '/b/planc-run', nd100x: '/e/nd100x', image: '/i/PACK.IMG', inputs: ['7'] }, true);
    check(w.command === 'wsl.exe' && w.args.join(' ') === '-- /b/planc-run --on 100 --nd100x /e/nd100x --image /i/PACK.IMG --input 7 -I ' + mnt('e') + '/p ' + mnt('e') + '/p/HELLO.PLNC', 'ND-100, Windows: the arguments: ' + w.args.join(' '));
    const l = run.runOn100Command('/p/HELLO.PLNC', [], { run: '/b/planc-run', inputs: [] }, false);
    check(l.command === '/b/planc-run' && l.args.join(' ') === '--on 100 -I /p /p/HELLO.PLNC', 'ND-100, Linux: ' + l.args.join(' '));
    const t1 = run.runOn100Command('/p/HELLO.PLNC', [], { run: '/b/planc-run', inputs: [], terminal: true }, false);
    check(t1.args.join(' ') === '--on 100 --terminal -I /p /p/HELLO.PLNC', 'ND-100, the terminal: ' + t1.args.join(' '));
    const f1 = run.runOn100Command('/p/HELLO.PLNC', [], { run: '/b/planc-run', inputs: ['7'], terminal: true }, false);
    check(f1.args.join(' ') === '--on 100 --input 7 -I /p /p/HELLO.PLNC', 'ND-100, fixed lines win over the terminal: ' + f1.args.join(' '));
    const k1 = run.runOn100Command('/p/HELLO.PLNC', [], { run: '/b/planc-run', inputs: [], terminal: true, keepMachine: true }, false);
    check(k1.args.join(' ') === '--on 100 --terminal --keep-machine -I /p /p/HELLO.PLNC', 'ND-100, the kept machine: ' + k1.args.join(' '));
    // debugging on the ND-100: --debug and --work in front of the folders and the source; the attach request names the map
    // planc-run writes into the work folder and the source as planc-run was given it
    const dl = run.debugOn100Command('/p/N100A.PLNC', [], { run: '/b/planc-run', inputs: ['7'] }, false, 4712, '/tmp/w');
    check(dl.args.join(' ') === '--on 100 --input 7 --debug 4712 --work /tmp/w -I /p /p/N100A.PLNC', 'ND-100 debug, Linux: ' + dl.args.join(' '));
    const dw = run.debugOn100Command(drive('E') + '\\p\\N100A.PLNC', [], { run: '/b/planc-run', inputs: [] }, true, 4712, '/tmp/w');
    check(dw.command === 'wsl.exe' && dw.args.join(' ') === '-- /b/planc-run --on 100 --debug 4712 --work /tmp/w -I ' + mnt('e') + '/p ' + mnt('e') + '/p/N100A.PLNC', 'ND-100 debug, Windows: ' + dw.args.join(' '));
    const al = run.plancAttachArguments('/p/N100A.PLNC', '/tmp/w', false);
    check(al.mapFile === '/tmp/w/N100A.srcmap' && al.sourceFile === '/p/N100A.PLNC' && al.programFromFirstStop === true && al.radix === 'octal', 'attach, Linux: ' + JSON.stringify(al));
    // the radix (setting ndlang.debug.radix): sent as "radix" in the attach of both machines, octal unless the setting says decimal or hex
    for (const r of ['octal', 'decimal', 'hex']) {
        check(run.debugRadix(r) === r, 'debugRadix ' + r + ': ' + run.debugRadix(r));
        check(run.plancAttachArguments('/p/N100A.PLNC', '/tmp/w', false, run.debugRadix(r)).radix === r, 'ND-100 attach radix ' + r);
        check(run.plancAttachArguments500('/p/BE01.PLNC', '/tmp/w', false, run.debugRadix(r)).radix === r, 'ND-500 attach radix ' + r);
        const cmd = run.radixConsoleCommand(r);
        check(cmd.expression === 'radix ' + r && cmd.context === 'repl', 'radix console command ' + r + ': ' + JSON.stringify(cmd));
    }
    check(run.debugRadix(undefined) === 'octal' && run.debugRadix('roman') === 'octal' && run.debugRadix('') === 'octal', 'debugRadix: anything else is octal');
    check(run.DEBUG_RADIXES.join(' ') === 'octal decimal hex', 'DEBUG_RADIXES: ' + run.DEBUG_RADIXES.join(' '));
    {
        const pkg = JSON.parse(require('fs').readFileSync(require('path').join(__dirname, '..', 'package.json'), 'utf8'));
        const setting = pkg.contributes.configuration.properties['ndlang.debug.radix'];
        check(setting && setting.default === 'octal' && setting.enum.join(' ') === 'octal decimal hex', 'setting ndlang.debug.radix: ' + JSON.stringify(setting));
        check(pkg.contributes.commands.some((c) => c.command === 'ndl.debug.radix' && /^NDL: debugger radix/.test(c.title)), 'command ndl.debug.radix is not contributed');
    }
    const aw = run.plancAttachArguments(drive('E') + '\\p\\N100A.PLNC', '/tmp/w', true);
    check(aw.mapFile === '/tmp/w/N100A.srcmap' && aw.sourceFile === mnt('e') + '/p/N100A.PLNC', 'attach, Windows: ' + JSON.stringify(aw));
    // debugging on the ND-500: the same places for --debug and --work; the map is WORK/NAME.map (src/planc/run/planc_run.c map_path)
    const d5 = run.debugOn500Command('/p/BE01.PLNC', [], { run: '/b/planc-run', libraries: [], inputs: [] }, false, 4512, '/tmp/w');
    check(d5.args.join(' ') === '--on 500 --debug 4512 --work /tmp/w -I /p /p/BE01.PLNC', 'ND-500 debug, Linux: ' + d5.args.join(' '));
    const d5w = run.debugOn500Command(drive('E') + '\\p\\BE01.PLNC', [], { run: '/b/planc-run', libraries: [], inputs: [] }, true, 4512, '/tmp/w');
    check(d5w.command === 'wsl.exe' && d5w.args.join(' ') === '-- /b/planc-run --on 500 --debug 4512 --work /tmp/w -I ' + mnt('e') + '/p ' + mnt('e') + '/p/BE01.PLNC', 'ND-500 debug, Windows: ' + d5w.args.join(' '));
    const a5 = run.plancAttachArguments500(drive('E') + '\\p\\BE01.PLNC', '/tmp/w', true);
    check(a5.mapFile === '/tmp/w/BE01.map' && a5.sourceFile === mnt('e') + '/p/BE01.PLNC' && a5.programFromFirstStop === undefined, 'ND-500 attach, Windows: ' + JSON.stringify(a5));
    check(run.windowsPath(mnt('e') + '/p/N100A.PLNC') === drive('E') + '\\p\\N100A.PLNC' && run.windowsPath('/tmp/x') === '/tmp/x', 'windowsPath');
    // debugging on the PC: gdb and gdbserver beside a C compiler given as a path, the settings first, else the bare names
    const wcc = drive('C') + '\\w64devkit\\bin\\gcc.exe';
    const tw = run.hostDebugTools(wcc, '', '', true);
    check(tw.gdb === drive('C') + '\\w64devkit\\bin\\gdb.exe' && tw.gdbserver === drive('C') + '\\w64devkit\\bin\\gdbserver.exe', 'PC debug tools, Windows: ' + JSON.stringify(tw));
    const tl = run.hostDebugTools('gcc', '', '', false);
    check(tl.gdb === 'gdb' && tl.gdbserver === 'gdbserver', 'PC debug tools, Linux PATH: ' + JSON.stringify(tl));
    const tp = run.hostDebugTools('/usr/bin/gcc', '/opt/gdb', ' ', false);
    check(tp.gdb === '/opt/gdb' && tp.gdbserver === '/usr/bin/gdbserver', 'PC debug tools, settings: ' + JSON.stringify(tp));
    // the command line: --debug, --work and --gdbserver in front of the folders (src/planc/run/planc_run.c reads them on host)
    const dh = run.debugOnHostCommand('/p/T1002.PLNC', [], { run: '/b/planc-run', planc: '/b/planc', cc: 'gcc' }, 'gdbserver', 4613, '/tmp/pc');
    check(dh.command === '/b/planc-run' && dh.args.join(' ') === '--on host --planc /b/planc --cc gcc --debug 4613 --work /tmp/pc --gdbserver gdbserver -I /p /p/T1002.PLNC', 'PC debug line: ' + dh.args.join(' '));
    check(run.hostProgram('/p/T1002.PLNC', '/tmp/pc', false) === '/tmp/pc/T1002' &&
        run.hostProgram(drive('E') + '\\p\\T1002.PLNC', drive('C') + '\\t\\pc', true) === drive('C') + '\\t\\pc\\T1002.exe', 'PC debug program');
    // gdbserver's own line (measured: "Listening on port 4631"), not a port that only starts the same
    check(run.gdbserverListening('Process /tmp/pc/T1002 created; pid = 7\nListening on port 4613\n', 4613) &&
        !run.gdbserverListening('Listening on port 46130\n', 4613) && !run.gdbserverListening('planc-run: the program waits for gdb on port 4613', 4613), 'gdbserver listening');
    const cd = run.cppdbgConfiguration('/p/T1002.PLNC', '/tmp/pc/T1002', 'gdb', 4613);
    check(cd.type === 'cppdbg' && cd.request === 'launch' && cd.MIMode === 'gdb' && cd.miDebuggerPath === 'gdb' &&
        cd.miDebuggerServerAddress === 'localhost:4613' && cd.program === '/tmp/pc/T1002' && cd.stopAtEntry === false, 'cppdbg configuration: ' + JSON.stringify(cd));
    {
        const pkg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8'));
        const planc = pkg.contributes.debuggers.find((d) => d.type === 'planc');
        check(planc.configurationAttributes.attach.properties.machine.enum.includes('host'), 'debug type planc has no machine host');
        check(pkg.contributes.commands.some((c) => c.command === 'ndl.planc.debugOnPc'), 'command ndl.planc.debugOnPc is not contributed');    }
    const moved = run.changePaths({ seq: 3, body: { stackFrames: [{ line: 12, source: { path: mnt('e') + '/p/A.PLNC', name: 'A.PLNC' } }] }, arguments: { sourceFile: mnt('e') + '/p/A.PLNC', mapFile: '/tmp/w/A.srcmap' } }, run.windowsPath);
    check(moved.body.stackFrames[0].source.path === drive('E') + '\\p\\A.PLNC' && moved.body.stackFrames[0].source.name === 'A.PLNC' &&
        moved.arguments.sourceFile === drive('E') + '\\p\\A.PLNC' && moved.arguments.mapFile === '/tmp/w/A.srcmap' && moved.seq === 3, 'changePaths: ' + JSON.stringify(moved));

    const windows = process.platform === 'win32';
    const runProgram = windows ? process.env.PLANC_RUN_WSL : path.join(path.dirname(planc), 'src', 'planc', 'run', 'planc-run');
    // on Windows the Linux paths come from WSL_ND500X, WSL_ND100X ...: the plain names (ND100X) are the Windows programs other
    // checks of this file use (the NPL debug test)
    const env = (n) => process.env[(windows ? 'WSL_' : '') + n] || '';
    if (!runProgram || !env('ND100X') || !env('ND100_IMAGE')) {
        console.log('(run on ND-100 not run: ' + (windows ? 'PLANC_RUN_WSL, WSL_' : '') + 'ND100X and ND100_IMAGE are needed)');
        return;
    }
    const src = path.join(root, 'tests', 'oracle100', 'HELLO.PLNC');
    const line = run.runOn100Command(src, [], { run: runProgram, nd100x: env('ND100X'), image: env('ND100_IMAGE'), inputs: [] }, windows);
    const start = Date.now();
    const r = spawnSync(line.command, line.args, { encoding: 'latin1' });
    const want = fs.readFileSync(path.join(root, 'tests', 'oracle100', 'HELLO.out'), 'latin1');
    check(r.status === 0 && r.stdout === want, 'HELLO on the ND-100: printed what the real compiler' + "'" + 's program printed; status ' + r.status + ' ' + (r.stderr || ''));
    console.log('PLANC: run on ND-100 ran HELLO' + (windows ? ' through wsl.exe' : '') + ' in ' + Math.round((Date.now() - start) / 1000) + ' s');
}

// ---- 10. PLANC: run on all three: the page that compares the outputs (allThreeReport, src/plancrun.ts) -------------------------
function allThreeChecks() {
    const run = require('../out/plancrun.js');
    check(run.comparable('A\r\nB\r\n\n') === 'A\nB', 'comparable: carriage returns and the line ends at the end go');
    check(run.firstDifference('A\nB\n', 'A\r\nB') === 0, 'firstDifference: the same text with other line ends');
    check(run.firstDifference('A\nB\nC', 'A\nX\nC') === 2, 'firstDifference: line 2');
    check(run.firstDifference('A\nB', 'A') === 2, 'firstDifference: one text is shorter');
    const page = run.allThreeReport('T.PLNC', [
        { machine: 'PC', status: 0, stdout: 'HELLO\r\n', stderr: '' },
        { machine: 'ND-500', status: 0, stdout: 'HELLO\n', stderr: '' },
        { machine: 'ND-100', status: 0, stdout: 'HELLA\n', stderr: '' }]);
    check(page.includes('PC and ND-500: the same'), 'the page: PC and ND-500 the same');
    check(page.includes('PC and ND-100: differ first on line 1') && page.includes('ND-100: "HELLA"'), 'the page: PC and ND-100 differ on line 1, with the line');
    const failed = run.allThreeReport('T.PLNC', [
        { machine: 'PC', status: 0, stdout: 'X', stderr: '' },
        { machine: 'ND-500', status: 5, stdout: '', stderr: 'planc-run: --on 500 needs the emulator nd500x' }]);
    check(failed.includes('PC and ND-500: not compared') && failed.includes('needs the emulator nd500x'), 'the page: a run that failed is named with its error output');
}

// ---- 11. PLANC: the three views beside the file (planc.show500, show100, showC in src/planc.ts) ---------------------------
// The views run planc with these arguments and show the file it writes; here the same command lines on a tutorial program.
function plancViewChecks() {
    const src = path.join(root, "tests", "tutorial", "ch02", "T0201.PLNC");
    const dir = fs.mkdtempSync(path.join(require("os").tmpdir(), "planc-view-test-"));
    const views = [[["--target", "500"], "# ND-500 code for PLANC module NUMBERS"], [["--target", "100"], "# module NUMBERS: ND-100 code"], [["--emit", "c"], "/* C code for PLANC module NUMBERS"]];
    for (let i = 0; i < views.length; i++) {
        const out = path.join(dir, "v" + i);
        const r = spawnSync(planc, views[i][0].concat([src, "-o", out]), { encoding: "latin1" });
        const text = fs.existsSync(out) ? fs.readFileSync(out, "latin1") : "";
        check(r.status === 0 && text.startsWith(views[i][1]), "view " + views[i][0].join(" ") + ": planc writes the text the view shows (status " + r.status + ")");
    }
    fs.rmSync(dir, { recursive: true, force: true });
}

// The map between a source file and its assembly view (src/asmlines.ts), built from the real -g output of the three
// compilers that write line information, saved as test data: tests/data/c/lines.c with nd100-nd-bsd-pcc -g -S
// (lines.nd100-g.s) and nd500-cc -g -S (lines.nd500-g.s), tests/data/planc/LINES.PLNC with planc -g --target 100 and 500
// (LINES.nd100-g.s, LINES.nd500-g.s). The expected ranges are read off those files by line number; both directions, a line with no code,
// and the setup code before the first mark of a function (no line).
function asmLineMapChecks() {
    const a = require('../out/asmlines.js');
    const data = path.join(__dirname, 'data');
    const r = (map, line) => JSON.stringify(map.rangesOf(line).map((x) => [x.first, x.last]));
    function cases(name, map, ranges, owners) {
        for (let i = 0; i < ranges.length; i++) {
            check(r(map, ranges[i][0]) === JSON.stringify(ranges[i][1]), name + ': source line ' + ranges[i][0] + ' is assembly ' + JSON.stringify(ranges[i][1]) + ' (' + r(map, ranges[i][0]) + ')');
        }
        for (let i = 0; i < owners.length; i++) {
            check(map.sourceOf(owners[i][0]) === owners[i][1], name + ': assembly line ' + owners[i][0] + ' belongs to source line ' + owners[i][1] + ' (' + map.sourceOf(owners[i][0]) + ')');
        }
    }
    const c100 = a.buildAsmLineMap('c-nd100', fs.readFileSync(path.join(data, 'c', 'lines.nd100-g.s'), 'latin1'));
    cases('map C ND-100', c100,
        [[3, [[33, 35], [36, 40]]],     // the opening brace: two marks
         [4, [[41, 47]]],               // return a * 2
         [5, [[48, 53]]],               // the closing brace, up to #ENDFTN, not into the head of sum
         [6, []],                       // the empty line between the functions: no mark, no code
         [17, [[122, 132]]],            // t = t + twice(i), and the label L271 before the next mark
         [13, [[99, 101]]]],            // an empty line inside the loop: a mark and its label, no instruction
        [[25, 0], [60, 0], [64, 0],     // the prologue before the first mark of each function: no line
         [44, 4], [127, 17], [54, 0], [181, 22]]);
    const c500 = a.buildAsmLineMap('c-nd500', fs.readFileSync(path.join(data, 'c', 'lines.nd500-g.s'), 'latin1'));
    cases('map C ND-500', c500,
        [[4, [[25, 28]]], [5, [[29, 31]]], [6, []], [11, [[43, 45]]], [17, [[60, 65]]], [20, [[76, 81]]]],
        [[22, 0], [37, 0], [32, 0], [27, 4], [62, 17], [88, 22], [89, 0]]); // 22 and 37 are "ents" before the first mark
    const p100text = fs.readFileSync(path.join(data, 'planc', 'LINES.nd100-g.s'), 'latin1');
    const p100 = a.buildAsmLineMap('planc-nd100', p100text);
    cases('map PLANC ND-100', p100,
        [[6, [[29, 32]]],               // @ * 2 RETURN, up to the pointer words Lp0
         [10, [[42, 46]]],              // IF ... THEN: the test only
         [12, [[62, 65]]],              // ENDIF: its mark and the labels behind the IF, no instruction
         [11, [[47, 61]]], [13, [[66, 80]]], [21, [[118, 124]]],
         [20, [[113, 117], [125, 132]]],// FOR: the start, and the step and test of the loop up to the mark of ENDFOR
         [22, [[133, 137]]],            // ENDFOR: its mark and the labels behind the loop
         [17, [[101, 109]]],             // INISTACK stack: SAX 0, the call of 5INIT and its five words
         [19, []]],                     // an empty line
        // the .globl list of the names (planc -g puts it first) and the .stabs lines of the variables (0x26) and the routines (0x24) belong to no source line
        [[3, 0], [25, 0], [15, 0], [35, 0], [38, 0], [33, 0], [100, 0], [103, 17], [49, 11], [119, 21], [127, 20], [135, 22]]);
    // planc -g on the ND-500 (planc -g LINES.PLNC): ".stabd 0104,0,LINE" with LINE in octal; nd500-as assembles the text
    const p500text = fs.readFileSync(path.join(data, 'planc', 'LINES.nd500-g.s'), 'latin1');
    const p500 = a.buildAsmLineMap('planc-nd500', p500text);
    cases('map PLANC ND-500', p500,
        [[6, [[24, 26]]],               // @ * 2 RETURN, up to the order mark planc_sync1_t in front of the next routine
         [10, [[33, 35]]], [11, [[36, 42]]],
         [12, [[43, 45]]],              // ENDIF (mark 014): the labels behind the IF
         [13, [[46, 53]]],              // the last OUTPUT and the RET of ENDROUTINE, up to planc_sync2_t
         [17, [[59, 61]]],              // INISTACK stack (mark 021): INIT
         [18, [[62, 63]]], [20, [[64, 66], [73, 74]]], [21, [[67, 72]]],
         [22, [[75, 78]]],              // ENDFOR (mark 026): the labels behind the loop
         [23, [[79, 83]]],              // total show, and the end of the program, up to planc_sync3_t
         [19, []]],                     // an empty line
        [[21, 0], [23, 0], [30, 0],     // ENTS and the store of the in-value, before the first mark of a routine
         // the .stabs lines of the source file, the routines (044) and the variables (046) belong to no source line
         [2, 0], [20, 0], [29, 0], [58, 0], [101, 0], [102, 0], [103, 0],
         [54, 0], [84, 0], [85, 0], [60, 17], [74, 20], [81, 23]]);
    // planc -g --emit c LINES.PLNC -o LINES.host-g.c: "#line N" in front of every C line of source line N, and after each
    // routine body and after INISTACK a #line back to the C file, which names the line after itself
    const hosttext = fs.readFileSync(path.join(data, 'planc', 'LINES.host-g.c'), 'latin1');
    const host = a.buildAsmLineMap('planc-c', hosttext);
    cases('map PLANC C', host,
        [[17, [[160, 161]]],             // INISTACK stack: the one line planc_init
         [11, [[94, 117]]],              // the OUTPUT: eleven C lines and the line that sets DATA, each with its own #line, one range
         [12, [[118, 119]]],              // ENDIF: the label J1 the IF jumps to
         [20, [[168, 173], [196, 201]]], // FOR: the start and the label, and the step and test of the loop
         [21, [[174, 195]]], [23, [[202, 213]]],
         [22, []],                       // ENDFOR: only labels no goto names, which the C text leaves out
         [19, []]],                      // an empty line
        [[88, 0], [71, 0], [72, 0], [141, 0], [162, 0], [215, 0], // the routine heads, and the lines back to the C file
         // -g: the DATA line once the frame is there, and the one after INISTACK, belong to no source line; the DATA line
         // in front of the first code line of a source line belongs to that line
         [56, 0], [89, 0], [163, 0], [91, 10], [95, 11],
         [93, 10], [183, 21], [161, 17], [119, 12]]);
    // NPL: npl --messages=modern --map=LINES.map - < LINES.npl > LINES.mac (tests/data/npl), and mac -L of the text the view
    // shows (the MAC text without its empty first line and the %, )LINE, % end; saved as VIEW.mac) into LINES.lst
    const t = require('../out/tasks.js');
    const nplDir = path.join(data, 'npl');
    const macRaw = fs.readFileSync(path.join(nplDir, 'LINES.mac'), 'latin1');
    const nplMap = fs.readFileSync(path.join(nplDir, 'LINES.map'), 'latin1');
    const view = t.nplPreview(macRaw, '', nplMap);
    check(view.text === t.previewText(macRaw, ''), 'map NPL: the view text with the map is the view text without it');
    check(view.owners.length === view.text.split('\n').length, 'map NPL: one owner for every line of the view (' + view.owners.length + ')');
    const macView = a.buildGivenLineMap(view.owners);
    cases('map NPL MAC', macView,
        [[2, [[1, 1]]],                  // INTEGER V: V=*;0
         [3, [[2, 14]]],                 // the array: its label and its twelve words
         [5, [[15, 15]]], [7, [[17, 19]]], [9, [[21, 22]]],
         [10, [[23, 27]]],               // FOR: COPY, the label of the loop, the test
         [11, [[28, 28]]], [12, [[29, 31]]], [13, [[32, 34]]],
         [1, []], [4, []]],              // SUBR S, and the empty line: no MAC line
        [[35, 0], [16, 6], [26, 10]]);
    // the same with a message on top: the message line and the empty line after it belong to no line
    const withMessage = t.nplPreview(macRaw, '-:7:3: warning: something\n', nplMap);
    check(withMessage.owners[0] === 0 && withMessage.owners[1] === 0 && withMessage.owners[2] === 2, 'map NPL: the message lines on top belong to no line');
    const lstText = fs.readFileSync(path.join(nplDir, 'LINES.lst'), 'latin1');
    const lst = a.buildGivenLineMap(t.listingOwners(lstText, view.owners));
    cases('map NPL listing', lst,
        [[3, [[4, 16]]], [7, [[19, 21]]], [10, [[25, 29]]], [1, []]],
        [[1, 0], [2, 0], [3, 2], [30, 11]]);
    if (fs.existsSync(npl) || npl === 'npl') {
        const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'npl-map-test-'));
        const r = spawnSync(npl, ['--messages=modern', '--map=' + path.join(dir, 'LINES.map'), '-'],
            { input: fs.readFileSync(path.join(nplDir, 'LINES.npl'), 'latin1'), encoding: 'latin1' });
        const now = fs.existsSync(path.join(dir, 'LINES.map')) ? fs.readFileSync(path.join(dir, 'LINES.map'), 'latin1') : '';
        // standard output on Windows is a text stream: every line end comes as CR LF there; the view takes the CR out (nplPreview)
        check(r.status === 0 && r.stdout.replace(/\r/g, '') === macRaw && now === nplMap, 'map NPL: npl writes LINES.mac and LINES.map as saved (status ' + r.status + ')');
        if (fs.existsSync(mac) || mac === 'mac') {
            fs.writeFileSync(path.join(dir, 'VIEW.mac'), view.text, 'latin1');
            const m = spawnSync(mac, ['-L', 'LINES.lst', 'VIEW.mac'], { cwd: dir, encoding: 'latin1' });
            const lstNow = fs.existsSync(path.join(dir, 'LINES.lst')) ? fs.readFileSync(path.join(dir, 'LINES.lst'), 'latin1').replace(/\r/g, '') : '';
            check(m.status === 0 && lstNow === lstText, 'map NPL: mac -L writes LINES.lst as saved (status ' + m.status + ')');
        }
        fs.rmSync(dir, { recursive: true, force: true });
    }
    // Listing rows of more than one line: TEXT.npl is lines 27 to 29 of the real SINTRAN source PH-P2-MEMTOF.NPL (NDInsight
    // SINTRAN/NPL-SOURCE/NPL), without the address column of that listing. Each text is one MAC line of 16, 24 and 18 words,
    // the same sizes the real listing shows (LMSG1 at 030256, LMSG2 at 030276, LMSG3 at 030326, LMSG4 at 030350); mac -L puts
    // six words in a row, so the rows go on in 2, 3 and 2 more lines that have no place, only an address. Made the same way
    // as LINES: npl --messages=modern --map=TEXT.map - < TEXT.npl > TEXT.mac, and mac -L TEXT.lst of the view text.
    const textMac = fs.readFileSync(path.join(nplDir, 'TEXT.mac'), 'latin1');
    const textMap = fs.readFileSync(path.join(nplDir, 'TEXT.map'), 'latin1');
    const textView = t.nplPreview(textMac, '', textMap);
    const textLst = fs.readFileSync(path.join(nplDir, 'TEXT.lst'), 'latin1');
    check(/^ {17}000006  /.test(textLst.split('\n')[4]) && /^ {17}000042  /.test(textLst.split('\n')[10]), 'map NPL text: TEXT.lst has rows that go on (lines 5 and 11)');
    cases('map NPL text listing', a.buildGivenLineMap(t.listingOwners(textLst, textView.owners)),
        [[1, [[3, 6]]],                  // LMSG1=* and its text in three rows
         [2, [[7, 11]]],                 // LMSG2=* and its text in four rows
         [3, [[12, 15]]]],               // LMSG3=* and its text in three rows
        [[1, 0], [2, 0], [5, 1], [6, 1], [11, 2], [15, 3], [16, 0]]);
    if (fs.existsSync(npl) || npl === 'npl') {
        const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'npl-text-test-'));
        const r = spawnSync(npl, ['--messages=modern', '--map=' + path.join(dir, 'TEXT.map'), '-'],
            { input: fs.readFileSync(path.join(nplDir, 'TEXT.npl'), 'latin1'), encoding: 'latin1' });
        const now = fs.existsSync(path.join(dir, 'TEXT.map')) ? fs.readFileSync(path.join(dir, 'TEXT.map'), 'latin1') : '';
        check(r.status === 0 && r.stdout.replace(/\r/g, '') === textMac && now === textMap, 'map NPL text: npl writes TEXT.mac and TEXT.map as saved (status ' + r.status + ')');
        if (fs.existsSync(mac) || mac === 'mac') {
            fs.writeFileSync(path.join(dir, 'VIEW.mac'), textView.text, 'latin1');
            const m = spawnSync(mac, ['-L', 'TEXT.lst', 'VIEW.mac'], { cwd: dir, encoding: 'latin1' });
            const lstNow = fs.existsSync(path.join(dir, 'TEXT.lst')) ? fs.readFileSync(path.join(dir, 'TEXT.lst'), 'latin1').replace(/\r/g, '') : '';
            check(m.status === 0 && lstNow === textLst, 'map NPL text: mac -L writes TEXT.lst as saved (status ' + m.status + ')');
        }
        fs.rmSync(dir, { recursive: true, force: true });
    }
    // planc of this repository still writes the same marks for LINES.PLNC, on both machines and in the C text
    if (fs.existsSync(planc) || planc === 'planc') {
        const saved = [['LINES.nd100-g.s', ['-g', '--target', '100'], p100text], ['LINES.nd500-g.s', ['-g', '--target', '500'], p500text],
            ['LINES.host-g.c', ['-g', '--emit', 'c'], hosttext]];
        for (let i = 0; i < saved.length; i++) {
            const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'asm-map-test-'));
            const out = path.join(dir, saved[i][0]);
            fs.copyFileSync(path.join(data, 'planc', 'LINES.PLNC'), path.join(dir, 'LINES.PLNC'));
            // the output named as in the folder: the C text names its own file in its #line lines
            const run = spawnSync(planc, saved[i][1].concat(['LINES.PLNC', '-o', saved[i][0]]), { cwd: dir, encoding: 'latin1' });
            const now = fs.existsSync(out) ? fs.readFileSync(out, 'latin1') : '';
            check(run.status === 0 && now === saved[i][2], 'map PLANC: planc ' + saved[i][1].join(' ') + ' writes ' + saved[i][0] + ' as saved (status ' + run.status + ')');
            fs.rmSync(dir, { recursive: true, force: true });
        }
    }
}

// ---- 12. The ND-lang settings window (src/settingsview.ts): a file picked in the Windows dialog for a path inside WSL ----------
// The paths are put together from pieces, so that no machine path stands in this file (tools/check-paths.sh).
function settingsWindowChecks() {
    const run = require('../out/plancrun.js');
    const BS = String.fromCharCode(92);
    const share = BS + BS + 'wsl.localhost' + BS + 'Ubuntu';
    check(run.pickedToWsl(share + BS + 'srv' + BS + 'x' + BS + 'nd500x') === '/srv/x/nd500x', 'settings window: a file on the WSL share gives its Linux path');
    check(run.pickedToWsl(BS + BS + 'wsl$' + BS + 'Ubuntu' + BS + 'opt' + BS + 'A.IMG') === '/opt/A.IMG', 'settings window: the older wsl$ share too');
    check(run.pickedToWsl(share) === '/', 'settings window: the share itself is the root');
    check(run.pickedToWsl('E' + ':' + BS + 'p' + BS + 'B.IMG') === '/' + 'mnt' + '/e/p/B.IMG', 'settings window: a file on a drive gives the folder WSL mounts it at');
    // every setting the window shows has a heading: the package must list the command and every setting must be readable
    const pkg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8'));
    check(pkg.contributes.commands.some((c) => c.command === 'ndl.settings'), 'settings window: the command is in the package');

    // the window's own table (src/settingsmodel.ts): every setting of package.json has a group and a label
    const sm = require('../out/settingsmodel.js');
    const missing = sm.missingFromWindow(pkg);
    check(missing.length === 0, 'settings window: every setting of package.json is in the window' + (missing.length ? ' (missing: ' + missing.join(', ') + ')' : ''));
    const contributed = sm.contributedSettings(pkg).map((c) => c.key);
    const stale = Object.keys(sm.SETTINGS).filter((k) => contributed.indexOf(k) < 0);
    check(stale.length === 0, 'settings window: the window names no setting the package does not have' + (stale.length ? ' (' + stale.join(', ') + ')' : ''));
    const groupIds = sm.GROUPS.map((g) => g.id);
    check(Object.keys(sm.SETTINGS).every((k) => groupIds.indexOf(sm.SETTINGS[k].group) >= 0), 'settings window: every setting is in a group that exists');
    check(groupIds.every((g) => Object.keys(sm.SETTINGS).some((k) => sm.SETTINGS[k].group === g)), 'settings window: no group is empty');
    for (const k of ['ndlang.c.nd100.compiler', 'ndlang.c.nd100.assembler', 'ndlang.c.nd500.compiler', 'ndlang.c.nd500.assembler']) {
        check(sm.SETTINGS[k] !== undefined && sm.SETTINGS[k].group === 'c' && sm.SETTINGS[k].wsl === true, 'settings window: ' + k + ' is a WSL setting in the group C compilers');
    }

    // fields as VS Code would give them: nothing set by the user
    const defaults = {};
    for (const c of sm.contributedSettings(pkg)) defaults[c.key] = c.defaultValue;
    const fieldsWin = sm.makeFields(pkg, true, (k) => ({ user: undefined, folder: undefined, value: defaults[k] }));
    const fieldsLinux = sm.makeFields(pkg, false, (k) => ({ user: undefined, folder: undefined, value: defaults[k] }));
    check(fieldsWin.length === contributed.length, 'settings window: one row per setting');
    const fw = (k) => fieldsWin.find((f) => f.key === k);
    const fl = (k) => fieldsLinux.find((f) => f.key === k);
    check(fw('planc.nd500.nd500x').wsl === true && fl('planc.nd500.nd500x').wsl === false, 'settings window: an ND-500 path is a WSL path on Windows only');
    check(fw('npl.tools.nd100x').wsl === false, 'settings window: the nd100x of NPL is a path on this computer');

    // what Check tests
    const ctx = { bundledPath: (n) => path.join(require('os').tmpdir(), 'no-such-package', n), workspaceFolder: path.join(require('os').tmpdir(), 'ws') };
    let plan = sm.planCheck(fw('planc.nd500.nd500x'), '/usr/local/bin/nd500x', ctx);
    check(plan.probes.length === 1 && plan.probes[0].where === 'wsl' && plan.probes[0].test === 'exists' && plan.probes[0].target === '/usr/local/bin/nd500x', 'check: a WSL path is tested for existence inside WSL');
    plan = sm.planCheck(fw('ndlang.c.nd500.compiler'), 'nd500-cc', ctx);
    check(plan.probes.length === 1 && plan.probes[0].where === 'wsl' && plan.probes[0].test === 'path', 'check: a bare program name of a WSL setting is looked up on the PATH inside WSL');
    plan = sm.planCheck(fw('planc.tools.cc'), 'gcc', ctx);
    check(plan.probes.length === 1 && plan.probes[0].where === 'host' && plan.probes[0].test === 'path', 'check: a bare program name of a PC setting is looked up on the PATH of this computer');
    plan = sm.planCheck(fw('planc.nd500.sintranRoot'), '', ctx);
    check(plan.probes.length === 0 && /SINTRAN_ROOT/.test(plan.none), 'check: an empty setting read from an environment variable is "not checked" and says what is used');
    plan = sm.planCheck(fw('planc.nd500.assembler'), '', ctx);
    check(plan.probes.length === 1 && plan.probes[0].target === 'nd500-as' && plan.probes[0].test === 'path', 'check: an empty assembler setting looks for nd500-as on the PATH');
    plan = sm.planCheck(fw('planc.serverPath'), '', ctx);
    check(plan.probes.length === 1 && plan.probes[0].test === 'path' && plan.probes[0].target === 'planc', 'check: empty, and no program inside the package: planc on the PATH');
    plan = sm.planCheck(fw('planc.includePaths'), ['inc', '/abs/x'], ctx);
    check(plan.probes.length === 2 && plan.probes[0].target === path.join(ctx.workspaceFolder, 'inc'), 'check: a relative include folder is taken from the workspace folder');
    plan = sm.planCheck(fw('npl.entry'), 'S', ctx);
    check(plan.probes.length === 0 && plan.none === '', 'check: a plain text setting gets no mark');
    plan = sm.planCheck(fw('planc.nd500.libraries'), ['/a/B.NRF', '/a/C.NRF'], ctx);
    check(plan.probes.length === 2 && plan.probes.every((p) => p.where === 'wsl'), 'check: each library of the list is tested inside WSL');

    // the PATH lookup, with a made-up file system
    const BSL = String.fromCharCode(92);
    const have = new Set([path.join('d1', 'gcc.EXE'), path.join('d2', 'tool')]);
    check(sm.findOnPath('gcc', 'd0;d1', '.EXE;.CMD', true, (p) => have.has(p)) === path.join('d1', 'gcc.EXE'), 'check: on Windows a program is found with the endings of PATHEXT');
    check(sm.findOnPath('tool', 'd1:d2', '', false, (p) => have.has(p)) === path.join('d2', 'tool'), 'check: on Linux the PATH is split at colons');
    check(sm.findOnPath('cc', 'd1', '.EXE', true, (p) => have.has(p)) === undefined, 'check: a program not on the PATH is not found');
    // the WSL answer
    check(JSON.stringify(sm.wslArgs([{ where: 'wsl', test: 'exists', target: '/a' }, { where: 'wsl', test: 'path', target: 'x' }])) === '["e:/a","c:x"]', 'check: the WSL questions are passed as e:path and c:name');
    check(JSON.stringify(sm.parseWslAnswer('Y\r\nN\r\n', 2)) === '[true,false]', 'check: the WSL answer lines are read in order');
    check(typeof sm.parseWslAnswer('', 2) === 'string', 'check: no answer from WSL is an error, not "not found"');
    // the mark of a row
    let st = sm.rowStatus({ probes: [{}, {}], what: ['a', 'b'] }, [true, false]);
    check(st.state === 'bad' && st.lines[0] === 'found: a' && st.lines[1] === 'not found: b', 'check: one of two missing gives not found, with both lines');
    st = sm.rowStatus({ probes: [{}], what: ['a'] }, ['WSL did not answer']);
    check(st.state === 'bad', 'check: WSL not answering marks the row as a problem');
    st = sm.rowStatus({ probes: [], what: [], none: 'empty, not checked: x' }, []);
    check(st.state === 'none' && st.lines.length === 1, 'check: an empty setting is shown as not checked');

    // the host part really runs: a file that is there, one that is not, and node on the PATH
    const tmpFile = path.join(require('os').tmpdir(), 'ndlang-settings-check-' + process.pid);
    fs.writeFileSync(tmpFile, 'x');
    const nodeName = path.basename(process.execPath).replace(/\.exe$/i, '');
    return sm.runProbes([{ where: 'host', test: 'exists', target: tmpFile }, { where: 'host', test: 'exists', target: tmpFile + '-not' }, { where: 'host', test: 'path', target: nodeName }], process.platform === 'win32').then((answers) => {
        fs.rmSync(tmpFile, { force: true });
        check(answers[0] === true && answers[1] === false, 'check: a file on this computer is found, a missing one is not');
        check(answers[2] === true, 'check: node is found on the PATH');

        // Browse for a WSL setting
        const share = BSL + BSL + 'wsl.localhost' + BSL + 'Ubuntu';
        let r = sm.pickedForWsl(share + BSL + 'usr' + BSL + 'bin' + BSL + 'nd500-cc', 'Ubuntu');
        check(r.value === '/usr/bin/nd500-cc', 'browse: a file in the WSL share gives its Linux path');
        r = sm.pickedForWsl(BSL + BSL + 'wsl.localhost' + BSL + 'Debian' + BSL + 'x', 'Ubuntu');
        check(r.error !== undefined && /Debian/.test(r.error), 'browse: a file of another WSL distribution is refused');
        r = sm.pickedForWsl('E' + ':' + BSL + 'nd' + BSL + 'A.IMG', 'Ubuntu');
        check(r.value === '/' + 'mnt' + '/e/nd/A.IMG', 'browse: a file on a drive gives its /mnt path');
        r = sm.pickedForWsl(BSL + BSL + 'server' + BSL + 'share' + BSL + 'f', 'Ubuntu');
        check(r.error !== undefined, 'browse: a network share WSL cannot reach is refused');

        // what Save writes
        const userSet = sm.makeFields(pkg, true, (k) => ({ user: k === 'planc.tools.cc' ? 'cc' : (k === 'planc.nd100.input' ? ['A'] : undefined), folder: undefined, value: defaults[k] }));
        let w = sm.computeWrites(userSet, {});
        check(w.length === 0, 'save: nothing changed, nothing written');
        w = sm.computeWrites(userSet, { 'planc.nd500.nd500x': ' /opt/nd500x ' });
        check(w.length === 1 && w[0].key === 'planc.nd500.nd500x' && w[0].value === '/opt/nd500x', 'save: a new value is written, without spaces at the ends');
        w = sm.computeWrites(userSet, { 'planc.tools.cc': 'gcc' });
        check(w.length === 1 && w[0].value === undefined, 'save: a value set back to the default removes the setting');
        w = sm.computeWrites(userSet, { 'planc.tools.cc': '' });
        check(w.length === 1 && w[0].value === undefined, 'save: an emptied field removes the setting');
        w = sm.computeWrites(userSet, { 'ndlang.c.nd500.compiler': 'nd500-cc' });
        check(w.length === 0, 'save: the default of a setting not set is not written');
        w = sm.computeWrites(userSet, { 'npl.debug.port': '4712', 'planc.nd100.input': ['A', ' ', 'B'] });
        check(w.length === 2 && w[0].value === 4712 && JSON.stringify(w[1].value) === '["A","B"]', 'save: a number is written as a number, a list without empty lines');
        w = sm.computeWrites(userSet, { 'planc.nd100.input': ['A'] });
        check(w.length === 0, 'save: the value already saved is not written again');

        // the page: a Content-Security-Policy, one row per setting, nothing loaded from outside
        const html = sm.renderPage(fieldsWin, 'NONCE1', 'vscode-resource:', true);
        check(/http-equiv="Content-Security-Policy" content="default-src 'none';/.test(html) && html.indexOf("script-src 'nonce-NONCE1'") >= 0, 'page: a strict Content-Security-Policy with the nonce');
        check(contributed.every((k) => html.indexOf('data-key="' + k + '"') >= 0), 'page: a row for every setting');
        check(!/(src|href)="(https?:)?\/\//.test(html), 'page: nothing is loaded from outside');
        check(!/#[0-9a-fA-F]{3,6}\b[;\s)]/.test(html.slice(html.indexOf('<style>'), html.indexOf('</style>'))), 'page: no fixed colours in the style, only the theme\'s');
        check(html.indexOf('Browse WSL...') >= 0 && sm.renderPage(fieldsLinux, 'N', '', false).indexOf('Browse WSL...') < 0, 'page: WSL paths get "Browse WSL..." on Windows only');
        check(html.indexOf('id="g-c"') >= 0 && html.indexOf('C compilers') >= 0, 'page: the group C compilers is shown');
    });
}

// ---- 13. A program of the package gets its "may be run" flag back (runnable, src/plancrun.ts) ---------------------------------
// A Linux package zipped on Windows has lost the flag. Only Linux and Mac have the flag, so on Windows only the path is checked.
function runnableChecks() {
    const run = require('../out/plancrun.js');
    const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'npl-runnable-'));
    const file = path.join(dir, 'tool');
    fs.writeFileSync(file, '#!/bin/sh\n');
    fs.chmodSync(file, 0o644);
    check(run.runnable(file) === file, 'runnable: gives the path back');
    if (process.platform !== 'win32') {
        check((fs.statSync(file).mode & 0o111) !== 0, 'runnable: a program without the flag gets it');
    }
    fs.rmSync(dir, { recursive: true, force: true });
}

// C: show ND-100 / ND-500 assembly beside (src/cview.ts): the command line from the settings, the messages of each compiler
// (tests/data/c/*-errors.txt, captured from the real compilers) as problems, and the line marks of -g. With the compilers
// reachable (on Windows through wsl.exe) one small C file is compiled for each machine and the .s file must be there.
function cChecks() {
    const c = require('../out/cview.js');
    const BS = String.fromCharCode(92);
    const win = 'E' + ':' + BS + 'w' + BS + 'k.c';
    let l = c.cAssemblyCommand('nd100-nd-bsd-pcc', win, 'C' + ':' + BS + 't' + BS + 'd', true, false);
    check(l.command === 'wsl.exe' && JSON.stringify(l.args) === JSON.stringify(['-e', 'sh', '-c', 'cd "$1" && shift && exec "$@"', 'sh', '/' + 'mnt/c/t/d', 'nd100-nd-bsd-pcc', '-S', '/' + 'mnt/e/w/k.c']), 'C view: the ND-100 command line on Windows (' + JSON.stringify(l) + ')');
    l = c.cAssemblyCommand('nd500-cc', '/src/k.c', '/tmp/d', false, true);
    check(l.command === 'nd500-cc' && JSON.stringify(l.args) === JSON.stringify(['-S', '-g', '/src/k.c']) && l.cwd === '/tmp/d', 'C view: the ND-500 command line on Linux, with -g (' + JSON.stringify(l) + ')');
    check(c.cAssemblyName('/src/prog.c') === 'prog.s' && c.cAssemblyName(win) === 'k.s', 'C view: the .s file is named from the C file');

    const p100 = c.parseCProblems('nd100', fs.readFileSync(path.join(__dirname, 'data', 'c', 'nd100-errors.txt'), 'latin1'));
    const want100 = [['err.c', 5, false, 'syntax error'], ['err.c', 5, false, 'cannot recover from earlier errors: goodbye!'],
        ['err2.c', 6, true, 'illegal pointer combination'], ['err2.c', 7, false, 'q undefined'], ['err2.c', 7, false, 'cannot recover from earlier errors: goodbye!'],
        ['inc.c', 1, false, "cannot find 'nope.h'"], ['warn.c', 1, true, 'illegal combination of pointer and integer']];
    check(p100.length === 8, 'C view: the ND-100 messages give 8 problems (' + p100.length + ')');
    for (let i = 0; i < want100.length; i++) {
        const w = want100[i]; const g = p100[i] || {};
        check(g.file === w[0] && g.line === w[1] && g.warning === w[2] && g.message === w[3], 'C view: ND-100 problem ' + (i + 1) + ' ' + JSON.stringify(g));
    }
    check(/^compiler error: Cannot generate code/.test((p100[7] || {}).message || ''), 'C view: ND-100 problem 8 is the compiler error of warn.c');
    const p500 = c.parseCProblems('nd500', fs.readFileSync(path.join(__dirname, 'data', 'c', 'nd500-errors.txt'), 'latin1'));
    const want500 = [['err.c', 5, false, 'syntax error'], ['err.c', 6, false, 'y undefined'], ['err2.c', 6, true, 'illegal pointer combination'],
        ['err2.c', 7, false, 'q undefined'], ['inc.c', 2, false, "Can't find include file nope.h"]];
    check(p500.length === want500.length, 'C view: the ND-500 messages give 5 problems (' + p500.length + ')');
    for (let i = 0; i < want500.length; i++) {
        const w = want500[i]; const g = p500[i] || {};
        check(g.file === w[0] && g.line === w[1] && g.warning === w[2] && g.message === w[3], 'C view: ND-500 problem ' + (i + 1) + ' ' + JSON.stringify(g));
    }

    // the line marks of -g, from the .s text the compilers wrote for tests/data/c/long.c (measured 2026-11-21)
    const m100 = c.cLineMarks('nd100', fs.readFileSync(path.join(__dirname, 'data', 'c', 'long.nd100-g.s'), 'latin1'));
    check(JSON.stringify(m100.map((m) => m.sourceLine)) === JSON.stringify([3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]), 'C view: ND-100 -g marks lines 3 to 12, decimal (' + m100.map((m) => m.sourceLine) + ')');
    const m500 = c.cLineMarks('nd500', fs.readFileSync(path.join(__dirname, 'data', 'c', 'long.nd500-g.s'), 'latin1'));
    check(JSON.stringify(m500.map((m) => m.sourceLine)) === JSON.stringify([3, 4, 5, 6, 7, 8, 9, 10, 11, 12]), 'C view: ND-500 -g marks lines 3 to 12, octal (' + m500.map((m) => m.sourceLine) + ')');
    check(c.cLineMarks('nd500', '\t.stabd\t0104,0,010\n')[0].sourceLine === 8, 'C view: ND-500 line 010 is line 8');

    // the real compilers, when they can be started
    const windows = process.platform === 'win32';
    const src = path.join(__dirname, 'data', 'c', 'long.c');
    for (const [machine, compiler] of [['nd100', 'nd100-nd-bsd-pcc'], ['nd500', 'nd500-cc']]) {
        const probe = windows ? spawnSync('wsl.exe', ['-e', 'sh', '-c', 'command -v ' + compiler], { encoding: 'utf8' }) : spawnSync('sh', ['-c', 'command -v ' + compiler], { encoding: 'utf8' });
        if (probe.status !== 0) { console.log('(C view on ' + machine + ' not run: ' + compiler + ' not found' + (windows ? ' inside WSL' : '') + ')'); continue; }
        const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'ndc-test-'));
        const line = c.cAssemblyCommand(compiler, src, dir, windows, false);
        const r = spawnSync(line.command, line.args, { cwd: line.cwd, encoding: 'latin1' });
        const out = path.join(dir, c.cAssemblyName(src));
        check(r.status === 0 && fs.existsSync(out) && /_f:/.test(fs.readFileSync(out, 'latin1')), 'C view: ' + compiler + ' -S writes long.s with the function _f (' + r.status + ' ' + String(r.stderr).trim() + ')');
        // wsl.exe can hold its current folder for a moment after it ends (EBUSY on Windows): tried again
        fs.rmSync(dir, { recursive: true, force: true, maxRetries: 20, retryDelay: 50 });
    }
}

// The ND-500 address listing (src/asmlisting.ts) of tests/data/planc/LINES.nd500-g.s, from the map and the object nd500-as
// wrote for it, saved as LINES.nd500-g.map and LINES.nd500-g.o (nd500-as -am -o LINES.nd500-g.o LINES.nd500-g.s). The
// expected rows are read off those files: the map gives the addresses, the object gives the bytes (ents $24:w at 000000 is
// b8 cf 00 00 00 18 in the object, 270 317 000 000 000 030 in octal), and nd500-dis of the object shows the same
// instructions in the same order.
function nd500ListingChecks() {
    const l = require('../out/asmlisting.js');
    const a = require('../out/asmlines.js');
    const dir = path.join(__dirname, 'data', 'planc');
    const asm = fs.readFileSync(path.join(dir, 'LINES.nd500-g.s'), 'latin1');
    const map = fs.readFileSync(path.join(dir, 'LINES.nd500-g.map'), 'latin1');
    const obj = fs.readFileSync(path.join(dir, 'LINES.nd500-g.o'));
    const rows = l.nd500MapRows(map, 'LINES.nd500-g.s');
    check(rows.length === 52, 'ND-500 listing: 52 map rows name the assembly file (' + rows.length + ')');
    check(l.nd500TextSegment(obj).length === 154, 'ND-500 listing: the text segment of the object is 154 bytes');
    check(l.nd500TextSegment(new Uint8Array(40)) === undefined, 'ND-500 listing: bytes that are not an a.out give no text segment');
    const got = l.nd500Listing(asm, map, obj, 'LINES.nd500-g.s');
    const lines = got.text.split('\n');
    check(got.asmLines.length === lines.length - 1, 'ND-500 listing: one assembly line for every listing line (' + got.asmLines.length + ')');
    const row = (asmLine) => lines[got.asmLines.indexOf(asmLine)] || '';
    // place (19 wide here: up to LINES.nd500-g.s:105), address, the bytes (31 wide), the symbol (16 wide), the statement
    const make = (place, addr, bytes, label, rest) => (place.padEnd(19) + ' ' + addr + '  ' + bytes.padEnd(31) + ' ' + label.padEnd(16) + ' ' + rest).trimEnd();
    const want = [
        [19, make('LINES.nd500-g.s:19', '000000', '', 'p_TWICE', '')],               // a label: no bytes, the line after it has them
        [21, make('LINES.nd500-g.s:21', '000000', '270 317 000 000 000 030', '', 'ents $24:w')],
        [23, make('LINES.nd500-g.s:23', '000006', '040 105', '', 'w1 =: b.20')],
        [26, make('LINES.nd500-g.s:26', '000012', '200', '', 'ret')],
        [44, make('LINES.nd500-g.s:44', '000064', '', 'L1', '')]];
    for (let i = 0; i < want.length; i++) check(row(want[i][0]) === want[i][1], 'ND-500 listing: line ' + want[i][0] + ' is "' + want[i][1] + '" ("' + row(want[i][0]) + '")');
    // by bmove vd_0,r.24,$12 at 000033 runs up to 000044, 9 bytes: a second row with the address 000043 and the last byte
    const at = got.asmLines.indexOf(39);
    check(lines[at] === make('LINES.nd500-g.s:39', '000033', '375 040 304 000 000 004 304 206', '', 'by bmove vd_0,r.24,$12') &&
        lines[at + 1] === ''.padEnd(19) + ' 000043  014' && got.asmLines[at + 1] === 39,
        'ND-500 listing: a 9 byte line goes on in a second row (' + JSON.stringify(lines.slice(at, at + 2)) + ')');
    // the bytes of all rows together are the text segment, in order
    let all = '';
    for (let i = 2; i < lines.length; i++) { const m = /^.{20}[0-7]{6}  ((?:[0-7]{3} ?)*)/.exec(lines[i]); if (m !== null) all += m[1].replace(/ /g, ''); }
    let whole = '';
    const t = l.nd500TextSegment(obj);
    for (let i = 0; i < t.length; i++) whole += t[i].toString(8).padStart(3, '0');
    check(all === whole, 'ND-500 listing: the rows hold every byte of the text segment once, in order');
    // the highlight: a listing line belongs to the PLANC line of its assembly line in the ND-500 view
    const view = a.buildAsmLineMap('planc-nd500', asm);
    const owners = l.nd500ListingOwners(got.asmLines, view);
    check(owners[got.asmLines.indexOf(25)] === 6 && owners[at] === 11 && owners[at + 1] === 11 && owners[0] === 0 && owners[got.asmLines.indexOf(21)] === 0,
        'ND-500 listing: rows belong to the PLANC lines of their assembly lines (' + [owners[got.asmLines.indexOf(25)], owners[at], owners[at + 1], owners[0]] + ')');
    // nd500-as, when it can be started, still writes the saved map and object
    const windows = process.platform === 'win32';
    const probe = windows ? spawnSync('wsl.exe', ['-e', 'sh', '-c', 'command -v nd500-as'], { encoding: 'utf8' }) : spawnSync('sh', ['-c', 'command -v nd500-as'], { encoding: 'utf8' });
    if (probe.status !== 0) { console.log('(ND-500 listing: nd500-as not found' + (windows ? ' inside WSL' : '') + ', not run)'); return; }
    const tmp = fs.mkdtempSync(path.join(require('os').tmpdir(), 'nd500-lst-test-'));
    fs.writeFileSync(path.join(tmp, 'LINES.nd500-g.s'), asm, 'latin1');
    const line = l.nd500AssembleCommand('nd500-as', 'LINES.nd500-g', tmp, windows);
    const r = spawnSync(line.command, line.args, { cwd: line.cwd, encoding: 'latin1' });
    const mapNow = fs.existsSync(path.join(tmp, 'LINES.nd500-g.map')) ? fs.readFileSync(path.join(tmp, 'LINES.nd500-g.map'), 'latin1') : '';
    const objNow = fs.existsSync(path.join(tmp, 'LINES.nd500-g.o')) ? fs.readFileSync(path.join(tmp, 'LINES.nd500-g.o')) : Buffer.alloc(0);
    check(r.status === 0 && mapNow === map.replace(/\r/g, '') && objNow.equals(obj), 'ND-500 listing: nd500-as -am writes LINES.nd500-g.map and .o as saved (status ' + r.status + ')');
    // wsl.exe can hold its current folder for a moment after it ends (EBUSY on Windows): tried again
    fs.rmSync(tmp, { recursive: true, force: true, maxRetries: 20, retryDelay: 50 });
}

main().then(() => require('./asm-checks.js')(check)).then(plancChecks).then(runnableChecks).then(settingsWindowChecks).then(plancViewChecks).then(allThreeChecks).then(runOnPcChecks).then(runOn500Checks).then(runOn100Checks).then(() => {
    hoverChecks();
    cChecks();
    asmLineMapChecks();
    nd500ListingChecks();
    console.log(checks + ' checks, ' + failed + ' failed');
    process.exit(failed ? 1 : 0);
}, (error) => {
    console.log('FAIL ' + error.message);
    console.log(checks + ' checks, ' + (failed + 1) + ' failed');
    process.exit(1);
});
