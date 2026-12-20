// PLANC in the editor: starts the planc compiler in its editor mode (planc --lsp) for PLANC files and restarts it when one
// of its settings changes. Moved here from the separate PLANC extension (vscode/, 0.1.0) so that one extension serves NPL,
// MAC and PLANC.
//
// The server publishes the diagnostics and the semantic colouring; this file computes nothing of its own. If the server
// cannot be started the extension says so once and the TextMate colouring stays.
//
// Where the program comes from, in this order: the setting planc.serverPath; the planc program inside the package
// (bin/<platform>-<arch>/planc, put there by scripts/package.js); the bare name planc on the PATH. The same rule as npl.

import * as fs from 'fs';
import * as os from 'os';
import * as path from 'path';
import * as vscode from 'vscode';
import { giveLineMap, registerAsmLink, registerGivenLink, showStoppedLine } from './asmlink';
import { buildAsmLineMap } from './asmlines';
import { nd500AssembleCommand, nd500Listing, nd500ListingOwners } from './asmlisting';
import {
    LanguageClient,
    LanguageClientOptions,
    ServerOptions,
    TransportKind
} from 'vscode-languageclient/node';
import * as childProcess from 'child_process';
import * as net from 'net';
import { DEBUG_RADIXES, RunCommand, RunResult, allThreeReport, bundledRuntime, changePaths, cppdbgConfiguration, debugOn100Command, debugOn500Command, debugOnHostCommand, debugRadix, dumpAnswer, dumpAttachArguments, dumpCommand, dumpMachine, dumpPage, dumpRequest, DUMP_READY, gdbserverListening, hostDebugTools, hostProgram, plancAttachArguments, plancAttachArguments500, radixConsoleCommand, runnable, runOn100Command, runOn500Command, runOnHostCommand, windowsPath, wslPath } from './plancrun';

let client: LanguageClient | undefined;
let extensionPath = '';

// The program to start: see the head of this file.
export function plancCommand(): string {
    const configured = vscode.workspace.getConfiguration('planc').get<string>('serverPath', '').trim();
    if (configured !== '') return configured;
    const exe = process.platform === 'win32' ? 'planc.exe' : 'planc';
    const bundled = path.join(extensionPath, 'bin', `${process.platform}-${process.arch}`, exe);
    return fs.existsSync(bundled) ? runnable(bundled) : 'planc';
}

// The directories of the setting planc.includePaths. A path that is not absolute is taken from the first workspace folder,
// because the server's own working directory is whatever the editor was started in.
export function plancIncludePaths(): string[] {
    const configured = vscode.workspace.getConfiguration('planc').get<string[]>('includePaths', []);
    const folders = vscode.workspace.workspaceFolders;
    const root = folders !== undefined && folders.length > 0 ? folders[0].uri.fsPath : undefined;
    const result: string[] = [];
    for (const entry of configured) {
        if (typeof entry !== 'string' || entry.length === 0) continue;
        result.push(path.isAbsolute(entry) || root === undefined ? entry : path.join(root, entry));
    }
    return result;
}

// The machine of the setting planc.target, as a number for the server: 100 or 500.
export function plancTarget(): number {
    return vscode.workspace.getConfiguration('planc').get<string>('target', '500') === '100' ? 100 : 500;
}

// The setting planc.messages for the server: "modern" (plain texts, the default) or "nd" (the real compiler's texts).
export function plancMessages(): string {
    return vscode.workspace.getConfiguration('planc').get<string>('messages', 'modern') === 'nd' ? 'nd' : 'modern';
}

async function startServer(): Promise<void> {
    const command = plancCommand();
    // planc --lsp speaks the protocol on its standard input and output.
    const serverOptions: ServerOptions = { command: command, args: ['--lsp'], transport: TransportKind.stdio };
    const clientOptions: LanguageClientOptions = {
        // Files on disk and files that have not been saved yet.
        documentSelector: [
            { scheme: 'file', language: 'planc' },
            { scheme: 'untitled', language: 'planc' }
        ],
        // The server reads the include directories from this field of "initialize", once (src/planc/lsp/server.c).
        // and the target (planc.target, 100 or 500), which sets what $TARGET-MACHINE gives.
        // and which texts the messages have (planc.messages: modern or nd).
        initializationOptions: { includePaths: plancIncludePaths(), target: plancTarget(), messages: plancMessages() },
        // The server keeps a list of the declarations of every PLANC file under the workspace folders (workspace
        // symbol search) and reads a file again when it is made, changed or deleted: these events come from here
        // (workspace/didChangeWatchedFiles). The server registers no watcher itself.
        synchronize: { fileEvents: vscode.workspace.createFileSystemWatcher('**/*.{PLNC,plnc}') }
    };
    const started = new LanguageClient('planc', 'PLANC language server', serverOptions, clientOptions);
    client = started;
    try {
        await started.start();
    } catch (error) {
        client = undefined;
        const reason = error instanceof Error ? error.message : String(error);
        void vscode.window.showErrorMessage(
            `PLANC: the language server "${command}" could not be started (${reason}). ` +
            'Set planc.serverPath to the planc program, or install the package for your platform. Basic colouring still works.');
    }
}

async function stopServer(): Promise<void> {
    const running = client;
    client = undefined;
    if (running !== undefined) {
        try {
            await running.stop();
        } catch {
            // A server that never started cannot be stopped; nothing to do.
        }
    }
}

// A program of the package (bin/<platform>-<arch>/NAME), the setting planc.SETTING when it is set, else the bare name (the PATH).
function plancTool(setting: string, name: string): string {
    const configured = vscode.workspace.getConfiguration('planc').get<string>(setting, '').trim();
    if (configured !== '') return configured;
    const exe = process.platform === 'win32' ? name + '.exe' : name;
    const bundled = path.join(extensionPath, 'bin', `${process.platform}-${process.arch}`, exe);
    return fs.existsSync(bundled) ? runnable(bundled) : name;
}

// The PLANC file of the editor, saved; undefined after a message when there is none.
async function plancFileFor(title: string): Promise<string | undefined> {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || editor.document.languageId !== 'planc' || editor.document.uri.scheme !== 'file') {
        void vscode.window.showErrorMessage(title + ' needs a PLANC file that is saved on disk.');
        return undefined;
    }
    if (editor.document.isDirty && !(await editor.document.save())) return undefined;
    return editor.document.uri.fsPath;
}

// The command line of each machine, from the settings. On the ND-500 and the ND-100 under Windows planc-run is the one inside
// WSL (planc.wsl.runProgram), started through wsl.exe: undefined after a message when that setting is empty.
function hostLine(file: string): RunCommand {
    const cc = vscode.workspace.getConfiguration('planc').get<string>('tools.cc', 'gcc').trim() || 'gcc';
    return runOnHostCommand(file, plancIncludePaths(), {
        run: plancTool('tools.run', 'planc-run'), planc: plancCommand(), cc, runtime: bundledRuntime(extensionPath)
    });
}

