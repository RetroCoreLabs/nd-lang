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

    // the sub-instruction words of the register instructions and SHR: the text of their field in cpu.yaml
    // (instruction_classes register_arithmetic / register_logical and the shift class), one check per word
    const cpu = yaml.load(fs.readFileSync(path.join(defs, 'cpu.yaml'), 'utf8')).metadata;
    const fieldText = (name) => {
        for (const c of cpu.instruction_classes) for (const op of c.operands || []) if (op && op.name === name && op.type !== 'enum') return String(op.description).trim();
        return '';
    };
    for (const [word, line, at] of [['ad1', '\tradd ad1 sa dd', 6], ['adc', '\tradd adc sa dd', 6], ['cld', '\tradd cld sa dd', 6],
        ['cm1', '\tradd cm1 sa dd', 6], ['cm2', '\tradd cm2 sa dd', 6], ['shr', '\tsha shr 3', 6]]) {
        const want = fieldText(word.toUpperCase());
        const hit = h.asmHoverFor(line, at, 'nd100asm', w100);
        check(want && hit && hit.markdown.includes(want) && hit.markdown.includes('specs/cpu.yaml') && !/No description/.test(hit.markdown),
            'ND-100: the hover of ' + word + ' is its field text of cpu.yaml "' + want + '": ' + (hit && hit.markdown));
    }
    // HALT 140200: in no ND manual; what nd100-as and nd100x make of it
    const hh = h.asmHoverFor('\thalt', 2, 'nd100asm', w100);
    check(hh && hh.markdown.includes('nd100x src/cpu/cpu_instr.c') && hh.markdown.includes('A register') && !/No description/.test(hh.markdown),
        'ND-100: the hover of halt says what nd100x does with 140200 and where that is written: ' + (hh && hh.markdown));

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

    // the ND-500 Reference Manual: every nd500-as instruction the manual describes has, in the hover of each of its
    // words, the section number and heading (the manual's own text is not copied into this repository)
    const man = (t500.manual && t500.manual.entries) || {};
    missing = [];
    for (const x of t500.instructions) {
        if (!man[x.name]) continue;
        let line, at;
        let m = /^if(.*?)(go|ret)$/.exec(x.name);
        if (m) { line = 'if ' + m[1] + ' ' + m[2] + ' L1'; at = [0, line.indexOf(m[2])]; }
        else if ((m = /^(.+?)(:=|=:)$/.exec(x.name))) { line = m[1] + ' ' + m[2] + ' b.8'; at = [0, m[1].length + 1]; }
        else { line = 'w ' + x.name + ' b.8'; at = [2]; }
        for (const a of at) {
            const hit = h.asmHoverFor(line, a, 'nd500asm', w500);
            for (const e of man[x.name]) if (!hit || !hit.markdown.includes(e.section + ' ' + e.title) || !hit.markdown.includes('section ' + e.section) || (e.operation && !hit.markdown.includes(e.operation))) missing.push(x.name + '@' + a);
        }
    }
    check(Object.keys(man).length > 200 && missing.length === 0, 'ND-500: an instruction without its ND-500 Reference Manual section: ' + missing.join(' ') + ' (' + Object.keys(man).length + ' described)');
    const hq = h.asmHoverFor('\tf1 sqrt b.8', 4, 'nd500asm', w500);
    check(hq && hq.markdown.includes('12.4 Square root') && hq.markdown.includes('sqrt(<argument>) -> Rn') && !Object.values(man).some((l) => l.some((e) => 'description' in e)), 'ND-500: the hover of sqrt is section 12.4 of the manual: ' + (hq && hq.markdown));
    const nf = (t500.manual && t500.manual.notFound) || [];
    check(t500.manual && nf.every((n) => t500.instructions.some((x) => x.name === n) && !man[n]), 'ND-500: the instructions the manual does not describe are listed: ' + nf.join(' '));

    // ---- the outline (src/asmoutline.ts): the labels of a saved compiler output, listed by hand from the file
    const o = require('../out/asmoutline.js');
    const said = (f, lang) => o.asmLabels(fs.readFileSync(path.join(__dirname, 'data', f), 'latin1'), lang);
    const p500 = said('planc/LINES.nd500-g.s', 'nd500asm');
    const want500 = 'd_STACK:4 planc_sto0_d:5 planc_eno0_d:7 d_N:8 planc_sto1_d:9 planc_eno1_d:11 d_TOTAL:12 planc_sto2_d:13 planc_eno2_d:15 '
        + 'planc_sync0_d:16 planc_sync0_t:18 p_TWICE:19 planc_late0_b0_t:22 planc_sync1_t:27 p_SHOW:28 planc_late1_b0_t:31 L1:44 L0:45 '
        + 'planc_sync2_t:54 planc_start:56 p_MAIN:57 planc_late2_b3_t:61 L4:66 L5:76 L2:77 L3:78 planc_sync3_t:84 planc_sync1_d:86 s_1:87 '
        + 's_0:89 vd_0:92 vd_1:93 s_2:94 vd_2:97 planc_sync2_d:98 planc_sync3_d:99 planc_text_end:105 planc_data_end:107';
    const got500 = p500.map((a) => a.name + ':' + (a.line + 1)).join(' ');
    check(got500 === want500, 'ND-500 outline of planc/LINES.nd500-g.s: ' + got500);
    const tw = p500.find((a) => a.name === 'p_TWICE');
    check(tw && tw.start === 0 && tw.end === 7 && tw.lastLine === 20, 'ND-500 outline: p_TWICE covers lines 19-21 (the next label is on line 22): ' + JSON.stringify(tw));
    const c100 = said('c/lines.nd100-g.s', 'nd100asm').map((a) => a.name + ':' + (a.line + 1));
    check(c100.join(' ') === 'LL10:2 LL11:18 _twice:24 L250:30 LL12:34 LL13:37 L249:39 L253:40 LL14:42 LL15:49 L251:51 _sum:60 L258:66 LL16:70 LL17:73 '
        + 'L257:75 L261:76 LL18:78 LL19:81 LL20:85 L267:89 L260:95 LL21:97 LL22:100 LL23:103 L262:110 LL24:112 LL25:118 L269:121 LL26:123 L271:132 '
        + 'LL27:134 LL28:137 L263:139 L265:146 LL29:148 L273:150 L264:156 LL30:158 L275:169 LL31:171 LL32:177 L259:179 LL33:184',
        'ND-100 outline of c/lines.nd100-g.s: ' + c100.join(' '));
    const c500 = said('c/lines.nd500-g.s', 'nd500asm').map((a) => a.name + ':' + (a.line + 1)).join(' ');
    check(c500 === 'LL0:4 _twice:21 L12:30 _sum:36 L17:48 L18:59 L19:65 L15:67 L16:71 L20:73 L21:81 L14:87', 'ND-500 outline of c/lines.nd500-g.s: ' + c500);
    // the lexer rules: comments, strings, ; and the ND-500 size after :
    const names = (t, lang) => o.asmLabels(t, lang).map((a) => a.name + '@' + a.line + '.' + a.start).join(' ');
    check(names('a: b: nop # c:\n\t.stabs "x:F1",36 ; d: jmp e\n// f:\n"q r": nop\n\tlda x:\n', 'nd100asm') === 'a@0.0 b@0.3 d@1.20 q r@3.1',
        'ND-100 outline: labels after labels and ;, none in a comment, a string or an operand: ' + names('a: b: nop # c:\n\t.stabs "x:F1",36 ; d: jmp e\n// f:\n"q r": nop\n\tlda x:\n', 'nd100asm'));
    check(names('w:w move\n/* a:\n b: */ c: ret\n$x.1: nop\nd:=b.4\n', 'nd500asm') === 'c@2.7 $x.1@3.0',
        'ND-500 outline: no label before a size letter or =, none in /* */: ' + names('w:w move\n/* a:\n b: */ c: ret\n$x.1: nop\nd:=b.4\n', 'nd500asm'));

    // ---- go to definition, find references, rename (src/asmrefs.ts): the uses of a label, listed by hand from the file
    const r = require('../out/asmrefs.js');
    const text = (f) => fs.readFileSync(path.join(__dirname, 'data', f), 'latin1');
    const uses = (f, lang, n) => r.asmUses(text(f), lang, n).map((u) => (u.line + 1) + ':' + u.start).join(' ');
    check(uses('planc/LINES.nd500-g.s', 'nd500asm', 'p_TWICE') === '19:0 20:24 69:13', 'ND-500 references of p_TWICE in planc/LINES.nd500-g.s: ' + uses('planc/LINES.nd500-g.s', 'nd500asm', 'p_TWICE'));
    check(uses('planc/LINES.nd500-g.s', 'nd500asm', 'L1') === '35:17 44:0', 'ND-500 references of L1 ("go L1:b", a size letter after the use): ' + uses('planc/LINES.nd500-g.s', 'nd500asm', 'L1'));
    check(uses('planc/LINES.nd100-g.s', 'nd100asm', 'Lv1') === '17:0 18:26 146:12', 'ND-100 references of Lv1 in planc/LINES.nd100-g.s: ' + uses('planc/LINES.nd100-g.s', 'nd100asm', 'Lv1'));
    check(uses('c/lines.nd100-g.s', 'nd100asm', '_twice') === '23:8 24:0 31:27 127:14', 'ND-100 references of _twice in c/lines.nd100-g.s: ' + uses('c/lines.nd100-g.s', 'nd100asm', '_twice'));
    check(uses('planc/LINES.nd500-g.s', 'nd500asm', 'call') === '', 'ND-500: a word that is no label has no references');
    const d = r.asmNameAt(text('planc/LINES.nd500-g.s'), 'nd500asm', 68, 15);
    const dd = d && r.asmDefinition(text('planc/LINES.nd500-g.s'), 'nd500asm', d.name);
    check(dd && dd.name === 'p_TWICE' && dd.line === 18 && dd.start === 0 && dd.end === 7, 'ND-500: the definition of p_TWICE from "call p_TWICE" on line 69 is line 19: ' + JSON.stringify(dd));
    const t5 = text('planc/LINES.nd500-g.s');
    check(r.asmRenameOk(t5, 'nd500asm', 'p_TWICE', 'p_TWO') && !r.asmRenameOk(t5, 'nd500asm', 'p_TWICE', 'L1') && !r.asmRenameOk(t5, 'nd500asm', 'p_TWICE', 'call')
        && !r.asmRenameOk(t5, 'nd500asm', 'p_TWICE', '9x') && !r.asmRenameOk(t5, 'nd500asm', 'call', 'p_TWO'),
        'ND-500 rename: a free name is taken; another label, a word of the file, a bad name and a word that is no label are refused');
    const usesT = (t, lang, n) => r.asmUses(t, lang, n).map((u) => (u.line + 1) + ':' + u.start).join(' ');
    check(usesT('x: jmp x # x\n\t.word "x" ; lda x\n// x\n', 'nd100asm', 'x') === '1:0 1:7 2:17', 'ND-100 references: none in a comment or a string: ' + usesT('x: jmp x # x\n\t.word "x" ; lda x\n// x\n', 'nd100asm', 'x'));
    check(usesT('y: nop\n/* y\n y */ go y:b\n\t.word 0y1\n', 'nd500asm', 'y') === '1:0 3:9', 'ND-500 references: none in /* */ or a number: ' + usesT('y: nop\n/* y\n y */ go y:b\n\t.word 0y1\n', 'nd500asm', 'y'));

    // ---- completion (src/asmrefs.ts asmCompletions): every word of the hover table and every label of the file, once
    {
        const w100 = JSON.parse(fs.readFileSync(path.join(ext, 'data', 'asm', 'nd100-hover.json'), 'utf8')).words;
        const w500b = JSON.parse(fs.readFileSync(path.join(ext, 'data', 'asm', 'nd500-hover.json'), 'utf8')).words;
        const c1 = r.asmCompletions(text('planc/LINES.nd100-g.s'), 'nd100asm', w100);
        const k1 = (n) => (c1.find((c) => c.label === n) || {}).kind;
        check(k1('lda') === 'instruction' && k1('.word') === 'directive' && k1('Lv1') === 'label' && k1('Lp0') === 'label', 'ND-100 completion offers lda, .word, Lv1 and Lp0: ' + [k1('lda'), k1('.word'), k1('Lv1'), k1('Lp0')].join(','));
        const labels100 = o.asmLabels(text('planc/LINES.nd100-g.s'), 'nd100asm').length;
        check(c1.length === Object.keys(w100).length + labels100, 'ND-100 completion: ' + c1.length + ' items = ' + Object.keys(w100).length + ' words + ' + labels100 + ' labels');
        const c5 = r.asmCompletions(text('planc/LINES.nd500-g.s'), 'nd500asm', w500b);
        const k5 = (n) => (c5.find((c) => c.label === n) || {}).kind;
        check(k5('move') === 'instruction' && k5('p_TWICE') === 'label' && k5('L1') === 'label', 'ND-500 completion offers move, p_TWICE and L1');
    }

    // ---- errors while typing (src/asmcheck.ts): what the real nd100-as and nd500-as say, through the extension's command line
    {
        const ac = require('../out/asmcheck.js');
        const { spawnSync } = require('child_process');
        const os = require('os');
        const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'asm-check-test-'));
        const said = (t, lang) => {
            const f = path.join(tmp, 'check.s');
            fs.writeFileSync(f, t, 'latin1');
            const line = ac.asmCheckCommand(lang === 'nd100asm' ? 'nd100-as' : 'nd500-as', lang, f, tmp, false);
            const r = spawnSync(line.command, line.args, { cwd: line.cwd, encoding: 'latin1' });
            return ac.asmProblems((r.stdout || '') + (r.stderr || ''), lang).map((p) => (p.line + 1) + (p.error ? ' E ' : ' W ') + p.message).join(' | ');
        };
        for (const [f, lang] of [['planc/LINES.nd100-g.s', 'nd100asm'], ['c/lines.nd100-g.s', 'nd100asm'], ['planc/LINES.nd500-g.s', 'nd500asm'], ['c/lines.nd500-g.s', 'nd500asm']]) {
            const got = said(text(f), lang);
            check(got === '', 'errors while typing: none in the saved ' + f + ': ' + got);
        }
        const b100 = said('\t.text\nx:\tlda y\n\tfoo 3\n\tjmp x\n', 'nd100asm');
        check(b100 === "3 E expected command, got: 'IDENT': foo | 3 E junk after statement: 'NUMBER'", 'ND-100 errors while typing: nd100-as on line 3 ("foo 3"), y is an outside name with -u: ' + b100);
        const b500 = said('\t.text\nL1:\tW1 := 3\n\tbogus\n\tgo L1\n', 'nd500asm');
        check(b500 === '2 E unknown instruction | 3 E unknown instruction', 'ND-500 errors while typing: nd500-as on lines 2 and 3: ' + b500);
        fs.rmSync(tmp, { recursive: true, force: true });
    }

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
