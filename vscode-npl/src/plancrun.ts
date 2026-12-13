// The command lines of PLANC: run on PC and PLANC: run on ND-500 (planc-run, src/planc/run/planc_run.c of this repository). No VS Code
// in here, so the headless tests (tests/run-tests.js) check the same functions the extension calls.
//
// What the package holds for run on PC (scripts/package.js): bin/<platform>/planc-run and planc, and runtime/planc_rt.h and
// runtime/libplanc.a - the one header the C text planc writes includes, and the runtime library it is linked with. The C
// compiler is the user's (planc.tools.cc).
//
// Run on ND-500 and run on ND-100 need assemblers and emulators that are built for Linux only. On Linux planc-run is
// started as it is; on Windows it is the planc-run of a build inside WSL (planc.wsl.runProgram), started through wsl.exe,
// and every Windows path on its command line is written as the WSL path of the same file (wslPath below).

import * as fs from 'fs';
import * as path from 'path';

export interface RunTools {
    run: string;        // the planc-run program
    planc: string;      // the planc compiler it calls
    cc: string;         // the C compiler
    runtime?: string;   // a folder with planc_rt.h and libplanc.a; undefined: planc-run's own default (a build tree)
}

export interface RunCommand {
    command: string;
    args: string[];
}

// The runtime inside the package, or undefined when the package has none (an extension run from the source tree).
export function bundledRuntime(extensionPath: string): string | undefined {
    const dir = path.join(extensionPath, 'runtime');
    return fs.existsSync(path.join(dir, 'planc_rt.h')) && fs.existsSync(path.join(dir, 'libplanc.a')) ? dir : undefined;
}

// planc-run --on host for one source. The folder of the source is given with -I first, then the include paths of the setting.
export function runOnHostCommand(file: string, includePaths: string[], tools: RunTools): RunCommand {
    const args: string[] = ['--on', 'host', '--planc', tools.planc, '--cc', tools.cc];
    if (tools.runtime !== undefined) {
        args.push('--runtime', tools.runtime, '--lib', path.join(tools.runtime, 'libplanc.a'));
    }
    for (const dir of [path.dirname(file)].concat(includePaths)) {
        args.push('-I', dir);
    }
    args.push(file);
    return { command: tools.run, args };
}

// The WSL path of a Windows path: the drive letter and its colon become the folder /mnt and the letter in lower case, the
// backslashes become slashes; that is where WSL mounts the drives by default (the tests in tests/run-tests.js show it). A path that is not a drive path is given back with its backslashes made slashes.
export function wslPath(p: string): string {
    const m = /^([A-Za-z]):[\\/](.*)$/.exec(p);
    if (m === null) return p.replace(/\\/g, '/');
    return '/mnt/' + m[1].toLowerCase() + '/' + m[2].replace(/\\/g, '/');
}

export interface Nd500Tools {
    run: string;            // planc-run (on Windows: its path inside WSL)
    planc?: string;         // empty: planc-run's own default (the planc of its build)
    nd500x?: string;        // empty: planc-run reads ND500X
    sintranRoot?: string;   // empty: SINTRAN_ROOT
    plancLib?: string;      // empty: NDLINK_PLANC_LIB
    assembler?: string;     // empty: ND500_AS, then nd500-as on the PATH
    libraries: string[];    // given with -l, before PLANC-LIB
    inputs: string[];       // the lines the program reads (--input)
    terminal?: boolean;     // true: with no inputs the program reads the terminal while it runs (--terminal)
}

export interface Nd100Tools {
    run: string;            // planc-run (on Windows: its path inside WSL)
    planc?: string;         // empty: planc-run's own default (the planc of its build)
    nd100x?: string;        // empty: planc-run reads ND100X
    image?: string;         // empty: ND100_IMAGE
    assembler?: string;     // empty: ND100_AS, then nd100-as on the PATH
    inputs: string[];       // the lines typed at the program (--input)
    terminal?: boolean;     // as for Nd500Tools
    keepMachine?: boolean;  // planc-run --keep-machine: one SINTRAN stays up between runs (planc.nd100.keepMachine)
}

