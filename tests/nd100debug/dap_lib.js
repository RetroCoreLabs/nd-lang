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
// planc-run writes), printed, said, ended (a promise of the exit code), connect(), stop().
function startRun(plancRun, source, work, port) {
    fs.mkdirSync(work, { recursive: true });
    const src = path.resolve(source);
    const r = { src, map: path.join(work, path.basename(src).replace(/\.[^.]*$/, '') + '.srcmap'), printed: '', said: '' };
    const run = spawn(plancRun, ['--on', '100', '--debug', String(port), '--work', work, src], { stdio: ['ignore', 'pipe', 'pipe'], detached: true });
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

// The number nd100x shows first in a value, "DECIMAL (OCTAL)"
function dec(v) {
    return v === undefined ? undefined : Number(String(v).split(' ')[0]);
}

module.exports = { onPath, missingTools, checker, Client, startRun, lineOf, snapshot, dec };