function emulatorRun(title: string, tools: string): string | undefined {
    const windows = process.platform === 'win32';
    const run = windows ? vscode.workspace.getConfiguration('planc').get<string>('wsl.runProgram', '').trim() : plancTool('tools.run', 'planc-run');
    if (run === '') {
        void vscode.window.showErrorMessage(title + ' on Windows needs planc.wsl.runProgram: the planc-run of a build inside WSL (' +
            tools + ' are built for Linux).');
        return undefined;
    }
    return run;
}

// terminal: true for a run in a terminal of its own (runInTerminal): with planc.nd500.input empty the program reads that terminal.
// false for run on all three, which gives the programs no terminal.
function nd500Line(file: string, title: string, terminal: boolean): RunCommand | undefined {
    const run = emulatorRun(title, 'nd500-as and nd500x');
    if (run === undefined) return undefined;
    const c = vscode.workspace.getConfiguration('planc');
    const windows = process.platform === 'win32';
    return runOn500Command(file, plancIncludePaths(), {
        run,
        // on Windows the planc of the WSL build is the one planc-run knows; the Windows planc.exe cannot run inside WSL
        planc: windows ? undefined : plancCommand(),
        nd500x: c.get<string>('nd500.nd500x', ''),
        sintranRoot: c.get<string>('nd500.sintranRoot', ''),
        plancLib: c.get<string>('nd500.plancLib', ''),
        assembler: c.get<string>('nd500.assembler', ''),
        libraries: c.get<string[]>('nd500.libraries', []),
        inputs: c.get<string[]>('nd500.input', []),
        terminal
    }, windows);
}

function nd100Line(file: string, title: string, terminal: boolean): RunCommand | undefined {
    const run = emulatorRun(title, 'nd100-as and nd100x');
    if (run === undefined) return undefined;
    const c = vscode.workspace.getConfiguration('planc');
    const windows = process.platform === 'win32';
    return runOn100Command(file, plancIncludePaths(), {
        run,
        planc: windows ? undefined : plancCommand(),
        nd100x: c.get<string>('nd100.nd100x', ''),
        image: c.get<string>('nd100.image', ''),
        assembler: c.get<string>('nd100.assembler', ''),
        inputs: c.get<string[]>('nd100.input', []),
        terminal,
        keepMachine: c.get<boolean>('nd100.keepMachine', true)
    }, windows);
}

// One run in a terminal of its own: what the program prints shows there, and what is typed there goes to the process (the task's
// terminal hands the keys to its standard input): on the PC the program reads it; on the ND-500 and the ND-100 planc-run --terminal
// passes it to the emulator while the program runs (src/planc/run/planc_run.c), unless planc.nd500.input / planc.nd100.input give fixed lines.
async function runInTerminal(kind: string, label: string, file: string, line: RunCommand): Promise<void> {
    const task = new vscode.Task({ type: 'planc', command: kind, file }, vscode.TaskScope.Workspace,
        label + ': ' + path.basename(file), 'planc', new vscode.ProcessExecution(line.command, line.args));
    task.presentationOptions = { reveal: vscode.TaskRevealKind.Always, focus: true, clear: true, panel: vscode.TaskPanelKind.Dedicated };
    await vscode.tasks.executeTask(task);
}

// PLANC: run on PC. planc-run compiles the file to C, builds it and runs it; planc's messages show in the terminal too.
async function runOnHost(): Promise<void> {
    const file = await plancFileFor('PLANC: run on PC');
    if (file !== undefined) await runInTerminal('runOnHost', 'run on PC', file, hostLine(file));
}

// PLANC: run on ND-500. planc-run --on 500 compiles the file for the ND-500, assembles it with nd500-as, links it with ndlink
// and the real PLANC-LIB, and runs it under nd500x in a SINTRAN root of its own.
async function runOn500(): Promise<void> {
    const file = await plancFileFor('PLANC: run on ND-500');
    const line = file !== undefined ? nd500Line(file, 'PLANC: run on ND-500', true) : undefined;
    if (file !== undefined && line !== undefined) await runInTerminal('runOn500', 'run on ND-500', file, line);
}

// PLANC: run on ND-100. planc-run --on 100 compiles the file for the ND-100, assembles it with nd100-as, makes the BRF object,
// boots SINTRAN III on nd100x from a copy of the pack image, loads the object with the real BRF-LINKER and PLANC-1BANK and runs
// it. One boot per run, so it takes longer than the other two (about 20 to 30 seconds, measured 2026-11-02).
async function runOn100(): Promise<void> {
    const file = await plancFileFor('PLANC: run on ND-100');
    const line = file !== undefined ? nd100Line(file, 'PLANC: run on ND-100', true) : undefined;
    if (file !== undefined && line !== undefined) await runInTerminal('runOn100', 'run on ND-100', file, line);
}

// ---- PLANC: debug on the ND-100 (debug type planc) ------------------------------------------------------------------------
//
// F5 on a PLANC file, or the command: planc-run --on 100 --debug PORT (plancrun.ts, debugOn100Command) builds the program with
// the line entries, writes its source map and starts nd100x with its debugger on PORT; this session connects to that port and
// sends attach with the map (plancAttachArguments). The debug adapter is the one inside nd100x, as for NPL; the session below
// only carries the messages between VS Code and that port, changes the file paths on the way on Windows (the debugger runs in
// WSL and knows the WSL paths). The session connects only when planc-run says "planc100-oracle: attach now" on its standard
// error: SINTRAN has booted and the program is loaded by then (nd100x runs with --debugger-no-pause), and the script starts the
// program after nd100x says the client sent configurationDone. Attached before the boot, a breakpoint stopped in SINTRAN's
// code at the program's addresses (docs/BUGS.md P4).

const plancRuns = new Map<string, childProcess.ChildProcess>(); // debug session id -> its planc-run

// The work folder of a debug run, on the system planc-run runs on: inside WSL on Windows (the pack image is copied there; a
// folder on the Windows disk would make that slow).
function debugWork(windows: boolean): string {
    return windows ? '/tmp/planc-debug-vscode' : path.join(os.tmpdir(), 'planc-debug-vscode');
}

