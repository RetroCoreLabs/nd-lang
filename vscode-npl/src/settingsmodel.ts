// The settings window without VS Code: which group and label every setting has, what an empty setting means, how a
// setting is checked (is the program or file there?), what Save writes, and the HTML of the window. settingsview.ts
// joins this to VS Code (the panel, the file dialog, the user settings). Nothing here imports 'vscode', so the
// headless tests (tests/run-tests.js) load this file directly and can render the page in a browser.

import * as fs from 'fs';
import * as path from 'path';
import * as childProcess from 'child_process';
import { pickedToWsl } from './plancrun';

// ---- The groups, in the order the window shows them ------------------------------------------------------------------

export interface Group {
    id: string;
    title: string;
    intro: string;     // one plain sentence under the heading
}

export const GROUPS: Group[] = [
    { id: 'npl', title: 'NPL', intro: 'The NPL compiler, and running and debugging an NPL program in the ND-100 emulator on this computer.' },
    { id: 'mac', title: 'MAC assembler', intro: 'The ND-100 assembler that turns MAC text into a program.' },
    { id: 'planc', title: 'PLANC compiler', intro: 'The PLANC compiler that checks the source as you type and shows the code beside it.' },
    { id: 'pc', title: 'Run on the PC', intro: 'Running a PLANC program on this computer: it is turned into C and built with a C compiler.' },
    { id: 'wsl', title: 'Run on the ND machines: the program inside WSL', intro: 'Windows only. The ND-500 and ND-100 runs start a Linux program inside WSL, because their assemblers and emulators are Linux programs.' },
    { id: 'nd500', title: 'Run on the ND-500 (nd500x, in WSL)', intro: 'Running a PLANC program in the ND-500 emulator nd500x, under SINTRAN III.' },
    { id: 'nd100', title: 'Run on the ND-100 (nd100x, in WSL)', intro: 'Running a PLANC program in the ND-100 emulator nd100x, under SINTRAN III.' },
    { id: 'c', title: 'C compilers', intro: 'The C compilers for the ND-100 and the ND-500. They run inside WSL. The commands that use them are not in the extension yet.' }
];

// ---- What each setting is -------------------------------------------------------------------------------------------

// What a setting holds. program: a path or a bare name looked up on the PATH; file, folder: a path; files, folders: a
// list of paths, one per line; lines: a list of text lines; text, choice, number: a plain value; yesno: true or false.
export type Kind = 'program' | 'file' | 'folder' | 'files' | 'folders' | 'lines' | 'text' | 'choice' | 'number' | 'yesno';

export interface SettingInfo {
    group: string;
    label: string;
    kind: Kind;
    wsl?: boolean;       // on Windows the path is a path INSIDE WSL (the program is run through wsl.exe)
    bundled?: string;    // empty: the program of this name inside the package (bin/<platform>-<arch>/) is used
    onPath?: string;     // empty (and nothing inside the package): this program name is looked up on the PATH
    empty?: string;      // what is used when the setting is empty, in plain words
    folder?: boolean;    // saved to the settings of the open folder (workspace), not to the user settings
}

