// The NPL extension: starts the npl compiler in its editor mode (npl --lsp) for NPL files and restarts it
// when the setting npl.serverPath changes.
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

let client: LanguageClient | undefined;
let extensionPath = '';

// The server that came inside the package: bin/<platform>-<arch>/npl (npl.exe on Windows), made by scripts/package.js. A
// package for one platform holds that platform's program only.
function bundledServer(): string | undefined {
    const exe = process.platform === 'win32' ? 'npl.exe' : 'npl';
    const candidate = path.join(extensionPath, 'bin', `${process.platform}-${process.arch}`, exe);
    return fs.existsSync(candidate) ? candidate : undefined;
}

// npl.serverPath wins when it is set; empty means the bundled program, and when the package has none the name npl on the PATH.
function serverCommand(): string {
    const configured = vscode.workspace.getConfiguration('npl').get<string>('serverPath', '').trim();
    return configured !== '' ? configured : (bundledServer() ?? 'npl');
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

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    extensionPath = context.extensionPath;
    context.subscriptions.push(
        vscode.workspace.onDidChangeConfiguration(async (event) => {
            if (event.affectsConfiguration('npl.serverPath')) {
                await stopServer();
                await startServer();
            }
        }));
    await startServer();
}

export async function deactivate(): Promise<void> {
    await stopServer();
}
