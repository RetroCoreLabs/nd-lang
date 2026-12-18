#!/usr/bin/env python3
"""mon_usage.py - rank the SINTRAN III monitor calls the programs we test really use.

Two counts, kept apart:

1. STATIC: every :PROG, :BPUN and :DOM under a SINTRAN root (read only).
   - ND-100 (:PROG, :BPUN): the program words are cut out of the file and given to
     nd100-dis (nd100-tools); every line it prints as "MON n" is a site.
       :PROG  header 8 big-endian words; bank 1 from byte 0x200, words (w3 - w2 + 1);
              bank 2 from byte 0x20200 when w4 != 177777B, words (w5 - w4 + 1); the debug
              part (w6..w7, byte 0x40000) is NOT scanned (NDInsight
              SINTRAN/File-Formats/prog-fileformat.md sections 1 and 2).
       :BPUN  bytes up to the first '!' (bit 7 off) are the text part; then address, count
              (0 = 65536 words), the words, the sum - all big-endian (ndmonlib
              src/support/mon_binary.c binary_read_host, src/support/mon_rt_loader.c load_bpun).
     nd100-dis reads a raw file as LITTLE-endian words (its nd100-dis.c header comment;
     checked 2026-12-17 with crafted words), so the words are written swapped for it.
     MON is 153000B + n (n 0..377B): checked 2026-12-17 with nd100-dis on 153001B, 153000B,
     153377B, 153103B (MON 1, MON 0, MON 377, MON 103) and 153400B (not a MON).
   - ND-500 (:DOM): nd500-dis (pcc-nd500) on the file; every "call $...F80000XX" is a CALLG
     to segment 31, XX hex = the call number (ndmonlib skill; nd500-dis itself annotates
     these lines "; MON nB NAME"). Only the program part of each segment is disassembled
     (nd500-dis does not disassemble data parts); segments the domain takes from other files
     ("LINKED - external") are not in the file and not scanned.
   BOTH disassemblers sweep the words in a line from the start: they cannot tell code from
   data. A data word that happens to look like a MON (or a byte run that decodes as
   call $F80000XX) is counted as a site. The static count is therefore an UPPER bound for
   ND-100 and may also be off either way for ND-500 (a sweep that falls out of step after data
   can miss real calls). The run-time count has no such fault.

2. RUN TIME: sintranx's monitor-call logs (--mon-log), one file per program run, header
   "program <host path>", one entry "#k ND-100|ND-500 MON nB Name" per call. Forms:
     1B, 2B   ND-100: the device number in T;      ND-500: the first argument word read
     200B     ND-100: the XMSG function number in T
     70B      the first word of the command text (both machines, from the "read" lines)
   Other calls are counted without a form.

Use (WSL):
  python3 tools/mon-usage/mon_usage.py --root ~/sintranx-test/root \
     --logs ~/ts16-work/mon-logs --since '2026-12-14 10:00' \
     --ndmonlib ~/repos/ndmonlib --out docs/measurements/mon-usage-ranking-2026-12-17.md
Tools: --nd100-dis (default ~/repos/nd100-tools/nd100-dis/nd100-dis), --nd500-dis (default
nd500-dis on PATH). A tool that is missing stops the script by name; nothing is guessed.
"""
import argparse
import datetime
import glob
import json
import os
import re
import subprocess
import sys
import tempfile

HOME = os.path.expanduser("~")


def tilde(p):
    """A path as it may be written into a repository file: the home folder as ~."""
    p = os.path.abspath(p)
    return "~" + p[len(HOME):] if p == HOME or p.startswith(HOME + os.sep) else p


def be_words(b):
    return [(b[i] << 8) | b[i + 1] for i in range(0, len(b) - 1, 2)]


# ---------------------------------------------------------------- static, ND-100

