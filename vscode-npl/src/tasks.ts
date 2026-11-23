// tasks.ts - the command lines of the three commands of the extension (no VS Code in here, so the tests can use it):
//
//   compile   npl --messages=modern --map=NAME.map NAME.npl NAME.mac      the messages go to the terminal in the shape of gcc,
//                                                                         which the problem matcher "$npl" reads
//   assemble  mac -b NAME.bpun [-e ENTRY] -S NAME.srcmap [-n NAME.npl NAME.map] NAME.mac    (for a .npl file the MAC text is NAME.mac)
//   run       nd100x --boot=bpun --image=NAME.bpun                            the emulator, the console in the terminal
//
// The files are written next to the source, with the name of the source and another extension.

export type Kind = 'compile' | 'assemble' | 'run';

export interface Tools {
    npl: string;
    mac: string;
    nd100x: string;
}

export interface Options {
    entry: string;     // the BPUN autostart address or symbol (mac -e), or empty
}

export interface Command {
    command: string;
    args: string[];
}

export interface Outputs {
    mac: string;
    map: string;
    bpun: string;
    srcmap: string;
}

// The name of the source without its extension; the folder is kept as it is written (either kind of slash).
function stem(file: string): string {
    const slash = Math.max(file.lastIndexOf('/'), file.lastIndexOf('\\'));
    const dot = file.lastIndexOf('.');
    return dot > slash ? file.slice(0, dot) : file;
}

export function isNpl(file: string): boolean {
    return /\.npl$/i.test(file) || /\.symb$/i.test(file);
}

export function outputs(file: string): Outputs {
    const s = stem(file);
    return { mac: s + '.mac', map: s + '.map', bpun: s + '.bpun', srcmap: s + '.srcmap' };
}

// The command line of one step. `file` is the source the user has open: a .npl file (compile, then assemble its .mac) or a .mac
// file (assemble it as it is).
export function buildCommand(kind: Kind, file: string, tools: Tools, options: Options): Command {
    const o = outputs(file);
    if (kind === 'compile') {
        return { command: tools.npl, args: ['--messages=modern', '--map=' + o.map, file, o.mac] };
    }
    if (kind === 'assemble') {
        const args = ['-b', o.bpun];
        if (options.entry !== '') args.push('-e', options.entry);
        args.push('-S', o.srcmap);
        if (isNpl(file)) args.push('-n', file, o.map, o.mac);
        else args.push(file);
        return { command: tools.mac, args };
    }
    return { command: tools.nd100x, args: ['--boot=bpun', '--image=' + o.bpun] };
}

// The emulator for a debug session: the tape is booted from the command line and the debugger (DAP) listens on the port; the launch request
// of the debug client (program, mapFile, sourceFile) then only names the files (libdap, src/debugger/debugger.c of nd100x).
export function debugCommand(bpun: string, port: number, nd100x: string): Command {
    return { command: nd100x, args: ['--boot=bpun', '--image=' + bpun, '-d', '-p', String(port)] };
}

// The radix an NPL debug session starts in (the launch argument "radix" of nd100x, docs/debug-types.md "Radix"): the value in
// launch.json when it names one, else the setting ndlang.debug.radix, else octal as the ND tools print numbers.
export function nplDebugRadix(configured: unknown, setting: unknown): 'octal' | 'decimal' | 'hex' {
    const pick = (v: unknown): 'octal' | 'decimal' | 'hex' | undefined => (v === 'octal' || v === 'decimal' || v === 'hex' ? v : undefined);
    return pick(configured) ?? pick(setting) ?? 'octal';
}

// The steps a command needs, in order: running a .npl file compiles it, assembles it and runs it.
export function steps(kind: Kind, file: string): Kind[] {
    const npl = isNpl(file);
    if (kind === 'compile') return ['compile'];
    if (kind === 'assemble') return npl ? ['compile', 'assemble'] : ['assemble'];
    return npl ? ['compile', 'assemble', 'run'] : ['assemble', 'run'];
}

