// planc_dap_views_test.js - records, arrays of records, BYTES and the call chain in the debugger, on the ND-500:
// planc-run --on 500 --debug PORT runs a probe of tests/oracle/be under nd500x (its SINTRAN monitor), this client attaches
// with the source map, stops on a line and opens every array and record of the Locals and Globals scopes, down to four
// levels (a record in an array, an array in that record).
//
//   node planc_dap_views_test.js CASE PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// CASE is BE35 or BE14: which probe, which lines and which values (the table `cases` below). planc -g writes the type
// and layout of each data-element and local from the front end's layout (docs/debug-types.md), ndlink -m puts it in the
// GLOBAL and LOCAL lines of the map, nd500x reads memory by it. The values expected are read off the source text and
// what the real compiler's program printed (OUT_FILE); the address of each array element is checked against the
// address of its array plus the element size, and a pointer variable against the address of what it points to. The
// program then runs to its end and prints what OUT_FILE holds.
//
// Needs what planc_dap_test.js needs; without it: NOT RUN, exit 77. The port is ND500_DEBUG_TEST_PORT, default 4594.
'use strict';
const fs = require('fs');
const { checker, lineOf, dec } = require('../nd100debug/dap_lib');
const { missingTools, portFree, startRun } = require('./dap500_lib');

const [which, plancRun, source, outFile, work] = process.argv.slice(2);
if (!which || !plancRun || !source || !outFile || !work) {
    console.log('usage: node planc_dap_views_test.js CASE PLANC_RUN SOURCE OUT_FILE WORK_DIR');
    process.exit(2);
}

// Text of a BYTES value, one character per element
const chars = (s) => [...s].map((c) => c.charCodeAt(0));
const each = (prefix, lo, values) => Object.assign({}, ...values.map((v, i) => ({ [prefix + '/[' + (lo + i) + ']']: v })));

// For each case: the stops in order, each with its line, the frames expected there (routine and line, from the top), the
// numbers nd500x must show first per path (Scope/NAME/[index]/COMPONENT), the arrays whose element addresses are checked
// (path, bytes of an element), and the pointers checked against an address (pointer path, path of what it points to).
const cases = {
    BE35: {
        stops: [
            // `locals` (line 87), after the main program has filled R1, RA and R2: R1.V(2:5) = 11 22 400 33 (lines 47,
            // 49, 63 setv(r1,4), 59 rp.v(5)), R1.H(2) = 4 (setv), R1.NM(1) = 66, NM(4) = 68 (setv: 64 + 4); RA(i).A = 7i,
            // .B = i (byte), .C = -i, .V(3) = i + 40, then r1 =: ra(3); R2 = RA(1); X = 55 (line 60), I = 2 (line 75); RP is
            // ADDR(ra(2)) (line 78). Printed: 33 -5 66 55 33 400 4 68 400 14 -1 43 14 42 7 400 400 1.
            {
                line: 87,
                frames: [['MAIN', 87]],
                want: Object.assign(
                    { 'Globals/X': 55, 'Globals/I': 2, 'Globals/R1/H/[2]': 4, 'Globals/R1/NM/[1]': 66, 'Globals/R1/NM/[4]': 68,
                      'Globals/R2/A': 7, 'Globals/R2/B': 1, 'Globals/R2/C': -1, 'Globals/R2/V/[3]': 41 },
                    each('Globals/R1/V', 2, [11, 22, 400, 33]),
                    ...[1, 2].map((i) => ({ ['Globals/RA/[' + i + ']/A']: 7 * i, ['Globals/RA/[' + i + ']/B']: i,
                        ['Globals/RA/[' + i + ']/C']: -i, ['Globals/RA/[' + i + ']/V/[3]']: 40 + i })),
                    each('Globals/RA/[3]/V', 2, [11, 22, 400, 33]),
                    { 'Globals/RA/[3]/NM/[1]': 66, 'Globals/RA/[3]/H/[2]': 4 }),
                count: { 'Globals/RA': 3, 'Globals/R1': 6, 'Globals/R1/V': 4, 'Globals/R1/H': 3, 'Globals/R1/NM': 6 },
                arrays: [['Globals/RA', 36], ['Globals/R1/V', 4], ['Globals/R1/H', 2], ['Globals/R1/NM', 1], ['Globals/RA/[2]/V', 4]],
                pointers: [['Globals/RP', 'Globals/RA/[2]']],
            },
            // `p(la(0).v(4))` (line 41) in LOCALS, called from line 87: LR.V(2:5) = 12 13 14 15 (line 31), LR.A = 27
            // (line 33, printed 27), K = 1 (line 38)
            {
                line: 41,
                frames: [['LOCALS', 41], ['MAIN', 87]],
                want: Object.assign({ 'Locals/LR/A': 27, 'Locals/K': 1 }, each('Locals/LR/V', 2, [12, 13, 14, 15])),
                count: { 'Locals/LR': 6, 'Locals/LR/V': 4 },
                arrays: [['Locals/LR/V', 4]],
                pointers: [],
            },
        ],
    },
    BE14: {
        stops: [
            // `loc` (line 61): PR = (5, 100000, -300, TRUE); QR, a RECORD PACKED, = (-7 as a byte = 249, 220000, 4400),
            // its INTEGER at byte 1; S = 'UVWXYZghij' (line 57, printed), T = 'abcd' (line 55, printed), U = 'UVWXYZ',
            // HA = (100, -200, 300), FLAG TRUE, PAD 1
            {
                line: 61,
                frames: [['MAIN', 61]],
                want: Object.assign(
                    { 'Globals/PR/K1': 5, 'Globals/PR/K2': 100000, 'Globals/PR/K4': -300, 'Globals/PR/K5': 1,
                      'Globals/QR/Q1': 249, 'Globals/QR/Q2': 220000, 'Globals/QR/Q4': 4400, 'Globals/FLAG': 1, 'Globals/PAD': 1 },
                    each('Globals/HA', 1, [100, -200, 300]), each('Globals/S', 0, chars('UVWXYZghij')),
                    each('Globals/T', 1, chars('abcd')), each('Globals/U', 0, chars('UVWXYZ'))),
                count: { 'Globals/PR': 4, 'Globals/QR': 3, 'Globals/S': 10, 'Globals/T': 4 },
                arrays: [['Globals/S', 1], ['Globals/T', 1], ['Globals/HA', 2]],
                pointers: [],
            },
        ],
    },
};