// planc-run --on 500 for one source. windows: true on Windows, where it runs through wsl.exe and the paths of the source and of
// the include folders are written as WSL paths (the tool paths of the settings are paths inside WSL already).
export function runOn500Command(file: string, includePaths: string[], tools: Nd500Tools, windows: boolean): RunCommand {
    const p = (s: string) => (windows ? wslPath(s) : s);
    const args: string[] = ['--on', '500'];
    const opt = (name: string, value: string | undefined) => {
        if (value !== undefined && value.trim() !== '') args.push(name, value.trim());
    };
    opt('--planc', tools.planc);
    opt('--nd500x', tools.nd500x);
    opt('--sintran-root', tools.sintranRoot);
    opt('--planc-lib', tools.plancLib);
    opt('--as', tools.assembler);
    for (const lib of tools.libraries) opt('-l', lib);
    for (const line of tools.inputs) args.push('--input', line);
    // no fixed lines: the program reads what is typed in the terminal of the run, as it runs (planc-run --terminal)
    if (tools.terminal === true && tools.inputs.length === 0) args.push('--terminal');
    // the folder with the path rules of the machine the source path belongs to (Windows when windows is true), not those of
    // the machine this code runs on
    for (const dir of [(windows ? path.win32 : path.posix).dirname(file)].concat(includePaths)) {
        args.push('-I', p(dir));
    }
    args.push(p(file));
    return windows ? { command: 'wsl.exe', args: ['--', tools.run].concat(args) } : { command: tools.run, args };
}

// planc-run --on 100 for one source; windows as for runOn500Command.
export function runOn100Command(file: string, includePaths: string[], tools: Nd100Tools, windows: boolean): RunCommand {
    const p = (s: string) => (windows ? wslPath(s) : s);
    const args: string[] = ['--on', '100'];
    const opt = (name: string, value: string | undefined) => {
        if (value !== undefined && value.trim() !== '') args.push(name, value.trim());
    };
    opt('--planc', tools.planc);
    opt('--nd100x', tools.nd100x);
    opt('--image', tools.image);
    opt('--nd100-as', tools.assembler);
    for (const line of tools.inputs) args.push('--input', line);
    // no fixed lines: the program reads what is typed in the terminal of the run, as it runs (planc-run --terminal)
    if (tools.terminal === true && tools.inputs.length === 0) args.push('--terminal');
    // the SINTRAN of the run before is used again when it is still up (src/planc/run/planc_run.c, --keep-machine); not for debugging
    if (tools.keepMachine === true) args.push('--keep-machine');
    // the folder with the path rules of the machine the source path belongs to (Windows when windows is true), not those of
    // the machine this code runs on
    for (const dir of [(windows ? path.win32 : path.posix).dirname(file)].concat(includePaths)) {
        args.push('-I', p(dir));
    }
    args.push(p(file));
    return windows ? { command: 'wsl.exe', args: ['--', tools.run].concat(args) } : { command: tools.run, args };
}

// ---- run on all three: the report -------------------------------------------------------------------------------------------

export interface RunResult {
    machine: string;    // "PC", "ND-500", "ND-100"
    status: number | null;
    stdout: string;
    stderr: string;
}

// The text compared: every carriage return out, and the line ends at the very end. The gates take the same view of those bytes:
// tests/host/e2e_host.c takes out every carriage return of the host program and adds the one line end the emulator's shell
// prints, so a line end at the end and a carriage return are the terminal's and the shell's, not the program's.
export function comparable(text: string): string {
    return text.replace(/\r/g, '').replace(/\n+$/, '');
}

// The first line where two texts differ (1-based), or 0 when they are the same.
export function firstDifference(a: string, b: string): number {
    const la = comparable(a).split('\n');
    const lb = comparable(b).split('\n');
    const n = Math.max(la.length, lb.length);
    for (let i = 0; i < n; i++) {
        if (la[i] !== lb[i]) return i + 1;
    }
    return 0;
}