class PlancDebugConfigurationProvider implements vscode.DebugConfigurationProvider {
    resolveDebugConfiguration(folder: vscode.WorkspaceFolder | undefined, config: vscode.DebugConfiguration): vscode.ProviderResult<vscode.DebugConfiguration> {
        if (!config.type && !config.request && !config.name) {
            const editor = vscode.window.activeTextEditor;
            if (editor === undefined || editor.document.languageId !== 'planc') {
                void vscode.window.showInformationMessage('PLANC: open the PLANC file to debug first.');
                return undefined;
            }
            // F5 with no launch.json: the machine of the setting planc.target
            const on500 = plancTarget() === 500;
            config.type = 'planc';
            config.request = 'attach';
            config.name = on500 ? 'Debug PLANC on the ND-500' : 'Debug PLANC on the ND-100';
            config.sourceFile = editor.document.uri.fsPath;
            config.machine = on500 ? '500' : '100';
        }
        if (typeof config.dump === 'string') {
            config.port = config.port ?? 4712;
            return config;
        }
        if (String(config.machine) === 'host') {
            // the PC: no session of this type; debugOnPc builds, starts gdbserver and opens a cppdbg session
            const file = typeof config.sourceFile === 'string' ? config.sourceFile : vscode.window.activeTextEditor?.document.uri.fsPath;
            void debugOnPc(file, typeof config.port === 'number' ? config.port : PC_DEBUG_PORT);
            return undefined;
        }
        config.port = config.port ?? 4712;
        return config;
    }
}

// Carries the messages between VS Code and the debugger of nd100x (Content-Length framed JSON on the socket).
class PlancDebugSession implements vscode.DebugAdapter {
    private readonly emitter = new vscode.EventEmitter<vscode.DebugProtocolMessage>();
    readonly onDidSendMessage = this.emitter.event;
    private buf = Buffer.alloc(0);

    // dump: the request VS Code makes ("launch" or "attach") when the session looks at a dump; undefined for a program that runs
    constructor(private readonly socket: net.Socket, private readonly attach: Record<string, unknown>, private readonly windows: boolean,
        private readonly dump?: string) {
        socket.on('data', (d: Buffer) => this.received(d));
        socket.on('close', () => this.emitter.fire({ type: 'event', event: 'terminated', seq: 0 } as vscode.DebugProtocolMessage));
    }

    private received(d: Buffer): void {
        this.buf = Buffer.concat([this.buf, d]);
        for (;;) {
            const split = this.buf.indexOf('\r\n\r\n');
            if (split < 0) return;
            const m = /Content-Length: (\d+)/i.exec(this.buf.subarray(0, split).toString());
            if (m === null) { this.buf = this.buf.subarray(split + 4); continue; }
            const n = Number(m[1]);
            if (this.buf.length < split + 4 + n) return;
            let msg = JSON.parse(this.buf.subarray(split + 4, split + 4 + n).toString('utf8')) as Record<string, unknown>;
            if (this.dump !== undefined) msg = dumpAnswer(msg, this.dump);
            this.buf = this.buf.subarray(split + 4 + n);
            this.emitter.fire((this.windows ? changePaths(msg, windowsPath) : msg) as vscode.DebugProtocolMessage);
        }
    }

    private write(msg: unknown): void {
        const b = Buffer.from(JSON.stringify(msg), 'utf8');
        this.socket.write(Buffer.concat([Buffer.from('Content-Length: ' + b.length + '\r\n\r\n'), b]));
    }

    handleMessage(message: vscode.DebugProtocolMessage): void {
        const msg = message as Record<string, unknown>;
        if (this.dump !== undefined) {
            const out = dumpRequest(msg, this.attach);
            this.write(this.windows && out === msg ? changePaths(out, wslPath) : out);
            return;
        }
        if (msg.type === 'request' && msg.command === 'attach') {
            msg.arguments = { ...(msg.arguments as Record<string, unknown>), ...this.attach };
        }
        this.write(this.windows ? changePaths(msg, wslPath) : msg);
    }

    dispose(): void {
        this.socket.destroy();
        this.emitter.dispose();
    }
}

// How long the boot and the load may take before planc-run says "attach now" (the tests wait as long: tests/nd100debug/dap_lib.js)
const ATTACH_WAIT_SECONDS = 900;

// Waits until the text planc-run wrote to its standard error has a line that matches `ready`: "planc100-oracle: attach now"
// on the ND-100 (tools/oracle/planc100-oracle.sh), "planc-run: attach now" on the ND-500 (src/planc/run/planc_run.c); false when it
// does not come in `seconds` or planc-run ended.
async function attachNow(said: () => string, ready: RegExp, seconds: number, gone: () => boolean): Promise<boolean> {
    const end = Date.now() + seconds * 1000;
    while (!ready.test(said())) {
        if (gone() || Date.now() > end) return false;
        await new Promise((r) => setTimeout(r, 200));
    }
    return true;
}

// Connects to the port, trying for `seconds` (planc-run compiles and copies the pack image before nd100x listens).
async function connectPort(port: number, seconds: number, gone: () => boolean): Promise<net.Socket | undefined> {
    for (let tries = 0; tries < seconds * 10 && !gone(); tries++) {
        const s = await new Promise<net.Socket | undefined>((resolve) => {
            const c = net.connect(port, '127.0.0.1');
            c.on('connect', () => resolve(c));
            c.on('error', () => resolve(undefined));
        });
        if (s !== undefined) return s;
        await new Promise((r) => setTimeout(r, 100));
    }
    return undefined;
}

// The first bytes of a file as text; '' when it cannot be read.
function fileHead(file: string): string {
    try {
        const fd = fs.openSync(file, 'r');
        try {
            const b = Buffer.alloc(256);
            return b.subarray(0, fs.readSync(fd, b, 0, b.length, 0)).toString('latin1');
        } finally {
            fs.closeSync(fd);
        }
    } catch {
        return '';
    }
}

// The emulator a dump is opened in, for debug type planc: the setting, on Linux then the environment variable that planc-run
// reads, then the name on the PATH (on Windows the setting and the PATH are those inside WSL).
function dumpEmulator(machine: '100' | '500'): string {
    const name = machine === '500' ? 'nd500x' : 'nd100x';
    const set = vscode.workspace.getConfiguration('planc').get<string>(machine === '500' ? 'nd500.nd500x' : 'nd100.nd100x', '').trim();
    const env = process.platform === 'win32' ? undefined : process.env[name.toUpperCase()];
    return set || env || name;
}

