#!/usr/bin/env python3
"""
gen-probes.py - write the monitor-call test probes of docs/plan-moncall-tests.md from two
sources:

  the calling part  from the `calling:` block of the call's YAML in ndmonlib
                    (external/ndmonlib/metadata/calls/<n>B_<Name>.yaml): which parameters the
                    call takes, where each CPU puts them and how the call returns;
  the test cases    from tests/moncall/cases/M<n>.cases, written by hand.

For each cases file it writes:

  tests/moncall/nd500/M<n>.PLNC   PLANC-500 probe (lane 2 ND-500, lane 3a nd500x, lane 4 the PC)
  tests/moncall/nd100/M<n>.MAC    MAC probe (lane 2 ND-100, later lane 3b)

The YAML is read with the helpers of ndmonlib's own generator (tools/gen_mon_calling.py: its
error type and its register names), so the two read the block the same way. As there, only the
forms below are known; anything else stops this program with the file and the field named:

  nd500 params: pass address, kind int32 (an INTEGER of the probe); io I, O or IO
  nd500 return: form k_flag
  nd500 result: one, reg W1, when success: passed as one more INTEGER after the call's own
                parameters, where #MON_P stores W1 (see gen_nd500)
  nd100 params: loc reg, kind int16, one register of A D T X; or loc list, kind int16, with
                list_reg one of A D T X: the register holds the address of a list of addresses,
                one per parameter, each pointing to a word with the value (the MAC example's
                PAR, DEVNO form)
  nd100 return: form skip_on_ok, none or no_return (the probe has both return paths either way, so it
                shows whether the call skips)

An ND-500 output parameter (io O or IO) is set to the case's value before the call, and printed
after it on both returns, so a value the call did not write shows as the value it was given.
A value written with a T in front (T123456B) marks the output as machine-dependent
(docs/plan-moncall-tests.md section 4.2): the probe prints T when the call changed it and the
octal value when it did not, so whether it was written is still compared.

Every case prints one result line (docs/plan-moncall-tests.md section 4.1), after CR LF:

  ND-500:  <case> <R|N> <ErrCode in octal> [<each output parameter in octal>]
                                                   R = error return (K set), N = normal
  ND-100:  <case> <N|S> <A> <D> <T> <X>            N = back at P+1, S = skipped; octal
  then CR LF. What the call itself printed comes before the line.

Usage:  gen-probes.py            write the probes
        gen-probes.py --check    exit 1 when a probe on disk differs from what would be written
"""

import glob
import os
import re
import sys

import yaml

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NDMON = os.path.join(REPO, "external", "ndmonlib")
CALLS = os.path.join(NDMON, "metadata", "calls")
CASES = os.path.join(REPO, "tests", "moncall", "cases")
OUT500 = os.path.join(REPO, "tests", "moncall", "nd500")
OUT100 = os.path.join(REPO, "tests", "moncall", "nd100")

sys.path.insert(0, os.path.join(NDMON, "tools"))
import gen_mon_calling as ndgen  # noqa: E402  (ndmonlib's generator: GenError, need, REGS)

need = ndgen.need
GenError = ndgen.GenError


def parse_value(text, where):
    if text.startswith("T"):
        return ("T", parse_value(text[1:], where))
    m = re.fullmatch(r"(-?)([0-7]+)B", text)
    if m:
        v = int(m.group(2), 8)
        return -v if m.group(1) else v
    need(re.fullmatch(r"-?[0-9]+", text), where, f"value {text!r} is neither decimal nor octal with B")
    return int(text)


def load_cases(path, nparams):
    cases = []
    for lineno, raw in enumerate(open(path, encoding="utf-8"), 1):
        text, _, note = raw.partition("#")
        f = text.split()
        if not f:
            continue
        where = f"{os.path.relpath(path, REPO)}:{lineno}"
        need(len(f) == 2 + nparams, where, f"{len(f) - 2} values, the call takes {nparams}")
        need(f[0].isdigit() and 1 <= int(f[0]) <= 99, where, f"case number {f[0]}")
        need(f[1] in ("both", "500", "100"), where, f"CPUs {f[1]!r}")
        need(all(c["num"] != int(f[0]) for c in cases), where, f"case {f[0]} twice")
        cases.append({"num": int(f[0]), "cpus": f[1], "vals": [parse_value(v, where) for v in f[2:]],
                      "note": note.strip()})
    return cases


