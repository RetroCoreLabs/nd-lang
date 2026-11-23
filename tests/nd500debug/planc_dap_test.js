// planc_dap_test.js - a PLANC program debugged on the ND-500, under the nd500x emulator (its SINTRAN monitor, --monitor),
// through the debug protocol (DAP): planc-run --on 500 --debug PORT compiles tests/oracle/be/BE01.PLNC with -g, links
// it with ndlink -m (the source map of the domain), and starts nd500x with --dap PORT --dap-wait, which runs nothing
// until this client has attached (mapFile: the map) and sent configurationDone.
//
//   node planc_dap_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// Expected, read off the source text of BE01 (the line numbers are its lines):
//   41  a breakpoint after r1(7): the stop, the frame MAIN, Globals G = 7
//   42  `next` from 41; a `next` from 42 runs the call r3(1,g,3) and ends on 43 with G = 173
//   25  `IF n <= 1` in FACT, six stops (fact(6) down to fact(1)): then seven frames, FACT with N = 1 to 6 (each
//       frame's Locals at its own B) on lines 25, 26, ..., and MAIN on the line of `fact(6) =: h`; every frame name is
//       "ROUTINE +OFFSET @PC" with OFFSET = PC - the FUNC address of the map
//   59  `loc(4) =: g`: a breakpoint; `stepIn` ends in the routine LOC, whose frame base B is read before and after: the
//       way B moves on a call is printed and checked against the rule of nd500x's step over and out
//   34  `y + z RETURN` in LOC: a breakpoint; Locals P = 4, X = 4, Y = 5, Z = 3 (lines 31 to 33)
//       `stepOut` ends on line 60, in MAIN, with G = 8 (loc(4) = 4 + 1 + 3)
//   60  a logpoint "g at 60 = {G}": says "g at 60 = 10B" (8, in the default radix octal) and does not stop
// The program then runs to its end: the events "exited" (code 0) and "terminated", and what it printed is OUT_FILE,
// the output of the real PLANC-500 compiler's program.
//
// Needs ND500X, SINTRAN_ROOT, NDLINK_PLANC_LIB and nd500-as (on the PATH or ND500_AS), as planc_run_500 does. Without
// them: NOT RUN, exit 77. The port is ND500_DEBUG_TEST_PORT, default 4593 (the ND-100 tests use 4790 to 4799); a port
// something already listens on fails the test before the run. Every message is printed with DAP_TRACE=1.
'use strict';
const fs = require('fs');
const path = require('path');
const { checker, lineOf, snapshot, dec, num, checkRadixes } = require('../nd100debug/dap_lib');
const { missingTools, portFree, startRun } = require('./dap500_lib');

