// gen-planc-grammar.js - writes the colouring grammar of PLANC (syntaxes/planc.tmLanguage.json) from the table of keywords of the compiler
// (src/planc/fe/lexer.c: kw_names and op_names), so the words in the editor are the words the compiler knows.
//
// Use:   node scripts/gen-planc-grammar.js [--check]     --check exits 1 if the file differs
//
// Only what is certain is coloured: the keywords and word operators of the table, numbers, and the % comment (a line comment in the
// sources under tests/corpus/ndinsight). Strings are not coloured: how the compiler reads them is not written down here.
'use strict';
const fs = require('fs');
const path = require('path');

const lexer = fs.readFileSync(path.join(__dirname, '..', '..', 'src', 'planc', 'fe', 'lexer.c'), 'utf8');

function table(name) {
    const start = lexer.indexOf(name);
    if (start < 0) throw new Error('gen-planc-grammar: ' + name + ' not found in lexer.c');
    const open = lexer.indexOf('{', start);
    const close = lexer.indexOf('};', open);
    return [...lexer.slice(open, close).matchAll(/"([^"]*)"/g)].map((m) => m[1]).filter((w) => w !== '');
}

const keywords = table('kw_names[PLANC_KW_COUNT]');
const operators = table('op_names[PLANC_OP_COUNT]').filter((w) => /^[A-Z]+$/.test(w));
const words = [...new Set(keywords.concat(operators))].sort((a, b) => b.length - a.length || a.localeCompare(b));

const grammar = {
    $schema: 'https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json',
    name: 'PLANC',
    scopeName: 'source.planc',
    comment: 'Written by scripts/gen-planc-grammar.js from the keyword table of src/planc/fe/lexer.c; do not edit the word list by hand.',
    patterns: [{ include: '#comment' }, { include: '#words' }, { include: '#number' }],
    repository: {
        comment: { name: 'comment.line.percentage.planc', match: '%.*$' },
        words: { name: 'keyword.control.planc', match: '(?i)(?<![A-Za-z0-9_])(' + words.join('|') + ')(?![A-Za-z0-9_])' },
        number: { name: 'constant.numeric.planc', match: '(?<![A-Za-z0-9_])[0-9]+(?![A-Za-z0-9_])' },
    },
};

const file = path.join(__dirname, '..', 'syntaxes', 'planc.tmLanguage.json');
const text = JSON.stringify(grammar, null, 2) + '\n';
if (process.argv.includes('--check')) {
    const old = fs.existsSync(file) ? fs.readFileSync(file, 'utf8') : '';
    if (old.replace(/\r/g, '') !== text) {
        console.error('gen-planc-grammar: ' + file + ' is out of date; run node scripts/gen-planc-grammar.js');
        process.exit(1);
    }
    console.log('gen-planc-grammar: up to date (' + words.length + ' words)');
} else {
    fs.writeFileSync(file, text);
    console.log('gen-planc-grammar: wrote ' + words.length + ' words to ' + file);
}
