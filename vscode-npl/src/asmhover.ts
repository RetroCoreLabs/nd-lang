// asmhover.ts - the hover of the two assembly languages, nd100asm (nd100-as) and nd500asm (nd500-as).
//
// The text is in data/asm/nd100-hover.json and data/asm/nd500-hover.json, made by scripts/gen-asm.js from
// nd100-definitions (the ND-100 instruction descriptions) and from the tables of the two assemblers. This file only
// finds the word under the cursor and looks it up.

export type AsmLanguage = 'nd100asm' | 'nd500asm';

export interface AsmWord {
    kind: string;
    full: boolean;
    md: string;
}
export type AsmWords = Record<string, AsmWord>;

export interface AsmHit {
    markdown: string;
    start: number;
    end: number;
}

// Reads one hover file; a missing or broken file gives no words (the hover then says nothing, it does not fail).
export function loadAsmWords(readText: () => string | undefined): AsmWords {
    try {
        const t = readText();
        if (t === undefined) return {};
        const words = JSON.parse(t).words;
        return words !== null && typeof words === 'object' ? words : {};
    } catch {
        return {};
    }
}

// The characters of a word: nd100-as aslex.l MYID ("."? letter (letter|digit)*); nd500-as lex.l {ID} and the
// directives the same way.
const WORD = /[A-Za-z0-9_.$]/;

export function asmHoverFor(line: string, ch: number, language: AsmLanguage, words: AsmWords): AsmHit | undefined {
    if (language === 'nd500asm') {
        // := =: are words of their own in nd500-as (lex.l LOAD and STORE)
        for (const op of [':=', '=:']) {
            for (let s = Math.max(0, ch - 1); s <= ch && s + 2 <= line.length; s++) {
                if (line.substr(s, 2) === op && words[op]) return { markdown: words[op].md, start: s, end: s + 2 };
            }
        }
    }
    let start = ch;
    let end = ch;
    while (start > 0 && WORD.test(line[start - 1])) start--;
    while (end < line.length && WORD.test(line[end])) end++;
    if (start === end) {
        // a one-character operator word: nd500-as + - * / as instructions (instrtab.h)
        const c = line[ch];
        if (language === 'nd500asm' && c !== undefined && '+-*/'.includes(c) && words[c]) return { markdown: words[c].md, start: ch, end: ch + 1 };
        return undefined;
    }
    let word = line.slice(start, end);
    // a trailing . belongs to the operand (b.20, r1.4), not to the word
    while (word.endsWith('.') && word.length > 1) {
        word = word.slice(0, -1);
        end--;
    }
    let key = language === 'nd100asm' ? word.toLowerCase() : word;
    if (words[key]) return { markdown: words[key].md, start, end };
    // nd500-as: w1, by2 ... are the data type and a register number (parse.y _instruction: DTS INTNUM)
    if (language === 'nd500asm') {
        const m = /^(bi|by|h|w|f|d)([1-4])$/.exec(word);
        if (m && words[m[1]]) return { markdown: words[m[1]].md, start, end };
        key = word.toLowerCase();
        if (words[key]) return { markdown: words[key].md, start, end };
    }
    return undefined;
}
