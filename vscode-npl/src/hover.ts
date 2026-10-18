// hover.ts - the text of the hover for MAC text and for the address listing (no VS Code in here, so the tests can use it).
//
// What is looked up, in this order, for the word under the cursor:
//   1. a ) command         ()FILL, )KILL ...)          data/mac-commands.json   (from the MAC manual)
//   2. a built-in symbol   (LDA, SAA, EXIT, COPY ...)  data/mac-symbols.json    (from the ND-100 manual)
//   3. a symbol of the program itself (S, V, ,0001)    found in the text that is open: where it is defined
//   4. a sign of the language (=  *  ;  ,  (  '  %)    data/mac-commands.json "syntax"
// In the address listing the columns have names and the words in octal can be read as a number and as two characters.

export interface Entry {
    summary: string;
    detail?: string;
    source?: string;
    dialect?: string;   // PLANC: both, nd100 or nd500
}

export interface HelpData {
    commands: Record<string, Entry>;
    syntax: Record<string, Entry>;
    symbols: Record<string, Entry>;
    npl: Record<string, Record<string, Entry>>;     // words, registers, operators, commands
    planc: Record<string, Entry>;                   // keywords
}

export const EMPTY_HELP: HelpData = { commands: {}, syntax: {}, symbols: {}, npl: {}, planc: {} };

// Reads the two data files; a missing or broken file gives no entries for it (the hover then says less, it does not fail).
export function loadHelp(readText: (name: string) => string | undefined): HelpData {
    const out: HelpData = { commands: {}, syntax: {}, symbols: {}, npl: {}, planc: {} };
    const commands = parse(readText('mac-commands.json'));
    const symbols = parse(readText('mac-symbols.json'));
    if (commands !== undefined) {
        out.commands = (commands.commands as Record<string, Entry>) ?? {};
        out.syntax = (commands.syntax as Record<string, Entry>) ?? {};
    }
    if (symbols !== undefined) {
        out.symbols = (symbols.symbols as Record<string, Entry>) ?? {};
    }
    const npl = parse(readText('npl-help.json'));
    if (npl !== undefined) out.npl = npl as Record<string, Record<string, Entry>>;
    const planc = parse(readText('planc-help.json'));
    if (planc !== undefined) out.planc = (planc.keywords as Record<string, Entry>) ?? {};
    return out;
}

function parse(text: string | undefined): Record<string, unknown> | undefined {
    if (text === undefined) return undefined;
    try {
        return JSON.parse(text) as Record<string, unknown>;
    } catch {
        return undefined;
    }
}

export function describe(name: string, e: Entry): string {
    let md = '**' + name + '** - ' + e.summary;
    if (e.detail !== undefined && e.detail !== '') md += '\n\n' + e.detail;
    if (e.source !== undefined && e.source !== '') md += '\n\n_' + e.source + '_';
    return md;
}

// The columns of the listing (mac -L): fixed widths, written by asm_list_flush in src/mac/src/mac_stmt.c.
const ROW = /^(\S+:\d+)\s+([0-7]{6})\s\s(.{41}) (.{14}) (.{8}) (.*)$/;
const CONTINUATION = /^\s+([0-7]{6})\s\s(.{41}) (.*)$/;

const COLUMN_HELP: Record<string, string> = {
    source: '**source** - the file and line of the MAC text this row comes from.',
    addr: '**addr** - the memory address (octal) of the first word this line puts in the program.',
    emitted: '**emitted words (octal)** - the words the line puts in memory, in octal, up to six on a row. A longer line goes on in the rows below, with the address of its next word.',
    ascii: '**ascii** - the two characters of each word, high byte first. Shown only for a text string; instructions and numbers have none.',
    label: '**label** - the symbol this line defines (a name for an address or a value).',
    symbol: '**symbol** - the symbol this line defines (a name for an address or a value).',
    statement: '**statement** - the MAC statement of the line, with the mnemonic and its operand in fixed columns.'
};

export type Kind = 'mac' | 'listing';

export interface Hit {
    markdown: string;
    start: number;
    end: number;
}

// The symbols a text defines: NAME, or NAME= at the start of a statement. In a listing: the symbol column with the address of the row.
export function definitions(text: string, kind: Kind): Map<string, { line: number; address?: string }> {
    const out = new Map<string, { line: number; address?: string }>();
    const lines = text.replace(/\r/g, '').split('\n');
    for (let i = 0; i < lines.length; i++) {
        if (kind === 'listing') {
            const m = ROW.exec(lines[i]);
            const name = m !== null ? m[5].trim() : '';
            if (m !== null && name !== '' && !out.has(name.toUpperCase())) out.set(name.toUpperCase(), { line: i, address: m[2] });
        } else {
            const m = /^\s*(,?[A-Za-z0-9]+)\s*[,=]/.exec(lines[i]);
            if (m !== null && !out.has(m[1].toUpperCase())) out.set(m[1].toUpperCase(), { line: i });
        }
    }
    return out;
}

