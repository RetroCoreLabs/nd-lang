// The PLANC extension: starts the planc compiler in its editor mode (planc --lsp) for PLANC files and
// restarts it when its settings change.
//
// Everything the editor shows beyond the basic TextMate colouring - the diagnostics and
// the semantic colouring - comes from that server. If the server cannot be started the
// extension says so once and the basic colouring stays.

import * as path from 'path';
import * as vscode from 'vscode';
import {
    LanguageClient,
    LanguageClientOptions,
    ServerOptions,
    TransportKind
} from 'vscode-languageclient/node';

let client: LanguageClient | undefined;

// The directories of the setting planc.includePaths. A path that is not absolute is
// taken from the first workspace folder, because the server's own working directory is
// whatever the editor was started in.
function includePaths(): string[] {
    const configured = vscode.workspace.getConfiguration('planc').get<string[]>('includePaths', []);
    const folders = vscode.workspace.workspaceFolders;
    const root = folders !== undefined && folders.length > 0 ? folders[0].uri.fsPath : undefined;
    const result: string[] = [];
    for (const entry of configured) {
        if (typeof entry !== 'string' || entry.length === 0) {
            continue;
        }
        result.push(path.isAbsolute(entry) || root === undefined ? entry : path.join(root, entry));
    }
    return result;
}

async function startServer(): Promise<void> {
    const command = vscode.workspace.getConfiguration('planc').get<string>('serverPath', 'planc');

    // The server is planc --lsp: the compiler speaks the protocol on its standard input
    // and output.
    const serverOptions: ServerOptions = {
        command: command,
        args: ['--lsp'],
        transport: TransportKind.stdio
    };
    const clientOptions: LanguageClientOptions = {
        // Files on disk and files that have not been saved yet.
        documentSelector: [
            { scheme: 'file', language: 'planc' },
            { scheme: 'untitled', language: 'planc' }
        ],
        // The server reads the include directories from this field of "initialize".
        initializationOptions: {
            includePaths: includePaths()
        }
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
            'Set planc.serverPath to the planc program. Basic colouring still works.');
    }
}

async function stopServer(): Promise<void> {
    const running = client;
    client = undefined;
    if (running !== undefined) {
        await running.stop();
    }
}

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    // The server gets its settings once, when it starts. A change of either setting
    // therefore means a new server.
    context.subscriptions.push(
        vscode.workspace.onDidChangeConfiguration(async (event) => {
            if (event.affectsConfiguration('planc.serverPath') ||
                event.affectsConfiguration('planc.includePaths')) {
                await stopServer();
                await startServer();
            }
        }));
    await startServer();
}

export async function deactivate(): Promise<void> {
    await stopServer();
}
