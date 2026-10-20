// dap-step-test.js - next, step in and step out of nd100x, on three kinds of program: ND-100 assembly (nd100-as), C (PCC with
// STABS, linked by nd100-ld, which writes the .srcmap) and NPL (npl + mac -S). Same debug client as dap-test.js (the DAP of VS Code).
//
//   node tests/dap-step-test.js --npl PATH --mac PATH --nd100x PATH [--libc DIR] [--as PATH] [--ld PATH] [--ccom PATH] [--cpp PATH]
//
// Linux or WSL only (nd100x with the debugger; every path is a path of one system). --libc is the nd100-tools/nd100-libc directory with
// build/crt/*.o and lib/libc.a built. The assembly and C parts are reported as SKIPPED, by name, when their tools are not there.
// Every expected line below was read off the source text of the program: the closing brace of a C function returns to the caller line,
// a step over a call (JPL) stays in the line it started in and goes on to the next, a step in lands on the first line of the callee.
// A call that its line skips (IF ... THEN CALL, if (c) f();) is not run by a step in: the step ends on the next line. A loop that stays on
// one line, also one that comes back to the first instruction of the line, is part of the line; a line that never ends is ended by a pause.
// Only C programs have call frames (stack depth), so the depth is checked on C steps only. STEP_ONLY=TEXT (or --only TEXT) runs the
// sessions whose name has TEXT in it; STEP_LOG=1 prints the output of nd100x when a step does not stop.
'use strict';
const fs = require('fs');
const net = require('net');
const os = require('os');
const path = require('path');
const { spawn, spawnSync } = require('child_process');

function opt(name, dflt) {
    const i = process.argv.indexOf(name);
    return i >= 0 ? process.argv[i + 1] : dflt;
}
const abs = (p) => (p ? path.resolve(p) : p); // the tools run in a temporary directory
const npl = abs(opt('--npl'));
const mac = abs(opt('--mac'));
const nd100x = abs(opt('--nd100x'));
if (!npl || !mac || !nd100x) {
    console.log('usage: node tests/dap-step-test.js --npl PATH --mac PATH --nd100x PATH [--libc DIR] [--as PATH] [--ld PATH] [--ccom PATH] [--cpp PATH]');
    process.exit(2);
}
const only = opt('--only', process.env.STEP_ONLY);
const libc = opt('--libc', path.join(os.homedir(), 'repos/nd100-tools/nd100-libc'));
const asm = opt('--as', 'nd100-as');
const ld = opt('--ld', 'nd100-ld');
const ccom = opt('--ccom', '/usr/local/libexec/nd100-nd-bsd-ccom');
const cpp = opt('--cpp', '/usr/local/libexec/nd100-nd-bsd-cpp');

let checks = 0;
let failed = 0;
function check(cond, text) {
    checks++;
    if (!cond) {
        failed++;
        console.log('FAIL ' + text);
    }
}

function run(cmd, args, cwd) {
    const r = spawnSync(cmd, args, { input: '', encoding: 'utf8', cwd });
    return { ok: r.status === 0, text: (r.stdout || '') + (r.stderr || '') };
}
// a tool is there when starting it does not fail with "not found" (nd100-as and nd100-ld print their usage and exit)
function have(cmd) {
    return !spawnSync(cmd, [], { input: '', encoding: 'utf8' }).error;
}
function runPipe(cmd, args, cwd, outFile) {
    const r = spawnSync(cmd, args, { input: '', encoding: 'utf8', cwd });
    if (r.status === 0) fs.writeFileSync(outFile, r.stdout);
    return { ok: r.status === 0, text: (r.stderr || '') };
}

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
        await new Promise((r) => setTimeout(r, 500));
        this.msgs = this.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    }
    async request(command, args) {
        const seq = this.send(command, args);
        return this.until((m) => m.type === 'response' && m.request_seq === seq, command);
    }
}

async function connect(port, log) {
    for (let tries = 0; tries < 100; tries++) {
        const s = await new Promise((resolve) => {
            const c = net.connect(port, '127.0.0.1');
            c.on('connect', () => resolve(c));
            c.on('error', () => resolve(null));
        });
        if (s) return s;
        await new Promise((r) => setTimeout(r, 100));
    }
    throw new Error('nd100x did not listen on port ' + port + '\n' + log());
}

