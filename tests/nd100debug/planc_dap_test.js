// planc_dap_test.js - a PLANC program debugged on the ND-100, under SINTRAN III on nd100x, through
// the debug protocol (DAP): planc-run --on 100 --debug PORT boots and runs tests/oracle100/N100A.PLNC,
// this client attaches with the source map planc-run wrote, sets a breakpoint on source line 12,
// waits for the program to reach it, and steps over two lines.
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
const { missingTools, checker, startRun, lineOf, snapshot, dec, checkRadixes } = require('./dap_lib');

const [plancRun, source, outFile, work] = process.argv.slice(2);
if (!plancRun || !source || !outFile || !work) {
    console.log('usage: node planc_dap_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}
const port = Number(process.env.ND100_DEBUG_TEST_PORT || 4791);
const missing = missingTools();
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_test needs ' + missing.join(', '));
    process.exit(77);
}
const t = checker();
const check = t.check;
const run = startRun(plancRun, source, work, port);
const src = run.src;
const map = run.map;

async function main() {
    const c = await run.connect();
    const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    check(fs.existsSync(map), 'planc-run wrote no source map ' + map);
    const attach = await c.request('attach', { mapFile: map, sourceFile: src, programFromFirstStop: true });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 12 }] });
    check(bp.success && bp.body.breakpoints.length === 1 && bp.body.breakpoints[0].verified, 'the breakpoint on line 12 is not verified: ' + JSON.stringify(bp.body));
    await c.request('configurationDone');
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    // the machine runs (it booted before the attach); the program starts after configurationDone
    const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the breakpoint on line 12', 600000);
    const tid = hit.body.threadId || 1;
    check(hit.body.reason === 'breakpoint', 'stopped for reason ' + hit.body.reason + ', expected breakpoint');
    const at = await lineOf(c, tid);
    console.log('stopped: ' + hit.body.reason + ' at line ' + at.line + ' (' + at.pc + ')');
    check(at.line === 12 && at.file === src, 'stopped on ' + at.file + ':' + at.line + ', expected ' + src + ':12');
    let before = await snapshot(c, tid);
    // the module's variables (Globals, from the GLOBAL lines of the source map): at line 12 a is 7, b 300, and c
    // holds b - a of line 10, 293; the attach names no radix, so nd100x shows them in octal, a word as 6 digits and B
    check(dec(before.get('Globals/A')) === 7 && dec(before.get('Globals/B')) === 300 && dec(before.get('Globals/C')) === 293,
        'Globals at line 12: A ' + before.get('Globals/A') + ', B ' + before.get('Globals/B') + ', C ' + before.get('Globals/C') + ', expected 7, 300, 293');
    check(before.get('Globals/A') === '000007B' && before.get('Globals/B') === '000454B' && before.get('Globals/C') === '000445B',
        'Globals at line 12 in the default radix: A ' + before.get('Globals/A') + ', B ' + before.get('Globals/B') + ', C ' + before.get('Globals/C') + ', expected 000007B, 000454B, 000445B');
    // the same values in octal, decimal and hex, switched in the session three ways (setRadix, the console command, format hex)
    const radixViews = await checkRadixes(c, tid, check, 'octal');
    check(radixViews.decimal.vars.get('Globals/B') === '300' && radixViews.hex.vars.get('Globals/B') === '012CH',
        'Globals/B in decimal ' + radixViews.decimal.vars.get('Globals/B') + ', in hex ' + radixViews.hex.vars.get('Globals/B') + ', expected 300 and 012CH');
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
    const code = await Promise.race([run.ended, new Promise((r) => setTimeout(() => r('timeout'), 300000))]);
    check(code === 0, 'planc-run ended with ' + code);
    const want = fs.readFileSync(outFile, 'latin1').replace(/\r/g, '');
    check(run.printed.replace(/\r/g, '') === want, 'the program printed\n' + run.printed + '\nexpected\n' + want);
    try { await c.request('disconnect', {}, 3000); } catch (e) { /* nd100x is gone with planc-run */ }
    c.socket.destroy();
}

main().catch((e) => { check(false, e.message); }).finally(async () => {
    await run.stop();
    if (t.failed) console.log('--- planc-run said:\n' + run.said);
    console.log(t.checks + ' checks, ' + t.failed + ' failed');
    process.exit(t.failed ? 1 : 0);
});
