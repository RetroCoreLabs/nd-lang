// dap-test.js - debugging an NPL program in nd100x, the way the extension does it, without VS Code.
//
//   node tests/dap-test.js --npl PATH --mac PATH --nd100x PATH
//
// --nd100x   an nd100x built WITH the debugger (the Windows build is made without it, so this runs on Linux or in WSL, where all paths are
//            the paths of one system: a source map names the NPL file with the path npl was given, and the debugger reads it back).
// The program is compiled with npl, assembled with mac -b ... -S, and nd100x is started as
//            nd100x --boot=bpun --image=NAME.bpun -d -p PORT
// then this script is the debug client (the DAP of VS Code): initialize, launch with the .srcmap, stop at the entry, read the stack,
// set a breakpoint on an NPL line, continue and stop there, read the registers.
'use strict';
const fs = require('fs');
const net = require('net');
const os = require('os');
const path = require('path');
const { spawn, spawnSync } = require('child_process');
const tasks = require('../out/tasks.js');

function opt(name) {
    const i = process.argv.indexOf(name);
    return i >= 0 ? process.argv[i + 1] : undefined;
}
const npl = opt('--npl');
const mac = opt('--mac');
const nd100x = opt('--nd100x');
if (!npl || !mac || !nd100x) {
    console.log('usage: node tests/dap-test.js --npl PATH --mac PATH --nd100x PATH');
    process.exit(2);
}
const seen = (p) => p;
// A value as the debugger prints it in its radix: 000001B octal, 0FFH hex, else decimal.
function ndValue(t) {
    if (/^[0-7]+B$/.test(t)) return parseInt(t.slice(0, -1), 8);
    if (/^[0-9][0-9A-F]*H$/.test(t)) return parseInt(t.slice(0, -1), 16);
    return Number(t);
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

const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-dap-'));
const src = path.join(dir, 'ex.npl');
fs.writeFileSync(src, 'SUBR S\nS: A:=0\nL1: A:=A+1\nIF A<5 GO L1\n*MON 0\nRBUS\n');
for (const step of ['compile', 'assemble']) {
    const c = tasks.buildCommand(step, src, { npl, mac, nd100x: 'nd100x' }, { entry: 'S' });
    const r = spawnSync(c.command, c.args, { input: '', encoding: 'utf8' });
    check(r.status === 0, step + ' failed: ' + (r.stdout || '') + (r.stderr || ''));
}
const out = tasks.outputs(src);

const port = 4700 + Math.floor(Math.random() * 90);
const dbg = tasks.debugCommand(out.bpun, port, nd100x);
const child = spawn(dbg.command, dbg.args, { stdio: ['ignore', 'pipe', 'pipe'] });
let log = '';
child.stdout.on('data', (d) => { log += d; });
child.stderr.on('data', (d) => { log += d; });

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
                if (process.env.DAP_TRACE) console.log('<< ' + JSON.stringify(m).slice(0, 300));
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
    // throw away the stop events that are already there or come within a short time (a repeated entry stop)
    async drainStops() {
        await new Promise((r) => setTimeout(r, 400));
        this.msgs = this.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    }
    async request(command, args) {
        const seq = this.send(command, args);
        return this.until((m) => m.type === 'response' && m.request_seq === seq, command);
    }
}

async function connect() {
    for (let tries = 0; tries < 100; tries++) {
        const s = await new Promise((resolve) => {
            const c = net.connect(port, '127.0.0.1');
            c.on('connect', () => resolve(c));
            c.on('error', () => resolve(null));
        });
        if (s) return s;
        await new Promise((r) => setTimeout(r, 100));
    }
    throw new Error('nd100x did not listen on port ' + port + '\n' + log);
}

