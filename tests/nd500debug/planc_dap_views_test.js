// planc_dap_views_test.js - records, arrays of records, BYTES and the call chain in the debugger, on the ND-500:
// planc-run --on 500 --debug PORT runs a probe of tests/oracle/be under nd500x (its SINTRAN monitor), this client attaches
// with the source map, stops on a line and opens every array and record of the Locals and Globals scopes, down to four
// levels (a record in an array, an array in that record).
//
//   node planc_dap_views_test.js CASE PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// CASE is BE35, BE14, DBR1, BE15, BE28, DBN1, DA3E or DA3D: which probe, which lines and which values (the table `cases` below). planc -g writes the type
// and layout of each data-element and local from the front end's layout (docs/debug-types.md), ndlink -m puts it in the
// GLOBAL and LOCAL lines of the map, nd500x reads memory by it. The values expected are read off the source text and
// what the real compiler's program printed (OUT_FILE); the address of each array element is checked against the
// address of its array plus the element size and read back from memory (readMemory) element by element, a pointer
// variable against the address of what it points to, a record parameter against the address of the record passed, and a
// REAL against the exact decimal of the bits readMemory gives (worked out here with whole numbers by the layout of
// ND-05.009.4 7.2.5) and against what the program printed. The program then runs to its end and prints what OUT_FILE
// holds.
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
            // `getv` (line 19) called from line 67 with r1 after setv(r1, 4): R is a record parameter, passed as the
            // address of R1 (docs/be-nd500/code-patterns.md 3.4); R.V(2:5) = 11 22 400 33, R.H(2) = 4, R.NM(4) = 68, K = 4
            {
                line: 19,
                frames: [['GETV', 19], ['MAIN', 67]],
                want: Object.assign({ 'Locals/K': 4, 'Locals/R/H/[2]': 4, 'Locals/R/NM/[4]': 68, 'Locals/R/NM/[1]': 66 },
                    each('Locals/R/V', 2, [11, 22, 400, 33])),
                count: { 'Locals/R': 6, 'Locals/R/V': 4 },
                arrays: [['Locals/R/V', 4], ['Locals/R/NM', 1]],
                pointers: [],
                same: [['Locals/R', 'Globals/R1']],
            },
            // the same line called from line 85 with ra(3), which holds a copy of r1 (line 83)
            {
                line: 19,
                frames: [['GETV', 19], ['MAIN', 85]],
                want: Object.assign({ 'Locals/K': 4, 'Locals/R/H/[2]': 4 }, each('Locals/R/V', 2, [11, 22, 400, 33])),
                count: { 'Locals/R': 6 },
                arrays: [['Locals/R/V', 4]],
                pointers: [],
                same: [['Locals/R', 'Globals/RA/[3]']],
            },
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
            // (line 33, printed 27), K = 1 (line 38); LA, an array of records in the frame: LA(0) = LR (line 40),
            // LA(1).A = 8, LA(1).V(3) = 9 (lines 36, 37; printed 24 = 7 + 8 + 9)
            {
                line: 41,
                frames: [['LOCALS', 41], ['MAIN', 87]],
                want: Object.assign({ 'Locals/LR/A': 27, 'Locals/K': 1, 'Locals/LA/[0]/A': 27, 'Locals/LA/[1]/A': 8,
                    'Locals/LA/[1]/V/[3]': 9 }, each('Locals/LR/V', 2, [12, 13, 14, 15]), each('Locals/LA/[0]/V', 2, [12, 13, 14, 15])),
                count: { 'Locals/LR': 6, 'Locals/LR/V': 4, 'Locals/LA': 2, 'Locals/LA/[1]': 6 },
                arrays: [['Locals/LR/V', 4], ['Locals/LA', 36], ['Locals/LA/[0]/V', 4]],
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
            // `OUTPUT(1,'A4',t)` (line 37) in LOC, called from line 61: NM, BYTES in the frame, = S = 'UVWXYZ' (line
            // 34), SH = 'xy' (line 32, printed), T = 'UVWX' (line 36, printed)
            {
                line: 37,
                frames: [['LOC', 37], ['MAIN', 61]],
                want: Object.assign({}, each('Locals/NM', 0, chars('UVWXYZ')), each('Locals/SH', 1, chars('xy')),
                    each('Globals/T', 1, chars('UVWX'))),
                count: { 'Locals/NM': 6, 'Locals/SH': 2 },
                arrays: [['Locals/NM', 1], ['Locals/SH', 1]],
                pointers: [],
            },
        ],
    },
    DBR1: {
        stops: [
            // `t + s(1) + r.a RETURN` (line 24) in PAR, called from line 53 with ia(2:3), tx and g1: V is the part
            // ia(2:3) = 20 30 through its descriptor, S = tx = 'abcdef', R = g1 = (1000, -7, 'pqr') passed as its
            // address, T = 50 (printed 1148 = 50 + 'b' + 1000)
            {
                line: 24,
                frames: [['PAR', 24], ['MAIN', 53]],
                want: Object.assign({ 'Locals/T': 50, 'Locals/R/A': 1000, 'Locals/R/C': -7 },
                    each('Locals/V', 2, [20, 30]), each('Locals/S', 0, chars('abcdef')), each('Locals/R/NM', 1, chars('pqr'))),
                count: { 'Locals/V': 2, 'Locals/S': 6, 'Locals/R': 3, 'Locals/R/NM': 3 },
                arrays: [['Locals/V', 4], ['Locals/S', 1], ['Locals/R/NM', 1], ['Globals/IA', 4]],
                pointers: [],
                same: [['Locals/R', 'Globals/G1'], ['Locals/V/[2]', 'Globals/IA/[2]'], ['Locals/S', 'Globals/TX']],
            },
            // `p(la(2) + la(4))` (line 41) in LOC, called from line 54: LA(2:4) = 22 33 44 in the frame, LB = 'xyz',
            // LR = -0.375 * 4.0 (printed -1.5000), LD = 2.5 / 3.0 as a REAL8 (printed 0.833333); GR = 0.1 (printed
            // 0.1000), GD = 2.5 (printed 2.5000)
            {
                line: 41,
                frames: [['LOC', 41], ['MAIN', 54]],
                want: Object.assign({ 'Locals/LR': -1.5, 'Globals/GD': 2.5 }, each('Locals/LA', 2, [22, 33, 44]),
                    each('Locals/LB', 1, chars('xyz'))),
                count: { 'Locals/LA': 3, 'Locals/LB': 3 },
                arrays: [['Locals/LA', 4], ['Locals/LB', 1]],
                pointers: [],
                reals: [['Locals/LR', 4, -1.5, 0.00005], ['Locals/LD', 8, 0.833333, 0.0000005],
                    ['Globals/GR', 4, 0.1, 0.00005], ['Globals/GD', 8, 2.5, 0.00005]],
            },
        ],
        // a logpoint on line 42 (`p(lb(2))`, still in LOC, nothing of these changed since line 41): each {NAME} must be
        // the text the Variables view showed for it on line 41, which is checked there against the bits in memory
        logpoint: { line: 42, message: 'LR={LR} LD={LD} GR={GR} GD={GD}',
            from: [['LR', 'Locals/LR'], ['LD', 'Locals/LD'], ['GR', 'Globals/GR'], ['GD', 'Globals/GD']] },
    },
    // BE15: routines inside the routine NEST (PLANC-500 G makes no frame for them: ENTD, the return address kept in a
    // slot of NEST's frame, docs/be-nd500/code-patterns.md 2.4). ADD on `acc + k * m =: acc` (line 25) three times:
    // called by NEST on line 33 (add(10)), then by TWICE on lines 28 and 29 (add(1), add(2)), TWICE called by NEST on
    // line 36; NEST called by MAIN on line 76 (p(nest(3))). ACC before each: 0, 30, 33; the program
    // prints 546 = grid(2,1) * 100 + grid(1,2) + twice = 500 + 7 + (30 + 3 + 6)
    BE15: {
        stops: [
            // the Locals of ADD: its parameter K, then M, ACC and GRID of NEST (declared before ADD), all in NEST's
            // frame; the same places as NEST's own Locals one frame down (`same`)
            { line: 25, frames: [['ADD', 25], ['NEST', 33], ['MAIN', 76]], want: { 'Locals/K': 10, 'Locals/M': 3, 'Locals/ACC': 0 },
                count: {}, arrays: [], pointers: [],
                // out of ADD (no frame of its own) back to NEST: the next line of NEST
                steps: [['stepOut', [['NEST', 34], ['MAIN', 76]]]] },
            { line: 25, frames: [['ADD', 25], ['TWICE', 28], ['NEST', 36], ['MAIN', 76]],
                want: { 'Locals/K': 1, 'Locals/M': 3, 'Locals/ACC': 30 }, count: {}, arrays: [], pointers: [],
                steps: [['stepOut', [['TWICE', 29], ['NEST', 36], ['MAIN', 76]]]] },
            { line: 25, frames: [['ADD', 25], ['TWICE', 29], ['NEST', 36], ['MAIN', 76]],
                want: { 'Locals/K': 2, 'Locals/M': 3, 'Locals/ACC': 33 }, count: {}, arrays: [], pointers: [],
                // next stays in ADD (its ENDROUTINE line), the next one goes on in TWICE
                steps: [['next', [['ADD', 26], ['TWICE', 29], ['NEST', 36], ['MAIN', 76]]],
                    ['next', [['TWICE', 30], ['NEST', 36], ['MAIN', 76]]]] },
        ],
    },
    // DBN1: INNER inside MID inside OUTER (no frame of its own for either, ENTD: docs/be-nd500/code-patterns.md 2.4);
    // the real PLANC-500 G and PLANC-100 both print 6 73. INNER sees its J, MID's K and MK, and OUTER's M, ACC and
    // GRID, all in OUTER's frame. mid(10) (line 22): MK = 20; inner(10) (line 17): ACC = 0 + 10*3 + 20 = 50, then
    // grid(1,2) = grid(2,1) + 10 = 15; inner(1) (line 18): ACC = 50 + 3 + 20 = 73, grid(1,2) = 6. GRID(1:2,0:2) is a
    // two-dimension array in a frame: rows of 3 * 4 bytes one behind the other
    DBN1: {
        stops: [
            { line: 14, frames: [['INNER', 14], ['MID', 17], ['OUTER', 22], ['MAIN', 28]],
                want: { 'Locals/J': 10, 'Locals/K': 10, 'Locals/MK': 20, 'Locals/M': 3, 'Locals/ACC': 50, 'Locals/GRID/[2]/[1]': 5 },
                count: { 'Locals/GRID': 2, 'Locals/GRID/[2]': 3 }, arrays: [['Locals/GRID/[2]', 4]], pointers: [] },
            { line: 14, frames: [['INNER', 14], ['MID', 18], ['OUTER', 22], ['MAIN', 28]],
                want: { 'Locals/J': 1, 'Locals/K': 10, 'Locals/MK': 20, 'Locals/ACC': 73, 'Locals/GRID/[1]/[2]': 15 },
                count: {}, arrays: [], pointers: [] },
            // OUTER after mid(10): its own Locals, GRID opened row by row; each row 12 bytes behind the one before
            { line: 23, frames: [['OUTER', 23], ['MAIN', 28]],
                want: { 'Locals/M': 3, 'Locals/ACC': 73, 'Locals/GRID/[1]/[2]': 6, 'Locals/GRID/[2]/[1]': 5 },
                count: { 'Locals/GRID': 2, 'Locals/GRID/[1]': 3, 'Locals/GRID/[2]': 3 },
                arrays: [['Locals/GRID', 12], ['Locals/GRID/[1]', 4], ['Locals/GRID/[2]', 4]], pointers: [] },
        ],
    },
    // DA3E: CUBE(0:1,0:2,1:3), an INTEGER array of three dimensions with a start value, one list per dimension (a
    // flat list of 18 is refused by PLANC-500 G and PLANC-100 F: INCONSISTENT DIMENSIONS). The last index counts
    // fastest (probe DA3D, both real compilers): CUBE(i) is 3 * 3 * 4 = 36 bytes, CUBE(i,j) 12, an element 4
    DA3E: {
        stops: [
            { line: 11, frames: [['MAIN', 11]],
                want: Object.assign({ 'Globals/G': 18 }, each('Globals/CUBE/[0]/[0]', 1, [1, 2, 3]),
                    each('Globals/CUBE/[0]/[2]', 1, [21, 22, 23]), each('Globals/CUBE/[1]/[1]', 1, [111, 112, 113]),
                    each('Globals/CUBE/[1]/[2]', 1, [121, 122, 777])),
                count: { 'Globals/CUBE': 2, 'Globals/CUBE/[0]': 3, 'Globals/CUBE/[1]/[2]': 3 },
                arrays: [['Globals/CUBE', 36], ['Globals/CUBE/[0]', 12], ['Globals/CUBE/[1]', 12],
                    ['Globals/CUBE/[0]/[1]', 4], ['Globals/CUBE/[1]/[2]', 4]], pointers: [] },
        ],
    },
    // DA3D: the same CUBE(0:1,0:2,1:3), filled by the program itself with cube(i,j,k) in three loops and 777 =: cube(1,2,3)
    // (an index of three dimensions, dims_index in src/planc/fe/lower.c); stopped on `777 =: cube(1,2,3)` (line 18, run once:
    // a stop inside the FOR of line 19 would come again 18 times), so cube(1,2,3) is still 123. Every other value against
    // the real PLANC-500 G print (DA3D.out), which reads them back through FLAT in memory order
    DA3D: {
        stops: [
            { line: 18, frames: [['MAIN', 18]],
                want: Object.assign({}, each('Globals/CUBE/[0]/[0]', 1, [1, 2, 3]),
                    each('Globals/CUBE/[0]/[1]', 1, [11, 12, 13]), each('Globals/CUBE/[0]/[2]', 1, [21, 22, 23]),
                    each('Globals/CUBE/[1]/[0]', 1, [101, 102, 103]), each('Globals/CUBE/[1]/[1]', 1, [111, 112, 113]),
                    each('Globals/CUBE/[1]/[2]', 1, [121, 122, 123])),
                count: { 'Globals/CUBE': 2, 'Globals/CUBE/[0]': 3, 'Globals/CUBE/[1]/[2]': 3 },
                arrays: [['Globals/CUBE', 36], ['Globals/CUBE/[0]', 12], ['Globals/CUBE/[1]', 12],
                    ['Globals/CUBE/[0]/[1]', 4], ['Globals/CUBE/[1]/[2]', 4]], pointers: [] },
        ],
    },
    // BE28: OS has a stack of its own (INISTACK stk2: ENTM, its B is the bottom of stk2, docs/be-nd500/code-patterns.md
    // 2.1, probe GEN34). On `dbl(p) =: loc` (line 24) for os(3) (MAIN line 49) and os(5) (line 50): next goes over the
    // call of DBL, stepIn goes into it, stepOut comes back to the next line of the caller
    BE28: {
        stops: [
            { line: 24, frames: [['OS', 24], ['MAIN', 49]], want: { 'Locals/P': 3 }, count: {}, arrays: [], pointers: [],
                steps: [['next', [['OS', 25], ['MAIN', 49]]], ['stepOut', [['MAIN', 50]]]] },
            { line: 24, frames: [['OS', 24], ['MAIN', 50]], want: { 'Locals/P': 5 }, count: {}, arrays: [], pointers: [],
                steps: [['stepIn', [['DBL', 6], ['OS', 24], ['MAIN', 50]]], ['stepOut', [['OS', 25], ['MAIN', 50]]]] },
        ],
    },
};

