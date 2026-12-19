#!/usr/bin/env python3
"""shell100.py - the shell lane of planc100-oracle.sh: the real PLANC-100 F, BRF-LINKER and the
programs run in `nd100x --shell` (no SINTRAN booted; ndmonlib answers the monitor calls), and the
same result files written as the SINTRAN lane writes them.

Measured and proposed in docs/measurements/shell-mode-oracle-2026-12-11.md. This file is called by
planc100-oracle.sh only; the script decides which lane runs and runs the fallback.

  shell100.py run MANIFEST         run every item of MANIFEST in the shell; writes the result files
                                   and FALLBACK (one line per item that must go to SINTRAN)
  shell100.py report FALLBACK TSV  after the SINTRAN lane ran the fallback items: compare the
                                   shell result (kept in OUT/shell-lane/) with the SINTRAN result,
                                   append one line per item to TSV, add the lane to summary.txt
  shell100.py recheck FALLBACK     the same comparison, printed as "equal NAME" / "differs NAME"

Settings come from the environment, set by planc100-oracle.sh (see there):
  ND100X, NDTOOL, ND100_IMAGE, ND100_PLANC, ND100_LINKER, ND100_PLANC_LIB, ORACLE_TIMEOUT,
  ORACLE_NO_LISTS, ORACLE_LIBS, ORACLE_NO_RUN, ORACLE_LINK_WARNINGS, ORACLE_INCLUDE,
  SHELL_ROOT (the shell root to make), SHELL_USERS (tools/sintran-users.json),
  SHELL_NOT_TRUSTED (tools/oracle/shell-not-trusted.txt), SHELL_RECHECK (1 = every item falls
  back, for --recheck-shell), MON_CATALOGUE (ndmonlib metadata/mon_catalogue.json: call names).

Every nd100x run is made under `flock /tmp/nd100-lane.lock` (one ND-100 emulator user at a time
on this machine).

MANIFEST: one line per item, fields split by TAB:
  OUT  NAMES  KINDS  PATHS  LIBS  NORUN  INPUT
NAMES, KINDS (plnc|brf) and PATHS hold one word per module, split by blanks; LIBS the libraries of
this item, split by blanks; NORUN 0 or 1; INPUT the text typed at the program ("|" ends a line).
"""

import fnmatch
import json
import os
import re
import shutil
import subprocess
import sys
import time

LOCK = os.environ.get("ND100_LANE_LOCK") or "/tmp/nd100-lane.lock"
EXIT_0B = "Program exit (MON 0B LEAVE)"
PAGE_MARK = "type any character to continue"


# ---- pure parts (tools/oracle/test_shell100.py tests them; no emulator) --------------------------

def stop_lines(stderr_text):
    """The [STOP] reasons nd100x printed, in order, without the register lines.

    nd100x src/ndmon/nd100x_ndmon.c ndmon_stop prints "[STOP] <reason>" then
    "[STOP] at P=...: A=... D=..." (the registers at the MON); the run code
    (src/ndmon/nd100_run.c) prints "[STOP] page fault at P=..." and the like."""
    out = []
    for line in stderr_text.splitlines():
        line = line.strip()
        if line.startswith("[STOP] ") and not line.startswith("[STOP] at P="):
            out.append(line[len("[STOP] "):])
    return out


def register_line(stderr_text, index):
    """The "[STOP] at P=..." line that follows the index-th reason, or ""."""
    seen = -1
    lines = [l.strip() for l in stderr_text.splitlines()]
    for k, line in enumerate(lines):
        if line.startswith("[STOP] ") and not line.startswith("[STOP] at P="):
            seen += 1
            if seen == index:
                for nxt in lines[k + 1:k + 3]:
                    if nxt.startswith("[STOP] at P="):
                        return nxt[len("[STOP] "):]
                return ""
    return ""


def call_of(reason):
    """The MON call number (octal text, "-" when none) a stop reason names.

    ndmon_stop writes "MON %oB: why"; ndmonlib's own halt reasons name the call the same way
    ("MON %oB from an ND-100 program is not built")."""
    m = re.search(r"\bMON ([0-7]+)B\b", reason)
    return m.group(1) if m else "-"