const port = Number(process.env.ND500_DEBUG_TEST_PORT || 4594);
const cs = cases[which];
if (!cs) {
    console.log('planc_dap_views_test: no case ' + which);
    process.exit(2);
}
const missing = missingTools();
if (missing.length > 0) {
    console.log('NOT RUN: planc_dap_views_test (ND-500) needs ' + missing.join(', '));
    process.exit(77);
}
const t = checker();
const check = t.check;
let run = null;

// Every variable of the frame, opened down to `depth` levels: path -> { value, ref, mem, kids }
async function walk(c, frameId, depth) {
    const out = new Map();
    const scopes = await c.request('scopes', { frameId });
    async function down(prefix, ref, level) {
        const vars = await c.request('variables', { variablesReference: ref });
        const list = (vars.body && vars.body.variables) || [];
        for (const v of list) {
            const p = prefix + '/' + v.name;
            out.set(p, { value: v.value, mem: v.memoryReference, kids: 0 });
            if (v.variablesReference > 0 && level < depth) out.get(p).kids = await down(p, v.variablesReference, level + 1);
        }
        return list.length;
    }
    for (const s of (scopes.body && scopes.body.scopes) || []) {
        if (s.name === 'Locals' || s.name === 'Globals') await down(s.name, s.variablesReference, 1);
    }
    return out;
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
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: cs.stops.map((s) => ({ line: s.line })) });
    check(bp.success && bp.body.breakpoints.every((b) => b.verified), 'the breakpoints are not verified: ' + JSON.stringify(bp.body));
    await c.request('configurationDone');
    let tid = 1;
    for (const stop of cs.stops) {
        const hit = await c.until((m) => m.type === 'event' && m.event === 'stopped', 'stop on line ' + stop.line, 300000);
        tid = hit.body.threadId || 1;
        const at = await lineOf(c, tid);
        check(at.line === stop.line, 'stopped on line ' + at.line + ', expected ' + stop.line);
        const st = await c.request('stackTrace', { threadId: tid });
        const fr = st.body.stackFrames.map((f) => [f.name.split(/\s+/)[0], f.line]);
        console.log('line ' + stop.line + ': frames ' + JSON.stringify(fr));
        check(JSON.stringify(fr) === JSON.stringify(stop.frames), 'the frames on line ' + stop.line + ' are ' + JSON.stringify(fr) +
            ', expected ' + JSON.stringify(stop.frames));
        const vars = await walk(c, st.body.stackFrames[0].id, 4);
        let shown = 0;
        for (const [p, want] of Object.entries(stop.want)) {
            const v = vars.get(p);
            check(v !== undefined && dec(v.value) === want, p + ' = ' + (v && v.value) + ', expected ' + want);
            shown++;
        }
        for (const [p, n] of Object.entries(stop.count)) {
            const v = vars.get(p);
            check(v !== undefined && v.kids === n, p + ' opens to ' + (v && v.kids) + ' children, expected ' + n);
        }
        for (const [p, esize] of stop.arrays) {
            const a = vars.get(p);
            const kids = [...vars.keys()].filter((k) => k.startsWith(p + '/[') && k.indexOf('/', p.length + 1) < 0);
            let bad = 0;
            kids.forEach((k, i) => {
                if (Number(vars.get(k).mem) !== Number(a && a.mem) + i * esize) bad++;
            });
            check(a !== undefined && kids.length > 0 && bad === 0, p + ': ' + bad + ' of ' + kids.length +
                ' elements not at the address of the array + index * ' + esize);
        }
        for (const [p, target] of stop.pointers) {
            const v = vars.get(p);
            const to = vars.get(target);
            check(v !== undefined && to !== undefined && (dec(v.value) >>> 0) === Number(to.mem),
                p + ' = ' + (v && v.value) + ', expected the address of ' + target + ' ' + (to && to.mem));
        }
        console.log('line ' + stop.line + ': ' + shown + ' values checked, ' + vars.size + ' variables shown');
        await c.request('continue', { threadId: tid });
    }
    const code = await Promise.race([run.ended, new Promise((r) => setTimeout(() => r('timeout'), 300000))]);
    check(code === 0, 'planc-run ended with ' + code);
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
