// macrefs.ts - outline, go to definition, find references and rename for the symbols of a MAC source, inside one file.
//
// The rules are those of our MAC (src/mac/src/mac_stmt.c, which is byte-equal to the real MAC on the probes):
//  - a line is cut at % (a comment), not inside a '...' string; #xy is a character constant of two characters;
//  - ; ends a statement;
//  - a statement "NAME," with no blank between the name and the comma defines NAME as a label (assemble_stmt,
//    "label definition"); "NAME=EXPR" defines NAME (blanks before = allowed);
//  - a symbol is known by its LAST five characters (mac_symtab.c sym_norm: RBLOAD is BLOAD), and the FIRST
//    definition is kept (MAC says ALREADY DEFINED and keeps the old value);
//  - a name is a run of letters and digits, a comma in front belongs to it (",0001", the names NPL makes); a run of
//    digits alone (with no comma) is a number, and a )COMMAND is no name.
// Limit: )KILL ends a symbol and a later definition starts a new one; this file treats every definition after the first
// as a use of the first. Names in other files are not looked for.

export interface MacName {
    name: string;
    line: number; // 0-based
    start: number;
    end: number;
}

// The key MAC knows a symbol by: upper case, the last five characters.
export function macKey(name: string): string {
    return name.toUpperCase().slice(-5);
}

// The code part of a line: up to a % that is not in a string, with #xy skipped whole.
function codeEnd(l: string): number {
    let inq = false;
    for (let i = 0; i < l.length; i++) {
        if (l[i] === '#' && i + 2 < l.length) { i += 2; continue; }
        if (l[i] === "'") inq = !inq;
        else if (l[i] === '%' && !inq) return i;
    }
    return l.length;
}

export type MacKind = 'mac' | 'listing';

// The listing of our MAC (mac -L, the view of src/tasks.ts; the same row as hover.ts reads): source, address, words, ascii,
// symbol (8 columns) and statement. The symbol column holds what the row defines.
const ROW = /^(\S+:\d+)\s+([0-7]{6})\s\s(.{41}) (.{14}) (.{8}) (.*)$/;

// The names of one statement text that starts at column `from` of line `n` (comments cut already at `end`).
function scanStatements(l: string, n: number, from: number, end: number, out: Array<MacName & { def: boolean }>): void {
    let i = from;
    let atStart = true;
    while (i < end) {
        const c = l[i];
        if (c === ' ' || c === '\t') { i++; continue; }
        if (c === ';') { atStart = true; i++; continue; }
        if (c === "'") {
            const e = l.indexOf("'", i + 1);
            i = e < 0 || e > end ? end : e + 1;
            atStart = false;
            continue;
        }
        if (c === '#' && i + 2 < l.length) { i += 3; atStart = false; continue; }
        if (c === ')') {
            i++;
            while (i < end && /[0-9A-Za-z]/.test(l[i])) i++;
            atStart = false;
            continue;
        }
        const m = /,?[A-Za-z0-9]+/y;
        m.lastIndex = i;
        const x = m.exec(l);
        if (x && x.index === i && x[0] !== ',') {
            const w = x[0];
            const isName = w.startsWith(',') || /[A-Za-z]/.test(w);
            if (isName) {
                const after = l.slice(i + w.length, end);
                const def = atStart && (after.startsWith(',') || /^\s*=/.test(after));
                out.push({ name: w, line: n, start: i, end: i + w.length, def });
            }
            i += w.length;
            atStart = false;
            continue;
        }
        i++;
        atStart = false;
    }
}

// Every name token of the file, in order, with `def` set where a statement defines it. In a listing only the rows are read:
// the symbol column is a definition, the statement column is read as MAC source; the header, the continuation rows and
// the words are no names.
export function macNames(text: string, kind: MacKind = 'mac'): Array<MacName & { def: boolean }> {
    const lines = text.replace(/\r/g, '').split('\n');
    const out: Array<MacName & { def: boolean }> = [];
    for (let n = 0; n < lines.length; n++) {
        const l = lines[n];
        if (kind === 'listing') {
            const row = ROW.exec(l);
            if (row === null) continue;
            const stmt = l.length - row[6].length;
            const sym = row[5].trim();
            if (sym !== '') {
                const at = stmt - 9 + row[5].indexOf(sym);
                out.push({ name: sym, line: n, start: at, end: at + sym.length, def: true });
            }
            scanStatements(l, n, stmt, stmt + codeEnd(row[6]), out);
            continue;
        }
        scanStatements(l, n, 0, codeEnd(l), out);
    }
    return out;
}

