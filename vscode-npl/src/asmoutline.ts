// asmoutline.ts - the outline (document symbols) of the two assembly languages, nd100asm (nd100-as) and nd500asm
// (nd500-as): every label of the file, in order.
//
// The lexer rules are the ones the grammars use (scripts/gen-asm.js):
//  - nd100-as aslex.l: # and // start a comment to the line end, ; ends a statement like a new line,
//    NAME: is a label, NAME = "."? letter (letter|digit|_)*, or a quoted name "..." followed by :
//  - nd500-as lex.l: # starts a comment to the line end, /* */ is a comment (it may span lines), ; ends a statement,
//    {ID}: is a label unless the character after : is a size letter or = (lex.l {ID}":"/([^sbhfwd=])),
//    {ID} = [A-Za-z_.$][A-Za-z0-9_.$]*
// A label is only looked for at the start of a statement (labels may follow each other: "a: b: nop").

import { AsmLanguage } from './asmhover';

export interface AsmLabel {
    name: string;
    line: number; // 0-based line of the label
    start: number; // column of the first character of the name
    end: number; // column after the name (the : is not part of it)
    lastLine: number; // the last line that belongs to the label: the line before the next label, or the last line
}

const NAME100 = /^(?:([.]?[A-Za-z_][A-Za-z0-9_]*)|"([^"]+)")(:)/;
const NAME500 = /^([A-Za-z_.$][A-Za-z0-9_.$]*)(:)(?![sbhfwd=])/;

export function asmLabels(text: string, language: AsmLanguage): AsmLabel[] {
    const lines = text.replace(/\r/g, '').split('\n');
    const out: AsmLabel[] = [];
    let inBlock = false; // nd500-as /* */ still open from an earlier line
    for (let n = 0; n < lines.length; n++) {
        const l = lines[n];
        let i = 0;
        let atStart = true; // at the start of a statement
        while (i < l.length) {
            if (inBlock) {
                const e = l.indexOf('*/', i);
                if (e < 0) { i = l.length; break; }
                i = e + 2;
                inBlock = false;
                continue;
            }
            const c = l[i];
            if (c === ' ' || c === '\t') { i++; continue; }
            if (c === '#') break;
            if (language === 'nd100asm' && l.startsWith('//', i)) break;
            if (language === 'nd500asm' && l.startsWith('/*', i)) { inBlock = true; i += 2; continue; }
            if (c === ';') { atStart = true; i++; continue; }
            if (atStart) {
                const rest = l.slice(i);
                const m = language === 'nd100asm' ? NAME100.exec(rest) : NAME500.exec(rest);
                if (m) {
                    const quoted = language === 'nd100asm' && m[1] === undefined;
                    const name = quoted ? m[2] : m[1];
                    const start = quoted ? i + 1 : i;
                    out.push({ name, line: n, start, end: start + name.length, lastLine: n });
                    i += m[0].length;
                    continue; // another label may follow
                }
                atStart = false;
            }
            // the rest of the statement: skip a quoted string whole (it may hold ; # : as text)
            if (c === '"') {
                const e = l.indexOf('"', i + 1);
                i = e < 0 ? l.length : e + 1;
                continue;
            }
            if (c === "'") { i += 2; continue; }
            i++;
        }
    }
    for (let k = 0; k < out.length; k++) {
        out[k].lastLine = k + 1 < out.length ? Math.max(out[k].line, out[k + 1].line - 1) : lines.length - 1;
    }
    return out;
}
