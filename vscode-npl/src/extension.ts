// The NPL extension: starts the npl compiler in its editor mode (npl --lsp) for NPL files and restarts it
// when the setting npl.serverPath changes.
//
// The server publishes the diagnostics (textDocument/publishDiagnostics). This
// extension computes no diagnostics of its own. If the server cannot be started the
// extension says so once and the TextMate colouring stays.

import * as vscode from 'vscode';
import {
    LanguageClient,
    LanguageClientOptions,
    ServerOptions,
    TransportKind
} from 'vscode-languageclient/node';

let client: LanguageClient | undefined;

async function startServer(): Promise<void> {
    const command = vscode.workspace.getConfiguration('npl').get<string>('serverPath', 'npl');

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
            'Set npl.serverPath to the npl program. Basic colouring still works.');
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
