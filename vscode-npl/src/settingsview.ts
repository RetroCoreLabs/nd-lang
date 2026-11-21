// "ND-lang: settings" - one window for every program, file and folder the extension uses, grouped by what it is for
// (NPL, MAC, PLANC, run on the PC, the ND-500 and ND-100 runs inside WSL, the C compilers).
//
// The groups, labels, the check of each path and what Save writes are in settingsmodel.ts (no VS Code there, so the
// headless tests can run them). This file joins them to VS Code:
//   - the panel and its messages;
//   - Browse: the Windows file dialog. For a setting that holds a path INSIDE WSL the dialog opens in the WSL share of
//     the distribution wsl.exe starts, and the picked file is turned into its Linux path (a drive file into
//     /mnt/<drive>/...); a file in another distribution's share is refused, because wsl.exe would not find it;
//   - Check: each row gets found / not found / not checked; host paths with the file system and the PATH, WSL paths
//     with one call of wsl.exe;
//   - Save: only the changed settings, to the user settings; a value equal to the default is removed, not written.
//     Cancel (or closing the window) throws the changes away.

import * as path from 'path';
import * as childProcess from 'child_process';
import * as vscode from 'vscode';
import { CheckPlan, Field, RowStatus, computeWrites, makeFields, pickedForWsl, planCheck, renderPage, rowStatus, runProbes, Probe, SETTINGS } from './settingsmodel';

let panel: vscode.WebviewPanel | undefined;
let distroCache: string | undefined | null = null;   // null: not asked yet; undefined: WSL did not answer

export function registerSettingsWindow(context: vscode.ExtensionContext): void {
    context.subscriptions.push(vscode.commands.registerCommand('ndlang.settings', () => openSettings(context)));
}

// The name of the distribution wsl.exe starts (its WSL share is \\wsl.localhost\<name>). Asked once per session.
function defaultDistro(): Promise<string | undefined> {
    if (distroCache !== null) return Promise.resolve(distroCache);
    return new Promise((resolve) => {
        childProcess.execFile('wsl.exe', ['-e', 'sh', '-c', 'echo "$WSL_DISTRO_NAME"'], { windowsHide: true, timeout: 20000 }, (err, stdout) => {
            const name = String(stdout).replace(/\r/g, '').trim();
            distroCache = err === null && name !== '' ? name : undefined;
            resolve(distroCache);
        });
    });
}

function readFields(context: vscode.ExtensionContext): Field[] {
    return makeFields(context.extension.packageJSON, process.platform === 'win32', (key) => {
        const dot = key.lastIndexOf('.');
        const config = vscode.workspace.getConfiguration(key.slice(0, dot));
        const name = key.slice(dot + 1);
        const ins = config.inspect(name);
        const folder = ins === undefined ? undefined : (ins.workspaceFolderValue ?? ins.workspaceValue);
        return { user: ins?.globalValue, folder, value: config.get(name) };
    });
}

function makeNonce(): string {
    const chars = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789';
    let nonce = '';
    for (let i = 0; i < 32; i++) nonce += chars.charAt(Math.floor(Math.random() * chars.length));
    return nonce;
}