def prog_regions(data):
    """The program words of a :PROG, and notes on what was not as expected."""
    notes = []
    if len(data) < 16:
        return [], ["shorter than its header"]
    h = be_words(data[:16])
    words = []
    first, last = h[2], h[3]
    n = last - first + 1
    if n <= 0:
        notes.append("bank 1 bounds %oB..%oB give no words" % (first, last))
    else:
        part = data[0x200:0x200 + 2 * n]
        if len(part) < 2 * n:
            notes.append("bank 1 cut short: %d of %d words in the file" % (len(part) // 2, n))
        words += be_words(part)
    if h[4] != 0o177777:
        n2 = h[5] - h[4] + 1
        if n2 > 0:
            part = data[0x20200:0x20200 + 2 * n2]
            if len(part) < 2 * n2:
                notes.append("bank 2 cut short: %d of %d words" % (len(part) // 2, n2))
            words += be_words(part)
    return words, notes


def bpun_regions(data):
    i = 0
    while i < len(data) and (data[i] & 0o177) != ord('!'):
        i += 1
    if i + 5 > len(data):
        return [], ["no '!' or no block header"]
    count = (data[i + 3] << 8) | data[i + 4]
    words = count if count else 65536
    body = data[i + 5:i + 5 + 2 * words]
    notes = []
    if len(body) < 2 * words:
        notes.append("block cut short: %d of %d words" % (len(body) // 2, words))
    return be_words(body), notes


MON100 = re.compile(r"^\s*[0-7]+\s+[0-7]+\s+MON\s+([0-7]+)\b")


def nd100_sites(words, tool):
    """MON sites as nd100-dis prints them, cross-checked against the 153000B mask."""
    if not words:
        return {}
    raw = bytearray()
    for w in words:
        raw.append(w & 0xFF)
        raw.append(w >> 8)
    fd, path = tempfile.mkstemp(prefix="mu-", suffix=".bin")
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(raw)
        out = subprocess.run([tool, "-a", path], capture_output=True, text=True,
                             errors="replace", check=True).stdout
    finally:
        os.unlink(path)
    sites = {}
    for line in out.splitlines():
        m = MON100.match(line)
        if m:
            n = int(m.group(1), 8)
            sites[n] = sites.get(n, 0) + 1
    mask = {}
    for w in words:
        if (w & 0o177400) == 0o153000:
            mask[w & 0o377] = mask.get(w & 0o377, 0) + 1
    if mask != sites:
        raise SystemExit("nd100-dis and the 153000B mask disagree - stop, look at it by hand")
    return sites


# ---------------------------------------------------------------- static, ND-500

CALL500 = re.compile(r"^\s*(?:[0-9A-Fa-f]+:\s*(?:[0-9A-Fa-f]{2}\s+)*)?call\s+\$0x(?:FFFFFFFF)?F8000([0-9A-Fa-f]{3})\b")


def nd500_sites(path, tool):
    out = subprocess.run([tool, "-noansi", path], capture_output=True, text=True,
                         errors="replace").stdout
    sites = {}
    external = 0
    for line in out.splitlines():
        if "LINKED - external" in line:
            external += 1
        m = CALL500.match(line)
        if m:
            n = int(m.group(1), 16)
            sites[n] = sites.get(n, 0) + 1
    notes = []
    if external:
        notes.append("%d segment(s) linked from other files, not scanned" % external)
    return sites, notes


def static_scan(root, t100, t500):
    progs = {}   # key -> (machine, sites, notes)
    for path in sorted(glob.glob(os.path.join(root, "*", "*"))):
        base = os.path.basename(path)
        if "." not in base or not os.path.isfile(path):
            continue
        name, typ = base.rsplit(".", 1)
        typ = typ.upper()
        if typ not in ("PROG", "BPUN", "DOM"):
            continue
        key = "%s/%s:%s" % (os.path.basename(os.path.dirname(path)), name, typ)
        if typ == "DOM":
            sites, notes = nd500_sites(path, t500)
            progs[key] = ("ND-500", sites, notes)
        else:
            with open(path, "rb") as f:
                data = f.read()
            words, notes = prog_regions(data) if typ == "PROG" else bpun_regions(data)
            progs[key] = ("ND-100", nd100_sites(words, t100), notes)
    return progs


# ---------------------------------------------------------------- run time

ENTRY = re.compile(r"^#\d+ (ND-100|ND-500) MON ([0-7]+)B (\S+)")
REG = re.compile(r"\b([ADTXLB])=([0-7]+)B")
READ = re.compile(r"^  read\s+([0-7]+)B(?:\.\.[0-7]+B, \d+ words)?: ((?:[0-7]+B ?)+)")


def text_of(reads, start):
    """The bytes of the words read, from address `start` on, until a gap."""
    mem = {}
    # ND-100 addresses count 16-bit words (step 1, 2 bytes); ND-500 addresses count bytes
    # (step 4, 4 bytes a word).
    for addr, ws, nbytes in reads:
        step = 1 if nbytes == 2 else 4
        for k, w in enumerate(ws):
            mem[addr + k * step] = (w, nbytes, step)
    out = []
    a = start
    while a in mem and len(out) < 40:
        w, nbytes, step = mem[a]
        for s in range(nbytes - 1, -1, -1):
            out.append((w >> (8 * s)) & 0x7F)
        a += step
    return bytes(out).decode("ascii", "replace")


def form_of(machine, num, regs, reads):
    if num in (0o1, 0o2):
        if machine == "ND-100":
            return "device %oB" % int(regs["T"], 8) if "T" in regs else None
        if reads:
            return "device %oB" % reads[0][1][0]
        return None
    if num == 0o200 and machine == "ND-100" and "T" in regs:
        return "function %oB" % int(regs["T"], 8)
    if num == 0o70 and reads:
        start = int(regs["A"], 8) if machine == "ND-100" and "A" in regs else reads[0][0]
        t = text_of(reads, start).strip(" \x00")
        word = re.split(r"[ ,'\r\n\x00]", t, maxsplit=1)[0].upper()
        return "command %s" % (word or "(empty)")
    return None


def parse_log(path, dyn, forms):
    prog = None
    cur = None   # [machine, num, regs, reads, return text]
    tail = []    # the last 4 calls: (num, form, return text)

    def flush():
        if cur is None:
            return
        machine, num, regs, reads, ret = cur
        d = dyn.setdefault(num, {})
        d[prog] = d.get(prog, 0) + 1
        f = form_of(machine, num, regs, reads)
        if f:
            fk = (num, f)
            e = forms.setdefault(fk, {})
            e[prog] = e.get(prog, 0) + 1
        tail.append((num, f, ret))
        del tail[:-4]

    with open(path, "r", errors="replace") as fh:
        for line in fh:
            if prog is None and line.startswith("program "):
                p = line.split(None, 1)[1].strip()
                name = os.path.basename(p)
                if "." in name:
                    n, t = name.rsplit(".", 1)
                    name = "%s:%s" % (n, t.upper())
                prog = "%s/%s" % (os.path.basename(os.path.dirname(p)), name)
                continue
            m = ENTRY.match(line)
            if m:
                flush()
                cur = [m.group(1), int(m.group(2), 8), {}, [], ""]
                continue
            if cur is None:
                continue
            if line.startswith("  return"):
                cur[4] = line[len("  return"):].strip()
            elif line.startswith("  in "):
                cur[2].update(dict(REG.findall(line)))
            elif line.startswith("  read"):
                r = READ.match(line)
                if r:
                    ws = [int(x[:-1], 8) for x in r.group(2).split()]
                    width = 2 if cur[0] == "ND-100" else 4
                    cur[3].append((int(r.group(1), 8), ws, width))
        flush()
    return prog, tail


def runtime_scan(logdir, since, until):
    dyn, forms, used, skipped = {}, {}, [], 0
    for path in sorted(glob.glob(os.path.join(logdir, "**", "*.LOG"), recursive=True)):
        mt = datetime.datetime.fromtimestamp(os.path.getmtime(path))
        if (since and mt < since) or (until and mt > until):
            skipped += 1
            continue
        prog, tail = parse_log(path, dyn, forms)
        used.append((path, prog, tail))
    return dyn, forms, used, skipped


# ---------------------------------------------------------------- ndmonlib

def ndmonlib_info(d):
    status, names, lane2 = {}, {}, {}
    with open(os.path.join(d, "metadata", "mon_status.json")) as f:
        js = json.load(f)
    for h in js["handlers"]:
        n = int(h["octal"].rstrip("B"), 8)
        status[n] = h["status"]
        names[n] = "%s %s" % (h.get("short_name") or "", h.get("long_name") or "")
    for y in glob.glob(os.path.join(d, "metadata", "calls", "*B_*.yaml")):
        n = int(os.path.basename(y).split("B_", 1)[0], 8)
        with open(y, errors="replace") as f:
            t = f.read().lower()
        lane2[n] = ("lane 2" in t) or ("lane2" in t) or ("lane-2" in t)
        if n not in names:
            names[n] = os.path.basename(y).split("B_", 1)[1][:-5]
    return status, names, lane2, js.get("generated", "?")


# ---------------------------------------------------------------- Phase 2 work list

def short(t, n=90):
    t = " ".join(t.split())
    return t if len(t) <= n else t[:n - 3] + "..."


def why_probe(ret, loop):
    """What evidence the entry needs next, from the answer the log gives (a fixed rule, not a judgement)."""
    r = ret.lower()
    if loop:
        return "none for the call itself: the loop is the program's own (see the 27B/323B note)"
    if "not built" in r:
        return "lane-2 probe of this form, then the missing part"
    if "user break" in r:
        return "the row was stopped by the runner's ESCAPE here: lane-2 run of the row to see what comes next"
    if "waits" in r:
        return "the program waits here: lane-2 run of the row with the same input"
    if "program ends" in r or "terminates" in r:
        return "lane-2 probe: does real SINTRAN end the program at this call with these arguments"
    if "error" in r:
        return "lane-2 probe: is this error number the real answer"
    return "lane-2 probe of the answer: the program stops right after an ok answer"


LOOP_NOTE = (
    "**The 27B/323B loop (read 2026-12-17 in round 16's logs).** The 2.48 million 27B and 323B calls come from 51 logs "
    "that each hold more than 1000 of them (the most: PLANC-100-B-I01 466 122, IR-DB-SW-G03 457 085, SSY-PSHA-A05 "
    "444 516, DRAW2-B04, DRAW3-B04, NCALC-S2-SW-D03, TF-UTIL-N09, SSY-SECO-A05, PG-BATCH-2-K66, OR-JULIE-C00). In "
    "IR-DB-SW-G03 the loop is the whole log from call 1: 27B GetRTDescr returning to 46B with A=3 (it reads 3B=5B, "
    "5B=0, 4B=26B); ndmonlib answers A=0 and writes 0, 0 to 52B-53B; then 323B SegmentOverlay "
    "returning to 304B with A=3 (list words at 3B-10B point to 20B=0, 21B=0, 22B=66B, 23B=100B, 24B=0, then 11B, 1B); "
    "ndmonlib answers P+1, ok with A=3; and 27B again, until the runner ends the row. MON 33B and 34B are not in these "
    "logs (round 16's nd100x answered them outside ndmonlib; lane C round 14 section 3 changed that later). "
    "Lane 2 runs the same loop: lane C rounds 13 to 15 traced it there (34B at 13B, 33B at 15B, 27B at 46B, 323B at 304B "
    "back A=3, 27B back A=0, as sintranx answers; `lane-c-round13-2026-12-14.md`, `lane-c-round15-2026-12-14.md`; "
    "`core-round31-2026-12-14.md` compared IR-EDIT-SW-G03 on both: the same loop). Round 12's reading that the loop is ours "
    "(`test-system-layout-2026-12-13.md`, OEC-EDIT-A00) came before those traces. So the traced rows print nothing on both "
    "lanes (not all 49 rows here were traced on lane 2); this IS the \"22 rows where lane 2 holds ESCAPE\" item: lane C round 15 found 19 of those 22 in this loop "
    "(the other 3: UE-LOGIN-NO-B00, TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C, are not). The open point is only ESCAPE timing "
    "(`escape-during-323b-loop-lane2-2026-12-12.md`, question 24 of the layout page): on lane 2 most of the loop's time is "
    "inside 323B, where ESCAPE is taken as a byte, while sintranx's 323B takes no time. What the program waits for in "
    "the loop is not read (NOT VALIDATED).")


def work_list(w, a, order, used, status, names, lane2):
    category, stoptext, monlog = {}, {}, {}
    for f in a.rows:
        for line in open(f, errors="replace"):
            c = line.rstrip("\n").split("\t")
            if len(c) >= 3:
                category[c[0]] = c[2]
    for f in a.stops:
        for line in open(f, errors="replace"):
            c = line.rstrip("\n").split("\t")
            if len(c) >= 4:
                stoptext[c[1]] = c[3]
    for f in a.results:
        with open(f) as fh:
            js = json.load(fh)
        for name, r in js.items():
            # first line: "<path> (the end of it)" in round 16's runner
            ml = (r.get("monlog") or "").split("\n", 1)[0].split(" (", 1)[0].strip()
            monlog[name] = os.path.basename(ml) if ml else ""
    by_base = {os.path.basename(p): (prog, tail) for p, prog, tail in used}
    rank = {n: i for i, n in enumerate(order, 1)}
    entries = {}   # (num, form) -> list of (row, result, return text)
    nolog = []
    for name in sorted(category):
        res = category[name]
        if res == "starts":
            continue
        base = monlog.get(name, "")
        if not base or base not in by_base or not by_base[base][1]:
            nolog.append("%s (%s)" % (name, res))
            continue
        tail = by_base[base][1]
        num, form, ret = tail[-1]
        if num == 0 and len(tail) >= 2:
            # the program ended itself with 0B LEAVE: what it reacted to is the call before
            num, form, ret = tail[-2]
            ret = "%s (then 0B LEAVE)" % ret
        nums = [t[0] for t in tail]
        # 27B and 323B, with 34B and 33B between them once nd100x logs those two (lane C round 14)
        loop = len(nums) >= 4 and set(nums) <= {0o27, 0o323, 0o33, 0o34} and {0o27, 0o323} <= set(nums)
        if loop:
            num, form = 0o323, "27B/323B loop"
        entries.setdefault((num, form or "-"), []).append((name, res, ret, loop))
    # the round in the heading comes from --run-name ("Round 21 (...)"); without one the heading names none
    rm = re.match(r"\s*[Rr]ound\s+(\d+)", a.run_name or "")
    w("## Phase 2 work list" + (" (round %s)" % rm.group(1) if rm else ""))
    w("")
    w("Made by the script from the round's rows: every row whose result is not \"starts\" is put under the LAST monitor "
      "call in its log (the call it stopped at, or the last one before it stopped); when that call is 0B LEAVE (the program "
      "ended itself) the call before it is used. A row whose last four calls are only 27B, 323B, 33B and 34B "
      "(with both 27B and 323B among them) is put under \"27B/323B loop\". \"Lane 2\": \"cited\" when the call's YAML names a lane-2 measurement "
      "(the forms it covered are not checked), else NOT VALIDATED. \"Next evidence\" is chosen by a fixed rule from the "
      "answer in the log. Rank = place in the ranked list above.")
    w("")
    w(LOOP_NOTE)
    w("")
    for title, lo, hi in (("Below 200B (MON lane 1)", 0, 0o200), ("200B and up (MON lane 2)", 0o200, 0o1000)):
        w("### %s" % title)
        w("")
        w("| Call | Form | Rank | Rows | ndmonlib | Lane 2 | Next evidence | Rows (result; answer or stop text) |")
        w("|---|---|---|---|---|---|---|---|")
        keys = [k for k in entries if lo <= k[0] < hi]
        keys.sort(key=lambda k: (-len(entries[k]), rank.get(k[0], 999), k))
        for k in keys:
            rows = entries[k]
            loop = rows[0][3]
            text = "; ".join("%s (%s; %s)" % (r[0], r[1], short(stoptext.get(r[0]) or r[2], 70)) for r in rows)
            w("| %oB %s | %s | %s | %d | %s | %s | %s | %s |" % (
                k[0], names.get(k[0], "").strip(), k[1], rank.get(k[0], "-"), len(rows),
                status.get(k[0], "not registered"), "cited" if lane2.get(k[0]) else "NOT VALIDATED",
                why_probe(rows[0][2], loop), text.replace("|", "/")))
        w("")
    top = [n for n in order[:40] if not any(k[0] == n for k in entries)]
    w("Top-40 calls with no row stopped at them: %s." % ", ".join("%oB" % n for n in top))
    w("")
    w("Rows not \"starts\" with no log in the window (not placed): %d. %s" % (len(nolog), ", ".join(nolog)))
    w("")


# ---------------------------------------------------------------- report

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--root", required=True)
    ap.add_argument("--logs", help="folder of sintranx --mon-log files (searched recursively)")
    ap.add_argument("--since", help="only logs written at or after 'YYYY-MM-DD HH:MM'")
    ap.add_argument("--until", help="only logs written at or before 'YYYY-MM-DD HH:MM'")
    ap.add_argument("--run-name", default="", help="what run the logs are from, for the page")
    ap.add_argument("--ndmonlib", required=True)
    ap.add_argument("--nd100-dis", default=os.path.join(HOME, "repos/nd100-tools/nd100-dis/nd100-dis"))
    ap.add_argument("--nd500-dis", default="nd500-dis")
    ap.add_argument("--out", required=True)
    ap.add_argument("--results", nargs="*", default=[],
                    help="the run's res-*.json files (row -> its monitor-call log, field monlog)")
    ap.add_argument("--rows", nargs="*", default=[],
                    help="the run's run-*.txt files: NAME<tab>USER<tab>result, one row a line")
    ap.add_argument("--stops", nargs="*", default=[],
                    help="the run's stop list(s): result<tab>NAME<tab>USER<tab>text")
    ap.add_argument("--checks", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "checks.md"),
                    help="hand-written checks of the work list rows, put in after the work list "
                         "(default: checks.md beside this script)")
    a = ap.parse_args()
    for t in (a.nd100_dis, a.nd500_dis):
        if subprocess.run(["sh", "-c", "command -v \"$0\"", t], capture_output=True).returncode:
            sys.exit("tool not found: %s" % t)

    progs = static_scan(a.root, a.nd100_dis, a.nd500_dis)
    since = datetime.datetime.strptime(a.since, "%Y-%m-%d %H:%M") if a.since else None
    until = datetime.datetime.strptime(a.until, "%Y-%m-%d %H:%M") if a.until else None
    dyn, forms, used, skipped = runtime_scan(a.logs, since, until) if a.logs else ({}, {}, [], 0)
    status, names, lane2, gen = ndmonlib_info(a.ndmonlib)

    calls = set(dyn)
    stat_sites, stat_progs = {}, {}
    for key, (mach, sites, notes) in progs.items():
        for n, c in sites.items():
            calls.add(n)
            stat_sites[n] = stat_sites.get(n, 0) + c
            stat_progs.setdefault(n, set()).add(key)

    def row(n):
        dp = dyn.get(n, {})
        allp = set(stat_progs.get(n, set())) | set(dp)
        return (len(allp), len(dp), sum(dp.values()), stat_sites.get(n, 0))

    # Run time first: it is the only count that proves a call is made. The static count
    # (which may hold data words) breaks ties.
    def rank(n):
        p, dp, dc, ss = row(n)
        return (-dp, -dc, -len(stat_progs.get(n, ())), -ss, n)
    order = sorted(calls, key=rank)
    L = []
    w = L.append
    w("# Which monitor calls the tested programs use (generated)")
    w("")
    w("Generated by `tools/mon-usage/mon_usage.py` on %s. Do not edit by hand: run the script again." % datetime.date.today())
    w("")
    w("## Inputs")
    w("")
    n100 = sum(1 for v in progs.values() if v[0] == "ND-100")
    w("- Static: %d files under `%s` (%d ND-100 :PROG/:BPUN with nd100-dis, %d ND-500 :DOM with nd500-dis)." %
      (len(progs), tilde(a.root), n100, len(progs) - n100))
    if a.logs:
        w("- Run time: %d monitor-call logs from `%s`%s%s; %d older or newer logs in the same folder left out. %s" %
          (len(used), tilde(a.logs), " written from %s" % a.since if a.since else "",
           " to %s" % a.until if a.until else "", skipped, a.run_name))
    else:
        w("- Run time: no logs given.")
    w("- ndmonlib status: `metadata/mon_status.json` generated %s. \"lane 2 in YAML\" = the call's YAML in ndmonlib "
      "`metadata/calls/` names lane 2 somewhere (a text search; it says a lane-2 measurement is cited, not which forms it covered)." % gen)
    w("")
    w("## What is not counted, and where the numbers may be wrong")
    w("")
    w("- Static sites are a sweep over every word of the program part, code and data alike: a data word "
      "153000B-153377B (ND-100) or a byte run that decodes as `call $F80000XX` (ND-500) counts as a site. "
      "The static numbers are not proof that the program calls it; the run-time column is.")
    w("- ND-100 :PROG debug parts and :BPUN text parts (the bootstrap) are not scanned.")
    w("- ND-500 segments linked from other files are not scanned (see the per-file notes).")
    w("- A MON reached only through a library or segment that is not in the program file (an RT common, a "
      "reentrant segment, a library loaded at run time) has no static site.")
    w("- Run time covers only what the logged runs reached: a program that stops early shows only its first calls. "
      "Rows of the run with no log are absent.")
    w("- Forms are read for 1B, 2B (device), 200B (XMSG function, ND-100) and 70B (command word) only.")
    w("")
    w("## Ranked list")
    w("")
    w("Order: programs calling it at run time, then calls at run time, then programs with a static site. \"Programs\" counts a program that has it in either count.")
    w("")
    w("| # | Call | Name | Programs | Programs at run time | Calls at run time | Static sites (programs) | ndmonlib | Lane 2 in YAML |")
    w("|---|---|---|---|---|---|---|---|---|")
    for i, n in enumerate(order, 1):
        p, dp, dc, ss = row(n)
        w("| %d | %oB | %s | %d | %d | %d | %d (%d) | %s | %s |" % (
            i, n, names.get(n, "(no YAML)").strip(), p, dp, dc, ss, len(stat_progs.get(n, ())),
            status.get(n, "not registered"), "yes" if lane2.get(n) else "no"))
    w("")
    w("## Forms seen at run time")
    w("")
    w("| Call | Form | Programs | Calls |")
    w("|---|---|---|---|")
    for (n, f), e in sorted(forms.items(), key=lambda kv: (kv[0][0], -len(kv[1]), -sum(kv[1].values()))):
        w("| %oB | %s | %d | %d |" % (n, f, len(e), sum(e.values())))
    w("")
    if a.results:
        work_list(w, a, order, used, status, names, lane2)
        # Checks of the work list rows written by hand (who read which logs, what was found). They live
        # in their own tracked file so that running this script again does not lose them; the file is
        # put in as it is, after the work list. No file (or --checks ''): nothing is put in.
        if a.checks and os.path.exists(a.checks):
            with open(a.checks, encoding="utf-8") as fh:
                for line in fh.read().rstrip("\n").split("\n"):
                    w(line)
            w("")
    w("## Programs per call (run time)")
    w("")
    for n in order:
        dp = dyn.get(n)
        if dp:
            w("- **%oB**: %s" % (n, ", ".join("%s (%d)" % (k, v) for k, v in sorted(dp.items(), key=lambda kv: -kv[1]))))
    w("")
    w("## Static scan, per file")
    w("")
    w("| File | Machine | MON sites | Different calls | Notes |")
    w("|---|---|---|---|---|")
    for key, (mach, sites, notes) in sorted(progs.items()):
        w("| %s | %s | %d | %d | %s |" % (key, mach, sum(sites.values()), len(sites), "; ".join(notes)))
    w("")
    with open(a.out, "w") as f:
        f.write("\n".join(L))
    print("wrote %s: %d calls, %d files, %d logs" % (a.out, len(order), len(progs), len(used)))


if __name__ == "__main__":
    main()
