// The NPL extension: starts the npl compiler in its editor mode (npl --lsp) for NPL files and restarts it
// when the setting npl.serverPath changes, and gives three commands to compile, assemble and run what is open
// (the command lines are in tasks.ts).
//
// The server publishes the diagnostics (textDocument/publishDiagnostics). This
// extension computes no diagnostics of its own. If the server cannot be started the
// extension says so once and the TextMate colouring stays.

import * as fs from 'fs';
import * as path from 'path';
import * as vscode from 'vscode';
import {
    LanguageClient,
    LanguageClientOptions,
    ServerOptions,
    TransportKind
} from 'vscode-languageclient/node';
import { Kind, buildCommand, steps } from './tasks';

let client: LanguageClient | undefined;
let extensionPath = '';

// A program that came inside the package: bin/<platform>-<arch>/<name> (<name>.exe on Windows), put there by scripts/package.js. A
// package for one platform holds that platform's programs only.
function bundledTool(name: string): string | undefined {
    const exe = process.platform === 'win32' ? name + '.exe' : name;
    const candidate = path.join(extensionPath, 'bin', `${process.platform}-${process.arch}`, exe);
    return fs.existsSync(candidate) ? candidate : undefined;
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

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    extensionPath = context.extensionPath;
    context.subscriptions.push(
        vscode.workspace.onDidChangeConfiguration(async (event) => {
            if (event.affectsConfiguration('npl.serverPath')) {
                await stopServer();
                await startServer();
            }
        }),
        vscode.commands.registerCommand('npl.compile', () => runCommand('compile')),
        vscode.commands.registerCommand('npl.assemble', () => runCommand('assemble')),
        vscode.commands.registerCommand('npl.run', () => runCommand('run')),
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
}

export async function deactivate(): Promise<void> {
    await stopServer();
}
