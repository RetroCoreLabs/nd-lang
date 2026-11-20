// "ND: settings" - one window with every setting of this extension (NPL, MAC and PLANC) as a form.
//
// The list of settings, their descriptions, defaults and choices is read from the package itself
// (contributes.configuration in package.json), so the window always shows exactly the settings the extension has.
// The window adds three things the normal settings page has not:
//   - a Browse button beside every path, which opens the file or folder dialog; on Windows a setting whose path is
//     INSIDE WSL gets the WSL path back (a file picked under \\wsl.localhost\<distro>\... or \\wsl$\<distro>\...
//     becomes /...; a file picked on a drive becomes /mnt/<drive>/...);
//   - "Check paths": every path that is filled in is tested - a Windows path with the file system, a WSL path with ONE
//     call of wsl.exe - and each field says found or NOT FOUND;
//   - Save writes only the settings that were changed, to the user settings (all windows of VS Code); a field emptied
//     back to nothing removes the setting, so the extension's own rule for an empty setting applies again.

import * as fs from 'fs';
import * as childProcess from 'child_process';
import * as vscode from 'vscode';
import { pickedToWsl } from './plancrun';

// What a setting holds, for the Browse button and for Check paths. A setting not named here is plain text (or a choice,
// a number, a list of lines, from its type in package.json).
type PathKind = 'file' | 'folder' | 'program';
const PATH_KINDS: Record<string, PathKind> = {
    'npl.serverPath': 'file',
    'npl.tools.mac': 'file',
    'npl.tools.nd100x': 'file',
    'planc.serverPath': 'file',
    'planc.tools.run': 'file',
    // a bare name such as gcc is looked up on the PATH and is not checked; a name with a folder in it is
    'planc.tools.cc': 'program',
    'planc.wsl.runProgram': 'file',
    'planc.nd500.nd500x': 'file',
    'planc.nd500.sintranRoot': 'folder',
    'planc.nd500.plancLib': 'file',
    'planc.nd500.assembler': 'file',
    'planc.nd500.libraries': 'file',
    'planc.nd100.nd100x': 'file',
    'planc.nd100.image': 'file',
    'planc.nd100.assembler': 'file',
    'planc.includePaths': 'folder'
};

// On Windows these paths are paths INSIDE WSL: the ND-500 and ND-100 tools are Linux programs run through wsl.exe.
function insideWsl(key: string): boolean {
    return process.platform === 'win32' && (key.startsWith('planc.wsl.') || key.startsWith('planc.nd500.') || key.startsWith('planc.nd100.'));
}

// The heading a setting is shown under, from the start of its name.
function sectionOf(key: string): string {
    if (key.startsWith('npl.')) return 'NPL and MAC';
    if (key.startsWith('planc.nd500.')) return 'PLANC on the ND-500 (nd500x)';
    if (key.startsWith('planc.nd100.')) return 'PLANC on the ND-100 (nd100x, SINTRAN III)';
    if (key.startsWith('planc.wsl.') || key.startsWith('planc.tools.')) return 'PLANC: running programs';
    return 'PLANC in the editor';
}
const SECTION_ORDER = ['PLANC in the editor', 'PLANC: running programs', 'PLANC on the ND-500 (nd500x)', 'PLANC on the ND-100 (nd100x, SINTRAN III)', 'NPL and MAC'];

interface Field {
    key: string;
    section: string;
    type: string;          // string, number, array, boolean
    choices: string[];     // the enum, when there is one
    description: string;
    defaultValue: unknown;
    value: unknown;        // the value in effect now
    userSet: boolean;      // set in the user settings
    pathKind: PathKind | '';
    wsl: boolean;
}

function readFields(extension: vscode.Extension<unknown>): Field[] {
    const contributed = extension.packageJSON.contributes.configuration;
    const groups = Array.isArray(contributed) ? contributed : [contributed];
    const fields: Field[] = [];
    for (let g = 0; g < groups.length; g++) {
        const props = groups[g].properties as Record<string, Record<string, unknown>>;
        const keys = Object.keys(props);
        for (let i = 0; i < keys.length; i++) {
            const key = keys[i];
            const p = props[key];
            const dot = key.indexOf('.');
            const config = vscode.workspace.getConfiguration(key.slice(0, dot));
            const inspected = config.inspect(key.slice(dot + 1));
            fields.push({
                key,
                section: sectionOf(key),
                type: String(p.type),
                choices: Array.isArray(p.enum) ? (p.enum as unknown[]).map(String) : [],
                description: String(p.markdownDescription ?? p.description ?? ''),
                defaultValue: p.default,
                value: config.get(key.slice(dot + 1)),
                userSet: inspected !== undefined && inspected.globalValue !== undefined,
                pathKind: PATH_KINDS[key] ?? '',
                wsl: insideWsl(key)
            });
        }
    }
    fields.sort((a, b) => SECTION_ORDER.indexOf(a.section) - SECTION_ORDER.indexOf(b.section));
    return fields;
}