async function main() {
    const c = new Client(await connect());
    const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    const launch = c.send('launch', { program: seen(out.bpun), mapFile: seen(out.srcmap), sourceFile: seen(src), stopOnEntry: true, noDebug: false });
    await c.until((m) => m.type === 'event' && m.event === 'initialized', 'initialized event');
    const bp = await c.request('setBreakpoints', { source: { path: seen(src) }, breakpoints: [{ line: 4 }] });
    check(bp.success && bp.body.breakpoints.length === 1 && bp.body.breakpoints[0].verified, 'the breakpoint on NPL line 4 is not verified: ' + JSON.stringify(bp.body));
    const done = await c.request('configurationDone');
    check(done.success, 'configurationDone failed');
    await c.until((m) => m.type === 'response' && m.request_seq === launch, 'launch response');
    const stop = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the entry');
    check(stop.body.reason === 'entry' || stop.body.reason === 'breakpoint' || stop.body.reason === 'step', 'stopped for reason ' + stop.body.reason);
    await c.drainStops(); // nd100x sends the entry stop more than once
    const stack = await c.request('stackTrace', { threadId: stop.body.threadId || 1 });
    const frame = stack.body.stackFrames[0];
    check(frame && frame.source && /ex\.npl$/.test(frame.source.path || frame.source.name || ''), 'the frame is not in ex.npl: ' + JSON.stringify(frame));
    check(frame && frame.line === 2, 'the entry is NPL line 2, got ' + (frame && frame.line));
    check(frame && /^S\b/.test(frame.name), 'the frame is named after the label S, is ' + (frame && frame.name));
    const cont = await c.request('continue', { threadId: stop.body.threadId || 1 });
    check(cont.success, 'continue failed');
    const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the breakpoint');
    const stack2 = await c.request('stackTrace', { threadId: hit.body.threadId || 1 });
    check(stack2.body.stackFrames[0].line === 4, 'stopped on NPL line ' + stack2.body.stackFrames[0].line + ', expected 4');
    const scopes = await c.request('scopes', { frameId: stack2.body.stackFrames[0].id });
    const regs = scopes.body.scopes.find((s) => /regist/i.test(s.name));
    check(regs !== undefined, 'no registers scope');
    if (regs) {
        const vars = await c.request('variables', { variablesReference: regs.variablesReference });
        const a = vars.body.variables.find((v) => v.name === 'A');
        check(a !== undefined && ndValue(a.value) === 1, 'A should be 1 at the first stop on line 4, is ' + (a && a.value));
    }
    // single steps: from the breakpoint on line 4 (A=1, A<5 so GO L1) the next line is 3, then 4 again with A=2
    const regA = async (frameId) => {
        const sc = await c.request('scopes', { frameId });
        const rs = sc.body.scopes.find((s) => /regist/i.test(s.name));
        const vs = rs ? await c.request('variables', { variablesReference: rs.variablesReference }) : { body: { variables: [] } };
        const v = vs.body.variables.find((x) => x.name === 'A');
        return v ? ndValue(v.value) : undefined;
    };
    for (const [command, line, a] of [['next', 3, 1], ['next', 4, 2], ['stepIn', 3, 2], ['next', 4, 3]]) {
        const r = await c.request(command, { threadId: hit.body.threadId || 1 });
        check(r.success, command + ' failed: ' + JSON.stringify(r));
        const st = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop after ' + command);
        check(st.body.reason === 'step', command + ' stopped for reason ' + st.body.reason + ', expected step');
        const sk = await c.request('stackTrace', { threadId: st.body.threadId || 1 });
        const f = sk.body.stackFrames[0];
        check(f.line === line, command + ' stopped on NPL line ' + f.line + ', expected ' + line);
        const av = await regA(f.id);
        check(av === a, 'after ' + command + ' on line ' + line + ' A should be ' + a + ', is ' + av);
    }
    // disassemble at the current instruction: each instruction carries the NPL source file and line from the map
    const sk2 = await c.request('stackTrace', { threadId: hit.body.threadId || 1 });
    const f2 = sk2.body.stackFrames[0];
    const dis = await c.request('disassemble', { memoryReference: f2.instructionPointerReference, instructionCount: 4, offset: 0, instructionOffset: 0, resolveSymbols: true });
    if (process.env.DAP_TRACE) { console.log(JSON.stringify(dis)); }
    check(dis.success, 'disassemble failed: ' + JSON.stringify(dis));
    const first = dis.success ? dis.body.instructions[0] : undefined;
    check(first !== undefined && first.line === f2.line, 'disassemble line ' + (first && first.line) + ', expected ' + f2.line);
    check(first !== undefined && first.location !== undefined && /\.npl$/i.test(String(first.location.path || first.location.name || '')), 'disassemble location is not the NPL file: ' + JSON.stringify(first && first.location));
    await c.request('disconnect', {});
    c.socket.destroy();
}

main().catch((e) => { check(false, e.message); }).finally(() => {
    child.kill();
    fs.rmSync(dir, { recursive: true, force: true });
    if (failed) console.log('--- nd100x said:\n' + log);
    console.log(checks + ' checks, ' + failed + ' failed');
    process.exit(failed ? 1 : 0);
});
