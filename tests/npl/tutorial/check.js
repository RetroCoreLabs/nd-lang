#!/usr/bin/env node
// check.js - keeps the NPL tutorial (docs/tutorial-npl) true.
//
// Every example of the tutorial is a program in tests/npl/tutorial/chNN/Tnnnn.npl. Beside it lie the files the REAL NPL
// compiler (NPL-1896D, run on the oracle by tools/oracle/run-probes-npl.sh) wrote for it: .mac (the MAC text), .diag
// (the console messages) and .list (the listing). A chapter never holds typed-in text. It holds a marker line and a code
// block under it:
//
//     <!-- file: ch01/T0101.npl -->
//     ```text
//     ...
//     ```
//
// Without options this script only checks, and exits 1 on the first kind of failure it finds:
//   1. every block of every chapter equals the file its marker names (as shown, see shown() below);
//   2. every example is quoted in a chapter with its .npl, and every marker names a file that exists;
//   3. our compiler gives, for every example, the same .mac, .diag and .list as the real compiler.
// With --fill it puts the files into the blocks (check 1 then holds by construction).
//
//   node tests/npl/tutorial/check.js --npl PATH_TO_NPL [--fill]
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');

const here = __dirname;
const docs = path.join(here, '..', '..', '..', 'docs', 'tutorial-npl');
const args = process.argv.slice(2);
const fill = args.includes('--fill');
const nplIdx = args.indexOf('--npl');
const npl = nplIdx >= 0 ? args[nplIdx + 1] : null;
if (!npl) {
    console.error('usage: check.js --npl PATH [--fill]');
    process.exit(2);
}

const MARK = /^<!-- file: (\S+) -->\s*$/;
let failures = 0;
function fail(text) {
    failures++;
    console.error('FAIL: ' + text);
}

function read(rel) {
    return fs.readFileSync(path.join(here, rel), 'latin1').replace(/\r/g, '');
}

// What a block shows. The compiler ends every .mac file with the lines "%", ")LINE", "%" and a form feed, and starts it
// with an empty line; the console text starts with an empty line. Chapter 1 says so, the blocks leave them out. Nothing
// else is changed.
function shown(rel) {
    let text = read(rel).replace(/\f/g, '');
    let lines = text.split('\n');
    while (lines.length && lines[lines.length - 1].trim() === '') lines.pop();
    if (rel.endsWith('.mac') && lines.length >= 3 && lines[lines.length - 3] === '%' && lines[lines.length - 2] === ')LINE' && lines[lines.length - 1] === '%') {
        lines.splice(lines.length - 3, 3);
    }
    while (lines.length && lines[0].trim() === '') lines.shift();
    while (lines.length && lines[lines.length - 1].trim() === '') lines.pop();
    if (lines.some(l => l.startsWith('```'))) throw new Error(rel + ' has a line that starts with a code fence');
    return ['```text'].concat(lines, ['```']);
}

const quoted = new Set();
const chapters = fs.existsSync(docs) ? fs.readdirSync(docs).filter(f => f.endsWith('.md')).sort() : [];
for (const md of chapters) {
    const file = path.join(docs, md);
    const old = fs.readFileSync(file, 'utf8').replace(/\r\n/g, '\n').split('\n');
    const next = [];
    let i = 0;
    while (i < old.length) {
        const line = old[i];
        next.push(line);
        i++;
        const m = MARK.exec(line);
        if (!m) continue;
        const rel = m[1];
        quoted.add(rel);
        if (!fs.existsSync(path.join(here, rel))) {
            fail(md + ': the marker names ' + rel + ', which does not exist');
            continue;
        }
        if (i >= old.length || !old[i].startsWith('```')) {
            fail(md + ': no code block under the marker for ' + rel);
            continue;
        }
        i++;
        while (i < old.length && !old[i].startsWith('```')) i++;
        if (i >= old.length) {
            fail(md + ': the code block for ' + rel + ' is not closed');
            continue;
        }
        i++;
        next.push(...shown(rel));
    }
    const changed = old.join('\n') !== next.join('\n');
    if (changed && fill) {
        fs.writeFileSync(file, next.join('\n'), 'utf8');
        console.log('filled ' + md);
    } else if (changed) {
        fail(md + ' differs from the files its markers name (run with --fill)');
    }
}

// 2. every example is quoted
const examples = [];
for (const d of fs.readdirSync(here).filter(n => /^ch\d\d$/.test(n)).sort()) {
    for (const f of fs.readdirSync(path.join(here, d)).filter(n => n.endsWith('.npl')).sort()) {
        examples.push(d + '/' + f);
        if (!quoted.has(d + '/' + f)) fail(d + '/' + f + ' is not quoted in any chapter');
    }
}

// 3. our compiler against the real one
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-tut-'));
let compared = 0;
for (const ex of examples) {
    const base = ex.replace(/\.npl$/, '');
    const src = path.join(here, ex);
    const mac = path.join(tmp, 'o.mac');
    const diag = path.join(tmp, 'o.diag');
    const list = path.join(tmp, 'o.list');
    for (const f of [mac, diag, list]) fs.rmSync(f, { force: true });
    const r = spawnSync(npl, ['--list=' + list, src, mac, diag], { encoding: 'latin1' });
    if (r.error) {
        fail('cannot run ' + npl + ': ' + r.error.message);
        break;
    }
    const pairs = [['.mac', mac], ['.diag', diag], ['.list', list]];
    for (const [ext, got] of pairs) {
        const want = read(base + ext);
        const have = fs.existsSync(got) ? fs.readFileSync(got, 'latin1').replace(/\r/g, '') : '';
        if (want !== have) fail(base + ext + ': our compiler writes something else than the real one');
    }
    compared++;
}
fs.rmSync(tmp, { recursive: true, force: true });

// 4. the one block of chapter 13 that is typed in: the plain-words form of a message. It is what `npl --messages=modern` writes
// for ch13/T1304.npl, with the path as typed in the chapter (run from the repository root).
{
    const root = path.join(here, '..', '..', '..');
    const rel = 'tests/npl/tutorial/ch13/T1304.npl';
    const r = spawnSync(npl, ['--messages=modern', rel], { encoding: 'latin1', cwd: root });
    const text = (r.stderr || '').replace(/\r/g, '').trimEnd();
    const doc = fs.readFileSync(path.join(docs, '13-messages-and-listing.md'), 'utf8').replace(/\r\n/g, '\n');
    if (text === '' || !doc.includes(text)) fail('13-messages-and-listing.md: the --messages=modern block is not what npl writes for ' + rel);
}

console.log(chapters.length + ' chapters, ' + quoted.size + ' markers, ' + compared + ' examples compared with the real compiler, ' + failures + ' failures');
process.exit(failures ? 1 : 0);
