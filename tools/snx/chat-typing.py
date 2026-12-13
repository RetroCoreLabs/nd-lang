#!/usr/bin/env python3
"""chat-typing.py - type the same keys into one program built two ways and compare, key by key, the
bytes each sends to its terminal (BUGS.md P42).

    chat-typing.py --sintranx BIN --root DIR --name NAME (--snx FILE | --ours-dom FILE) --dom FILE
                   --type T --work DIR [--ports A,B] [--keys FILE]

--ours-dom in place of --snx: the first side is the program built for the ND-500 by our tools with
our screen library (src/planc/runtime/screen-planc), run as NAME:DOM; its results are labelled `ours`.

Each build runs in a sintranx of its own (a copy of --root under --work, the program put into the
SYSTEM user as NAME:SNX or NAME:DOM, any other NAME:SNX/NAME:DOM taken out of that copy so the name
can only mean the one build), started with --user SYSTEM --mon-log --pointer system and driven
through its MCP server (sintranx's src/tools/sintranx_mcp.py, found next to BIN as
../../src/tools). After @SET-TERMINAL-TYPE ,T and @NAME:SNX or @NAME:DOM, each key of the list
is typed into both,
one key at a time, and the screen is let settle; the monitor-call log written since the key before
is that key's slice. What the program passed to MON 504B and MON 2B in a slice is cut as
tests/screen/golden-from-log.py cuts a golden, and the two sides are compared slice by slice.

THE EVERY-FIVE-SECONDS OUTPUT. A program that prints on a timer (CHATUI adds a line and repaints
every 250 basic time units) calls MON 11B (Time) and then, when the time is up, draws; an idle
round ends in MON 104B (Hold). Output between a MON 11B and the next MON 104B is the timer's: it is
cut out of both sides, and how many such blocks each side had is printed. A timer block changes
what later repaints show (one more line in the history), so when the two sides do not have the same
number of timer blocks before a key, that key's comparison says so instead of passing or failing.

The key list (--keys, else the default below): one key a line, `#` starts a comment. A line is
either text in double quotes (typed as characters, C escapes allowed: \\r \\x1b \\b \\x7f), or a
key name sintranx's terminal_send knows (UP, DOWN, LEFT, RIGHT, HOME, END, DELETE, RETURN, ESCAPE,
BACKSPACE, TAB, or a TDV 2200 key name).

Exit 0 every slice equal, 1 a difference, 2 a run could not be made (named).
Every sintranx this starts is stopped by its own process id at the end.
"""
import argparse
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import time

# no __pycache__ beside golden-from-log.py or sintranx_mcp.py (they are loaded by path)
sys.dont_write_bytecode = True

DEFAULT_KEYS = r'''
"h"
"e"
"l"
"l"
"o"
"\r"
"a"
"b"
"\b"
"\x7f"
"\r"
UP
DOWN
LEFT
RIGHT
'''


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def parse_keys(text):
    keys = []
    for line in text.splitlines():
        line = line.split('#', 1)[0].strip() if not line.strip().startswith('"') else line.strip()
        if not line:
            continue
        if line.startswith('"'):
            keys.append(('text', bytes(line[1:-1], 'latin1').decode('unicode_escape')))
        else:
            keys.append(('key', line))
    return keys


def blocks(text):
    return re.split(r'\n(?=#\d+ )', text)


def cut(cutter, text, in_timer=False):
    """The bytes the program passed to MON 504B and 2B (and the output part of MON 511B) in text,
    with the timer's blocks taken out.
    in_timer: whether the slice starts inside a timer block (a key's mark can fall between the MON 11B
    and the drawing). Returns (bytes, number of timer blocks, in_timer at the slice's end)."""
    out = bytearray()
    timers = 0
    keep = []
    for blk in blocks(text):
        head = blk.split('\n', 1)[0]
        if ' MON 11B ' in head:
            in_timer = True
            continue
        if ' MON 104B ' in head:
            in_timer = False
            continue
        if in_timer and (' MON 504B ' in head or ' MON 2B ' in head):
            # counted once per timer block, at its first output call
            if not keep or keep[-1] != 'T':
                timers += 1
                keep.append('T')
            continue
        if ' MON 504B ' in head or ' MON 2B ' in head or ' MON 511B ' in head:
            # MON 511B: the real VTM's read while a VTDBUF buffer is on sends the buffered bytes (P42)
            keep.append('K')
            out += cutter(blk)
    return bytes(out), timers, in_timer


