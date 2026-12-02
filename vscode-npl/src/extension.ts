// The NPL extension: starts the npl compiler in its editor mode (npl --lsp) for NPL files and restarts it
// when the setting npl.serverPath changes, and gives three commands to compile, assemble and run what is open
// (the command lines are in tasks.ts).
//
// The server publishes the diagnostics (textDocument/publishDiagnostics). This
// extension computes no diagnostics of its own. If the server cannot be started the
// extension says so once and the TextMate colouring stays.

import * as fs from 'fs';
import * as os from 'os';
import * as path from 'path';
import * as vscode from 'vscode';
import {
    LanguageClient,
    LanguageClientOptions,
    ServerOptions,
    TransportKind
} from 'vscode-languageclient/node';
import * as net from 'net';
import * as childProcess from 'child_process';
import { Kind, buildCommand, debugCommand, nplDebugRadix, listingOwners, nplPreview, previewCommand, steps } from './tasks';
import { Hit, hoverFor, hoverNpl, hoverPlanc, loadHelp } from './hover';
import { fixFor } from './fixes';
import { AsmLanguage, asmHoverFor, loadAsmWords } from './asmhover';
import { asmLabels } from './asmoutline';
import { asmNameAt, asmDefinition, asmUses, asmRenameOk, asmCompletions } from './asmrefs';
import { asmCheckCommand, asmProblems } from './asmcheck';
import { MacKind, macNameAt, macDefinitions, macDefinitionOf, macUses, macRenameOk, macProblems, macCompletions } from './macrefs';
import { activatePlanc, deactivatePlanc, dumpDescriptor } from './planc';
import { activateNdC } from './cbeside';
import { activateAsmLink, giveLineMap, registerGivenLink } from './asmlink';
import { runnable } from './plancrun';
import { registerSettingsWindow } from './settingsview';

let client: LanguageClient | undefined;
let extensionPath = '';

// A program that came inside the package: bin/<platform>-<arch>/<name> (<name>.exe on Windows), put there by scripts/package.js. A
// package for one platform holds that platform's programs only.
function bundledTool(name: string): string | undefined {
    const exe = process.platform === 'win32' ? name + '.exe' : name;
    const candidate = path.join(extensionPath, 'bin', `${process.platform}-${process.arch}`, exe);
    return fs.existsSync(candidate) ? runnable(candidate) : undefined;
}

// The setting wins when it is set; empty means the program inside the package, and when the package has none the bare name (the PATH).
function toolCommand(setting: string, name: string): string {
    const configured = vscode.workspace.getConfiguration('npl').get<string>(setting, '').trim();
    return configured !== '' ? configured : (bundledTool(name) ?? name);
}

function serverCommand(): string {
    return toolCommand('serverPath', 'npl');
}