const [plancRun, source, outFile, work] = process.argv.slice(2);
if (!plancRun || !source || !outFile || !work) {
    console.log('usage: node planc_dap_test.js PLANC_RUN SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}
const port = Number(process.env.ND500_DEBUG_TEST_PORT || 4593);
const missing = missingTools();
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_test (ND-500) needs ' + missing.join(', '));
    process.exit(77);
}
const t = checker();
const check = t.check;
let run = null;

async function regB(c, tid) {
    const all = await snapshot(c, tid);
    return num(all.get('Addressing/B') || all.get('Core/B') || all.get('Integer Registers/B'));
}

// Is the frame's name "ROUTINE +OFFSET @PC" with OFFSET = PC - the FUNC address of ROUTINE in the source map (ndlink -m)?
let mapFuncs = null;
function frameNameOk(frame, routine) {
    if (mapFuncs === null) {
        mapFuncs = new Map();
        for (const l of fs.readFileSync(run.map, 'latin1').split('\n')) {
            const m = /^FUNC:(\S+) -> 0x([0-9A-Fa-f]+)/.exec(l);
            if (m) mapFuncs.set(m[1], parseInt(m[2], 16));
        }
    }
    // "NAME +OFFSET @ADDRESS", the numbers in the session's radix (num)
    const m = /^(\S+)\s+\+([0-9A-F]+[BH]?) @/.exec(frame.name);
    const pc = Number(frame.instructionPointerReference);
    return m !== null && m[1] === routine && mapFuncs.has(routine) && num(m[2]) === pc - mapFuncs.get(routine);
}

async function stopAfter(c, what, ms) {
    return c.until((m) => m.type === 'event' && m.event === 'stopped', what, ms || 120000);
}

async function main() {
    if (!(await portFree(port))) throw new Error('something already listens on port ' + port + ' (set ND500_DEBUG_TEST_PORT)');
    run = startRun(plancRun, source, work, port);
    const src = run.src;
    const c = await run.connect();
    const init = await c.request('initialize', { adapterID: 'nd500x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    const attach = await c.request('attach', { mapFile: run.map, sourceFile: src });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const logpoint = { line: 60, logMessage: 'g at 60 = {G}' };
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 41 }, { line: 59 }, logpoint] });
    check(bp.success && bp.body.breakpoints.length === 3 && bp.body.breakpoints.every((b) => b.verified),
        'the breakpoints on lines 41, 59 and 60 are not verified: ' + JSON.stringify(bp.body));
    await c.request('configurationDone');

    // 41: the breakpoint, the frame, a module variable
    let hit = await stopAfter(c, 'stop at the breakpoint on line 41', 300000);
    const tid = hit.body.threadId || 1;
    let at = await lineOf(c, tid);
    console.log('stopped: ' + hit.body.reason + ' at line ' + at.line + ' (' + at.pc + ')');
    check(hit.body.reason === 'breakpoint' && at.line === 41 && path.basename(at.file || '') === path.basename(src),
        'stopped for ' + hit.body.reason + ' on ' + at.file + ':' + at.line + ', expected a breakpoint on ' + src + ':41');
    let st = await c.request('stackTrace', { threadId: tid });
    check(/^MAIN\b/.test(st.body.stackFrames[0].name), 'the frame is ' + st.body.stackFrames[0].name + ', expected MAIN');
    let vars = await snapshot(c, tid);
    check(dec(vars.get('Globals/G')) === 7, 'Globals/G at line 41: ' + vars.get('Globals/G') + ', expected 7');
    // the attach names no radix: octal, as the ND-500 monitor prints a number (no leading zeros, B)
    check(vars.get('Globals/G') === '7B', 'Globals/G at line 41 in the default radix: ' + vars.get('Globals/G') + ', expected 7B');
    // the same values in octal, decimal and hex, switched in the session three ways (setRadix, the console command, format hex)
    await checkRadixes(c, tid, check, 'octal');

    // 41 -> 42 -> 43: the second step runs the call r3(1,g,3)
    for (const want of [42, 43]) {
        await c.request('next', { threadId: tid });
        hit = await stopAfter(c, 'stop after next');
        at = await lineOf(c, tid);
        console.log('next: ' + hit.body.reason + ' at line ' + at.line + ' (' + at.pc + ')');
        check(hit.body.reason === 'step' && at.line === want, 'next stopped for ' + hit.body.reason + ' on line ' + at.line + ', expected a step to ' + want);
    }
    vars = await snapshot(c, tid);
    check(dec(vars.get('Globals/G')) === 173, 'Globals/G at line 43: ' + vars.get('Globals/G') + ', expected 173');

    // 25: `IF n <= 1` in FACT, reached first by `fact(6) =: h`; after five more stops n is 1 and the stack holds six
    // frames of FACT (N = 1 to 6, each caller on line 26, `n * fact(n-1)`) and MAIN on the line of `fact(6) =: h`.
    // Every frame's Locals are read at that frame's B (its PREVB chain).
    const factLine = fs.readFileSync(src, 'latin1').split('\n').findIndex((l) => /^fact\(6\) =: h/.test(l.trim())) + 1;
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 25 }, { line: 59 }, logpoint] });
    for (let n = 6; n >= 1; n--) {
        await c.request('continue', { threadId: tid });
        hit = await stopAfter(c, 'stop at the breakpoint on line 25');
        at = await lineOf(c, tid);
        check(at.line === 25, 'stopped on line ' + at.line + ', expected 25 (FACT, n = ' + n + ')');
    }
    st = await c.request('stackTrace', { threadId: tid });
    const frames = st.body.stackFrames;
    console.log('stack in FACT(1): ' + frames.map((f) => f.name.replace(/\s+/g, ' ') + ' line ' + f.line).join(' | '));
    check(frames.length === 7, frames.length + ' frames in FACT(1), expected 7 (FACT x6, MAIN)');
    for (let k = 0; k < frames.length && k < 7; k++) {
        const want = k < 6 ? 'FACT' : 'MAIN';
        const wantLine = k === 0 ? 25 : k < 6 ? 26 : factLine;
        check(frameNameOk(frames[k], want), 'frame ' + k + ' is "' + frames[k].name + '" at ' + frames[k].instructionPointerReference +
            ', expected ' + want + ' +OFFSET, the offset from its FUNC address in the map');
        check(frames[k].line === wantLine, 'frame ' + k + ' on line ' + frames[k].line + ', expected ' + wantLine);
        if (k < 6) {
            const sc = await c.request('scopes', { frameId: frames[k].id });
            const ls = sc.body.scopes.find((s) => s.name === 'Locals');
            const lv = ls ? await c.request('variables', { variablesReference: ls.variablesReference }) : null;
            const nv = lv && lv.body.variables.find((v) => v.name === 'N');
            check(nv && dec(nv.value) === k + 1, 'frame ' + k + ' Locals N = ' + (nv && nv.value) + ', expected ' + (k + 1));
        }
    }
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 59 }, logpoint] });

    // 59: into LOC; which way B moves on the call
    await c.request('continue', { threadId: tid });
    hit = await stopAfter(c, 'stop at the breakpoint on line 59');
    at = await lineOf(c, tid);
    check(at.line === 59, 'stopped on line ' + at.line + ', expected 59');
    const bMain = await regB(c, tid);
    await c.request('stepIn', { threadId: tid });
    hit = await stopAfter(c, 'stop after stepIn');
    at = await lineOf(c, tid);
    st = await c.request('stackTrace', { threadId: tid });
    const bLoc = await regB(c, tid);
    console.log('stepIn: line ' + at.line + ' in ' + st.body.stackFrames[0].name + '; B in MAIN 0x' + bMain.toString(16) +
        ', B in LOC 0x' + bLoc.toString(16) + ' (' + (bLoc > bMain ? 'up' : bLoc < bMain ? 'down' : 'same') + ')');
    check(/^LOC\b/.test(st.body.stackFrames[0].name) && at.line >= 28 && at.line <= 34,
        'stepIn ended in ' + st.body.stackFrames[0].name + ' line ' + at.line + ', expected LOC lines 28 to 34');
    // the frame name counts its offset from the entry of LOC, not from address 0 (nd500x BUG-3); the caller is MAIN on 59
    check(frameNameOk(st.body.stackFrames[0], 'LOC'), 'the frame name is "' + st.body.stackFrames[0].name + '", expected LOC +OFFSET from its entry');
    check(st.body.stackFrames.length === 2 && /^MAIN\b/.test(st.body.stackFrames[1].name) && st.body.stackFrames[1].line === 59,
        'the frames in LOC: ' + JSON.stringify(st.body.stackFrames.map((f) => [f.name, f.line])) + ', expected LOC, then MAIN on line 59');
    check(bLoc > bMain, 'B moved from 0x' + bMain.toString(16) + ' to 0x' + bLoc.toString(16) + ' on the call: nd500x steps assume a callee has the higher B');

    // 34: the Locals of LOC
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: 34 }, logpoint] });
    await c.request('continue', { threadId: tid });
    hit = await stopAfter(c, 'stop at the breakpoint on line 34');
    at = await lineOf(c, tid);
    check(hit.body.reason === 'breakpoint' && at.line === 34, 'stopped for ' + hit.body.reason + ' on line ' + at.line + ', expected a breakpoint on 34');
    vars = await snapshot(c, tid);
    const loc = ['P', 'X', 'Y', 'Z'].map((n) => dec(vars.get('Locals/' + n)));
    console.log('Locals at line 34: P X Y Z = ' + loc.join(' '));
    check(loc.join(' ') === '4 4 5 3', 'Locals at line 34: P X Y Z = ' + loc.join(' ') + ', expected 4 4 5 3');

    // out of LOC: line 60, where the logpoint also says its text
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: [logpoint] });
    await c.request('stepOut', { threadId: tid });
    hit = await stopAfter(c, 'stop after stepOut');
    at = await lineOf(c, tid);
    st = await c.request('stackTrace', { threadId: tid });
    console.log('stepOut: ' + hit.body.reason + ' at line ' + at.line + ' in ' + st.body.stackFrames[0].name);
    check(hit.body.reason === 'step' && at.line === 60 && /^MAIN\b/.test(st.body.stackFrames[0].name),
        'stepOut stopped for ' + hit.body.reason + ' on line ' + at.line + ' in ' + st.body.stackFrames[0].name + ', expected a step to MAIN line 60');
    vars = await snapshot(c, tid);
    check(dec(vars.get('Globals/G')) === 8, 'Globals/G at line 60: ' + vars.get('Globals/G') + ', expected 8');
    const log = await c.until((m) => m.type === 'event' && m.event === 'output' && /g at 60 = /.test(m.body.output), 'the logpoint text', 30000);
    console.log('logpoint: ' + log.body.output.trim());
    check(/^g at 60 = 10B\s*$/.test(log.body.output), 'the logpoint said ' + JSON.stringify(log.body.output) + ', expected g at 60 = 10B');

    // the end
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    await c.request('continue', { threadId: tid });
    const code = await Promise.race([run.ended, new Promise((r) => setTimeout(() => r('timeout'), 300000))]);
    check(code === 0, 'planc-run ended with ' + code);
    const stops = c.msgs.filter((m) => m.type === 'event' && m.event === 'stopped');
    check(stops.length === 0, 'a stop after the last continue: ' + JSON.stringify(stops));
    const ends = c.msgs.filter((m) => m.type === 'event' && (m.event === 'exited' || m.event === 'terminated')).map((m) => m.event);
    check(ends.join(' ') === 'exited terminated', 'the end of the program gave the events [' + ends.join(' ') + '], expected exited terminated');
    const ex = c.msgs.find((m) => m.type === 'event' && m.event === 'exited');
    check(ex && ex.body && ex.body.exitCode === 0, 'exit code ' + (ex && ex.body && ex.body.exitCode) + ', expected 0');
    const want = fs.readFileSync(outFile, 'latin1').replace(/\r/g, '');
    check(run.printed.replace(/\r/g, '') === want, 'the program printed\n' + run.printed + '\nexpected\n' + want);
    c.socket.destroy();
}

main().catch((e) => { check(false, e.message); }).finally(async () => {
    if (run !== null) await run.stop();
    if (t.failed && run !== null) console.log('--- planc-run said:\n' + run.said);
    console.log(t.checks + ' checks, ' + t.failed + ' failed');
    process.exit(t.failed ? 1 : 0);
});
