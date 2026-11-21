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

import { cLineMarks } from './cview';

export type AsmLineFormat = 'c-nd100' | 'c-nd500' | 'planc-nd100' | 'planc-nd500';

const STOPS: { [k in AsmLineFormat]: RegExp } = {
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

export function buildAsmLineMap(format: AsmLineFormat, asm: string): AsmLineMap {
    const lines = asm.replace(/\r/g, '').split('\n');
    // the PLANC marks have the forms of the C ones: ".stabn 68,0,LINE,LgN" (LINE in decimal) on the ND-100,
    // ".stabd 0104,0,LINE" (LINE in octal) on the ND-500
    const marks = cLineMarks(format === 'c-nd500' || format === 'planc-nd500' ? 'nd500' : 'nd100', asm);
    const stop = STOPS[format];
    const owner = new Int32Array(lines.length + 2); // index: assembly line (1-based); value: source line, 0 for none
    const bySource = new Map<number, AsmRange[]>();
    for (let k = 0; k < marks.length; k++) {
        const first = marks[k].asmLine;
        const limit = k + 1 < marks.length ? marks[k + 1].asmLine - 1 : lines.length;
        let last = first;
        while (last < limit && !stop.test(lines[last])) last++; // lines[last] is assembly line last + 1
        for (let a = first; a <= last; a++) owner[a] = marks[k].sourceLine;
        let list = bySource.get(marks[k].sourceLine);
        if (list === undefined) { list = []; bySource.set(marks[k].sourceLine, list); }
        list.push({ first, last });
    }
    return {
        rangesOf: (sourceLine: number) => bySource.get(sourceLine) || [],
        sourceOf: (asmLine: number) => (asmLine >= 1 && asmLine < owner.length ? owner[asmLine] : 0)
    };
}
