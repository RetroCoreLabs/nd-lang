// fixes.ts - the quick fixes for errors of the compiler (no VS Code in here, so the tests can use it).
//
// Only fixes that are certain are offered; the compiler's message code (NPL002 ...) says which error it is, the text of the line says if the fix fits.
//
//   NPL002  unknown name or element       declare the name: a line `INTEGER NAME` right after the SUBR line of the routine. Not offered when
//                                         the name is a jump target (GO NAME, CALL NAME), is followed by ( , or is not a plain name.
//   NPL010  ELSE, FI or OD with no IF/DO  remove the line, when the line holds nothing but that word (and perhaps a % comment).

export interface Fix {
    title: string;
    kind: 'insert' | 'delete-line';
    line: number;        // insert: the line before which the text goes; delete-line: the line to remove
    text: string;        // insert: the text (ends with a newline)
}

function wordAt(text: string, col: number): { word: string; start: number; end: number } | undefined {
    const re = /[A-Za-z][A-Za-z0-9]*/g;
    for (let m = re.exec(text); m !== null; m = re.exec(text)) {
        if (col >= m.index && col <= m.index + m[0].length) return { word: m[0], start: m.index, end: m.index + m[0].length };
    }
    return undefined;
}

// `lines` are the lines of the document, `line` and `col` (both from 0) where the error stands.
export function fixFor(code: string, lines: string[], line: number, col: number): Fix | undefined {
    if (code === 'NPL002') {
        const w = wordAt(lines[line], col);
        if (w === undefined) return undefined;
        const before = lines[line].slice(0, w.start);
        const after = lines[line].slice(w.end);
        // a jump target or a called routine is not a variable
        if (/(?:\bGO|\bCALL|\bGOSW|@)\s*$/i.test(before)) return undefined;
        // an array or a function-like use, or a reserved word, is not a plain variable either
        if (/^\s*\(/.test(after)) return undefined;
        if (/^\s*:(?!=)/.test(after)) return undefined;
        let sub = -1;
        for (let i = line; i >= 0; i--) {
            if (/^\s*SUBR\b/i.test(lines[i])) {
                sub = i;
                break;
            }
            if (/^\s*RBUS\b/i.test(lines[i]) && i < line) break;
        }
        if (sub < 0) return undefined;
        const indent = /^\s*/.exec(lines[sub]);
        return { title: "Declare '" + w.word.toUpperCase() + "' as INTEGER in this routine", kind: 'insert', line: sub + 1, text: (indent ? indent[0] : '') + 'INTEGER ' + w.word.toUpperCase() + '\n' };
    }
    if (code === 'NPL010') {
        if (/^\s*(ELSE|FI|OD)\s*(%.*)?$/i.test(lines[line])) {
            return { title: 'Remove this ' + lines[line].trim().split(/\s|%/)[0].toUpperCase() + ' (it closes nothing)', kind: 'delete-line', line, text: '' };
        }
    }
    return undefined;
}