// A session with the attribute "dump" (debug types npl and planc): the emulator of the dump's machine is started with --dump FILE
// --dap PORT, and the session attaches to it. The emulator is stopped when the session ends (plancRuns).
export async function dumpDescriptor(session: vscode.DebugSession, nd100x?: string): Promise<vscode.DebugAdapterDescriptor | undefined> {
    const cfg = session.configuration;
    const file = String(cfg.dump);
    const port: number = cfg.port ?? 4712;
    const machine = dumpMachine(fileHead(file));
    if (machine === undefined) {
        void vscode.window.showErrorMessage('NDL: ' + file + ' is not the dump of an ND program (or cannot be read).');
        return undefined;
    }
    const name = machine === '500' ? 'nd500x' : 'nd100x';
    const local = machine === '100' ? nd100x : undefined;   // debug type npl: an nd100x of this computer
    const windows = local === undefined && process.platform === 'win32';
    const line = dumpCommand(file, local ?? dumpEmulator(machine), windows, port);
    const out = vscode.window.createOutputChannel('ND dump');
    out.appendLine('> ' + line.command + ' ' + line.args.join(' '));
    const proc = childProcess.spawn(line.command, line.args, { stdio: ['ignore', 'pipe', 'pipe'], detached: !windows });
    plancRuns.set(session.id, proc);
    let gone = false;
    let said = '';
    const heard = (d: Buffer): void => { const s = d.toString('latin1'); said += s; out.append(s); };
    proc.stdout?.on('data', heard);
    proc.stderr?.on('data', heard);
    proc.on('error', (e: Error) => { gone = true; out.appendLine(name + ' could not be started: ' + e.message); });
    proc.on('exit', (code) => { gone = true; plancRuns.delete(session.id); out.appendLine(name + ' ended with ' + String(code)); });
    const socket = await attachNow(() => said, DUMP_READY, 20, () => gone) ? await connectPort(port, 5, () => gone) : undefined;
    if (socket === undefined) {
        if (!gone) proc.kill();
        void vscode.window.showErrorMessage('NDL: ' + name + ' did not open ' + file + ': ' + said.trim().slice(0, 300) + ' (see the output "ND dump").');
        return undefined;
    }
    const radix = debugRadix(cfg.radix ?? vscode.workspace.getConfiguration('ndlang').get('debug.radix'));
    return new vscode.DebugAdapterInlineImplementation(new PlancDebugSession(socket,
        dumpAttachArguments(cfg.mapFile, cfg.sourceFile, windows, radix), windows, cfg.request));
}

// NDL: open a crash dump in the debugger - the file of the page or of the explorer, else one the user picks.
async function debugDump(what?: vscode.Uri | string): Promise<void> {
    let file = typeof what === 'string' ? vscode.Uri.parse(what).fsPath : what?.fsPath;
    if (file === undefined) {
        const picked = await vscode.window.showOpenDialog({ title: 'The dump to open in the debugger', filters: { 'ND dumps': ['DUMP', 'dump'], 'All files': ['*'] } });
        file = picked?.[0]?.fsPath;
    }
    if (file === undefined) return;
    await vscode.debug.startDebugging(vscode.workspace.workspaceFolders?.[0],
        { type: 'planc', request: 'attach', name: 'Dump ' + path.basename(file), dump: file });
}

// The page of a .DUMP file (custom editor ndl.dump): it offers the debugger.
const dumpEditor: vscode.CustomReadonlyEditorProvider = {
    openCustomDocument: (uri) => ({ uri, dispose: () => undefined }),
    resolveCustomEditor: (document, panel) => {
        const head = fileHead(document.uri.fsPath);
        panel.webview.options = { enableCommandUris: ['ndl.debug.dump'] };
        panel.webview.html = dumpPage(path.basename(document.uri.fsPath), head, dumpMachine(head), document.uri.toString());
    }
};

class PlancDebugAdapterFactory implements vscode.DebugAdapterDescriptorFactory {
    async createDebugAdapterDescriptor(session: vscode.DebugSession): Promise<vscode.DebugAdapterDescriptor | undefined> {
        const cfg = session.configuration;
        if (typeof cfg.dump === 'string') return dumpDescriptor(session);
        const file: string | undefined = cfg.sourceFile;
        const port: number = cfg.port ?? 4712;
        if (file === undefined) return undefined;
        // the machine: "500" debugs under nd500x, anything else (the old configurations have no machine) under nd100x
        const on500 = String(cfg.machine ?? '100') === '500';
        const emulator = on500 ? 'nd500x' : 'nd100x';
        const run = on500 ? emulatorRun('PLANC: debug on the ND-500', 'nd500-as and nd500x')
            : emulatorRun('PLANC: debug on the ND-100', 'nd100-as and nd100x');
        if (run === undefined) return undefined;
        const windows = process.platform === 'win32';
        const c = vscode.workspace.getConfiguration('planc');
        const work = debugWork(windows);
        const line = on500
            ? debugOn500Command(file, plancIncludePaths(), {
                run,
                planc: windows ? undefined : plancCommand(),
                nd500x: c.get<string>('nd500.nd500x', ''),
                sintranRoot: c.get<string>('nd500.sintranRoot', ''),
                plancLib: c.get<string>('nd500.plancLib', ''),
                assembler: c.get<string>('nd500.assembler', ''),
                libraries: c.get<string[]>('nd500.libraries', []),
                inputs: c.get<string[]>('nd500.input', [])
            }, windows, port, work)
            : debugOn100Command(file, plancIncludePaths(), {
                run,
                planc: windows ? undefined : plancCommand(),
                nd100x: c.get<string>('nd100.nd100x', ''),
                image: c.get<string>('nd100.image', ''),
                assembler: c.get<string>('nd100.assembler', ''),
                inputs: c.get<string[]>('nd100.input', [])
            }, windows, port, work);
        const out = vscode.window.createOutputChannel('PLANC debug');
        out.show(true);
        out.appendLine('> ' + line.command + ' ' + line.args.join(' '));
        // a process group of its own (Linux): the stop of the session sends SIGTERM to the whole group, so the script under
        // planc-run gets it too and stops the nd100x it started, by that one's PID (tools/oracle/planc100-oracle.sh, cleanup)
        const proc = childProcess.spawn(line.command, line.args, { stdio: ['ignore', 'pipe', 'pipe'], detached: !windows });
        plancRuns.set(session.id, proc);
        let gone = false;
        let said = '';
        proc.stdout?.on('data', (d: Buffer) => out.append(d.toString('latin1')));
        proc.stderr?.on('data', (d: Buffer) => { const s = d.toString('latin1'); said += s; out.append(s); });
        proc.on('error', (e: Error) => { gone = true; out.appendLine('planc-run could not be started: ' + e.message); });
        proc.on('exit', (code) => { gone = true; plancRuns.delete(session.id); out.appendLine('planc-run ended with ' + String(code)); });
        // the boot of SINTRAN and the load take minutes; a line that STARTS with the words (planc-run's first line quotes them)
        if (!(await attachNow(() => said, on500 ? /^planc-run: attach now/m : /^planc100-oracle: attach now/m, ATTACH_WAIT_SECONDS, () => gone))) {
            if (!gone) proc.kill();
            void vscode.window.showErrorMessage('PLANC: planc-run never said "attach now" (see the output "PLANC debug").');
            return undefined;
        }
        const socket = await connectPort(port, 180, () => gone);
        if (socket === undefined) {
            void vscode.window.showErrorMessage('PLANC: the debugger of ' + emulator + ' did not come up on port ' + port + ' (see the output "PLANC debug").');
            proc.kill();
            return undefined;
        }
        const radix = debugRadix(vscode.workspace.getConfiguration('ndlang').get('debug.radix'));
        const attach = on500 ? plancAttachArguments500(file, work, windows, radix) : plancAttachArguments(file, work, windows, radix);
        return new vscode.DebugAdapterInlineImplementation(new PlancDebugSession(socket, attach, windows));
    }
}

