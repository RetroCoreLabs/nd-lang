// planc_dap_units_test.js - a PLANC program of two units debugged on the ND-100, under SINTRAN III on nd100x, through
// the debug protocol (DAP): planc-run --on 100 --debug PORT MA1.PLNC MA2.PLNC compiles both, the real BRF-LINKER loads
// MA1 at 0 and MA2 behind it, and the source map planc-run writes holds both units at those addresses.
//
//   node planc_dap_units_test.js PLANC_RUN MAIN_SOURCE OTHER_SOURCE OUT_FILE WORK_DIR
//
// Expected, read off the source text of tests/oracle100/MA1.PLNC and MA2.PLNC: line 15 of MA1 is `addone(gw) =: k`,
// line 9 of MA2 is `n + 1 RETURN`, the body of addone. A breakpoint on MA1:15 stops first; a next over that line runs
// the call, and the breakpoint on MA2:9 inside addone ends the step there (reason breakpoint, in the second unit). At
// that stop MA2's GV is 7 (its initial value) and GW 8 (gv + 1, line 13 of MA1). A continue then runs the program to
// its end with no other stop - the step's own temporary breakpoints are gone (nd100x BUGS.md D3) - and it prints what
// the real compiler's program printed (OUT_FILE, from the oracle).
//
// Needs ND100X, ND100_IMAGE (a pack with SINTRAN, BRF-LINKER and PLANC-1BANK), nd100-as (on the PATH or ND100_AS),
// ndtool and bash, as planc_run_100 does. Without them: NOT RUN, exit 77. The port is ND100_DEBUG_TEST_PORT,
// default 4810.
'use strict';
const fs = require('fs');
const path = require('path');
const { missingTools, checker, startRun, lineOf, snapshot, dec } = require('./dap_lib');

const [plancRun, mainSource, otherSource, outFile, work] = process.argv.slice(2);
if (!plancRun || !mainSource || !otherSource || !outFile || !work) {
    console.log('usage: node planc_dap_units_test.js PLANC_RUN MAIN_SOURCE OTHER_SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}
const port = Number(process.env.ND100_DEBUG_TEST_PORT || 4810);
const missing = missingTools();
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_units_test needs ' + missing.join(', '));
    process.exit(77);
}
const t = checker();
const check = t.check;
const run = startRun(plancRun, mainSource, work, port, [otherSource]);
const src = run.src;
const other = path.resolve(otherSource);

async function main() {
    const c = await run.connect();
    const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    const mapText = fs.existsSync(run.map) ? fs.readFileSync(run.map, 'latin1') : '';
    // MA2 is loaded behind MA1: its lines are in the map at 1004 or above (MA1 takes 0 to 1003, measured with the real
    // compiler's MA1; our MA1 has its own length, so only "above MA1's last line" is checked here)
    const lines = (file) => [...mapText.matchAll(/^(.*):(\d+) -> ([0-7]{6})$/mg)].filter((m) => m[1] === file).map((m) => parseInt(m[3], 8));
    const mainLines = lines(src);
    const otherLines = lines(other);
    check(mainLines.length > 0 && otherLines.length > 0, 'the source map has no lines for ' + src + ' (' + mainLines.length + ') or ' + other + ' (' + otherLines.length + ')');
    check(Math.min(...otherLines) > Math.max(...mainLines), 'the lines of the second unit are not behind the first: ' + Math.min(...otherLines).toString(8) + ' and ' + Math.max(...mainLines).toString(8));
    const attach = await c.request('attach', { mapFile: run.map, sourceFile: src, programFromFirstStop: true, radix: 'decimal' });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const bp1 = await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 15 }] });
    check(bp1.success && bp1.body.breakpoints.length === 1 && bp1.body.breakpoints[0].verified, 'the breakpoint on MA1 line 15 is not verified: ' + JSON.stringify(bp1.body));
    const bp2 = await c.request('setBreakpoints', { source: { path: other }, breakpoints: [{ line: 9 }] });
    check(bp2.success && bp2.body.breakpoints.length === 1 && bp2.body.breakpoints[0].verified, 'the breakpoint on MA2 line 9 is not verified: ' + JSON.stringify(bp2.body));
    await c.request('configurationDone');
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    // the machine runs (it booted before the attach); the program starts after configurationDone
    const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop at the breakpoint on MA1 line 15', 600000);
    const tid = hit.body.threadId || 1;
    let at = await lineOf(c, tid);
    console.log('stopped: ' + hit.body.reason + ' at ' + at.file + ':' + at.line + ' (' + at.pc + ')');
    check(hit.body.reason === 'breakpoint' && at.file === src && at.line === 15, 'stopped for ' + hit.body.reason + ' on ' + at.file + ':' + at.line + ', expected the breakpoint on ' + src + ':15');
    // a next over the call of addone: the breakpoint inside it ends the step, in the second unit
    const r = await c.request('next', { threadId: tid });
    check(r.success, 'next failed: ' + JSON.stringify(r));
    const st = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop in addone', 60000);
    at = await lineOf(c, st.body.threadId || tid);
    console.log('next: ' + st.body.reason + ' at ' + at.file + ':' + at.line + ' (' + at.pc + ')');
    check(st.body.reason === 'breakpoint' && at.file === other && at.line === 9, 'next stopped for ' + st.body.reason + ' on ' + at.file + ':' + at.line + ', expected the breakpoint on ' + other + ':9');
    const v = await snapshot(c, st.body.threadId || tid);
    check(dec(v.get('Globals/GV')) === 7 && dec(v.get('Globals/GW')) === 8, 'Globals of MA2 in addone: GV ' + v.get('Globals/GV') + ', GW ' + v.get('Globals/GW') + ', expected 7 and 8');
    // a continue runs to the end: no stop at a temporary breakpoint the next had armed after the call
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [] });
    await c.request('setBreakpoints', { source: { path: other }, breakpoints: [] });
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    await c.request('continue', { threadId: tid });
    const code = await Promise.race([run.ended, new Promise((x) => setTimeout(() => x('timeout'), 300000))]);
    const stops = c.msgs.filter((m) => m.type === 'event' && m.event === 'stopped');
    check(stops.length === 0, 'the continue stopped again: ' + JSON.stringify(stops.map((m) => m.body)));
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
