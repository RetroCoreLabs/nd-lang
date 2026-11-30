// The address listing of an ND-500 assembly text: the address and the bytes of every line beside the line, the way the MAC
// listing shows them for MAC (extension.ts, mac -L). No VS Code in here, so the headless tests (tests/run-tests.js) check the
// same functions the view uses (planc.ts).
//
// nd500-as prints no listing of its own. What it does write, read from its source (pcc-nd500, src/nd500-as) and run:
//   - with -am, a map file beside the object: one row "FILE:LINE (T) -> ADDR  # TEXT[ - LABEL]" for each line of the text
//     segment, ADDR the byte offset in the text segment in octal (pass2.c). Comment lines, empty lines and the directives
//     .text .data .bss .stabs .stabn .stabd .comm .lcomm .globl .align .org .space .fill get no row, and no line of the data
//     segment gets one. A row with another file name than the assembly file follows a line that has line information
//     from a .stabd: it names the source line (LINES.PLNC:6), not an assembly line.
//   - the object: an a.out with a 32 byte header of eight big-endian 32-bit words (magic, text size, data size, ...;
//     include/nd500/a.out.h), and the text segment right after the header for magic 0407, 0410 and 0411.
// The bytes of a line run from its address to the address of the next line with a higher address (the last line: to the
// end of the text segment). Lines at the same address (labels, then the instruction) give the bytes to the last of them.
// The bytes are those of the object, before linking: an address the linker fills in (a call to a routine of another
// module, a data address) is still the value nd500-as left there.
//
// nd100-as is not used yet. Its -am map (ofile.c) was 13 lines early on tests/data/planc/LINES.nd100-g.s (the first
// instruction, line 25, at 000457, was given to line 12): the .file directive on line 13 set the line count to 0
// (directives.c). nd100-as fixed that in norsk_data f55af80 (not pushed, not installed in /usr/local/bin); with it the map
// gives line 25 -> 000457. The ND-100 listing itself is still to be built here. docs/TODO.md B3.

import { RunCommand, wslPath } from './plancrun';

// One row of the map for a line of the assembly text: its 1-based line and its byte address in the text segment.
export interface Nd500MapRow { line: number; addr: number }

// The rows of the map that name a line of the assembly file asmName (the file name nd500-as was given, as it wrote it).
export function nd500MapRows(map: string, asmName: string): Nd500MapRow[] {
    const rows: Nd500MapRow[] = [];
    const lines = map.replace(/\r/g, '').split('\n');
    for (let i = 0; i < lines.length; i++) {
        const m = /^(.*):(\d+) \(T\) -> ([0-7]+)/.exec(lines[i]);
        if (m === null || m[1] !== asmName) continue;
        rows.push({ line: Number(m[2]), addr: parseInt(m[3], 8) });
    }
    return rows;
}

// The text segment of an ND-500 object, undefined when the bytes are not an a.out whose text follows the header.
export function nd500TextSegment(obj: Uint8Array): Uint8Array | undefined {
    if (obj.length < 32) return undefined;
    const word = (at: number): number => ((obj[at] << 24) | (obj[at + 1] << 16) | (obj[at + 2] << 8) | obj[at + 3]) >>> 0;
    const magic = word(0);
    if (magic !== 0o407 && magic !== 0o410 && magic !== 0o411) return undefined;
    const size = word(4);
    if (32 + size > obj.length) return undefined;
    return obj.subarray(32, 32 + size);
}

const BYTES_PER_ROW = 8;
const LABEL_WIDTH = 16;

function octal(n: number, width: number): string {
    return n.toString(8).padStart(width, '0');
}