// The exact decimal of an ND-500 REAL (4 bytes) or REAL8 (8 bytes) as they lie in memory, high byte first: sign, a
// 9-bit exponent with bias 256, 22 or 54 mantissa bits behind an implicit 1, value = +/- 0.1mmm... * 2**(e - 256), and
// exponent 0 exactly zero (ND-05.009.4 7.2.5, 7.2.6). Worked out with whole numbers (BigInt), never a host float; the
// text in the form nd500x writes it (src/cpu/float_exact.h, nd500_fx_text): at most 40 significant digits, more cut and
// marked "...", a value far from 1 as d.ddd...e+N.
function nd500Real(bytes, dbl) {
    let bits = 0n;
    for (const b of bytes) bits = (bits << 8n) | BigInt(b);
    const mb = dbl ? 54n : 22n;
    const neg = ((bits >> (mb + 9n)) & 1n) === 1n;
    const e = Number((bits >> mb) & 0x1FFn);
    if (e === 0) return '0';
    const sig = (1n << mb) | (bits & ((1n << mb) - 1n));
    const scale = e - 256 - Number(mb + 1n);
    let point = 0;
    let n;
    if (scale >= 0) n = sig << BigInt(scale);
    else { point = -scale; n = sig * 5n ** BigInt(point); }
    let d = n.toString();
    while (point > 0 && d.length > 1 && d.endsWith('0')) { d = d.slice(0, -1); point--; }
    let sd = d.length;
    while (sd > 1 && d[sd - 1] === '0') sd--;
    const e10 = d.length - point - 1;
    const sign = neg ? '-' : '';
    if (e10 >= -20 && e10 < 40) {
        // written out, digits past the first 40 cut (they all lie behind the point)
        const cut = sd > 40 ? '...' : '';
        if (cut) { point -= d.length - 40; d = d.slice(0, 40); }
        if (point === 0) return sign + d + cut;
        if (d.length > point) return sign + d.slice(0, d.length - point) + '.' + d.slice(d.length - point) + cut;
        return sign + '0.' + '0'.repeat(point - d.length) + d + cut;
    }
    const shown = Math.min(sd, 40);
    return sign + d[0] + (shown > 1 ? '.' + d.slice(1, shown) : '') + (sd > shown ? '...' : '') + 'e' + (e10 >= 0 ? '+' : '') + e10;
}

