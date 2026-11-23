// The command lines and the message parsing of "C: show ND-100 assembly beside" and "C: show ND-500 assembly beside"
// (cbeside.ts). No VS Code in here, so the headless tests (tests/run-tests.js) check the same functions the extension calls.
//
// Both C compilers are Linux programs: on Windows they are started through wsl.exe, and the path of the C file is written as
// its WSL path (wslPath in plancrun.ts, the same converter the PLANC runs use).
//
// The flag that stops at assembly text is -S for both, measured on 2026-11-21 (docs/measurements/c-compilers-assembly-and-lines.md):
//   - nd100-nd-bsd-pcc -S FILE.c writes FILE.s into the current folder;
//   - nd500-cc -S FILE.c writes FILE.s into the current folder and does NOT honour -o with -S (its driver, cc.c, names the
//     .s file from the source name), so neither compiler is given -o: both are started in a fresh temporary folder and the
//     .s file is read from there.

import * as path from 'path';
import { RunCommand, wslPath } from './plancrun';

export type CMachine = 'nd100' | 'nd500';

// The command line for one C file. compiler: the setting ndlang.c.<machine>.compiler (a name on the PATH or a path; on
// Windows a path inside WSL). dir: the fresh folder the .s file is to be written in. debug: add -g (line information in the
// assembly text). On Linux the caller starts the command with dir as its current folder (cwd); on Windows the command itself
// changes to the WSL path of dir first, because a Windows folder given to wsl.exe as its current folder stayed in use for a
// while after wsl.exe ended and could not be deleted (EBUSY, measured 2026-11-21).
export function cAssemblyCommand(compiler: string, file: string, dir: string, windows: boolean, debug: boolean): RunCommand & { cwd?: string } {
    const args: string[] = ['-S'];
    if (debug) args.push('-g');
    if (!windows) return { command: compiler, args: args.concat([file]), cwd: dir };
    args.push(wslPath(file));
    return { command: 'wsl.exe', args: ['-e', 'sh', '-c', 'cd "$1" && shift && exec "$@"', 'sh', wslPath(dir), compiler].concat(args) };
}

// The name of the .s file the compiler writes for this C file: the file name with .s for the last ending.
export function cAssemblyName(file: string): string {
    // both separators: the C file can be a Windows path or a Linux path, whichever machine this code runs on
    return path.posix.basename(file.replace(/\\/g, '/')).replace(/\.[^.]*$/, '') + '.s';
}

export interface CProblem {
    file: string;       // the file name as the compiler wrote it
    line: number;       // 1-based, as the compiler wrote it
    warning: boolean;   // true for "warning: ..."
    message: string;
}

// The messages of the ND-100 C compiler, as captured in tests/data/c/nd100-errors.txt:
//   err.c, line 5: syntax error                       (the compiler proper, ccom)
//   err2.c, line 6: warning: illegal pointer combination
//   inc.c:1: error: cannot find 'nope.h'              (the preprocessor, cpp)
// and of the ND-500 C compiler, tests/data/c/nd500-errors.txt:
//   "err.c", line 5: syntax error
//   "err2.c", line 6: warning: illegal pointer combination
//   inc.c: 2: Can't find include file nope.h          (its preprocessor)
// Lines without a file and a line number ("error: ... terminated with status 1") are not problems; the view shows them.
const ND100_CCOM = /^(.+?), line (\d+): (.*)$/;
const ND100_CPP = /^(.+?):(\d+): (?:error: )?(.*)$/;
const ND500_CCOM = /^"(.+?)", line (\d+): (.*)$/;
const ND500_CPP = /^(.+?): (\d+): (.*)$/;

export function parseCProblems(machine: CMachine, text: string): CProblem[] {
    const out: CProblem[] = [];
    const lines = text.replace(/\r/g, '').split('\n');
    const forms = machine === 'nd100' ? [ND100_CCOM, ND100_CPP] : [ND500_CCOM, ND500_CPP];
    for (let i = 0; i < lines.length; i++) {
        let m: RegExpExecArray | null = null;
        for (let k = 0; k < forms.length && m === null; k++) m = forms[k].exec(lines[i]);
        if (m === null) continue;
        let message = m[3];
        const warning = /^warning: /.test(message);
        if (warning) message = message.substring('warning: '.length);
        out.push({ file: m[1], line: Number(m[2]), warning, message });
    }
    return out;
}

// Line information the compilers write with -g (measured, docs/measurements/c-compilers-assembly-and-lines.md):
//   ND-100: ".stabn 68,0,LINE,LABEL" with LINE in decimal, the label on the next line;
//   ND-500: ".stabd 0104,0,LINE" with LINE in OCTAL (a leading 0: line 8 is written 010).
// Both write the mark BEFORE the code of that line. Gives each source line mark in the order it appears: the 1-based
// line of the .s text and the source line it names. The map for the highlight (asmlines.ts) is built from these.
export interface CLineMark { asmLine: number; sourceLine: number }

export function cLineMarks(machine: CMachine, asm: string): CLineMark[] {
    const out: CLineMark[] = [];
    const lines = asm.replace(/\r/g, '').split('\n');
    const form = machine === 'nd100' ? /^\s*\.stabn\s+68,\s*0,\s*(\d+),/ : /^\s*\.stabd\s+0104,\s*0,\s*(0[0-7]*)\s*$/;
    for (let i = 0; i < lines.length; i++) {
        const m = form.exec(lines[i]);
        if (m === null) continue;
        out.push({ asmLine: i + 1, sourceLine: machine === 'nd100' ? Number(m[1]) : parseInt(m[1], 8) });
    }
    return out;
}
