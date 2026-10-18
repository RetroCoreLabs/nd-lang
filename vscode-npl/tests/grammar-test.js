// grammar-test.js - colours every probe of tests/npl/probes with the TextMate grammar of the extension (the tokenizer VS Code
// uses, vscode-textmate) and compares with the classes the compiler's own lexer gives the same text (npl --tokens). A word the
// compiler reads as a reserved word, a register or a number must carry the scope of its class, and a name must carry none of them.
//
//   node tests/grammar-test.js [--npl PATH] [--list]      --list prints every difference, not only the count
'use strict';
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');

const root = path.join(__dirname, '..', '..');
const probes = path.join(root, 'tests', 'npl', 'probes');

function findNpl() {
    const i = process.argv.indexOf('--npl');
    if (i >= 0) return process.argv[i + 1];
    if (process.env.NPL) return process.env.NPL;
    const exe = process.platform === 'win32' ? 'npl.exe' : 'npl';
    for (const c of [path.join(root, 'build', 'win', exe), path.join(root, 'build', exe), path.join(root, 'build', 'npl-release', exe)]) {
        if (fs.existsSync(c)) return c;
    }
    return 'npl';
}

// the scope each class of the compiler must have (a prefix match on the scope names of the grammar)
const WANT = {
    'word:type': 'storage.type.npl',
    'word:declaration': 'storage.type.declaration.npl',
    'word:control': 'keyword.control.npl',
    'word:operator': 'keyword.operator.word.npl',
    'register': 'variable.language.register.npl',
    'number': 'constant.numeric',
    'quote': 'string.quoted.double',
    'string': 'string.quoted.single',
    'command': 'meta.preprocessor',
};
// Differences that are known and kept (file:line:column of the token). The grammar sees one line at a time and has no @DEC, so:
//  GL17 - INTEGER POINTER P: the compiler reads the name P as the register P, the grammar colours P: as a label
//  Y702 - the made-up form #AB# (no real source uses it, probe in OPEN): the compiler takes more of the text than the grammar does
//  Y705 - ##AB: the second letter is the register B for the compiler, a name for the grammar
//  Y719 - A:=# at the end of a line: the # takes the line end as its character, so the compiler goes on with the next line
const KNOWN = new Set(['GL17.npl:3:1', 'Y702-HS-AB-HASH.npl:3:1', 'Y705-HS-2H-AB.npl:2:7', 'Y719-HS-1-EOL.npl:3:3']);
const WORD_SCOPES = ['storage.type', 'keyword.control', 'keyword.operator.word', 'variable.language.register'];