// One debug session. program: { name, boot, image, map, src, breakLine, steps: [[request, 'file:line', depthChange?], ...] }
// A step is [request, expected 'basename:line'] and an optional third value: the call depth change against the stop before.
let nextPort = 4800 + Math.floor(Math.random() * 3000);
async function session(prog) {
    if (only && !prog.name.includes(only)) return; // --only TEXT: run the sessions whose name has TEXT in it
    const port = nextPort++; // a new port for every session of this run
    const child = spawn(nd100x, ['--boot=' + prog.boot, '--image=' + prog.image, '-d', '-p', String(port)], { stdio: ['ignore', 'pipe', 'pipe'], cwd: path.dirname(prog.image) });
    let log = '';
    child.stdout.on('data', (d) => { log += d; });
    child.stderr.on('data', (d) => { log += d; });
    try {
        const c = new Client(await connect(port, () => log));
        const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
        check(init.success, prog.name + ': initialize failed');
        const launch = c.send('launch', { program: prog.image, mapFile: prog.map, sourceFile: prog.src, stopOnEntry: true, noDebug: false });
        await c.until((m) => m.type === 'event' && m.event === 'initialized', 'initialized event');
        if (prog.breakLine) {
            const bp = await c.request('setBreakpoints', { source: { path: prog.src }, breakpoints: [{ line: prog.breakLine }] });
            check(bp.success && bp.body.breakpoints.length === 1 && bp.body.breakpoints[0].verified, prog.name + ': breakpoint on line ' + prog.breakLine + ' not verified: ' + JSON.stringify(bp.body));
        }
        await c.request('configurationDone');
        await c.until((m) => m.type === 'response' && m.request_seq === launch, 'launch response');
        const entry = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the entry');
        await c.drainStops();
        const tid = entry.body.threadId || 1;
        const where = async () => {
            const st = await c.request('stackTrace', { threadId: tid });
            const f = st.body.stackFrames[0];
            return { at: ((f.source && (f.source.path || f.source.name)) || '?').split('/').pop() + ':' + f.line, depth: st.body.stackFrames.length };
        };
        let here = await where();
        if (prog.breakLine) {
            await c.request('continue', { threadId: tid });
            const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the breakpoint', 20000);
            await c.drainStops();
            check(hit.body.reason === 'breakpoint', prog.name + ': first stop is ' + hit.body.reason + ', not the breakpoint');
            here = await where();
        }
        check(here.at === prog.start, prog.name + ': starts at ' + here.at + ', expected ' + prog.start);
        for (let i = 0; i < prog.steps.length; i++) {
            const [req, want, depthChange] = prog.steps[i];
            // 'next+pause': a line that never ends. The step must still be running after a while, and a pause ends it
            const paused = req.endsWith('+pause');
            const r = await c.request(paused ? req.replace('+pause', '') : req, { threadId: tid });
            check(r.success, prog.name + ': ' + req + ' failed: ' + JSON.stringify(r));
            if (paused) {
                await new Promise((resolve) => setTimeout(resolve, 800));
                check(!c.msgs.some((m) => m.type === 'event' && m.event === 'stopped'), prog.name + ': the step ended by itself on a line that never ends');
                const pr = await c.request('pause', { threadId: tid });
                check(pr.success, prog.name + ': pause failed: ' + JSON.stringify(pr));
            }
            let ev;
            try {
                ev = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop after ' + req, 10000);
            } catch (e) {
                check(false, prog.name + ': step ' + (i + 1) + ' ' + req + ' (expected ' + want + ') did not stop' + (process.env.STEP_LOG ? '\n' + log.slice(-1500) : ''));
                break;
            }
            await c.drainStops();
            const was = here;
            here = await where();
            check(ev.body.reason === (paused ? 'pause' : 'step'), prog.name + ': step ' + (i + 1) + ' ' + req + ' stopped for reason ' + ev.body.reason);
            check(here.at === want, prog.name + ': step ' + (i + 1) + ' ' + req + ' stopped at ' + here.at + ', expected ' + want);
            if (depthChange !== undefined) check(here.depth - was.depth === depthChange, prog.name + ': step ' + (i + 1) + ' ' + req + ' changed the call depth by ' + (here.depth - was.depth) + ', expected ' + depthChange);
        }
        c.socket.destroy();
    } catch (e) {
        check(false, prog.name + ': ' + e.message);
    } finally {
        // wait until nd100x is gone: the next session may pick the same port, and a connect would reach the dying process
        const gone = new Promise((resolve) => child.once('exit', resolve));
        child.kill();
        await Promise.race([gone, new Promise((resolve) => setTimeout(resolve, 3000))]);
        if (child.exitCode === null && child.signalCode === null) child.kill('SIGKILL');
    }
}

