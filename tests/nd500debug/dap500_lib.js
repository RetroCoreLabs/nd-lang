// dap500_lib.js - what the PLANC debugging tests on the ND-500 share: the check for the tools, the start of
// planc-run --on 500 --debug PORT (nd500x with --dap PORT --dap-wait) and the connection to its debug protocol (DAP).
// The DAP client and the readers of a stopped program are those of the ND-100 tests (../nd100debug/dap_lib.js).
//
// Used by planc_dap_test.js (N100A: a breakpoint, steps, the module's variables, a logpoint, the end) and
// planc_dap_locals_test.js (BE01: the Locals of a routine, which way B moves on a call, steps into and out of it).
'use strict';
const fs = require('fs');
const net = require('net');
const path = require('path');
const { spawn, spawnSync } = require('child_process');
const { Client } = require('../nd100debug/dap_lib');

// The names of what is missing for a run (NOT RUN, exit 77, when not empty).
function missingTools() {
    const missing = [];
    for (const v of ['ND500X', 'SINTRAN_ROOT', 'NDLINK_PLANC_LIB']) {
        if (!process.env[v] || !fs.existsSync(process.env[v])) missing.push(v);
    }
    if (spawnSync(process.env.ND500_AS || 'nd500-as', ['--help'], { input: '', encoding: 'utf8' }).error) missing.push('nd500-as');
    if (process.platform === 'win32') missing.push('Linux (planc-run --on 500)');
    return missing;
}

// Is nothing listening on the port? Something that already listens (another emulator, another test) would answer in
// place of this nd500x, so a test refuses to run then.
function portFree(port) {
    return new Promise((resolve) => {
        const s = net.connect(port, '127.0.0.1');
        s.on('connect', () => { s.destroy(); resolve(false); });
        s.on('error', () => resolve(true));
    });
}

// Starts planc-run --on 500 --debug PORT on SOURCE as the leader of a process group of its own (stop() sends SIGTERM to
// that group: planc-run and the nd500x it started). Gives map (the source map ndlink -m wrote), printed, said, ended (a
// promise of the exit code), connect(), stop().
function startRun(plancRun, source, work, port) {
    fs.mkdirSync(work, { recursive: true });
    const src = path.resolve(source);
    const r = { src, map: path.join(work, path.basename(src).replace(/\.[^.]*$/, '') + '.map'), printed: '', said: '' };
    const run = spawn(plancRun, ['--on', '500', '--debug', String(port), '--timeout', '600', '--work', work, src],
        { stdio: ['ignore', 'pipe', 'pipe'], detached: true });
    run.stdout.on('data', (d) => { r.printed += d.toString(); });
    run.stderr.on('data', (d) => { r.said += d.toString(); });
    r.ended = new Promise((resolve) => run.on('exit', (code) => resolve(code)));
    r.connect = async () => {
        const ready = Date.now() + 300000;
        while (!/^planc-run: attach now/m.test(r.said)) {
            if (run.exitCode !== null || Date.now() > ready) throw new Error('planc-run never said "attach now"');
            await new Promise((x) => setTimeout(x, 100));
        }
        for (let tries = 0; tries < 600; tries++) {
            const s = await new Promise((resolve) => {
                const c = net.connect(port, '127.0.0.1');
                c.on('connect', () => resolve(c));
                c.on('error', () => resolve(null));
            });
            if (s) return new Client(s);
            if (run.exitCode !== null) break;
            await new Promise((x) => setTimeout(x, 100));
        }
        throw new Error('nd500x did not listen on port ' + port);
    };
    r.stop = async () => {
        if (run.exitCode === null) {
            process.kill(-run.pid, 'SIGTERM');
            await r.ended;
        }
    };
    return r;
}

module.exports = { missingTools, portFree, startRun };