// PLANC: debug on the ND-100, for the file that is open.
async function debugOn100(): Promise<void> {
    const file = await plancFileFor('PLANC: debug on the ND-100');
    if (file === undefined) return;
    await vscode.debug.startDebugging(vscode.workspace.workspaceFolders?.[0],
        { type: 'planc', request: 'attach', name: 'Debug PLANC on the ND-100', sourceFile: file });
}

// ---- PLANC: debug on the PC ----------------------------------------------------------------------------------------------
//
// planc-run --on host --debug PORT (plancrun.ts, debugOnHostCommand) builds the program with planc -g and cc -g -O0 and starts it
// under gdbserver; when gdbserver says it listens, a session of VS Code's own C debugger (cppdbg, extension ms-vscode.cpptools)
// starts gdb, which connects to it (cppdbgConfiguration; why not gdb -i dap: see plancrun.ts). The program's output goes to
// the output "PLANC debug"; it reads nothing (its standard input is closed).

const PC_DEBUG_NAME = 'Debug PLANC on the PC';
const PC_DEBUG_PORT = 4613;
let pcRun: childProcess.ChildProcess | undefined; // the planc-run of the PC debug session

async function debugOnPc(sourceFile?: string, port: number = PC_DEBUG_PORT): Promise<void> {
    const file = sourceFile ?? (await plancFileFor('PLANC: debug on the PC'));
    if (file === undefined) return;
    if (vscode.extensions.getExtension('ms-vscode.cpptools') === undefined) {
        void vscode.window.showErrorMessage('PLANC: debug on the PC needs the C/C++ extension (ms-vscode.cpptools): its debugger drives gdb.');
        return;
    }
    if (pcRun !== undefined && pcRun.exitCode === null) {
        void vscode.window.showErrorMessage('PLANC: a debug session on the PC is running already.');
        return;
    }
    const windows = process.platform === 'win32';
    const c = vscode.workspace.getConfiguration('planc');
    const cc = c.get<string>('tools.cc', 'gcc').trim() || 'gcc';
    const tools = hostDebugTools(cc, c.get<string>('tools.gdb', ''), c.get<string>('tools.gdbserver', ''), windows);
    const work = path.join(os.tmpdir(), 'planc-debug-pc');
    const line = debugOnHostCommand(file, plancIncludePaths(), {
        run: plancTool('tools.run', 'planc-run'), planc: plancCommand(), cc, runtime: bundledRuntime(extensionPath)
    }, tools.gdbserver, port, work);
    const out = vscode.window.createOutputChannel('PLANC debug');
    out.show(true);
    out.appendLine('> ' + line.command + ' ' + line.args.join(' '));
    const proc = childProcess.spawn(line.command, line.args, { stdio: ['ignore', 'pipe', 'pipe'] });
    pcRun = proc;
    let gone = false;
    let said = '';
    proc.stdout?.on('data', (d: Buffer) => out.append(d.toString('latin1')));
    proc.stderr?.on('data', (d: Buffer) => { const s = d.toString('latin1'); said += s; out.append(s); });
    proc.on('error', (e: Error) => { gone = true; out.appendLine('planc-run could not be started: ' + e.message); });
    proc.on('exit', (code) => { gone = true; out.appendLine('planc-run ended with ' + String(code)); });
    // the compile and the C build take seconds; gdbserver's own line says when it listens
    const end = Date.now() + 120 * 1000;
    while (!gdbserverListening(said, port)) {
        if (gone || Date.now() > end) {
            if (!gone) proc.kill();
            void vscode.window.showErrorMessage('PLANC: gdbserver did not say it listens on port ' + port + ' (see the output "PLANC debug").');
            return;
        }
        await new Promise((r) => setTimeout(r, 200));
    }
    const started = await vscode.debug.startDebugging(vscode.workspace.workspaceFolders?.[0],
        cppdbgConfiguration(file, hostProgram(file, work, windows), tools.gdb, port) as vscode.DebugConfiguration);
    if (!started && proc.exitCode === null) proc.kill();
}

// PLANC: debug on the ND-500, for the file that is open.
async function debugOn500(): Promise<void> {
    const file = await plancFileFor('PLANC: debug on the ND-500');
    if (file === undefined) return;
    await vscode.debug.startDebugging(vscode.workspace.workspaceFolders?.[0],
        { type: 'planc', request: 'attach', name: 'Debug PLANC on the ND-500', sourceFile: file, machine: '500', port: 4512 });
}

// The output panel "PLANC run" of run on all three. Every run writes into it AS IT HAPPENS: which machine starts, what the
// program and the tools print, how long it took and its status. Without it the owner saw nothing for half a minute (the
// ND-100 boots SINTRAN for every run) until the page at the end opened (2026-11-02).
let runChannel: vscode.OutputChannel | undefined;
function runPanel(): vscode.OutputChannel {
    if (runChannel === undefined) runChannel = vscode.window.createOutputChannel('PLANC run');
    return runChannel;
}

// One run with its output kept, for run on all three; what it prints is also written to the panel at once. Standard input is
// closed: the PC program reads nothing (the emulators read their input lines from the settings).
function capture(machine: string, line: RunCommand, panel: vscode.OutputChannel): Promise<RunResult> {
    const started = Date.now();
    panel.appendLine('==== ' + machine + ': started ' + new Date(started).toLocaleTimeString() + ' ====');
    panel.appendLine('$ ' + line.command + ' ' + line.args.join(' '));
    return new Promise((resolve) => {
        let stdout = '';
        let stderr = '';
        const done = (status: number | null, extra: string): void => {
            const seconds = ((Date.now() - started) / 1000).toFixed(1);
            panel.appendLine('==== ' + machine + ': ended, status ' + String(status) + ', ' + seconds + ' s ====');
            panel.appendLine('');
            resolve({ machine, status, stdout, stderr: stderr + extra });
        };
        const child = childProcess.spawn(line.command, line.args, { stdio: ['ignore', 'pipe', 'pipe'] });
        child.stdout.on('data', (d: Buffer) => { const s = d.toString('latin1'); stdout += s; panel.append(s); });
        child.stderr.on('data', (d: Buffer) => { const s = d.toString('latin1'); stderr += s; panel.append(s); });
        child.on('error', (e) => { panel.appendLine(String(e)); done(null, String(e)); });
        child.on('close', (code) => done(code, ''));
    });
}