// Is a name in a statement the same symbol as a defined one? MAC keeps the LAST five characters of a name (src/mac/src/mac_symtab.c, sym_norm:
// RBLOAD is BLOAD), so a longer name and a shorter one can be the same symbol.
function same(a: string, b: string): boolean {
    return a === b || a.slice(-5) === b.slice(-5);
}

function findDefinition(defs: Map<string, { line: number; address?: string }>, name: string): { line: number; address?: string } | undefined {
    const key = name.toUpperCase();
    const exact = defs.get(key);
    if (exact !== undefined) return exact;
    for (const [k, v] of defs) {
        if (same(k, key)) return v;
    }
    return undefined;
}

// What the hover says for `line` at column `ch`; `whole` is the text of the whole document (for the symbols of the program).
export function hoverFor(line: string, ch: number, whole: string, kind: Kind, help: HelpData): Hit | undefined {
    const text = line.replace(/\r/g, '');
    if (kind === 'listing') {
        const header = /^source\s+addr\s+emitted words/.test(text);
        if (header) {
            const words: Array<[string, RegExp]> = [['source', /source/g], ['addr', /addr/g], ['emitted', /emitted words \(octal\)/g], ['ascii', /ascii/g], ['label', /label/g], ['symbol', /symbol/g], ['statement', /statement/g]];
            for (const [k, re] of words) {
                for (let m = re.exec(text); m !== null; m = re.exec(text)) {
                    if (ch >= m.index && ch < m.index + m[0].length) return { markdown: COLUMN_HELP[k], start: m.index, end: m.index + m[0].length };
                }
            }
            return undefined;
        }
        const row = ROW.exec(text);
        const cont = row === null ? CONTINUATION.exec(text) : null;
        if (row !== null || cont !== null) {
            const wordsText = row !== null ? row[3] : (cont as RegExpExecArray)[2];
            const wordsStart = row !== null ? text.indexOf(row[2], row[1].length) + 8 : text.search(/[0-7]{6}/) + 8;
            if (ch >= wordsStart && ch < wordsStart + wordsText.length) {
                const w = /[0-7]{6}/g;
                for (let x = w.exec(wordsText); x !== null; x = w.exec(wordsText)) {
                    const a = wordsStart + x.index;
                    if (ch >= a && ch < a + 6) return { markdown: wordMarkdown(parseInt(x[0], 8)), start: a, end: a + 6 };
                }
                return undefined;
            }
            if (row !== null) {
                const addrStart = text.indexOf(row[2], row[1].length);
                if (ch >= addrStart && ch < addrStart + 6) {
                    return { markdown: '**' + row[2] + '** - the address (octal) of the first word of this line: decimal ' + parseInt(row[2], 8) + '.', start: addrStart, end: addrStart + 6 };
                }
                const statementStart = text.length - row[6].length;
                const labelStart = statementStart - 9;
                if (ch >= labelStart && ch < statementStart - 1) {
                    const name = row[5].trim();
                    return name === '' ? undefined : symbolHit(name, labelStart, labelStart + row[5].length, whole, kind, help);
                }
                if (ch >= statementStart) return statementHit(text, ch, statementStart, whole, kind, help);
            }
        }
        return undefined;
    }
    return statementHit(text, ch, 0, whole, kind, help);
}

// ---- NPL and PLANC source ------------------------------------------------------------------------------------------------------------

// The text of a line before a % comment starts (both languages write comments after %).
function codePart(text: string): number {
    const i = text.indexOf('%');
    return i < 0 ? text.length : i;
}

// NPL keeps five letters of a word: INTEG is INTEGER (the grammar of the compiler lists the short form).
function nplLookup(group: Record<string, Entry> | undefined, word: string): { key: string; entry: Entry } | undefined {
    if (group === undefined) return undefined;
    const up = word.toUpperCase();
    if (group[up] !== undefined) return { key: up, entry: group[up] };
    if (up.length >= 5) {
        for (const k of Object.keys(group)) {
            if (k.length >= 5 && k.slice(0, 5) === up.slice(0, 5)) return { key: k, entry: group[k] };
        }
    }
    return undefined;
}

