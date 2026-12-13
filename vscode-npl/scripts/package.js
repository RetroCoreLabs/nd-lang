// package.js - builds the npl program, puts it inside the extension and makes the .vsix for one platform.
//
//   node scripts/package.js [--target win32-x64|linux-x64|darwin-arm64|...] [--npl PATH] [--mac PATH] [--planc PATH] [--planc-run PATH] [--runtime-lib FILE] [--generator NAME]
//
// --target     the VS Code platform of the package (default: this machine, <process.platform>-<process.arch>). The program for
//              another platform cannot be built here: give it with --npl, built on that platform.
// --npl        an npl program that is already built; without it the program is built from src/npl/compiler of this repository with
//              CMake in Release mode (build/npl-release), with --generator if the default generator is not the one to use
//              (for example "MinGW Makefiles" or "Ninja").
// --mac        the mac assembler that is already built (the commands of the extension use it); built with npl when not given.
// --planc      the planc compiler that is already built (the PLANC language server, planc --lsp); built with npl when not given.
// --planc-run  planc-run (PLANC: run on PC), already built; built with npl when not given.
// --runtime-lib  libplanc.a, the runtime library planc-run links the program with, already built; built with npl when not given.
//              It goes to runtime/ in the package with runtime/planc_rt.h, the one header the C text of planc includes.
//
// The programs go to bin/<target>/npl and bin/<target>/mac (.exe on Windows); the extension starts npl when npl.serverPath is
// empty and mac when npl.tools.mac is empty. The
// .vsix of one platform holds the program of that platform only; the old folders under bin/ are removed first.
'use strict';
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');

const extension = path.join(__dirname, '..');
const root = path.join(extension, '..');

function option(name) {
    const i = process.argv.indexOf(name);
    return i >= 0 ? process.argv[i + 1] : undefined;
}

function run(command, args, cwd) {
    console.log('> ' + [command].concat(args).join(' '));
    const r = spawnSync(command, args, { cwd, stdio: 'inherit', shell: process.platform === 'win32' && /\.(cmd|bat)$|^npm$|^npx$/.test(command) });
    if (r.status !== 0) {
        console.error('package.js: ' + command + ' failed' + (r.error ? ': ' + r.error.message : ' (status ' + r.status + ')'));
        process.exit(1);
    }
}

const target = option('--target') || process.platform + '-' + process.arch;
const exe = target.startsWith('win32') ? 'npl.exe' : 'npl';

let program = option('--npl');
let macProgram = option('--mac');
let plancProgram = option('--planc');
const plancExe = target.startsWith('win32') ? 'planc.exe' : 'planc';
let runProgram = option('--planc-run');
const runExe = target.startsWith('win32') ? 'planc-run.exe' : 'planc-run';
let runtimeLib = option('--runtime-lib');
const macExe = target.startsWith('win32') ? 'mac.exe' : 'mac';
if (program === undefined) {
    if (target !== process.platform + '-' + process.arch) {
        console.error('package.js: the program for ' + target + ' cannot be built on ' + process.platform + '-' + process.arch + '; build it there and give it with --npl');
        process.exit(1);
    }
    const build = path.join(root, 'build', 'npl-release');
    const generator = option('--generator');
    run('cmake', ['-S', root, '-B', build, '-DCMAKE_BUILD_TYPE=Release'].concat(generator ? ['-G', generator] : []), root);
    run('cmake', ['--build', build, '--config', 'Release', '--target', 'npl', 'mac', 'planc_driver', 'planc_run', 'planc'], root);
    for (const c of [path.join(build, exe), path.join(build, 'Release', exe)]) {
        if (fs.existsSync(c)) program = c;
    }
    if (program === undefined) {
        console.error('package.js: the build left no ' + exe + ' in ' + build);
        process.exit(1);
    }
    if (runProgram === undefined) {
        for (const c of [path.join(build, 'src', 'planc', 'run', runExe), path.join(build, 'src', 'planc', 'run', 'Release', runExe)]) {
            if (fs.existsSync(c)) runProgram = c;
        }
    }
    if (runtimeLib === undefined) {
        for (const c of [path.join(build, 'src', 'planc', 'runtime', 'libplanc.a'), path.join(build, 'src', 'planc', 'runtime', 'Release', 'libplanc.a')]) {
            if (fs.existsSync(c)) runtimeLib = c;
        }
    }
    if (plancProgram === undefined) {
        for (const c of [path.join(build, plancExe), path.join(build, 'Release', plancExe)]) {
            if (fs.existsSync(c)) plancProgram = c;
        }
    }
    if (macProgram === undefined) {
        for (const c of [path.join(build, 'src', 'mac', macExe), path.join(build, 'src', 'mac', 'Release', macExe)]) {
            if (fs.existsSync(c)) macProgram = c;
        }
    }
}
if (!fs.existsSync(program)) {
    console.error('package.js: ' + program + ' does not exist');
    process.exit(1);
}