class Side:
    def __init__(self, args, kind, port, Sintranx):
        self.kind = kind
        self.root = os.path.join(args.work, 'root-' + kind)
        shutil.rmtree(self.root, ignore_errors=True)
        shutil.copytree(args.root, self.root, symlinks=True)
        logdir = os.path.join(self.root, 'MON-LOG')
        shutil.rmtree(logdir, ignore_errors=True)
        os.makedirs(logdir)
        ext = 'SNX' if kind == 'snx' else 'DOM'
        prog = {'snx': args.snx, 'ours': args.ours_dom, '500': args.dom}[kind]
        users = json.load(open(os.path.join(self.root, 'USERS.JSON')))
        system = [u for u in users['users'] if u['name'] == 'SYSTEM'][0]
        idx = system['object_indexes']
        for e in ('SNX', 'DOM'):
            idx.pop(args.name + ':' + e, None)
            p = os.path.join(self.root, 'SYSTEM', args.name + '.' + e)
            if os.path.exists(p):
                os.remove(p)
        idx[args.name + ':' + ext] = max(idx.values()) + 1
        json.dump(users, open(os.path.join(self.root, 'USERS.JSON'), 'w'), indent='\t')
        shutil.copyfile(prog, os.path.join(self.root, 'SYSTEM', args.name + '.' + ext))
        self.out = open(os.path.join(args.work, 'sintranx-' + kind + '.out'), 'w')
        self.proc = subprocess.Popen([args.sintranx, '--root', self.root, '--user', 'SYSTEM',
                                      '--mcp-port', str(port), '--mon-log', '--pointer', 'system'],
                                     stdout=self.out, stderr=subprocess.STDOUT, cwd=args.work)
        print(f'{kind}: sintranx process {self.proc.pid}, MCP port {port}, root {self.root}')
        self.sx = None
        for _ in range(100):
            try:
                self.sx = Sintranx(port=port)
                break
            except OSError:
                time.sleep(0.1)
        if self.sx is None:
            raise RuntimeError(f'{kind}: the MCP server on port {port} did not answer')
        # the terminal window comes a moment after the MCP server answers
        self.term = None
        for _ in range(100):
            listed = self.sx.call('terminal_list').split()
            if listed:
                self.term = int(listed[0])
                break
            time.sleep(0.1)
        if self.term is None:
            raise RuntimeError(f'{kind}: no terminal window came up')

    def log_path(self):
        logdir = os.path.join(self.root, 'MON-LOG')
        names = [n for n in os.listdir(logdir) if n.endswith('.LOG')]
        names.sort(key=lambda n: os.path.getmtime(os.path.join(logdir, n)))
        return os.path.join(logdir, names[-1]) if names else None

    def log_size(self):
        p = self.log_path()
        return os.path.getsize(p) if p else 0

    def stable_size(self):
        """The log's size a moment after the screen settled. Not "until it stops growing": an idle
        program's poll loop (MON 66B, 11B, 104B) writes to the log all the time."""
        time.sleep(0.3)
        return self.log_size()

    def stop(self):
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(5)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait()
        self.out.close()