def call_name(octal, catalogue):
    """The call's name from ndmonlib's mon_catalogue.json (short name first), or "-"."""
    if octal == "-" or not catalogue:
        return "-"
    for c in catalogue:
        if c.get("octal") == octal + "B":
            short = c.get("short_names") or []
            return short[0] if short else c.get("name", "-")
    return "-"


def decide(stderr_text, stdout_text, steps, timed_out, rc, timeout_s):
    """Must this nd100x run fall back to the SINTRAN lane? None, or a dict with reason, step,
    call, stop.

    steps: the programs this run started, in order ("compile NAME", "load", "run"). A program
    that ends normally prints EXIT_0B; so the number of EXIT_0B before a bad stop says which
    step it was in. Rules (the owner's design, measurement section 5.2):
      - any [STOP] reason other than EXIT_0B (a call stopped by name, a fault, input ended);
      - no return within the time limit;
      - fewer EXIT_0B than programs started (a program did not start, or did not end);
      - the linker paged a list (it would read the next command line as its key);
      - nd100x itself ended with an error."""
    reasons = stop_lines(stderr_text)
    good = 0
    for k, r in enumerate(reasons):
        if r == EXIT_0B:
            good += 1
            continue
        reg = register_line(stderr_text, k)
        return {
            "reason": "stopped: " + r,
            "step": steps[good] if good < len(steps) else "?",
            "call": call_of(r),
            "stop": ("[STOP] " + r + (" / " + reg if reg else "")),
        }
    if timed_out:
        return {"reason": "no return within %d s" % timeout_s,
                "step": steps[good] if good < len(steps) else "?", "call": "-", "stop": "-"}
    if PAGE_MARK in stdout_text:
        return {"reason": "the linker paged a list", "step": "load", "call": "-", "stop": "-"}
    if good < len(steps):
        why = "no MON 0B exit"
        m = re.search(r"No such program: '([^']*)'", stdout_text + stderr_text)
        if m:
            why = "no such program " + m.group(1)
        return {"reason": why, "step": steps[good], "call": "-", "stop": "-"}
    if rc != 0:
        return {"reason": "nd100x ended with status %d" % rc, "step": "?", "call": "-", "stop": "-"}
    return None


def tsv_line(probe, fb, catalogue, compare):
    """One line of shell-fallback.tsv: probe, step, call (octal), call name, what nd100x printed,
    shell result against SINTRAN result. TABs and line ends inside a field become blanks."""
    def f(s):
        return re.sub(r"[\t\r\n]+", " ", str(s)).strip() or "-"
    return "\t".join([f(probe), f(fb.get("step", "?")), f(fb.get("call", "-")),
                      f(call_name(fb.get("call", "-"), catalogue)),
                      f(fb.get("stop", "-") if fb.get("stop", "-") != "-" else fb.get("reason", "-")),
                      f(compare)])


def clean(text):
    """The console text as the SINTRAN lane's clean_keepcr leaves it: no NUL, no BEL, no ESC [
    sequences, bit 7 off."""
    text = "".join(chr(ord(c) & 0x7F) for c in text)
    text = text.replace("\0", "").replace("\a", "")
    return re.sub(r"\x1b\[[0-9;]*[A-Za-z]", "", text)


def over(text):
    """What a screen shows: per line, trailing CRs dropped and text in front of a remaining bare
    CR dropped (the compiler's "LINE:    100" progress count ends in a bare CR; the SINTRAN
    lane's slice_over does the same)."""
    out = []
    for line in text.split("\n"):
        line = line.rstrip("\r")
        if "\r" in line:
            line = line[line.rindex("\r") + 1:]
        out.append(line)
    return "\n".join(out)


MARK = re.compile(r"handing control to the ND-100\.\.\.\n\n?")