// The page that "PLANC: run on all three" shows: one line per pair of machines (the same, or the first line that differs, with
// both lines), then what each machine printed, then what each run said on its error output when it did not end with 0.
export function allThreeReport(file: string, results: RunResult[]): string {
    const out: string[] = [];
    out.push('PLANC: run on all three - ' + file);
    out.push('');
    out.push('Compared without carriage returns and without the line ends at the very end (as the gates compare).');
    for (let i = 0; i < results.length; i++) {
        for (let j = i + 1; j < results.length; j++) {
            const a = results[i];
            const b = results[j];
            if (a.status !== 0 || b.status !== 0) {
                out.push(a.machine + ' and ' + b.machine + ': not compared, a run did not end with 0');
                continue;
            }
            const d = firstDifference(a.stdout, b.stdout);
            if (d === 0) {
                out.push(a.machine + ' and ' + b.machine + ': the same');
            } else {
                const la = comparable(a.stdout).split('\n')[d - 1];
                const lb = comparable(b.stdout).split('\n')[d - 1];
                out.push(a.machine + ' and ' + b.machine + ': differ first on line ' + d);
                out.push('    ' + a.machine + ': ' + (la === undefined ? '(no line)' : JSON.stringify(la)));
                out.push('    ' + b.machine + ': ' + (lb === undefined ? '(no line)' : JSON.stringify(lb)));
            }
        }
    }
    for (const r of results) {
        out.push('');
        out.push('==== ' + r.machine + ' (status ' + (r.status === null ? 'none: stopped' : String(r.status)) + ') ====');
        out.push(comparable(r.stdout));
        if (r.status !== 0 && r.stderr.trim() !== '') {
            out.push('---- ' + r.machine + ', error output ----');
            out.push(r.stderr.replace(/\r/g, '').trimEnd());
        }
    }
    return out.join('\n') + '\n';
}

// The path a WSL setting gets from a file picked in the Windows dialog (the ND-lang settings window, settingsview.ts): a file
// under the WSL share (\\wsl.localhost\<distro>\... or \\wsl$\<distro>\...) gives its Linux path, a file on a drive its /mnt path.
export function pickedToWsl(fsPath: string): string {
    const m = /^\\\\(?:wsl\.localhost|wsl\$)\\[^\\]+(\\.*)?$/i.exec(fsPath);
    if (m !== null) return (m[1] ?? '\\').replace(/\\/g, '/');
    return wslPath(fsPath);
}


// A program that came inside the package, made runnable. On Linux and Mac a program needs its "may be run" flag, and a package
// zipped on Windows (scripts/package.js --target linux-x64 run there) has lost it: chmod on a Windows disk does nothing, so the
// Linux system refused to start the programs. The flag is set here, the first time the program is picked. If that fails the
// path is still returned, and starting it gives the system's own error, which the caller shows (nothing is hidden).
export function runnable(file: string): string {
    if (process.platform === 'win32') return file;
    try {
        const mode = fs.statSync(file).mode;
        if ((mode & 0o111) === 0) fs.chmodSync(file, mode | 0o755);
    } catch {
        // the start of the program reports the real problem (missing file, no permission)
    }
    return file;
}

// ---- debugging on the ND-100 -----------------------------------------------------------------------------------------------
//
// planc-run --on 100 --debug PORT --work WORK starts nd100x with its debugger on PORT; the CPU waits at address 0 until the
// client attaches and continues, then SINTRAN boots and the program is loaded and started (src/planc/run/planc_run.c). planc-run
// writes the source map WORK/NAME.srcmap before the boot (aout2brf -S); the attach request names it, the source, and
// programFromFirstStop: the breakpoints follow the program (level and page table) of the first breakpoint that stops
// (nd100x src/cpu/cpu_bkpt.c).

// The command line of a debug run: the one of run on ND-100, with --debug and --work in front of the source.
export function debugOn100Command(file: string, includePaths: string[], tools: Nd100Tools, windows: boolean, port: number, work: string): RunCommand {
    const line = runOn100Command(file, includePaths, tools, windows);
    // the -I folders and the source are the last arguments; --debug and --work go in front of them
    const at = line.args.indexOf('-I');
    line.args.splice(at, 0, '--debug', String(port), '--work', work);
    return line;
}