// Hover in NPL source: keywords, registers, operators and the @ commands. The names of the program are answered by the language server.
export function hoverNpl(line: string, ch: number, help: HelpData): Hit | undefined {
    const text = line.replace(/\r/g, '');
    if (ch >= codePart(text)) return undefined;
    const re = /@[A-Za-z]+|[A-Za-z][A-Za-z0-9]*/g;
    for (let m = re.exec(text); m !== null; m = re.exec(text)) {
        if (ch < m.index || ch >= m.index + m[0].length) continue;
        const w = m[0];
        const cmd = w.startsWith('@') ? nplLookup(help.npl.commands, w) : undefined;
        if (cmd !== undefined) return { markdown: describe('@' + cmd.key.replace(/^@/, ''), cmd.entry), start: m.index, end: m.index + w.length };
        const reg = nplLookup(help.npl.registers, w);
        if (reg !== undefined && w.toUpperCase() === reg.key) return { markdown: describe(reg.key, reg.entry), start: m.index, end: m.index + w.length };
        const word = nplLookup(help.npl.words, w);
        if (word !== undefined) return { markdown: describe(word.key, word.entry), start: m.index, end: m.index + w.length };
        return undefined;
    }
    // an operator: the longest one that covers the cursor
    const ops = Object.keys(help.npl.operators ?? {}).sort((a, b) => b.length - a.length);
    for (const op of ops) {
        for (let from = Math.max(0, ch - op.length + 1); from <= ch; from++) {
            if (text.startsWith(op, from) && from + op.length > ch) {
                return { markdown: describe(op, help.npl.operators[op]), start: from, end: from + op.length };
            }
        }
    }
    return undefined;
}

// Hover in PLANC source: the keywords.
export function hoverPlanc(line: string, ch: number, help: HelpData): Hit | undefined {
    const text = line.replace(/\r/g, '');
    if (ch >= codePart(text)) return undefined;
    const re = /[A-Za-z_][A-Za-z0-9_]*/g;
    for (let m = re.exec(text); m !== null; m = re.exec(text)) {
        if (ch < m.index || ch >= m.index + m[0].length) continue;
        const e = help.planc[m[0].toUpperCase()];
        if (e === undefined) return undefined;
        const only = e.dialect === 'nd100' ? '\n\nND-100 PLANC only.' : e.dialect === 'nd500' ? '\n\nND-500 PLANC only.' : '';
        return { markdown: describe(m[0].toUpperCase(), e) + only, start: m.index, end: m.index + m[0].length };
    }
    return undefined;
}

function wordMarkdown(v: number): string {
    const hi = (v >> 8) & 0xff;
    const lo = v & 0xff;
    const c = (b: number): string => (b >= 32 && b < 127 ? "'" + String.fromCharCode(b) + "'" : 'not a printable character');
    const signed = v >= 0x8000 ? v - 0x10000 : v;
    return '**' + v.toString(8).padStart(6, '0') + '** (octal) - one 16-bit word.\n\n'
        + 'decimal ' + v + ' (as a signed number ' + signed + '), hex ' + v.toString(16).toUpperCase().padStart(4, '0') + ', binary ' + v.toString(2).padStart(16, '0') + '\n\n'
        + 'high byte ' + hi.toString(8).padStart(3, '0') + ' ' + c(hi) + ', low byte ' + lo.toString(8).padStart(3, '0') + ' ' + c(lo);
}

function symbolHit(name: string, start: number, end: number, whole: string, kind: Kind, help: HelpData): Hit | undefined {
    const defs = definitions(whole, kind);
    const d = findDefinition(defs, name);
    let md = '**' + name + '** - a symbol of this program';
    if (d !== undefined) md += d.address !== undefined ? ', defined at address ' + d.address + ' (octal).' : ', defined on line ' + (d.line + 1) + '.';
    else md += '.';
    if (name.startsWith(',')) md += '\n\nA name that starts with a comma is made up by the NPL compiler: a jump target for IF, FOR and the like, or a variable.';
    return { markdown: md, start, end };
}

function statementHit(text: string, ch: number, from: number, whole: string, kind: Kind, help: HelpData): Hit | undefined {
    // the word under the cursor: a ) command, or a name (a comma in front is part of it)
    const re = /\)[0-9A-Za-z]+|,?[A-Za-z0-9]+/g;
    re.lastIndex = from;
    for (let m = re.exec(text); m !== null; m = re.exec(text)) {
        if (ch >= m.index && ch < m.index + m[0].length) {
            const word = m[0];
            const up = word.toUpperCase();
            if (up.startsWith(')')) {
                const e = help.commands[up];
                return e !== undefined ? { markdown: describe(word, e), start: m.index, end: m.index + word.length } : { markdown: '**' + word + '** - a MAC command (no help text for it).', start: m.index, end: m.index + word.length };
            }
            const s = help.symbols[up];
            if (s !== undefined) return { markdown: describe(word, s), start: m.index, end: m.index + word.length };
            if (/^[0-7]+$/.test(word) && !word.startsWith(',')) {
                return { markdown: '**' + word + '** - a number. Numbers are octal in MAC: decimal ' + parseInt(word, 8) + '.', start: m.index, end: m.index + word.length };
            }
            return symbolHit(word, m.index, m.index + word.length, whole, kind, help);
        }
    }
    // a sign
    const sign = text[ch];
    const key = sign === '"' ? '"' : sign;
    const e = help.syntax[key];
    if (e !== undefined && ch >= from) return { markdown: describe(key, e), start: ch, end: ch + 1 };
    return undefined;
}