def segments(stdout_text):
    """The console text of each program the shell started, in order: from after the line
    "Starting at ... - handing control to the ND-100..." and the blank line after it, up to the
    shell's next prompt "@" at the start of a line (tools/moncall/run-nd100.sh cuts the same).
    nd100x 867947e and later write CR LF and then "@" (no blank) after every program, also when
    the program ended its own last line: "3.750\r\n@" and "done\r\n\r\n@" (docs/measurements/
    shell-mode-oracle-2026-12-11.md section 7). That CR LF stays in the segment, as the
    SINTRAN lane keeps the line end in front of its "@" ("done\n\n" there). Each segment keeps
    its CRs."""
    t = stdout_text
    out = []
    pos = 0
    while True:
        m = MARK.search(t, pos)
        if not m:
            break
        start = m.end()
        # the segment ends at the shell's prompt: the last "@" at the start of a line before the
        # next program's start (the shell writes "@" and then "Loading ..."; the command read from
        # stdin is not echoed) or before "Shell exited."
        nxt = MARK.search(t, start)
        limit = nxt.start() if nxt else len(t)
        ex = t.find("\nShell exited.", start, limit)
        if ex >= 0:
            limit = ex + 1
        end = t.rfind("\n@", start, limit)
        end = limit if end < 0 else end + 1
        out.append(t[start:end])
        pos = limit
    return out


def program_output(seg):
    """output.txt from a run segment: CRs out, one line end at the end. nd100x 867947e and later
    always end the segment with CR LF (segments()); an older nd100x left the prompt on the
    program's open line, and for that case a line end is added (the SINTRAN lane's form for it
    was not measured, NOT VALIDATED)."""
    text = clean(seg).replace("\r", "")
    if text and not text.endswith("\n"):
        text += "\n"
    return text


def diagnostics(compile_log):
    """The SINTRAN lane's awk: lines after "*COMPILE " up to the summary line, not empty, not "@";
    one list per compile."""
    out = []
    on = False
    for line in compile_log.split("\n"):
        if line.startswith("*COMPILE "):
            on = True
            continue
        if line.startswith("*EXIT"):
            on = False
        if on and line.strip() and line != "@":
            out.append(line)
        if on and "LINES COMPILED" in line:
            on = False
    return "".join(l + "\n" for l in out)


def even(data):
    """Even parity in bit 7, as SINTRAN keeps text (planc100-oracle.sh `even`)."""
    return bytes((b & 127) | ((bin(b & 127).count("1") & 1) << 7) for b in data)


def sintran_text(data):
    """CR LF line ends, 7-bit (planc100-oracle.sh: tr -d '\\r' | sed 's/$/\\r/' | tr -d '\\200-\\377')."""
    data = bytes(b for b in data if b < 128).replace(b"\r", b"")
    lines = data.split(b"\n")
    if lines and lines[-1] == b"":
        lines.pop()
    return b"".join(l + b"\r\n" for l in lines)


def host_text(data):
    """A text file as the SINTRAN lane hands it out after ndtool -x: bit 7 off, no CR, no NUL."""
    return bytes(b & 127 for b in data).replace(b"\r", b"").replace(b"\0", b"")


def not_trusted(name, path):
    """Is NAME on the not-trusted list? Lines "PATTERN<TAB>call<TAB>date<TAB>argument", "#" a
    comment; PATTERN is a shell pattern on the item's name (the output folder's name)."""
    for pat, _ in read_list(path):
        if fnmatch.fnmatchcase(name, pat):
            return True
    return False


def read_list(path):
    """(pattern, argument) of every entry of the not-trusted list."""
    out = []
    try:
        with open(path, encoding="utf-8") as fh:
            for line in fh:
                line = line.rstrip("\n")
                if not line.strip() or line.lstrip().startswith("#"):
                    continue
                f = line.split("\t")
                out.append((f[0].strip(), f[3].strip() if len(f) > 3 else ""))
    except OSError:
        pass
    return out