const port = Number(process.env.ND500_DEBUG_TEST_PORT || 4594);

// n bytes of memory at the address a variable shows (its memoryReference)
async function readBytes(c, mem, n) {
    const r = await c.request('readMemory', { memoryReference: '0x' + (Number(mem) >>> 0).toString(16), count: n });
    return r.success && r.body && r.body.data ? Buffer.from(r.body.data, 'base64') : Buffer.alloc(0);
}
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
    // decimal: the checks below compare signed values (the radix checks are in planc_dap_test.js)
    const attach = await c.request('attach', { mapFile: run.map, sourceFile: src, radix: 'decimal' });
    check(attach.success, 'attach failed: ' + JSON.stringify(attach));
    const bps = [...new Set(cs.stops.map((s) => s.line))].map((line) => ({ line }));
    if (cs.logpoint) bps.push({ line: cs.logpoint.line, logMessage: cs.logpoint.message });
    const seen = new Map();   // the Variables view's text of every variable, by path, at the stop where it was shown
    const bp = await c.request('setBreakpoints', { source: { path: src }, breakpoints: bps });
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
        for (const [k, v] of vars) seen.set(k, v.value);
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
            // a simple element read back from memory: a byte 0..255, 2 and 4 bytes signed, high byte first
            if (a !== undefined && kids.length > 0 && (esize === 1 || esize === 2 || esize === 4)) {
                const data = await readBytes(c, a.mem, kids.length * esize);
                let differ = 0;
                kids.forEach((k, i) => {
                    let m = 0;
                    for (let j = 0; j < esize; j++) m = m * 256 + data[i * esize + j];
                    if (esize === 2 && m >= 0x8000) m -= 0x10000;
                    if (esize === 4 && m >= 0x80000000) m -= 0x100000000;
                    if (data.length !== kids.length * esize || dec(vars.get(k).value) !== m) differ++;
                });
                check(differ === 0, p + ': ' + differ + ' of ' + kids.length + ' elements differ from what readMemory gives');
            }
        }
        for (const [p, target] of stop.same || []) {
            const v = vars.get(p);
            const to = vars.get(target);
            check(v !== undefined && to !== undefined && Number(v.mem) === Number(to.mem),
                p + ' is at ' + (v && v.mem) + ', expected the address of ' + target + ' ' + (to && to.mem));
        }
        for (const [p, bytes, printed, tol] of stop.reals || []) {
            const v = vars.get(p);
            const data = v !== undefined ? await readBytes(c, v.mem, bytes) : Buffer.alloc(0);
            const exact = data.length === bytes ? nd500Real(data, bytes === 8) : '(not read)';
            console.log(p + ' = ' + (v && v.value) + ', bits 0x' + data.toString('hex') + ' = ' + exact);
            check(v !== undefined && v.value === exact, p + ' = ' + (v && v.value) + ', the bits in memory are ' + exact);
            check(v !== undefined && Math.abs(Number(String(v.value).replace('...', '')) - printed) <= tol,
                p + ' = ' + (v && v.value) + ', the program printed ' + printed);
        }
        for (const [p, target] of stop.pointers) {
            const v = vars.get(p);
            const to = vars.get(target);
            check(v !== undefined && to !== undefined && (dec(v.value) >>> 0) === Number(to.mem),
                p + ' = ' + (v && v.value) + ', expected the address of ' + target + ' ' + (to && to.mem));
        }
        console.log('line ' + stop.line + ': ' + shown + ' values checked, ' + vars.size + ' variables shown');
        // steps from this stop: each must stop with the call chain given (routine, line of each frame)
        for (const [kind, want] of stop.steps || []) {
            await c.request(kind, { threadId: tid });
            await c.until((m) => m.type === 'event' && m.event === 'stopped', kind + ' from line ' + stop.line, 300000);
            const sst = await c.request('stackTrace', { threadId: tid });
            const got = sst.body.stackFrames.map((f) => [f.name.split(/\s+/)[0], f.line]);
            console.log(kind + ': ' + JSON.stringify(got));
            check(JSON.stringify(got) === JSON.stringify(want), kind + ' from line ' + stop.line + ' stopped in ' +
                JSON.stringify(got) + ', expected ' + JSON.stringify(want));
        }
        await c.request('continue', { threadId: tid });
    }
    if (cs.logpoint) {
        const lp = cs.logpoint;
        const head = lp.message.split('=')[0] + '=';
        const log = await c.until((m) => m.type === 'event' && m.event === 'output' && m.body.output.startsWith(head),
            'the logpoint text', 300000);
        const want = lp.from.reduce((txt, [n, path]) => txt.replace('{' + n + '}', String(seen.get(path))), lp.message);
        console.log('logpoint: ' + log.body.output.trim() + ' (the Variables view: ' + want + ')');
        check(log.body.output.trim() === want, 'the logpoint said ' + JSON.stringify(log.body.output) + ', expected ' + want);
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