// Every setting of package.json must be in this table: the test "the window shows every setting" fails otherwise.
export const SETTINGS: Record<string, SettingInfo> = {
    'npl.serverPath': { group: 'npl', label: 'NPL compiler', kind: 'program', bundled: 'npl', onPath: 'npl', empty: 'the npl program inside the package; when the package has none, npl on the PATH' },
    'npl.entry': { group: 'npl', label: 'Start address of the program', kind: 'text', empty: 'no start address is given to the assembler' },
    'npl.preview.position': { group: 'npl', label: 'Where the MAC text opens', kind: 'choice' },
    'npl.tools.nd100x': { group: 'npl', label: 'ND-100 emulator for NPL', kind: 'program', onPath: 'nd100x', empty: 'nd100x on the PATH (the emulator is not part of the package)' },
    'npl.debug.port': { group: 'npl', label: 'Debugger port', kind: 'number' },
    'npl.tools.mac': { group: 'mac', label: 'MAC assembler', kind: 'program', bundled: 'mac', onPath: 'mac', empty: 'the mac program inside the package; when the package has none, mac on the PATH' },
    'planc.serverPath': { group: 'planc', label: 'PLANC compiler', kind: 'program', bundled: 'planc', onPath: 'planc', empty: 'the planc program inside the package; when the package has none, planc on the PATH' },
    'planc.target': { group: 'planc', label: 'Machine the source is checked for', kind: 'choice' },
    'planc.messages': { group: 'planc', label: 'Message texts (modern, or the real compiler texts)', kind: 'choice' },
    'ndlang.debug.radix': { group: 'planc', label: 'Debugger radix (octal, decimal or hex)', kind: 'choice' },
    'planc.includePaths': { group: 'planc', label: 'Folders for $INCLUDE files', kind: 'folders', empty: 'only the folder of the file itself' },
    'planc.tools.run': { group: 'pc', label: 'Run program (planc-run)', kind: 'program', bundled: 'planc-run', onPath: 'planc-run', empty: 'the planc-run program inside the package; when the package has none, planc-run on the PATH' },
    'planc.tools.cc': { group: 'pc', label: 'C compiler for the PC', kind: 'program', empty: 'gcc on the PATH' },
    'planc.tools.gdb': { group: 'pc', label: 'gdb for debugging on the PC', kind: 'program', onPath: 'gdb', empty: 'the gdb beside the C compiler when that is a path; else gdb on the PATH' },
    'planc.tools.gdbserver': { group: 'pc', label: 'gdbserver for debugging on the PC', kind: 'program', onPath: 'gdbserver', empty: 'the gdbserver beside the C compiler when that is a path; else gdbserver on the PATH' },
    'planc.wsl.runProgram': { group: 'wsl', label: 'Run program inside WSL (planc-run)', kind: 'file', wsl: true, empty: 'nothing: the ND-500 and ND-100 runs cannot start on Windows without it' },
    'planc.nd500.nd500x': { group: 'nd500', label: 'ND-500 emulator (nd500x)', kind: 'program', wsl: true, empty: 'the environment variable ND500X, read by planc-run inside WSL' },
    'planc.nd500.sintranRoot': { group: 'nd500', label: 'SINTRAN folder', kind: 'folder', wsl: true, empty: 'the environment variable SINTRAN_ROOT, read by planc-run inside WSL' },
    'planc.nd500.plancLib': { group: 'nd500', label: 'PLANC library (PLANC-LIB.NRF)', kind: 'file', wsl: true, empty: 'the environment variable NDLINK_PLANC_LIB, read by planc-run inside WSL' },
    'planc.nd500.assembler': { group: 'nd500', label: 'ND-500 assembler (nd500-as)', kind: 'program', wsl: true, onPath: 'nd500-as', empty: 'the environment variable ND500_AS; without it, nd500-as on the PATH inside WSL' },
    'planc.nd500.libraries': { group: 'nd500', label: 'More libraries', kind: 'files', wsl: true, empty: 'only the PLANC library' },
    'planc.nd500.input': { group: 'nd500', label: 'Input lines for the program', kind: 'lines', empty: 'the program reads EXIT at once' },
    'planc.nd100.nd100x': { group: 'nd100', label: 'ND-100 emulator (nd100x)', kind: 'program', wsl: true, empty: 'the environment variable ND100X, read by planc-run inside WSL' },
    'planc.nd100.image': { group: 'nd100', label: 'Disk image with SINTRAN III', kind: 'file', wsl: true, empty: 'the environment variable ND100_IMAGE, read by planc-run inside WSL' },
    'planc.nd100.assembler': { group: 'nd100', label: 'ND-100 assembler (nd100-as)', kind: 'program', wsl: true, onPath: 'nd100-as', empty: 'the environment variable ND100_AS; without it, nd100-as on the PATH inside WSL' },
    'planc.nd100.input': { group: 'nd100', label: 'Input lines for the program', kind: 'lines', empty: 'nothing is typed at the program' },
    'planc.nd100.keepMachine': { group: 'nd100', label: 'Keep one SINTRAN up between runs', kind: 'yesno' },
    'ndlang.c.nd100.compiler': { group: 'c', label: 'ND-100 C compiler', kind: 'program', wsl: true },
    'ndlang.c.nd100.assembler': { group: 'c', label: 'ND-100 assembler for C', kind: 'program', wsl: true },
    'ndlang.c.nd500.compiler': { group: 'c', label: 'ND-500 C compiler', kind: 'program', wsl: true },
    'ndlang.c.nd500.assembler': { group: 'c', label: 'ND-500 assembler for C', kind: 'program', wsl: true },
    'ndlang.c.ndFolder': { group: 'c', label: 'This folder holds ND C programs', kind: 'yesno', folder: true }
};

// A setting as the window shows it: the table above plus what package.json and the user settings say.
export interface Field {
    key: string;
    info: SettingInfo;
    description: string;
    choices: string[];
    defaultValue: unknown;
    userValue: unknown;        // the value in the user settings, undefined when not set there
    folderValue: unknown;      // the value in the workspace or folder settings, which win over the user settings
    value: unknown;            // the value in effect now
    wsl: boolean;              // info.wsl, on Windows only; on Linux the same setting is a plain Linux path
}