// The symbols the file defines, each at its first definition, in file order (the outline).
export function macDefinitions(text: string, kind: MacKind = 'mac'): MacName[] {
    const seen = new Set<string>();
    const out: MacName[] = [];
    for (const u of macNames(text, kind)) {
        if (!u.def || seen.has(macKey(u.name))) continue;
        seen.add(macKey(u.name));
        out.push({ name: u.name, line: u.line, start: u.start, end: u.end });
    }
    return out;
}

export function macNameAt(text: string, line: number, ch: number, kind: MacKind = 'mac'): MacName | undefined {
    return macNames(text, kind).find((u) => u.line === line && u.start <= ch && ch <= u.end);
}

export function macDefinitionOf(text: string, name: string, kind: MacKind = 'mac'): MacName | undefined {
    return macDefinitions(text, kind).find((d) => macKey(d.name) === macKey(name));
}

// Every use of the symbol `name` (the definition among them, in file order); empty when the file does not define it.
export function macUses(text: string, name: string, kind: MacKind = 'mac'): MacName[] {
    if (!macDefinitionOf(text, name, kind)) return [];
    return macNames(text, kind).filter((u) => macKey(u.name) === macKey(name)).map((u) => ({ name: u.name, line: u.line, start: u.start, end: u.end }));
}

// A new name is taken when it is a name (a letter in it, or a comma in front), no longer than five characters (a longer
// one is cut by MAC and could not be told from what is written), and no name of the file has its key already.
export function macRenameOk(text: string, oldName: string, newName: string): boolean {
    if (!/^,?[A-Za-z0-9]+$/.test(newName) || newName.replace(/^,/, '').length > 5) return false;
    if (!newName.startsWith(',') && !/[A-Za-z]/.test(newName)) return false;
    if (!macDefinitionOf(text, oldName)) return false;
    return !macNames(text).some((u) => macKey(u.name) === macKey(newName));
}

// ---- errors while typing: what `mac -u FILE` says about the text of FILE --------------------------------------------------------------

export interface MacProblem {
    line: number; // 0-based
    start: number;
    end: number;
    error: boolean; // an ERROR of mac; false: a symbol still undefined at the end (-u)
    message: string;
}

// The messages of our mac (src/mac/src/mac_symtab.c mac_err: "FILE:LINE: ERROR: TEXT", the line of the first use for an undefined
// operand or instruction, mac.h use_line) and the list of -u ("UNDEFINED: NAME", each use of NAME in the text is marked). `file` is
// the name mac was given; messages of another file (an included one) are left out. A line 0 message (no place) goes on line 1.
export function macProblems(output: string, file: string, text: string): MacProblem[] {
    const out: MacProblem[] = [];
    const lines = text.replace(/\r/g, '').split('\n');
    let names: Array<MacName & { def: boolean }> | undefined;
    const marked = new Set<string>(); // the names an ERROR marked already: -u lists them again
    for (const l of output.replace(/\r/g, '').split('\n')) {
        const e = /^(.*):(\d+): ERROR: (.*)$/.exec(l);
        if (e !== null) {
            if (e[1] !== file && e[1] !== '?') continue;
            const n = Math.max(0, Math.min(Number(e[2]) - 1, lines.length - 1));
            // an undefined operand or instruction: the name itself on that line is marked
            const und = /undefined (?:operand|instruction): (\S+)$/.exec(e[3]);
            names = names ?? macNames(text);
            const at = und ? names.find((x) => x.line === n && macKey(x.name) === macKey(und[1])) : undefined;
            out.push({ line: n, start: at ? at.start : 0, end: at ? at.end : lines[n].length, error: true, message: e[3] });
            if (und) marked.add(macKey(und[1]));
            continue;
        }
        const u = /^UNDEFINED: (\S+)$/.exec(l);
        if (u !== null && !marked.has(macKey(u[1]))) {
            names = names ?? macNames(text);
            for (const x of names) {
                if (macKey(x.name) === macKey(u[1])) out.push({ line: x.line, start: x.start, end: x.end, error: false, message: 'undefined: ' + u[1] });
            }
        }
    }
    return out;
}

// ---- completion: the permanent symbols of MAC and its ) commands (the help data of hover.ts: data/mac-symbols.json and the
// commands) and the symbols the file defines (macDefinitions)

export interface MacCompletion {
    label: string;
    kind: 'symbol' | 'command' | 'defined';
}

export function macCompletions(text: string, permanent: string[], commands: string[], kind: MacKind = 'mac'): MacCompletion[] {
    const out: MacCompletion[] = [];
    const seen = new Set<string>();
    const add = (label: string, k: MacCompletion['kind']) => {
        const key = label.toUpperCase();
        if (seen.has(key)) return;
        seen.add(key);
        out.push({ label, kind: k });
    };
    for (const c of commands) add(c, 'command');
    for (const p of permanent) add(p, 'symbol');
    for (const d of macDefinitions(text, kind)) add(d.name, 'defined');
    return out;
}
