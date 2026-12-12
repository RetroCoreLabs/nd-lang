// gen-asm.js - makes the colouring grammars and the hover data of the two assembly languages:
//
//   nd100asm  the text nd100-as reads (planc --target 100, the ND-100 C compiler, hand-written .s / .asm)
//   nd500asm  the text nd500-as reads (planc --target 500, nd500-cc -S)
//
// Where every fact comes from:
//   ND-100 descriptions   external/nd100-definitions (git submodule): specs/instructions/*.yaml, specs/cpu.yaml,
//                         specs/internalregisters/*.yaml
//   ND-100 word table     data/asm/nd100-as-table.json, read out of the nd100-as source (nd100-instr.awk: every word
//                         the assembler knows, directives.c: the directives) by --import-nd100as
//   ND-500 word table     data/asm/nd500-as-table.json, read out of the nd500-as source (instrtab.h, oprndtab.h,
//                         literals.h, lex.l) and nd500x (docs/instructions/instructions.json) by --import-nd500as
//   ND-500 descriptions   the "manual" key of the same file: the section number, its heading and a short operation
//                         formula of ND-05.009.4 ND-500 Reference Manual, by --import-nd500-manual. The manual's own
//                         description text is not kept (owner order 2026-12-04: manual text stays out of the repository;
//                         the hover names the section instead).
//
// The assembler sources are not part of this repository, so the two tables are read once with --import-* and kept
// in data/asm; every entry carries the file and line it came from. The normal run needs only this repository.
//
//   node scripts/gen-asm.js                       write syntaxes/nd100asm.tmLanguage.json, syntaxes/nd500asm.tmLanguage.json,
//                                                 data/asm/nd100-hover.json, data/asm/nd500-hover.json
//   node scripts/gen-asm.js --check               exit 1 when one of those files is not what this script makes
//   node scripts/gen-asm.js --import-nd100as DIR  DIR = the nd100-as source folder (nd100-instr.awk, directives.c)
//   node scripts/gen-asm.js --import-nd500as DIR --nd500x DIR2
//                                                 DIR = pcc-nd500/src/nd500-as, DIR2 = the nd500x repository
//   node scripts/gen-asm.js --import-nd500-manual FILE
//                                                 FILE = the ND-500 Reference Manual ND-05.009.4 as Markdown (NDInsight
//                                                 Reference-Manuals); adds its instruction texts to nd500-as-table.json
'use strict';
const fs = require('fs');
const path = require('path');

const ext = path.join(__dirname, '..');
const defs = path.join(ext, '..', 'external', 'nd100-definitions', 'specs');
const dataDir = path.join(ext, 'data', 'asm');
const T100 = path.join(dataDir, 'nd100-as-table.json');
const T500 = path.join(dataDir, 'nd500-as-table.json');

function arg(name) {
    const i = process.argv.indexOf(name);
    return i >= 0 ? process.argv[i + 1] : undefined;
}
function lines(file) {
    return fs.readFileSync(file, 'utf8').split(/\r?\n/);
}
function json(v) {
    return JSON.stringify(v, null, 2) + '\n';
}
function reEscape(s) {
    return s.replace(/[.*+?^${}()|[\]\\\-]/g, '\\$&');
}

// ---- import: nd100-as ------------------------------------------------------------------------------------------------
// nd100-instr.awk: data lines "# name TYPE value CLASS" (the awk script itself reads only the lines that start with "#").
// directives.c: the table lines { HDRNAM(".text"), ... }.
function importNd100as(dir) {
    const words = [];
    lines(path.join(dir, 'nd100-instr.awk')).forEach((l, i) => {
        const m = /^#\s+(\S+)\s+(\S+)\s+(\S+)\s+(\S+)/.exec(l);
        if (m && m[1] !== '#') words.push({ word: m[1], type: m[2], value: m[3], class: m[4], source: 'nd100-as/nd100-instr.awk:' + (i + 1) });
    });
    const directives = [];
    lines(path.join(dir, 'directives.c')).forEach((l, i) => {
        const m = /HDRNAM\("(\.[a-z]+)"\)/.exec(l);
        if (m) directives.push({ word: m[1], source: 'nd100-as/directives.c:' + (i + 1) });
    });
    // aslex.l: .include is read by the lexer itself, not by the directive table
    lines(path.join(dir, 'aslex.l')).forEach((l, i) => {
        if (/^\\\.include/.test(l)) directives.push({ word: '.include', source: 'nd100-as/aslex.l:' + (i + 1) });
    });
    fs.mkdirSync(dataDir, { recursive: true });
    fs.writeFileSync(T100, json({ comment: 'Read out of the nd100-as source by scripts/gen-asm.js --import-nd100as; do not edit by hand.', words, directives }));
    console.log('nd100-as: ' + words.length + ' words, ' + directives.length + ' directives');
}