async function main() {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nd-step-'));

    // --- NPL: a CALL to a routine (JPL) ---
    {
        const src = path.join(dir, 'n1.npl');
        fs.writeFileSync(src, 'SUBR S\nS: A:=1\nCALL OTHER\nA:=A+10\n*MON 0\nRBUS\nSUBR OTHER\nOTHER: A:=A+2\nA:=A+3\nEXIT\nRBUS\n');
        const a = run(npl, ['--messages=modern', '--map=n1.map', 'n1.npl', 'n1.mac'], dir);
        const b = run(mac, ['-b', 'n1.bpun', '-e', 'S', '-S', 'n1.srcmap', '-n', 'n1.npl', 'n1.map', 'n1.mac'], dir);
        check(a.ok && b.ok, 'NPL build failed: ' + a.text + b.text);
        const p = (name, steps) => ({ name: 'npl ' + name, boot: 'bpun', image: path.join(dir, 'n1.bpun'), map: path.join(dir, 'n1.srcmap'), src, start: 'n1.npl:2', steps });
        // line 3 is CALL OTHER: next stays in S, line 8 is the first line of OTHER
        await session(p('next over a CALL', [['next', 'n1.npl:3', 0], ['next', 'n1.npl:4', 0]]));
        await session(p('step in to a CALL', [['next', 'n1.npl:3'], ['stepIn', 'n1.npl:8'], ['next', 'n1.npl:9', 0], ['next', 'n1.npl:10', 0], ['next', 'n1.npl:4']]));
        await session(p('step out of a routine', [['next', 'n1.npl:3'], ['stepIn', 'n1.npl:8'], ['stepOut', 'n1.npl:4']]));
    }

    // --- NPL: a conditional call that is skipped, a conditional jump back, a loop on one line ---
    // build one NPL program (npl, then mac -b and -S) and return the prog description of a session
    const nplProg = (file, text) => {
        const base = file.replace(/\.npl$/, '');
        const src = path.join(dir, file);
        fs.writeFileSync(src, text);
        const a = run(npl, ['--messages=modern', '--map=' + base + '.map', file, base + '.mac'], dir);
        const b = run(mac, ['-b', base + '.bpun', '-e', 'S', '-S', base + '.srcmap', '-n', file, base + '.map', base + '.mac'], dir);
        check(a.ok && b.ok, 'NPL build of ' + file + ' failed: ' + a.text + b.text);
        return (name, steps) => ({ name: 'npl ' + name, boot: 'bpun', image: path.join(dir, base + '.bpun'), map: path.join(dir, base + '.srcmap'), src, start: file + ':2', steps });
    };
    {
        // line 3 calls OTHER only when A>5 (A is 1: skipped), line 5 calls it with A=11 (taken); OTHER is lines 10 to 11
        const p = nplProg('n2.npl', 'SUBR S\nS: A:=1\nIF A>5 THEN CALL OTHER FI\nA:=A+10\nIF A>5 THEN CALL OTHER FI\nA:=A+20\n*MON 0\nRBUS\nSUBR OTHER\nOTHER: A:=A+2\nEXIT\nRBUS\n');
        await session(p('next over a call that is skipped and one that is taken', [['next', 'n2.npl:3', 0], ['next', 'n2.npl:4', 0], ['next', 'n2.npl:5', 0], ['next', 'n2.npl:6', 0], ['next', 'n2.npl:7', 0]]));
        await session(p('step in on a line whose call is skipped', [['next', 'n2.npl:3', 0], ['stepIn', 'n2.npl:4', 0], ['next', 'n2.npl:5', 0]]));
        await session(p('step in on a line whose call is taken', [['next', 'n2.npl:3', 0], ['next', 'n2.npl:4', 0], ['next', 'n2.npl:5', 0], ['stepIn', 'n2.npl:10'], ['next', 'n2.npl:11'], ['next', 'n2.npl:6']]));
        await session(p('step out of a routine called from a conditional line', [['next', 'n2.npl:3'], ['next', 'n2.npl:4'], ['next', 'n2.npl:5'], ['stepIn', 'n2.npl:10'], ['stepOut', 'n2.npl:6']]));
    }
    {
        // IF A<3 GO L1 on line 4 jumps back to line 3 for A=1 and A=2, and goes on to line 5 for A=3
        const p = nplProg('n3.npl', 'SUBR S\nS: A:=0\nL1: A:=A+1\nIF A<3 GO L1\nA:=A+100\n*MON 0\nRBUS\n');
        await session(p('a conditional jump back, taken twice and then not', [['next', 'n3.npl:3', 0], ['next', 'n3.npl:4', 0], ['next', 'n3.npl:3', 0], ['next', 'n3.npl:4', 0], ['next', 'n3.npl:3', 0], ['next', 'n3.npl:4', 0], ['next', 'n3.npl:5', 0], ['next', 'n3.npl:6', 0]]));
        await session(p('step in on a conditional jump', [['next', 'n3.npl:3'], ['next', 'n3.npl:4'], ['stepIn', 'n3.npl:3'], ['stepIn', 'n3.npl:4']]));
    }
    {
        // line 3 is a loop of 100 turns that does not leave the line (FOR X:=1 TO 100 DO OD): the line has been executed when the loop is done
        const p = nplProg('n4.npl', 'SUBR S\nS: A:=1\nFOR X:=1 TO 100 DO OD\nA:=A+10\n*MON 0\nRBUS\n');
        await session(p('next over a loop that stays on one line', [['next', 'n4.npl:3', 0], ['next', 'n4.npl:4', 0], ['next', 'n4.npl:5', 0]]));
        await session(p('step in on a loop that stays on one line', [['next', 'n4.npl:3'], ['stepIn', 'n4.npl:4']]));
    }
    {
        // the loop head is the first instruction of line 3 (COPY SA DA AD1), so every turn of the loop comes back to where the line began;
        // the line has been executed when the loop is left on A=100 (line 4)
        const p = nplProg('n5.npl', 'SUBR S\nS: A:=1\nDO A:=A+1 IF A>=100 THEN GO OUT FI OD\nOUT: A:=A+10\n*MON 0\nRBUS\n');
        await session(p('next over a loop whose head is the start of its line', [['next', 'n5.npl:3', 0], ['next', 'n5.npl:4', 0], ['next', 'n5.npl:5', 0]]));
        await session(p('step in on a loop whose head is the start of its line', [['next', 'n5.npl:3'], ['stepIn', 'n5.npl:4']]));
    }

    {
        // line 3 never ends (DO OD jumps to itself): next keeps running, and a pause ends it on line 3
        const p = nplProg('n6.npl', 'SUBR S\nS: A:=1\nDO OD\nA:=A+10\n*MON 0\nRBUS\n');
        await session(p('next over a line that never ends, ended by a pause', [['next', 'n6.npl:3', 0], ['next+pause', 'n6.npl:3', 0]]));
        await session(p('step in on a line that never ends, ended by a pause', [['next', 'n6.npl:3', 0], ['stepIn+pause', 'n6.npl:3', 0]]));
    }

    // --- assembly: nd100-as -ag ---
    if (!have(asm) || !have(ld)) {
        console.log('SKIPPED assembly: ' + asm + ' or ' + ld + ' not found');
    } else {
        const src = path.join(dir, 'a1.s');
        fs.writeFileSync(src, '.text\n.globl start\nstart:\n    rclr da\n    sat 3\n    jpl sub1\n    aaa 1\nloop:\n    aaa 1\n    skp if da eql st\n    jmp loop\n    jpl sub1\n    opcom\nsub1:\n    aaa 5\n    aaa 1\n    exit\n');
        const a = run(asm, ['-u', '-ag', '-o', 'a1.o', 'a1.s'], dir);
        const b = run(ld, ['-m', '-o', 'a1.out', 'a1.o'], dir);
        check(a.ok && b.ok, 'assembly build failed: ' + a.text + b.text);
        const p = (name, steps) => ({ name: 'asm ' + name, boot: 'aout', image: path.join(dir, 'a1.out'), map: path.join(dir, 'a1.srcmap'), src, start: 'a1.s:4', steps });
        // line 6 is jpl sub1, line 15 the first line of sub1, line 17 its exit
        await session(p('next over a JPL', [['next', 'a1.s:5'], ['next', 'a1.s:6'], ['next', 'a1.s:7'], ['next', 'a1.s:9'], ['next', 'a1.s:10'], ['next', 'a1.s:11'], ['next', 'a1.s:9']]));
        await session(p('step in to a JPL', [['next', 'a1.s:5'], ['next', 'a1.s:6'], ['stepIn', 'a1.s:15'], ['next', 'a1.s:16'], ['next', 'a1.s:17'], ['next', 'a1.s:7']]));
        await session(p('step out of a routine', [['next', 'a1.s:5'], ['next', 'a1.s:6'], ['stepIn', 'a1.s:15'], ['stepOut', 'a1.s:7']]));

        // a jump around a call (line 6 jumps to line 9, the call on line 7 is never run), then a call that is run (line 10)
        const src2 = path.join(dir, 'a2.s');
        fs.writeFileSync(src2, '.text\n.globl start\nstart:\n    rclr da\n    sat 3\n    jmp skip\n    jpl sub1\nskip:\n    aaa 1\n    jpl sub1\n    aaa 2\n    opcom\nsub1:\n    aaa 5\n    exit\n');
        const a2 = run(asm, ['-u', '-ag', '-o', 'a2.o', 'a2.s'], dir);
        const b2 = run(ld, ['-m', '-o', 'a2.out', 'a2.o'], dir);
        check(a2.ok && b2.ok, 'assembly build of a2.s failed: ' + a2.text + b2.text);
        const p2 = (name, steps) => ({ name: 'asm ' + name, boot: 'aout', image: path.join(dir, 'a2.out'), map: path.join(dir, 'a2.srcmap'), src: src2, start: 'a2.s:4', steps });
        await session(p2('next over a jump that goes round a call', [['next', 'a2.s:5', 0], ['next', 'a2.s:6', 0], ['next', 'a2.s:9', 0], ['next', 'a2.s:10', 0], ['next', 'a2.s:11', 0], ['next', 'a2.s:12', 0]]));
        await session(p2('step in after a jump round a call, and the exit back to the caller', [['next', 'a2.s:5'], ['next', 'a2.s:6'], ['next', 'a2.s:9'], ['next', 'a2.s:10'], ['stepIn', 'a2.s:14'], ['next', 'a2.s:15'], ['next', 'a2.s:11']]));
    }

    // --- C: PCC -g (STABS), nd100-ld -m writes the .srcmap ---
    const crt = ['crt0.o', 'crt0_helper.o', 'csav.o', 'cret.o', '__lsh.o', '__rsh.o', '__ursh.o', 'cptr_add.o', 'cptr_sub.o'].map((f) => path.join(libc, 'build/crt', f));
    if (!have(asm) || !have(ld) || !fs.existsSync(ccom) || !fs.existsSync(cpp) || !crt.every((f) => fs.existsSync(f)) || !fs.existsSync(path.join(libc, 'lib/libc.a'))) {
        console.log('SKIPPED C: ccom, cpp or the built nd100-libc (' + libc + ') not found');
    } else {
        const src = path.join(dir, 'c1.c');
        fs.writeFileSync(src, [
            'int g;', '', 'int add(int a, int b)', '{', '    int r;', '    r = a + b;', '    return r;', '}', '',
            'int main(void)', '{', '    int i;', '    int s;', '    s = 0;', '    for (i = 0; i < 3; i++)', '    {',
            '        s = add(s, i);', '    }', '    g = s;', '    if (g > 2)', '    {', '        g = g + 10;', '    }', '    return g;', '}', ''].join('\n'));
        const a = run(cpp, ['-I', path.join(libc, 'include'), 'c1.c', 'c1.i'], dir);
        const b = runPipe(ccom, ['-g', '-xuchar', 'c1.i'], dir, path.join(dir, 'c1.s'));
        const c = run(asm, ['-u', '-ag', '-o', 'c1.o', 'c1.s'], dir);
        const d = run(ld, ['-m', '-o', 'c1.out'].concat(crt, ['c1.o', '-L', path.join(libc, 'lib'), '-lc']), dir);
        check(a.ok && b.ok && c.ok && d.ok, 'C build failed: ' + a.text + b.text + c.text + d.text);
        const p = (name, breakLine, start, steps) => ({ name: 'c ' + name, boot: 'aout', image: path.join(dir, 'c1.out'), map: path.join(dir, 'c1.srcmap'), src, breakLine, start, steps });
        // lines: 15 for, 17 s = add(s, i), 18 the closing brace of the loop, 19 g = s, 20 if, 22 g = g + 10, 24 return g,
        // 6 r = a + b (the first line of add), 7 return r, 8 the closing brace of add
        await session(p('next over a call and round a loop', 15, 'c1.c:15', [['next', 'c1.c:17', 0], ['next', 'c1.c:18', 0], ['next', 'c1.c:15', 0], ['next', 'c1.c:17', 0], ['next', 'c1.c:18'], ['next', 'c1.c:15'], ['next', 'c1.c:17'], ['next', 'c1.c:18'], ['next', 'c1.c:15'], ['next', 'c1.c:19'], ['next', 'c1.c:20'], ['next', 'c1.c:22'], ['next', 'c1.c:24'], ['next', 'c1.c:25']]));
        await session(p('step in to the first line of a function', 17, 'c1.c:17', [['stepIn', 'c1.c:6', 1], ['next', 'c1.c:7', 0], ['next', 'c1.c:8', 0]]));
        await session(p('the closing brace returns to the caller', 8, 'c1.c:8', [['next', 'c1.c:17', -1], ['next', 'c1.c:18', 0]]));
        await session(p('step out of a function', 6, 'c1.c:6', [['stepOut', 'c1.c:17', -1]]));

        // a call on the same line as its condition: line 12 does not call add (i is 1), line 14 does
        const src2 = path.join(dir, 'c2.c');
        fs.writeFileSync(src2, [
            'int g;', '', 'int add(int a, int b)', '{', '    return a + b;', '}', '', 'int main(void)', '{', '    int i;', '    i = 1;',
            '    if (i > 5) g = add(g, i);', '    g = g + 1;', '    if (i < 5) g = add(g, i);', '    g = g + 2;', '    return g;', '}', ''].join('\n'));
        const a2 = run(cpp, ['-I', path.join(libc, 'include'), 'c2.c', 'c2.i'], dir);
        const b2 = runPipe(ccom, ['-g', '-xuchar', 'c2.i'], dir, path.join(dir, 'c2.s'));
        const c2 = run(asm, ['-u', '-ag', '-o', 'c2.o', 'c2.s'], dir);
        const d2 = run(ld, ['-m', '-o', 'c2.out'].concat(crt, ['c2.o', '-L', path.join(libc, 'lib'), '-lc']), dir);
        check(a2.ok && b2.ok && c2.ok && d2.ok, 'C build of c2.c failed: ' + a2.text + b2.text + c2.text + d2.text);
        const q = (name, breakLine, start, steps) => ({ name: 'c ' + name, boot: 'aout', image: path.join(dir, 'c2.out'), map: path.join(dir, 'c2.srcmap'), src: src2, breakLine, start, steps });
        await session(q('next over a call that is skipped and one that is taken', 11, 'c2.c:11', [['next', 'c2.c:12', 0], ['next', 'c2.c:13', 0], ['next', 'c2.c:14', 0], ['next', 'c2.c:15', 0], ['next', 'c2.c:16', 0]]));
        await session(q('step in on a line whose call is skipped', 11, 'c2.c:11', [['next', 'c2.c:12'], ['stepIn', 'c2.c:13', 0], ['next', 'c2.c:14']]));
        await session(q('step in on a line whose call is taken, then step out', 14, 'c2.c:14', [['stepIn', 'c2.c:5', 1], ['stepOut', 'c2.c:14', -1], ['next', 'c2.c:15', 0]]));
    }

    console.log(checks + ' checks, ' + failed + ' failed');
    fs.rmSync(dir, { recursive: true, force: true });
    process.exit(failed ? 1 : 0);
}
main().catch((e) => { console.log('ERR ' + e.message); process.exit(1); });