// Check paths: the answer for each path, true when it exists. The WSL paths are tested in one call of wsl.exe.
function checkPaths(windowsPaths: string[], linuxPaths: string[]): Promise<{ win: boolean[]; wsl: boolean[] | string }> {
    const win: boolean[] = [];
    for (let i = 0; i < windowsPaths.length; i++) win.push(fs.existsSync(windowsPaths[i]));
    if (linuxPaths.length === 0) return Promise.resolve({ win, wsl: [] });
    const script = 'for p; do if [ -e "$p" ]; then echo Y; else echo N; fi; done';
    const command = process.platform === 'win32' ? 'wsl.exe' : 'sh';
    const args = process.platform === 'win32' ? ['-e', 'sh', '-c', script, 'sh'].concat(linuxPaths) : ['-c', script, 'sh'].concat(linuxPaths);
    return new Promise((resolve) => {
        childProcess.execFile(command, args, { windowsHide: true, timeout: 30000 }, (err, stdout, stderr) => {
            const lines = String(stdout).replace(/\r/g, '').split('\n').filter((l) => l === 'Y' || l === 'N');
            if (lines.length !== linuxPaths.length) {
                resolve({ win, wsl: 'WSL did not answer: ' + (err !== null ? err.message.split('\n')[0] : String(stderr).trim()) });
                return;
            }
            resolve({ win, wsl: lines.map((l) => l === 'Y') });
        });
    });
}

let panel: vscode.WebviewPanel | undefined;

export function registerSettingsWindow(context: vscode.ExtensionContext): void {
    context.subscriptions.push(vscode.commands.registerCommand('ndlang.settings', () => openSettings(context)));
}

function openSettings(context: vscode.ExtensionContext): void {
    if (panel !== undefined) {
        panel.reveal();
        return;
    }
    panel = vscode.window.createWebviewPanel('ndlangSettings', 'ND-lang settings', vscode.ViewColumn.Active, { enableScripts: true, retainContextWhenHidden: true });
    const p = panel;
    p.onDidDispose(() => { panel = undefined; }, undefined, context.subscriptions);
    const render = (): void => { p.webview.html = page(p.webview, readFields(context.extension)); };
    render();
    p.webview.onDidReceiveMessage(async (msg: { kind: string; key?: string; values?: Record<string, unknown>; paths?: { key: string; path: string; wsl: boolean }[] }) => {
        if (msg.kind === 'browse' && msg.key !== undefined) {
            const kind = PATH_KINDS[msg.key];
            const picked = await vscode.window.showOpenDialog({ canSelectFiles: kind !== 'folder', canSelectFolders: kind === 'folder', canSelectMany: false, title: msg.key });
            if (picked === undefined || picked.length === 0) return;
            const value = insideWsl(msg.key) ? pickedToWsl(picked[0].fsPath) : picked[0].fsPath;
            void p.webview.postMessage({ kind: 'picked', key: msg.key, value });
        } else if (msg.kind === 'check' && msg.paths !== undefined) {
            const winList: string[] = [];
            const wslList: string[] = [];
            for (let i = 0; i < msg.paths.length; i++) (msg.paths[i].wsl ? wslList : winList).push(msg.paths[i].path);
            const r = await checkPaths(winList, wslList);
            void p.webview.postMessage({ kind: 'checked', win: r.win, wsl: r.wsl });
        } else if (msg.kind === 'save' && msg.values !== undefined) {
            const keys = Object.keys(msg.values);
            for (let i = 0; i < keys.length; i++) {
                const key = keys[i];
                const dot = key.indexOf('.');
                const v = msg.values[key];
                const empty = v === '' || v === null || (Array.isArray(v) && v.length === 0);
                await vscode.workspace.getConfiguration(key.slice(0, dot)).update(key.slice(dot + 1), empty ? undefined : v, vscode.ConfigurationTarget.Global);
            }
            void vscode.window.showInformationMessage('ND-lang: ' + keys.length + ' setting(s) saved to the user settings.');
            render();
        } else if (msg.kind === 'openJson') {
            void vscode.commands.executeCommand('workbench.action.openSettingsJson');
        }
    }, undefined, context.subscriptions);
}

