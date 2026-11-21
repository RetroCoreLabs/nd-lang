// asm-checks.js - the checks of the two assembly languages (nd100asm, nd500asm), called by run-tests.js:
//  - scripts/gen-asm.js --check: the grammars and hover files are what the generator makes from the sources
//  - every ND-100 instruction in nd100-definitions and every word of the nd100-as table has a hover
//  - every instruction of the nd500-as table has a hover on each word of it
//  - the hover text of a few instructions is the text of the source (the YAML file, the nd500-as table)
//  - the saved assembly output in tests/data (planc and both C compilers) is coloured with no word marked unknown,
//    and the first word of every instruction line carries the instruction scope
'use strict';
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');

const ext = path.join(__dirname, '..');
const defs = path.join(ext, '..', 'external', 'nd100-definitions', 'specs');

function files(dir, out) {
    for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
        const p = path.join(dir, e.name);
        if (e.isDirectory()) files(p, out);
        else if (e.name.endsWith('.s')) out.push(p);
    }
    return out;
}

module.exports = async function asmChecks(check) {
    if (!fs.existsSync(path.join(defs, 'cpu.yaml'))) {
        check(false, 'external/nd100-definitions is missing: git submodule update --init external/nd100-definitions');
        return;
    }
    const gen = spawnSync(process.execPath, [path.join(ext, 'scripts', 'gen-asm.js'), '--check'], { encoding: 'utf8' });
    check(gen.status === 0, 'gen-asm.js --check: the assembly grammars or hover files are stale: ' + gen.stdout + gen.stderr);

    const h = require('../out/asmhover.js');
    const load = (f) => h.loadAsmWords(() => fs.readFileSync(path.join(ext, 'data', 'asm', f), 'utf8'));
    const w100 = load('nd100-hover.json');
    const w500 = load('nd500-hover.json');
    const yaml = require('js-yaml');

    // ---- ND-100: every instruction of nd100-definitions, every word of nd100-as
    let missing = [];
    const yfiles = fs.readdirSync(path.join(defs, 'instructions')).filter((f) => f.endsWith('.yaml') && !f.startsWith('_'));
    for (const f of yfiles) {
        const name = String(yaml.load(fs.readFileSync(path.join(defs, 'instructions', f), 'utf8')).instruction.name);
        const line = '\t' + name + ' x';
        const hit = h.asmHoverFor(line, 2, 'nd100asm', w100);
        if (!hit || !hit.markdown.includes('specs/instructions/' + f)) missing.push(name);
    }
    check(yfiles.length > 100 && missing.length === 0, 'ND-100: an instruction of nd100-definitions without its hover: ' + missing.join(' ') + ' (' + yfiles.length + ' files)');
    const t100 = JSON.parse(fs.readFileSync(path.join(ext, 'data', 'asm', 'nd100-as-table.json'), 'utf8'));
    missing = t100.words.concat(t100.directives).map((w) => w.word).filter((w) => !h.asmHoverFor(w, 0, 'nd100asm', w100));
    check(missing.length === 0, 'ND-100: a word of nd100-as without a hover: ' + missing.join(' '));

    // hover text against the YAML: LDA, SKP (its description and a condition of its enum), a register field
    const lda = yaml.load(fs.readFileSync(path.join(defs, 'instructions', 'lda.yaml'), 'utf8')).instruction;
    const hl = h.asmHoverFor('\tlda ,b 4', 2, 'nd100asm', w100);
    check(hl && hl.start === 1 && hl.end === 4 && hl.markdown.includes(String(lda.description).trim().split('\n')[0]) && hl.markdown.includes(lda.opcode), 'ND-100: the hover of lda has the description and opcode of lda.yaml');
    const skp = yaml.load(fs.readFileSync(path.join(defs, 'instructions', 'skp.yaml'), 'utf8')).instruction;
    const eql = skp.operands.find((o) => o.name === 'condition').enum.find((e) => e.name === 'EQL');
    const he = h.asmHoverFor('\tskp dd eql sa', 8, 'nd100asm', w100);
    check(he && he.markdown.includes(eql.description) && /nd100-instr\.awk:\d+/.test(he.markdown), 'ND-100: the hover of eql is the SKP condition text of skp.yaml');
    const hs = h.asmHoverFor('\tcopy sl da', 7, 'nd100asm', w100);
    check(hs && /Source register L/.test(hs.markdown), 'ND-100: the hover of sl names the source register L: ' + (hs && hs.markdown));
    const hu = h.asmHoverFor('\tLDA ,b 4', 2, 'nd100asm', w100);
    check(hu && hu.markdown === hl.markdown, 'ND-100: an upper-case LDA gets the same hover');

    // ---- ND-500: every instruction of nd500-as on each of its words
    const t500 = JSON.parse(fs.readFileSync(path.join(ext, 'data', 'asm', 'nd500-as-table.json'), 'utf8'));
    missing = [];
    for (const x of t500.instructions) {
        let line, at;
        let m = /^if(.*?)(go|ret)$/.exec(x.name);
        if (m) { line = 'if ' + m[1] + ' ' + m[2] + ' L1'; at = [0, line.indexOf(m[2])]; }
        else if ((m = /^(.+?)(:=|=:)$/.exec(x.name))) { line = m[1] + ' ' + m[2] + ' b.8'; at = [0, m[1].length + 1]; }
        else { line = 'w ' + x.name + ' b.8'; at = [2]; }
        for (const a of at) {
            const hit = h.asmHoverFor(line, a, 'nd500asm', w500);
            if (!hit || !hit.markdown.includes(x.source)) missing.push(x.name + '@' + a);
        }
    }
    check(t500.instructions.length > 200 && missing.length === 0, 'ND-500: an nd500-as instruction without its hover: ' + missing.join(' '));
    missing = t500.directives.map((d) => d.word).filter((w) => !h.asmHoverFor(w, 1, 'nd500asm', w500));
    check(missing.length === 0, 'ND-500: a directive of nd500-as without a hover: ' + missing.join(' '));
    const move = t500.instructions.find((x) => x.name === 'move');
    const hm = h.asmHoverFor('\tw move $4,b.16', 3, 'nd500asm', w500);
    check(hm && hm.markdown.includes(move.source) && hm.markdown.includes(t500.defines.O_DEST.text) && hm.markdown.includes('class MOVE'),
        'ND-500: the hover of move has its nd500-as forms and the nd500x class');
    const hw = h.asmHoverFor('\tw1 := b.24', 1, 'nd500asm', w500);
    check(hw && hw.markdown.includes(t500.defines.D_W.text), 'ND-500: the hover of w1 is the data type word of literals.h');
    const hld = h.asmHoverFor('\tw1 := b.24', 5, 'nd500asm', w500);
    check(hld && hld.start === 4 && hld.end === 6, 'ND-500: the hover of := covers the two characters');
    check(Object.values(w500).every((w) => w.full || /No description/.test(w.md)), 'ND-500: a word without a description says so');

    // ---- the grammars on the saved output of the compilers
    const vsctm = require('vscode-textmate');
    const oniguruma = require('vscode-oniguruma');
    await oniguruma.loadWASM(fs.readFileSync(path.join(ext, 'node_modules', 'vscode-oniguruma', 'release', 'onig.wasm')).buffer);
    const registry = new vsctm.Registry({
        onigLib: Promise.resolve({ createOnigScanner: (p) => new oniguruma.OnigScanner(p), createOnigString: (s) => new oniguruma.OnigString(s) }),
        loadGrammar: async (scope) => {
            const f = scope === 'source.nd100asm' ? 'nd100asm.tmLanguage.json' : scope === 'source.nd500asm' ? 'nd500asm.tmLanguage.json' : null;
            return f ? vsctm.parseRawGrammar(fs.readFileSync(path.join(ext, 'syntaxes', f), 'utf8'), f) : null;
        },
    });
    const g = { nd100: await registry.loadGrammar('source.nd100asm'), nd500: await registry.loadGrammar('source.nd500asm') };
    const saved = files(path.join(__dirname, 'data'), []);
    let lines = 0;
    for (const machine of ['nd100', 'nd500']) {
        const mine = saved.filter((f) => path.basename(f).includes('.' + machine));
        check(mine.length >= 2, machine + ': saved assembly output in tests/data (' + mine.length + ' files)');
        const bad = [];
        for (const f of mine) {
            let stack = vsctm.INITIAL;
            fs.readFileSync(f, 'latin1').replace(/\r/g, '').split('\n').forEach((text, n) => {
                const r = g[machine].tokenizeLine(text, stack);
                stack = r.ruleStack;
                lines++;
                for (const t of r.tokens) {
                    if (t.scopes.some((s) => s.startsWith('invalid'))) bad.push(path.basename(f) + ':' + (n + 1) + ' "' + text.slice(t.startIndex, t.endIndex) + '"');
                }
                // the first word of a line that is not a label, a directive or a comment is an instruction
                const m = /^\s*(?:[A-Za-z_.$][A-Za-z0-9_.$]*:(?![bhwfds]\b)\s*)*([A-Za-z][A-Za-z0-9_]*)(?![A-Za-z0-9_.$:])/.exec(text);
                if (m && !/^\s*[#.]/.test(text)) {
                    const at = text.indexOf(m[1], m[0].length - m[1].length);
                    const tok = r.tokens.find((t) => t.startIndex <= at && at < t.endIndex);
                    const ok = tok && tok.scopes.some((s) => /^(keyword\.other\.instruction|keyword\.control\.condition|storage\.type|storage\.modifier\.register)/.test(s));
                    if (!ok) bad.push(path.basename(f) + ':' + (n + 1) + ' first word "' + m[1] + '" not coloured as an instruction');
                }
            });
        }
        check(bad.length === 0, machine + ': the grammar leaves words unknown in the saved output: ' + bad.slice(0, 20).join(', '));
    }
    check(lines > 100, 'the grammars coloured the saved output (' + lines + ' lines)');
};