// The radix the debuggers show whole numbers in (setting ndlang.debug.radix, the attach argument "radix" of nd100x and
// nd500x; docs/debug-types.md "Radix"): octal as the ND tools print them (177773B), decimal (-5) or hex (0FFFBH).
export type DebugRadix = 'octal' | 'decimal' | 'hex';
export const DEBUG_RADIXES: DebugRadix[] = ['octal', 'decimal', 'hex'];

// The radix of a setting value: octal, decimal or hex; anything else is the default, octal.
export function debugRadix(value: unknown): DebugRadix {
    return value === 'decimal' || value === 'hex' ? value : 'octal';
}

// The debug-console command that switches a running session to `radix` (nd100x and nd500x read it from an evaluate request
// with context "repl" and answer "radix <word>").
export function radixConsoleCommand(radix: DebugRadix): { expression: string; context: string } {
    return { expression: 'radix ' + radix, context: 'repl' };
}

// What the attach request of a PLANC debug session carries (nd100x cmd_attach_callback): the map planc-run writes into WORK,
// the source as planc-run was given it (the map names that path), the program from the first stop, and the radix. work is a
// path of the system planc-run runs on (inside WSL on Windows).
export function plancAttachArguments(file: string, work: string, windows: boolean, radix: DebugRadix = 'octal'): { mapFile: string; sourceFile: string; programFromFirstStop: boolean; radix: DebugRadix } {
    const name = (windows ? path.win32 : path.posix).basename(file).replace(/\.[^.]*$/, '');
    return { mapFile: path.posix.join(work.replace(/\\/g, '/'), name + '.srcmap'), sourceFile: windows ? wslPath(file) : file, programFromFirstStop: true, radix };
}

// ---- debugging on the ND-500 -----------------------------------------------------------------------------------------------
//
// planc-run --on 500 --debug PORT --work WORK builds the program with -g, links it with ndlink -m WORK/NAME.map (the source
// map, src/ndtools/ndlink/srcmap.h) and starts nd500x with --dap PORT --dap-wait: nothing runs until the client has attached and sent
// configurationDone. It says "planc-run: attach now" on its standard error before nd500x starts (src/planc/run/planc_run.c).

// The command line of a debug run on the ND-500: the one of run on ND-500, with --debug and --work in front of the folders.
export function debugOn500Command(file: string, includePaths: string[], tools: Nd500Tools, windows: boolean, port: number, work: string): RunCommand {
    const line = runOn500Command(file, includePaths, tools, windows);
    const at = line.args.indexOf('-I');
    line.args.splice(at, 0, '--debug', String(port), '--work', work);
    return line;
}

// The attach request of an ND-500 debug session (libdap reads mapFile, sourceFile and radix; nd500x src/debugger/dap_adapter.c
// loads the map): the map planc-run writes into WORK, the source as planc-run was given it, and the radix.
export function plancAttachArguments500(file: string, work: string, windows: boolean, radix: DebugRadix = 'octal'): { mapFile: string; sourceFile: string; radix: DebugRadix } {
    const name = (windows ? path.win32 : path.posix).basename(file).replace(/\.[^.]*$/, '');
    return { mapFile: path.posix.join(work.replace(/\\/g, '/'), name + '.map'), sourceFile: windows ? wslPath(file) : file, radix };
}

// ---- a crash dump ------------------------------------------------------------------------------------------------------------
//
// nd100x and nd500x open the dump of a program that has ended (NAME-001.DUMP; ndmonlib docs/dump-files.md) with --dump FILE
// --dap PORT: nothing runs, the debugger looks at the program where it stopped. They say DUMP_READY when they listen, and
// serve one client after the other until they are stopped.

export const DUMP_READY = /^DAP server listening on port \d+/m;

// The machine a dump is of, from the first line of the file (NDDUMP 1 100 ...); undefined: not a dump.
export function dumpMachine(head: string): '100' | '500' | undefined {
    const m = /^NDDUMP \d+ (100|500)(?!\d)/.exec(head);
    return m === null ? undefined : m[1] as '100' | '500';
}

