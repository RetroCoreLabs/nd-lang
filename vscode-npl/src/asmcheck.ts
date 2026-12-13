// asmcheck.ts - errors while typing in the two assembly languages: the text is assembled by nd100-as or nd500-as (the settings
// ndlang.c.nd100.assembler and ndlang.c.nd500.assembler, on Windows inside WSL) in a temporary folder, and what the assembler
// says becomes problems. The flags are the ones planc-run gives (src/planc/run/planc_run.c): nd100-as -u (a name not defined in the file
// is an outside name for the linker), nd500-as -L.
//
// The messages, as the assemblers write them (measured 2026-11-29 on the builds in WSL):
//   nd100-as:  error: a.s, line 3: expected command, got: 'IDENT': foo
//   nd500-as:  as:	b.s                         (the file, once)
//                   3@000000: 	bogus              (the line number, the address and the line)
//                 Fatal:   unknown instruction     (what is wrong with it. "Error:" and "Warning:" are read the same
//                                                   way; neither was seen in a run)
// Limit: nd500-as stopped with a segmentation fault on "go L2" with L2 undefined when -L was not given; with -L it did not on the
// same text. A run that ends with no message gives no problem.

import { AsmLanguage } from './asmhover';
import { RunCommand, wslPath } from './plancrun';

export interface AsmProblem {
    line: number; // 0-based
    error: boolean; // false: a warning
    message: string;
}

const ND100_MSG = /^(error|warning): (.+), line (\d+): (.*)$/;
const ND500_LINE = /^\s*(\d+)@[0-7]+: /;
const ND500_MSG = /^\s*(Fatal|Error|Warning):\s*(.*)$/;

export function asmProblems(output: string, language: AsmLanguage): AsmProblem[] {
    const out: AsmProblem[] = [];
    let line = -1;
    for (const l of output.replace(/\r/g, '').split('\n')) {
        if (language === 'nd100asm') {
            const m = ND100_MSG.exec(l);
            if (m) out.push({ line: Number(m[3]) - 1, error: m[1] === 'error', message: m[4] });
            continue;
        }
        const a = ND500_LINE.exec(l);
        if (a) { line = Number(a[1]) - 1; continue; }
        const m = ND500_MSG.exec(l);
        if (m && line >= 0) out.push({ line, error: m[1] !== 'Warning', message: m[2].trim() || m[1] });
    }
    return out;
}

// The command line that assembles `file` (in the folder `dir`, where the object is written as check.o).
export function asmCheckCommand(assembler: string, language: AsmLanguage, file: string, dir: string, windows: boolean): RunCommand & { cwd?: string } {
    const flag = language === 'nd100asm' ? '-u' : '-L';
    if (!windows) return { command: assembler, args: [flag, '-o', 'check.o', file], cwd: dir };
    return { command: 'wsl.exe', args: ['-e', 'sh', '-c', 'cd "$1" && shift && exec "$@"', 'sh', wslPath(dir), assembler, flag, '-o', 'check.o', wslPath(file)] };
}