function escapeHtml(s: string): string {
    return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
}

function page(webview: vscode.Webview, fields: Field[]): string {
    let nonce = '';
    const chars = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789';
    for (let i = 0; i < 32; i++) nonce += chars.charAt(Math.floor(Math.random() * chars.length));
    let body = '';
    let section = '';
    for (let i = 0; i < fields.length; i++) {
        const f = fields[i];
        if (f.section !== section) {
            section = f.section;
            body += '<h2>' + escapeHtml(section) + '</h2>';
        }
        const id = 'f' + i;
        let input: string;
        if (f.choices.length > 0) {
            input = '<select id="' + id + '">' + f.choices.map((c) => '<option' + (c === String(f.value) ? ' selected' : '') + '>' + escapeHtml(c) + '</option>').join('') + '</select>';
        } else if (f.type === 'array') {
            const lines = Array.isArray(f.value) ? (f.value as unknown[]).map(String).join('\n') : '';
            input = '<textarea id="' + id + '" rows="3" placeholder="one per line">' + escapeHtml(lines) + '</textarea>';
        } else if (f.type === 'boolean') {
            input = '<input type="checkbox" id="' + id + '"' + (f.value === true ? ' checked' : '') + '>';
        } else {
            const v = f.value === undefined || f.value === null ? '' : String(f.value);
            input = '<input type="' + (f.type === 'number' ? 'number' : 'text') + '" id="' + id + '" value="' + escapeHtml(v) + '" placeholder="empty: see below">';
        }
        const browse = f.pathKind !== '' && f.pathKind !== 'program' && f.type !== 'array' ? '<button class="browse" data-key="' + f.key + '">Browse...</button>' : '';
        body += '<div class="field" data-key="' + f.key + '" data-id="' + id + '" data-type="' + f.type + '" data-path="' + f.pathKind + '" data-wsl="' + (f.wsl ? '1' : '') + '">' +
            '<label for="' + id + '"><code>' + escapeHtml(f.key) + '</code>' + (f.wsl ? ' <span class="tag">path inside WSL</span>' : '') + (f.userSet ? ' <span class="tag set">set</span>' : '') + '</label>' +
            '<div class="row">' + input + browse + '</div>' +
            '<div class="check" id="' + id + '-check"></div>' +
            '<div class="desc">' + escapeHtml(f.description) + '</div></div>';
    }
    const meta = JSON.stringify(fields.map((f) => ({ key: f.key, type: f.type })));
    return `<!DOCTYPE html><html><head><meta charset="UTF-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src ${webview.cspSource} 'unsafe-inline'; script-src 'nonce-${nonce}';">
<style>
body { font-family: var(--vscode-font-family); color: var(--vscode-foreground); background: var(--vscode-editor-background); padding: 0 20px 80px; max-width: 900px; }
h1 { font-size: 1.4em; } h2 { font-size: 1.1em; margin-top: 28px; border-bottom: 1px solid var(--vscode-panel-border); padding-bottom: 4px; }
.field { margin: 14px 0; } label { display: block; margin-bottom: 4px; }
.row { display: flex; gap: 6px; }
input[type=text], input[type=number], textarea, select { flex: 1; background: var(--vscode-input-background); color: var(--vscode-input-foreground); border: 1px solid var(--vscode-input-border, transparent); padding: 4px 6px; font-family: var(--vscode-editor-font-family); }
input.changed, textarea.changed, select.changed { border-color: var(--vscode-focusBorder); }
button { background: var(--vscode-button-background); color: var(--vscode-button-foreground); border: none; padding: 5px 12px; cursor: pointer; }
button.browse { background: var(--vscode-button-secondaryBackground); color: var(--vscode-button-secondaryForeground); }
.desc { font-size: 0.9em; opacity: 0.75; margin-top: 3px; }
.tag { font-size: 0.8em; padding: 0 5px; border-radius: 3px; background: var(--vscode-badge-background); color: var(--vscode-badge-foreground); }
.check { font-size: 0.9em; margin-top: 3px; } .ok { color: var(--vscode-testing-iconPassed, green); } .bad { color: var(--vscode-errorForeground); font-weight: bold; }
.bar { position: fixed; bottom: 0; left: 0; right: 0; padding: 10px 20px; background: var(--vscode-sideBar-background, var(--vscode-editor-background)); border-top: 1px solid var(--vscode-panel-border); display: flex; gap: 8px; align-items: center; }
#status { opacity: 0.8; }
</style></head><body>
<h1>ND-lang settings</h1>
<p>Every setting of the extension. An empty field means the extension's own rule applies (written under each field). Save writes only what you changed, to your user settings.</p>
${body}
<div class="bar"><button id="save">Save</button><button id="check" class="browse">Check paths</button><button id="json" class="browse">Open settings.json</button><span id="status"></span></div>
<script nonce="${nonce}">
const vscode = acquireVsCodeApi();
const meta = ${meta};
const fields = Array.from(document.querySelectorAll('.field'));
function valueOf(el, type) {
    if (type === 'array') return el.value.split('\\n').map((s) => s.trim()).filter((s) => s.length > 0);
    if (type === 'boolean') return el.checked;
    if (type === 'number') return el.value === '' ? '' : Number(el.value);
    return el.value.trim();
}
const start = {};
for (const f of fields) { const el = document.getElementById(f.dataset.id); start[f.dataset.key] = JSON.stringify(valueOf(el, f.dataset.type));
    el.addEventListener('input', () => { el.classList.toggle('changed', JSON.stringify(valueOf(el, f.dataset.type)) !== start[f.dataset.key]); }); }
document.querySelectorAll('button.browse[data-key]').forEach((b) => b.addEventListener('click', () => vscode.postMessage({ kind: 'browse', key: b.dataset.key })));
document.getElementById('save').addEventListener('click', () => {
    const values = {};
    for (const f of fields) { const el = document.getElementById(f.dataset.id); const v = valueOf(el, f.dataset.type); if (JSON.stringify(v) !== start[f.dataset.key]) values[f.dataset.key] = v; }
    if (Object.keys(values).length === 0) { document.getElementById('status').textContent = 'nothing changed'; return; }
    vscode.postMessage({ kind: 'save', values });
});
document.getElementById('json').addEventListener('click', () => vscode.postMessage({ kind: 'openJson' }));
let asked = [];
document.getElementById('check').addEventListener('click', () => {
    asked = []; const paths = [];
    for (const f of fields) {
        const box = document.getElementById(f.dataset.id + '-check'); box.textContent = ''; box.className = 'check';
        if (f.dataset.path === '') continue;
        const el = document.getElementById(f.dataset.id); const v = valueOf(el, f.dataset.type);
        const list = Array.isArray(v) ? v : (v === '' ? [] : [v]);
        if (list.length === 0) { box.textContent = 'empty: the extension uses its own rule (below)'; continue; }
        for (const p of list) {
            if (f.dataset.path === 'program' && !/[\\\\/]/.test(p)) { box.textContent = '"' + p + '" is looked up on the PATH (not checked)'; continue; }
            asked.push({ id: f.dataset.id, path: p, wsl: f.dataset.wsl === '1' }); paths.push({ key: f.dataset.key, path: p, wsl: f.dataset.wsl === '1' });
        }
    }
    document.getElementById('status').textContent = paths.length === 0 ? 'no paths to check' : 'checking ' + paths.length + ' path(s)...';
    if (paths.length > 0) vscode.postMessage({ kind: 'check', paths });
});
window.addEventListener('message', (e) => {
    const m = e.data;
    if (m.kind === 'picked') { const f = fields.find((x) => x.dataset.key === m.key); const el = document.getElementById(f.dataset.id); el.value = m.value; el.dispatchEvent(new Event('input')); }
    if (m.kind === 'checked') {
        let wi = 0, li = 0, bad = 0;
        for (const a of asked) {
            const box = document.getElementById(a.id + '-check');
            let ok;
            if (a.wsl) { if (typeof m.wsl === 'string') { box.innerHTML += '<span class="bad">' + m.wsl + '</span> '; bad++; continue; } ok = m.wsl[li++]; } else ok = m.win[wi++];
            if (!ok) bad++;
            box.innerHTML += '<span class="' + (ok ? 'ok' : 'bad') + '">' + (ok ? 'found' : 'NOT FOUND') + ': ' + a.path.replace(/&/g, '&amp;').replace(/</g, '&lt;') + '</span><br>';
        }
        document.getElementById('status').textContent = bad === 0 ? 'all ' + asked.length + ' path(s) found' : bad + ' of ' + asked.length + ' path(s) NOT FOUND';
    }
});
</script></body></html>`;
}