def load_call(octal):
    paths = glob.glob(os.path.join(CALLS, f"{octal}B_*.yaml"))
    need(len(paths) == 1, f"metadata/calls/{octal}B_*.yaml", f"{len(paths)} files")
    data = yaml.safe_load(open(paths[0], encoding="utf-8"))
    where = os.path.relpath(paths[0], REPO)
    need("calling" in data, where, "no calling: block")
    return where, data


def plain(v):
    return v[1] if isinstance(v, tuple) else v


def plnc_octal(v):
    v = plain(v)
    return f"-{(-v):o}B" if v < 0 else f"{v:o}B"


def gen_nd500(octal, where, data, cases):
    blk = data["calling"].get("nd500")
    need(blk and blk.get("available", True), where, "calling.nd500 not available")
    params = sorted(blk["params"], key=lambda p: p["index"])
    names = [p["name"] for p in data["parameters"]]
    for i, p in enumerate(params):
        w = f"{where} calling.nd500.params[{i}]"
        need(p["index"] == i, w, "index out of order")
        need(p.get("pass") == "address" and p.get("kind") == "int32", w,
             f"form pass {p.get('pass')} kind {p.get('kind')} is not known to gen-probes.py")
        need(p.get("io", "I") in ("I", "O", "IO"), w, f"io {p.get('io')} is not known to gen-probes.py")
        need(p["name"] == names[i], w, f"{p['name']} is not parameter {i} ({names[i]})")
    need(blk["return"].get("form") == "k_flag", f"{where} calling.nd500.return", "form is not k_flag")
    n = len(params)
    outs = [i for i, p in enumerate(params) if p.get("io", "I") in ("O", "IO")]
    # A result in W1 (calling.nd500.result, reg W1, when success): a PLANC-500 program gets it
    # in the argument after the call's own ones. #MON_P (MON-CALL-LIB-A00) passes the monitor
    # only the call's own arguments; when bit 3 of the call's byte in its table at data 73CH
    # is set it stores W1 into the next argument on the normal return, and on an error return
    # (K set) it stores nothing (MP 0B9A-0BB5, written out in runtime/planc_mon_ndmon.c,
    # monp_inner). So the probe passes one more INTEGER, set to the case value before the
    # call, and prints it as an output parameter.
    for j, r in enumerate(blk.get("result") or []):
        w = f"{where} calling.nd500.result[{j}]"
        need(j == 0 and r.get("reg") == "W1" and r.get("when") == "success", w,
             f"result reg {r.get('reg')} when {r.get('when')} is not known to gen-probes.py")
        need(len(names) > n and r["name"] == names[n], w,
             f"{r['name']} is not parameter {n}, the one after the call's own")
        params.append({"name": r["name"], "index": n, "io": "O"})
        outs.append(n)
        n += 1
    ps = ", ".join(f"p{i}" for i in range(n))
    vs = ", ".join(f"v{i}" for i in range(n))
    L = []
    L.append(f"MODULE m{octal.lower()}")
    L.append(f"% GENERATED by tools/moncall/gen-probes.py - do not edit. {octal}B {data['name']}:")
    L.append(f"% the call from the calling: block of {os.path.relpath(where, 'external/ndmonlib')}")
    L.append(f"% (ndmonlib), the cases from tests/moncall/cases/M{octal}.cases.")
    L.append("% Each case prints CR LF, then: <case> <R|N> <ErrCode in octal>, then CR LF;")
    L.append("% R = the error return (K set, caught by ON ROUTINEERROR), N = the normal return.")
    if outs:
        L.append("% Then each output parameter in octal, as the call left it (set to the case value before).")
    L.append("INTEGER ARRAY : stack(0:400)")
    L.append("INTEGER : " + ", ".join(["mr", "mec"] + [f"o{i}" for i in outs]
                                     + [f"s{i}" for i in outs] + [f"t{i}" for i in outs]))
    L.append("BYTES : crlf(0:1)")
    L.append("% ---- the call (generated from calling.nd500) ----")
    # a routine with no parameters is written with no list and called by its name alone
    # (the form of tests/oracle/be/AD02.PLNC, ROUTINE VOID,VOID : loc)
    if n:
        L.append(f"ROUTINE VOID,VOID ({', '.join(['INTEGER'] * n)}) : mcall({ps})")
        L.append(f"  INTEGER : {vs}")
    else:
        L.append("ROUTINE VOID,VOID : mcall")
    L.append("  ON ROUTINEERROR DO")
    L.append("    1 =: mr")
    L.append("    ERRCODE =: mec")
    for i in outs:
        L.append(f"    v{i} =: o{i}")
    L.append("  ENDON")
    for i, p in enumerate(params):
        L.append(f"  p{i} =: v{i}   % {p['name']}")
    for i in outs:
        L.append(f"  p{i} =: s{i}")
    L.append("  0 =: mr")
    L.append("  0 =: mec")
    L.append(f"  MONITOR_CALL({octal}B{', ' if n else ''}{vs})")
    for i in outs:
        L.append(f"  v{i} =: o{i}")
    L.append("ENDROUTINE")
    L.append("% ---- the result line ----")
    L.append("ROUTINE VOID,VOID (INTEGER) : rep(c)")
    L.append("  OUTPUT(1,'A2',crlf)")
    L.append("  OUTPUT(1,'I1',c / 10)")
    L.append("  OUTPUT(1,'I1',c - c / 10 * 10)")
    L.append("  IF mr = 1 THEN")
    L.append("    OUTPUT(1,'A2',' R')")
    L.append("  ELSE")
    L.append("    OUTPUT(1,'A2',' N')")
    L.append("  ENDIF")
    L.append("  OUTPUT(1,'A1',' ')")
    L.append("  OUTPUT(1,'O6',mec)")
    for i in outs:
        L.append("  OUTPUT(1,'A1',' ')")
        L.append(f"  IF t{i} = 1 THEN")
        L.append(f"    IF o{i} = s{i} THEN")
        L.append(f"      OUTPUT(1,'O11',o{i})")
        L.append("    ELSE")
        L.append("      OUTPUT(1,'A1','T')")
        L.append("    ENDIF")
        L.append("  ELSE")
        L.append(f"    OUTPUT(1,'O11',o{i})")
        L.append("  ENDIF")
    L.append("  OUTPUT(1,'A2',crlf)")
    L.append("ENDROUTINE")
    L.append("PROGRAM : main")
    L.append("INISTACK stack")
    L.append("13 =: crlf(0)")
    L.append("10 =: crlf(1)")
    for c in cases:
        if c["cpus"] == "100":
            continue
        L.append(f"% case {c['num']:02d}: {c['note']}")
        for i in outs:
            L.append(f"{1 if isinstance(c['vals'][i], tuple) else 0} =: t{i}")
        L.append(f"mcall({', '.join(plnc_octal(v) for v in c['vals'])})" if n else "mcall")
        L.append(f"rep({c['num']})")
    L.append("MONITOR_CALL(0B)")
    L.append("ENDROUTINE")
    L.append("ENDMODULE")
    return "\n".join(L) + "\n"


