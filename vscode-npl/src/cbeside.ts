// C: show ND-100 assembly beside, and C: show ND-500 assembly beside. The C file saved on disk is compiled with the ND C
// compiler of the setting ndlang.c.nd100.compiler or ndlang.c.nd500.compiler, stopped at assembly text (-S, cview.ts), and
// the .s text is shown in a read-only view beside the C file, made again each time the C file is saved. The messages of the
// compiler go to the Problems list with their line; when the compiler writes no .s file, the view shows its messages.
//
// The commands are offered only in a folder marked as ND C: the workspace setting ndlang.c.ndFolder set to true (the
// menus of package.json test config.ndlang.c.ndFolder). C files of every other folder keep whatever C tools the user has.

import * as childProcess from 'child_process';
import * as fs from 'fs';
import * as os from 'os';
import * as path from 'path';
import * as vscode from 'vscode';
import { registerAsmLink } from './asmlink';
import { CMachine, cAssemblyCommand, cAssemblyName, parseCProblems } from './cview';

// format: the line marks of -g in the .s text (asmlines.ts), for the highlight between the C file and the view (asmlink.ts)
interface CView { machine: CMachine; scheme: string; ending: string; what: string; format: 'c-nd100' | 'c-nd500'; language: 'nd100asm' | 'nd500asm' }
const C_VIEWS: CView[] = [
    { machine: 'nd100', scheme: 'ndc-nd100', ending: '.nd100.s', what: 'ND-100 assembly', format: 'c-nd100', language: 'nd100asm' },
    { machine: 'nd500', scheme: 'ndc-nd500', ending: '.nd500.s', what: 'ND-500 assembly', format: 'c-nd500', language: 'nd500asm' }
];

let problems: vscode.DiagnosticCollection | undefined;

function compilerOf(machine: CMachine): string {
    const fallback = machine === 'nd100' ? 'nd100-nd-bsd-pcc' : 'nd500-cc';
    return vscode.workspace.getConfiguration('ndlang').get<string>('c.' + machine + '.compiler', fallback).trim() || fallback;
}

// Runs the compiler on the saved C file in a fresh temporary folder, with -g so the .s text carries the line marks the
// highlight reads (the marks stay in the view); gives the .s text, or the messages when there is none.
// The problems of this machine replace the ones it gave before for the same file.
function compile(view: CView, source: vscode.Uri): Promise<string> {
    const file = source.fsPath;
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'ndc-view-'));
    const line = cAssemblyCommand(compilerOf(view.machine), file, dir, process.platform === 'win32', true);
    return new Promise((resolve) => {
        childProcess.execFile(line.command, line.args, { cwd: line.cwd, encoding: 'latin1', windowsHide: true }, (err, stdout, stderr) => {
            try {
                const said = String(stderr) + String(stdout);
                setProblems(view.machine, source, said);
                const output = path.join(dir, cAssemblyName(file));
                if (err === null && fs.existsSync(output)) {
                    resolve(fs.readFileSync(output, 'latin1').replace(/\r/g, ''));
                    return;
                }
                resolve('# ' + view.what + ': the compiler wrote no assembly (' + (err !== null ? err.message.split('\n')[0] : 'no .s file') + ')\n' +
                    '# ' + line.command + ' ' + line.args.join(' ') + '\n' + said);
            } finally {
                // wsl.exe can hold its current folder for a moment after it ends (EBUSY on Windows): tried again
                fs.rmSync(dir, { recursive: true, force: true, maxRetries: 20, retryDelay: 50 });
            }
        });
    });
}

// The problems of one machine for one file, each marked with the machine it came from. A message about another file (a
// header) is put on the line it names in the C file too, with that file's name in front, because one compile gives one file.
const lastProblems = new Map<string, vscode.Diagnostic[]>();
function setProblems(machine: CMachine, source: vscode.Uri, text: string): void {
    if (problems === undefined) return;
    const label = machine === 'nd100' ? 'ND-100 C' : 'ND-500 C';
    const own = path.basename(source.fsPath);
    const found = parseCProblems(machine, text);
    const list: vscode.Diagnostic[] = [];
    for (let i = 0; i < found.length; i++) {
        const p = found[i];
        const line = Math.max(0, p.line - 1);
        const other = path.posix.basename(p.file.replace(/\\/g, '/')) !== own;
        const d = new vscode.Diagnostic(new vscode.Range(line, 0, line, 1000), (other ? p.file + ': ' : '') + p.message,
            p.warning ? vscode.DiagnosticSeverity.Warning : vscode.DiagnosticSeverity.Error);
        d.source = label;
        list.push(d);
    }
    lastProblems.set(machine + ' ' + source.toString(), list);
    const all: vscode.Diagnostic[] = [];
    for (let i = 0; i < C_VIEWS.length; i++) {
        const l = lastProblems.get(C_VIEWS[i].machine + ' ' + source.toString());
        if (l !== undefined) all.push(...l);
    }
    problems.set(source, all);
}

class CPreview implements vscode.TextDocumentContentProvider {
    constructor(readonly view: CView) {}
    private readonly changed = new vscode.EventEmitter<vscode.Uri>();
    readonly onDidChange = this.changed.event;

    uriFor(source: vscode.Uri): vscode.Uri {
        const name = path.basename(source.path).replace(/\.[^.]*$/, '') + this.view.ending;
        return vscode.Uri.from({ scheme: this.view.scheme, path: '/' + name, query: source.toString() });
    }

    // a save makes the view again, when it is open
    refresh(source: vscode.Uri): void {
        const key = source.toString();
        if (!vscode.workspace.textDocuments.some((d) => d.uri.scheme === this.view.scheme && d.uri.query === key)) return;
        this.changed.fire(this.uriFor(source));
    }

    provideTextDocumentContent(uri: vscode.Uri): Promise<string> {
        return compile(this.view, vscode.Uri.parse(uri.query));
    }
}

const previews: CPreview[] = [];

async function showBeside(index: number): Promise<void> {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || editor.document.uri.scheme !== 'file') {
        void vscode.window.showWarningMessage('ND C: open a C file that is saved on disk first.');
        return;
    }
    if (editor.document.isDirty && !(await editor.document.save())) return;
    const preview = previews[index];
    let doc = await vscode.workspace.openTextDocument(preview.uriFor(editor.document.uri));
    // the language of the view by name: .s is also an ending of nd100asm, so the file name alone is not enough for the ND-500
    if (doc.languageId !== preview.view.language) doc = await vscode.languages.setTextDocumentLanguage(doc, preview.view.language);
    await vscode.window.showTextDocument(doc, { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true, preview: false });
}

export function activateNdC(context: vscode.ExtensionContext): void {
    problems = vscode.languages.createDiagnosticCollection('ndc');
    context.subscriptions.push(problems);
    for (let i = 0; i < C_VIEWS.length; i++) {
        const p = new CPreview(C_VIEWS[i]);
        previews.push(p);
        registerAsmLink(p.view.scheme, p.view.format);
        context.subscriptions.push(vscode.workspace.registerTextDocumentContentProvider(p.view.scheme, p));
    }
    context.subscriptions.push(
        vscode.commands.registerCommand('ndlang.c.show100', () => showBeside(0)),
        vscode.commands.registerCommand('ndlang.c.show500', () => showBeside(1)),
        vscode.workspace.onDidSaveTextDocument((d) => {
            for (let i = 0; i < previews.length; i++) previews[i].refresh(d.uri);
        }));
}
