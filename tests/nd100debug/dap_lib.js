// dap_lib.js - what the PLANC debugging tests on the ND-100 share: the debug protocol (DAP) client, the start of
// planc-run --on 100 --debug PORT, and the readers of the stopped program (line, variables).
//
// Used by planc_dap_test.js (N100A: a breakpoint, steps, the module's variables) and planc_dap_locals_test.js (BE01: the
// parameters and locals of a routine).
'use strict';
const fs = require('fs');
const net = require('net');
const path = require('path');
const { spawn } = require('child_process');

// Is the program there (a path, or a name found on PATH)? It is looked up, not run: nd500-as takes "--help" as an option it
// does not stop on and writes an empty a.out into the current folder (measured 2026-11-22; two a.out files appeared in the
// repository root that way).
function onPath(tool) {
    if (tool.includes('/')) return fs.existsSync(tool);
    const dirs = (process.env.PATH || '').split(path.delimiter);
    for (let i = 0; i < dirs.length; i++) {
        if (dirs[i] !== '' && fs.existsSync(path.join(dirs[i], tool))) return true;
    }
    return false;
}

// The tools a run needs; the names of those missing, for a NOT RUN line (exit 77).
function missingTools() {
    const missing = [];
    const readable = (p) => p && fs.existsSync(p);
    if (!readable(process.env.ND100X)) missing.push('ND100X');
    if (!readable(process.env.ND100_IMAGE)) missing.push('ND100_IMAGE');
    for (const tool of [process.env.ND100_AS || 'nd100-as', 'ndtool', 'bash']) {
        if (!onPath(tool)) missing.push(tool);
    }
    if (process.platform === 'win32') missing.push('Linux (planc-run --on 100)');
    return missing;
}