def first_difference(a, b, what):
    """The first line (text) or byte (binary) where a and b differ, in words; "" when equal."""
    if a == b:
        return ""
    if a is None or b is None:
        return "%s: only %s has it" % (what, "SINTRAN" if a is None else "the shell")
    try:
        la = a.decode("ascii").split("\n")
        lb = b.decode("ascii").split("\n")
        for k in range(max(len(la), len(lb))):
            x = la[k] if k < len(la) else "<end>"
            y = lb[k] if k < len(lb) else "<end>"
            if x != y:
                return "%s line %d: shell %r, SINTRAN %r" % (what, k + 1, x[:80], y[:80])
    except UnicodeDecodeError:
        pass
    for k in range(min(len(a), len(b))):
        if a[k] != b[k]:
            return "%s byte %d: shell %03o, SINTRAN %03o" % (what, k, a[k], b[k])
    return "%s: shell %d bytes, SINTRAN %d bytes" % (what, len(a), len(b))


def same_prog_words(a, b):
    """The rule of e2e_nd100.c same_prog: the 512 header bytes and every word up to the upper
    address (header word 3, counted in words from 0) are equal; the bytes after are not part of
    the program (they differ between two loads under SINTRAN too)."""
    if a is None or b is None or len(a) < 512 or len(b) < 512:
        return a == b
    if a[:512] != b[:512]:
        return False
    upper = (a[6] << 8) | a[7]
    n = 512 + 2 * (upper + 1)
    return a[512:n] == b[512:n]


# ---- running nd100x --------------------------------------------------------------------------

def env(name, default=""):
    v = os.environ.get(name)
    return default if v is None else v


def nd100x_run(root, lines, timeout_s):
    """One `nd100x --shell` run in ROOT with LINES on stdin. Returns stdout, stderr, rc, timed
    out. Under flock; the time limit counts only once the lock is held (timeout(1) inside it)."""
    cmd = ["flock", LOCK, "timeout", str(timeout_s), env("ND100X"), "--shell",
           "--nd100-root=" + root, "--no-boot-status"]
    data = "".join(l + "\n" for l in lines).encode("latin-1")
    p = subprocess.run(cmd, input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE, cwd=root)
    so = p.stdout.decode("latin-1")
    se = p.stderr.decode("latin-1")
    return so, se, p.returncode, p.returncode == 124


def read(path):
    try:
        with open(path, "rb") as fh:
            return fh.read()
    except OSError:
        return None


def write(path, data):
    with open(path, "wb") as fh:
        fh.write(data if isinstance(data, bytes) else data.encode("latin-1"))


def load_catalogue():
    path = env("MON_CATALOGUE")
    try:
        with open(path, encoding="utf-8") as fh:
            return json.load(fh).get("calls", [])
    except (OSError, ValueError):
        return []


INC_RE = re.compile(r"^[ \t]*\$INCLUDE[ \t]+([^ \t%]*)")


def put_includes(src_bytes, sysdir, inc_dirs, notes, seen):
    """The $INCLUDE files of a source in the shell root, by the SINTRAN lane's rules (section 1b
    of planc100-oracle.sh): the pack's own copy when SYSTEM has it (the program runs as SYSTEM,
    so the user who compiles and SYSTEM are one folder), else from ORACLE_INCLUDE as CR LF with
    even parity. Returns a reason to fall back, or None: an include under another user is not
    in the shell root."""
    text = src_bytes.decode("latin-1").replace("\r", "").upper()
    for line in text.split("\n"):
        m = INC_RE.match(line)
        if not m:
            continue
        w = m.group(1)
        user = ""
        if w.startswith("(") and ")" in w:
            user = w[1:w.index(")")]
            w = w[w.index(")") + 1:]
        name = w.split(":")[0]
        typ = w.split(":", 1)[1] if ":" in w else "SYMB"
        hfile = "%s.%s" % (name, typ)
        key = "(%s)%s" % (user, hfile)
        if key in seen:
            continue
        seen.add(key)
        if user and user != "SYSTEM":
            return "include (%s)%s:%s names another user; the shell root has SYSTEM only" % (user, name, typ)
        here = os.path.join(sysdir, hfile)
        if os.path.exists(here):
            notes.append("%s:%s: on the pack under SYSTEM, left as it is" % (name, typ))
            r = put_includes(host_text(read(here) or b""), sysdir, inc_dirs, notes, seen)
            if r:
                return r
            continue
        found = ""
        for d in inc_dirs:
            if d and not found and os.path.isfile(os.path.join(d, hfile)):
                found = os.path.join(d, hfile)
        for d in inc_dirs:
            if d and not found and os.path.isfile(os.path.join(d, "SYSTEM", hfile)):
                found = os.path.join(d, "SYSTEM", hfile)
        if not found:
            notes.append("%s:%s: not on the pack and in no directory of ORACLE_INCLUDE" % (name, typ))
            continue
        body = read(found) or b""
        write(here, even(sintran_text(body)))
        notes.append("%s:%s: copied to user SYSTEM from %s/%s" % (
            name, typ, os.path.basename(os.path.dirname(found)), hfile))
        r = put_includes(body, sysdir, inc_dirs, notes, seen)
        if r:
            return r
    return None


