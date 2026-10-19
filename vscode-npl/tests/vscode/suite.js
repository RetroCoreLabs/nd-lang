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
    check(commands.includes('npl.showMac'), 'the command npl.showMac is registered');
    check(commands.includes('npl.compile') && commands.includes('npl.assemble') && commands.includes('npl.run'), 'compile, assemble and run are registered');

    // 2. the preview opens beside, with the MAC text
    await vscode.commands.executeCommand('npl.showMac');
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
    await vscode.commands.executeCommand('npl.showMac');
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
    check(commands.includes('npl.showListing'), 'the command npl.showListing is registered');
    await vscode.commands.executeCommand('npl.showListing');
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
    await vscode.commands.executeCommand('npl.showMac');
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
        await vscode.commands.executeCommand('npl.showListing');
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
        await vscode.commands.executeCommand('npl.showListing');
        await vscode.commands.executeCommand('npl.showMac');
        await until(() => (vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-lst' && d.getText().includes('LDA')) ? true : undefined), 8000);
        await until(() => (vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-mac' && d.getText().includes(')FILL')) ? true : undefined), 8000);

        const t1 = await until(async () => { const t = await hoverText(nplDoc.uri, 1, 3); return /INTEGER/.test(t) ? t : undefined; }, 8000);
        check(t1 !== undefined, 'hover on INTEGER in NPL source gives text: ' + JSON.stringify((t1 || '').slice(0, 120)));
        const macDoc = vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-mac');
        const fillLine = macDoc.getText().split('\n').findIndex((l) => l.startsWith(')FILL'));
        const t2 = await hoverText(macDoc.uri, fillLine, 2);
        check(/FILL/.test(t2) && t2.length > 100, 'hover on )FILL in the MAC text tab gives the command text: ' + JSON.stringify(t2.slice(0, 120)));
        const lstDoc = vscode.workspace.textDocuments.find((d) => d.uri.scheme === 'npl-lst');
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
        await vscode.commands.executeCommand('npl.showMac');
        const wmac = await until(() => {
            const d = vscode.workspace.textDocuments.find((x) => x.uri.scheme === 'npl-mac' && /LDA\s+\(123442/.test(x.getText()));
            return d ? d.getText() : undefined;
        }, 15000);
        const macTabs = vscode.workspace.textDocuments.filter((x) => x.uri.scheme === 'npl-mac').map((x) => x.getText().slice(0, 150));
        check(wmac !== undefined && !/NPL026|warning/i.test(wmac), 'the MAC text keeps the low 16 bits (LDA (123442) and has no warning text; tabs: ' + JSON.stringify(macTabs) + ')');
    }

    console.log(checks + ' checks, ' + failed + ' failed');
    if (failed > 0) throw new Error(failed + ' checks failed');
};