function openSettings(context: vscode.ExtensionContext): void {
    if (panel !== undefined) {
        panel.reveal();
        return;
    }
    panel = vscode.window.createWebviewPanel('ndlangSettings', 'ND-lang settings', vscode.ViewColumn.Active, { enableScripts: true, retainContextWhenHidden: true, localResourceRoots: [] });
    const p = panel;
    let fields = readFields(context);
    p.onDidDispose(() => { panel = undefined; }, undefined, context.subscriptions);
    // the page is made again after Save, so it shows the saved values; note goes in its message line
    const render = (note = ''): void => {
        fields = readFields(context);
        p.webview.html = renderPage(fields, makeNonce(), p.webview.cspSource, process.platform === 'win32', note);
    };
    render();
    const bundledPath = (name: string): string => path.join(context.extensionPath, 'bin', `${process.platform}-${process.arch}`, process.platform === 'win32' ? name + '.exe' : name);

    p.webview.onDidReceiveMessage(async (msg: { kind: string; key?: string; values?: Record<string, unknown> }) => {
        if (msg.kind === 'browse' && msg.key !== undefined) {
            const f = fields.find((x) => x.key === msg.key);
            if (f === undefined) return;
            const folder = f.info.kind === 'folder' || f.info.kind === 'folders';
            let defaultUri: vscode.Uri | undefined;
            if (f.wsl) {
                const distro = await defaultDistro();
                if (distro !== undefined) defaultUri = vscode.Uri.file('\\\\wsl.localhost\\' + distro + '\\');
            }
            const picked = await vscode.window.showOpenDialog({ canSelectFiles: !folder, canSelectFolders: folder, canSelectMany: false, title: f.info.label + (f.wsl ? ' (a file inside WSL)' : ''), defaultUri });
            if (picked === undefined || picked.length === 0) return;
            if (!f.wsl) {
                void p.webview.postMessage({ kind: 'picked', key: f.key, value: picked[0].fsPath });
                return;
            }
            const r = pickedForWsl(picked[0].fsPath, await defaultDistro());
            if ('error' in r) void vscode.window.showErrorMessage('ND-lang settings: ' + r.error);
            else void p.webview.postMessage({ kind: 'picked', key: f.key, value: r.value });
        } else if (msg.kind === 'check' && msg.values !== undefined) {
            const ws = vscode.workspace.workspaceFolders;
            const ctx = { bundledPath, workspaceFolder: ws !== undefined && ws.length > 0 ? ws[0].uri.fsPath : undefined };
            const plans: { key: string; plan: CheckPlan; first: number }[] = [];
            const all: Probe[] = [];
            for (let i = 0; i < fields.length; i++) {
                const plan = planCheck(fields[i], msg.values[fields[i].key], ctx);
                plans.push({ key: fields[i].key, plan, first: all.length });
                for (let j = 0; j < plan.probes.length; j++) all.push(plan.probes[j]);
            }
            const answers = await runProbes(all, process.platform === 'win32');
            const status: Record<string, RowStatus> = {};
            for (let i = 0; i < plans.length; i++) {
                const pl = plans[i];
                status[pl.key] = rowStatus(pl.plan, answers.slice(pl.first, pl.first + pl.plan.probes.length));
            }
            void p.webview.postMessage({ kind: 'checked', status });
        } else if (msg.kind === 'save' && msg.values !== undefined) {
            const writes = computeWrites(fields, msg.values);
            let toFolder = 0;
            for (let i = 0; i < writes.length; i++) {
                const key = writes[i].key;
                const dot = key.lastIndexOf('.');
                // a folder setting (SETTINGS[key].folder) goes to the settings of the open folder; it needs one open
                const folder = SETTINGS[key] !== undefined && SETTINGS[key].folder === true;
                if (folder && vscode.workspace.workspaceFolders === undefined) {
                    void vscode.window.showWarningMessage(SETTINGS[key].label + ': open a folder first; this setting is kept in the settings of the folder.');
                    continue;
                }
                if (folder) toFolder++;
                await vscode.workspace.getConfiguration(key.slice(0, dot)).update(key.slice(dot + 1), writes[i].value, folder ? vscode.ConfigurationTarget.Workspace : vscode.ConfigurationTarget.Global);
            }
            render(writes.length === 0 ? 'Nothing to write: the values are the ones already saved.' : 'Saved ' + writes.length + ' setting' + (writes.length === 1 ? '' : 's') + (toFolder > 0 ? ' (' + toFolder + ' to the settings of this folder, the rest to your user settings).' : ' to your user settings.'));
        } else if (msg.kind === 'cancel') {
            p.dispose();
        } else if (msg.kind === 'openJson') {
            void vscode.commands.executeCommand('workbench.action.openSettingsJson');
        }
    }, undefined, context.subscriptions);
}
