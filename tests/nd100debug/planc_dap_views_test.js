// planc_dap_views_test.js - arrays, records, descriptors and pointers in the debugger's Locals and Globals, on the
// ND-100: planc-run --on 100 --debug PORT runs a probe of tests/oracle100 under SINTRAN III on nd100x, this client
// attaches with the source map, stops on a line and opens every array, record and pointer in the Locals and Globals
// scopes, five levels deep.
//
//   node planc_dap_views_test.js CASE PLANC_RUN SOURCE OUT_FILE WORK_DIR
//
// CASE is a key of the table `cases` below (DA3, BE14, DR3, DM1, DA3D, LV3, DA10, PKN7, DRD10, DBV1, DBV2, DBK1, RH01): which probe,
// which line and which values. planc -g writes the type
// and layout of each data-element and local from the front end's layout (docs/debug-types.md), aout2brf -S puts it in
// the GLOBAL and LOCAL lines, nd100x reads memory by it. The values expected are read off the source text and what the
// real compiler's program printed (OUT_FILE); every array (one and two dimensions, rows of bits, BYTES in a record) is
// also read back from memory (readMemory at the address the debugger shows) and must agree element by element, and
// every pointer must hold the address the debugger shows for what it points at. The program then runs to its end and
// prints what OUT_FILE holds.
//
// Needs what planc_dap_test.js needs; without it: NOT RUN, exit 77. The port is ND100_DEBUG_TEST_PORT, default 4793.
'use strict';
const fs = require('fs');
const { missingTools, checker, startRun, lineOf, dec, num } = require('./dap_lib');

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
    // DM1 at its last OUTPUT (line 40): M(0:2,0:3) with m(1,2) 7 and m(2,1) 8 (printed 7, 8), M1(1:3,1:4) with
    // m1(3,4) 8 (x, printed 8 before), PA(1) points at X, which is 3 (MAXINDEX(m,2), printed last)
    DM1: {
        line: 40,
        want: { 'Globals/M/[1]/[2]': 7, 'Globals/M/[2]/[1]': 8, 'Globals/M1/[3]/[4]': 8, 'Globals/X': 3,
                'Globals/PA/[1]/IND': 3 },
        count: { 'Globals/M': 3, 'Globals/M/[0]': 4, 'Globals/M1': 3, 'Globals/M1/[3]': 4, 'Globals/PA': 3,
                 'Globals/PA/[1]': 1 },
        arrays: [],
        grids: [['Globals/M', 2], ['Globals/M1', 2]],
        same: [['Globals/PA/[1]', 'Globals/X', 'address']],
    },
    // DA3D: CUBE(0:1,0:2,1:3), filled by the program with cube(i,j,k) in three loops and 777 =: cube(1,2,3); stopped on
    // the first p(flat(g)) (line 20), G = 0. The values are those the real PLANC-100 F program prints through the
    // one-dimension equivalence FLAT in memory order (DA3D.out): the last index counts fastest
    DA3D: {
        line: 20,
        want: Object.assign({ 'Globals/G': 0 },
            ...[[1, 2, 3], [11, 12, 13], [21, 22, 23], [101, 102, 103], [111, 112, 113], [121, 122, 777]].map((row, r) =>
                Object.fromEntries(row.map((v, k) => ['Globals/CUBE/[' + Math.floor(r / 3) + ']/[' + (r % 3) + ']/[' + (k + 1) + ']', v])))),
        count: { 'Globals/CUBE': 2, 'Globals/CUBE/[0]': 3, 'Globals/CUBE/[1]/[2]': 3 },
        arrays: [['Globals/CUBE/[0]/[0]', 2], ['Globals/CUBE/[1]/[2]', 2]],
    },
    // LV3: two(3) (line 23) at its RETURN (line 19): M(1:2,1:3) with m(2,3) 5 and m(1,3) 3 (j), TB(0:1,0:2) with
    // tb(1,2) 'c' and tb(0,2) 'd', OB(1:4) 'a' and 'b' at 1 and 4, NG(-2) 9, NG(0) 3; the sum 414 is printed
    LV3: {
        line: 19,
        want: { 'Locals/J': 3, 'Locals/M/[2]/[3]': 5, 'Locals/M/[1]/[3]': 3, 'Locals/TB/[1]/[2]': 99, 'Locals/TB/[0]/[2]': 100,
                'Locals/OB/[1]': 97, 'Locals/OB/[4]': 98, 'Locals/NG/[-2]': 9, 'Locals/NG/[0]': 3 },
        count: { 'Locals/M': 2, 'Locals/M/[1]': 3, 'Locals/TB': 2, 'Locals/TB/[0]': 3, 'Locals/OB': 4, 'Locals/NG': 5 },
        arrays: [['Locals/OB', 1], ['Locals/NG', 2]],
        grids: [['Locals/M', 2], ['Locals/TB', 1]],
    },
    // DA10 at line 48, after the stores of lines 39 to 45: C2(1:3,1:4) (its lowest index, 1 * 4 + 1, is odd: one unused
    // byte in front) with 'e' at (1,1), 'f' at (3,4), 'g' at (2,3) (printed 306, their sum); C3(0:1,1:3) with 'h' at
    // (0,1) and 'i' at (1,3) (printed 209); B1 'acdb' (printed)
    DA10: {
        line: 48,
        want: Object.assign(
            { 'Globals/C2/[1]/[1]': 101, 'Globals/C2/[3]/[4]': 102, 'Globals/C2/[2]/[3]': 103, 'Globals/C3/[0]/[1]': 104,
              'Globals/C3/[1]/[3]': 105 },
            ...chars('acdb').map((v, i) => ({ ['Globals/B1/[' + (i + 1) + ']']: v }))),
        count: { 'Globals/C2': 3, 'Globals/C2/[1]': 4, 'Globals/C3': 2, 'Globals/C3/[1]': 3 },
        arrays: [['Globals/B1', 1]],
        grids: [['Globals/C2', 1], ['Globals/C3', 1]],
    },
    // PKN7 at line 26: PS, PJ and PK as their start values (printed by lines 11 to 22: TFTTFFFT, TTFFTFTFFT, TFTTT),
    // PG(17:40) with 17, 32 and 40 set (lines 23 to 25; printed 17 32 40 by the loop of line 26)
    PKN7: {
        line: 26,
        want: Object.assign({},
            ...[...'TFTTFFFT'].map((c, i) => ({ ['Globals/PS/[' + i + ']']: c === 'T' ? 1 : 0 })),
            ...[...'TTFFTFTFFT'].map((c, i) => ({ ['Globals/PJ/[' + (i + 3) + ']']: c === 'T' ? 1 : 0 })),
            ...[...'TFTTT'].map((c, i) => ({ ['Globals/PK/[' + (i + 14) + ']']: c === 'T' ? 1 : 0 })),
            ...Array.from({ length: 24 }, (_, i) => ({ ['Globals/PG/[' + (i + 17) + ']']: [17, 32, 40].includes(i + 17) ? 1 : 0 }))),
        count: { 'Globals/PS': 8, 'Globals/PJ': 10, 'Globals/PK': 5, 'Globals/PG': 24 },
        arrays: [],
        bits: ['Globals/PS', 'Globals/PJ', 'Globals/PK', 'Globals/PG'],
    },
    // DRD10 at line 20: O1.OB(1:4) is BYTES with an odd lowest index inside a record, OB(2) 66 (printed twice), OC 5
    // (printed)
    DRD10: {
        line: 20,
        want: { 'Globals/O1/OB/[2]': 66, 'Globals/O1/OC': 5 },
        count: { 'Globals/O1': 3, 'Globals/O1/OB': 4 },
        arrays: [],
        // the bytes of OB read from memory: the record's first word + 3 bytes (its offset), element 1 first
        recbytes: [['Globals/O1', 'OB', 3, 1, 4]],
    },
    // DBV1 at its first OUTPUT (line 35): the variant B9 (6, 12000, 48: the base record's WHEELS and WEIGHT, then SEATS;
    // printed 48, 6 and 12000 through BP and B9), BIKE (2, 15); NP points at N1 (11), N1.NEXT at N2 (22), N2.NEXT is
    // NIL; IP points at X (77); all printed
    DBV1: {
        line: 35,
        want: { 'Globals/B9/WHEELS': 6, 'Globals/B9/WEIGHT': 12000, 'Globals/B9/SEATS': 48, 'Globals/BIKE/WHEELS': 2,
                'Globals/BIKE/WEIGHT': 15, 'Globals/NP/IND/VAL': 11, 'Globals/NP/IND/NEXT/IND/VAL': 22, 'Globals/N1/VAL': 11,
                'Globals/N1/NEXT/IND/VAL': 22,
                'Globals/IP/IND': 77, 'Globals/X': 77, 'Globals/BP/IND/SEATS': 48, 'Globals/BP/IND/WHEELS': 6 },
        count: { 'Globals/B9': 3, 'Globals/NP/IND': 2, 'Globals/N2/NEXT': 0 },
        arrays: [],
        same: [['Globals/NP', 'Globals/N1', 'address'], ['Globals/N1/NEXT', 'Globals/N2', 'address'],
               ['Globals/IP', 'Globals/X', 'address'], ['Globals/BP', 'Globals/B9', 'address']],
        nil: ['Globals/N2/NEXT', 'Globals/N1/NEXT/IND/NEXT'],
    },
    // DBV2: loc(7) (line 34) at its RETURN (line 27): the local variant LB (7, 700, 47), LN (8, points at N1), LP points
    // at LN, IP at X (5); N1 is (33, NIL). The sum 8 + 33 + 5 + 47 = 93 is printed
    DBV2: {
        line: 27,
        want: { 'Locals/K': 7, 'Locals/LB/WHEELS': 7, 'Locals/LB/WEIGHT': 700, 'Locals/LB/SEATS': 47, 'Locals/LN/VAL': 8,
                'Locals/LN/NEXT/IND/VAL': 33, 'Locals/LP/IND/VAL': 8, 'Locals/LP/IND/NEXT/IND/VAL': 33, 'Locals/IP/IND': 5,
                'Globals/N1/VAL': 33, 'Globals/X': 5 },
        count: { 'Locals/LB': 3, 'Locals/LN': 2, 'Locals/LP/IND': 2 },
        arrays: [],
        same: [['Locals/LN/NEXT', 'Globals/N1', 'address'], ['Locals/LP', 'Locals/LN', 'address'],
               ['Locals/IP', 'Globals/X', 'address']],
        nil: ['Globals/N1/NEXT', 'Locals/LN/NEXT/IND/NEXT'],
    },
    // DBK1 at `t RETURN` (line 15) of cnt(fa), the first call (line 23): B is the BOOLEAN ARRAY PACKED parameter,
    // "desc bit", its descriptor the word address of FA, 0, 15 (the real PLANC-100 F passes the word whose top bit is
    // index 0: probes DBK1, DBP1); fa(2) and fa(9) are set (lines 19, 20), so T = 2 * 100 + 9 = 209, as printed.
    // FB(1:20) has fb(1) and fb(17) set (printed 117 for cnt(fb))
    DBK1: {
        line: 15,
        want: Object.assign({ 'Locals/T': 209 },
            ...Array.from({ length: 16 }, (_, i) => ({ ['Locals/B/[' + i + ']']: [2, 9].includes(i) ? 1 : 0 })),
            ...Array.from({ length: 20 }, (_, i) => ({ ['Globals/FB/[' + (i + 1) + ']']: [1, 17].includes(i + 1) ? 1 : 0 }))),
        count: { 'Locals/B': 16, 'Globals/FA': 16, 'Globals/FB': 20 },
        arrays: [],
        bits: ['Globals/FA', 'Globals/FB'],
        descbits: [['Locals/B', 'Globals/FA']],
    },
    // RH01: r1 at `OUTPUT(1,'F8.2',b)` (line 15): the REALs of the routine A = 3.0 * 6.0 = 18, B = 3.0 + 3.0 = 6 and G
    // = A (line 12) of the module; K = 6 (line 14). Printed 6.00, 6 and 18.00
    RH01: {
        line: 15,
        want: { 'Locals/A': 18, 'Locals/B': 6, 'Locals/K': 6, 'Globals/G': 18 },
        count: {},
        arrays: [],
        reals: [['Locals/A', 18, 0.005], ['Locals/B', 6, 0.005], ['Globals/G', 18, 0.005]],
        // a logpoint on line 16 (`OUTPUT(1,'I4',k)`, nothing of these changed since line 15): each {NAME} must be the
        // text the Variables view showed for it on line 15 (the REALs there checked against the words in memory)
        logpoint: { line: 16, message: 'A={A} B={B} K={K} G={G}',
            from: [['A', 'Locals/A'], ['B', 'Locals/B'], ['K', 'Locals/K'], ['G', 'Globals/G']] },
    },
};