// The settings of package.json (contributes.configuration), in file order, with type, description and default.
export interface Contributed {
    key: string;
    type: string;
    description: string;
    choices: string[];
    defaultValue: unknown;
}

export function contributedSettings(packageJson: { contributes: { configuration: unknown } }): Contributed[] {
    const c = packageJson.contributes.configuration;
    const groups = (Array.isArray(c) ? c : [c]) as { properties: Record<string, Record<string, unknown>> }[];
    const out: Contributed[] = [];
    for (let g = 0; g < groups.length; g++) {
        const props = groups[g].properties;
        const keys = Object.keys(props);
        for (let i = 0; i < keys.length; i++) {
            const p = props[keys[i]];
            out.push({
                key: keys[i],
                type: String(p.type),
                description: String(p.markdownDescription ?? p.description ?? ''),
                choices: Array.isArray(p.enum) ? (p.enum as unknown[]).map(String) : [],
                defaultValue: p.default
            });
        }
    }
    return out;
}

// The settings of package.json that the table above does not know: the window would not show them.
export function missingFromWindow(packageJson: { contributes: { configuration: unknown } }): string[] {
    const all = contributedSettings(packageJson);
    const missing: string[] = [];
    for (let i = 0; i < all.length; i++) if (SETTINGS[all[i].key] === undefined) missing.push(all[i].key);
    return missing;
}

// Fields in window order: by group, then in the order of the table.
export function makeFields(packageJson: { contributes: { configuration: unknown } }, windows: boolean,
    read: (key: string) => { user: unknown; folder: unknown; value: unknown }): Field[] {
    const all = contributedSettings(packageJson);
    const byKey: Record<string, Contributed> = {};
    for (let i = 0; i < all.length; i++) byKey[all[i].key] = all[i];
    const fields: Field[] = [];
    for (let g = 0; g < GROUPS.length; g++) {
        const keys = Object.keys(SETTINGS);
        for (let i = 0; i < keys.length; i++) {
            const info = SETTINGS[keys[i]];
            const c = byKey[keys[i]];
            if (info.group !== GROUPS[g].id || c === undefined) continue;
            const r = read(keys[i]);
            fields.push({
                key: keys[i], info, description: c.description, choices: c.choices, defaultValue: c.defaultValue,
                userValue: r.user, folderValue: r.folder, value: r.value, wsl: windows && info.wsl === true
            });
        }
    }
    return fields;
}

// ---- Check: is the program, file or folder there? -------------------------------------------------------------------

// One question to answer. host: on this computer; wsl: inside WSL (on Linux and Mac: on this computer too, with sh).
// exists: the path is there; path: the bare name is found on the PATH.
export interface Probe {
    where: 'host' | 'wsl';
    test: 'exists' | 'path';
    target: string;
}

// The plan for one setting: the questions, and how to word the answer. A plan without probes has its answer already.
export interface CheckPlan {
    probes: Probe[];
    what: string[];       // per probe, the words shown before found / not found
    none?: string;        // no probes: why the setting is not checked (empty: nothing to check, no mark is shown)
}

export interface CheckContext {
    bundledPath: (name: string) => string;   // where a program inside the package would be
    workspaceFolder?: string;                // a relative $INCLUDE folder is taken from here
}

function isBareName(s: string): boolean {
    return s.indexOf('/') < 0 && s.indexOf('\\') < 0;
}

// What to test for a setting with the given value (as the window holds it now, not yet saved).
export function planCheck(f: Field, value: unknown, ctx: CheckContext): CheckPlan {
    const kind = f.info.kind;
    if (kind === 'text' || kind === 'choice' || kind === 'number' || kind === 'lines' || kind === 'yesno') return { probes: [], what: [], none: '' };
    const where: 'host' | 'wsl' = f.wsl ? 'wsl' : 'host';
    const inWsl = f.wsl ? ' inside WSL' : '';
    const list = Array.isArray(value) ? (value as unknown[]).map(String) : (value === undefined || value === null || String(value) === '' ? [] : [String(value)]);
    if (list.length === 0) {
        // empty: test what is used instead, when that is something this window can find
        if (f.info.bundled !== undefined) {
            const p = ctx.bundledPath(f.info.bundled);
            if (fs.existsSync(p)) return { probes: [{ where: 'host', test: 'exists', target: p }], what: ['the program inside the package'] };
            return { probes: [{ where: 'host', test: 'path', target: f.info.onPath ?? f.info.bundled }], what: ['not inside the package; ' + (f.info.onPath ?? f.info.bundled) + ' on the PATH'] };
        }
        if (f.info.onPath !== undefined) return { probes: [{ where, test: 'path', target: f.info.onPath }], what: [f.info.onPath + ' on the PATH' + inWsl] };
        return { probes: [], what: [], none: 'empty, not checked: ' + (f.info.empty ?? 'nothing is used') };
    }
    const probes: Probe[] = [];
    const what: string[] = [];
    for (let i = 0; i < list.length; i++) {
        let p = list[i];
        if (kind === 'program' && isBareName(p)) {
            probes.push({ where, test: 'path', target: p });
            what.push(p + ' on the PATH' + inWsl);
            continue;
        }
        if (where === 'host' && !path.isAbsolute(p) && ctx.workspaceFolder !== undefined) p = path.join(ctx.workspaceFolder, p);
        probes.push({ where, test: 'exists', target: p });
        what.push(p + inWsl);
    }
    return { probes, what };
}