async function startServer(): Promise<void> {
    const command = serverCommand();

    // The server is npl --lsp: the compiler speaks the protocol on its standard input and output.
    // arguments.
    const serverOptions: ServerOptions = {
        command: command,
        args: ['--lsp'],
        transport: TransportKind.stdio
    };
    const clientOptions: LanguageClientOptions = {
        // Files on disk and files that have not been saved yet.
        documentSelector: [
            { scheme: 'file', language: 'npl' },
            { scheme: 'untitled', language: 'npl' }
        ]
    };

    const started = new LanguageClient('npl', 'NPL language server', serverOptions, clientOptions);
    client = started;
    try {
        await started.start();
    } catch (error) {
        client = undefined;
        const reason = error instanceof Error ? error.message : String(error);
        void vscode.window.showErrorMessage(
            `NPL: the language server "${command}" could not be started (${reason}). ` +
            'Set npl.serverPath to the npl program, or install the package for your platform. Basic colouring still works.');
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

// ---- compile, assemble, run -------------------------------------------------------------------------------------------------

interface NplTaskDefinition extends vscode.TaskDefinition {
    command: Kind;
    file?: string;
}

const TITLES: Record<Kind, string> = { compile: 'NPL: compile', assemble: 'NPL: assemble', run: 'NPL: run' };

function makeTask(kind: Kind, file: string): vscode.Task {
    const line = buildCommand(kind, file, {
        npl: toolCommand('serverPath', 'npl'),
        mac: toolCommand('tools.mac', 'mac'),
        nd100x: toolCommand('tools.nd100x', 'nd100x')
    }, { entry: vscode.workspace.getConfiguration('npl').get<string>('entry', '').trim() });
    const definition: NplTaskDefinition = { type: 'npl', command: kind, file };
    const execution = new vscode.ShellExecution(
        { value: line.command, quoting: vscode.ShellQuoting.Strong },
        line.args.map((a) => ({ value: a, quoting: vscode.ShellQuoting.Strong })));
    const task = new vscode.Task(definition, vscode.TaskScope.Workspace, TITLES[kind], 'npl', execution, kind === 'run' ? [] : ['$npl']);
    task.presentationOptions = { reveal: vscode.TaskRevealKind.Always, clear: kind === 'compile' };
    return task;
}

// Runs one step as a task and answers its exit code.
async function runStep(kind: Kind, file: string): Promise<number | undefined> {
    const execution = await vscode.tasks.executeTask(makeTask(kind, file));
    return new Promise((resolve) => {
        const done = vscode.tasks.onDidEndTaskProcess((e) => {
            if (e.execution === execution) {
                done.dispose();
                resolve(e.exitCode);
            }
        });
    });
}

// A command on the file in the active editor: it is saved, then every step the command needs runs in turn, and the chain stops at the
// first step that fails (a compile with errors does not go on to the assembler).
async function runCommand(kind: Kind): Promise<void> {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || editor.document.uri.scheme !== 'file') {
        void vscode.window.showWarningMessage('NPL: open a file on disk first.');
        return;
    }
    await editor.document.save();
    const file = editor.document.uri.fsPath;
    for (const step of steps(kind, file)) {
        const code = await runStep(step, file);
        if (step !== 'run' && code !== 0) return;
    }
}

// ---- debugging in nd100x ----------------------------------------------------------------------------------------------------------
//
// The emulator is started with the tape on its command line and its debugger listening (nd100x --boot=bpun --image=NAME.bpun -d -p PORT); VS
// Code then speaks the debug protocol to that port (DebugAdapterServer), and the launch request names the map file and the source. The line table
// is the .srcmap that mac -S writes; the extension has no adapter code of its own (plan phase 4c, way a). The emulator must be built with the
// debugger: the Windows build of nd100x is not, so this works where nd100x does, on Linux or in WSL.

const emulators = new Map<string, childProcess.ChildProcess>();

// Waits until something accepts connections on the port, up to ten seconds.
async function waitForPort(port: number): Promise<boolean> {
    for (let tries = 0; tries < 100; tries++) {
        const ok = await new Promise<boolean>((resolve) => {
            const s = net.connect(port, '127.0.0.1');
            s.on('connect', () => { s.destroy(); resolve(true); });
            s.on('error', () => resolve(false));
        });
        if (ok) return true;
        await new Promise((r) => setTimeout(r, 100));
    }
    return false;
}

class NplDebugConfigurationProvider implements vscode.DebugConfigurationProvider {
    resolveDebugConfiguration(folder: vscode.WorkspaceFolder | undefined, config: vscode.DebugConfiguration): vscode.ProviderResult<vscode.DebugConfiguration> {
        const editor = vscode.window.activeTextEditor;
        // launch.json missing or empty: debug the file that is open
        if (!config.type && !config.request && !config.name) {
            if (editor === undefined) {
                void vscode.window.showInformationMessage('NPL: open the file to debug first.');
                return undefined;
            }
            config.type = 'npl';
            config.request = 'launch';
            config.name = 'Debug NPL in nd100x';
            config.sourceFile = '${file}';
            config.stopOnEntry = true;
        }
        if (typeof config.dump === 'string') {
            // a dump: no program, no tape and no map is made up
            config.port = config.port ?? vscode.workspace.getConfiguration('npl').get<number>('debug.port', 4711);
            return config;
        }
        config.program = config.program ?? '${fileDirname}/${fileBasenameNoExtension}.bpun';
        config.mapFile = config.mapFile ?? '${fileDirname}/${fileBasenameNoExtension}.srcmap';
        config.port = config.port ?? vscode.workspace.getConfiguration('npl').get<number>('debug.port', 4711);
        // nd100x reads "radix" from the launch request, as it does from a PLANC session's attach
        config.radix = nplDebugRadix(config.radix, vscode.workspace.getConfiguration('ndlang').get('debug.radix'));
        return config;
    }
}

class NplDebugAdapterDescriptorFactory implements vscode.DebugAdapterDescriptorFactory {
    async createDebugAdapterDescriptor(session: vscode.DebugSession): Promise<vscode.DebugAdapterDescriptor | undefined> {
        const cfg = session.configuration;
        // the nd100x of this type is a program on this computer; an ND-500 dump goes to nd500x, as in debug type planc
        if (typeof cfg.dump === 'string') return dumpDescriptor(session, toolCommand('tools.nd100x', 'nd100x'));
        const port: number = cfg.port ?? 4711;
        const source: string | undefined = cfg.sourceFile;
        if (cfg.build !== false && source !== undefined) {
            for (const step of steps('assemble', source)) {
                const code = await runStep(step, source);
                if (code !== 0) {
                    void vscode.window.showErrorMessage('NPL: ' + step + ' failed, the debug session was not started.');
                    return undefined;
                }
            }
        }
        const line = debugCommand(cfg.program, port, toolCommand('tools.nd100x', 'nd100x'));
        const proc = childProcess.spawn(line.command, line.args, { stdio: ['ignore', 'pipe', 'pipe'] });
        emulators.set(session.id, proc);
        let said = '';
        proc.stdout?.on('data', (d: Buffer) => { said += d.toString(); });
        proc.stderr?.on('data', (d: Buffer) => { said += d.toString(); });
        let gone = false;
        proc.on('error', (error: Error) => {
            gone = true;
            void vscode.window.showErrorMessage(`NPL: nd100x could not be started (${error.message}). Set npl.tools.nd100x to an nd100x built with the debugger.`);
        });
        proc.on('exit', () => { gone = true; emulators.delete(session.id); });
        if (!(await waitForPort(port)) || gone) {
            void vscode.window.showErrorMessage('NPL: the debugger of nd100x did not come up on port ' + port + '. ' + said.trim().slice(0, 300));
            proc.kill();
            return undefined;
        }
        return new vscode.DebugAdapterServer(port);
    }
}


// ---- the live view of the MAC text -----------------------------------------------------------------------------------------------
//
// NPL: show MAC text beside opens a read-only tab (the scheme npl-mac) next to the NPL file. Its text is what `npl -` writes for the text in the
// editor, saved or not, and it is made again 250 ms after the last key you press. The messages of the compiler stand on top as % comment lines.
// npl writes the line map beside it (--map=FILE, into a temporary folder): the NPL line of every MAC line. The view hands it to asmlink.ts,
// which lights up the MAC lines of the NPL line the cursor is on, and the other way round. The address listing (NPL: show listing beside)
// gets the same: each of its rows names the MAC line it came from (mac -L, "FILE:LINE"), and that line has its NPL line.

const PREVIEW_SCHEME = 'npl-mac';
const LISTING_SCHEME = 'npl-lst';

// The MAC text of an NPL text (what `npl -` writes) and the NPL line of each of its lines (owners[i] for line i + 1, 0 for none); a text
// starting with % when the compiler could not be run.
function compileText(text: string): Promise<{ mac: string; owners: number[]; failed: boolean }> {
    const line = previewCommand(toolCommand('serverPath', 'npl'));
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-map-'));
    const mapFile = path.join(dir, 'view.map');
    // the map option goes in front of the input name "-"
    const args = line.args.slice(0, line.args.length - 1).concat(['--map=' + mapFile], line.args.slice(line.args.length - 1));
    return new Promise((resolve) => {
        const child = childProcess.execFile(line.command, args, { timeout: 5000, maxBuffer: 16 * 1024 * 1024, encoding: 'latin1' },
            (error, stdout, stderr) => {
                try {
                    // the compiler answers 1 when the program has errors; that is not a failure of the preview
                    const code = (error as (NodeJS.ErrnoException & { code?: string | number }) | null)?.code;
                    if (error !== null && typeof code === 'string') {
                        resolve({ mac: '% NPL: the compiler "' + line.command + '" could not be run (' + error.message + ')\n', owners: [], failed: true });
                        return;
                    }
                    const map = fs.existsSync(mapFile) ? fs.readFileSync(mapFile, 'latin1') : '';
                    const view = nplPreview(stdout, stderr, map);
                    resolve({ mac: view.text, owners: view.owners, failed: false });
                } finally {
                    fs.rmSync(dir, { recursive: true, force: true });
                }
            });
        child.stdin?.end(text, 'latin1');
    });
}

// The address listing of a MAC text: the text goes to a file in a temporary folder and `mac -L` writes the listing next to it (address,
// words in octal, the two characters of each word, the statement).
async function listingText(mac: string, name: string): Promise<string> {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-lst-'));
    const src = path.join(dir, name + '.mac');
    const lst = path.join(dir, name + '.lst');
    try {
        fs.writeFileSync(src, mac, 'latin1');
        const tool = toolCommand('tools.mac', 'mac');
        const failure = await new Promise<string | undefined>((resolve) => {
            childProcess.execFile(tool, ['-L', lst, src], { timeout: 5000, maxBuffer: 16 * 1024 * 1024, encoding: 'latin1' }, (error) => {
                const code = (error as (NodeJS.ErrnoException & { code?: string | number }) | null)?.code;
                resolve(error !== null && typeof code === 'string' ? '% MAC: "' + tool + '" could not be run (' + error.message + ')\n' : undefined);
            });
        });
        if (failure !== undefined) return failure;
        return fs.existsSync(lst) ? fs.readFileSync(lst, 'latin1').replace(/\r/g, '') : '% MAC: no listing was written\n';
    } finally {
        fs.rmSync(dir, { recursive: true, force: true });
    }
}

class MacPreview implements vscode.TextDocumentContentProvider {
    constructor(private readonly scheme: string, private readonly extension: string, private readonly listing: boolean) {}

    private readonly changed = new vscode.EventEmitter<vscode.Uri>();
    readonly onDidChange = this.changed.event;
    private readonly timers = new Map<string, NodeJS.Timeout>();

    uriFor(source: vscode.Uri): vscode.Uri {
        const name = path.basename(source.path).replace(/\.[^.]*$/, '') + this.extension;
        return vscode.Uri.from({ scheme: this.scheme, path: '/' + name, query: source.toString() });
    }

    refresh(source: vscode.Uri): void {
        const key = source.toString();
        // A preview is any open document of this scheme for this source: one VS Code restored from the last session was never opened by the
        // command, so a list kept by the command would not know it.
        if (!vscode.workspace.textDocuments.some((d) => d.uri.scheme === this.scheme && d.uri.query === key)) return;
        const old = this.timers.get(key);
        if (old !== undefined) clearTimeout(old);
        this.timers.set(key, setTimeout(() => {
            this.timers.delete(key);
            this.changed.fire(this.uriFor(source));
        }, 250));
    }

    async provideTextDocumentContent(uri: vscode.Uri): Promise<string> {
        const wanted = uri.query;
        const doc = vscode.workspace.textDocuments.find((d) => d.uri.toString() === wanted);
        if (doc === undefined) return '% the NPL file is not open any more\n';
        const compiled = await compileText(doc.getText());
        if (!this.listing || compiled.failed) {
            giveLineMap(uri.toString(), compiled.mac, compiled.owners);
            return compiled.mac;
        }
        const listing = await listingText(compiled.mac, path.basename(doc.uri.path).replace(/\.[^.]*$/, ''));
        giveLineMap(uri.toString(), listing, listingOwners(listing, compiled.owners));
        return listing;
    }
}

const macPreview = new MacPreview(PREVIEW_SCHEME, '.mac', false);
const listingPreview = new MacPreview(LISTING_SCHEME, '.lst', true);

async function showBeside(preview: MacPreview, language: string): Promise<void> {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || editor.document.languageId !== 'npl') {
        void vscode.window.showWarningMessage('NPL: open an NPL file first.');
        return;
    }
    const source = editor.document.uri;
    const doc = await vscode.workspace.openTextDocument(preview.uriFor(source));
    // The ending of the name gives the language (.mac, .lst); setting it again would close and open the document inside VS Code.
    if (doc.languageId !== language) await vscode.languages.setTextDocumentLanguage(doc, language);
    const left = vscode.workspace.getConfiguration('npl').get<string>('preview.position', 'right') === 'left';
    if (!left) {
        await vscode.window.showTextDocument(doc, { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true, preview: false });
        return;
    }
    // To the left: split the editor to the left (the new group gets a second view of the NPL file), show the MAC text in that group, close
    // the extra view of the NPL file there, and put the cursor back in the NPL file.
    await vscode.commands.executeCommand('workbench.action.splitEditorLeft');
    const group = vscode.window.tabGroups.activeTabGroup;
    await vscode.window.showTextDocument(doc, { viewColumn: group.viewColumn, preserveFocus: false, preview: false });
    const extra = group.tabs.find((t) => t.input instanceof vscode.TabInputText && t.input.uri.toString() === source.toString());
    if (extra !== undefined) await vscode.window.tabGroups.close(extra);
    const home = vscode.window.tabGroups.all.find((g) => g.tabs.some((t) => t.input instanceof vscode.TabInputText && t.input.uri.toString() === source.toString()));
    if (home !== undefined) await vscode.window.showTextDocument(editor.document, { viewColumn: home.viewColumn, preserveFocus: false });
}

