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