// A name on the PATH of this computer. On Windows the name may leave out .exe, .cmd ... (PATHEXT), as the shell does.
export function findOnPath(name: string, pathVar: string, pathExt: string, windows: boolean, exists: (p: string) => boolean): string | undefined {
    const dirs = pathVar.split(windows ? ';' : ':');
    const exts = windows ? [''].concat(pathExt.split(';').filter((e) => e.length > 0)) : [''];
    for (let d = 0; d < dirs.length; d++) {
        if (dirs[d] === '') continue;
        for (let e = 0; e < exts.length; e++) {
            const p = path.join(dirs[d], name + exts[e]);
            if (exists(p)) return p;
        }
    }
    return undefined;
}

// The shell script that answers WSL probes in ONE start of wsl.exe: each argument is e:<path> (is it there?) or
// c:<name> (is it on the PATH?); one line Y or N per argument, in order.
export const WSL_SCRIPT = 'for a; do case "$a" in e:*) if [ -e "${a#e:}" ]; then echo Y; else echo N; fi;; *) if command -v "${a#c:}" >/dev/null 2>&1; then echo Y; else echo N; fi;; esac; done';

export function wslArgs(probes: Probe[]): string[] {
    const out: string[] = [];
    for (let i = 0; i < probes.length; i++) out.push((probes[i].test === 'exists' ? 'e:' : 'c:') + probes[i].target);
    return out;
}

// The lines the script printed, as answers; a string when the count is wrong (WSL did not start, or failed).
export function parseWslAnswer(stdout: string, count: number): boolean[] | string {
    const lines = stdout.replace(/\r/g, '').split('\n').filter((l) => l === 'Y' || l === 'N');
    if (lines.length !== count) return 'WSL did not answer (' + lines.length + ' of ' + count + ' answers)';
    return lines.map((l) => l === 'Y');
}

// Answers every probe: the host ones with the file system, the WSL ones with one call of wsl.exe (on Windows) or sh.
export function runProbes(probes: Probe[], windows: boolean): Promise<(boolean | string)[]> {
    const answers: (boolean | string)[] = new Array(probes.length);
    const wslIndex: number[] = [];
    for (let i = 0; i < probes.length; i++) {
        const p = probes[i];
        if (p.where === 'wsl') { wslIndex.push(i); continue; }
        if (p.test === 'exists') answers[i] = fs.existsSync(p.target);
        else answers[i] = findOnPath(p.target, process.env.PATH ?? process.env.Path ?? '', process.env.PATHEXT ?? '.EXE;.CMD;.BAT', windows, fs.existsSync) !== undefined;
    }
    if (wslIndex.length === 0) return Promise.resolve(answers);
    const list: Probe[] = [];
    for (let i = 0; i < wslIndex.length; i++) list.push(probes[wslIndex[i]]);
    // planc-run is started with wsl.exe -- ... (plancrun.ts): no login shell, so this sees the same PATH it does
    const command = windows ? 'wsl.exe' : 'sh';
    const args = (windows ? ['-e', 'sh', '-c', WSL_SCRIPT, 'sh'] : ['-c', WSL_SCRIPT, 'sh']).concat(wslArgs(list));
    return new Promise((resolve) => {
        childProcess.execFile(command, args, { windowsHide: true, timeout: 30000 }, (err, stdout, stderr) => {
            let r = parseWslAnswer(String(stdout), list.length);
            if (typeof r === 'string' && err !== null) r = 'WSL did not answer: ' + err.message.split('\n')[0];
            else if (typeof r === 'string' && String(stderr).trim() !== '') r = 'WSL did not answer: ' + String(stderr).trim().split('\n')[0];
            for (let i = 0; i < wslIndex.length; i++) answers[wslIndex[i]] = typeof r === 'string' ? r : r[i];
            resolve(answers);
        });
    });
}