// PLANC: run on all three. The three runs one after the other, then one page with the three outputs and, for each pair of
// machines, whether they printed the same (allThreeReport in plancrun.ts).
async function runOnAll(): Promise<void> {
    const title = 'PLANC: run on all three';
    const file = await plancFileFor(title);
    if (file === undefined) return;
    const l500 = nd500Line(file, title, false);
    const l100 = l500 !== undefined ? nd100Line(file, title, false) : undefined;
    if (l500 === undefined || l100 === undefined) return;
    const results: RunResult[] = [];
    const panel = runPanel();
    panel.clear();
    panel.appendLine(title + ' - ' + file);
    panel.appendLine('');
    panel.show(true); // shown at once, the cursor stays in the editor
    await vscode.window.withProgress({ location: vscode.ProgressLocation.Notification, title, cancellable: false }, async (progress) => {
        progress.report({ message: '1 of 3: PC' });
        results.push(await capture('PC', hostLine(file), panel));
        progress.report({ message: '2 of 3: ND-500' });
        results.push(await capture('ND-500', l500, panel));
        progress.report({ message: '3 of 3: ND-100 (SINTRAN boots, about half a minute)' });
        panel.appendLine('(the ND-100 boots SINTRAN III from a copy of the pack image first: about half a minute with no output)');
        results.push(await capture('ND-100', l100, panel));
    });
    const doc = await vscode.workspace.openTextDocument({ content: allThreeReport(file, results), language: 'plaintext' });
    await vscode.window.showTextDocument(doc, { preview: false });
}

// ---- The views beside the PLANC file: the ND-500 assembly, the ND-100 assembly and the C code for the PC ---------------------
// The same way as the NPL MAC view (extension.ts): a read-only document of its own scheme, made by running the planc program
// of the editor (plancCommand, the one inside the package on Windows) on the text in the editor, saved or not, and made again
// 250 ms after the last change. planc writes the output to a file only (-o), so the text goes into a temporary folder and the
// output is read back from there. $INCLUDE files are found from the folder of the PLANC file (-I) and planc.includePaths.
// When planc refuses the text, the view shows its messages instead.
// The ND-100 and ND-500 views are made with -g: their line marks (.stabn on the ND-100, .stabd on the ND-500) stay in the text
// and give the highlight between the PLANC file and
// the view (asmlink.ts). The C view is made with -g too: its #line lines (src/planc/be-c/emit_c.h) give its highlight. They name
// the temporary copy of the PLANC file and of the C file, as planc was run on them.

// The line planc's ND-500 back end puts between the texts of two modules (src/planc/be-nd500/emit.h, ND500_OBJECT_SEPARATOR)
const ND500_OBJECT_SEPARATOR = '# planc: next object\n';

interface PlancView { scheme: string; ending: string; language: string; args: string[]; what: string }
const PLANC_VIEWS: PlancView[] = [
    { scheme: 'planc-nd500', ending: '.nd500.s', language: 'nd500asm', args: ['-g', '--target', '500'], what: 'ND-500 assembly' },
    { scheme: 'planc-nd100', ending: '.nd100.s', language: 'nd100asm', args: ['-g', '--target', '100'], what: 'ND-100 assembly' },
    { scheme: 'planc-c', ending: '.c', language: 'c', args: ['-g', '--emit', 'c'], what: 'C code for the PC' }
];

function plancOutput(view: PlancView, source: vscode.TextDocument): Promise<string> {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'planc-view-'));
    const base = path.basename(source.uri.path).replace(/\.[^.]*$/, '') || 'UNTITLED';
    const input = path.join(dir, base + '.PLNC');
    const output = path.join(dir, base + view.ending);
    fs.writeFileSync(input, source.getText(), 'latin1');
    const args = view.args.slice();
    if (source.uri.scheme === 'file') args.push('-I', path.dirname(source.uri.fsPath));
    const extra = plancIncludePaths();
    for (let i = 0; i < extra.length; i++) args.push('-I', extra[i]);
    args.push(input, '-o', output);
    return new Promise((resolve) => {
        childProcess.execFile(plancCommand(), args, { encoding: 'latin1', windowsHide: true }, (err, stdout, stderr) => {
            try {
                if (err === null && fs.existsSync(output)) {
                    // ND-500: planc writes one text per module (src/planc/be-nd500/objpath.h: NAME.nd500.s, NAME.nd500.2.s ...);
                    // the view shows them all, joined by the line planc puts between them (ND500_OBJECT_SEPARATOR, emit.h)
                    let text = fs.readFileSync(output, 'latin1');
                    for (let k = 2; view.ending.endsWith('.s'); k++) {
                        const piece = output.slice(0, output.length - 2) + '.' + String(k) + '.s';
                        if (!fs.existsSync(piece)) break;
                        text += ND500_OBJECT_SEPARATOR + fs.readFileSync(piece, 'latin1');
                    }
                    resolve(text.replace(/\r/g, ''));
                    return;
                }
                // the messages name the temporary copy; show them under the name of the file in the editor
                const said = (String(stderr) + String(stdout)).split(input.replace(/\\/g, '/')).join(base + '.PLNC')
                    .split(input).join(base + '.PLNC');
                resolve('# ' + view.what + ': planc refused the text (' + (err !== null ? err.message.split('\n')[0] : 'no output') + ')\n' + said);
            } finally {
                fs.rmSync(dir, { recursive: true, force: true });
            }
        });
    });
}

class PlancPreview implements vscode.TextDocumentContentProvider {
    constructor(readonly view: PlancView) {}
    private readonly changed = new vscode.EventEmitter<vscode.Uri>();
    readonly onDidChange = this.changed.event;
    private readonly timers = new Map<string, NodeJS.Timeout>();

    uriFor(source: vscode.Uri): vscode.Uri {
        const name = path.basename(source.path).replace(/\.[^.]*$/, '') + this.view.ending;
        return vscode.Uri.from({ scheme: this.view.scheme, path: '/' + name, query: source.toString() });
    }