def run_item(item, root, catalogue):
    """Runs one item; writes its result files. Returns None or the fallback dict."""
    out, names, kinds, paths, libs, norun, inp = item
    sysdir = os.path.join(root, "SYSTEM")
    first = names[0]
    timeout_s = int(env("ORACLE_TIMEOUT", "120"))
    os.makedirs(out, exist_ok=True)
    for f in ("redefined.txt", "compile.log", "load.log", "run.log", "diagnostics.txt",
              "output.txt", "summary.txt", "status", "includes.txt", "compiler.txt"):
        try:
            os.remove(os.path.join(out, f))
        except OSError:
            pass
    shutil.rmtree(os.path.join(out, "shell-lane"), ignore_errors=True)
    for n in names:
        for t in ("LIST", "BRF", "CODE", "PROG"):
            try:
                os.remove(os.path.join(out, "%s.%s" % (n, t)))
            except OSError:
                pass
    t0 = time.time()
    summary = []

    def finish(fb, status):
        took = int(time.time() - t0 + 0.5)
        summary.append("time: %d s for this source; shell lane, no boot" % took)
        summary.append("lane: shell")
        write(os.path.join(out, "summary.txt"), "".join(s + "\n" for s in summary))
        write(os.path.join(out, "status"), "%d\n" % status)
        return fb

    # the files of the item in the root; a name the pack's SYSTEM already has would be a
    # second file of that name (the SINTRAN lane keeps the user's files apart from SYSTEM's)
    notes = []
    seen = set()
    inc_dirs = [d for d in env("ORACLE_INCLUDE").split(":") if d]
    for n, k, p in zip(names, kinds, paths):
        for t in ("PLNC", "BRF", "LIST", "PROG", "CODE"):
            if os.path.exists(os.path.join(sysdir, "%s.%s" % (n, t))):
                return {"reason": "the name %s is a file of the pack's SYSTEM" % n, "step": "set-up",
                        "call": "-", "stop": "-"}
        if k == "brf":
            shutil.copyfile(p, os.path.join(sysdir, n + ".BRF"))
        else:
            src = sintran_text(read(p) or b"")
            write(os.path.join(out, n + ".PLNC"), src)
            write(os.path.join(sysdir, n + ".PLNC"), even(src))
            why = put_includes(read(p) or b"", sysdir, inc_dirs, notes, seen)
            if why:
                return {"reason": why, "step": "set-up", "call": "-", "stop": "-"}
    if notes:
        write(os.path.join(out, "includes.txt"), "".join(n + "\n" for n in notes))

    # -- compile: one start of the compiler for each source (measurement section 2: one start
    #    for several sources carries state from one compile to the next)
    plnc = [n for n, k in zip(names, kinds) if k == "plnc"]
    compile_ok = True
    if plnc:
        lines = []
        for n in plnc:
            lines += ["RUN-PROGRAM " + env("ND100_PLANC", "PLANC-100-F00"),
                      'COMPILE %s:PLNC,"%s:LIST","%s"' % (n, n, n), "EXIT"]
        so, se, rc, to = nd100x_run(root, lines, timeout_s * len(plnc))
        fb = decide(se, so, ["compile " + n for n in plnc], to, rc, timeout_s * len(plnc))
        if fb:
            return fb
        segs = segments(so)
        clog = "".join(over(clean(s)).rstrip("\n") + "\n@\n" for s in segs)
        write(os.path.join(out, "compile.log"), clog)
        banner = ""
        for line in clog.split("\n"):
            if "PLANC COMPILER" in line:
                banner = line.lstrip("- ")
                break
        write(os.path.join(out, "compiler.txt"), (banner or "no compiler banner seen") + "\n")
        diag = diagnostics(clog)
        write(os.path.join(out, "diagnostics.txt"), diag)
        if "ND-100 PLANC COMPILER" not in banner:
            summary.append("compile: failed (the compiler that answered is not PLANC for the ND-100: %s - see compiler.txt)"
                           % (banner or "no banner seen"))
            return finish(None, 1)
        counts = [int(x) for x in re.findall(r"(\d+) DIAGNOSTICS", diag)]
        nsum = diag.count("LINES COMPILED")
        if nsum != len(plnc):
            summary.append("compile: failed (no summary line from PLANC-100)")
            compile_ok = False
        elif sum(counts) != 0 and (not env("ORACLE_LINK_WARNINGS") or "*** ERROR" in diag):
            summary.append("compile: %d diagnostics" % sum(counts))
            compile_ok = False
        else:
            summary.append("compile: ok")
        brf = os.path.join(sysdir, first + ".BRF")
        if compile_ok and (not os.path.exists(brf) or os.path.getsize(brf) == 0):
            # the SINTRAN lane's check, on the program's first module
            summary.append("compile: failed (no BRF on the pack)")
            compile_ok = False
    else:
        summary.append("object: given as a BRF file, PLANC-100 was not run")

    def copy_out():
        for n in names:
            for t in ("LIST", "BRF", "CODE", "PROG"):
                src = os.path.join(sysdir, "%s.%s" % (n, t))
                if os.path.exists(src) and os.path.getsize(src) > 0:
                    data = read(src)
                    if t in ("LIST", "CODE"):
                        data = host_text(data)
                    write(os.path.join(out, "%s.%s" % (n, t)), data)

    if not compile_ok:
        copy_out()
        return finish(None, 1)

    # -- load
    cmds = ["RUN-PROGRAM " + env("ND100_LINKER", "BRF-LINKER-C01"), 'PROGRAM-FILE "%s"' % first]
    cmds += ["LOAD " + n for n in names]
    cmds.append("LIBRARY-MODE ON")
    cmds += ["LOAD " + lib for lib in libs + env("ORACLE_LIBS").split()]
    cmds += ["LOAD " + env("ND100_PLANC_LIB", "PLANC-1BANK-F00"), "LIST-ENTRIES-UNDEFINED"]
    if env("ORACLE_NO_LISTS") != "1":
        cmds.append("LIST-ENTRIES-DEFINED")
        cmds += ['LIST-BRF-CODE %s,,,"%s:CODE"' % (n, n) for n in names]
    cmds.append("EXIT")
    so, se, rc, to = nd100x_run(root, cmds, timeout_s)
    fb = decide(se, so, ["load"], to, rc, timeout_s)
    if fb:
        return fb
    segs = segments(so)
    llog = (over(clean(segs[0])).rstrip("\n") + "\n@\n") if segs else ""
    write(os.path.join(out, "load.log"), llog)
    undef = []
    on = False
    for line in llog.split("\n"):
        if line.startswith("Brl: LIST-ENTRIES-UNDEFINED"):
            on = True
            continue
        if line.startswith("Brl: "):
            on = False
        if on and line.strip():
            undef.append(line)
    msgs = [l for l in llog.split("\n") if "Brl message" in l]
    redef = [l for l in llog.split("\n") if "Redefinition. First applies" in l]
    load_ok = False
    if undef:
        summary.append("load: failed (undefined entries: %s)" % " ".join(" ".join(undef).split()))
    elif [m for m in msgs if "Redefinition. First applies" not in m]:
        summary.append("load: failed (the linker reported an error, see load.log)")
    elif not os.path.exists(os.path.join(sysdir, first + ".PROG")):
        summary.append("load: failed (no PROG on the pack)")
    else:
        if redef:
            write(os.path.join(out, "redefined.txt"), "".join(l + "\n" for l in redef))
        summary.append("load: ok")
        load_ok = True
    copy_out()
    if not load_ok:
        return finish(None, 1)

    # -- run
    if env("ORACLE_NO_RUN") == "1" or norun:
        summary.append("run: not started (ORACLE_NO_RUN or %norun)")
        return finish(None, 0)
    shutil.copyfile(os.path.join(sysdir, first + ".PROG"), os.path.join(root, first + ".PROG"))
    lines = ["RUN-PROGRAM " + first]
    if inp:
        lines += inp.split("|")
    so, se, rc, to = nd100x_run(root, lines, timeout_s)
    os.remove(os.path.join(root, first + ".PROG"))
    fb = decide(se, so, ["run"], to, rc, timeout_s)
    if fb:
        return fb
    segs = segments(so)
    text = program_output(segs[0]) if segs else ""
    write(os.path.join(out, "run.log"), first + "\n" + text + "@\n")
    write(os.path.join(out, "output.txt"), text)
    summary.append("run: ok")
    return finish(None, 0)