// ---- import: nd500-as + nd500x -----------------------------------------------------------------------------------------
function importNd500as(dir, nd500x) {
    // literals.h: #define NAME value /* comment */ for the data types (D_*) and the operand templates (O_*)
    const defines = {};
    lines(path.join(dir, 'literals.h')).forEach((l, i) => {
        const m = /^#define\s+((?:D|O|R)_\w+)\s+(0x[0-9a-fA-F]+|\d+)\s*\/\*\s*(.*?)\s*\*\//.exec(l);
        if (m) defines[m[1]] = { value: m[2], text: m[3].replace(/\s+/g, ' '), source: 'nd500-as/literals.h:' + (i + 1) };
    });
    // oprndtab.h: "/* name */" then one line per operand template
    const templates = [];
    lines(path.join(dir, 'oprndtab.h')).forEach((l, i) => {
        const m = /^\s*((?:O_\w+\s*\+?\s*)+),?\s*$/.exec(l);
        if (m) templates.push({ parts: m[1].split('+').map((s) => s.trim()).filter((s) => s), source: 'nd500-as/oprndtab.h:' + (i + 1) });
    });
    // instrtab.h: { "name", prefixes, class, &code_tab[n], operand count, &oprnd_tab[n], NULL }
    const all = lines(path.join(dir, 'instrtab.h'));
    const instructions = [];
    for (let i = 0; i < all.length; i++) {
        const m = /^\s*\{\s*"([^"]+)",/.exec(all[i]);
        if (!m) continue;
        const prefixes = all[i + 1].trim().replace(/,$/, '');
        const count = parseInt(all[i + 4].trim(), 10);
        const op = /oprnd_tab\[(\d+)\]/.exec(all[i + 5]);
        const first = op ? parseInt(op[1], 10) : 0;
        instructions.push({
            name: m[1],
            prefixes: prefixes === '0' ? [] : prefixes.split('+').map((s) => s.trim()),
            operands: templates.slice(first, first + count),
            source: 'nd500-as/instrtab.h:' + (i + 1),
        });
    }
    // lex.l: the directives (".text" { ... }) and the words of the operands
    const directives = [];
    lines(path.join(dir, 'lex.l')).forEach((l, i) => {
        const m = /^"(\.[A-Za-z]+)"/.exec(l);
        if (m) directives.push({ word: m[1], source: 'nd500-as/lex.l:' + (i + 1) });
    });
    // nd500x: the class of each mnemonic and how many opcodes it has
    const nd = JSON.parse(fs.readFileSync(path.join(nd500x, 'docs', 'instructions', 'instructions.json'), 'utf8'));
    const classes = {};
    for (const x of nd.instructions) {
        const c = classes[x.mnemonic] || (classes[x.mnemonic] = { class: x.class, opcodes: [] });
        c.opcodes.push(x.opcode);
    }
    fs.writeFileSync(T500, json({
        comment: 'Read out of the nd500-as source and nd500x docs/instructions/instructions.json by scripts/gen-asm.js --import-nd500as; do not edit by hand.',
        defines, instructions, directives, nd500x: { source: 'nd500x/docs/instructions/instructions.json', classes },
    }));
    console.log('nd500-as: ' + instructions.length + ' instructions, ' + directives.length + ' directives');
}