// The command line. windows: the emulator is the one inside WSL, started through wsl.exe.
export function dumpCommand(file: string, emulator: string, windows: boolean, port: number): RunCommand {
    const args = ['--dump', windows ? wslPath(file) : file, '--dap', String(port)];
    return windows ? { command: 'wsl.exe', args: ['--', emulator, ...args] } : { command: emulator, args };
}

// What the attach request carries: the radix, and the map and the source when the configuration names them (an ND-500 dump's
// frames are addresses without the map).
export function dumpAttachArguments(mapFile: string | undefined, sourceFile: string | undefined, windows: boolean, radix: DebugRadix): Record<string, unknown> {
    const p = (f: string): string => (windows ? wslPath(f) : f);
    return {
        ...(mapFile ? { mapFile: p(mapFile) } : {}),
        ...(sourceFile ? { sourceFile: p(sourceFile) } : {}),
        radix
    };
}

// A request on its way to the emulator. A dump is attached to: the emulators refuse launch, which would start a program. So the
// launch of debug type npl goes out as attach too.
export function dumpRequest(message: Record<string, unknown>, attach: Record<string, unknown>): Record<string, unknown> {
    if (message.type !== 'request' || (message.command !== 'attach' && message.command !== 'launch')) return message;
    return { ...message, command: 'attach', arguments: attach };
}

// The answer to it on its way back: it names the request VS Code made (launch or attach).
export function dumpAnswer(message: Record<string, unknown>, request: string): Record<string, unknown> {
    return message.type === 'response' && message.command === 'attach' ? { ...message, command: request } : message;
}

// The page shown for a .DUMP file: what it is, and for a dump the link that opens it in the debugger. No script; `uri` is the
// argument of the command ndl.debug.dump.
export function dumpPage(name: string, head: string, machine: '100' | '500' | undefined, uri: string): string {
    const html = (s: string): string => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
    const first = head.split(/\r?\n/, 1)[0].replace(/[^\x20-\x7e]/g, '.').slice(0, 200);
    const body = machine === undefined
        ? '<p>This file is not the dump of an ND program (it does not begin with NDDUMP). "Reopen Editor With..." shows it as text.</p>'
        : '<p>The dump of an ended ND-' + machine + ' program.</p><p><code>' + html(first) + '</code></p><p><a href="command:ndl.debug.dump?' +
            encodeURIComponent(JSON.stringify([uri])) + '">Open it in the debugger (' + (machine === '500' ? 'nd500x' : 'nd100x') + ')</a></p>';
    return '<!DOCTYPE html><html><head><meta http-equiv="Content-Security-Policy" content="default-src \'none\'"></head><body><h2>' + html(name) + '</h2>' + body + '</body></html>';
}

