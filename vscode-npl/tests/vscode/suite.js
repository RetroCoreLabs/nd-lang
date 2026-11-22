// suite.js - runs INSIDE the extension host of the VS Code that tests/vscode/run.js starts. Plain JavaScript, no test framework: every check
// prints PASS or FAIL, and run() fails when one failed.
'use strict';
const fs = require('fs');
const path = require('path');
const vscode = require('vscode');

let checks = 0;
let failed = 0;
function check(cond, text) {
    checks++;
    if (!cond) failed++;
    console.log((cond ? 'PASS ' : 'FAIL ') + text);
}
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// Waits until test() answers something true, up to ms; answers that value or undefined.
async function until(test, ms) {
    const end = Date.now() + ms;
    for (;;) {
        const v = await test();
        if (v) return v;
        if (Date.now() > end) return undefined;
        await sleep(100);
    }
}

function previewEditor() {
    return vscode.window.visibleTextEditors.find((e) => e.document.uri.scheme === 'npl-mac');
}

exports.run = async function run() {
    const dir = process.env.NPL_TEST_DIR;
    const file = path.join(dir, 'try.npl');
    fs.writeFileSync(file, 'SUBR S\nINTEGER V\nS: A:=V\nEXIT\nRBUS\n');

    // 1. the extension starts
    const ext = vscode.extensions.getExtension('retrocorelabs.nd-lang');
    check(ext !== undefined, 'the extension retrocorelabs.nd-lang is found in the editor');
    if (ext === undefined) throw new Error('extension not found');
    const doc = await vscode.workspace.openTextDocument(file);
    check(doc.languageId === 'npl', 'a .npl file has the language npl, is ' + doc.languageId);
    const source = await vscode.window.showTextDocument(doc, vscode.ViewColumn.One);
    try {
        await ext.activate();
    } catch (e) {
        check(false, 'the extension activates: ' + (e && e.message));
    }
    check(ext.isActive, 'the extension is active');
    const commands = await vscode.commands.getCommands(true);
    check(commands.includes('ndl.npl.showMac'), 'the command npl.showMac is registered');
    check(commands.includes('ndl.npl.compile') && commands.includes('ndl.npl.assemble') && commands.includes('ndl.npl.run'), 'compile, assemble and run are registered');

    // 2. the preview opens beside, with the MAC text
    await vscode.commands.executeCommand('ndl.npl.showMac');
    const preview = await until(() => previewEditor(), 8000);
    check(preview !== undefined, 'a preview tab opens');
    if (preview === undefined) throw new Error('no preview');
    check(preview.document.languageId === 'mac', 'the preview has the language mac, is ' + preview.document.languageId);
    check(preview.viewColumn !== source.viewColumn, 'the preview is in another editor group than the NPL file (' + preview.viewColumn + ' and ' + source.viewColumn + ')');
    check(preview.viewColumn > source.viewColumn, 'the preview is to the right of the NPL file');
    const want1 = 'V=*;0\n              S=*\nLDA           V\nEXIT\n)FILL\n)KILL V\n';
    const got1 = await until(() => (preview.document.getText() === want1 ? preview.document.getText() : undefined), 8000);
    check(got1 === want1, 'the preview holds the MAC text of the file: ' + JSON.stringify(preview.document.getText()));

    // 3. it follows what is typed, without saving
    await vscode.window.showTextDocument(doc, source.viewColumn);
    const edit1 = new vscode.WorkspaceEdit();
    edit1.replace(doc.uri, new vscode.Range(2, 3, 2, 7), 'A:=5');
    await vscode.workspace.applyEdit(edit1);
    check(doc.isDirty, 'the NPL file is changed and not saved');
    const got2 = await until(() => (preview.document.getText().includes('SAA           5') ? preview.document.getText() : undefined), 5000);
    check(got2 !== undefined && !got2.includes('LDA           V'), 'the preview follows the edit (LDA V became SAA 5): ' + JSON.stringify(preview.document.getText()));
    const got2again = fs.readFileSync(file, 'utf8');
    check(got2again.includes('A:=V'), 'the file on disk is not changed by the test (still A:=V)');

    // 4. an error shows as % lines on top
    const edit2 = new vscode.WorkspaceEdit();
    edit2.insert(doc.uri, new vscode.Position(3, 0), 'A:=\n');
    await vscode.workspace.applyEdit(edit2);
    const got3 = await until(() => (preview.document.getText().startsWith('% ') ? preview.document.getText() : undefined), 5000);
    check(got3 !== undefined && /NPL009/.test(got3), 'a program with an error gets its messages as % lines on top: ' + JSON.stringify(preview.document.getText().slice(0, 160)));

    // 5. and back
    const edit3 = new vscode.WorkspaceEdit();
    edit3.delete(doc.uri, new vscode.Range(3, 0, 4, 0));
    await vscode.workspace.applyEdit(edit3);
    const got4 = await until(() => (!preview.document.getText().startsWith('% ') ? preview.document.getText() : undefined), 5000);
    check(got4 !== undefined, 'the messages go away when the error is removed');

    // 6. the setting npl.preview.position = left
    await vscode.workspace.getConfiguration('npl').update('preview.position', 'left', vscode.ConfigurationTarget.Global);
    await vscode.commands.executeCommand('workbench.action.closeAllEditors');
    const doc2 = await vscode.workspace.openTextDocument(file);
    const src2 = await vscode.window.showTextDocument(doc2, vscode.ViewColumn.One);
    await vscode.commands.executeCommand('ndl.npl.showMac');
    const prev2 = await until(() => previewEditor(), 8000);
    check(prev2 !== undefined, 'with position left a preview tab opens');
    if (prev2 !== undefined) {
        const srcNow = vscode.window.visibleTextEditors.find((e) => e.document.uri.toString() === doc2.uri.toString());
        check(srcNow !== undefined && prev2.viewColumn < srcNow.viewColumn, 'with position left the preview is to the LEFT of the NPL file (' + prev2.viewColumn + ' and ' + (srcNow && srcNow.viewColumn) + ')');
        const copies = vscode.window.tabGroups.all.reduce((n, g) => n + g.tabs.filter((t) => t.input && t.input.uri && t.input.uri.toString() === doc2.uri.toString()).length, 0);
        check(copies === 1, 'the NPL file is open once, not twice (' + copies + ')');
    }
    void src2;

    // 7. the live address listing
    await vscode.commands.executeCommand('workbench.action.closeAllEditors');
    await vscode.workspace.getConfiguration('npl').update('preview.position', 'right', vscode.ConfigurationTarget.Global);
    const doc3 = await vscode.workspace.openTextDocument(file);
    await vscode.window.showTextDocument(doc3, vscode.ViewColumn.One);
    check(commands.includes('ndl.npl.showListing'), 'the command npl.showListing is registered');
    await vscode.commands.executeCommand('ndl.npl.showListing');
    const lst = await until(() => vscode.window.visibleTextEditors.find((e) => e.document.uri.scheme === 'npl-lst'), 8000);
    check(lst !== undefined, 'a listing tab opens');
    if (lst !== undefined) {
        check(lst.document.languageId === 'maclist', 'the listing has the language maclist (colouring), is ' + lst.document.languageId);
        const rows = await until(() => (/000001\s+044377\s+LDA\s+V/.test(lst.document.getText()) ? lst.document.getText() : undefined), 8000);
        check(rows !== undefined, 'the listing has address, octal word and statement of LDA V: ' + JSON.stringify(lst.document.getText().slice(0, 400)));
        const edit4 = new vscode.WorkspaceEdit();
        edit4.replace(doc3.uri, new vscode.Range(2, 3, 2, 7), 'A:=5');
        await vscode.workspace.applyEdit(edit4);
        const after = await until(() => (/170405/.test(lst.document.getText()) ? lst.document.getText() : undefined), 6000);
        check(after !== undefined, 'the listing follows the edit (SAA 5 is 170405)');
    }

    // 8. both previews open at once, several edits in a row
    await vscode.window.showTextDocument(doc3, vscode.ViewColumn.One);
    await vscode.commands.executeCommand('ndl.npl.showMac');
    const docOf = (scheme) => vscode.workspace.textDocuments.find((d) => d.uri.scheme === scheme);
    await until(() => (docOf('npl-mac') && docOf('npl-lst') ? true : undefined), 8000);
    check(docOf('npl-mac') !== undefined && docOf('npl-lst') !== undefined, 'the MAC tab and the listing tab are open together');
    const lst2 = { document: docOf('npl-lst') };
    const mac2 = { document: docOf('npl-mac') };
    for (const v of ['7', '12', '33']) {
        await vscode.window.showTextDocument(doc3, vscode.ViewColumn.One);
        const e = new vscode.WorkspaceEdit();
        const line = doc3.lineAt(2).text;
        e.replace(doc3.uri, new vscode.Range(2, 0, 2, line.length), 'S: A:=' + v);
        await vscode.workspace.applyEdit(e);
        const okMac = mac2 && await until(() => (mac2.document.getText().includes('SAA           ' + v) ? true : undefined), 6000);
        const okLst = lst2 && await until(() => (lst2.document.getText().replace(/ +/g, ' ').includes('SAA ' + v) ? true : undefined), 6000);
        check(okMac === true && okLst === true, 'with both open, A:=' + v + ' reaches the MAC tab (' + okMac + ') and the listing (' + okLst + ')');
    }

    // 9. key by key, the way a person types, with both tabs open
    {
        const ed = await vscode.window.showTextDocument(doc3, vscode.ViewColumn.One);
        ed.selection = new vscode.Selection(3, 0, 3, 0);
        for (const ch of 'A:=777\n'.split('')) {
            await vscode.commands.executeCommand('type', { text: ch });
            await sleep(120);
        }
        const typed = doc3.getText();
        const okL = await until(() => (docOf('npl-lst').getText().replace(/ +/g, ' ').includes('LDA (777') ? true : undefined), 8000);
        const okM = await until(() => (docOf('npl-mac').getText().includes('LDA          (777') ? true : undefined), 8000);
        check(typed.includes('A:=777') && okL === true && okM === true, 'typed key by key: MAC tab ' + okM + ', listing ' + okL + ': ' + JSON.stringify(docOf('npl-lst').getText().slice(0, 300)));
    }

    // 10. a preview tab that VS Code restored from the last session: opened by its address, never by the command
    {
        await vscode.commands.executeCommand('workbench.action.closeAllEditors');
        await sleep(300);
        const src = await vscode.workspace.openTextDocument(file);
        await vscode.window.showTextDocument(src, vscode.ViewColumn.One);
        const addr = vscode.Uri.from({ scheme: 'npl-lst', path: '/try.lst', query: src.uri.toString() });
        const restored = await vscode.workspace.openTextDocument(addr);
        await vscode.window.showTextDocument(restored, { viewColumn: vscode.ViewColumn.Two, preview: false });
        const e = new vscode.WorkspaceEdit();
        e.insert(src.uri, new vscode.Position(3, 0), 'A:=5\n');
        await vscode.workspace.applyEdit(e);
        const ok = await until(() => (restored.getText().replace(/ +/g, ' ').includes('SAA 5') ? true : undefined), 8000);
        check(ok === true, 'a restored listing tab (opened by its address, not by the command) follows the text: ' + JSON.stringify(restored.getText().slice(0, 200)));
    }

    // 11. the longer example with strings: text gets the ascii column, instructions do not
    {
        await vscode.commands.executeCommand('workbench.action.closeAllEditors');
        const sample = await vscode.workspace.openTextDocument(path.join(ext.extensionPath, 'examples', 'strings.npl'));
        await vscode.window.showTextDocument(sample, vscode.ViewColumn.One);
        await vscode.commands.executeCommand('ndl.npl.showListing');
        const view = await until(() => vscode.window.visibleTextEditors.find((e) => e.document.uri.scheme === 'npl-lst'), 8000);
        const text = view && await until(() => (view.document.getText().includes('|HELLO, ND-10|') ? view.document.getText() : undefined), 8000);
        check(text !== undefined, 'the example with strings: the text has an ascii column');
        if (text !== undefined) {
            const rows = text.split('\n');
            const code = rows.filter((r) => /\s(LDA|SAA|STA|JMP|EXIT)\s/.test(r) && r.includes('|'));
            check(code.length === 0, 'instruction rows have no ascii column (' + code.length + ' rows have one)');
            check(/^\s*strings\.mac:\d+\s+000014\s+.*\bGREET\s+=\*/.test(rows.find((r) => /GREET\s+=\*/.test(r)) || ''), 'a symbol stands in the label column: GREET at 000014');
        }
    }

    // 12. hover text: NPL source, the MAC text tab, the listing tab and PLANC
    {
        const hoverText = async (uri, line, character) => {
            const hovers = await vscode.commands.executeCommand('vscode.executeHoverProvider', uri, new vscode.Position(line, character));
            return (hovers || []).map((h) => h.contents.map((c) => (typeof c === 'string' ? c : c.value)).join('\n')).join('\n');
        };
        await vscode.commands.executeCommand('workbench.action.closeAllEditors');
        const nplFile = path.join(dir, 'hover.npl');
        fs.writeFileSync(nplFile, 'SUBR S\nINTEGER V\nS: A:=V\nEXIT\nRBUS\n');
        const nplDoc = await vscode.workspace.openTextDocument(nplFile);
        await vscode.window.showTextDocument(nplDoc, vscode.ViewColumn.One);
        await vscode.commands.executeCommand('ndl.npl.showListing');
        await vscode.commands.executeCommand('ndl.npl.showMac');
        await until(() => (vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-lst' && d.getText().includes('LDA')) ? true : undefined), 8000);
        await until(() => (vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-mac' && d.getText().includes(')FILL')) ? true : undefined), 8000);

        const t1 = await until(async () => { const t = await hoverText(nplDoc.uri, 1, 3); return /INTEGER/.test(t) ? t : undefined; }, 8000);
        check(t1 !== undefined, 'hover on INTEGER in NPL source gives text: ' + JSON.stringify((t1 || '').slice(0, 120)));
        // the MAC text of hover.npl, the one waited for above: other MAC text tabs of earlier steps can still be open
        const macDoc = vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-mac' && d.getText().includes(')FILL'));
        const fillLine = macDoc.getText().split('\n').findIndex((l) => l.startsWith(')FILL'));
        const t2 = await hoverText(macDoc.uri, fillLine, 2);
        check(/FILL/.test(t2) && t2.length > 100, 'hover on )FILL in the MAC text tab gives the command text: ' + JSON.stringify(t2.slice(0, 120)));
        const lstDoc = vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-lst' && d.getText().includes(')KILL'));
        const lines = lstDoc.getText().split('\n');
        const killLine = lines.findIndex((l) => l.includes(')KILL'));
        const t3 = await hoverText(lstDoc.uri, killLine, lines[killLine].indexOf(')KILL') + 2);
        check(/KILL/.test(t3) && t3.length > 100, 'hover on )KILL in the listing gives the command text: ' + JSON.stringify(t3.slice(0, 120)));
        const ldaLine = lines.findIndex((l) => /\sLDA\s/.test(l));
        const t4 = await hoverText(lstDoc.uri, ldaLine, lines[ldaLine].indexOf('LDA') + 1);
        check(/LDA/.test(t4) && /Load/.test(t4), 'hover on LDA in the listing says what LDA does: ' + JSON.stringify(t4.slice(0, 120)));
        const t5 = await hoverText(lstDoc.uri, 0, 3);
        check(/source/.test(t5), 'hover on a column name in the listing explains the column');

        const plancFile = path.join(dir, 'hover.plnc');
        fs.writeFileSync(plancFile, 'MODULE m\nROUTINE r\nENDROUTINE\nENDMODULE\n');
        const plancDoc = await vscode.workspace.openTextDocument(plancFile);
        check(plancDoc.languageId === 'planc', 'a .plnc file has the language planc, is ' + plancDoc.languageId);
        const t6 = await until(async () => { const t = await hoverText(plancDoc.uri, 1, 3); return /ROUTINE/.test(t) ? t : undefined; }, 8000);
        check(t6 !== undefined, 'hover on ROUTINE in PLANC source gives text: ' + JSON.stringify((t6 || '').slice(0, 120)));
    }

    // 13. quick fix: E:=2213 is an unknown name; the light bulb offers to declare it, and after the fix the error is gone
    {
        await vscode.commands.executeCommand('workbench.action.closeAllEditors');
        const fixFile = path.join(dir, 'fix.npl');
        fs.writeFileSync(fixFile, 'SUBR S\nS: E:=2213\nEXIT\nRBUS\n');
        const fdoc = await vscode.workspace.openTextDocument(fixFile);
        await vscode.window.showTextDocument(fdoc, vscode.ViewColumn.One);
        const diag = await until(() => {
            const all = vscode.languages.getDiagnostics(fdoc.uri);
            return all.length > 0 ? all : undefined;
        }, 15000);
        check(diag !== undefined && diag.some((d) => String(d.code && d.code.value !== undefined ? d.code.value : d.code) === 'NPL002'), 'the error for E is in the Problems list (code NPL002): ' + JSON.stringify((diag || []).map((d) => d.message.slice(0, 50))));
        const d0 = diag && diag[0];
        const actions = d0 ? await vscode.commands.executeCommand('vscode.executeCodeActionProvider', fdoc.uri, d0.range, 'quickfix') : [];
        const declare = (actions || []).find((a) => /Declare 'E' as INTEGER/.test(a.title));
        check(declare !== undefined, 'the light bulb offers: ' + JSON.stringify((actions || []).map((a) => a.title)));
        if (declare !== undefined) {
            await vscode.workspace.applyEdit(declare.edit);
            check(fdoc.getText() === 'SUBR S\nINTEGER E\nS: E:=2213\nEXIT\nRBUS\n', 'the fix puts INTEGER E under the SUBR line: ' + JSON.stringify(fdoc.getText()));
            const gone = await until(() => (vscode.languages.getDiagnostics(fdoc.uri).length === 0 ? true : undefined), 15000);
            check(gone === true, 'after the fix the error is gone from the Problems list');
        }
    }

    // 14. a number of more than 16 bits: a warning (not an error) in the Problems list, on the number, and the MAC text is that of the real compiler
    {
        await vscode.commands.executeCommand('workbench.action.closeAllEditors');
        const wideFile = path.join(dir, 'wide.npl');
        fs.writeFileSync(wideFile, 'SUBR S\nS: A:=123442342323442\nEXIT\nRBUS\n');
        const wdoc = await vscode.workspace.openTextDocument(wideFile);
        await vscode.window.showTextDocument(wdoc, vscode.ViewColumn.One);
        const wd = await until(() => {
            const all = vscode.languages.getDiagnostics(wdoc.uri);
            return all.length > 0 ? all : undefined;
        }, 15000);
        const w0 = wd && wd[0];
        const wcode = w0 ? String(w0.code && w0.code.value !== undefined ? w0.code.value : w0.code) : '';
        check(wd !== undefined && wd.length === 1 && wcode === 'NPL026', 'the wide number gives one problem, code NPL026: ' + JSON.stringify((wd || []).map((d) => d.code && d.code.value !== undefined ? d.code.value : d.code)));
        check(w0 !== undefined && w0.severity === vscode.DiagnosticSeverity.Warning, 'it is a warning, not an error (severity ' + (w0 && w0.severity) + ')');
        check(w0 !== undefined && wdoc.getText(w0.range).startsWith('123442342323442'), 'the warning is on the number: ' + JSON.stringify(w0 && wdoc.getText(w0.range)));
        await vscode.commands.executeCommand('ndl.npl.showMac');
        const wmac = await until(() => {
            const d = vscode.workspace.textDocuments.find((x) => x.uri.scheme === 'npl-mac' && /LDA\s+\(123442/.test(x.getText()));
            return d ? d.getText() : undefined;
        }, 15000);
        const macTabs = vscode.workspace.textDocuments.filter((x) => x.uri.scheme === 'npl-mac').map((x) => x.getText().slice(0, 150));
        check(wmac !== undefined && !/NPL026|warning/i.test(wmac), 'the MAC text keeps the low 16 bits (LDA (123442) and has no warning text; tabs: ' + JSON.stringify(macTabs) + ')');
    }

    // 15. the highlight between a PLANC file and its ND-100, ND-500 and C views (asmlink.ts), both ways. The lit lines are
    // read back with the command ndl.litLines; what they must be comes from buildAsmLineMap on the text the view shows.
    // planc is the one of the extension (bin/<platform>-<arch>) or the one on the PATH.
    {
        await vscode.commands.executeCommand('workbench.action.closeAllEditors');
        const { buildAsmLineMap } = require(path.join(ext.extensionPath, 'out', 'asmlines.js'));
        const t0201 = await vscode.workspace.openTextDocument(path.join(ext.extensionPath, '..', 'tests', 'tutorial', 'ch02', 'T0201.PLNC'));
        const src = await vscode.window.showTextDocument(t0201, vscode.ViewColumn.One);
        await vscode.commands.executeCommand('ndl.planc.show100');
        await vscode.commands.executeCommand('ndl.planc.show500');
        await vscode.commands.executeCommand('ndl.planc.showC');
        // the commands open each view beside the source, in the same group; put them side by side, as the owner had them
        const kinds = ['planc-nd100', 'planc-nd500', 'planc-c'];
        for (let i = 0; i < kinds.length; i++) {
            const d = vscode.workspace.textDocuments.find((x) => x.uri.scheme === kinds[i]);
            if (d !== undefined) await vscode.window.showTextDocument(d, { viewColumn: i + 2, preserveFocus: true, preview: false });
        }
        const viewOf = (scheme) => vscode.window.visibleTextEditors.find((e) => e.document.uri.scheme === scheme);
        const ready = await until(() => (['planc-nd100', 'planc-nd500', 'planc-c'].every((s) => viewOf(s) && /\.stab|#line/.test(viewOf(s).document.getText())) ? true : undefined), 15000);
        check(ready === true, 'the ND-100, ND-500 and C views of T0201 open with their line marks: ' + JSON.stringify(['planc-nd100', 'planc-nd500', 'planc-c'].map((s) => (viewOf(s) ? viewOf(s).document.getText().slice(0, 200) : 'no view'))));
        const lit = async () => (await vscode.commands.executeCommand('ndl.litLines')) || [];
        const litOf = (all, uri) => all.find((x) => x.uri === uri.toString());
        const want = (scheme, line) => {
            const v = viewOf(scheme);
            return buildAsmLineMap(scheme, v.document.getText()).rangesOf(line).map((r) => [r.first, r.last]);
        };
        // moves the cursor in the source to `line` and checks every view
        const inSource = async (line, what) => {
            const ed = await vscode.window.showTextDocument(t0201, src.viewColumn);
            ed.selection = new vscode.Selection(line - 1, 2, line - 1, 2);
            return checkViews(line, what);
        };
        // checks that every view lights the code of source line `line`, set on the text it shows now
        const checkViews = async (line, what) => {
            await sleep(700);
            const all = await lit();
            console.log('lit, cursor on source line ' + line + ' (' + what + '): ' + JSON.stringify(all));
            const schemes = ['planc-nd100', 'planc-nd500', 'planc-c'];
            for (let i = 0; i < schemes.length; i++) {
                const v = viewOf(schemes[i]);
                const got = v && litOf(all, v.document.uri);
                const w = JSON.stringify(want(schemes[i], line));
                check(got !== undefined && JSON.stringify(got.lines) === w && got.setAtVersion === got.version,
                    schemes[i] + ' ' + what + ': lit ' + JSON.stringify(got && got.lines) + ' (set at version ' + (got && got.setAtVersion) + ', shown ' + (got && got.version) + '), wants ' + w);
            }
            const s = litOf(all, t0201.uri);
            check(s === undefined || s.lines.length === 0, 'the source has no highlight of its own while the cursor is in it: ' + JSON.stringify(s && s.lines));
            return all;
        };
        if (ready === true) {
            const first = await inSource(7, 'line 7, 30 =: pears');
            check(JSON.stringify(litOf(first, viewOf('planc-nd100').document.uri).lines) === '[[38,41]]', 'ND-100: line 7 is lines 38-41 (.stabn 68,0,7 .. sta i Lp2)');
            check(JSON.stringify(litOf(first, viewOf('planc-nd500').document.uri).lines) === '[[26,27]]', 'ND-500: line 7 is lines 26-27 (.stabd 0104,0,07, w move $30,d_PEARS)');
            await inSource(8, 'line 8');
            // the cursor in the ND-100 view on saa 30 (line 40; the .globl list of the names and the .stabs lines of the three data-elements stand above it): the source lights line 7, the view its whole code
            const v100 = viewOf('planc-nd100');
            const ved = await vscode.window.showTextDocument(v100.document, v100.viewColumn);
            ved.selection = new vscode.Selection(39, 1, 39, 1);
            await sleep(700);
            const fromView = await lit();
            console.log('lit, cursor on ND-100 view line 40: ' + JSON.stringify(fromView));
            const s = litOf(fromView, t0201.uri);
            check(s !== undefined && JSON.stringify(s.lines) === '[[7,7]]', 'cursor in the ND-100 view on saa 30: the source lights line 7: ' + JSON.stringify(s && s.lines));
            const own = litOf(fromView, v100.document.uri);
            check(own !== undefined && JSON.stringify(own.lines) === '[[38,41]]', 'and the view lights the whole code of line 7: ' + JSON.stringify(own && own.lines));
            await inSource(11, 'back in the source, line 11');
            await inSource(7, 'line 7 again');
            // a change of the source makes the views again (planc.ts); the highlight must follow the new text
            const versions = () => ['planc-nd100', 'planc-nd500', 'planc-c'].map((k) => viewOf(k).document.version).join(',');
            const before = versions();
            const e1 = new vscode.WorkspaceEdit();
            e1.insert(t0201.uri, new vscode.Position(0, 0), '\n');
            await vscode.workspace.applyEdit(e1);
            await until(() => (versions() !== before ? true : undefined), 8000);
            await sleep(500); // the three views are made one after the other
            console.log('view versions before ' + before + ', after ' + versions());
            await checkViews(8, 'after a blank line on top, the cursor line is 8');
            const e2 = new vscode.WorkspaceEdit();
            e2.delete(t0201.uri, new vscode.Range(0, 0, 1, 0));
            await vscode.workspace.applyEdit(e2);
            const mid = versions();
            await until(() => (versions() !== mid ? true : undefined), 8000);
            console.log('view versions after the blank line went ' + versions());
            await checkViews(7, 'after the blank line went, line 7');
            // the views are made again while another editor has the focus (here a new empty file): the highlight VS Code
            // moved along with the new text must be set again from the cursor in the source, which is still visible
            const other = await vscode.workspace.openTextDocument({ content: 'another file\n' });
            await vscode.window.showTextDocument(other, { viewColumn: 5, preview: false });
            const e3 = new vscode.WorkspaceEdit();
            e3.insert(t0201.uri, new vscode.Position(5, 0), '  1 =: pears\n'); // a new line 6: the cursor line 7 becomes 8
            await vscode.workspace.applyEdit(e3);
            const mid2 = versions();
            await until(() => (versions() !== mid2 ? true : undefined), 8000);
            await sleep(500);
            check(vscode.window.activeTextEditor && vscode.window.activeTextEditor.document === other, 'the other file has the focus');
            await checkViews(8, 'made again while another file has the focus, the cursor line is 8');
            const e4 = new vscode.WorkspaceEdit();
            e4.delete(t0201.uri, new vscode.Range(5, 0, 6, 0));
            await vscode.workspace.applyEdit(e4);
            const mid3 = versions();
            await until(() => (versions() !== mid3 ? true : undefined), 8000);
            await sleep(500);
            await checkViews(7, 'and back, the cursor line is 7 again');
            // the cursor in the ND-100 view, then the source changes below that line: VS Code reports a selection change of
            // the source with the edit (measured here: its cursor stays on line 7), so the source drives the highlight again,
            // and every view must be lit on its new text
            const v1 = viewOf('planc-nd100');
            const ved1 = await vscode.window.showTextDocument(v1.document, v1.viewColumn);
            ved1.selection = new vscode.Selection(39, 1, 39, 1);
            await sleep(500);
            const e5 = new vscode.WorkspaceEdit();
            e5.insert(t0201.uri, new vscode.Position(9, 0), '  1 =: pears\n'); // below the source cursor (line 7)
            await vscode.workspace.applyEdit(e5);
            const mid4 = versions();
            await until(() => (versions() !== mid4 ? true : undefined), 8000);
            await sleep(500);
            await checkViews(7, 'cursor last in the ND-100 view, then the source changed below line 7');
            const e6 = new vscode.WorkspaceEdit();
            e6.delete(t0201.uri, new vscode.Range(9, 0, 10, 0));
            await vscode.workspace.applyEdit(e6);
            await sleep(1500);
            await vscode.window.showTextDocument(t0201, src.viewColumn);
            check(t0201.getText() === fs.readFileSync(t0201.uri.fsPath, 'latin1'), 'T0201 is back as on disk');
            await vscode.commands.executeCommand('workbench.action.files.revert');
        }
    }

    console.log(checks + ' checks, ' + failed + ' failed');
    if (failed > 0) throw new Error(failed + ' checks failed');
};