def press(side, key):
    kind, value = key
    if kind == 'text':
        side.sx.send(side.term, text=value)
    else:
        side.sx.send(side.term, keys=[value])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--sintranx', required=True)
    ap.add_argument('--root', required=True)
    ap.add_argument('--name', required=True)
    first = ap.add_mutually_exclusive_group(required=True)
    first.add_argument('--snx')
    first.add_argument('--ours-dom')
    ap.add_argument('--dom', required=True)
    ap.add_argument('--type', required=True)
    ap.add_argument('--work', required=True)
    ap.add_argument('--ports', default='5891,5892')
    ap.add_argument('--keys')
    ap.add_argument('--settle-ms', type=int, default=800)  # 300 split the .snx CHAT's /help panel over two keys
    args = ap.parse_args()
    here = os.path.dirname(os.path.abspath(__file__))
    cutter_mod = load(os.path.join(here, '..', '..', 'tests', 'screen', 'golden-from-log.py'), 'gfl')
    tools = os.path.join(os.path.dirname(os.path.abspath(args.sintranx)), '..', 'src', 'tools')
    Sintranx = load(os.path.join(tools, 'sintranx_mcp.py'), 'sxmcp').Sintranx
    keys = parse_keys(open(args.keys).read() if args.keys else DEFAULT_KEYS)
    os.makedirs(args.work, exist_ok=True)

    def cutter(blk):
        # one block through golden-from-log.py's own rules: write it to a file, cut it, read it back
        tmp = os.path.join(args.work, 'block.log')
        out = os.path.join(args.work, 'block.out')
        open(tmp, 'wb').write(blk.encode('latin1'))
        sys.argv = ['gfl', tmp, out]
        cutter_mod.main()
        return open(out, 'rb').read()

    ports = [int(p) for p in args.ports.split(',')]
    sides = []
    try:
        a = 'snx' if args.snx else 'ours'
        for kind, port in ((a, ports[0]), ('500', ports[1])):
            sides.append(Side.__new__(Side))
            Side.__init__(sides[-1], args, kind, port, Sintranx)
        for s in sides:
            # Typed only once the prompt is there: a command typed before it is lost (measured: CHAT's
            # .snx run then got terminal type 103 from MON 16B although ,6 had been typed).
            s.sx.waitfor(s.term, '@', 60000)
            s.sx.send(s.term, text=f'SET-TERMINAL-TYPE ,{args.type}\r')
            s.sx.settle(s.term, 500)
            if not re.search('SET-TERMINAL-TYPE ,' + args.type + r'\s*\n\s*@', s.sx.screen(s.term)):
                raise RuntimeError(f'{s.kind}: no @ after SET-TERMINAL-TYPE ,{args.type}')
        marks = {}
        # NAME:SNX / NAME:DOM: in sintranx (build of 2026-12-09 21:38) a bare @CHATUI answered NO
        # SUCH FILE NAME although LIST-FILES showed (SYSTEM)CHATUI:DOM, so the type is given.
        for s in sides:
            s.sx.send(s.term, text=args.name + (':SNX' if s.kind == 'snx' else ':DOM') + '\r')
        for s in sides:
            s.sx.settle(s.term, 1500, 60000)
            marks[s.kind] = [s.stable_size()]
        for k in keys:
            for s in sides:
                press(s, k)
            for s in sides:
                s.sx.settle(s.term, args.settle_ms, 60000)
                marks[s.kind].append(s.stable_size())
        screens = {s.kind: s.sx.screen(s.term) for s in sides}
        texts = {s.kind: open(s.log_path(), 'rb').read().decode('latin1') for s in sides}
    except Exception as e:  # a run that could not be made is named, never passed
        print(f'NOT RUN: {e}')
        for s in sides:
            if getattr(s, 'proc', None) is not None:
                s.stop()
        return 2
    for s in sides:
        s.stop()

    def slices(kind):
        """Slice 0: the start, up to the first mark; slice i: what key i made, from mark i-1 to mark
        i; the last slice: what came after the last key's mark (the program ending)."""
        text, m = texts[kind], marks[kind]
        cuts = [0]
        for pos in m:
            # snap each mark back to the start of the block it falls in
            at = text.rfind('\n#', 0, pos)
            cuts.append(0 if at < 0 else at + 1)
        cuts.append(len(text))
        return [text[cuts[i]:cuts[i + 1]] for i in range(len(cuts) - 1)]

    sl = {k: slices(k) for k in texts}
    fail = 0
    tsum = {a: 0, '500': 0}
    state = {a: False, '500': False}
    names = ['start'] + [repr(v) if t == 'text' else v for t, v in keys] + ['after the last key']
    for i, name in enumerate(names):
        got = {}
        for kind in sl:
            got[kind], t, state[kind] = cut(cutter, sl[kind][i], state[kind])
            tsum[kind] += t
            open(os.path.join(args.work, f'{i:02d}.{kind}.out'), 'wb').write(got[kind])
        note = f' (timer blocks so far: {a} {tsum[a]}, 500 {tsum["500"]})'
        if got[a] == got['500']:
            print(f'ok   {i:2d} {name}: {len(got[a])} bytes' + note)
        elif tsum[a] != tsum['500']:
            print(f'SKEW {i:2d} {name}: the timer fired a different number of times' + note)
            fail = 1
        else:
            n = next((j for j in range(min(len(got[a]), len(got['500'])))
                      if got[a][j] != got['500'][j]), min(len(got[a]), len(got['500'])))
            print(f'DIFF {i:2d} {name}: {a} {len(got[a])} bytes, 500 {len(got["500"])}, '
                  f'first difference at byte {n}' + note)
            print(f'     {a}: {got[a][max(0, n - 16):n + 24]!r}')
            print(f'     500: {got["500"][max(0, n - 16):n + 24]!r}')
            fail = 1
    for kind, scr in screens.items():
        open(os.path.join(args.work, f'screen.{kind}.txt'), 'w').write(scr)
    return fail


if __name__ == '__main__':
    sys.exit(main())