# The subroutines of tools/image/nd100-probes/MONP1.MAC (SVN, SVS, NL, POCT, OUT), with REP
# printing the common result line. After the MON: JPL I (SVN at P+1 and JPL I (SVS at P+2; SVN
# returns past the SVS call. Both keep A, D, T, X as SINTRAN gave them back.
MAC_SUBS = """\
START,  JMP     C00
%
% ---- subroutines and their cells -------------------------------------------------------
SVN,    STD     RA
        STT     RT
        STX     RX
        COPY    SL DA
        AAA     1
        STA     RET
        SAA     116
        STA     RW
        JMP I   RET
SVS,    STD     RA
        STT     RT
        STX     RX
        COPY    SL DA
        STA     RET
        SAA     123
        STA     RW
        JMP I   RET
% REP: RC1 = first digit of the case, A = second digit. Prints CR LF, the case, N or S and
% A D T X in octal, then CR LF.
REP,    STA     RCH
        COPY    SL DA
        STA     RRET
        JPL     NL
        LDA     RC1
        JPL     OUT
        LDA     RCH
        JPL     OUT
        SAA     40
        JPL     OUT
        LDA     RW
        JPL     OUT
        SAA     40
        JPL     OUT
        LDA     RA
        JPL     POCT
        SAA     40
        JPL     OUT
        LDA     RD
        JPL     POCT
        SAA     40
        JPL     OUT
        LDA     RT
        JPL     POCT
        SAA     40
        JPL     OUT
        LDA     RX
        JPL     POCT
        JPL     NL
        JMP I   RRET
% NL: CR LF
NL,     COPY    SL DA
        STA     NRET
        SAA     15
        JPL     OUT
        SAA     12
        JPL     OUT
        JMP I   NRET
% POCT: A in six octal digits
POCT,   STA     PV
        COPY    SL DA
        STA     PRET
        LDA     PV
        SHA     ROT 1
        STA     PV
        AND     (1
        AAA     60
        JPL     OUT
        SAA     -5
        STA     PCN
PL,     LDA     PV
        SHA     ROT 3
        STA     PV
        AND     (7
        AAA     60
        JPL     OUT
        MIN     PCN
        JMP     PL
        JMP I   PRET
% OUT: A to the own terminal with 2B. Either return goes on to EXIT.
OUT,    SAT     1
        MON     2
        JMP     *+1
        EXIT
RA,     0
RD,     0
RT,     0
RX,     0
RW,     0
RET,    0
RCH,    0
RC1,    0
RRET,   0
NRET,   0
PV,     0
PRET,   0
PCN,    0
)FILL
"""


