// planc_dap_test.js - a PLANC program debugged on the ND-100, under SINTRAN III on nd100x, through
// the debug protocol (DAP): planc-run --on 100 --debug PORT boots and runs tests/oracle100/N100A.PLNC,
// this client attaches with the source map planc-run wrote, sets a breakpoint on source line 12,
// continues, and steps over two lines.
//
//   node planc_dap_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// Expected, read off the source text of N100A: line 12 is `a * b =: c`, line 13 the OUTPUT of it,
// line 14 `b / a =: c`. A step over line 13 runs the call of the runtime routine 5UTI4 and ends on
// line 14. The program then runs to its end and prints what the real compiler's program printed
// (OUT_FILE, from the oracle). Every message is printed with DAP_TRACE=1.
//
// Needs ND100X, ND100_IMAGE (a pack with SINTRAN, BRF-LINKER and PLANC-1BANK), nd100-as (on the
// PATH or ND100_AS), ndtool and bash, as planc_run_100 does. Without them: NOT RUN, exit 77.
// The port is ND100_DEBUG_TEST_PORT, default 4791.
'use strict';
const fs = require('fs');
const net = require('net');
const path = require('path');
const { spawn, spawnSync } = require('child_process');

const [plancRun, source, outFile, work] = process.argv.slice(2);
if (!plancRun || !source || !outFile || !work) {
    console.log('usage: node planc_dap_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}
const port = Number(process.env.ND100_DEBUG_TEST_PORT || 4791);
const missing = [];
const readable = (p) => p && fs.existsSync(p);
if (!readable(process.env.ND100X)) missing.push('ND100X');
if (!readable(process.env.ND100_IMAGE)) missing.push('ND100_IMAGE');
for (const tool of [process.env.ND100_AS || 'nd100-as', 'ndtool', 'bash']) {
    if (spawnSync(tool, ['--help'], { input: '', encoding: 'utf8' }).error) missing.push(tool);
}
if (process.platform === 'win32') missing.push('Linux (planc-run --on 100)');
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_test needs ' + missing.join(', '));
    process.exit(77);
}

let checks = 0;
let failed = 0;
function check(cond, text) {
    checks++;
    if (!cond) {
        failed++;
        console.log('FAIL ' + text);
    }
}

// The debug protocol on a socket: Content-Length framed JSON, as VS Code speaks it.
class Client {
    constructor(socket) {
        this.socket = socket;
        this.buf = Buffer.alloc(0);
        this.msgs = [];
        this.seq = 1;
        this.wake = null;
        socket.on('data', (d) => {
            this.buf = Buffer.concat([this.buf, d]);
            for (;;) {
                const split = this.buf.indexOf('\r\n\r\n');
                if (split < 0) break;
                const n = Number(/Content-Length: (\d+)/i.exec(this.buf.slice(0, split).toString())[1]);
                if (this.buf.length < split + 4 + n) break;
                const m = JSON.parse(this.buf.slice(split + 4, split + 4 + n).toString('utf8'));
                if (process.env.DAP_TRACE) console.log('<< ' + JSON.stringify(m).slice(0, 400));
                this.msgs.push(m);
                this.buf = this.buf.slice(split + 4 + n);
                if (this.wake) this.wake();
            }
        });
    }
    send(command, args) {
        const seq = this.seq++;
        const b = Buffer.from(JSON.stringify({ seq, type: 'request', command, arguments: args || {} }), 'utf8');
        if (process.env.DAP_TRACE) console.log('>> ' + command + ' ' + JSON.stringify(args || {}));
        this.socket.write(Buffer.concat([Buffer.from('Content-Length: ' + b.length + '\r\n\r\n'), b]));
        return seq;
    }
    async until(test, what, ms) {
        const end = Date.now() + (ms || 15000);
        for (;;) {
            const i = this.msgs.findIndex(test);
            if (i >= 0) return this.msgs.splice(i, 1)[0];
            if (Date.now() > end) throw new Error('no ' + what);
            await new Promise((resolve) => { this.wake = resolve; setTimeout(resolve, 50); });
        }
    }
    async request(command, args, ms) {
        const seq = this.send(command, args);
        return this.until((m) => m.type === 'response' && m.request_seq === seq, command, ms);
    }
}

fs.mkdirSync(work, { recursive: true });
const src = path.resolve(source);
const map = path.join(work, path.basename(src).replace(/\.[^.]*$/, '') + '.srcmap');
let said = '';
let printed = '';
const run = spawn(plancRun, ['--on', '100', '--debug', String(port), '--work', work, src], { stdio: ['ignore', 'pipe', 'pipe'], detached: true });
run.stdout.on('data', (d) => { printed += d.toString(); });
run.stderr.on('data', (d) => { said += d.toString(); });
const ended = new Promise((resolve) => run.on('exit', (code) => resolve(code)));

async function connect() {
    // planc-run compiles, copies the pack and starts nd100x first: up to two minutes
    for (let tries = 0; tries < 1200; tries++) {
        const s = await new Promise((resolve) => {
            const c = net.connect(port, '127.0.0.1');
            c.on('connect', () => resolve(c));
            c.on('error', () => resolve(null));
        });
        if (s) return s;
        if (run.exitCode !== null) break;
        await new Promise((r) => setTimeout(r, 100));
    }
    throw new Error('nd100x did not listen on port ' + port);
}

async function lineOf(c, threadId) {
    const st = await c.request('stackTrace', { threadId });
    const f = st.body.stackFrames[0];
    return { line: f ? f.line : undefined, file: f && f.source ? f.source.path || f.source.name : undefined, pc: f && f.instructionPointerReference };
}

// Every variable of the top frame, two levels deep, keyed the way VS Code keys them: the scope's name, then the names on the way
// down ("Registers/P"). VS Code marks a value as changed (the colour debugView.valueChangedHighlight) when the variable with the
// same key had another value at the last stop: its key is `variable:<parent key>:<name>`, and a scope's key is
// `scope:<name>:<index>`, with no frame number in it (read in the VS Code workbench code, 2026-11-22). So the marking works when
// the names stay the same from stop to stop; nothing has to be sent for it.
async function snapshot(c, threadId) {
    const st = await c.request('stackTrace', { threadId });
    const frame = st.body.stackFrames[0];
    const out = new Map();
    if (!frame) return out;
    const scopes = await c.request('scopes', { frameId: frame.id });
    for (const s of (scopes.body && scopes.body.scopes) || []) {
        const vars = await c.request('variables', { variablesReference: s.variablesReference });
        for (const v of (vars.body && vars.body.variables) || []) {
            out.set(s.name + '/' + v.name, v.value);
            if (v.variablesReference > 0) {
                const kids = await c.request('variables', { variablesReference: v.variablesReference });
                for (const k of (kids.body && kids.body.variables) || []) out.set(s.name + '/' + v.name + '/' + k.name, k.value);
            }
        }
    }
    return out;
}

async function main() {
    const c = new Client(await connect());
    const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    check(fs.existsSync(map), 'planc-run wrote no source map ' + map);
    const attach = await c.request('attach', { mapFile: map, sourceFile: src, programFromFirstStop: true });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 12 }] });
    check(bp.success && bp.body.breakpoints.length === 1 && bp.body.breakpoints[0].verified, 'the breakpoint on line 12 is not verified: ' + JSON.stringify(bp.body));
    await c.request('configurationDone');
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    const cont = await c.request('continue', { threadId: 1 });
    check(cont.success, 'continue failed');
    // the boot, the log in, the load and the start of the program: minutes
    const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the breakpoint on line 12', 600000);
    const tid = hit.body.threadId || 1;
    check(hit.body.reason === 'breakpoint', 'stopped for reason ' + hit.body.reason + ', expected breakpoint');
    const at = await lineOf(c, tid);
    console.log('stopped: ' + hit.body.reason + ' at line ' + at.line + ' (' + at.pc + ')');
    check(at.line === 12 && at.file === src, 'stopped on ' + at.file + ':' + at.line + ', expected ' + src + ':12');
    let before = await snapshot(c, tid);
    // the module's variables (Globals, from the GLOBAL lines of the source map): at line 12 a is 7, b 300, and c
    // holds b - a of line 10, 293; the value nd100x shows is "DECIMAL (OCTAL)"
    const dec = (v) => (v === undefined ? undefined : Number(String(v).split(' ')[0]));
    check(dec(before.get('Globals/A')) === 7 && dec(before.get('Globals/B')) === 300 && dec(before.get('Globals/C')) === 293,
        'Globals at line 12: A ' + before.get('Globals/A') + ', B ' + before.get('Globals/B') + ', C ' + before.get('Globals/C') + ', expected 7, 300, 293');
    // STACK (0:300) opens to its 301 elements, [0] to [300]
    const stackKeys = [...before.keys()].filter((k) => k.startsWith('Globals/STACK/'));
    check(stackKeys.length === 301 && before.has('Globals/STACK/[0]') && before.has('Globals/STACK/[300]'),
        'Globals/STACK has ' + stackKeys.length + ' elements, expected 301 ([0] to [300])');
    for (const want of [13, 14]) {
        const r = await c.request('next', { threadId: tid });
        check(r.success, 'next failed: ' + JSON.stringify(r));
        const st = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop after next', 60000);
        const now = await lineOf(c, st.body.threadId || tid);
        console.log('next: ' + st.body.reason + ' at line ' + now.line + ' (' + now.pc + ')');
        check(st.body.reason === 'step', 'next stopped for reason ' + st.body.reason + ', expected step');
        check(now.line === want && now.file === src, 'next stopped on ' + now.file + ':' + now.line + ', expected line ' + want);
        // changed values: the same names at both stops, so VS Code can compare them, and the program counter differs
        const after = await snapshot(c, st.body.threadId || tid);
        const gone = [...before.keys()].filter((k) => !after.has(k));
        const added = [...after.keys()].filter((k) => !before.has(k));
        const changed = [...after.keys()].filter((k) => before.has(k) && before.get(k) !== after.get(k));
        console.log('variables at line ' + want + ': ' + after.size + ', changed: ' + changed.join(' '));
        check(before.size > 0, 'no variables at the stop before line ' + want);
        check(gone.length === 0 && added.length === 0, 'the variable names differ from the last stop: gone ' + gone.join(' ') + ', new ' + added.join(' '));
        // the register P itself, a child of a scope ("CPU Registers/P"), not the P bit of STS ("CPU Registers/STS/P")
        const pc = [...after.keys()].find((k) => /^[^/]+\/P$/.test(k));
        check(pc !== undefined && changed.includes(pc), 'no P register among the variables, or it did not change: ' + pc);
        if (want === 13) {
            // line 12 was `a * b =: c`: c is 2100 now, and marked as changed
            check(dec(after.get('Globals/C')) === 2100 && changed.includes('Globals/C'), 'Globals/C after line 12: ' + after.get('Globals/C') + ', expected 2100, changed');
        }
        before = after;
    }
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [] });
    await c.request('continue', { threadId: tid });
    const code = await Promise.race([ended, new Promise((r) => setTimeout(() => r('timeout'), 300000))]);
    check(code === 0, 'planc-run ended with ' + code);
    const want = fs.readFileSync(outFile, 'latin1').replace(/\r/g, '');
    check(printed.replace(/\r/g, '') === want, 'the program printed\n' + printed + '\nexpected\n' + want);
    try { await c.request('disconnect', {}, 3000); } catch (e) { /* nd100x is gone with planc-run */ }
    c.socket.destroy();
}

main().catch((e) => { check(false, e.message); }).finally(async () => {
    if (run.exitCode === null) {
        // planc-run was started here, as the leader of a process group of its own: SIGTERM to that
        // group (its PID) reaches the script under it, which stops
        // nd100x by the PIDs it recorded when it gets the signal
        process.kill(-run.pid, 'SIGTERM');
        await ended;
    }
    if (failed) console.log('--- planc-run said:\n' + said);
    console.log(checks + ' checks, ' + failed + ' failed');
    process.exit(failed ? 1 : 0);
});