    refresh(source: vscode.Uri): void {
        const key = source.toString();
        if (!vscode.workspace.textDocuments.some((d) => d.uri.scheme === this.view.scheme && d.uri.query === key)) return;
        const old = this.timers.get(key);
        if (old !== undefined) clearTimeout(old);
        this.timers.set(key, setTimeout(() => {
            this.timers.delete(key);
            this.changed.fire(this.uriFor(source));
        }, 250));
    }

    async provideTextDocumentContent(uri: vscode.Uri): Promise<string> {
        const doc = vscode.workspace.textDocuments.find((d) => d.uri.toString() === uri.query);
        if (doc === undefined) return '# the PLANC file is not open any more\n';
        return plancOutput(this.view, doc);
    }
}

const plancPreviews: PlancPreview[] = [];

async function showPlancBeside(index: number): Promise<void> {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || editor.document.languageId !== 'planc') {
        void vscode.window.showWarningMessage('PLANC: open a PLANC file first.');
        return;
    }
    const preview = plancPreviews[index];
    const doc = await vscode.workspace.openTextDocument(preview.uriFor(editor.document.uri));
    if (doc.languageId !== preview.view.language) await vscode.languages.setTextDocumentLanguage(doc, preview.view.language);
    await vscode.window.showTextDocument(doc, { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true, preview: false });
}

// ---- The ND-500 address listing beside the PLANC file (asmlisting.ts) ----------------------------------------------------------
// The ND-500 assembly of the view above (planc -g --target 500) is assembled with nd500-as -am in a temporary folder; its map
// gives the address of every line of the text segment and its object the bytes. The assembler is the setting
// planc.nd500.assembler (on Windows a path inside WSL, started through wsl.exe), else nd500-as on the PATH. The highlight
// gives every listing line the PLANC line of the assembly line it shows (asmlink.ts, giveLineMap).
const LISTING_500_SCHEME = 'planc-nd500-lst';

function nd500Assembler(): string {
    return vscode.workspace.getConfiguration('planc').get<string>('nd500.assembler', '').trim() || 'nd500-as';
}

// What the listing is made from: the assembly text, the map, the object and the name nd500-as was given; or, as a string,
// the text to show instead (the messages of planc or of nd500-as).
interface Nd500Assembled { asm: string; map: string; obj: Buffer; name: string }

async function nd500ListingOf(source: vscode.TextDocument): Promise<Nd500Assembled | string> {
    const asm = await plancOutput(PLANC_VIEWS[0], source);
    if (/^# ND-500 assembly: planc refused/.test(asm)) return asm;
    // one object per module: the listing is made from one object, so a file of several modules is refused by name
    // rather than shown for its first module alone
    if (asm.indexOf(ND500_OBJECT_SEPARATOR) >= 0) {
        return '# ND-500 listing: this file has more than one module, and planc makes one object per module; the listing ' +
            'is built for a file of one module only\n';
    }
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'planc-lst-'));
    const name = (path.basename(source.uri.path).replace(/\.[^.]*$/, '') || 'UNTITLED') + '.nd500';
    fs.writeFileSync(path.join(dir, name + '.s'), asm, 'latin1');
    const line = nd500AssembleCommand(nd500Assembler(), name, dir, process.platform === 'win32');
    return new Promise<Nd500Assembled | string>((resolve) => {
        childProcess.execFile(line.command, line.args, { cwd: line.cwd, encoding: 'latin1', windowsHide: true, maxBuffer: 16 * 1024 * 1024 }, (err, stdout, stderr) => {
            try {
                const map = path.join(dir, name + '.map');
                const obj = path.join(dir, name + '.o');
                if (err !== null || !fs.existsSync(map) || !fs.existsSync(obj)) {
                    // nd500-as prints a [MAP-DEBUG] line on standard error for every map row (pass2.c); they are left out
                    const said = (String(stderr) + String(stdout)).split('\n').filter((l) => !/^\[MAP-DEBUG\]/.test(l)).join('\n');
                    resolve('# ND-500 listing: nd500-as wrote no map or object (' + (err !== null ? err.message.split('\n')[0] : 'no output') + ')\n' +
                        '# ' + line.command + ' ' + line.args.join(' ') + '\n' + said);
                    return;
                }
                resolve({ asm, map: fs.readFileSync(map, 'latin1'), obj: fs.readFileSync(obj), name: name + '.s' });
            } finally {
                // wsl.exe can hold its current folder for a moment after it ends (EBUSY on Windows): tried again
                fs.rmSync(dir, { recursive: true, force: true, maxRetries: 20, retryDelay: 50 });
            }
        });
    });
}

class Nd500ListingPreview implements vscode.TextDocumentContentProvider {
    private readonly changed = new vscode.EventEmitter<vscode.Uri>();
    readonly onDidChange = this.changed.event;
    private readonly timers = new Map<string, NodeJS.Timeout>();

    uriFor(source: vscode.Uri): vscode.Uri {
        const name = path.basename(source.path).replace(/\.[^.]*$/, '') + '.nd500.lst';
        return vscode.Uri.from({ scheme: LISTING_500_SCHEME, path: '/' + name, query: source.toString() });
    }

    refresh(source: vscode.Uri): void {
        const key = source.toString();
        if (!vscode.workspace.textDocuments.some((d) => d.uri.scheme === LISTING_500_SCHEME && d.uri.query === key)) return;
        const old = this.timers.get(key);
        if (old !== undefined) clearTimeout(old);
        this.timers.set(key, setTimeout(() => {
            this.timers.delete(key);
            this.changed.fire(this.uriFor(source));
        }, 250));
    }

    async provideTextDocumentContent(uri: vscode.Uri): Promise<string> {
        const doc = vscode.workspace.textDocuments.find((d) => d.uri.toString() === uri.query);
        if (doc === undefined) return '# the PLANC file is not open any more\n';
        const made = await nd500ListingOf(doc);
        if (typeof made === 'string') {
            giveLineMap(uri.toString(), made, []);
            return made;
        }
        const listing = nd500Listing(made.asm, made.map, made.obj, made.name);
        giveLineMap(uri.toString(), listing.text, nd500ListingOwners(listing.asmLines, buildAsmLineMap('planc-nd500', made.asm)));
        return listing.text;
    }
}

const nd500ListingPreview = new Nd500ListingPreview();

async function showNd500Listing(): Promise<void> {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || editor.document.languageId !== 'planc') {
        void vscode.window.showWarningMessage('PLANC: open a PLANC file first.');
        return;
    }
    const doc = await vscode.workspace.openTextDocument(nd500ListingPreview.uriFor(editor.document.uri));
    await vscode.window.showTextDocument(doc, { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true, preview: false });
}

