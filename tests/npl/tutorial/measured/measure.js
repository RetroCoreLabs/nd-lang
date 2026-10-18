// measure.js - runs the small NPL programs of this folder in nd100x under its debugger and prints the registers at every stop
// on the body line named in NAME.bp. It is the source of the numbers that chapters 7 and 15 of docs/tutorial-npl quote
// (RESULTS.txt is its output). It needs an nd100x built WITH the debugger and the Linux or WSL builds of npl and mac, all in
// one system (a source map names the NPL file by path; vscode-npl/README.md, "Debugging in nd100x"), so it is not part of
// the automatic check of tests/npl/tutorial/check.js.
//
//   node tests/npl/tutorial/measured/measure.js --npl PATH --mac PATH --nd100x PATH --tasks vscode-npl/out/tasks.js
//
// The programs end with `*MON 0`, and nd100x starts them again after that, so the same pass shows up again and again; the script
// reads the first stops only (each program prints the first lines of its table).
'use strict';
const fs = require('fs');
const net = require('net');
const os = require('os');
const path = require('path');
const { spawn, spawnSync } = require('child_process');

function opt(name) {
    const i = process.argv.indexOf(name);
    return i >= 0 ? process.argv[i + 1] : undefined;
}
const npl = opt('--npl');
const mac = opt('--mac');
const nd100x = opt('--nd100x');
const tasksJs = opt('--tasks');
if (!npl || !mac || !nd100x || !tasksJs) {
    console.log('usage: node measure.js --npl PATH --mac PATH --nd100x PATH --tasks PATH_TO_vscode-npl/out/tasks.js');
    process.exit(2);
}
const tasks = require(path.resolve(tasksJs));
const here = __dirname;
const STOPS = 5;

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
                this.msgs.push(JSON.parse(this.buf.slice(split + 4, split + 4 + n).toString('utf8')));
                this.buf = this.buf.slice(split + 4 + n);
                if (this.wake) this.wake();
            }
        });
    }
    send(command, args) {
        const seq = this.seq++;
        const b = Buffer.from(JSON.stringify({ seq, type: 'request', command, arguments: args || {} }), 'utf8');
        this.socket.write(Buffer.concat([Buffer.from('Content-Length: ' + b.length + '\r\n\r\n'), b]));
        return seq;
    }
    async until(test, ms) {
        const end = Date.now() + (ms || 15000);
        for (;;) {
            const i = this.msgs.findIndex(test);
            if (i >= 0) return this.msgs.splice(i, 1)[0];
            if (Date.now() > end) return null;
            await new Promise((resolve) => { this.wake = resolve; setTimeout(resolve, 50); });
        }
    }
    async request(command, args) {
        const seq = this.send(command, args);
        return this.until((m) => m.type === 'response' && m.request_seq === seq);
    }
}

async function once(name, text, bodyLine) {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-measure-'));
    const src = path.join(dir, 'ex.npl');
    fs.writeFileSync(src, text);
    for (const step of ['compile', 'assemble']) {
        const c = tasks.buildCommand(step, src, { npl, mac, nd100x: 'nd100x' }, { entry: 'S' });
        const r = spawnSync(c.command, c.args, { input: '', encoding: 'utf8' });
        if (r.status !== 0) throw new Error(name + ': ' + step + ' failed: ' + r.stdout + r.stderr);
    }
    const out = tasks.outputs(src);
    const port = 4800 + Math.floor(Math.random() * 90);
    const dbg = tasks.debugCommand(out.bpun, port, nd100x);
    const child = spawn(dbg.command, dbg.args, { stdio: ['ignore', 'pipe', 'pipe'] });
    const seen = [];
    try {
        let sock = null;
        for (let t = 0; t < 100 && !sock; t++) {
            sock = await new Promise((resolve) => {
                const c = net.connect(port, '127.0.0.1');
                c.on('connect', () => resolve(c));
                c.on('error', () => resolve(null));
            });
            if (!sock) await new Promise((r) => setTimeout(r, 100));
        }
        const c = new Client(sock);
        await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
        const launch = c.send('launch', { program: out.bpun, mapFile: out.srcmap, sourceFile: src, stopOnEntry: false, noDebug: false });
        await c.until((m) => m.type === 'event' && m.event === 'initialized');
        await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: bodyLine }] });
        await c.request('configurationDone');
        await c.until((m) => m.type === 'response' && m.request_seq === launch);
        for (let i = 0; i < STOPS; i++) {
            const stop = await c.until((m) => m.type === 'event' && m.event === 'stopped', 4000);
            if (!stop) break;
            const tid = stop.body.threadId || 1;
            const st = await c.request('stackTrace', { threadId: tid });
            const fr = st.body.stackFrames[0];
            const sc = await c.request('scopes', { frameId: fr.id });
            const regs = sc.body.scopes.find((s) => /regist/i.test(s.name));
            const vars = await c.request('variables', { variablesReference: regs.variablesReference });
            const get = (n) => { const v = vars.body.variables.find((x) => x.name === n); return v ? v.value : '?'; };
            seen.push('line ' + fr.line + '  X=' + get('X') + '  A=' + get('A') + '  T=' + get('T') + '  B=' + get('B'));
            await c.request('continue', { threadId: tid });
        }
        await c.request('disconnect', {});
        sock.destroy();
    } finally {
        child.kill();
        fs.rmSync(dir, { recursive: true, force: true });
    }
    return seen;
}

(async () => {
    const only = opt('--only');
    for (const f of fs.readdirSync(here).filter((n) => n.endsWith('.npl') && (!only || n === only + '.npl')).sort()) {
        const name = f.replace(/\.npl$/, '');
        const text = fs.readFileSync(path.join(here, f), 'utf8');
        const line = Number(fs.readFileSync(path.join(here, name + '.bp'), 'utf8').trim());
        let seen = [];
        // the first connection of a session sometimes gets no stop (a start-up race); try again
        for (let attempt = 0; attempt < 8 && seen.length === 0; attempt++) seen = await once(name, text, line);
        console.log('== ' + name + '   (body line ' + line + ')');
        console.log(text.replace(/\n$/, '').split('\n').map((l) => '   | ' + l).join('\n'));
        seen.forEach((s) => console.log('   ' + s));
    }
})().then(() => process.exit(0), (e) => { console.log(String(e)); process.exit(1); });
