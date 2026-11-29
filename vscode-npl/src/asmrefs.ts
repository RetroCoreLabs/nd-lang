// asmrefs.ts - go to definition, find references and rename for the labels of the two assembly languages, nd100asm
// (nd100-as) and nd500asm (nd500-as), inside one file.
//
// A label is what asmoutline.ts finds (the lexer rules of nd100-as aslex.l and nd500-as lex.l). A use is every name
// token outside comments and strings that is spelt like a label of the file, the label itself included. The name rules:
//  - nd100-as: "."? letter (letter|digit|_)*  (aslex.l); a number (a digit and what follows it) is no name
//  - nd500-as: [A-Za-z_.$][A-Za-z0-9_.$]*     (lex.l {ID})
// Comments: # (both), // (nd100-as) and /* */ (nd500-as, over lines). A string "..." is skipped whole, a character
// constant 'c' is two characters, as in asmoutline.ts.
// Limit: a quoted ND-100 label ("q r":) is found as a label but its uses are not looked for (a quoted name and a string
// cannot be told apart by the lexer rules alone). Names in another file (.globl) are not looked for.

import { AsmLanguage } from './asmhover';
import { asmLabels } from './asmoutline';

export interface AsmUse {
    name: string;
    line: number; // 0-based
    start: number; // column of the first character
    end: number; // column after the name
}

const ID100 = /[.]?[A-Za-z_][A-Za-z0-9_]*/y;
const ID500 = /[A-Za-z_.$][A-Za-z0-9_.$]*/y;

// Every name token of the file, in order (labels and operands alike).
export function asmNames(text: string, language: AsmLanguage): AsmUse[] {
    const lines = text.replace(/\r/g, '').split('\n');
    const out: AsmUse[] = [];
    const id = language === 'nd100asm' ? ID100 : ID500;
    let inBlock = false;
    for (let n = 0; n < lines.length; n++) {
        const l = lines[n];
        let i = 0;
        while (i < l.length) {
            if (inBlock) {
                const e = l.indexOf('*/', i);
                if (e < 0) { i = l.length; break; }
                i = e + 2;
                inBlock = false;
                continue;
            }
            const c = l[i];
            if (c === '#') break;
            if (language === 'nd100asm' && l.startsWith('//', i)) break;
            if (language === 'nd500asm' && l.startsWith('/*', i)) { inBlock = true; i += 2; continue; }
            if (c === '"') {
                const e = l.indexOf('"', i + 1);
                i = e < 0 ? l.length : e + 1;
                continue;
            }
            if (c === "'") { i += 2; continue; }
            if (c >= '0' && c <= '9') {
                // a number with what follows it (0x26, 044B): no name starts inside it
                i++;
                while (i < l.length && /[A-Za-z0-9_]/.test(l[i])) i++;
                continue;
            }
            id.lastIndex = i;
            const m = id.exec(l);
            if (m) {
                out.push({ name: m[0], line: n, start: i, end: i + m[0].length });
                i += m[0].length;
                continue;
            }
            i++;
        }
    }
    return out;
}

// The name token at (line, ch), or undefined.
export function asmNameAt(text: string, language: AsmLanguage, line: number, ch: number): AsmUse | undefined {
    return asmNames(text, language).find((u) => u.line === line && u.start <= ch && ch <= u.end);
}

// Every use of the label `name` in the file (the label itself first among them, in file order). Empty when the file has
// no such label.
export function asmUses(text: string, language: AsmLanguage, name: string): AsmUse[] {
    if (!asmLabels(text, language).some((a) => a.name === name)) return [];
    return asmNames(text, language).filter((u) => u.name === name);
}

// Where the label `name` is defined, or undefined.
export function asmDefinition(text: string, language: AsmLanguage, name: string): AsmUse | undefined {
    const a = asmLabels(text, language).find((x) => x.name === name);
    return a ? { name, line: a.line, start: a.start, end: a.end } : undefined;
}

// A new name for a label is taken only when it is a name of the language, whole, and no name token of the file is
// spelt like it already (another label, a register, a mnemonic, a name of another file): the uses would mix.
export function asmRenameOk(text: string, language: AsmLanguage, oldName: string, newName: string): boolean {
    const id = language === 'nd100asm' ? /^[.]?[A-Za-z_][A-Za-z0-9_]*$/ : /^[A-Za-z_.$][A-Za-z0-9_.$]*$/;
    if (!id.test(newName)) return false;
    if (!asmLabels(text, language).some((a) => a.name === oldName)) return false;
    return !asmNames(text, language).some((u) => u.name === newName);
}

// ---- completion: the words of the assembler (the hover table: instructions, directives, registers, ...) and the labels of the file

export interface AsmCompletion {
    label: string;
    kind: string; // the kind of the hover table (instruction, directive, register, modifier, operator, condition, datatype) or label
}

export function asmCompletions(text: string, language: AsmLanguage, words: Record<string, { kind: string }>): AsmCompletion[] {
    const out: AsmCompletion[] = [];
    const seen = new Set<string>();
    for (const w of Object.keys(words)) {
        if (seen.has(w)) continue;
        seen.add(w);
        out.push({ label: w, kind: words[w].kind });
    }
    for (const a of asmLabels(text, language)) {
        if (seen.has(a.name)) continue;
        seen.add(a.name);
        out.push({ label: a.name, kind: 'label' });
    }
    return out;
}