// The Windows path of a WSL path under /mnt/<drive>/ (the reverse of wslPath); any other path is given back as it is.
export function windowsPath(p: string): string {
    const m = /^\/mnt\/([a-z])\/(.*)$/.exec(p);
    return m === null ? p : m[1].toUpperCase() + ':\\' + m[2].replace(/\//g, '\\');
}

// A debug message with every file path in it changed by `change`: the values of the fields "path" and "sourceFile" anywhere in
// the message. On Windows the debugger in WSL knows the source by its WSL path and VS Code by its Windows path; the session
// changes each message on its way (planc.ts, the debug adapter that stands between them).
export function changePaths(message: unknown, change: (p: string) => string): unknown {
    if (Array.isArray(message)) return message.map((m) => changePaths(m, change));
    if (message === null || typeof message !== 'object') return message;
    const out: Record<string, unknown> = {};
    for (const [k, v] of Object.entries(message as Record<string, unknown>)) {
        out[k] = (k === 'path' || k === 'sourceFile') && typeof v === 'string' ? change(v) : changePaths(v, change);
    }
    return out;
}

// ---- debugging on the PC ----------------------------------------------------------------------------------------------------
//
// planc-run --on host --debug PORT --work WORK builds the program with planc -g (the #line lines, and the views DATA and
// LOCALS of the module's data and a routine's named locals, src/planc/be-c/emit_c.c) and cc -g -O0, and starts it under gdbserver on
// localhost:PORT; gdbserver says "Listening on port PORT" on its standard error when it is ready (src/planc/run/planc_run.c). VS
// Code's own C debugger (the cppdbg type of the extension ms-vscode.cpptools) then starts gdb, which connects there. Why
// cppdbg and not the debug protocol inside gdb (gdb -i dap): that needs gdb 14 or later built with Python, and neither gdb
// that was measured has it - gdb 12.1 of Ubuntu 22.04 says "Interpreter `dap' unrecognized", gdb 17.2 of w64devkit says
// "Python scripting is not supported in this copy of GDB" (2026-11-23). cppdbg drives both through gdb's machine interface.

export interface HostDebugTools {
    gdb: string;        // the gdb VS Code's C debugger starts
    gdbserver: string;  // the gdbserver planc-run starts the program under
}

// gdb and gdbserver: the settings when set; else, when the C compiler is a path (w64devkit: its bin\gcc.exe), the programs
// in the same folder (w64devkit has gdb.exe and gdbserver.exe beside gcc.exe); else the bare names (the PATH).
export function hostDebugTools(cc: string, gdbSetting: string, gdbserverSetting: string, windows: boolean): HostDebugTools {
    const exe = windows ? '.exe' : '';
    const folder = /[\\/]/.test(cc) ? (windows ? path.win32.dirname(cc) : path.posix.dirname(cc)) : '';
    const beside = (name: string) => (folder === '' ? name + exe : (windows ? path.win32.join(folder, name + exe) : path.posix.join(folder, name)));
    return {
        gdb: gdbSetting.trim() !== '' ? gdbSetting.trim() : beside('gdb'),
        gdbserver: gdbserverSetting.trim() !== '' ? gdbserverSetting.trim() : beside('gdbserver')
    };
}

// The command line of a debug run on the PC: the one of run on PC, with --debug, --work and --gdbserver in front of the folders.
export function debugOnHostCommand(file: string, includePaths: string[], tools: RunTools, gdbserver: string, port: number, work: string): RunCommand {
    const line = runOnHostCommand(file, includePaths, tools);
    const at = line.args.indexOf('-I');
    line.args.splice(at, 0, '--debug', String(port), '--work', work, '--gdbserver', gdbserver);
    return line;
}

// The program planc-run builds: WORK/NAME, NAME the file name of the source without its extension (base_name in
// src/planc/run/planc_run.c), with .exe on Windows.
export function hostProgram(file: string, work: string, windows: boolean): string {
    const name = path.basename(file.replace(/\\/g, '/')).replace(/\.[^.]*$/, '');
    return windows ? path.win32.join(work, name + '.exe') : path.posix.join(work, name);
}

// The line on gdbserver's standard error that says it listens on `port`.
export function gdbserverListening(said: string, port: number): boolean {
    return new RegExp('^Listening on port ' + port + '\\b', 'm').test(said);
}

// The debug configuration of VS Code's C debugger for a program that waits under gdbserver on localhost:PORT. gdb loads the
// program file for its symbols and connects; the program is already started (by gdbserver), so stopAtEntry is false and it
// runs to the first breakpoint. The variables view shows DATA (the module's data) and LOCALS (the named locals of the routine)
// as structs; the PLANC lines come from the #line lines, so breakpoints are set in the .PLNC file itself.
export function cppdbgConfiguration(file: string, program: string, gdb: string, port: number): Record<string, unknown> {
    return {
        type: 'cppdbg',
        request: 'launch',
        name: 'Debug PLANC on the PC',
        program,
        cwd: path.dirname(program),
        MIMode: 'gdb',
        miDebuggerPath: gdb,
        miDebuggerServerAddress: 'localhost:' + port,
        stopAtEntry: false,
        externalConsole: false,
        plancSourceFile: file
    };
}