export async function activatePlanc(context: vscode.ExtensionContext): Promise<void> {
    extensionPath = context.extensionPath;
    for (let i = 0; i < PLANC_VIEWS.length; i++) {
        const p = new PlancPreview(PLANC_VIEWS[i]);
        plancPreviews.push(p);
        if (p.view.scheme === 'planc-nd100') registerAsmLink(p.view.scheme, 'planc-nd100');
        if (p.view.scheme === 'planc-nd500') registerAsmLink(p.view.scheme, 'planc-nd500');
        if (p.view.scheme === 'planc-c') registerAsmLink(p.view.scheme, 'planc-c');
        context.subscriptions.push(vscode.workspace.registerTextDocumentContentProvider(p.view.scheme, p));
    }
    // the ND-500 listing has no marks in its text: its maker hands over the PLANC line of each of its lines
    registerGivenLink(LISTING_500_SCHEME);
    const refreshAll = (d: vscode.TextDocument): void => {
        if (d.languageId !== 'planc') return;
        for (let i = 0; i < plancPreviews.length; i++) plancPreviews[i].refresh(d.uri);
        nd500ListingPreview.refresh(d.uri);
    };
    context.subscriptions.push(
        vscode.commands.registerCommand('ndl.planc.show500', () => showPlancBeside(0)),
        vscode.commands.registerCommand('ndl.planc.show100', () => showPlancBeside(1)),
        vscode.commands.registerCommand('ndl.planc.showC', () => showPlancBeside(2)),
        vscode.commands.registerCommand('ndl.planc.show500Listing', showNd500Listing),
        vscode.workspace.registerTextDocumentContentProvider(LISTING_500_SCHEME, nd500ListingPreview),
        vscode.workspace.onDidChangeTextDocument((e) => refreshAll(e.document)),
        // a restored view shows its text as soon as the PLANC file it belongs to is open
        vscode.workspace.onDidOpenTextDocument(refreshAll),
        // the target setting does not change these views; planc.includePaths does
        vscode.workspace.onDidChangeConfiguration((e) => {
            if (!e.affectsConfiguration('planc.includePaths')) return;
            const docs = vscode.workspace.textDocuments;
            for (let i = 0; i < docs.length; i++) refreshAll(docs[i]);
        }));
    context.subscriptions.push(vscode.commands.registerCommand('ndl.planc.runOnHost', runOnHost),
        vscode.commands.registerCommand('ndl.planc.runOn500', runOn500),
        vscode.commands.registerCommand('ndl.planc.runOn100', runOn100),
        vscode.commands.registerCommand('ndl.planc.runOnAll', runOnAll),
        vscode.commands.registerCommand('ndl.planc.debugOn100', debugOn100),
        vscode.commands.registerCommand('ndl.planc.debugOn500', debugOn500),
        vscode.commands.registerCommand('ndl.planc.debugOnPc', () => debugOnPc()),
        vscode.commands.registerCommand('ndl.debug.radix', switchRadix),
        vscode.commands.registerCommand('ndl.debug.dump', debugDump),
        vscode.window.registerCustomEditorProvider('ndl.dump', dumpEditor),
        vscode.debug.registerDebugConfigurationProvider('planc', new PlancDebugConfigurationProvider()),
        vscode.debug.registerDebugAdapterDescriptorFactory('planc', new PlancDebugAdapterFactory()),
        // every stop lights the code of the stopped line in the assembly views beside the source (asmlink.ts)
        vscode.debug.registerDebugAdapterTrackerFactory('planc', {
            createDebugAdapterTracker: (session) => ({
                onDidSendMessage: (m: { type?: string; event?: string; body?: { threadId?: number } }) => {
                    if (m.type !== 'event' || m.event !== 'stopped') return;
                    void Promise.resolve(session.customRequest('stackTrace', { threadId: m.body?.threadId ?? 1, startFrame: 0, levels: 1 }))
                        .then((st: { stackFrames?: { line: number; source?: { path?: string } }[] }) => {
                            const f = st.stackFrames?.[0];
                            if (f?.source?.path !== undefined) showStoppedLine(vscode.Uri.file(f.source.path), f.line);
                        }, () => undefined);
                }
            })
        }),
        vscode.debug.onDidTerminateDebugSession((s) => {
            // the PC: gdb ends the program when the session stops, and gdbserver and planc-run end with it; one still
            // running (the session never connected) is stopped here
            if (s.type === 'cppdbg' && s.name === PC_DEBUG_NAME && pcRun !== undefined) {
                if (pcRun.exitCode === null) pcRun.kill();
                pcRun = undefined;
            }
            // the planc-run this session started; it stops the nd100x it started by that one's PID
            const proc = plancRuns.get(s.id);
            if (proc !== undefined) {
                // the group of the planc-run this session started (its PID, see the spawn); on Windows wsl.exe itself
                if (process.platform !== 'win32' && proc.pid !== undefined && proc.exitCode === null) process.kill(-proc.pid, 'SIGTERM');
                else proc.kill();
                plancRuns.delete(s.id);
            }
        }));
    // The server gets its settings once, when it starts, so a change of any of them means a new server.
    context.subscriptions.push(
        vscode.workspace.onDidChangeConfiguration(async (event) => {
            if (event.affectsConfiguration('planc.serverPath') || event.affectsConfiguration('planc.includePaths') ||
                event.affectsConfiguration('planc.target') || event.affectsConfiguration('planc.messages')) {
                await stopServer();
                await startServer();
            }
        }));
    await startServer();
}

export async function deactivatePlanc(): Promise<void> {
    await stopServer();
}

// NDL: debugger radix - picks octal, decimal or hex and switches the running PLANC debug session to it with the debug-console
// command "radix <word>" (radixConsoleCommand; nd100x and nd500x send "invalidated" and VS Code reads the views again). The
// setting ndlang.debug.radix is the radix a new session starts in; this command changes only the running session.
async function switchRadix(): Promise<void> {
    const session = vscode.debug.activeDebugSession;
    if (session === undefined || session.type !== 'planc') {
        void vscode.window.showErrorMessage('NDL: debugger radix: no PLANC debug session is running.');
        return;
    }
    const pick = await vscode.window.showQuickPick(DEBUG_RADIXES.map((r) => ({ label: r, description: r === 'octal' ? '177773B, as the ND tools print numbers' : r === 'decimal' ? '-5' : '0FFFBH' })),
        { placeHolder: 'The radix the debugger shows whole numbers in' });
    if (pick === undefined) return;
    try {
        const r = await session.customRequest('evaluate', radixConsoleCommand(debugRadix(pick.label)));
        vscode.window.setStatusBarMessage('NDL debugger: ' + String(r && r.result), 5000);
    } catch (e) {
        void vscode.window.showErrorMessage('NDL: debugger radix: ' + String(e));
    }
}