// ---- import: the ND-500 Reference Manual ------------------------------------------------------------------------------
// The text of each instruction comes from the ND-500 Reference Manual ND-05.009.4 (the Markdown copy in the NDInsight
// repository, Reference-Manuals/ND-05.009.4 EN ND-500 Reference Manual.md). An nd500-as instruction gets the sections
// whose "Assembly notation" table lists its name, so the manual itself says which section is which instruction.
// (nd500x docs/instructions/MANUAL_SECTION_MAPPING.json is not used: it gives sections that do not match the manual,
// e.g. sqrt 12.20 where the manual has 12.4 Square root, ret 13.8 where 13.8 is Call subroutine absolute.)
// Writes the key "manual" into data/asm/nd500-as-table.json and leaves the rest of the table as it is.
const MANUAL500 = 'ND-05.009.4 ND-500 Reference Manual';
// The operation line of a section is kept only when it is a short formula (at most 120 characters, no run of four
// words of plain prose, no layout marks): "<source> -> Rn" is kept, a loop in pseudo code or a sentence is not.
// Everything else the reader looks up in the named section of the manual.
function shortOperation(o) {
    if (!o || o.length > 120 || /&nbsp;/.test(o) || /[a-z]+ [a-z]+ [a-z]+ [a-z]+/.test(o)) return '';
    return o;
}
function importNd500Manual(manualFile) {
    const t = JSON.parse(fs.readFileSync(T500, 'utf8'));
    const all = lines(manualFile);
    const plain = (s) => s.replace(/\\</g, '<').replace(/\\>/g, '>').replace(/\\_/g, '_').replace(/\*\*|`/g, '').replace(/\s+/g, ' ').trim();
    // the headings of the instruction sections (the table of contents at the start has the same lines without a body:
    // a heading counts only when a "Description" label follows before the next heading)
    const heads = [];
    all.forEach((l, i) => {
        const m = /^#+\s*(\d+(?:\.\d+)+)\s+(.*?)\s*$/.exec(l);
        if (m) heads.push({ line: i, section: m[1], title: plain(m[2]) });
    });
    const isSection = /^#+\s*\d+(?:\.\d+)+\s/;
    function body(h) {
        let end = all.length;
        for (let i = h.line + 1; i < all.length; i++) if (isSection.test(all[i])) { end = i; break; }
        return all.slice(h.line + 1, end);
    }
    // "Operation:" and "Description:" as **x:**, `x:` or x: ; the text runs to the next such label
    const label = /^\s*(?:\*\*|`)?\s*(Format|Operation|Description|Trap conditions|Data status bits|Example|Examples|Note|Notes)\s*:?\s*(?:\*\*|`)?\s*:?\s*(.*)$/i;
    // the instruction words of a Format line: the text before the first operand (< or the angle bracket or a back quote)
    const formatWord = (l) => plain(l.replace(/`/g, '<')).split(/[<⟨]/)[0];
    function part(b, name) {
        let on = false;
        const out = [];
        for (const l of b) {
            if (/^\s*```|^## Page \d+|^# ND-500 Reference Manual|^Norsk Data ND-05|^---\s*$|^[A-Z ,]+\s*$/.test(l)) continue;
            const m = label.exec(l.replace(/^#+\s*/, ''));
            if (m) {
                if (on) break;
                if (m[1].toLowerCase() === name) { on = true; if (m[2]) out.push(m[2]); }
                continue;
            }
            if (on) out.push(l);
        }
        // the description ends at the first empty line after its first paragraph, or at a table
        const text = [];
        for (const l of out) {
            if (/^\s*\|/.test(l)) break;
            if (!l.trim()) { if (text.length && name !== 'operation') break; continue; }
            text.push(l);
        }
        return plain(text.join(' '));
    }
    // every instruction section, indexed by the instruction words the manual gives for it:
    //  - the "Assembly notation" column: "BYn +" -> "+", "B :=" -> "b:=", "GO:B" -> "go", "IF >= GO" -> "if>=go", "Fn SQRT" -> "sqrt";
    //    when that cell is only a data type ("BIn"), the first word of the Name column ("AND bit 'and' register" -> "and")
    //  - the Format line(s): "tn AND <operand/r/t>" -> "and", "An:= <operand/w/W>" -> "a1:=" .. "a4:="
    //  - a heading of the form "15.17 CLINIT - Initialize local clock": "clinit"
    const DT = /^(bin|byn|hn|wn|fn|dn|tn|bi|by|h|w|f|d|t)(\s+|$)/;
    const norm = (c) => plain(c).toLowerCase().replace(DT, '').replace(/:[bhwfd]$/, '').replace(/\s+/g, '');
    // "an:=" -> a1:= a2:= a3:= a4:= (n is the register number 1-4 in the manual)
    const expand = (w) => (/^[a-z]+n(:=|=:)$/.test(w) ? [1, 2, 3, 4].map((n) => w.replace(/n(:=|=:)$/, n + '$1')) : [w]);
    const index = {};
    for (const h of heads) {
        const b = body(h);
        const description = part(b, 'description');
        if (!description) continue;
        const words = new Set();
        const put = (w) => { if (w && /[a-z:=+\-*/]/.test(w)) for (const x of expand(w)) words.add(x); };
        let inTable = false;
        for (const l of b) {
            const m = /^\s*\|([^|]*)\|([^|]*)\|/.exec(l);
            if (!m) { inTable = false; continue; }
            const cell = plain(m[1]);
            if (/^(assembly notation|notation|name|entry point)$/i.test(cell)) { inTable = true; continue; }
            if (!inTable || /^-+$/.test(cell) || !cell) continue;
            if (DT.test(cell.toLowerCase()) && !norm(cell)) put(norm(plain(m[2]).split(' ')[0]));
            else put(norm(cell));
        }
        let fmt = false;
        for (const l of b) {
            const m = label.exec(l.replace(/^#+\s*/, ''));
            if (m) { fmt = m[1].toLowerCase() === 'format'; if (fmt && m[2]) put(norm(formatWord(m[2]))); continue; }
            if (fmt && l.trim() && !/^\s*\|/.test(l)) put(norm(formatWord(l.replace(/^\s*-\s*/, ''))));
        }
        const named = /^([A-Z][A-Z0-9]*)\s+-\s/.exec(h.title);
        if (named) words.add(named[1].toLowerCase());
        const e = { section: h.section, title: h.title, operation: shortOperation(part(b, 'operation')), line: h.line + 1 };
        for (const w of words) (index[w] = index[w] || []).push(e);
    }
    const manual = {};
    const notFound = [];
    for (const x of t.instructions) {
        if (manual[x.name]) continue;
        const hit = index[x.name];
        if (hit) manual[x.name] = hit.map((e) => Object.assign({}, e, { source: MANUAL500 + ', section ' + e.section }));
        else notFound.push(x.name);
    }
    t.manual = { source: MANUAL500 + ' (NDInsight Reference-Manuals); an instruction gets the sections whose Assembly notation table lists it', notFound, entries: manual };
    fs.writeFileSync(T500, json(t));
    console.log('ND-500 manual: ' + Object.keys(manual).length + ' instructions with a description; none for: ' + notFound.join(' '));
}

// ---- ND-100: hover data -----------------------------------------------------------------------------------------------
function loadYaml(file) {
    return require('js-yaml').load(fs.readFileSync(file, 'utf8'));
}
// the first line of a YAML text: the short summary. The lines after it (and the drawn <ascii-table> tables) are text
// from the ND manuals, which stays out of this repository (owner order 2026-12-04); the hover names the YAML file,
// and the YAML names the manual and page.
function firstLine(s) {
    return String(s === undefined || s === null ? '' : s).trim().split('\n')[0].trim();
}

// the nd100-as classes whose words are a part of another instruction (nd100-instr.awk: ROPARG ad1 cld ..., SHFTARG rot zin lin,
// SHFTR shr, BSKPARG zro one ..., SKPARG eql geq ..., IDARG pl10 ...); every other class is an instruction of its own
// nd100-as words that nd100-definitions and the ND manuals do not describe, with what is known and where it is written.
// halt (0140200): no ND-100 / ND-110 manual in NDInsight lists the code 140200 (ND-06.014.2A ND-100 Reference Manual,
// ND-06.029.1 ND-110 Instruction Set searched); nd100x gives it a meaning of its own.
const NOT_IN_DEFINITIONS = {
    halt: 'Code 140200 (octal). Not an instruction of the ND-100 manuals: no ND-100 or ND-110 manual lists the code 140200, ' +
        'and nd100-definitions has no instruction for it. The nd100x emulator stops the CPU on it and takes the A register ' +
        'as the exit code of the emulator (nd100x src/cpu/cpu_instr.c, opcode_halt and instruction_add(0140200, ...)). ' +
        'nd100x also names the same code USER0 in its disassembler (src/cpu/cpu_disasm.c). On a real ND-100 its effect is not known.',
};

const MODIFIER_CLASSES =['ROPARG', 'SHFTARG', 'SHFTR', 'BSKPARG', 'SKPARG', 'IDARG'];

function nd100Hover() {
    const table = JSON.parse(fs.readFileSync(T100, 'utf8'));
    const cpu = loadYaml(path.join(defs, 'cpu.yaml')).metadata;
    const out = {};
    const yamlNames = new Set();
    const optionsOf = {}; // enum option name -> [{instr, text}]

    const files = fs.readdirSync(path.join(defs, 'instructions')).filter((f) => f.endsWith('.yaml') && !f.startsWith('_')).sort();
    for (const f of files) {
        const d = loadYaml(path.join(defs, 'instructions', f)).instruction;
        const name = String(d.name).toLowerCase();
        yamlNames.add(name);
        let md = '**' + String(d.name).toUpperCase() + '**' + (d.format ? '  `' + String(d.format).trim() + '`' : '') + '\n\n';
        // the one-line summary and the register-transfer formulas ("(A) <- (A) + argument") of the YAML only; the
        // longer description text of the YAML comes from the ND manuals and is not copied here (owner order
        // 2026-12-04, manual text stays out of this repository): the hover names the manual and page instead
        md += String(d.description).trim().split('\n')[0].trim() + '\n\n';
        const formulas = String(d.detailed_description || '').split('\n').filter((l) => /^    \S/.test(l) && /<-/.test(l));
        if (formulas.length) md += formulas.map((l) => '    ' + l.trim()).join('\n') + '\n\n';
        const facts = [];
        if (d.opcode) facts.push('opcode ' + String(d.opcode).trim() + ' (octal)');
        if (d.category) facts.push(String(d.category).trim());
        if (d.privilege) facts.push(String(d.privilege).trim());
        if (d.flags_affected && d.flags_affected.length) facts.push('flags: ' + d.flags_affected.join(' '));
        if (facts.length) md += facts.join(' · ') + '\n\n';
        for (const op of d.operands || []) {
            if (!op || op.type !== 'enum' || !op.enum) continue;
            for (const e of op.enum) {
                const k = String(e.name).toLowerCase();
                (optionsOf[k] = optionsOf[k] || []).push({ instr: String(d.name).toUpperCase(), op: op.name, text: e.description || '', value: e.value });
            }
        }
        if (d.examples && d.examples.length) {
            md += 'Examples: ' + d.examples.map((x) => '`' + String(x.code).trim() + '`').join(', ') + '\n\n';
        }
        const refs = (d.manual_refs || []).filter((r) => r && r.manual).map((r) => r.manual + (r.page ? ' page ' + r.page : ''));
        if (refs.length) md += 'Described in ' + refs.join(', ') + '\n\n';
        md += '_From nd100-definitions, specs/instructions/' + f + '_';
        out[name] = { kind: 'instruction', full: true, md };
    }
    // the operand options of the instruction classes in cpu.yaml (shift types and the like)
    for (const c of cpu.instruction_classes || []) {
        for (const op of c.operands || []) {
            if (!op || op.type !== 'enum' || !op.enum) continue;
            for (const e of op.enum) {
                const k = String(e.name).toLowerCase();
                (optionsOf[k] = optionsOf[k] || []).push({ instr: 'class ' + c.name, op: op.name, text: e.description || '', value: e.value });
            }
        }
    }
    // the one-bit fields of the instruction classes in cpu.yaml (type flag: ADC AD1 CM1 CM2 CLD of the register
    // instructions; type assembler_flag: SHR of the shift instructions). nd100-as has these as words of their own.
    const fieldsOf = {};
    for (const c of cpu.instruction_classes || []) {
        for (const op of c.operands || []) {
            if (!op || (op.type !== 'flag' && op.type !== 'assembler_flag') || !op.name) continue;
            const k = String(op.name).toLowerCase();
            (fieldsOf[k] = fieldsOf[k] || []).push({ cls: c.name, bits: op.bits, text: String(op.description || '').trim().replace(/\s+/g, ' ') });
        }
    }
    const regByCode = {};
    for (const r of cpu.registers || []) if (r.code !== undefined) regByCode[r.code] = r;
    const internal = {};
    for (const f of fs.readdirSync(path.join(defs, 'internalregisters')).filter((x) => x.endsWith('.yaml'))) {
        const d = loadYaml(path.join(defs, 'internalregisters', f));
        if (d && d.register && d.register.name) internal[String(d.register.name).toLowerCase()] = { d: d.register, file: f };
    }

    for (const w of table.words) {
        const k = w.word.toLowerCase();
        if (out[k]) { out[k].table = w.source; continue; }
        let md = '**' + k + '**  nd100-as ' + w.class + ' word, value ' + w.value + ' (octal)\n\n';
        let full = false;
        if (w.class === 'ROPSREG' || w.class === 'ROPDREG') {
            // the register field of a register instruction: source in bits 5-3, destination in bits 2-0
            const v = parseInt(w.value, 8);
            const code = w.class === 'ROPSREG' ? (v >> 3) & 7 : v & 7;
            const r = regByCode[code];
            if (r) {
                md += (w.class === 'ROPSREG' ? 'Source' : 'Destination') + ' register ' + r.name + ': ' + firstLine(r.description) + ' (register code ' + code + ')\n\n';
                md += '_Register from nd100-definitions specs/cpu.yaml; word from ' + w.source + '_';
                full = true;
            }
        } else if (w.class === 'TRREG' && internal[k]) {
            const r = internal[k];
            md += 'Internal register for TRA / TRR / MST / MCL, number ' + w.value + ' (octal).\n\n' + firstLine(r.d.description) + '\n\n';
            md += '_From nd100-definitions specs/internalregisters/' + r.file + '; word from ' + w.source + '_';
            full = true;
        } else if (optionsOf[k]) {
            md += optionsOf[k].map((o) => '- ' + o.instr + ' ' + o.op + ' = ' + o.value + ': ' + String(o.text).trim()).join('\n') + '\n\n';
            md += '_From nd100-definitions (the enum of the instruction operand); word from ' + w.source + '_';
            full = true;
        } else if (fieldsOf[k]) {
            md += fieldsOf[k].map((f) => '- ' + f.cls + ', bit ' + f.bits + ': ' + f.text).join('\n') + '\n\n';
            md += '_From nd100-definitions specs/cpu.yaml (the instruction class field ' + k.toUpperCase() + '); word from ' + w.source + '_';
            full = true;
        } else if (NOT_IN_DEFINITIONS[k]) {
            md += NOT_IN_DEFINITIONS[k] + '\n\n_Word from ' + w.source + '_';
            full = true;
        }
        if (!full) md += '_No description in nd100-definitions. Word from ' + w.source + '_';
        out[k] = { kind: w.class === 'ROPSREG' || w.class === 'ROPDREG' || w.class === 'TRREG' ? 'register' : (MODIFIER_CLASSES.includes(w.class) ? 'modifier' : 'instruction'), full, md, table: w.source };
    }
    for (const d of table.directives) {
        out[d.word] = { kind: 'directive', full: false, md: '**' + d.word + '**  nd100-as directive\n\n_No description in the sources. From ' + d.source + '_' };
    }
    return { out, yamlNames, table };
}

// ---- ND-100: grammar --------------------------------------------------------------------------------------------------
function alt(words) {
    return words.slice().sort((a, b) => b.length - a.length || (a < b ? -1 : 1)).map(reEscape).join('|');
}
function nd100Grammar(h) {
    const instr = [], mods = [], regs = [];
    for (const [k, v] of Object.entries(h.out)) {
        if (v.kind === 'instruction') instr.push(k);
        else if (v.kind === 'modifier') mods.push(k);
        else if (v.kind === 'register') regs.push(k);
    }
    instr.sort(); mods.sort(); regs.sort();
    return {
        $schema: 'https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json',
        name: 'ND-100 assembly (nd100-as)',
        scopeName: 'source.nd100asm',
        comment: 'MADE BY scripts/gen-asm.js - do not edit. Words: the nd100-as table (data/asm/nd100-as-table.json) and nd100-definitions. Lexer rules from nd100-as aslex.l: # and // start a comment, ; ends a statement like a new line, NAME: is a label.',
        patterns: [{ include: '#comment' }, { comment: 'nd100-as aslex.l and nd500-as lex.l: ; ends a statement', name: 'punctuation.terminator.statement.asm', match: ';' }, { include: '#statement' }],
        repository: {
            comment: { patterns: [{ name: 'comment.line.number-sign.nd100asm', match: '#.*$' }, { name: 'comment.line.double-slash.nd100asm', match: '//.*$' }] },
            string: { name: 'string.quoted.double.nd100asm', begin: '"', end: '"', patterns: [{ name: 'constant.character.escape.nd100asm', match: '\\\\.' }] },
            statement: {
                comment: 'A statement: labels, then a directive or an instruction word, then operands up to ; # // or the line end.',
                begin: '(?=\\S)',
                end: '(?=;|#|//|$)',
                patterns: [
                    { match: '([.]?[A-Za-z_][A-Za-z0-9_]*|"[^"]+")(:)', captures: { 1: { name: 'entity.name.function.label.nd100asm' }, 2: { name: 'punctuation.separator.nd100asm' } } },
                    { begin: '(?<![A-Za-z0-9_.])(\\.[A-Za-z][A-Za-z0-9_]*)\\b', beginCaptures: { 1: { name: 'keyword.control.directive.nd100asm' } }, end: '(?=;|#|//|$)', patterns: [{ include: '#operand' }] },
                    {
                        begin: '(?i)(?<![A-Za-z0-9_.])(' + alt(instr) + ')(?![A-Za-z0-9_.$])',
                        beginCaptures: { 1: { name: 'keyword.other.instruction.nd100asm' } },
                        end: '(?=;|#|//|$)',
                        patterns: [{ include: '#operand' }],
                    },
                    {
                        comment: 'a word in the place of the instruction that nd100-as does not know',
                        begin: '(?<![A-Za-z0-9_.])([A-Za-z][A-Za-z0-9_]*)\\b',
                        beginCaptures: { 1: { name: 'invalid.illegal.unknown-word.nd100asm' } },
                        end: '(?=;|#|//|$)',
                        patterns: [{ include: '#operand' }],
                    },
                ],
            },
            operand: {
                patterns: [
                    { include: '#string' },
                    { comment: 'Register fields and internal registers (nd100-as ROPSREG, ROPDREG, TRREG).', name: 'storage.modifier.register.nd100asm', match: '(?i)(?<![A-Za-z0-9_.$])(' + alt(regs) + ')(?![A-Za-z0-9_.$])' },
                    { comment: 'The modifier words of the register, shift, skip and bit instructions (nd100-as *ARG classes).', name: 'support.constant.modifier.nd100asm', match: '(?i)(?<![A-Za-z0-9_.$])(' + alt(mods) + ')(?![A-Za-z0-9_.$])' },
                    { comment: 'A word used as an instruction inside [ ] (a literal) or as an operand.', name: 'keyword.other.instruction.nd100asm', match: '(?i)(?<![A-Za-z0-9_.$])(' + alt(instr) + ')(?![A-Za-z0-9_.$])' },
                    { name: 'keyword.control.directive.nd100asm', match: '(?<![A-Za-z0-9_.])\\.[A-Za-z][A-Za-z0-9_]*\\b' },
                    { comment: 'The base of an address: ,b and ,x; a lone i means indirect.', match: '(,)\\s*([bx])\\b', captures: { 1: { name: 'punctuation.separator.nd100asm' }, 2: { name: 'storage.modifier.register.nd100asm' } } },
                    { name: 'storage.modifier.indirect.nd100asm', match: '(?<![A-Za-z0-9_.$])i(?![A-Za-z0-9_.$])' },
                    { comment: 'Numbers as aslex.l reads them: 0x hex, 0 octal, 0b binary, decimal, a quoted character.', name: 'constant.numeric.nd100asm', match: "(?<![A-Za-z0-9_.$])(0[xX][0-9A-Fa-f]+|0[bB][01]+|[0-9]+|'(\\\\.|[^\\\\'])'?)" },
                    { name: 'keyword.operator.nd100asm', match: '<<|>>|[-+*/()\\[\\]&|^~!%,]' },
                    { name: 'variable.other.symbol.nd100asm', match: '[.]?[A-Za-z_][A-Za-z0-9_]*' },
                ],
            },
        },
    };
}

// ---- ND-500: hover data -----------------------------------------------------------------------------------------------
const DTS = { D_BI: 'bi', D_BY: 'by', D_H: 'h', D_W: 'w', D_F: 'f', D_D: 'd' };

// "if>=go" -> the parts the lexer reads: if, the condition, go (lex.l <if_sc>); "a1:=" -> register a1 and :=
function splitName(n) {
    let m = /^if(.*?)(go|ret)$/.exec(n);
    if (m) return { group: 'if', cond: m[1], end: m[2] };
    m = /^(.+?)(:=|=:)$/.exec(n);
    if (m) return { group: 'reg', reg: m[1], op: m[2] };
    return { group: 'plain' };
}

function nd500Hover() {
    const t = JSON.parse(fs.readFileSync(T500, 'utf8'));
    const def = t.defines;
    const templ = (o) => o.parts.map((p) => (def[p] ? def[p].text : p)).join(' + ');
    const form = (x) => {
        const dts = x.prefixes.filter((p) => DTS[p]).map((p) => DTS[p]);
        const rn = x.prefixes.includes('R_N');
        const pre = dts.length ? '[' + dts.join('|') + (rn ? '<register 1-4>' : '') + '] ' : '';
        const sp = splitName(x.name);
        const name = sp.group === 'if' ? 'if ' + (sp.cond || '<condition>') + ' ' + sp.end : x.name;
        return '`' + pre + name + (x.operands.length ? ' ' + x.operands.map((_, i) => 'op' + (i + 1)).join(',') : '') + '`' +
            (x.operands.length ? '\n' + x.operands.map((o, i) => '  - op' + (i + 1) + ': ' + templ(o)).join('\n') : '') +
            '\n  _(' + x.source + ')_';
    };
    const cls = (n) => {
        const c = t.nd500x.classes[n];
        return c ? 'nd500x class ' + c.class + ', ' + c.opcodes.length + ' opcode' + (c.opcodes.length === 1 ? '' : 's') + ' (' + t.nd500x.source + ')' : '';
    };
    const groups = {};
    // the text of the ND-500 Reference Manual (data/asm/nd500-as-table.json "manual", read by --import-nd500-manual):
    // each section once per word, before the nd500-as forms
    const manual = (t.manual && t.manual.entries) || {};
    const add = (key, kind, line, name) => {
        const g = groups[key] || (groups[key] = { kind, lines: [], sections: [] });
        if (!g.lines.includes(line)) g.lines.push(line);
        for (const e of manual[name] || []) if (!g.sections.some((x) => x.section === e.section)) g.sections.push(e);
    };
    const section = (e) => '**' + e.section + ' ' + e.title + '**' + (e.operation ? '\n\nOperation: ' + e.operation : '') +
        '\n\n_Described in ' + e.source + '_';
    for (const x of t.instructions) {
        const sp = splitName(x.name);
        const entry = form(x) + (cls(x.name) ? '\n  ' + cls(x.name) : '');
        if (sp.group === 'if') {
            add('if', 'condition', entry, x.name);
            add(sp.end, 'condition', entry, x.name);
        } else if (sp.group === 'reg') {
            add(sp.reg, 'register', entry, x.name);
            add(sp.op, 'operator', entry, x.name);
        } else {
            add(x.name, /^[-+*/]$/.test(x.name) ? 'operator' : 'instruction', entry, x.name);
        }
    }
    const out = {};
    for (const [k, g] of Object.entries(groups)) {
        const full = g.sections.length > 0;
        out[k] = {
            kind: g.kind,
            full,
            md: '**' + k + '**  nd500-as\n\n' + (full ? g.sections.map(section).join('\n\n') + '\n\nForms nd500-as accepts:\n\n' : '') + g.lines.join('\n\n') +
                (full ? '' : '\n\n_No description found in the sources (no section of ' + MANUAL500 + ' lists this word); the forms are what nd500-as accepts._'),
        };
    }
    for (const [p, w] of Object.entries(DTS)) {
        const d = def[p];
        out[w] = { kind: 'datatype', full: true, md: '**' + w + '**  data type of the instruction: ' + d.text + '. A register number after it (' + w + '1) names the register.\n\n_From ' + d.source + '_' };
    }
    for (const d of t.directives) {
        out[d.word] = { kind: 'directive', full: false, md: '**' + d.word + '**  nd500-as directive\n\n_No description in the sources. From ' + d.source + '_' };
    }
    return { out, t };
}

function nd500Grammar(h) {
    const instr = [], regs = [], ops = [];
    for (const [k, v] of Object.entries(h.out)) {
        if (v.kind === 'instruction') instr.push(k);
        else if (v.kind === 'register') regs.push(k);
    }
    const conds = new Set();
    for (const x of h.t.instructions) { const s = splitName(x.name); if (s.group === 'if' && s.cond) conds.add(s.cond); }
    // lex.l <if_sc>: z -z s -s k -k st -st c -c are other spellings of the conditions
    for (const c of ['z', '-z', 's', '-s', 'c', '-c', 'k', '-k', 'st', '-st']) conds.add(c);
    const dt = '(bi|by|h|w|f|d)';
    return {
        $schema: 'https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json',
        name: 'ND-500 assembly (nd500-as)',
        scopeName: 'source.nd500asm',
        comment: 'MADE BY scripts/gen-asm.js - do not edit. Words: the nd500-as tables (data/asm/nd500-as-table.json). Statement form from nd500-as parse.y _instruction: [data type [register number]] instruction operands, or if <condition> go/ret. Comments: # to the line end and /* */ (lex.l).',
        patterns: [{ include: '#comment' }, { comment: 'nd100-as aslex.l and nd500-as lex.l: ; ends a statement', name: 'punctuation.terminator.statement.asm', match: ';' }, { include: '#statement' }],
        repository: {
            comment: { patterns: [{ name: 'comment.line.number-sign.nd500asm', match: '#.*$' }, { name: 'comment.block.nd500asm', begin: '/\\*', end: '\\*/' }] },
            string: { name: 'string.quoted.double.nd500asm', begin: '"', end: '"', patterns: [{ name: 'constant.character.escape.nd500asm', match: '\\\\.' }] },
            statement: {
                begin: '(?=\\S)',
                end: '(?=;|#|/\\*|$)',
                patterns: [
                    { comment: 'NAME: is a label unless the letter after : is a size (lex.l {ID}":"/([^sbhfwd=])).', match: '([A-Za-z_.$][A-Za-z0-9_.$]*)(:)(?![sbhfwd=])', captures: { 1: { name: 'entity.name.function.label.nd500asm' }, 2: { name: 'punctuation.separator.nd500asm' } } },
                    { begin: '(?<![A-Za-z0-9_.])(\\.[A-Za-z][A-Za-z0-9_]*)\\b', beginCaptures: { 1: { name: 'keyword.control.directive.nd500asm' } }, end: '(?=;|#|$)', patterns: [{ include: '#operand' }] },
                    {
                        comment: 'if <condition> go / ret',
                        begin: '\\b(if)\\s+(' + alt([...conds]) + ')\\s*(go|ret)\\b',
                        beginCaptures: { 1: { name: 'keyword.control.condition.nd500asm' }, 2: { name: 'keyword.control.condition.nd500asm' }, 3: { name: 'keyword.control.condition.nd500asm' } },
                        end: '(?=;|#|$)', patterns: [{ include: '#operand' }],
                    },
                    {
                        comment: 'data type, register number, then the instruction (or := =: + - * /)',
                        begin: '\\b' + dt + '([1-4])?\\s+(' + alt(instr) + '|:=|=:|[-+*/])(?![A-Za-z0-9_])',
                        beginCaptures: { 1: { name: 'storage.type.nd500asm' }, 2: { name: 'storage.modifier.register.nd500asm' }, 3: { name: 'keyword.other.instruction.nd500asm' } },
                        end: '(?=;|#|$)', patterns: [{ include: '#operand' }],
                    },
                    {
                        comment: 'a register load or store: r := , b =: , st1 := ...',
                        begin: '(?<![A-Za-z0-9_.])(' + alt(regs) + ')\\s*(:=|=:)',
                        beginCaptures: { 1: { name: 'storage.modifier.register.nd500asm' }, 2: { name: 'keyword.operator.nd500asm' } },
                        end: '(?=;|#|$)', patterns: [{ include: '#operand' }],
                    },
                    {
                        comment: 'an instruction without a data type',
                        begin: '(?<![A-Za-z0-9_.])(' + alt(instr) + ')(?![A-Za-z0-9_])',
                        beginCaptures: { 1: { name: 'keyword.other.instruction.nd500asm' } },
                        end: '(?=;|#|$)', patterns: [{ include: '#operand' }],
                    },
                    {
                        comment: 'a word in the place of the instruction that nd500-as does not know',
                        begin: '(?<![A-Za-z0-9_.])([A-Za-z_][A-Za-z0-9_]*)',
                        beginCaptures: { 1: { name: 'invalid.illegal.unknown-word.nd500asm' } },
                        end: '(?=;|#|$)', patterns: [{ include: '#operand' }],
                    },
                ],
            },
            operand: {
                patterns: [
                    { include: '#string' },
                    { comment: 'b. local, r. record, r1. - r4. pre-indexed (lex.l)', match: '(?<![A-Za-z0-9_])(b|r[1-4]?)(\\.)', captures: { 1: { name: 'storage.modifier.register.nd500asm' }, 2: { name: 'punctuation.separator.nd500asm' } } },
                    { comment: 'r1 - r4 as an operand or a post index (lex.l R1234)', name: 'storage.modifier.register.nd500asm', match: '(?<![A-Za-z0-9_.])r[1-4](?![A-Za-z0-9_.])' },
                    { comment: 'alt ind addr desc and the fixed offsets prevb reta sp aux narg (lex.l)', name: 'support.constant.word.nd500asm', match: '(?<![A-Za-z0-9_.])(alt|ind|addr|desc|prevb|reta|sp|aux|narg)(?![A-Za-z0-9_.])' },
                    { comment: 'a size after an operand (lex.l :s :b :h :w :f :d)', name: 'storage.type.size.nd500asm', match: ':[sbhwfd](?![A-Za-z0-9_])' },
                    { comment: 'numbers as lex.l reads them; $ marks a constant operand', name: 'constant.numeric.nd500asm', match: "\\$|(?<![A-Za-z0-9_])(0[xX][0-9A-Fa-f]+|[0-9]+\\.[0-9]*|[0-9]+|'.)" },
                    { name: 'keyword.operator.nd500asm', match: ':=|=:|<<|>>|[-+*/%&|^!~,;()=]' },
                    { name: 'variable.other.symbol.nd500asm', match: '[A-Za-z_.$][A-Za-z0-9_.$]*' },
                ],
            },
        },
    };
}

// ---- main -------------------------------------------------------------------------------------------------------------
function outputs() {
    const h1 = nd100Hover();
    const h5 = nd500Hover();
    return {
        [path.join(ext, 'syntaxes', 'nd100asm.tmLanguage.json')]: json(nd100Grammar(h1)),
        [path.join(ext, 'syntaxes', 'nd500asm.tmLanguage.json')]: json(nd500Grammar(h5)),
        [path.join(dataDir, 'nd100-hover.json')]: json({ comment: 'MADE BY scripts/gen-asm.js - do not edit.', words: h1.out }),
        [path.join(dataDir, 'nd500-hover.json')]: json({ comment: 'MADE BY scripts/gen-asm.js - do not edit.', words: h5.out }),
    };
}

if (arg('--import-nd100as')) {
    importNd100as(arg('--import-nd100as'));
} else if (arg('--import-nd500-manual')) {
    importNd500Manual(arg('--import-nd500-manual'));
} else if (arg('--import-nd500as')) {
    importNd500as(arg('--import-nd500as'), arg('--nd500x'));
} else {
    if (!fs.existsSync(path.join(defs, 'cpu.yaml'))) {
        console.log('external/nd100-definitions is missing: git submodule update --init external/nd100-definitions');
        process.exit(2);
    }
    const files = outputs();
    let stale = 0;
    for (const [f, content] of Object.entries(files)) {
        if (process.argv.includes('--check')) {
            const now = fs.existsSync(f) ? fs.readFileSync(f, 'utf8').replace(/\r\n/g, '\n') : '';
            if (now !== content) { stale++; console.log('not what gen-asm.js makes: ' + path.relative(ext, f)); }
        } else {
            fs.writeFileSync(f, content);
        }
    }
    process.exit(stale ? 1 : 0);
}