// The mark of one row after Check. ok: everything found; bad: something not found; none: not checked (text says why).
export interface RowStatus {
    state: 'ok' | 'bad' | 'none';
    lines: string[];
}

export function rowStatus(plan: CheckPlan, answers: (boolean | string)[]): RowStatus {
    if (plan.probes.length === 0) return { state: 'none', lines: plan.none === undefined || plan.none === '' ? [] : [plan.none] };
    let bad = false;
    const lines: string[] = [];
    for (let i = 0; i < plan.probes.length; i++) {
        const a = answers[i];
        if (typeof a === 'string') { bad = true; lines.push(plan.what[i] + ': ' + a); continue; }
        if (!a) bad = true;
        lines.push((a ? 'found: ' : 'not found: ') + plan.what[i]);
    }
    return { state: bad ? 'bad' : 'ok', lines };
}

// ---- Browse: the path a picked file gives ---------------------------------------------------------------------------

// A file picked in the Windows dialog for a WSL setting. A file in the WSL share of the distribution wsl.exe starts
// gives its Linux path; a file on a drive its /mnt/<drive>/ path (WSL mounts the drives there). A file in the share of
// ANOTHER distribution is refused: wsl.exe would not see it at that path.
export function pickedForWsl(fsPath: string, distro: string | undefined): { value: string } | { error: string } {
    const m = /^\\\\(?:wsl\.localhost|wsl\$)\\([^\\]+)/i.exec(fsPath);
    if (m !== null && distro !== undefined && m[1].toLowerCase() !== distro.toLowerCase()) {
        return { error: 'That file is in the WSL distribution "' + m[1] + '", but wsl.exe starts "' + distro + '". Pick a file in \\\\wsl.localhost\\' + distro + '.' };
    }
    if (m === null && !/^[A-Za-z]:\\/.test(fsPath)) return { error: 'This path cannot be reached from WSL: ' + fsPath };
    return { value: pickedToWsl(fsPath) };
}

// ---- Save: what is written to the user settings ---------------------------------------------------------------------

// The value as the window holds it, put in the shape of the setting: lists without empty lines, numbers as numbers.
function normal(f: Field, v: unknown): unknown {
    if (Array.isArray(v)) return (v as unknown[]).map((s) => String(s).trim()).filter((s) => s.length > 0);
    if (f.info.kind === 'number') return v === '' || v === null || v === undefined ? undefined : Number(v);
    if (f.info.kind === 'yesno') return v === true || v === 'true';
    if (typeof v === 'string') return v.trim();
    return v;
}

function same(a: unknown, b: unknown): boolean {
    return JSON.stringify(a) === JSON.stringify(b);
}

// The writes for Save: one per setting whose user value changes. undefined removes the setting from the user settings:
// a value equal to the default, or an empty field, is never written (the default applies).
export function computeWrites(fields: Field[], edited: Record<string, unknown>): { key: string; value: unknown }[] {
    const out: { key: string; value: unknown }[] = [];
    for (let i = 0; i < fields.length; i++) {
        const f = fields[i];
        if (!Object.prototype.hasOwnProperty.call(edited, f.key)) continue;
        let v = normal(f, edited[f.key]);
        if (v === '' || v === undefined || (Array.isArray(v) && v.length === 0) || same(v, f.defaultValue)) v = undefined;
        // a folder setting is compared with what the folder holds, the others with the user settings
        if (!same(v, f.info.folder === true ? f.folderValue : f.userValue)) out.push({ key: f.key, value: v });
    }
    return out;
}

// ---- The page -------------------------------------------------------------------------------------------------------

export function escapeHtml(s: string): string {
    return s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
}

function show(v: unknown): string {
    if (Array.isArray(v)) return v.length === 0 ? 'empty' : (v as unknown[]).join(', ');
    return v === undefined || v === null || v === '' ? 'empty' : String(v);
}