// The exact decimal of a REAL of PLANC-100 as it lies in memory: three words, high byte first; word 0 the sign (bit
// 15) and the exponent (bias 16384), words 1 and 2 a mantissa m of 32 bits, value = +/- m / 2**32 * 2**(e - 16384), m
// = 0 zero (nd100x src/cpu/float.c, mkfp48). Worked out with whole numbers (BigInt), never a host float, in the form
// nd100x writes it (float48_text): at most 40 significant digits, more cut and marked "...", a value far from 1 as
// d.ddd...e+N.
function nd100Real(b) {
    const w0 = (b[0] << 8) | b[1];
    const m = (BigInt((b[2] << 8) | b[3]) << 16n) | BigInt((b[4] << 8) | b[5]);
    if (m === 0n) return '0';
    const scale = (w0 & 0x7FFF) - 16384 - 32;
    let point = 0;
    let n;
    if (scale >= 0) n = m << BigInt(scale);
    else { point = -scale; n = m * 5n ** BigInt(point); }
    let d = n.toString();
    while (point > 0 && d.length > 1 && d.endsWith('0')) { d = d.slice(0, -1); point--; }
    let sd = d.length;
    while (sd > 1 && d[sd - 1] === '0') sd--;
    const e10 = d.length - point - 1;
    const sign = (w0 & 0x8000) ? '-' : '';
    if (e10 >= -20 && e10 < 40) {
        const cut = sd > 40 ? '...' : '';
        if (cut) { point -= d.length - 40; d = d.slice(0, 40); }
        if (point === 0) return sign + d + cut;
        if (d.length > point) return sign + d.slice(0, d.length - point) + '.' + d.slice(d.length - point) + cut;
        return sign + '0.' + '0'.repeat(point - d.length) + d + cut;
    }
    const shown = Math.min(sd, 40);
    return sign + d[0] + (shown > 1 ? '.' + d.slice(1, shown) : '') + (sd > shown ? '...' : '') + 'e' + (e10 >= 0 ? '+' : '') + e10;
}
const cs = cases[which];
if (!cs) {
    console.log('no case ' + which + ' (' + Object.keys(cases).join(', ') + ')');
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

// Every variable of every scope and everything under it, five levels deep: path -> the variable
async function tree(c, threadId) {
    const st = await c.request('stackTrace', { threadId });
    const out = new Map();
    const frame = st.body.stackFrames[0];
    if (!frame) return out;
    const walk = async (ref, at, depth) => {
        const r = await c.request('variables', { variablesReference: ref });
        for (const v of (r.body && r.body.variables) || []) {
            out.set(at + '/' + v.name, v);
            if (v.variablesReference > 0 && depth < 5) await walk(v.variablesReference, at + '/' + v.name, depth + 1);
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
    // decimal: the checks below compare signed values (the radix checks are in planc_dap_test.js)
    const attach = await c.request('attach', { mapFile: run.map, sourceFile: src, programFromFirstStop: true, radix: 'decimal' });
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
    // each array read back from memory: the address in its value ("(LO:HI) at ADDR", a word address in the radix), the elements
    // from the lowest index on, byte k of the area at byte (k + pad); the words of the reply high byte first
    for (const [path, es] of cs.arrays) {
        const a = v.get(path);
        const m = a && /\((-?\d+):(-?\d+)\) at ([0-9A-F]+[BH]?)/.exec(a.value);
        check(m, path + ' shows no bounds and address: ' + (a ? a.value : 'missing'));
        if (!m) continue;
        const lo = Number(m[1]);
        const hi = Number(m[2]);
        const word = num(m[3]);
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
    // the words from word address `word` on, as bytes (high byte of a word first)
    const readBytes = async (word, count) => {
        const r = await c.request('readMemory', { memoryReference: 'dspace:0x' + word.toString(16), count: count + (count % 2) });
        return r.body && r.body.data ? Buffer.from(r.body.data, 'base64') : Buffer.alloc(0);
    };
    const boundsOf = (x) => x && /\((-?\d+):(-?\d+)\) at ([0-9A-F]+[BH]?)/.exec(x.value);
    // an array of two dimensions read back from memory: element (i,j) lies (i - lo1) * (length of a row) + (j - lo2)
    // elements behind the first, rows one behind the other (docs/debug-types.md). A data-element shows its first word,
    // its first element one byte in when its type ends in "+1"; a local array (ptr) shows the address for (0,0).
    for (const [path, es] of cs.grids || []) {
        const a = v.get(path);
        const m = boundsOf(a);
        const row = m && boundsOf(v.get(path + '/[' + m[1] + ']'));
        check(m && row, path + ' or its first row shows no bounds: ' + (a ? a.value : 'missing'));
        if (!m || !row) continue;
        const [lo1, hi1, lo2, hi2] = [Number(m[1]), Number(m[2]), Number(row[1]), Number(row[2])];
        const n2 = hi2 - lo2 + 1;
        const ptr = /\bptr\b/.test(a.type);
        const first = ptr ? ((lo1 * n2) + lo2) * es : (/\+1$/.test(a.type) ? 1 : 0);
        const data = await readBytes(num(m[3]), first + ((hi1 - lo1 + 1) * n2 * es) + 1);
        for (let i = lo1; i <= hi1; i++) {
            for (let j = lo2; j <= hi2; j++) {
                const b = first + ((((i - lo1) * n2) + (j - lo2)) * es);
                const mem = es === 1 ? data[b] : ((data[b] << 8) | data[b + 1]) << 16 >> 16;
                const shown = v.get(path + '/[' + i + ']/[' + j + ']');
                check(shown !== undefined && dec(shown.value) === mem, path + '/[' + i + ']/[' + j + '] shows ' + (shown ? shown.value : 'nothing') + ', memory holds ' + mem);
            }
        }
    }
    // a row of bits read back from memory: element i is bit F + (i - LO) from the top bit of the first byte, F the
    // number behind "+" in its type
    for (const path of cs.bits || []) {
        const a = v.get(path);
        const m = boundsOf(a);
        const f = a && /\+(\d+)$/.exec(a.type);
        check(m && f, path + ' shows no bounds or no first bit: ' + (a ? a.value + ' [' + a.type + ']' : 'missing'));
        if (!m || !f) continue;
        const lo = Number(m[1]);
        const hi = Number(m[2]);
        const data = await readBytes(num(m[3]), Math.ceil((Number(f[1]) + hi - lo + 1) / 8) + 1);
        for (let k = lo; k <= hi; k++) {
            const bit = Number(f[1]) + k - lo;
            const mem = (data[bit >> 3] >> (7 - (bit & 7))) & 1;
            const shown = v.get(path + '/[' + k + ']');
            check(shown !== undefined && dec(shown.value) === mem, path + '/[' + k + '] shows ' + (shown ? shown.value : 'nothing') + ', memory holds ' + mem);
        }
    }
    // a BOOLEAN ARRAY PACKED parameter ("desc bit") read back from memory: element k is bit k counted from the top bit
    // of the word its descriptor names (docs/debug-types.md); that word must be the one the data-element passed
    // (the second path) shows
    for (const [path, of] of cs.descbits || []) {
        const a = v.get(path);
        const m = boundsOf(a);
        const g = boundsOf(v.get(of));
        check(a && a.type === 'desc bit' && m, path + ' is no "desc bit" with bounds: ' + (a ? a.value + ' [' + a.type + ']' : 'missing'));
        check(m && g && m[3] === g[3], path + ' names ' + (m ? m[3] : 'nothing') + ', ' + of + ' lies at ' + (g ? g[3] : 'nothing'));
        if (!m) continue;
        const lo = Number(m[1]);
        const hi = Number(m[2]);
        const data = await readBytes(num(m[3]), Math.ceil((hi + 1) / 8) + 1);
        for (let k = lo; k <= hi; k++) {
            const mem = (data[k >> 3] >> (7 - (k & 7))) & 1;
            const shown = v.get(path + '/[' + k + ']');
            check(shown !== undefined && dec(shown.value) === mem, path + '/[' + k + '] shows ' + (shown ? shown.value : 'nothing') + ', memory holds ' + mem);
        }
    }
    // BYTES inside a record read back from memory: [record, component, offset in bytes, lowest, highest index]
    for (const [path, comp, off, lo, hi] of cs.recbytes || []) {
        const a = v.get(path);
        const m = a && /record at ([0-9A-F]+[BH]?)/.exec(a.value);
        check(m, path + ' shows no address: ' + (a ? a.value : 'missing'));
        if (!m) continue;
        const data = await readBytes(num(m[1]), off + hi - lo + 2);
        for (let k = lo; k <= hi; k++) {
            const shown = v.get(path + '/' + comp + '/[' + k + ']');
            check(shown !== undefined && dec(shown.value) === data[off + k - lo], path + '/' + comp + '/[' + k + '] shows ' + (shown ? shown.value : 'nothing') + ', memory holds ' + data[off + k - lo]);
        }
    }
    // a pointer's value (a word address, in the radix) is the address of what it points at: the record's "record at" address,
    // or the memoryReference of a plain word
    const addressOf = (x) => {
        const m = x && /record at ([0-9A-F]+[BH]?)/.exec(x.value);
        if (m) return num(m[1]);
        return x && x.memoryReference !== undefined ? Number(x.memoryReference) : NaN;
    };
    for (const [p, target] of cs.same || []) {
        const x = v.get(p);
        const want = addressOf(v.get(target));
        check(x !== undefined && num(x.value) === want, p + ' is ' + (x ? x.value : 'missing') + ', the address of ' + target + ' is ' + want.toString(8));
    }
    // a REAL: the text shown is the exact decimal of the three words readMemory gives at its address, and near what the
    // program printed
    for (const [p, printed, tol] of cs.reals || []) {
        const x = v.get(p);
        let exact = '(not read)';
        if (x !== undefined && x.memoryReference !== undefined) {
            const r = await c.request('readMemory', { memoryReference: 'dspace:0x' + Number(x.memoryReference).toString(16), count: 6 });
            const data = r.body && r.body.data ? Buffer.from(r.body.data, 'base64') : Buffer.alloc(0);
            if (data.length >= 6) exact = nd100Real(data) + ' (words ' + [0, 2, 4].map((k) => ((data[k] << 8) | data[k + 1]).toString(8)).join(' ') + ')';
        }
        console.log(p + ' = ' + (x && x.value) + ', memory ' + exact);
        check(x !== undefined && exact.split(' ')[0] === x.value, p + ' = ' + (x && x.value) + ', the words in memory are ' + exact);
        check(x !== undefined && Math.abs(Number(String(x.value).replace('...', '')) - printed) <= tol, p + ' = ' + (x && x.value) + ', the program printed ' + printed);
    }
    for (const p of cs.nil || []) {
        const x = v.get(p);
        check(x !== undefined && x.value === 'NIL' && !x.variablesReference, p + ' is ' + (x ? x.value : 'missing') + ', expected NIL');
    }
    if (t.failed) {
        for (const [k, x] of v) console.log(k + ' = ' + x.value + '   [' + x.type + ']' + (x.memoryReference !== undefined ? ' @' + x.memoryReference : ''));
    }
    const lp = cs.logpoint;
    await c.request('setBreakpoints', { source: { path: src }, breakpoints: lp ? [{ line: lp.line, logMessage: lp.message }] : [] });
    await c.request('continue', { threadId: tid });
    if (lp) {
        const head = lp.message.split('=')[0] + '=';
        const log = await c.until((m) => m.type === 'event' && m.event === 'output' && m.body.output.startsWith(head),
            'the logpoint text', 300000);
        const want = lp.from.reduce((txt, [n, path]) => txt.replace('{' + n + '}', String(v.get(path) && v.get(path).value)), lp.message);
        console.log('logpoint: ' + log.body.output.trim() + ' (the Variables view: ' + want + ')');
        check(log.body.output.trim() === want, 'the logpoint said ' + JSON.stringify(log.body.output) + ', expected ' + want);
    }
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
