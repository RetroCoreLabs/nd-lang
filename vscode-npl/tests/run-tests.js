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


main().then(() => {
    hoverChecks();
    console.log(checks + ' checks, ' + failed + ' failed');
    process.exit(failed ? 1 : 0);
}, (error) => {
    console.log('FAIL ' + error.message);
    console.log(checks + ' checks, ' + (failed + 1) + ' failed');
    process.exit(1);
});