// The whole page. cspSource: the webview's own source (webview.cspSource); nonce: a fresh random string for the script.
// note: the text of the message line at the bottom (for example "Saved 2 settings"); empty: "Nothing changed."
export function renderPage(fields: Field[], nonce: string, cspSource: string, windows: boolean, note = ''): string {
    let nav = '';
    let body = '';
    for (let g = 0; g < GROUPS.length; g++) {
        const group = GROUPS[g];
        let rows = '';
        for (let i = 0; i < fields.length; i++) {
            const f = fields[i];
            if (f.info.group !== group.id) continue;
            rows += renderRow(f, i);
        }
        if (rows === '') continue;
        if (group.id === 'wsl' && !windows) continue;
        nav += '<a href="#g-' + group.id + '">' + escapeHtml(group.title.replace(/ \(.*\)$/, '').replace(/:.*$/, '')) + '</a>';
        body += '<section id="g-' + group.id + '"><h2>' + escapeHtml(group.title) + '</h2><p class="intro">' + escapeHtml(group.intro) + '</p>' + rows + '</section>';
    }
    const kinds: Record<string, string> = {};
    for (let i = 0; i < fields.length; i++) kinds[fields[i].key] = fields[i].info.kind;
    return `<!DOCTYPE html>
<html lang="en"><head><meta charset="UTF-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src ${cspSource} 'unsafe-inline'; script-src 'nonce-${nonce}';">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ND-lang settings</title>
<style>
:root { --gap: 14px; --line: var(--vscode-contrastBorder, var(--vscode-widget-border, var(--vscode-panel-border, var(--vscode-descriptionForeground)))); }
* { box-sizing: border-box; }
body { margin: 0; padding: 0 0 72px; font-family: var(--vscode-font-family); font-size: var(--vscode-font-size, 13px); color: var(--vscode-foreground); background: var(--vscode-editor-background); line-height: 1.45; }
main { max-width: 860px; margin: 0 auto; padding: 8px 24px 0; }
header h1 { font-size: 1.6em; font-weight: 600; margin: 18px 0 4px; }
header p { margin: 0 0 12px; color: var(--vscode-descriptionForeground); }
nav { display: flex; flex-wrap: wrap; gap: 6px; margin: 0 0 8px; }
nav a { font-size: .92em; padding: 2px 10px; border-radius: 11px; border: 1px solid var(--line); color: var(--vscode-textLink-foreground); text-decoration: none; }
nav a:hover, nav a:focus { color: var(--vscode-textLink-activeForeground); outline: 1px solid var(--vscode-focusBorder); }
section { margin: 22px 0 0; padding: 4px 18px 10px; border: 1px solid var(--line); border-radius: 6px; background: var(--vscode-sideBar-background, transparent); }
h2 { font-size: 1.15em; font-weight: 600; margin: 12px 0 2px; }
.intro { margin: 0 0 6px; color: var(--vscode-descriptionForeground); }
.row { padding: var(--gap) 0; border-top: 1px solid var(--line); }
.row:first-of-type { border-top: none; }
.head { display: flex; flex-wrap: wrap; align-items: baseline; gap: 4px 10px; }
.head label { font-weight: 600; }
.id { font-family: var(--vscode-editor-font-family); font-size: .85em; color: var(--vscode-descriptionForeground); opacity: .8; }
.tag { font-size: .8em; padding: 0 7px; border-radius: 9px; background: var(--vscode-badge-background); color: var(--vscode-badge-foreground); white-space: nowrap; }
.tag.local { background: transparent; color: var(--vscode-editorWarning-foreground, var(--vscode-foreground)); border: 1px solid currentColor; }
.desc { margin: 2px 0 8px; color: var(--vscode-descriptionForeground); }
.edit { display: flex; gap: 6px; align-items: flex-start; }
input[type=text], input[type=number], textarea, select { flex: 1; min-width: 0; padding: 4px 8px; font: inherit; font-family: var(--vscode-editor-font-family); color: var(--vscode-input-foreground); background: var(--vscode-input-background); border: 1px solid var(--vscode-input-border, var(--line)); border-radius: 2px; }
select { font-family: inherit; background: var(--vscode-dropdown-background); color: var(--vscode-dropdown-foreground); border-color: var(--vscode-dropdown-border, var(--line)); flex: 0 1 240px; }
input[type=number] { flex: 0 1 140px; }
textarea { resize: vertical; min-height: 3.4em; }
input:focus, textarea:focus, select:focus, button:focus-visible { outline: 1px solid var(--vscode-focusBorder); outline-offset: -1px; }
input::placeholder, textarea::placeholder { color: var(--vscode-input-placeholderForeground); }
.changed { border-color: var(--vscode-inputValidation-infoBorder, var(--vscode-focusBorder)) !important; }
button { font: inherit; padding: 4px 14px; border-radius: 2px; cursor: pointer; border: 1px solid var(--vscode-button-border, transparent); color: var(--vscode-button-foreground); background: var(--vscode-button-background); white-space: nowrap; }
button:hover { background: var(--vscode-button-hoverBackground); }
button.second { color: var(--vscode-button-secondaryForeground); background: var(--vscode-button-secondaryBackground); }
button.second:hover { background: var(--vscode-button-secondaryHoverBackground); }
.row.filled .empty { display: none; }
.empty { margin-top: 5px; font-size: .92em; color: var(--vscode-descriptionForeground); }
.status { margin-top: 5px; font-size: .92em; display: flex; gap: 6px; align-items: flex-start; }
.status .mark { flex: none; width: 1.2em; text-align: center; font-weight: 700; }
.status.ok { color: var(--vscode-testing-iconPassed, var(--vscode-foreground)); }
.status.bad { color: var(--vscode-errorForeground); }
.status.none { color: var(--vscode-descriptionForeground); }
.status .text { word-break: break-all; }
.bar { position: fixed; left: 0; right: 0; bottom: 0; display: flex; flex-wrap: wrap; gap: 8px; align-items: center; padding: 10px 24px; background: var(--vscode-editorWidget-background, var(--vscode-editor-background)); border-top: 1px solid var(--line); }
.bar .space { flex: 1; }
#msg { color: var(--vscode-descriptionForeground); }
@media (max-width: 520px) { main { padding: 4px 12px 0; } section { padding: 2px 10px 8px; } .edit { flex-wrap: wrap; } .bar { padding: 8px 12px; } }
</style></head><body>
<main>
<header><h1>ND-lang settings</h1>
<p>The compilers, assemblers and emulators the extension uses, and where they are. Leave a field empty to use what is written under it. Check looks for every program and file; Save writes your changes to your user settings.</p></header>
<nav>${nav}</nav>
${body}
</main>
<div class="bar"><button id="save">Save</button><button id="cancel" class="second">Cancel</button><button id="check" class="second">Check</button><span id="msg">${escapeHtml(note === '' ? 'Nothing changed.' : note)}</span><span class="space"></span><button id="json" class="second" title="Open the user settings file itself">Open settings.json</button></div>
<script nonce="${nonce}">
const vscode = acquireVsCodeApi();
const kinds = ${JSON.stringify(kinds).replace(/</g, '\\u003c')};
const rows = Array.from(document.querySelectorAll('.row'));
function input(key) { return document.getElementById('v-' + key); }
function valueOf(key) {
    const el = input(key); const k = kinds[key];
    if (k === 'lines' || k === 'files' || k === 'folders') return el.value.split('\\n').map((s) => s.trim()).filter((s) => s.length > 0);
    if (k === 'number') return el.value === '' ? '' : Number(el.value);
    return el.value.trim();
}
const start = {};
function changed() { const out = {}; for (const r of rows) { const k = r.dataset.key; const v = valueOf(k); if (JSON.stringify(v) !== start[k]) out[k] = v; } return out; }
// the line "Empty: ..." is only shown while the field is empty
function filled(r) { const v = valueOf(r.dataset.key); r.classList.toggle('filled', Array.isArray(v) ? v.length > 0 : v !== ''); }
function count() { const n = Object.keys(changed()).length; document.getElementById('msg').textContent = n === 0 ? 'Nothing changed.' : n + ' change' + (n === 1 ? '' : 's') + ' not saved.'; }
function setStatus(key, state, lines) {
    const box = document.getElementById('s-' + key);
    if (!box) return;
    box.className = 'status ' + state; box.textContent = '';
    if (lines.length === 0) return;
    const mark = document.createElement('span'); mark.className = 'mark';
    mark.textContent = state === 'ok' ? '\\u2713' : state === 'bad' ? '\\u2717' : '\\u2013';
    mark.title = state === 'ok' ? 'found' : state === 'bad' ? 'not found' : 'not checked';
    const text = document.createElement('span'); text.className = 'text'; text.textContent = lines.join('; ');
    box.append(mark, text);
}
for (const r of rows) {
    const k = r.dataset.key; start[k] = JSON.stringify(valueOf(k));
    const el = input(k); filled(r);
    el.addEventListener('input', () => {
        filled(r);
        el.classList.toggle('changed', JSON.stringify(valueOf(k)) !== start[k]);
        if (document.getElementById('s-' + k)) setStatus(k, 'none', ['not checked']);
        count();
    });
}
document.querySelectorAll('button.browse').forEach((b) => b.addEventListener('click', () => vscode.postMessage({ kind: 'browse', key: b.dataset.key })));
document.getElementById('save').addEventListener('click', () => {
    const values = changed();
    if (Object.keys(values).length === 0) { document.getElementById('msg').textContent = 'Nothing changed, nothing to save.'; return; }
    vscode.postMessage({ kind: 'save', values });
});
document.getElementById('cancel').addEventListener('click', () => vscode.postMessage({ kind: 'cancel' }));
document.getElementById('json').addEventListener('click', () => vscode.postMessage({ kind: 'openJson' }));
document.getElementById('check').addEventListener('click', () => {
    const values = {}; for (const r of rows) values[r.dataset.key] = valueOf(r.dataset.key);
    for (const r of rows) if (document.getElementById('s-' + r.dataset.key)) setStatus(r.dataset.key, 'none', ['checking...']);
    document.getElementById('msg').textContent = 'Checking...';
    vscode.postMessage({ kind: 'check', values });
});
window.addEventListener('message', (e) => {
    const m = e.data;
    if (m.kind === 'picked') {
        const el = input(m.key); const k = kinds[m.key];
        if (k === 'files' || k === 'folders') el.value = (el.value.trim() === '' ? '' : el.value.replace(/\\s+$/, '') + '\\n') + m.value; else el.value = m.value;
        el.dispatchEvent(new Event('input'));
    } else if (m.kind === 'checked') {
        let ok = 0, bad = 0, none = 0;
        for (const key of Object.keys(m.status)) { const s = m.status[key]; setStatus(key, s.state, s.lines); if (s.state === 'ok') ok++; else if (s.state === 'bad') bad++; else if (s.lines.length > 0) none++; }
        document.getElementById('msg').textContent = ok + ' found, ' + bad + ' not found, ' + none + ' not checked.';
    } else if (m.kind === 'message') {
        document.getElementById('msg').textContent = m.text;
    }
});
</script></body></html>`;
}