def gen_nd100(octal, where, data, cases):
    blk = data["calling"].get("nd100")
    need(blk and blk.get("available", True), where, "calling.nd100 not available")
    need(int(octal, 8) < 0o400, where, "MON numbers from 400B have no ND-100 form")
    list_reg = blk.get("list_reg")
    need(list_reg in (None, "A", "D", "T", "X"), f"{where} calling.nd100", f"list_reg {list_reg} is not known to gen-probes.py")
    names = [p["name"] for p in data["parameters"]]
    loads = []
    lst = []
    for i, p in enumerate(blk["params"]):
        w = f"{where} calling.nd100.params[{i}]"
        need(p["name"] in names, w, f"{p['name']} is not in parameters:")
        if p.get("loc") == "list":
            need(list_reg and p.get("kind") == "int16", w, f"loc list kind {p.get('kind')} is not known to gen-probes.py")
            need(p.get("index") == len(lst), w, "list index out of order")
            lst.append((names.index(p["name"]), p["name"]))
            continue
        need(p.get("loc") == "reg" and p.get("kind") == "int16" and len(p.get("regs", [])) == 1, w,
             f"form loc {p.get('loc')} kind {p.get('kind')} is not known to gen-probes.py")
        reg = p["regs"][0]
        need(reg in ("A", "D", "T", "X"), w, f"register {reg} is not known to gen-probes.py")
        need(reg != list_reg, w, f"register {reg} is also the list register")
        loads.append((names.index(p["name"]), reg, p["name"]))
    need(not list_reg or lst, f"{where} calling.nd100", "list_reg with no loc: list parameter")
    need(blk["return"].get("form") in ("skip_on_ok", "none", "no_return"), f"{where} calling.nd100.return",
         f"form {blk['return'].get('form')} is not known to gen-probes.py")
    run = [c for c in cases if c["cpus"] != "500"]
    L = []
    L.append(f"% GENERATED by tools/moncall/gen-probes.py - do not edit. {octal}B {data['name']}:")
    L.append(f"% the call from the calling: block of {os.path.relpath(where, 'external/ndmonlib')}")
    L.append(f"% (ndmonlib), the cases from tests/moncall/cases/M{octal}.cases.")
    L.append("% Each case prints CR LF, then: <case> <N|S> <A> <D> <T> <X> (octal), then CR LF;")
    L.append("% N = back at P+1 (the error return), S = the instruction after MON skipped.")
    out = "\n".join(L) + "\n" + MAC_SUBS
    for k, c in enumerate(run):
        label = f"C{k:02d}"
        nxt = f"C{k + 1:02d}" if k + 1 < len(run) else "CEND"
        out += f"% ---- case {c['num']:02d}: {c['note']}\n"
        first = True
        for idx, reg, name in loads:
            v = c["vals"][idx]
            need(not isinstance(v, tuple), f"M{octal}.cases case {c['num']}", f"{name}: T is for ND-500 outputs only")
            need(-0o100000 <= v <= 0o177777, f"M{octal}.cases case {c['num']}", f"{name} {v} is not 16 bits")
            lab = f"{label}," if first else ""
            out += f"{lab:<8}LD{reg}     ({v & 0o177777:o}\n"
            first = False
        if lst:
            lab = f"{label}," if first else ""
            out += f"{lab:<8}LD{list_reg}     (P{k:02d}\n"
            first = False
        lab = "" if not first else f"{label},"
        out += f"{lab:<8}MON     {int(octal, 8):o}\n"
        out += "        JPL I   (SVN\n"
        out += "        JPL I   (SVS\n"
        out += f"        SAA     {0o60 + c['num'] // 10:o}\n"
        out += "        STA I   (RC1\n"
        out += f"        SAA     {0o60 + c['num'] % 10:o}\n"
        out += "        JPL I   (REP\n"
        out += f"        JMP     {nxt}\n"
        if lst:
            out += f"% the parameter list of case {c['num']:02d}: one address per parameter\n"
            for j, (idx, name) in enumerate(lst):
                lab = f"P{k:02d}," if j == 0 else ""
                out += f"{lab:<8}V{k:02d}{j}\n"
            for j, (idx, name) in enumerate(lst):
                v = c["vals"][idx]
                need(not isinstance(v, tuple), f"M{octal}.cases case {c['num']}", f"{name}: T is for ND-500 outputs only")
                need(-0o100000 <= v <= 0o177777, f"M{octal}.cases case {c['num']}", f"{name} {v} is not 16 bits")
                out += f"{'V%02d%d,' % (k, j):<8}{v & 0o177777:o}          % {name}\n"
        out += ")FILL\n"
    out += "CEND,   MON     0\n"
    return out


