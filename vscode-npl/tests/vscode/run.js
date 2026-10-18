// run.js - starts a SEPARATE VS Code (its own, empty user-data and extensions folders; nothing of your own session is touched), loads this
// extension into it from the repository, and runs tests/vscode/suite.js inside its extension host. The suite drives the editor through the
// VS Code API: it opens an NPL file, runs the command NPL: show MAC text beside, types into the file and reads the preview tab.
//
//   node tests/vscode/run.js [--code PATH_TO_Code.exe] [--extension FOLDER]
//
// --extension  the folder of an unpacked or installed extension (for example the folder under ~/.vscode/extensions): the test then runs
//              against the PACKAGE, which has no node_modules of the repository, and not against this source folder.
// Without --code the VS Code that is installed on this machine is used (the one of the code command), so the test runs on the version you use.
// A window opens for a few seconds; no key or mouse event is sent to any other window. The test needs a built npl in bin/<platform>/ (that is
// what node scripts/package.js puts there) and the compiled out/ (npm run compile).
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');
const { runTests } = require('@vscode/test-electron');

function opt(name) {
    const i = process.argv.indexOf(name);
    return i >= 0 ? process.argv[i + 1] : undefined;
}

// The Code.exe (Windows), the code launcher (Linux) or the app (macOS) of the installed VS Code.
function findCode() {
    const given = opt('--code');
    if (given) return given;
    if (process.platform === 'win32') {
        const local = path.join(process.env.LOCALAPPDATA || '', 'Programs', 'Microsoft VS Code', 'Code.exe');
        if (fs.existsSync(local)) return local;
        const where = spawnSync('where', ['code'], { encoding: 'utf8' });
        const first = (where.stdout || '').split(/\r?\n/)[0];
        if (first) return path.join(path.dirname(path.dirname(first)), 'Code.exe');
    }
    return undefined;
}

(async () => {
    const extensionDevelopmentPath = opt('--extension') ? path.resolve(opt('--extension')) : path.resolve(__dirname, '..', '..');
    console.log('extension: ' + extensionDevelopmentPath);
    const work = fs.mkdtempSync(path.join(os.tmpdir(), 'npl-vscode-test-'));
    const code = findCode();
    if (!code || !fs.existsSync(code)) {
        console.error('run.js: no VS Code found; give --code PATH');
        process.exit(2);
    }
    console.log('VS Code: ' + code);
    try {
        const status = await runTests({
            vscodeExecutablePath: code,
            extensionDevelopmentPath,
            extensionTestsPath: path.join(__dirname, 'suite.js'),
            extensionTestsEnv: { NPL_TEST_DIR: work },
            launchArgs: [
                work,
                '--user-data-dir', path.join(work, 'user'),
                '--extensions-dir', path.join(work, 'ext'),
                '--disable-extensions',
                '--disable-workspace-trust',
                '--skip-welcome',
                '--skip-release-notes'
            ]
        });
        process.exitCode = status;
    } catch (e) {
        console.error('run.js: ' + (e && e.message ? e.message : e));
        process.exitCode = 1;
    } finally {
        try { fs.rmSync(work, { recursive: true, force: true }); } catch { /* a folder VS Code still holds is removed by the system later */ }
    }
})();