// ---- hover text ----------------------------------------------------------------------------------------------------------------------
//
// The text of the hover is in data/*.json (written from the manuals, with the section); src/hover.ts looks the word under the cursor up.
// NPL: keywords, registers, operators and @ commands (the names of the program are answered by the language server as before);
// MAC text and the address listing: the ) commands, the built-in symbols, the symbols of the program, the signs, the columns; PLANC: the keywords.

function registerHovers(context: vscode.ExtensionContext): void {
    const help = loadHelp((name) => {
        try {
            return fs.readFileSync(path.join(context.extensionPath, 'data', name), 'utf8');
        } catch {
            return undefined;
        }
    });
    const provide = (find: (line: string, ch: number, whole: string) => Hit | undefined): vscode.HoverProvider => ({
        provideHover(document, position) {
            const hit = find(document.lineAt(position.line).text, position.character, document.getText());
            if (hit === undefined) return undefined;
            return new vscode.Hover(new vscode.MarkdownString(hit.markdown), new vscode.Range(position.line, hit.start, position.line, hit.end));
        }
    });
    context.subscriptions.push(
        vscode.languages.registerHoverProvider('npl', provide((line, ch) => hoverNpl(line, ch, help))),
        vscode.languages.registerHoverProvider('planc', provide((line, ch) => hoverPlanc(line, ch, help))),
        vscode.languages.registerHoverProvider('mac', provide((line, ch, whole) => hoverFor(line, ch, whole, 'mac', help))),
        vscode.languages.registerHoverProvider('maclist', provide((line, ch, whole) => hoverFor(line, ch, whole, 'listing', help)))
    );
    // the two assembly languages: data/asm/*-hover.json, made by scripts/gen-asm.js (src/asmhover.ts)
    const asm: [AsmLanguage, string][] = [['nd100asm', 'nd100-hover.json'], ['nd500asm', 'nd500-hover.json']];
    for (const [language, file] of asm) {
        const words = loadAsmWords(() => {
            try {
                return fs.readFileSync(path.join(context.extensionPath, 'data', 'asm', file), 'utf8');
            } catch {
                return undefined;
            }
        });
        context.subscriptions.push(vscode.languages.registerHoverProvider(language, provide((line, ch) => asmHoverFor(line, ch, language, words))));
        // the outline: every label of the file (src/asmoutline.ts), each covering its lines up to the next label
        context.subscriptions.push(vscode.languages.registerDocumentSymbolProvider(language, {
            provideDocumentSymbols(document) {
                const symbols: vscode.DocumentSymbol[] = [];
                const labels = asmLabels(document.getText(), language);
                for (let k = 0; k < labels.length; k++) {
                    const a = labels[k];
                    const last = Math.min(a.lastLine, document.lineCount - 1);
                    const range = new vscode.Range(a.line, 0, last, document.lineAt(last).text.length);
                    const name = new vscode.Range(a.line, a.start, a.line, a.end);
                    symbols.push(new vscode.DocumentSymbol(a.name, '', vscode.SymbolKind.Function, range, name));
                }
                return symbols;
            }
        }));
        // completion: the words of the assembler and the labels of the file (src/asmrefs.ts asmCompletions)
        context.subscriptions.push(vscode.languages.registerCompletionItemProvider(language, {
            provideCompletionItems(document) {
                const kinds: Record<string, vscode.CompletionItemKind> = {
                    instruction: vscode.CompletionItemKind.Keyword, directive: vscode.CompletionItemKind.Keyword,
                    register: vscode.CompletionItemKind.Variable, label: vscode.CompletionItemKind.Reference
                };
                return asmCompletions(document.getText(), language, words).map((c) => {
                    const item = new vscode.CompletionItem(c.label, kinds[c.kind] ?? vscode.CompletionItemKind.Operator);
                    item.detail = c.kind;
                    return item;
                });
            }
        }));
        // errors while typing: the text assembled by nd100-as or nd500-as in a temporary folder (src/asmcheck.ts)
        {
            const problems = vscode.languages.createDiagnosticCollection(language);
            const timers = new Map<string, NodeJS.Timeout>();
            context.subscriptions.push(problems);
            const machine = language === 'nd100asm' ? 'nd100' : 'nd500';
            const check = (document: vscode.TextDocument) => {
                if (document.languageId !== language) return;
                const text = document.getText();
                const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'asm-check-'));
                const src = path.join(dir, 'check.s');
                fs.writeFileSync(src, text, 'latin1');
                const fallback = machine + '-as';
                const assembler = vscode.workspace.getConfiguration('ndlang').get<string>('c.' + machine + '.assembler', fallback).trim() || fallback;
                const line = asmCheckCommand(assembler, language, src, dir, process.platform === 'win32');
                childProcess.execFile(line.command, line.args, { cwd: line.cwd, timeout: 10000, maxBuffer: 16 * 1024 * 1024, encoding: 'latin1', windowsHide: true }, (error, stdout, stderr) => {
                    fs.rmSync(dir, { recursive: true, force: true });
                    const code = (error as (NodeJS.ErrnoException & { code?: string | number }) | null)?.code;
                    if (error !== null && typeof code === 'string') return; // the assembler could not be run
                    const lines = text.replace(/\r/g, '').split('\n');
                    problems.set(document.uri, asmProblems(String(stdout) + String(stderr), language).map((p) => {
                        const n = Math.max(0, Math.min(p.line, lines.length - 1));
                        const d = new vscode.Diagnostic(new vscode.Range(n, 0, n, lines[n].length), p.message,
                            p.error ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning);
                        d.source = machine + '-as';
                        return d;
                    }));
                });
            };
            const later = (document: vscode.TextDocument) => {
                if (document.languageId !== language) return;
                const key = document.uri.toString();
                const t = timers.get(key);
                if (t !== undefined) clearTimeout(t);
                timers.set(key, setTimeout(() => { timers.delete(key); check(document); }, 600));
            };
            context.subscriptions.push(
                vscode.workspace.onDidOpenTextDocument(check),
                vscode.workspace.onDidChangeTextDocument((e) => later(e.document)),
                vscode.workspace.onDidCloseTextDocument((d) => problems.delete(d.uri))
            );
            for (const d of vscode.workspace.textDocuments) check(d);
        }
        // go to definition, find references and rename of a label, inside the file (src/asmrefs.ts)
        const at = (document: vscode.TextDocument, position: vscode.Position) =>
            asmNameAt(document.getText(), language, position.line, position.character);
        const range = (u: { line: number; start: number; end: number }) => new vscode.Range(u.line, u.start, u.line, u.end);
        context.subscriptions.push(vscode.languages.registerDefinitionProvider(language, {
            provideDefinition(document, position) {
                const u = at(document, position);
                const d = u && asmDefinition(document.getText(), language, u.name);
                return d ? new vscode.Location(document.uri, range(d)) : undefined;
            }
        }));
        context.subscriptions.push(vscode.languages.registerReferenceProvider(language, {
            provideReferences(document, position) {
                const u = at(document, position);
                return u ? asmUses(document.getText(), language, u.name).map((x) => new vscode.Location(document.uri, range(x))) : [];
            }
        }));
        context.subscriptions.push(vscode.languages.registerRenameProvider(language, {
            prepareRename(document, position) {
                const u = at(document, position);
                if (!u || !asmDefinition(document.getText(), language, u.name)) throw new Error('not a label of this file');
                return range(u);
            },
            provideRenameEdits(document, position, newName) {
                const u = at(document, position);
                const text = document.getText();
                if (!u || !asmRenameOk(text, language, u.name, newName)) throw new Error('"' + newName + '" is no free label name here');
                const edit = new vscode.WorkspaceEdit();
                for (const x of asmUses(text, language, u.name)) edit.replace(document.uri, range(x), newName);
                return edit;
            }
        }));
    }
}

