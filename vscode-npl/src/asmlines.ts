// The map between a source file and the assembly text a compiler made from it with line information (-g): for each source
// line the ranges of assembly lines its code is, and for each assembly line the source line it belongs to. No VS Code in
// here, so the headless tests (tests/run-tests.js) check the same functions the editor uses (asmlink.ts).
//
// The rule: the code of source line N runs from a mark of line N to the line before the next mark. A compiler can write
// several marks for one line (a FOR: its start, and its step at the end of the loop), so one source line can have
// several ranges.
// Code before the first mark belongs to no line (the C prologue on the ND-100, the ENTR call of a PLANC routine), and so
// does the code after a "stop" line up to the next mark: the stop lines are where a function, a literal pool or a data area
// starts, so the last line of one function does not take in the head of the next one. The stop lines are per compiler,
// read from its real output (tests/data/c/*.s, tests/data/planc/*.s):
//   - C for the ND-100 (nd100-nd-bsd-pcc -g -S): every function ends with the comment line "#ENDFTN";
//   - C for the ND-500 (nd500-cc -g -S): every function ends with ".set LFUn, SIZE" after its "ret";
//   - PLANC for the ND-100 (planc -g --target 100): after the code of a routine come its pointer words "LpN:" and text
//     words "LtN:"; a routine starts at "LrN:"; the program starts at ".globl" and its name.
//   - PLANC for the ND-500 (planc -g): between two routines stands an order mark "planc_syncN_t:", and the data part
//     starts at ".data".
// The mark lines themselves are kept in the view and belong to the range they start.
//
// The C text for the PC (planc -g --emit c, src/planc/be-c/emit_c.h) has a "#line N "FILE"" in front of every C line of the code
// of source line N, and after each routine body a "#line K "C FILE"" back to the C file itself, K the number of the line
// after it (C99 6.10.4). Such a line back is told by its number alone: it names the line after itself. It is a mark of no
// source line, so the lines from it to the next mark belong to none. The ranges of one source line that follow each other
// without a gap are one range.
//
// The NPL views have no marks in their text: npl --map=FILE writes the source line of every MAC line into a file of its
// own, and the view hands that list over (buildGivenLineMap; tasks.ts, nplPreview and listingOwners).

import { cLineMarks } from './cview';

export type AsmLineFormat = 'c-nd100' | 'c-nd500' | 'planc-nd100' | 'planc-nd500' | 'planc-c';

const STOPS: { [k in AsmLineFormat]: RegExp } = {
    // the line back to the C file is a mark itself (cHostLineMarks), so no other line stops a range
    'planc-c': /$^/,
    'c-nd100': /^#ENDFTN\b/,
    'c-nd500': /^\s*\.set\s+LFU\d+\s*,/,
    'planc-nd100': /^(?:L[ptr]\d+:|\s*\.globl\s)/,
    'planc-nd500': /^(?:planc_sync\d+_t:|\s*\.data\b)/
};

// One range of assembly lines, 1-based, both ends included.
export interface AsmRange { first: number; last: number }

export interface AsmLineMap {
    // the assembly ranges of a 1-based source line; empty when the line has no mark (no code, or the compiler wrote none)
    rangesOf(sourceLine: number): AsmRange[];
    // the 1-based source line a 1-based assembly line belongs to, 0 when it belongs to none
    sourceOf(asmLine: number): number;
}

// The #line lines of the C text of planc -g --emit c: sourceLine 0 for a line back to the C file (its number is the line
// after it).
export function cHostLineMarks(text: string): { asmLine: number; sourceLine: number }[] {
    const lines = text.replace(/\r/g, '').split('\n');
    const out: { asmLine: number; sourceLine: number }[] = [];
    for (let i = 0; i < lines.length; i++) {
        const m = /^#line\s+(\d+)\s+"/.exec(lines[i]);
        if (m === null) continue;
        const n = Number(m[1]);
        out.push({ asmLine: i + 1, sourceLine: n === i + 2 ? 0 : n });
    }
    return out;
}

// The map from a list given beside the text: owners[i] is the source line of view line i + 1, 0 for none. The ranges of
// a source line are its runs of lines that follow each other.
export function buildGivenLineMap(owners: ArrayLike<number>): AsmLineMap {
    const bySource = new Map<number, AsmRange[]>();
    for (let i = 0; i < owners.length; i++) {
        const line = owners[i];
        if (line <= 0) continue;
        let list = bySource.get(line);
        if (list === undefined) { list = []; bySource.set(line, list); }
        const last = list.length > 0 ? list[list.length - 1] : undefined;
        if (last !== undefined && last.last === i) last.last = i + 1;
        else list.push({ first: i + 1, last: i + 1 });
    }
    return {
        rangesOf: (sourceLine: number) => bySource.get(sourceLine) || [],
        sourceOf: (asmLine: number) => (asmLine >= 1 && asmLine <= owners.length && owners[asmLine - 1] > 0 ? owners[asmLine - 1] : 0)
    };
}

export function buildAsmLineMap(format: AsmLineFormat, asm: string): AsmLineMap {
    const lines = asm.replace(/\r/g, '').split('\n');
    // the PLANC marks have the forms of the C ones: ".stabn 68,0,LINE,LgN" (LINE in decimal) on the ND-100,
    // ".stabd 0104,0,LINE" (LINE in octal) on the ND-500
    const marks = format === 'planc-c' ? cHostLineMarks(asm)
        : cLineMarks(format === 'c-nd500' || format === 'planc-nd500' ? 'nd500' : 'nd100', asm);
    const stop = STOPS[format];
    const owner = new Int32Array(lines.length + 2); // index: assembly line (1-based); value: source line, 0 for none
    const bySource = new Map<number, AsmRange[]>();
    for (let k = 0; k < marks.length; k++) {
        const first = marks[k].asmLine;
        const limit = k + 1 < marks.length ? marks[k + 1].asmLine - 1 : lines.length;
        let last = first;
        while (last < limit && !stop.test(lines[last])) last++; // lines[last] is assembly line last + 1
        for (let a = first; a <= last; a++) owner[a] = marks[k].sourceLine;
        if (marks[k].sourceLine === 0) continue; // the line back to the C file: these lines belong to no source line
        let list = bySource.get(marks[k].sourceLine);
        if (list === undefined) { list = []; bySource.set(marks[k].sourceLine, list); }
        const prev = list.length > 0 ? list[list.length - 1] : undefined;
        if (format === 'planc-c' && prev !== undefined && prev.last + 1 === first) prev.last = last;
        else list.push({ first, last });
    }
    return {
        rangesOf: (sourceLine: number) => bySource.get(sourceLine) || [],
        sourceOf: (asmLine: number) => (asmLine >= 1 && asmLine < owner.length ? owner[asmLine] : 0)
    };
}