async function main() {
    const vsctm = require('vscode-textmate');
    const oniguruma = require('vscode-oniguruma');
    const wasm = fs.readFileSync(path.join(__dirname, '..', 'node_modules', 'vscode-oniguruma', 'release', 'onig.wasm')).buffer;
    await oniguruma.loadWASM(wasm);
    const registry = new vsctm.Registry({
        onigLib: Promise.resolve({
            createOnigScanner: (patterns) => new oniguruma.OnigScanner(patterns),
            createOnigString: (s) => new oniguruma.OnigString(s),
        }),
        loadGrammar: async (scope) => {
            const file = scope === 'source.npl' ? 'npl.tmLanguage.json' : scope === 'source.mac' ? 'mac.tmLanguage.json' : null;
            if (file === null) return null;
            return vsctm.parseRawGrammar(fs.readFileSync(path.join(__dirname, '..', 'syntaxes', file), 'utf8'), file);
        },
    });
    const grammar = await registry.loadGrammar('source.npl');
    const macProblems = await macGrammar(registry, vsctm);
    const npl = findNpl();
    const list = process.argv.includes('--list');
    const names = fs.readdirSync(probes).filter((n) => n.endsWith('.npl')).sort();
    let tokensChecked = 0;
    let known = 0;
    let files = 0;
    const bad = new Map();     // class -> count
    const shown = [];
    for (const name of names) {
        const text = fs.readFileSync(path.join(probes, name), 'latin1');
        const lines = text.split('\n').map((l) => l.replace(/\r$/, ''));
        if (lines.some((l) => l.length >= 128)) continue;       // the compiler counts the rest of such a line as a line of its own
        const r = spawnSync(npl, ['--tokens', path.join(probes, name)], { encoding: 'utf8', maxBuffer: 1 << 26 });
        if (r.status !== 0) throw new Error(name + ': npl --tokens failed');
        const toks = JSON.parse(r.stdout);
        // the scopes of every character of every line
        let state = vsctm.INITIAL;
        const scopes = lines.map((line) => {
            const res = grammar.tokenizeLine(line, state);
            state = res.ruleStack;
            const at = new Array(line.length).fill(null);
            for (const t of res.tokens) for (let c = t.startIndex; c < t.endIndex && c < line.length; c++) at[c] = t.scopes;
            return at;
        });
        files++;
        for (const t of toks) {
            const lineScopes = scopes[t.line - 1];
            if (!lineScopes || t.col < 0 || t.col >= lineScopes.length) continue;
            const s = lineScopes[t.col] || [];
            tokensChecked++;
            // a name after SUBR is coloured as the name of the SUBR, whatever the compiler thinks of it (SUBR T is an error there)
            if (/^\s*SUBR\b/i.test(lines[t.line - 1]) && s.some((x) => x.startsWith('entity.name.function'))) continue;
            let wrong = false;
            if (t.class === 'name') {
                wrong = s.some((x) => WORD_SCOPES.some((w) => x.startsWith(w)));
            } else if (WANT[t.class]) {
                wrong = !s.some((x) => x.startsWith(WANT[t.class]));
            }
            if (wrong && KNOWN.has(name + ':' + t.line + ':' + (t.col + 1))) { known++; wrong = false; }
            if (wrong) {
                bad.set(t.class, (bad.get(t.class) || 0) + 1);
                if (shown.length < 40) shown.push(name + ':' + t.line + ':' + (t.col + 1) + ' ' + t.class + ' coloured ' + s.slice(1).join(' '));
            }
        }
    }
    console.log(files + ' probes, ' + tokensChecked + ' tokens compared with the compiler (' + known + ' known differences kept)');
    for (const [k, v] of bad) console.log('  ' + k + ': ' + v + ' coloured differently from the compiler');
    if (list) for (const s of shown) console.log('  ' + s);
    return [...bad.values()].reduce((a, b) => a + b, 0) + macProblems;
}

// The MAC grammar (syntaxes/mac.tmLanguage.json, words from mac --grammar): a few lines and the scope each part must have.
async function macGrammar(registry, vsctm) {
    const g = await registry.loadGrammar('source.mac');
    const cases = [
        ['LDA I (V   % a comment', [['LDA', 'keyword.other.mnemonic.memory-reference.mac'], ['% a comment', 'comment.line.percentage.mac']]],
        ['JAF ,0001', [['JAF', 'keyword.other.mnemonic.jump.mac']]],
        ['SAA 12', [['SAA', 'keyword.other.mnemonic.argument.mac'], ['12', 'constant.numeric.mac']]],
        ['COPY SA DA AD1', [['COPY', 'support.constant.permanent-symbol.mac'], ['AD1', 'support.constant.permanent-symbol.mac']]],
        [')FILL', [[')FILL', 'meta.preprocessor.mac']]],
        [')NOSUCH', [[')NOSUCH', 'invalid.illegal.command.mac']]],
        ['L1=*', [['L1', 'entity.name.function.label.mac']]],
        ['RBLOAD', [['RBLOAD', 'variable.other.mac']]],
    ];
    let bad = 0;
    for (const [line, wants] of cases) {
        const r = g.tokenizeLine(line, vsctm.INITIAL);
        for (const [text, scope] of wants) {
            const at = line.indexOf(text);
            const tok = r.tokens.find((t) => t.startIndex <= at && at < t.endIndex);
            if (!tok || !tok.scopes.some((x) => x === scope)) {
                bad++;
                console.log('  MAC grammar: ' + text + ' in "' + line + '" should be ' + scope + ', is ' + (tok ? tok.scopes.slice(1).join(' ') : 'nothing'));
            }
        }
    }
    console.log('MAC grammar: ' + cases.length + ' lines coloured, ' + bad + ' wrong');
    return bad;
}

main().then((n) => process.exit(n ? 1 : 0), (e) => { console.log('FAIL ' + e.message); process.exit(1); });