// ---- quick fixes ---------------------------------------------------------------------------------------------------------------------
//
// The light bulb (Ctrl+.) on an error offers the fixes of src/fixes.ts, the ones that are certain; the code of the compiler's message says which error it is.

function registerFixes(context: vscode.ExtensionContext): void {
    // MAC source: errors while typing. The text goes to a file in a temporary folder and our mac assembles it with -u (the
    // messages with their line, and the symbols still undefined at the end); src/macrefs.ts macProblems reads what it says.
    {
        const problems = vscode.languages.createDiagnosticCollection('mac');
        const timers = new Map<string, NodeJS.Timeout>();
        context.subscriptions.push(problems);
        const check = (document: vscode.TextDocument) => {
            if (document.languageId !== 'mac') return;
            const text = document.getText();
            const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'mac-check-'));
            const src = path.join(dir, path.basename(document.uri.path) || 'TEXT.mac');
            fs.writeFileSync(src, text, 'latin1');
            const tool = toolCommand('tools.mac', 'mac');
            childProcess.execFile(tool, ['-u', src], { cwd: dir, timeout: 5000, maxBuffer: 16 * 1024 * 1024, encoding: 'latin1' }, (error, stdout, stderr) => {
                fs.rmSync(dir, { recursive: true, force: true });
                const code = (error as (NodeJS.ErrnoException & { code?: string | number }) | null)?.code;
                if (error !== null && typeof code === 'string') return; // mac could not be run: nothing to say about the text
                problems.set(document.uri, macProblems(String(stdout) + String(stderr), src, text).map((p) => {
                    const d = new vscode.Diagnostic(new vscode.Range(p.line, p.start, p.line, p.end), p.message,
                        p.error ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning);
                    d.source = 'mac';
                    return d;
                }));
            });
        };
        const later = (document: vscode.TextDocument) => {
            if (document.languageId !== 'mac') return;
            const key = document.uri.toString();
            const t = timers.get(key);
            if (t !== undefined) clearTimeout(t);
            timers.set(key, setTimeout(() => { timers.delete(key); check(document); }, 400));
        };
        context.subscriptions.push(
            vscode.workspace.onDidOpenTextDocument(check),
            vscode.workspace.onDidChangeTextDocument((e) => later(e.document)),
            vscode.workspace.onDidCloseTextDocument((d) => problems.delete(d.uri))
        );
        for (const d of vscode.workspace.textDocuments) check(d);
    }

    // MAC source and the MAC listing: outline, go to definition and find references of the symbols of the file, rename in the
    // source (src/macrefs.ts). The listing is made by mac -L and is not edited, so it gets no rename.
    for (const [language, kind] of [['mac', 'mac'], ['maclist', 'listing']] as Array<[string, MacKind]>) {
        const range = (u: { line: number; start: number; end: number }) => new vscode.Range(u.line, u.start, u.line, u.end);
        context.subscriptions.push(vscode.languages.registerDocumentSymbolProvider(language, {
            provideDocumentSymbols(document) {
                return macDefinitions(document.getText(), kind).map((d) => new vscode.DocumentSymbol(d.name, '', vscode.SymbolKind.Constant, range(d), range(d)));
            }
        }));
        context.subscriptions.push(vscode.languages.registerDefinitionProvider(language, {
            provideDefinition(document, position) {
                const text = document.getText();
                const u = macNameAt(text, position.line, position.character, kind);
                const d = u && macDefinitionOf(text, u.name, kind);
                return d ? new vscode.Location(document.uri, range(d)) : undefined;
            }
        }));
        context.subscriptions.push(vscode.languages.registerReferenceProvider(language, {
            provideReferences(document, position) {
                const text = document.getText();
                const u = macNameAt(text, position.line, position.character, kind);
                return u ? macUses(text, u.name, kind).map((x) => new vscode.Location(document.uri, range(x))) : [];
            }
        }));
        if (kind !== 'mac') continue;
        // completion: the ) commands, the permanent symbols (data/mac-symbols.json, as hover reads them) and the file's symbols
        const macHelp = loadHelp((name) => {
            try {
                return fs.readFileSync(path.join(context.extensionPath, 'data', name), 'utf8');
            } catch {
                return undefined;
            }
        });
        context.subscriptions.push(vscode.languages.registerCompletionItemProvider(language, {
            provideCompletionItems(document) {
                return macCompletions(document.getText(), Object.keys(macHelp.symbols), Object.keys(macHelp.commands)).map((c) => {
                    const item = new vscode.CompletionItem(c.label, c.kind === 'defined' ? vscode.CompletionItemKind.Constant : vscode.CompletionItemKind.Keyword);
                    item.detail = c.kind === 'defined' ? 'a symbol of this file' : c.kind === 'command' ? 'a MAC command' : 'a permanent symbol of MAC';
                    return item;
                });
            }
        }));
        context.subscriptions.push(vscode.languages.registerRenameProvider(language, {
            prepareRename(document, position) {
                const text = document.getText();
                const u = macNameAt(text, position.line, position.character);
                if (!u || !macDefinitionOf(text, u.name)) throw new Error('not a symbol this file defines');
                return range(u);
            },
            provideRenameEdits(document, position, newName) {
                const text = document.getText();
                const u = macNameAt(text, position.line, position.character);
                if (!u || !macRenameOk(text, u.name, newName)) throw new Error('"' + newName + '" is no free MAC name here (five characters at most)');
                const edit = new vscode.WorkspaceEdit();
                for (const x of macUses(text, u.name)) edit.replace(document.uri, range(x), newName);
                return edit;
            }
        }));
    }

    context.subscriptions.push(vscode.languages.registerCodeActionsProvider('npl', {
        provideCodeActions(document, _range, ctx) {
            const lines = document.getText().replace(/\r/g, '').split('\n');
            const actions: vscode.CodeAction[] = [];
            for (const d of ctx.diagnostics) {
                const code = typeof d.code === 'object' ? String(d.code.value) : String(d.code ?? '');
                const fix = fixFor(code, lines, d.range.start.line, d.range.start.character);
                if (fix === undefined) continue;
                const action = new vscode.CodeAction(fix.title, vscode.CodeActionKind.QuickFix);
                action.diagnostics = [d];
                action.isPreferred = true;
                action.edit = new vscode.WorkspaceEdit();
                if (fix.kind === 'insert') {
                    action.edit.insert(document.uri, new vscode.Position(fix.line, 0), fix.text);
                } else {
                    const last = fix.line + 1 >= document.lineCount;
                    action.edit.delete(document.uri, last ? new vscode.Range(Math.max(0, fix.line - 1), document.lineAt(Math.max(0, fix.line - 1)).text.length, fix.line, document.lineAt(fix.line).text.length)
                        : new vscode.Range(fix.line, 0, fix.line + 1, 0));
                }
                actions.push(action);
            }
            return actions;
        }
    }, { providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] }));
}

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    extensionPath = context.extensionPath;
    registerHovers(context);
    registerFixes(context);
    context.subscriptions.push(
        vscode.workspace.onDidChangeConfiguration(async (event) => {
            if (event.affectsConfiguration('npl.serverPath')) {
                await stopServer();
                await startServer();
            }
        }),
        vscode.commands.registerCommand('ndl.npl.compile', () => runCommand('compile')),
        vscode.commands.registerCommand('ndl.npl.assemble', () => runCommand('assemble')),
        vscode.commands.registerCommand('ndl.npl.run', () => runCommand('run')),
        vscode.commands.registerCommand('ndl.npl.showMac', () => showBeside(macPreview, 'mac')),
        vscode.commands.registerCommand('ndl.npl.showListing', () => showBeside(listingPreview, 'maclist')),
        vscode.workspace.registerTextDocumentContentProvider(PREVIEW_SCHEME, macPreview),
        vscode.workspace.registerTextDocumentContentProvider(LISTING_SCHEME, listingPreview),
        vscode.workspace.onDidChangeTextDocument((e) => {
            if (e.document.languageId === 'npl') {
                macPreview.refresh(e.document.uri);
                listingPreview.refresh(e.document.uri);
            }
        }),
        // a restored preview tab shows its text as soon as the NPL file it belongs to is open
        vscode.workspace.onDidOpenTextDocument((d) => {
            if (d.languageId === 'npl') {
                macPreview.refresh(d.uri);
                listingPreview.refresh(d.uri);
            }
        }),
        vscode.debug.registerDebugConfigurationProvider('npl', new NplDebugConfigurationProvider()),
        vscode.debug.registerDebugAdapterDescriptorFactory('npl', new NplDebugAdapterDescriptorFactory()),
        vscode.debug.onDidTerminateDebugSession((s) => {
            const proc = emulators.get(s.id);
            if (proc !== undefined) {
                proc.kill();
                emulators.delete(s.id);
            }
        }),
        vscode.tasks.registerTaskProvider('npl', {
            // The three tasks for the file that is open; a task of tasks.json ({"type": "npl", "command": "compile", "file": "..."}) is
            // resolved below.
            provideTasks: () => {
                const doc = vscode.window.activeTextEditor?.document;
                if (doc === undefined || doc.uri.scheme !== 'file') return [];
                return (['compile', 'assemble', 'run'] as Kind[]).map((k) => makeTask(k, doc.uri.fsPath));
            },
            resolveTask: (task) => {
                const d = task.definition as NplTaskDefinition;
                return d.command && d.file ? makeTask(d.command, d.file) : undefined;
            }
        }));
    await startServer();
    registerSettingsWindow(context);
    activateAsmLink(context);
    // the MAC text and the listing carry no marks: their makers hand over the NPL line of each line (MacPreview, giveLineMap)
    registerGivenLink(PREVIEW_SCHEME);
    registerGivenLink(LISTING_SCHEME);
    activateNdC(context);
    await activatePlanc(context);
}

export async function deactivate(): Promise<void> {
    await stopServer();
    await deactivatePlanc();
}