// Counts checks and failures; print() writes the summary line.
function checker() {
    const t = { checks: 0, failed: 0 };
    t.check = (cond, text) => {
        t.checks++;
        if (!cond) {
            t.failed++;
            console.log('FAIL ' + text);
        }
    };
    return t;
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

// Starts planc-run --on 100 --debug PORT on SOURCE, as the leader of a process group of its own (stop() sends SIGTERM to
// that group; the script under planc-run stops nd100x by the PIDs it recorded). Gives the run's state: map (the source map
// planc-run writes), printed, said, ended (a promise of the exit code), connect(), stop(). OTHERS: the source files of the
// other units of the program, loaded behind SOURCE (planc-run takes them after it; the map holds them all).
function startRun(plancRun, source, work, port, others = []) {
    fs.mkdirSync(work, { recursive: true });
    const src = path.resolve(source);
    const r = { src, map: path.join(work, path.basename(src).replace(/\.[^.]*$/, '') + '.srcmap'), printed: '', said: '' };
    const run = spawn(plancRun, ['--on', '100', '--debug', String(port), '--work', work, src, ...others.map((o) => path.resolve(o))], { stdio: ['ignore', 'pipe', 'pipe'], detached: true });
    run.stdout.on('data', (d) => { r.printed += d.toString(); });
    run.stderr.on('data', (d) => { r.said += d.toString(); });
    r.ended = new Promise((resolve) => run.on('exit', (code) => resolve(code)));
    r.connect = async () => {
        // the client attaches when planc-run says so, after the boot and the load: attached before, a breakpoint could stop
        // in SINTRAN's boot code at the program's addresses (BUGS.md P4). The boot takes minutes.
        const ready = Date.now() + 900000;
        // a line that STARTS with it: planc-run's first line quotes the same words
        while (!/^planc100-oracle: attach now/m.test(r.said)) {
            if (run.exitCode !== null || Date.now() > ready) throw new Error('planc-run never said "attach now"');
            await new Promise((x) => setTimeout(x, 200));
        }
        for (let tries = 0; tries < 1200; tries++) {
            const s = await new Promise((resolve) => {
                const c = net.connect(port, '127.0.0.1');
                c.on('connect', () => resolve(c));
                c.on('error', () => resolve(null));
            });
            if (s) return new Client(s);
            if (run.exitCode !== null) break;
            await new Promise((x) => setTimeout(x, 100));
        }
        throw new Error('nd100x did not listen on port ' + port);
    };
    r.stop = async () => {
        if (run.exitCode === null) {
            process.kill(-run.pid, 'SIGTERM');
            await r.ended;
        }
    };
    return r;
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

// A whole number as the debuggers show it (docs/debug-types.md, "Radix"): digits with the B suffix are octal (177773B), with
// the H suffix hex (0FFFBH), plain digits decimal (-5). NaN for any other text. Octal and hex are the value's bits, so a
// negative INTEGER reads back as its unsigned bits there; a check of a signed value runs the session in decimal.
function num(t) {
    const s = String(t);
    if (/^[0-7]+B$/.test(s)) return parseInt(s.slice(0, -1), 8);
    if (/^[0-9][0-9A-F]*H$/.test(s)) return parseInt(s.slice(0, -1), 16);
    if (/^-?[0-9]+$/.test(s)) return Number(s);
    // a REAL is always decimal (and so is any number with a fraction or an exponent)
    if (/^-?[0-9]+(\.[0-9]+)?([eE][+-]?[0-9]+)?$/.test(s)) return Number(s);
    return NaN;
}

// The number a debugger shows first in a value ("7", "000007B", "141B 'a'", "(1:10) at 001234B" gives NaN), in the radix it
// is written in (num)
function dec(v) {
    return v === undefined ? undefined : num(String(v).split(' ')[0]);
}

// The address in "(LO:HI) at ADDR" / "record at ADDR" / "@ADDR" text, in the radix it is written in; undefined when none
function addrIn(v, word) {
    const m = v === undefined ? null : new RegExp(word + ' ?([0-9A-F]+[BH]?)(?![0-9A-Z])').exec(String(v));
    return m ? num(m[1]) : undefined;
}

// Two texts of one view in two radixes agree: the same words between the numbers, and each number the same value. A
// decimal number below zero is the signed reading of the bits the other radix shows, of 8, 16 or 32 bits.
function sameInRadix(a, b) {
    const split = (t) => String(t).split(/([\s()[\]@:=,'+]+)/);
    const ta = split(a);
    const tb = split(b);
    if (ta.length !== tb.length) return false;
    for (let i = 0; i < ta.length; i++) {
        const x = num(ta[i]);
        const y = num(tb[i]);
        if (Number.isNaN(x) || Number.isNaN(y)) {
            if (ta[i] !== tb[i]) return false;
            continue;
        }
        const lo = Math.min(x, y);
        const hi = Math.max(x, y);
        if (!(x === y || (lo < 0 && [256, 65536, 4294967296].includes(hi - lo)))) return false;
    }
    return true;
}

// The radix check of one stop: the views read in the session's radix (`first`, octal by default), then switched with the
// setRadix request to decimal, with the debug-console command "radix hex", and back to `first` with setRadix; each switch
// answers success and sends "invalidated". Every variable two levels deep (snapshot) and every frame name must say the same
// value in all three, a variables request with format {hex: true} must give the hex text while the session is not in hex,
// and the console command "radix" must report the radix. `check` is the test's checker.
async function checkRadixes(c, threadId, check, first) {
    const frames = async () => ((await c.request('stackTrace', { threadId })).body.stackFrames || []).map((f) => f.name);
    const invalidated = async (what) => {
        const ev = await c.until((m) => m.type === 'event' && m.event === 'invalidated', 'invalidated after ' + what, 15000);
        check(ev.body && Array.isArray(ev.body.areas) && ev.body.areas.includes('variables'), what + ': invalidated names no variables: ' + JSON.stringify(ev.body));
    };
    const views = {};
    views[first] = { vars: await snapshot(c, threadId), frames: await frames() };
    const r1 = await c.request('setRadix', { radix: 'decimal' });
    check(r1.success, 'setRadix decimal failed: ' + JSON.stringify(r1));
    await invalidated('setRadix decimal');
    views.decimal = { vars: await snapshot(c, threadId), frames: await frames() };
    const st = await c.request('stackTrace', { threadId });
    const frameId = st.body.stackFrames[0].id;
    const r2 = await c.request('evaluate', { expression: 'radix hex', context: 'repl', frameId });
    check(r2.success && r2.body.result === 'radix hex', 'the console command "radix hex" said ' + JSON.stringify(r2.body));
    await invalidated('radix hex');
    views.hex = { vars: await snapshot(c, threadId), frames: await frames() };
    const bad = await c.request('setRadix', { radix: 'roman' });
    check(!bad.success, 'setRadix roman was accepted');
    const r3 = await c.request('setRadix', { radix: first });
    check(r3.success, 'setRadix ' + first + ' failed: ' + JSON.stringify(r3));
    await invalidated('setRadix ' + first);
    const r4 = await c.request('evaluate', { expression: 'radix', context: 'repl', frameId });
    check(r4.success && r4.body.result === 'radix ' + first, 'the console command "radix" said ' + JSON.stringify(r4.body) + ', expected radix ' + first);
    // the shown forms: octal numbers end in B, hex in H, decimal has neither
    // the ND-500 double registers D1-D4 are a REAL8 (the exact decimal, "0" or "2.5" in every radix), not a whole number
    const regs = [...views.decimal.vars.keys()].filter((k) => /^[^/]*Reg[^/]*\/[A-Z][A-Z0-9]*$/i.test(k) && !/^Float[^/]*\/D[1-4]$/.test(k) && /^-?[0-9]+$/.test(views.decimal.vars.get(k)));
    check(regs.length > 0, 'no register with a whole number among the variables: ' + [...views.decimal.vars.keys()].slice(0, 20).join(' '));
    for (const k of regs) {
        check(/^[0-7]+B$/.test(views.octal ? views.octal.vars.get(k) : 'x') || !views.octal, k + ' in octal is ' + (views.octal && views.octal.vars.get(k)));
        check(/^[0-9][0-9A-F]*H$/.test(views.hex.vars.get(k)), k + ' in hex is ' + views.hex.vars.get(k));
        check(/^-?[0-9]+$/.test(views.decimal.vars.get(k)), k + ' in decimal is ' + views.decimal.vars.get(k));
    }
    let compared = 0;
    for (const [k, v] of views.decimal.vars) {
        for (const r of [first, 'hex']) {
            const w = views[r].vars.get(k);
            check(w !== undefined && sameInRadix(v, w), k + ': decimal ' + JSON.stringify(v) + ', ' + r + ' ' + JSON.stringify(w));
            compared++;
        }
    }
    check(compared > 0, 'no variables to compare between the radixes');
    for (const r of [first, 'hex']) {
        check(views[r].frames.length === views.decimal.frames.length && views[r].frames.every((n, i) => sameInRadix(views.decimal.frames[i], n)),
            'frame names: decimal ' + JSON.stringify(views.decimal.frames) + ', ' + r + ' ' + JSON.stringify(views[r].frames));
    }
    // VS Code "View as hex": one variables request with format {hex: true}, the session staying in `first`
    const scopes = await c.request('scopes', { frameId });
    let asHex = 0;
    for (const s of scopes.body.scopes || []) {
        const vars = await c.request('variables', { variablesReference: s.variablesReference, format: { hex: true } });
        for (const v of vars.body.variables || []) {
            const want = views.hex.vars.get(s.name + '/' + v.name);
            check(v.value === want, s.name + '/' + v.name + ' with format hex is ' + JSON.stringify(v.value) + ', in the hex radix ' + JSON.stringify(want));
            asHex++;
        }
    }
    const back = await snapshot(c, threadId);
    check([...back].every(([k, v]) => views[first].vars.get(k) === v), 'after format hex the session is no longer in ' + first);
    console.log('radix: ' + compared + ' values and ' + views.decimal.frames.length + ' frame names agree in ' + first + ', decimal and hex; ' + asHex + ' read with format hex');
    return views;
}

module.exports = { onPath, missingTools, checker, Client, startRun, lineOf, snapshot, dec, num, addrIn, sameInRadix, checkRadixes };