def main():
    check = "--check" in sys.argv[1:]
    differ = 0
    try:
        for path in sorted(glob.glob(os.path.join(CASES, "M*.cases"))):
            octal = re.fullmatch(r"M([0-7]+)\.cases", os.path.basename(path)).group(1)
            where, data = load_call(octal)
            cases = load_cases(path, len(data["parameters"]))
            outs = []
            if data["calling"].get("nd500"):
                outs.append((os.path.join(OUT500, f"M{octal}.PLNC"), gen_nd500(octal, where, data, cases)))
            if data["calling"].get("nd100"):
                outs.append((os.path.join(OUT100, f"M{octal}.MAC"), gen_nd100(octal, where, data, cases)))
            for p, text in outs:
                if check:
                    same = os.path.exists(p) and open(p, encoding="utf-8", newline="").read() == text
                    if not same:
                        print(f"differs: {os.path.relpath(p, REPO)}")
                        differ = 1
                else:
                    os.makedirs(os.path.dirname(p), exist_ok=True)
                    open(p, "w", encoding="utf-8", newline="\n").write(text)
                    print(f"wrote {os.path.relpath(p, REPO)}")
    except GenError as e:
        print(f"gen-probes: {e}", file=sys.stderr)
        return 2
    if check:
        print("probes are up to date" if not differ else "probes DIFFER - run tools/moncall/gen-probes.py")
    return differ


if __name__ == "__main__":
    sys.exit(main())