// Does the program answer as the editor mode needs? npl --grammar prints the words of the language as JSON. (A program for
// another platform cannot be run here, so it is not asked.)
if (target === process.platform + '-' + process.arch) {
    const probe = spawnSync(program, ['--grammar'], { encoding: 'utf8' });
    if (probe.status !== 0 || !probe.stdout.includes('"language": "npl"')) {
        console.error('package.js: ' + program + ' does not answer npl --grammar');
        process.exit(1);
    }
}

const bin = path.join(extension, 'bin');
fs.rmSync(bin, { recursive: true, force: true });
fs.mkdirSync(path.join(bin, target), { recursive: true });
fs.copyFileSync(program, path.join(bin, target, exe));
if (!target.startsWith('win32')) fs.chmodSync(path.join(bin, target, exe), 0o755);
if (macProgram !== undefined && fs.existsSync(macProgram)) {
    fs.copyFileSync(macProgram, path.join(bin, target, macExe));
    if (!target.startsWith('win32')) fs.chmodSync(path.join(bin, target, macExe), 0o755);
} else {
    console.log('package.js: no mac program given or built: NPL: assemble needs mac on the PATH or npl.tools.mac');
}
if (plancProgram !== undefined && fs.existsSync(plancProgram)) {
    if (target === process.platform + '-' + process.arch) {
        const p = spawnSync(plancProgram, ['--grammar'], { encoding: 'utf8' });
        if (p.status !== 0 || !p.stdout.includes('"language": "planc"')) {
            console.error('package.js: ' + plancProgram + ' does not answer planc --grammar');
            process.exit(1);
        }
    }
    fs.copyFileSync(plancProgram, path.join(bin, target, plancExe));
    if (!target.startsWith('win32')) fs.chmodSync(path.join(bin, target, plancExe), 0o755);
} else {
    console.log('package.js: no planc program given or built: PLANC errors need planc on the PATH or planc.serverPath');
}
// PLANC: run on PC: planc-run beside planc, and the runtime (header and library) in runtime/.
const runtimeDir = path.join(extension, 'runtime');
fs.rmSync(runtimeDir, { recursive: true, force: true });
if (runProgram !== undefined && fs.existsSync(runProgram) && runtimeLib !== undefined && fs.existsSync(runtimeLib)) {
    fs.copyFileSync(runProgram, path.join(bin, target, runExe));
    if (!target.startsWith('win32')) fs.chmodSync(path.join(bin, target, runExe), 0o755);
    fs.mkdirSync(runtimeDir, { recursive: true });
    fs.copyFileSync(path.join(root, 'src', 'planc', 'runtime', 'planc_rt.h'), path.join(runtimeDir, 'planc_rt.h'));
    fs.copyFileSync(runtimeLib, path.join(runtimeDir, 'libplanc.a'));
    // the user file planc-run gives a SINTRAN root that has none (page quotas, ndmonlib BUGS.md M23)
    fs.copyFileSync(path.join(root, 'tools', 'sintran-users.json'), path.join(runtimeDir, 'sintran-users.json'));
} else {
    console.log('package.js: no planc-run or no libplanc.a given or built: PLANC: run on PC needs planc.tools.run');
}

// The names of the files in a zip (.vsix): the central directory at the end of the file.
function zipNames(buf) {
    let end = buf.length - 22;
    while (end >= 0 && buf.readUInt32LE(end) !== 0x06054b50) end--;
    if (end < 0) return [];
    const count = buf.readUInt16LE(end + 10);
    let p = buf.readUInt32LE(end + 16);
    const names = [];
    for (let i = 0; i < count; i++) {
        const n = buf.readUInt16LE(p + 28);
        const m = buf.readUInt16LE(p + 30);
        const k = buf.readUInt16LE(p + 32);
        names.push(buf.toString('utf8', p + 46, p + 46 + n));
        p += 46 + n + m + k;
    }
    return names;
}

const npm = process.platform === 'win32' ? 'npm.cmd' : 'npm';
const npx = process.platform === 'win32' ? 'npx.cmd' : 'npx';
run(npm, ['run', 'compile'], extension);
run(npx, ['vsce', 'package', '--target', target], extension);

// The package must carry what extension.js loads: a package without node_modules/vscode-languageclient starts nothing in VS Code ("Cannot find
// module 'vscode-languageclient/node'"), and 0.2.0 was made that way. Look into the package that was just made.
{
    const pkg = JSON.parse(fs.readFileSync(path.join(extension, 'package.json'), 'utf8'));
    const vsix = path.join(extension, `${pkg.name}-${target}-${pkg.version}.vsix`);
    const files = zipNames(fs.readFileSync(vsix));
    const need = ['extension/out/extension.js', 'extension/node_modules/vscode-languageclient/node.js', `extension/bin/${target}/${exe}`];
    const missing = need.filter((f) => !files.includes(f));
    if (missing.length > 0) {
        console.error('package.js: the package ' + vsix + ' is missing: ' + missing.join(', '));
        process.exit(1);
    }
}
console.log('package.js: done for ' + target);