function renderRow(f: Field, i: number): string {
    const k = f.info.kind;
    const id = 'v-' + f.key;
    let control: string;
    if (k === 'yesno') {
        control = '<select id="' + id + '">' + ['false', 'true'].map((c) => '<option value="' + c + '"' + (c === String(f.value === true) ? ' selected' : '') + '>' + (c === 'true' ? 'yes' : 'no') + '</option>').join('') + '</select>';
    } else if (k === 'choice') {
        control = '<select id="' + id + '">' + f.choices.map((c) => '<option' + (c === String(f.value) ? ' selected' : '') + '>' + escapeHtml(c) + '</option>').join('') + '</select>';
    } else if (k === 'lines' || k === 'files' || k === 'folders') {
        const v = Array.isArray(f.value) ? (f.value as unknown[]).map(String).join('\n') : '';
        control = '<textarea id="' + id + '" rows="' + Math.max(2, Array.isArray(f.value) ? f.value.length + 1 : 2) + '" placeholder="one per line">' + escapeHtml(v) + '</textarea>';
    } else {
        const v = f.value === undefined || f.value === null ? '' : String(f.value);
        const ph = f.wsl ? 'a Linux path inside WSL, for example /usr/local/bin/...' : (k === 'program' ? 'a program name or its full path' : '');
        control = '<input type="' + (k === 'number' ? 'number' : 'text') + '" id="' + id + '" value="' + escapeHtml(v) + '" placeholder="' + escapeHtml(ph) + '" spellcheck="false">';
    }
    const pathy = k === 'program' || k === 'file' || k === 'folder' || k === 'files' || k === 'folders';
    const browse = pathy ? '<button class="browse second" data-key="' + f.key + '" title="' + (f.wsl ? 'Pick the file in the WSL share; the window writes its Linux path' : 'Pick the file') + '">' + (f.wsl ? 'Browse WSL...' : 'Browse...') + '</button>' : '';
    const tags = (f.wsl ? '<span class="tag" title="This path is a Linux path inside WSL, not a Windows path">WSL path</span>' : '') +
        (f.folderValue !== undefined ? '<span class="tag local" title="The settings of this folder win over the user settings">this folder sets: ' + escapeHtml(show(f.folderValue)) + '</span>' : '');
    const def = f.defaultValue;
    const defEmpty = def === '' || def === undefined || (Array.isArray(def) && def.length === 0);
    const emptyText = f.info.empty !== undefined ? 'Empty: ' + f.info.empty + '.' : (!defEmpty && k !== 'choice' ? 'Empty: ' + show(def) + ' (the default).' : '');
    return '<div class="row" data-key="' + f.key + '" data-index="' + i + '">' +
        '<div class="head"><label for="' + id + '">' + escapeHtml(f.info.label) + '</label><span class="id">' + escapeHtml(f.key) + '</span>' + tags + '</div>' +
        '<div class="desc">' + escapeHtml(f.description) + '</div>' +
        '<div class="edit">' + control + browse + '</div>' +
        (emptyText !== '' ? '<div class="empty">' + escapeHtml(emptyText) + '</div>' : '') +
        (pathy ? '<div class="status none" id="s-' + f.key + '"><span class="mark" title="not checked">–</span><span class="text">not checked</span></div>' : '') +
        '</div>';
}