def make_root(root):
    """The shell root: USERS.JSON, the pack's SYSTEM files (ndtool -x, about 0.2 s), the compiler
    and the linker also in the root itself, where RUN-PROGRAM looks for a program."""
    shutil.rmtree(root, ignore_errors=True)
    sysdir = os.path.join(root, "SYSTEM")
    os.makedirs(sysdir)
    shutil.copyfile(env("SHELL_USERS"), os.path.join(root, "USERS.JSON"))
    subprocess.run([env("NDTOOL", "ndtool"), "-x", "-o", sysdir, "-F", "SYSTEM/*", env("ND100_IMAGE")],
                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for prog in (env("ND100_PLANC", "PLANC-100-F00"), env("ND100_LINKER", "BRF-LINKER-C01")):
        src = os.path.join(sysdir, prog + ".PROG")
        if not os.path.exists(src):
            return "the pack has no (SYSTEM)%s:PROG" % prog
        shutil.move(src, os.path.join(root, prog + ".PROG"))
    return None


def cmd_run(manifest, fallback_path):
    root = env("SHELL_ROOT")
    catalogue = load_catalogue()
    items = []
    with open(manifest, encoding="latin-1") as fh:
        for line in fh:
            f = line.rstrip("\n").split("\t")
            items.append((f[0], f[1].split(), f[2].split(), f[3].split(), f[4].split(),
                          f[5] == "1", f[6] if len(f) > 6 else ""))
    t0 = time.time()
    fb_lines = []
    for idx, item in enumerate(items):
        name = item[1][0]
        # A fresh root for every item, as the SINTRAN lane starts each item on a fresh copy of the
        # pack. One root for a whole batch kept every item's PLNC, BRF, LIST and PROG in SYSTEM; the
        # pack's SYSTEM holds 253 files in one object block of 256 entries, so from the fourth new
        # file on every create stopped with 077B ATTEMPT TO CREATE TOO MANY FILES (ndmonlib's
        # object-block rule, ndmonlib docs/users-json.md "ndfs.object_blocks"; measured 2026-12-19,
        # 1517 of 1517 shell loads of e2e_nd100 fell back to SINTRAN).
        why = make_root(root)
        if why:
            fb = {"reason": why, "step": "set-up", "call": "-", "stop": "-"}
        else:
            fb = run_item(item, root, catalogue)
            if fb is None and env("SHELL_RECHECK") == "1":
                fb = {"reason": "recheck", "step": "-", "call": "-", "stop": "-"}
            elif fb is None and not_trusted(name, env("SHELL_NOT_TRUSTED")):
                fb = {"reason": "on shell-not-trusted.txt", "step": "-", "call": "-", "stop": "-"}
        if fb is not None:
            # what the shell gave is kept for the comparison with the SINTRAN result
            keep = os.path.join(item[0], "shell-lane")
            os.makedirs(keep, exist_ok=True)
            for f in os.listdir(item[0]):
                p = os.path.join(item[0], f)
                if os.path.isfile(p):
                    shutil.copyfile(p, os.path.join(keep, f))
            fb_lines.append("\t".join([str(idx), name, item[0], fb["reason"], fb["step"], fb["call"],
                                       fb["stop"]]))
    shutil.rmtree(root, ignore_errors=True)
    write(fallback_path, "".join(re.sub(r"[\r\n]+", " ", l) + "\n" for l in fb_lines))
    print("planc100-oracle: shell lane: %d items in %.1f s, %d to SINTRAN" % (
        len(items), time.time() - t0, len(fb_lines)))
    return 0


def compare_item(out):
    """Shell result (OUT/shell-lane) against the SINTRAN result (OUT): "" when equal."""
    keep = os.path.join(out, "shell-lane")
    diffs = []
    for f in ("diagnostics.txt", "output.txt"):
        d = first_difference(read(os.path.join(keep, f)), read(os.path.join(out, f)), f)
        if d:
            diffs.append(d)
    for f in sorted(os.listdir(out)):
        if f.endswith(".BRF") or f.endswith(".LIST"):
            d = first_difference(read(os.path.join(keep, f)), read(os.path.join(out, f)), f)
            if d:
                diffs.append(d)
        if f.endswith(".PROG") and not same_prog_words(read(os.path.join(keep, f)), read(os.path.join(out, f))):
            diffs.append(f + ": header or program words differ")
    sa = [l for l in (read(os.path.join(keep, "summary.txt")) or b"").decode("latin-1").split("\n")
          if l and not l.startswith(("time:", "lane:"))]
    sb = [l for l in (read(os.path.join(out, "summary.txt")) or b"").decode("latin-1").split("\n")
          if l and not l.startswith(("time:", "lane:"))]
    if not sa:
        diffs.append("the shell gave no result")
    elif sa != sb:
        diffs.append("summary: shell %r, SINTRAN %r" % ("; ".join(sa), "; ".join(sb)))
    return "; ".join(diffs)


def read_fallback(path):
    out = []
    with open(path, encoding="latin-1") as fh:
        for line in fh:
            f = line.rstrip("\n").split("\t")
            if len(f) >= 7:
                out.append({"idx": f[0], "name": f[1], "out": f[2], "reason": f[3], "step": f[4],
                            "call": f[5], "stop": f[6]})
    return out


def cmd_report(fallback_path, tsv_path):
    catalogue = load_catalogue()
    new = not os.path.exists(tsv_path)
    with open(tsv_path, "a", encoding="latin-1") as tsv:
        if new:
            tsv.write("probe\tstep\tcall\tcall name\twhat nd100x printed\tshell result vs SINTRAN result\n")
        for fb in read_fallback(fallback_path):
            if fb["step"] == "set-up":
                cmp = "not run in the shell"
            else:
                cmp = compare_item(fb["out"]) or "equal"
            tsv.write(tsv_line(fb["name"], fb, catalogue, cmp) + "\n")
            s = os.path.join(fb["out"], "summary.txt")
            with open(s, "a", encoding="latin-1") as fh:
                fh.write("lane: sintran (fallback: %s)\n" % fb["reason"])
    return 0


def cmd_recheck(fallback_path):
    bad = 0
    for fb in read_fallback(fallback_path):
        if fb["reason"] != "recheck":
            print("differs %s: %s (step %s)" % (fb["name"], fb["reason"], fb["step"]))
            bad = 1
            continue
        d = compare_item(fb["out"])
        if d:
            print("differs %s: %s" % (fb["name"], d))
            bad = 1
        else:
            print("equal   %s" % fb["name"])
    return bad


def main(argv):
    if len(argv) == 3 and argv[0] == "run":
        return cmd_run(argv[1], argv[2])
    if len(argv) == 3 and argv[0] == "report":
        return cmd_report(argv[1], argv[2])
    if len(argv) == 2 and argv[0] == "recheck":
        return cmd_recheck(argv[1])
    sys.stderr.write(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
