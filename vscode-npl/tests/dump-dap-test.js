// dump-dap-test.js - a crash dump opened in the debugger of an emulator, the way the extension does it, without VS Code.
//
//   node tests/dump-dap-test.js --emulator PATH --dump FILE
//
// --emulator  nd100x or nd500x, the one the dump is of, built with its debugger (on Windows: its path inside WSL)
// --dump      a dump (on Windows: its path inside WSL); test_dap_dump make FILE in the build of nd100x or nd500x writes one
// The emulator is started with the command line of a session with the attribute "dump" (dumpCommand), and the session's
// requests are changed as the extension changes them (dumpRequest, dumpAnswer): "launch" goes out as "attach".
'use strict';
const net = require('net');
const { spawn, spawnSync } = require('child_process');
const run = require('../out/plancrun.js');

const opt = (n) => { const i = process.argv.indexOf(n); return i >= 0 ? process.argv[i + 1] : undefined; };
const emulator = opt('--emulator');
const dump = opt('--dump');
if (!emulator || !dump) {
    console.log('usage: node tests/dump-dap-test.js --emulator PATH --dump FILE');
    process.exit(2);
}
const windows = process.platform === 'win32';
let failed = 0;
function check(cond, text) {
    if (!cond) { failed++; console.log('FAIL ' + text); }
}
const head = windows ? spawnSync('wsl.exe', ['--', 'head', '-c', '64', dump], { encoding: 'latin1' }).stdout
    : require('fs').readFileSync(dump, 'latin1').slice(0, 64);
const machine = run.dumpMachine(head);
check(machine === '100' || machine === '500', 'the machine of the dump: ' + machine);

async function main() {
    const port = 4800 + Math.floor(Math.random() * 90);
    const line = run.dumpCommand(dump, emulator, windows, port);
    const child = spawn(line.command, line.args, { stdio: ['ignore', 'pipe', 'pipe'] });
    let said = '';
    let gone = false;
    child.stdout.on('data', (d) => { said += d; });
    child.stderr.on('data', (d) => { said += d; });
    child.on('exit', () => { gone = true; });
    for (let i = 0; i < 100 && !gone && !run.DUMP_READY.test(said); i++) await new Promise((r) => setTimeout(r, 100));
    check(run.DUMP_READY.test(said), 'the emulator said that it listens: ' + said);
    // through wsl.exe the port answers a moment later (connectPort of the extension tries as well)
    let sock;
    for (let i = 0; i < 50 && sock === undefined; i++) {
        sock = await new Promise((res) => {
            const c = net.connect(port, '127.0.0.1');
            c.on('connect', () => res(c));
            c.on('error', () => res(undefined));
        });
        if (sock === undefined) await new Promise((r) => setTimeout(r, 100));
    }
    check(sock !== undefined, 'the port answers');
    if (sock === undefined) { child.kill(); process.exit(1); }
    let buf = Buffer.alloc(0);
    const got = [];
    sock.on('error', (e) => check(false, String(e)));
    sock.on('data', (d) => {
        buf = Buffer.concat([buf, d]);
        for (;;) {
            const at = buf.indexOf('\r\n\r\n');
            const m = at < 0 ? null : /Content-Length: (\d+)/i.exec(buf.subarray(0, at).toString());
            if (m === null || buf.length < at + 4 + Number(m[1])) return;
            got.push(run.dumpAnswer(JSON.parse(buf.subarray(at + 4, at + 4 + Number(m[1])).toString('utf8')), 'launch'));
            buf = buf.subarray(at + 4 + Number(m[1]));
        }
    });
    let seq = 0;
    const until = async (test) => {
        for (let i = 0; i < 100; i++) {
            const v = got.find(test);
            if (v !== undefined) return v;
            await new Promise((r) => setTimeout(r, 50));
        }
        return undefined;
    };
    const ask = async (command, args) => {
        const s = ++seq;
        const b = Buffer.from(JSON.stringify(run.dumpRequest({ seq: s, type: 'request', command, arguments: args }, run.dumpAttachArguments(undefined, undefined, windows, 'octal'))));
        sock.write(Buffer.concat([Buffer.from('Content-Length: ' + b.length + '\r\n\r\n'), b]));
        return await until((m) => m.type === 'response' && m.request_seq === s);
    };
    let r = await ask('initialize', { adapterID: 'npl', linesStartAt1: true, columnsStartAt1: true });
    check(r && r.success, 'initialize: ' + JSON.stringify(r));
    r = await ask('launch', { dump, radix: 'octal' });
    check(r && r.success && r.command === 'launch', 'launch of a dump: ' + JSON.stringify(r));
    r = await ask('configurationDone', {});
    check(r && r.success, 'configurationDone: ' + JSON.stringify(r));
    const stop = await until((m) => m.type === 'event' && m.event === 'stopped');
    check(stop && stop.body.reason === 'exception' && /\S/.test(stop.body.text || stop.body.description || ''), 'the stop of the dump: ' + JSON.stringify(stop));
    r = await ask('threads', {});
    const thread = r && r.body && r.body.threads && r.body.threads[0] ? r.body.threads[0].id : 1;
    r = await ask('stackTrace', { threadId: thread, startFrame: 0, levels: 5 });
    check(r && r.success && r.body.stackFrames.length >= 1, 'the stack of the dump: ' + JSON.stringify(r));
    r = await ask('continue', { threadId: thread });
    check(r && !r.success, 'a dump does not run: ' + JSON.stringify(r));
    await ask('disconnect', {});
    sock.destroy();
    const ended = new Promise((res) => { if (gone) res(); else child.on('exit', res); });
    child.kill();
    await ended;
    // the port is free again: nothing of the session is left
    let free = false;
    for (let i = 0; i < 50 && !free; i++) {
        free = await new Promise((res) => {
            const c = net.connect(port, '127.0.0.1');
            c.on('connect', () => { c.destroy(); res(false); });
            c.on('error', () => res(true));
        });
        if (!free) await new Promise((res) => setTimeout(res, 100));
    }
    check(free, 'the emulator still listens after the session ended');
    console.log('dump of the ND-' + machine + ': ' + (failed === 0 ? 'ok' : failed + ' checks failed'));
    process.exit(failed === 0 ? 0 : 1);
}
void main();