// The line the compiler writes for a message in the modern form (npl --messages=modern), as the problem matcher in package.json
// reads it: file:line:column: severity: text.
export const MESSAGE_PATTERN = /^(.+):(\d+):(\d+):\s+(error|warning|note):\s+(.*)$/;

// ---- the live view of the MAC text -------------------------------------------------------------------------------------------
//
// The text that is in the editor (saved or not) goes to `npl --messages=modern -` on the standard input; the MAC text comes back on the
// standard output and the messages on the standard error. The preview shows the MAC text, and the messages as comment lines (% ...) on top.

export function previewCommand(npl: string): Command {
    return { command: npl, args: ['--messages=modern', '-'] };
}

// The text of the preview from what the compiler wrote. The MAC text of the compiler starts with an empty line and ends with the lines
// %, )LINE, % and a form feed; they are left out, as in the tutorial. A message line is the modern form ("-:2:2: error: ..."): the file name
// of standard input is left out, the rest is kept.
export function previewText(stdout: string, stderr: string): string {
    return nplPreview(stdout, stderr, '').text;
}

// previewText with the line map of `npl --map=FILE` (the text of FILE: one number per line of the MAC text, the NPL line
// that MAC line came from, 0 for none; npl.c note_lines). The lines left out of the view and the message lines put on
// top are taken out of and put into the list the same way, so owners[i] is the NPL line of view line i + 1, 0 for none.
// A MAC line the map has no number for belongs to no line.
export function nplPreview(stdout: string, stderr: string, map: string): { text: string; owners: number[] } {
    const lines = stdout.replace(/\r/g, '').replace(/\f/g, '').split('\n');
    const numbers = map.replace(/\r/g, '').split('\n');
    const owners: number[] = [];
    for (let i = 0; i < lines.length; i++) {
        const n = i < numbers.length ? Number(numbers[i]) : 0;
        owners.push(Number.isInteger(n) && n > 0 ? n : 0);
    }
    const drop = (at: number, count: number): void => { lines.splice(at, count); owners.splice(at, count); };
    while (lines.length > 0 && lines[lines.length - 1].trim() === '') drop(lines.length - 1, 1);
    if (lines.length >= 3 && lines[lines.length - 3] === '%' && lines[lines.length - 2] === ')LINE' && lines[lines.length - 1] === '%') {
        drop(lines.length - 3, 3);
    }
    while (lines.length > 0 && lines[0].trim() === '') drop(0, 1);
    const messages = stderr.replace(/\r/g, '').split('\n').filter((l) => l.trim() !== '' && l.trim() !== '0 errors').map((l) => '% ' + l.replace(/^-:/, ''));
    const top = messages.concat(messages.length > 0 ? [''] : []);
    const all = top.concat(lines);
    const allOwners = new Array<number>(top.length).fill(0).concat(owners);
    // the last line of the text is the empty line after its last line end, and belongs to no line
    allOwners.push(0);
    return { text: all.join('\n') + '\n', owners: allOwners };
}

// The source line of every line of the address listing of `mac -L` (src/mac/src/mac_stmt.c): a row starts with the
// place of its statement, "FILE:LINE", LINE the line of the MAC text; a row of more words goes on in lines that start
// with spaces and an address and belong to the row above; the head lines belong to no line. macOwners[i] is the NPL line of MAC line
// i + 1 (nplPreview), so owners[i] is the NPL line of listing line i + 1.
export function listingOwners(listing: string, macOwners: ArrayLike<number>): number[] {
    const lines = listing.replace(/\r/g, '').split('\n');
    const owners: number[] = [];
    let row = 0;
    for (let i = 0; i < lines.length; i++) {
        // the place is written "%-16s" and the address "%06o" after one space (mac_stmt.c): a file name with spaces in it
        // still ends at the last ":LINE" in front of the address
        const m = /^(.*):(\d+) +[0-7]{6}  /.exec(lines[i]);
        if (m !== null) {
            const macLine = Number(m[2]);
            row = macLine >= 1 && macLine <= macOwners.length ? macOwners[macLine - 1] : 0;
        } else if (!/^\s/.test(lines[i]) || lines[i].trim() === '') {
            row = 0;
        }
        owners.push(row);
    }
    return owners;
}
