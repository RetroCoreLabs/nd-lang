// planc_dap_views_test.js - arrays, records and descriptors in the debugger's Locals and Globals, on the ND-100:
// planc-run --on 100 --debug PORT runs a probe of tests/oracle100 under SINTRAN III on nd100x, this client attaches with
// the source map, stops on a line and opens every array and record in the Locals and Globals scopes.
//
//   node planc_dap_views_test.js CASE PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// CASE is DA3, BE14 or DR3: which probe, which line and which values (the table `cases` below). planc -g writes the type
// and layout of each data-element and local from the front end's layout (docs/debug-types.md), aout2brf -S puts it in
// the GLOBAL and LOCAL lines, nd100x reads memory by it. The values expected are read off the source text and what the
// real compiler's program printed (OUT_FILE); every array is also read back from memory (readMemory at the address the
// debugger shows) and must agree word by word. The program then runs to its end and prints what OUT_FILE holds.
//
// Needs what planc_dap_test.js needs; without it: NOT RUN, exit 77. The port is ND100_DEBUG_TEST_PORT, default 4793.
'use strict';
const fs = require('fs');
const { missingTools, checker, startRun, lineOf, dec } = require('./dap_lib');

const [which, plancRun, source, outFile, work] = process.argv.slice(2);
if (!which || !plancRun || !source || !outFile || !work) {
    console.log('usage: node planc_dap_views_test.js CASE PLANC_RUN SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}

// Text of a BYTES value, one character per element
const chars = (s) => [...s].map((c) => c.charCodeAt(0));

// For each case: the line of the breakpoint, and per variable path (Scope/NAME/[index] or Scope/NAME/COMPONENT) the
// number nd100x must show first. `arrays` names the arrays whose elements are also read back from memory: the path,
// the bytes of one element.
const cases = {
    // el(ia, 3) (line 39) stops at `v(k) RETURN`: V is the descriptor of IA(1:5), (10,20,30,40,50); S is 'abcdefghij'
    DA3: {
        line: 13,
        want: Object.assign(
            { 'Locals/K': 3 },
            ...[10, 20, 30, 40, 50].map((v, i) => ({ ['Locals/V/[' + (i + 1) + ']']: v, ['Globals/IA/[' + (i + 1) + ']']: v })),
            ...chars('abcdefghij').map((v, i) => ({ ['Globals/S/[' + i + ']']: v }))),
        count: { 'Locals/V': 5, 'Globals/IA': 5, 'Globals/S': 10 },
        arrays: [['Locals/V', 2], ['Globals/IA', 2], ['Globals/S', 1]],
    },
    // loc (line 61) at `nm =: sh` (line 32): NM is 'xycdef' (printed by line 31); in the module PR is (5, 100000 in 16
    // bits = -31072, -300, TRUE), QR is (-7 in the top byte of the first word = 249, 220000 in 16 bits = 23392, 4400),
    // T(1:4) is 'abcd' (line 55, printed 'abcd'), U is 'UVWXYZ', S 'UVWXYZghij', HA (100, -200, 300)
    BE14: {
        line: 32,
        want: Object.assign(
            { 'Globals/PR/K1': 5, 'Globals/PR/K2': -31072, 'Globals/PR/K4': -300, 'Globals/QR/Q1': 249, 'Globals/QR/Q2': 23392,
              'Globals/QR/Q4': 4400, 'Globals/HA/[1]': 100, 'Globals/HA/[2]': -200, 'Globals/HA/[3]': 300 },
            ...chars('xycdef').map((v, i) => ({ ['Locals/NM/[' + i + ']']: v })),
            ...chars('abcd').map((v, i) => ({ ['Globals/T/[' + (i + 1) + ']']: v })),
            ...chars('UVWXYZ').map((v, i) => ({ ['Globals/U/[' + i + ']']: v })),
            ...chars('UVWXYZghij').map((v, i) => ({ ['Globals/S/[' + i + ']']: v }))),
        count: { 'Locals/NM': 6, 'Locals/SH': 2, 'Globals/T': 4, 'Globals/PR': 4, 'Globals/QR': 3 },
        arrays: [['Locals/NM', 1], ['Globals/T', 1], ['Globals/S', 1], ['Globals/HA', 2]],
    },
    // lrec(3, r1) (line 54) at `k RETURN` (line 27): R is R1 through its address, (4, 5, 6); LR is (3, 6, ?) - CC is never
    // stored; K is 9 (printed). In the module R1 (4, 5, 6) and R2 after seta(r2, 20): CA 20, CC 21.
    DR3: {
        line: 27,
        want: { 'Locals/V': 3, 'Locals/K': 9, 'Locals/R/CA': 4, 'Locals/R/CB': 5, 'Locals/R/CC': 6, 'Locals/LR/CA': 3,
                'Locals/LR/CB': 6, 'Globals/R1/CA': 4, 'Globals/R1/CB': 5, 'Globals/R1/CC': 6, 'Globals/R2/CA': 20,
                'Globals/R2/CC': 21 },
        count: { 'Locals/R': 3, 'Locals/LR': 3, 'Globals/R1': 3, 'Globals/R2': 3 },
        arrays: [],
    },
};
const cs = cases[which];
if (!cs) {
    console.log('no case ' + which + ' (DA3, BE14, DR3)');
    process.exit(2);
}
const port = Number(process.env.ND100_DEBUG_TEST_PORT || 4793);
const missing = missingTools();
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_views_test needs ' + missing.join(', '));
    process.exit(77);
}
const t = checker();
const check = t.check;
const run = startRun(plancRun, source, work, port);
const src = run.src;

// Every variable of every scope and everything under it, three levels deep: path -> the variable
async function tree(c, threadId) {
    const st = await c.request('stackTrace', { threadId });
    const out = new Map();
    const frame = st.body.stackFrames[0];
    if (!frame) return out;
    const walk = async (ref, at, depth) => {
        const r = await c.request('variables', { variablesReference: ref });
        for (const v of (r.body && r.body.variables) || []) {
            out.set(at + '/' + v.name, v);
            if (v.variablesReference > 0 && depth < 3) await walk(v.variablesReference, at + '/' + v.name, depth + 1);
        }
    };
    const scopes = await c.request('scopes', { frameId: frame.id });
    for (const s of (scopes.body && scopes.body.scopes) || []) {
        if (s.name === 'Locals' || s.name === 'Globals') await walk(s.variablesReference, s.name, 1);
    }
    return out;
}

async function main() {
    const c = await run.connect();
    const init = await c.request('initialize', { adapterID: 'nd100x', linesStartAt1: true, columnsStartAt1: true, pathFormat: 'path' });
    check(init.success, 'initialize failed');
    const attach = await c.request('attach', { mapFile: run.map, sourceFile: src, programFromFirstStop: true });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: [{ line: cs.line }] });
    check(bp.success && bp.body.breakpoints.length === 1 && bp.body.breakpoints[0].verified,
        'the breakpoint on line ' + cs.line + ' is not verified: ' + JSON.stringify(bp.body));
    await c.request('configurationDone');
    c.msgs = c.msgs.filter((m) => !(m.type === 'event' && m.event === 'stopped'));
    const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop on line ' + cs.line, 600000);
    const tid = hit.body.threadId || 1;
    const at = await lineOf(c, tid);
    console.log('stopped: ' + hit.body.reason + ' at line ' + at.line + ' (' + at.pc + ')');
    check(hit.body.reason === 'breakpoint' && at.line === cs.line, 'stopped for ' + hit.body.reason + ' on line ' + at.line);
    const v = await tree(c, tid);
    for (const [path, n] of Object.entries(cs.want)) {
        const got = v.get(path);
        check(got !== undefined && dec(got.value) === n, path + ' is ' + (got ? got.value : 'missing') + ', expected ' + n);
    }
    for (const [path, n] of Object.entries(cs.count)) {
        const kids = [...v.keys()].filter((k) => k.startsWith(path + '/') && k.split('/').length === path.split('/').length + 1);
        check(kids.length === n, path + ' opens to ' + kids.length + ' children, expected ' + n);
    }
    // each array read back from memory: the address in its value ("(LO:HI) at OOOOOO", a word address), the elements
    // from the lowest index on, byte k of the area at byte (k + pad); the words of the reply high byte first
    for (const [path, es] of cs.arrays) {
        const a = v.get(path);
        const m = a && /\((-?\d+):(-?\d+)\) at ([0-7]+)/.exec(a.value);
        check(m, path + ' shows no bounds and address: ' + (a ? a.value : 'missing'));
        if (!m) continue;
        const lo = Number(m[1]);
        const hi = Number(m[2]);
        const word = parseInt(m[3], 8);
        // a local array or a descriptor shows the address for index 0, a data-element its first word
        const zero = /\bptr\b|\bdesc\b/.test(a.type) ? 0 : (es === 1 ? lo - (lo % 2) : lo);
        const fromByte = (lo - zero) * es;
        const bytes = fromByte + ((hi - lo + 1) * es) + 1;
        const r = await c.request('readMemory', { memoryReference: 'dspace:0x' + (word + Math.floor(fromByte / 2)).toString(16), count: bytes + (bytes % 2) });
        const data = r.body && r.body.data ? Buffer.from(r.body.data, 'base64') : Buffer.alloc(0);
        for (let k = lo; k <= hi; k++) {
            const b = (k - lo) * es + (fromByte % 2);
            const mem = es === 1 ? data[b] : ((data[b] << 8) | data[b + 1]) << 16 >> 16;
            const shown = v.get(path + '/[' + k + ']');
            check(shown !== undefined && dec(shown.value) === mem, path + '/[' + k + '] shows ' + (shown ? shown.value : 'nothing') + ', memory holds ' + mem);
        }
    }
    if (t.failed) {
        for (const [k, x] of v) console.log(k + ' = ' + x.value + '   [' + x.type + ']');
    }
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
