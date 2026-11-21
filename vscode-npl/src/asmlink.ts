// The highlight between a source file and its assembly view beside it, both ways: the cursor in the source lights up the
// assembly lines its line became (and scrolls the first of them into view), and the cursor in the assembly lights up the
// source line that line belongs to. One module for every view that has line information; the map itself is asmlines.ts.
//
// A view is a read-only document of its own scheme whose query is the URI of its source file (planc.ts, cbeside.ts). Each
// view that has line information is registered here: with the format of the marks in its text (registerAsmLink), or as a
// view whose maker hands over the source line of every line beside the text (registerGivenLink, giveLineMap: the NPL views,
// whose MAC text has no marks; the line map comes from npl --map).

import * as vscode from 'vscode';
import { AsmLineFormat, AsmLineMap, buildAsmLineMap, buildGivenLineMap } from './asmlines';

const formats = new Map<string, AsmLineFormat | 'given'>(); // view scheme -> format of its marks, or 'given'
const maps = new Map<string, { version: number; map: AsmLineMap }>(); // view URI -> map of its current text
const given = new Map<string, { text: string; map: AsmLineMap }>(); // view URI -> the text made and its list of lines
let lit: vscode.TextEditorDecorationType | undefined;

function mapOf(view: vscode.TextDocument): AsmLineMap | undefined {
    const format = formats.get(view.uri.scheme);
    if (format === undefined) return undefined;
    if (format === 'given') {
        // the list belongs to the text it was made with; a view that shows another text lights up nothing
        const g = given.get(view.uri.toString());
        return g !== undefined && g.text === view.getText() ? g.map : undefined;
    }
    const key = view.uri.toString();
    const old = maps.get(key);
    if (old !== undefined && old.version === view.version) return old.map;
    const map = buildAsmLineMap(format, view.getText());
    maps.set(key, { version: view.version, map });
    return map;
}

function isView(doc: vscode.TextDocument): boolean {
    return formats.has(doc.uri.scheme);
}

// the cursor moved in the source: light up its code in every visible view of that source
function fromSource(source: vscode.TextEditor): void {
    const key = source.document.uri.toString();
    const line = source.selection.active.line + 1;
    source.setDecorations(lit!, []); // a highlight set from a view goes when the cursor is in the source again
    const editors = vscode.window.visibleTextEditors;
    for (let i = 0; i < editors.length; i++) {
        const e = editors[i];
        if (!isView(e.document) || e.document.uri.query !== key) continue;
        const map = mapOf(e.document);
        if (map === undefined) continue;
        const ranges = map.rangesOf(line);
        const shown: vscode.Range[] = [];
        for (let k = 0; k < ranges.length; k++) shown.push(new vscode.Range(ranges[k].first - 1, 0, ranges[k].last - 1, 0));
        e.setDecorations(lit!, shown);
        if (shown.length > 0) e.revealRange(shown[0], vscode.TextEditorRevealType.InCenterIfOutsideViewport);
    }
}

// the cursor moved in a view: light up the source line it belongs to, and the whole code of that line in the view itself
function fromView(view: vscode.TextEditor): void {
    const map = mapOf(view.document);
    if (map === undefined) return;
    const line = map.sourceOf(view.selection.active.line + 1);
    const own: vscode.Range[] = [];
    if (line > 0) {
        const ranges = map.rangesOf(line);
        for (let k = 0; k < ranges.length; k++) own.push(new vscode.Range(ranges[k].first - 1, 0, ranges[k].last - 1, 0));
    }
    view.setDecorations(lit!, own);
    const editors = vscode.window.visibleTextEditors;
    for (let i = 0; i < editors.length; i++) {
        const e = editors[i];
        if (e.document.uri.toString() !== view.document.uri.query) continue;
        if (line === 0 || line > e.document.lineCount) { e.setDecorations(lit!, []); continue; }
        const r = new vscode.Range(line - 1, 0, line - 1, 0);
        e.setDecorations(lit!, [r]);
        e.revealRange(r, vscode.TextEditorRevealType.InCenterIfOutsideViewport);
    }
}

function follow(editor: vscode.TextEditor | undefined): void {
    if (editor === undefined) return;
    if (isView(editor.document)) fromView(editor);
    else fromSource(editor);
}

// scheme: the scheme of a view; format: the marks its text carries (asmlines.ts)
export function registerAsmLink(scheme: string, format: AsmLineFormat): void {
    formats.set(scheme, format);
}

// scheme: the scheme of a view whose maker gives the source line of each of its lines (giveLineMap)
export function registerGivenLink(scheme: string): void {
    formats.set(scheme, 'given');
}

// The view `view` (its URI as text) now shows `text`; owners[i] is the source line of its line i + 1, 0 for none.
export function giveLineMap(view: string, text: string, owners: ArrayLike<number>): void {
    given.set(view, { text, map: buildGivenLineMap(owners) });
}

export function activateAsmLink(context: vscode.ExtensionContext): void {
    // the colour of the theme for a highlighted range of lines, the same one "go to symbol" uses
    lit = vscode.window.createTextEditorDecorationType({
        backgroundColor: new vscode.ThemeColor('editor.rangeHighlightBackground'),
        isWholeLine: true
    });
    context.subscriptions.push(lit,
        vscode.window.onDidChangeTextEditorSelection((e) => follow(e.textEditor)),
        // a view made again (typing, a save) gets the highlight of where the cursor is now
        vscode.workspace.onDidChangeTextDocument((e) => {
            if (isView(e.document)) follow(vscode.window.activeTextEditor);
        }),
        vscode.window.onDidChangeVisibleTextEditors(() => follow(vscode.window.activeTextEditor)),
        vscode.workspace.onDidCloseTextDocument((d) => { maps.delete(d.uri.toString()); given.delete(d.uri.toString()); }));
}