// The listing text and, for every line of it, the 1-based assembly line it shows (0 for the head lines). A line with more
// than eight bytes goes on: the next row has no place, only the address and the next eight bytes.
export function nd500Listing(asm: string, map: string, obj: Uint8Array, asmName: string): { text: string; asmLines: number[] } {
    const text = nd500TextSegment(obj);
    if (text === undefined) {
        return { text: '# ND-500 listing: the object of nd500-as is not an a.out with its text after the header\n', asmLines: [0, 0] };
    }
    const rows = nd500MapRows(map, asmName);
    const src = asm.replace(/\r/g, '').split('\n');
    // the place column is as wide as its longest place, at least 16 (the width of the MAC listing)
    let placeWidth = 16;
    for (let i = 0; i < rows.length; i++) placeWidth = Math.max(placeWidth, asmName.length + 1 + String(rows[i].line).length);
    const out: string[] = [];
    const asmLines: number[] = [];
    out.push('source'.padEnd(placeWidth) + ' addr    ' + 'bytes (octal)'.padEnd(BYTES_PER_ROW * 4 - 1) + ' ' +
        'symbol'.padEnd(LABEL_WIDTH) + ' statement');
    out.push('-'.repeat(placeWidth) + ' ------  ' + '-'.repeat(BYTES_PER_ROW * 4 - 1) + ' ' + '-'.repeat(LABEL_WIDTH) + ' ---------');
    asmLines.push(0, 0);
    for (let i = 0; i < rows.length; i++) {
        const r = rows[i];
        // the bytes end at the next higher address; a row followed by one at the same address has none
        let end = text.length;
        for (let k = i + 1; k < rows.length; k++) {
            if (rows[k].addr !== r.addr) { end = rows[k].addr; break; }
        }
        if (i + 1 < rows.length && rows[i + 1].addr === r.addr) end = r.addr;
        if (end < r.addr || end > text.length) end = r.addr;
        const statement = r.line >= 1 && r.line <= src.length ? src[r.line - 1] : '';
        const lm = /^\s*([A-Za-z_.$][\w.$]*):\s*(.*)$/.exec(statement);
        const label = lm !== null ? lm[1] : '';
        const rest = (lm !== null ? lm[2] : statement).trim();
        const place = asmName + ':' + String(r.line);
        let at = r.addr;
        do {
            const words: string[] = [];
            for (let b = at; b < end && b < at + BYTES_PER_ROW; b++) words.push(octal(text[b], 3));
            const bytes = words.join(' ').padEnd(BYTES_PER_ROW * 4 - 1);
            if (at === r.addr) {
                out.push(place.padEnd(placeWidth) + ' ' + octal(at, 6) + '  ' + bytes + ' ' + label.padEnd(LABEL_WIDTH) + ' ' + rest);
            } else {
                out.push(''.padEnd(placeWidth) + ' ' + octal(at, 6) + '  ' + bytes.trimEnd());
            }
            asmLines.push(r.line);
            at += BYTES_PER_ROW;
        } while (at < end);
    }
    for (let i = 0; i < out.length; i++) out[i] = out[i].trimEnd();
    return { text: out.join('\n') + '\n', asmLines };
}

// The command line that assembles NAME.s in dir into NAME.o and NAME.map there (nd500-as -am -o NAME.o NAME.s; the map is
// named after the object, pass2.c). The file is given by its bare name, so the map rows name it that way. assembler: a
// name on the PATH or a path (on Windows a path inside WSL). On Linux the caller starts the command with dir as its
// current folder; on Windows the command changes to the WSL path of dir itself (the same way as cAssemblyCommand, cview.ts).
export function nd500AssembleCommand(assembler: string, name: string, dir: string, windows: boolean): RunCommand & { cwd?: string } {
    const args = ['-am', '-o', name + '.o', name + '.s'];
    if (!windows) return { command: assembler, args, cwd: dir };
    return { command: 'wsl.exe', args: ['-e', 'sh', '-c', 'cd "$1" && shift && exec "$@"', 'sh', wslPath(dir), assembler].concat(args) };
}

// The source line of every listing line: the source line of the assembly line it shows, in the map of the ND-500 view
// (asmlines.ts, the .stabd marks); 0 for the head lines and for lines that belong to no source line.
export function nd500ListingOwners(asmLines: ArrayLike<number>, view: { sourceOf(asmLine: number): number }): number[] {
    const owners: number[] = [];
    for (let i = 0; i < asmLines.length; i++) owners.push(asmLines[i] > 0 ? view.sourceOf(asmLines[i]) : 0);
    return owners;
}
