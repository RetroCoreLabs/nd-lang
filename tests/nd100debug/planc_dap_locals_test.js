// planc_dap_locals_test.js - the parameters and locals of a PLANC routine in the debugger, on the ND-100: planc-run --on 100
// --debug PORT runs tests/oracle100/BE01.PLNC under SINTRAN III on nd100x, this client attaches with the source map, sets a
// breakpoint on line 34 (`y + z RETURN` in the routine LOC) and reads the Locals scope.
//
//   node planc_dap_locals_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// Expected, read off the source text of BE01: LOC is called first as loc(4) (line 59); at line 34 its parameter P is 4,
// X is P (line 31), Y is X + 1 (line 32), Z is 3 (line 33). planc -g writes their B displacements (stabs 80H, aout2brf.h) and
// aout2brf -S the LOCAL lines nd100x reads. The program then runs to its end and prints what the real compiler's program
// printed (OUT_FILE).
//
// Needs what planc_dap_test.js needs; without it: NOT RUN, exit 77. The port is ND100_DEBUG_TEST_PORT, default 4792.
'use strict';
const fs = require('fs');
const { missingTools, checker, startRun, lineOf, snapshot, dec } = require('./dap_lib');

const [plancRun, source, outFile, work] = process.argv.slice(2);
if (!plancRun || !source || !outFile || !work) {
    console.log('usage: node planc_dap_locals_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}
const port = Number(process.env.ND100_DEBUG_TEST_PORT || 4792);
const missing = missingTools();
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_locals_test needs ' + missing.join(', '));
    process.exit(77);
}
const t = checker();
const check = t.check;
const run = startRun(plancRun, source, work, port);
const src = run.src;

async function main() {
    const c = await run.connect();
    const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    const mapText = fs.existsSync(run.map) ? fs.readFileSync(run.map, 'latin1') : '';
    check(/^LOCAL:LOC:X:word -> -?\d+$/m.test(mapText), 'the source map has no LOCAL line for X of LOC');
    // decimal: the checks below compare signed values (the radix checks are in planc_dap_test.js)
    const attach = await c.request('attach', { mapFile: run.map, sourceFile: src, programFromFirstStop: true, radix: 'decimal' });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 34 }] });
    check(bp.success && bp.body.breakpoints.length === 1 && bp.body.breakpoints[0].verified, 'the breakpoint on line 34 is not verified: ' + JSON.stringify(bp.body));
    await c.request('configurationDone');
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    // the machine runs (it booted before the attach); the program starts after configurationDone
    const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the breakpoint on line 34', 600000);
    const tid = hit.body.threadId || 1;
    const at = await lineOf(c, tid);
    console.log('stopped: ' + hit.body.reason + ' at line ' + at.line + ' (' + at.pc + ')');
    check(hit.body.reason === 'breakpoint' && at.line === 34, 'stopped for ' + hit.body.reason + ' on line ' + at.line + ', expected the breakpoint on 34');
    const v = await snapshot(c, tid);
    const want = { P: 4, X: 4, Y: 5, Z: 3 };
    for (const name of Object.keys(want)) {
        check(dec(v.get('Locals/' + name)) === want[name], 'Locals/' + name + ' is ' + v.get('Locals/' + name) + ', expected ' + want[name]);
    }
    if (t.failed) {
        // what the Locals were read from: the frames nd100x built (their B) and the raw replies
        const st = await c.request('stackTrace', { threadId: tid });
        console.log('frames: ' + JSON.stringify(st.body.stackFrames));
        const sc = await c.request('scopes', { frameId: st.body.stackFrames[0].id });
        const loc = sc.body.scopes.find((s) => s.name === 'Locals');
        if (loc) console.log('Locals reply: ' + JSON.stringify((await c.request('variables', { variablesReference: loc.variablesReference })).body));
        // the same words through each page table (ispace: the PT of the level's PCR, dspace: its APT), at levels 1 and 0
        for (const ref of ['ispace:0x180@1', 'dspace:0x180@1', 'ispace:0x1102@1','dspace:0x1102@1', 'ispace:0x1102@0', 'dspace:0x1102@0']) {
            const m = await c.request('readMemory', { memoryReference: ref, count: 10 });
            console.log('memory ' + ref + ': ' + (m.body && m.body.data ? Buffer.from(m.body.data, 'base64').toString('hex') : JSON.stringify(m)));
        }
        const sts = [...v.keys()].filter((k) => /STS|PCR|PIL/.test(k)).map((k) => k + '=' + v.get(k));
        console.log('status: ' + sts.join(' '));
    }
    console.log('B: ' +[...v.keys()].filter((k) => /\/B$/.test(k)).map((k) => k + '=' + v.get(k)).join(' '));
    console.log('Locals: ' + [...v.keys()].filter((k) => k.startsWith('Locals/')).map((k) => k + '=' + v.get(k)).join(' '));
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [] });
    await c.request('continue', { threadId: tid });
    const code = await Promise.race([run.ended, new Promise((r) => setTimeout(() => r('timeout'), 300000))]);
    check(code === 0, 'planc-run ended with ' + code);
    const out = fs.readFileSync(outFile, 'latin1').replace(/\r/g, '');
    check(run.printed.replace(/\r/g, '') === out, 'the program printed\n' + run.printed + '\nexpected\n' + out);
    try { await c.request('disconnect', {}, 3000); } catch (e) { /* nd100x is gone with planc-run */ }
    c.socket.destroy();
}

main().catch((e) => { check(false, e.message); }).finally(async () => {
    await run.stop();
    if (t.failed) console.log('--- planc-run said:\n' + run.said);
    console.log(t.checks + ' checks, ' + t.failed + ' failed');
    process.exit(t.failed ? 1 : 0);
});
