#!/usr/bin/env python3
"""segment-walk.py - our own control-flow walk of one carved SINTRAN segment's words.

    python3 -I tools/npl/segment-walk.py --mac MAC --kb KB.json --carve VERSION_DIR --segment SEG
            --symbols SEG.symbols.txt [--entries SEG.json] [--physical physical-L07.txt] -o WALK.json
            [--not-reached SEG.npl --npl NPL --not-reached-out walk-not-reached.txt]

--not-reached: the whole text disk-reverse made (SEG.npl), compiled by our npl and assembled by our mac at the
segment's start; every word it writes as a number that the walk does not reach (class not reached) goes into the list,
one line per run of such words, with the piece's name (from --entries) and what stands in front of the run.

Every word of the segment is put in one class:
  code        reached as an instruction from an entry;
  data        read or written by a reached instruction (an operand, a pointer cell, the word a pointer cell names);
  both        reached as code AND read or written as data;
  not reached neither.

The instruction set is our mac's permanent symbol table (disk-reverse.py decode, which reads `mac --grammar`); no
opcode is typed here. What the walk does with each instruction (the same rules as the browser, src/sintran-browser
kb_flow.c, which are from nd100-dis decode.c and ND-06.014):
  JMP P-relative            the target only.
  JMP I P-relative          the word at P+d is a pointer cell (data); its value is the target when the cell holds a
                            value known from the words: it is inside the segment or the resident common code, it is
                            not 0, and no reached instruction writes the cell (a cell that is written is not followed).
  JPL (same addressing)     a call: the target is walked as an entry. The flow goes on at P+1 when the called code
                            can return to L (EXIT 146142, LEAVE, ELEAV, or a far jump to code that returns), at P+2
                            when it can return to L+1 (146542). When its returns are not known (a jump computed at
                            run time on its way), the flow does NOT go on: the words after the call stay not reached
                            and the call is listed under "open".
  JAP JAN JAZ JAF JPC JNC JXZ JXN (the jump8 class of the table)  P+d and P+1.
  SKP, BSKP, MIN            P+1 and P+2.
  EXIT, 146542, LEAVE, ELEAV a return.
  EXR                       P+1 (and P+2 when a value is a skip) when every value of the register is proved from
                            the words before it and is a bit operation or a skip (Walk.exr_next); else open.
  EXR (exr_flow)            also P+1 when the register's values are carried through a loop from the first word nothing
                            above falls into, and every value is a bit operation, a skip or TRA (resident ERRFATAL).
  POF, PON                  POF: the next word is fetched from physical memory at the same address (a space of its
                            own, PHYS + address, words from --physical); PON: back to the paged words.
  any other register operation into P, JMP/JPL with ,X or ,B: not followed, listed under "open".
  any other memory reference P-relative: the word at P+d is data (two words for LDD/STD, three for LDF/STF and the
                            floating instructions); with I, P+d is a pointer cell and the word(s) it names are data.
  a word decode cannot write as an instruction, or the word 000000: the path stops, listed under "stops".
Entries: every proved routine entry (--entries, disk-reverse's SEG.json: pieces of kind routine) and every address of
the segment's symbol list. A symbol-list address is a GUESS as an entry (it may be a data label): its walk is kept only
when it meets no stop, has no open path (every path ends in a return or in code already walked), and reaches no word
that the proved code or its own code reads or writes as data without reaching it as code; else the start is refused
by name with the reason. A symbol-list address inside a proved routine whose five words are that routine's FENTR
prologue (the same ASTCK and SPUSH cells; prologue_starts) is not a guess: it is an entry like the proved one.
"""
import argparse
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location("disk_reverse", os.path.join(HERE, "disk-reverse.py"))
dr = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(dr)

RET_L = 0o146142  # EXIT, COPY SL DP
RET_L1 = 0o146542  # RADD AD1 CLD SL DP: P := L + 1
RET_OTHER = (0o140136, 0o140137)  # LEAVE, ELEAV (kb_flow.c kb_classify)
WIDTH = {"LDD": 2, "STD": 2, "LDF": 3, "STF": 3, "FAD": 3, "FSB": 3, "FMU": 3, "FDV": 3}
ASSUMED = "call: its return is not shown; the flow goes on at P+1 (the browser's rule)"
STORES = ("STZ", "STA", "STT", "STX", "STD", "STF", "MIN")
# Physical memory is its own address space in the walk: PHYS + address. POF turns paging off, so the word after it is
# fetched from physical memory at the same address; PON turns it on again (ND-06.014, POF/PON). The L07 resident
# ERRFATAL (000241 POF, 000243 JPL I to physical 031346) is the case; the physical words come from --physical.
PHYS = 0o200000


def wrap(a, x):
    """address x in the same space (paged or physical) as a"""
    return (a & ~0xFFFF) | (x & 0xFFFF)


# the most the walk adds to the caller's L in a register or word (AAA k, RADD AD1): the return offsets used are L+0 to
# L+3 (MIN 4,B is capped at 3 too)
L_OFF_MAX = 3


def l_pack(pairs):
    """(holder, n) pairs back to the set returns() keeps: a holder of L itself, ("+", n, holder) for L + n"""
    return frozenset(h if n == 0 else ("+", n, h) for (h, n) in pairs)


def l_offsets(v, h):
    """the n for which holder h holds the caller's L + n"""
    return {0 for k in v if k == h} | {k[1] for k in v if isinstance(k, tuple) and k[0] == "+" and k[2] == h}


class Memory:
    """the words a segment's page table maps: the segment from its load address, the resident common code below"""

    def __init__(self, seg_img, res_img, phys=None):
        self.seg, self.res = seg_img, res_img
        self.phys = phys or {}  # physical address -> word, read on the running machine (--physical)
        self.lo = seg_img.base
        self.hi = seg_img.base + len(seg_img.words) - 1
        # --enter-leave-outte (b_call_rule): displacement d -> the target of JPL I d,B. Empty = the rule is off and
        # every JPL with ,B stays open (the default)
        self.b_calls = {}
        # --window (window_rule): [(lo, hi, image)], words of another carved segment the walk reads at lo..hi. Empty =
        # the rule is off (the default)
        self.windows = []

    def get(self, x):
        if x >= PHYS:
            return self.phys.get(x - PHYS)
        for (wlo, whi, wimg) in self.windows:
            if wlo <= x <= whi:
                return wimg.get(x)
        if self.lo <= x <= self.hi:
            return self.seg.get(x)
        if self.res is not None and x < self.lo:
            return self.res.get(x)
        return None


# The ENTER/LEAVE/OUTTE rule (switch --enter-leave-outte SEG, off by default). S3CP calls ENTER, LEAVE and OUTTE as
# JPL I -37,B / -36,B / -35,B with B = 144200 (B is loaded from pool words holding 144200), so the pointer cells are
# 144141 / 144142 / 144143. The JPL reads them as data, through the alternative page table (page table 7 in S3CP's
# run), and the S3CP carve holds 000000 there. The carved segments that start at 144000 (005-S3ERRS, 045-S3ISYS,
# 054-S3SSYS) hold 027346 / 027430 / 036561 there (3ENTE, 3LEAV in the L07 symbol list), and one run of our nd100x
# read the same three values live (docs/measurements/npl-segment-003-S3CP-2026-12-22/live-entry-2026-12-22.md).
# The rule takes the three words from the named carved segment and walks each such JPL as a call to them.
# It rests on two things NOT PROVED from the words: that B = 144200 at every JPL I -37,B / -36,B / -35,B (B is also
# set from registers in more than 100 places in S3CP), and that page table 7's page at 144000 is that segment's
# page whenever S3CP runs (seen in one run only). Hence a switch, off by default; texts are made with it off.
B_CALL_CELLS = {-0o37: 0o144141, -0o36: 0o144142, -0o35: 0o144143}  # JPL I d,B displacement -> cell at B = 144200


def b_call_rule(seg_img):
    """the b_calls map of the ENTER/LEAVE/OUTTE rule from a carved segment's words at 144141-144143; ValueError when
    the segment does not hold all three words or one of them is 0"""
    out = {}
    for d, cell in B_CALL_CELLS.items():
        v = seg_img.get(cell) if seg_img.base <= cell < seg_img.base + len(seg_img.words) else None
        if not v:
            raise ValueError("--enter-leave-outte: the segment holds no pointer at %06o" % cell)
        out[d] = v
    return out


# The window rule (switch --window LO-HI=SEG, off by default). S3CP calls 026000-027777 often (CREAD 027222, TCO
# 026777, ENTER's target 027346 ...), and the resident common-code image is 000000 there, so the walk stops. One run
# of our nd100x read S3CP's page table 11 at 026000-027777 (physical page 163) and found all 1,024 words equal to
# 041-S3IMED (docs/measurements/npl-segment-003-S3CP-2026-12-22/live-entry-2026-12-22.md); segment-facts names
# 042-S3ED (not carved) for that place. The rule reads the named carved segment's words in the window while walking,
# so calls and jumps into it are walked in those words. The window lies outside the walked segment (checked), so
# code found there is never a class of the segment's words (the walk JSON's "class" covers only the segment) and is
# never written into its text. NOT PROVED: that those words are mapped there whenever the segment runs (seen in one
# run only), and that S3ED's words equal S3IMED's. Hence a switch, off by default; texts are made with it off.
def window_rule(spec, imgs, seg_img):
    """(lo, hi, image) from 'LO-HI=SEG' (octal addresses, a carved segment's name); ValueError when the spec is not of
    that form, the segment is not carved, its words do not cover the whole window, or the window meets the walked
    segment's own words (those decide themselves)"""
    m = re.match(r"^([0-7]+)-([0-7]+)=(.+)$", spec or "")
    if not m:
        raise ValueError("--window: not of the form LO-HI=SEG: %r" % spec)
    lo, hi, name = int(m.group(1), 8), int(m.group(2), 8), m.group(3)
    if lo > hi:
        raise ValueError("--window: %06o is above %06o" % (lo, hi))
    img = imgs.get(name)
    if img is None:
        raise ValueError("--window: no carved segment %s with a load address" % name)
    if lo < img.base or hi > img.base + len(img.words) - 1:
        raise ValueError("--window: %s holds %06o-%06o, not all of %06o-%06o" % (
            name, img.base, img.base + len(img.words) - 1, lo, hi))
    if lo <= seg_img.base + len(seg_img.words) - 1 and hi >= seg_img.base:
        raise ValueError("--window: %06o-%06o meets the walked segment's own words" % (lo, hi))
    return (lo, hi, img)


def step(p, mem, a):
    """One instruction at a: dict with keys
       next (words the flow goes on to, not counting a call's return), call (target or None), tail (a far jump's
       target), cell (pointer cell), reads ([(address, width)]), writes ([(address, width)]), kind ('ret', 'ret1',
       'open', 'stop' or None), why (text for open/stop)."""
    w = mem.get(a)
    out = {"next": [], "call": None, "tail": None, "cell": None, "reads": [], "writes": [], "kind": None, "why": ""}
    if w is None:
        out.update(kind="stop", why="no word at this address")
        return out
    if w == 0:
        out.update(kind="stop", why="the word 000000")
        return out
    text, info = dr.decode(p, w)
    if re.match(r"^[0-7]+$", text):
        out.update(kind="stop", why="no instruction for this word")
        return out
    mn = text.split()[0]
    if w == RET_L or w in RET_OTHER:
        out["kind"] = "ret"
        return out
    if w == RET_L1:
        out["kind"] = "ret1"
        return out
    hi5 = w & 0o174000
    if hi5 in p.mri and not (w & 0o177700 == 0o143300):
        mmn = p.mri[hi5]
        x, ind, b = w & 0o2000, w & 0o1000, w & 0o400
        d = dr.signed8(w & 0o377)
        if x or b:
            if mmn == "JPL" and b and ind and not x and d in getattr(mem, "b_calls", {}):
                # the ENTER/LEAVE/OUTTE rule (b_call_rule; on only with --enter-leave-outte): NOT PROVED, see there
                out["call"] = mem.b_calls[d]
                out["b_rule"] = True
                return out
            if mmn == "JMP" and b and ind and not x and d == -0o36 and d in getattr(mem, "b_calls", {}):
                # the same rule for JMP I -36,B, the far jump to LEAVE (S3IMED CRLF 026756, S3CP OUTTE 036620, L07):
                # NOT PROVED, see b_call_rule. Only -36,B: no JMP I -37,B or -35,B was asked for or read
                out["tail"] = mem.b_calls[d]
                out["b_rule"] = True
                return out
            if mmn in ("JMP", "JPL"):
                out.update(kind="open", why="%s target computed at run time (,X or ,B)" % mmn)
                if mmn == "JPL":
                    out["kind"] = "open"
                return out
            # a read or write through B or X: not known here; the flow goes on
            out["next"] = [a + 1] if mmn != "MIN" else [a + 1, a + 2]
            return out
        t = wrap(a, a + d)
        width = WIDTH.get(mmn, 1)
        if ind:
            out["cell"] = t
            v = mem.get(t)
            if mmn in ("JMP", "JPL"):
                out["reads"].append((t, 1))
                target = wrap(a, v) if v else None
                if mmn == "JMP":
                    out["tail"] = target if target is not None else -1
                else:
                    out["call"] = target if target is not None else -1
                return out
            out["reads"].append((t, 1))
            if v:
                v = wrap(a, v)
                (out["writes"] if mmn in STORES else out["reads"]).append((v, width))
                out["through"] = v
        else:
            if mmn == "JMP":
                out["next"] = [t]
                return out
            if mmn == "JPL":
                out["call"] = t
                return out
            (out["writes"] if mmn in STORES else out["reads"]).append((t, width))
        out["next"] = [a + 1, a + 2] if mmn == "MIN" else [a + 1]
        return out
    h8 = w & 0o177400
    if h8 in p.jump8:
        out["next"] = [wrap(a, a + dr.signed8(w & 0o377)), a + 1]
        return out
    if mn in ("SKP", "BSKP"):
        out["next"] = [a + 1, a + 2]
        return out
    if mn == "EXR":
        out.update(kind="open", why="EXR runs an instruction held in a register")
        return out
    if w == 0o150404 and a < PHYS:  # POF: the next word is fetched with paging off
        out["next"] = [PHYS + a + 1]
        return out
    if w == 0o150410 and a >= PHYS:  # PON: the next word is fetched through the page table again
        out["next"] = [(a + 1) & 0xFFFF]
        return out
    if 0o144000 <= w <= 0o147377 and w & 7 == 2:
        out.update(kind="open", why="P is set from a register (%s)" % text)
        return out
    out["next"] = [a + 1]
    return out


def straight(p, mem, a, n=24):
    """the words of a resident routine from a up to its first EXIT, when no word before it can jump: None else"""
    out = []
    for _k in range(n):
        w = mem.get(a)
        if w is None:
            return None
        out.append(w)
        if w == RET_L:
            return out
        s = step(p, mem, a)
        if s["kind"] or s["tail"] is not None or s["call"] is not None:
            return None
        if s["next"] != [a + 1]:
            # the push routine's stack check: SKP, then JMP *+0 (a halt loop) that the skip jumps over
            if not (len(s["next"]) == 2 and mem.get(a + 1) == 0o124000):
                return None
            out.append(mem.get(a + 1))
            a += 2
            continue
        a += 1
    return None


def is_push(p, mem, a):
    """the routine at a opens a frame: from a to its EXIT, read in the resident words (003752 in L07): it stores A
    and D into words 4, 5 of the new frame (STD 4,X, 022004) and returns with B = that frame (SWAP SX DB, 144073,
    with X the frame)"""
    ws = straight(p, mem, a)
    return bool(ws) and 0o022004 in ws and 0o144073 in ws


def is_spop(p, mem, a):
    """the routine at a returns through the frame (003776 SPOP in L07): LDD 4,B (024404), COPY SA DL (146154), COPY
    SD DB (146113), then EXIT: P := word 4 of the frame, B := word 5"""
    ws = straight(p, mem, a)
    if not ws:
        return False
    try:
        i = ws.index(0o024404)
    except ValueError:
        return False
    return 0o146154 in ws[i:] and 0o146113 in ws[i:]


class Walk:
    def __init__(self, p, mem, assume_return=False):
        # assume_return: a call whose returns are not shown goes on at P+1 all the same, as the browser's walk does
        # (kb_flow.c: "A call that never returns is not detected"). Words reached only that way are counted apart.
        self.p, self.mem, self.assume_return = p, mem, assume_return
        self.cache = {}
        self.written = set()
        self.ret_memo = {}
        self.w4_memo = {}
        self.eff_memo = {}
        self.exr_win = {}  # EXR address: first word of the run its value is read from
        self.exr_bad = set()  # EXRs whose run a reached jump lands inside
        self.exr_region = {}  # EXR address: (first word, the words exr_flow read its values over)
        # MIN 4,B words met by returns() on a framed path (B the frame, word 4 the caller's L + n): no skip. The word
        # becomes 0 only for a caller at 177774-177777, and in 006-S3FS (L07) those are words of the zero tail
        # 173566-177777, so no JPL stands there
        self.framed_min = set()
        # the pointer cells of reached JPL I / JMP I (P-relative): words the reached code reads as an address to call
        # or jump to. Such a word is not walked as an instruction: a path onto one (a return offset or a skip that
        # lands on the routine's literal pool) is listed in cell_hits and goes no further. In L07 006-S3FS 22 such
        # words were reached as code before this rule (056561-056575 through the skip of 056557 MIN 35,B,
        # 167321-167346 through 167317 CALL 034062, which returns to L+1 only); none of them ran in the five traced
        # boots (trace-executed.txt, trace-executed-r27.txt). That no such word is ever run is the rule's assumption.
        self.cell_words = set()
        self.cell_hits = set()

    def st(self, a):
        if a not in self.cache:
            s = step(self.p, self.mem, a)
            if s["kind"] == "open" and s["why"].startswith("EXR") and a not in self.exr_bad:
                nx = self.exr_next(a) or self.exr_flow(a)
                if nx:
                    s = dict(s, kind=None, why="", next=nx)
            self.cache[a] = s
        return self.cache[a]

    def exr_next(self, a):
        """EXR sr (ND-06.014: the register's word is run as an instruction at the EXR's place, so a skip skips the
        word after the EXR): the words after it when every value sr can hold is proved from the words before it and
        is a bit operation or a skip. The values come from a straight run of words before the EXR (no jump, call or
        skip in it), read forward from an unknown register: AND with a word known from the image gives the values
        under that mask, SHA ZIN shifts them, ADD/ORA/SA*/AA* move them; any other write of the register makes it
        unknown. run() drops the rule for an EXR when a reached jump lands inside that run (exr_bad). The resident
        020301-020312 (L07) is the case: A = ((X AND 17) shifted left 3) + 175206, sixteen BSKP ONE n DT."""
        w = self.mem.get(a)
        t = dr.decode(self.p, w)[0].split()
        if len(t) != 2 or not t[1].startswith("S"):
            return None
        r = t[1][1:]
        lo = a
        for _k in range(12):
            b = lo - 1
            if self.mem.get(b) is None:
                break
            sb = step(self.p, self.mem, b)
            if sb["kind"] or sb["call"] is not None or sb["tail"] is not None or sb["next"] != [b + 1]:
                break
            lo = b
        vals = None  # None: not known
        for b in range(lo, a):
            vals = self.exr_eval(b, r, vals)
            if vals is not None and len(vals) > 512:
                vals = None
        if not vals:
            return None
        skip = False
        for v in vals:
            mn = dr.decode(self.p, v)[0].split()[0]
            if mn in ("SKP", "BSKP"):
                skip = True
            elif mn not in ("BSET", "BSTA", "BSTC", "BLDA", "BLDC", "BANC", "BAND", "BORA", "BORC"):
                return None
        self.exr_win[a] = lo
        return [a + 1, a + 2] if skip else [a + 1]

    def exr_flow(self, a):
        """EXR sr whose values come through a loop (resident ERRFATAL 000222-000240, L07: X counts 0..17, T = 150000
        OR X, EXR ST runs TRA 0 .. TRA 17, which read an internal register into A and leave P alone): the values of
        A, D, T and X are carried forward over the words from the first word that nothing above falls into (a word
        that cannot go on to the next one stands before it) to the EXR, every way round the loop, until they no
        longer grow. Kept only when the words reached from there hold no call, far jump, other EXR or open word
        before the EXR's values are settled, and every value is a bit operation, a skip or TRA. A word outside those
        words that jumps into them (not to the first word) makes the rule unused (run(), exr_bad)."""
        w = self.mem.get(a)
        t = dr.decode(self.p, w)[0].split()
        if len(t) != 2 or not t[1].startswith("S") or t[1][1:] not in "ADTX":
            return None
        r = t[1][1:]
        lo = a
        for _k in range(40):
            b = lo - 1
            if self.mem.get(b) is None:
                break
            sb = step(self.p, self.mem, b)
            if sb["kind"] or sb["tail"] is not None or (lo not in sb["next"] and sb["call"] is None):
                # the word before cannot go on to lo; a skip two words up still can (SKP; JMP out; lo)
                s2 = step(self.p, self.mem, b - 1) if self.mem.get(b - 1) is not None else None
                if s2 is None or s2["kind"] or lo not in s2["next"]:
                    break
            lo = b
        else:
            return None
        if lo == a:
            return None
        hi = a + 40
        state = {lo: {"A": None, "D": None, "T": None, "X": None}}
        todo, region = [lo], set()
        for _n in range(4000):
            if not todo:
                break
            b = todo.pop()
            if not lo <= b <= hi:
                continue
            region.add(b)
            sb = step(self.p, self.mem, b)
            if b != a and (sb["kind"] or sb["call"] is not None or sb["tail"] is not None):
                if b < a:
                    return None
                continue  # a word after the EXR that leaves: its values do not come back into the words
            outs = self.exr_regs(b, state[b], a, r)
            if outs is None:
                return None
            for nx, st2 in outs:
                if nx not in state:
                    state[nx] = st2
                    todo.append(nx)
                    continue
                old, new = state[nx], {}
                for k in "ADTX":
                    if old[k] is None or st2[k] is None:
                        new[k] = None
                    else:
                        u = old[k] | st2[k]
                        new[k] = u if len(u) <= 512 else None
                if new != old:
                    state[nx] = new
                    todo.append(nx)
        else:
            return None
        vals = state.get(a, {}).get(r)
        if not vals:
            return None
        skip = False
        for v in vals:
            mn = dr.decode(self.p, v)[0].split()[0]
            if mn in ("SKP", "BSKP"):
                skip = True
            elif mn not in ("BSET", "BSTA", "BSTC", "BLDA", "BLDC", "BANC", "BAND", "BORA", "BORC", "TRA"):
                return None
        self.exr_region[a] = (lo, region)
        return [a + 1, a + 2] if skip else [a + 1]

    def exr_regs(self, b, st, exr, r):
        """the words after b and the values of A, D, T, X on each way (None: not known), for exr_flow"""
        w = self.mem.get(b)
        text = dr.decode(self.p, w)[0]
        t = text.split()
        mn = t[0]
        s = step(self.p, self.mem, b)
        out = dict(st)
        nxt = list(s["next"])
        if b == exr:
            vals = st[r]
            if vals is None:
                return None
            mns = {dr.decode(self.p, v)[0].split()[0] for v in vals}
            if "TRA" in mns:
                out["A"] = None  # TRA writes A
            nxt = [b + 1, b + 2] if mns & {"SKP", "BSKP"} else [b + 1]
            return [(x, out) for x in nxt]
        if (w & 0o174000) in self.p.mri and not w & 0o177700 == 0o143300:
            reg = {"LDA": "A", "LDT": "T", "LDX": "X"}.get(mn)
            x, ind, bb = w & 0o2000, w & 0o1000, w & 0o400
            if mn in ("LDD", "LDF"):
                out["A"] = out["D"] = None
                if mn == "LDF":
                    out["T"] = None
            elif reg:
                val = None
                cell = wrap(b, b + dr.signed8(w & 0o377))
                if not bb and (not x or (ind and st["X"] == {0})):
                    # ,X with I: the cell's word is the address, X is added to it (0 here)
                    v = self.mem.get(cell) if cell not in self.written else None
                    if ind and v is not None:
                        v = wrap(b, v)
                        v = self.mem.get(v) if v not in self.written else None
                    if v is not None:
                        val = {v}
                out[reg] = val
            elif mn not in STORES + ("JMP",) and mn in ("ADD", "SUB", "AND", "ORA", "MPY"):
                out["A"] = None
                if mn == "MPY":
                    out["D"] = None
            return [(x2, out) for x2 in nxt]
        if len(t) == 2 and mn[:2] in ("SA", "AA") and mn[2:] in ("A", "T", "X", "B"):
            g = mn[2]
            n = int(t[1], 8) if re.match(r"^-?[0-7]+$", t[1]) else None
            if g in "ATX":
                if n is None:
                    out[g] = None
                elif mn.startswith("SA"):
                    out[g] = {n & 0xFFFF}
                else:
                    out[g] = None if st[g] is None else {(v + n) & 0xFFFF for v in st[g]}
            return [(x2, out) for x2 in nxt]
        if mn in ("RADD", "RSUB", "RAND", "REXO", "RORA", "SWAP", "COPY"):
            src = [k for k in t[1:] if k.startswith("S") and len(k) == 2]
            dst = [k for k in t[1:] if k.startswith("D") and len(k) == 2]
            # our mac writes COPY for RADD CLD and leaves out a source of 0 (COPY DX: X := 0)
            sv = (st.get(src[0][1]) if src[0][1] in "ADTX" else None) if src else {0}
            other = [k for k in t[1:] if k not in ["CLD"] + src + dst]
            if mn == "SWAP" or not dst:
                for k in dst + src:
                    if k[1] in "ADTX":
                        out[k[1]] = None
                return [(x2, out) for x2 in nxt]
            g = dst[0][1]
            if g not in "ADTX":
                return [(x2, out) for x2 in nxt]
            dv = {0} if ("CLD" in t or mn == "COPY") else st[g]
            if other or sv is None or dv is None:
                out[g] = None
            elif mn in ("RADD", "COPY"):
                out[g] = {(x2 + y) & 0xFFFF for x2 in dv for y in sv}
            elif mn == "RORA":
                out[g] = {x2 | y for x2 in dv for y in sv}
            elif mn == "RAND":
                out[g] = {x2 & y for x2 in dv for y in sv}
            elif mn == "REXO":
                out[g] = {x2 ^ y for x2 in dv for y in sv}
            else:
                out[g] = None
            if out[g] is not None and len(out[g]) > 512:
                out[g] = None
            return [(x2, out) for x2 in nxt]
        if mn == "SHA" and "SHA" == t[0]:
            if "ZIN" in t and st["A"] is not None and re.match(r"^[0-7]+$", t[-1]):
                n = int(t[-1], 8)
                out["A"] = {v >> n for v in st["A"]} if "SHR" in t else {(v << n) & 0xFFFF for v in st["A"]}
            else:
                out["A"] = None
            return [(x2, out) for x2 in nxt]
        if mn == "SKP" and len(t) == 4 and t[1][0] == "S" and t[2][0] == "D":
            # SKP Ss Dd cond (our mac's text): d - s compared signed; GRE skips when d >= s, LST when d < s (the
            # probes of the real NPL-1896D: IF A<T GO gives SKP ST DA GRE, IF T>=A GO gives SKP SA DT LST), EQL
            # when equal, UEQ when not
            d, cond, sr = t[2][1:], t[3], t[1][1:]
            tests = {"GRE": lambda x, y: x >= y, "LST": lambda x, y: x < y,
                     "EQL": lambda x, y: x == y, "UEQ": lambda x, y: x != y}
            sg = lambda v: v - 0x10000 if v & 0x8000 else v
            if cond in tests and d in "ADTX" and sr in "ADTX" and st[d] is not None and st[sr] is not None \
                    and (len(st[d]) == 1 or len(st[sr]) == 1):
                f = tests[cond]
                res = []
                for skip, nx in ((True, b + 2), (False, b + 1)):
                    o = dict(st)
                    if len(st[d]) == 1:
                        dv = next(iter(st[d]))
                        o[sr] = {y for y in st[sr] if f(sg(dv), sg(y)) == skip}
                    else:
                        sv = next(iter(st[sr]))
                        o[d] = {x2 for x2 in st[d] if f(sg(x2), sg(sv)) == skip}
                    if all(o[k] != set() for k in "ADTX" if o[k] is not None):
                        res.append((nx, o))
                return res
            return [(x2, out) for x2 in nxt]
        if mn in ("SKP", "BSKP", "JMP", "IOF", "ION", "POF", "PON", "WAIT", "BSET", "BSTA", "BSTC") or \
                (w & 0o177400) in self.p.jump8:
            if mn in ("BSET", "BSTA", "BSTC"):
                for k in "ADTX":
                    if "D" + k in t:
                        out[k] = None
            return [(x2, out) for x2 in nxt]
        if mn == "TRA":
            out["A"] = None
            return [(x2, out) for x2 in nxt]
        for k in "ADTX":
            out[k] = None  # any other word: no register value is kept
        return [(x2, out) for x2 in nxt]

    def exr_eval(self, b, r, vals):
        """the values register r can hold after the word at b, from vals before it (None: not known)"""
        w = self.mem.get(b)
        text = dr.decode(self.p, w)[0]
        t = text.split()
        mn = t[0]
        s = step(self.p, self.mem, b)
        cell = None
        if (w & 0o174000) in self.p.mri and not (w & 0o3400):
            cell = wrap(b, b + dr.signed8(w & 0o377))
        if mn in ("AND", "ADD", "ORA", "LDA") and r == "A":
            if cell is None or cell in self.written or self.mem.get(cell) is None:
                return None
            c = self.mem.get(cell)
            if mn == "LDA":
                return {c}
            if mn == "AND":
                if vals is None:
                    if bin(c).count("1") > 9:
                        return None
                    out, m = set(), c
                    while True:  # every value under the mask c
                        out.add(m)
                        if m == 0:
                            break
                        m = (m - 1) & c
                    return out
                return {v & c for v in vals}
            if vals is None:
                return None
            return {(v + c) & 0xFFFF for v in vals} if mn == "ADD" else {v | c for v in vals}
        if len(t) == 2 and mn in ("SA" + r, "AA" + r):
            n = int(t[1], 8) if re.match(r"^-?[0-7]+$", t[1]) else None
            if n is None:
                return None
            if mn.startswith("SA"):
                return {n & 0xFFFF}
            return None if vals is None else {(v + n) & 0xFFFF for v in vals}
        if mn == "SHA" and r == "A":
            if t[1:2] != ["ZIN"] or vals is None:
                return None
            n = int(t[-1], 8)
            if "SHR" in t:
                return {v >> n for v in vals}
            return {(v << n) & 0xFFFF for v in vals}
        # words that leave r alone: stores, loads of another register, bit operations and register operations
        # whose destination is another register, IOF/ION
        if mn in ("STA", "STT", "STX", "STZ", "STD", "STF", "IOF", "ION", "POF", "PON"):
            return vals
        if mn in ("LDT", "LDX", "LDB") and mn[2] != r:
            return vals
        if mn in ("SAA", "SAT", "SAX", "SAB", "AAA", "AAT", "AAX", "AAB") and mn[2] != r:
            return vals
        if mn in ("BSET", "BSTA", "BSTC") and ("D" + r) not in t:
            return vals
        if mn in ("COPY", "RADD", "RSUB", "RAND", "REXO", "RORA", "SWAP") and ("D" + r) not in t and \
                not (mn == "SWAP" and ("S" + r) in t):
            return vals
        return None

    def writes_reg(self, a, reg):
        """does the instruction at a change register reg ('B' or 'L')? by its text: a register operation, SAB,
        LDBTX, a SWAP with that register on either side; JPL changes L"""
        t = dr.decode(self.p, self.mem.get(a))[0].split()
        if not t:
            return False
        if reg == "L" and t[0] == "JPL":
            return True
        if t[0] == "SWAP" and ("S" + reg in t or "D" + reg in t):
            return True
        if t[-1] == "D" + reg and t[0] in ("RADD", "COPY", "RSUB", "RAND", "REXO", "RORA"):
            return True
        return (reg == "B" and (t[0] in ("SAB", "AAB", "LDBTX"))) or (reg == "L" and t[0] == "LDLTX")

    def frame_entry(self, entry):
        """the word after the call of the push routine when the routine at entry opens a frame: COPY SL DA (the
        caller's L into A), then a JPL to a push routine, with no branch before; an unconditional JMP on the way is
        followed (006-S3FS 050124: BSET ZRO 70, BSET ZRO 20, JMP *+6, then STD I, COPY SL DA, ... JPL I (push))"""
        seen_l = False
        a = entry
        for _k in range(16):
            w = self.mem.get(a)
            s = self.st(a)
            if w is not None and (w & 0o177400) == 0o124000 and len(s["next"]) == 1 and not s["kind"]:
                a = s["next"][0]  # JMP P-relative: the flow goes on at its target only
                continue
            w = self.mem.get(a)
            if w == 0o146145:  # COPY SL DA
                seen_l = True
            s = self.st(a)
            if s["call"] is not None:
                if seen_l and s["call"] >= 0 and is_push(self.p, self.mem, s["call"]):
                    return a + 1
                return None
            if s["kind"] or s["tail"] is not None or s["next"] != [a + 1]:
                return None
            a += 1
        return None

    def returns(self, entry, stack=()):
        """how code entered at entry returns: a set of 'L+n' (n = 0, 1, ...: to the caller's L + n) and 'open' (not
        known). Without a frame: EXIT returns to L+0 and 146542 to L+1 only while L is still the caller's (no call and
        no write of L on the path before; else 'open'). With a frame (frame_entry): the push routine keeps the caller's
        L in word 4 of the frame and SPOP returns to that word (is_push, is_spop), so a far jump to SPOP returns to
        L + the number of MIN 4,B on the path; a write of B or of 4,B other than MIN makes it 'open', and
        so does a call of code that can write 4,B with B unchanged (writes_w4)."""
        if entry in self.ret_memo:
            return self.ret_memo[entry]
        if entry in stack or len(stack) > 50:
            return {"open"}
        res = set()
        f0 = self.frame_entry(entry)
        if f0 is not None:
            todo, seen = [(f0, 0)], set()
        else:
            todo, seen = [(entry, frozenset(["L"]))], set()
        while todo:
            st0 = todo.pop()
            if st0 in seen:
                continue
            seen.add(st0)
            a, v = st0
            if a in self.cell_words and a != entry:
                continue  # a pointer cell of a reached JPL I / JMP I: not run as an instruction (cell_words)
            s = self.st(a)
            if f0 is not None:
                k = v
                w = self.mem.get(a)
                if s["kind"] in ("open", "stop", "ret", "ret1"):
                    res.add("open")  # EXIT after the push: L is not the caller's any more
                    continue
                if s["tail"] is not None:
                    if s["tail"] >= 0 and s["cell"] not in self.written and is_spop(self.p, self.mem, s["tail"]):
                        res.add("L+%d" % k)
                    elif s["tail"] >= 0 and s["cell"] not in self.written and self.frame_entry(s["tail"]) is None:
                        # a far jump to other code: B and the frame are unchanged, so the flow goes on there with the
                        # same frame and the same count of MIN 4,B
                        todo.append((s["tail"], k))
                    else:
                        res.add("open")
                    continue
                if w == 0o040404:  # MIN 4,B: the return word + 1; it does not skip (framed_min)
                    self.framed_min.add(a)
                    todo.append((a + 1, min(k + 1, 3)))
                    continue
                t = dr.decode(self.p, w)[0].split()
                if self.writes_reg(a, "B") or (t and t[0] in STORES and t[-1] in ("4,B", "3,B") and
                                                not (t[0] in ("STA", "STZ", "STT", "STX", "MIN") and t[-1] == "3,B")):
                    res.add("open")
                    continue
                nxt = list(s["next"])
                if s["call"] is not None:
                    if s["call"] >= 0 and self.writes_w4(s["call"]):
                        # the return word is not the caller's L after this call: no L+n on this path
                        res.add("open")
                        continue
                    r = self.returns(s["call"], stack + (entry,)) if s["call"] >= 0 else {"open"}
                    if "open" in r and self.text_end(s["call"]) is None:
                        res.add("open")
                    nxt += self.after_call(a, s, stack + (entry,))
                todo += [(x, k) for x in nxt]
                continue
            # v: where the caller's L is held now: registers ('L', 'A', ...), words ('m', address) and words of the
            # B block ('b', displacement), kept by l_flow
            lok = "L" in v
            loff = l_offsets(v, "L")  # L holds the caller's L + n for each n here (l_flow)
            if len(seen) > 20000:
                res.add("open")
                break
            if s["kind"] == "ret":
                res |= {"L+%d" % n for n in loff} if loff else {"open"}
                continue
            if s["kind"] == "ret1":
                res |= {"L+%d" % (n + 1) for n in loff} if loff else {"open"}
                continue
            if s["kind"] == "open" and s["why"].startswith("P is set from a register"):
                # COPY Sr DP (P := r, ND-06.014 register transfer): a return to L+n when r holds the caller's L + n
                # (S3IMED TCO 026777 COPY SL DD .. 027014 COPY SD DP, L07)
                t = dr.decode(self.p, self.mem.get(a))[0].split()
                rn = l_offsets(v, t[1][1:]) if len(t) == 3 and t[0] == "COPY" and t[1][0] == "S" else set()
                res |= {"L+%d" % n for n in rn} if rn else {"open"}
                continue
            if s["kind"] in ("open", "stop"):
                res.add("open")
                continue
            lr = None
            if (s["tail"] is not None or s["call"] is not None) and (s["cell"] is None or s["cell"] not in self.written):
                # a far jump or call to a LEAVE shape with an ENTER frame of the caller's L + n on the stack (only
                # with --enter-leave-outte: no other way makes such a holder; is_enter, is_leave)
                lr = self.leave_returns(s["tail"] if s["tail"] is not None else s["call"], v)
            if lr:
                res |= lr
                continue
            if s["tail"] is not None:
                if s["tail"] >= 0 and s["cell"] not in self.written and lok:
                    res |= self.returns(s["tail"], stack + (entry,))
                elif s["cell"] is not None and l_offsets(v, ("m", s["cell"])) and \
                        not (self.mem.get(a) & 0o3400 & ~0o1000):
                    # JMP I through the word that holds the caller's L + n: a return to L+n
                    res |= {"L+%d" % n for n in l_offsets(v, ("m", s["cell"]))}
                else:
                    res.add("open")
                continue
            nxt = list(s["next"])
            if s["call"] is not None:
                if s["call"] < 0 or ("open" in self.returns(s["call"], stack + (entry,)) and self.text_end(s["call"]) is None):
                    res.add("open")
                nxt += self.after_call(a, s, stack + (entry,))
                v2 = self.l_after_call(s["call"], v)
                en = self.is_enter(s["call"]) if s.get("b_rule") and s["call"] >= 0 else None
                if en is not None:
                    # JPL I (ENTER) of the --enter-leave-outte rule: word 1 of the new frame holds D, so where D held
                    # the caller's L + n the frame now does. Holders of earlier frames are dropped (ENTER writes ,X)
                    h = ("e",) + en
                    v2 = frozenset(k for k in v2 if not (isinstance(k, tuple) and (k[0] == "e" or (
                        k[0] == "+" and k[2][0] == "e")))) | l_pack((h, n) for n in l_offsets(v, "D"))
            else:
                v2 = self.l_flow(a, v)
            todo += [(x, v2) for x in nxt]
        self.ret_memo[entry] = res
        return res

    def l_key(self, a):
        """the word a memory reference at a names, as a key: ('m', address) for P-relative (direct, or I through a
        pointer cell no reached code writes), ('b', d) for d,B; None for ,X, ,B ,X, I ,B and the rest"""
        w = self.mem.get(a)
        if (w & 0o174000) not in self.p.mri or w & 0o177700 == 0o143300:
            return None
        x, ind, b = w & 0o2000, w & 0o1000, w & 0o400
        d = dr.signed8(w & 0o377)
        if x:
            return None
        if b:
            return None if ind else ("b", d)
        t = wrap(a, a + d)
        if not ind:
            return ("m", t)
        if t in self.written or not self.mem.get(t):
            return None
        return ("m", self.mem.get(t))

    def l_flow(self, a, v):
        """where the caller's L is held after the word at a (not a call), from v before it. A copy of a register that
        holds it (COPY SL DA, SWAP) or a store of it (STA, STT, STX) or a load back (LDA, LDT, LDX of a word that
        holds it) carries it; any other write of a register or of a word drops that register or word; a store to an
        address that is not known drops every word; a write of B drops the words of the B block.
        A holder may hold the caller's L + n (n = 1 .. L_OFF_MAX), kept as ("+", n, holder): AAA/AAT/AAX k add k to
        it, RADD AD1 Dr (dr := dr + 0 + 1, ND-06.014 RINC) adds 1 (006-S3FS 027642 RADD AD1 DL, 026273 AAA 1)."""
        pairs = set()
        for k in v:
            if isinstance(k, tuple) and k[0] == "+":
                pairs.add((k[2], k[1]))
            else:
                pairs.add((k, 0))
        return l_pack(self.l_flow_pairs(a, pairs))

    def l_flow_pairs(self, a, v):
        """l_flow on (holder, n) pairs: the holder holds the caller's L + n"""
        w = self.mem.get(a)
        t = dr.decode(self.p, w)[0].split()
        if not t:
            return set()
        mn = t[0]
        out = set(v)
        regs = ("A", "T", "D", "X", "L", "B")

        def drop(pred):
            return {(h, n) for (h, n) in out if not pred(h)}

        def of(h):
            return {n for (g, n) in v if g == h}
        if mn in ("COPY", "SWAP") and len(t) >= 3 and t[-2][0] == "S" and t[-1][0] == "D" and len(t) == 3 \
                and t[-2][1:] in regs and t[-1][1:] in regs:
            sr, dd = t[1][1:], t[2][1:]
            out = drop(lambda h: h == dd or (mn == "SWAP" and h == sr))
            out |= {(dd, n) for n in of(sr)}
            if mn == "SWAP":
                out |= {(sr, n) for n in of(dd)}
            if dd == "B" or (mn == "SWAP" and sr == "B"):
                out = drop(lambda h: isinstance(h, tuple) and h[0] in ("b", "e"))
            return out
        if mn in ("AAA", "AAT", "AAX") and len(t) == 2 and (w & 0o177400) in (0o172400, 0o173000, 0o173400):
            r, k = mn[2], dr.signed8(w & 0o377)
            out = drop(lambda h: h == r)
            out |= {(r, n + k) for n in of(r) if 0 <= n + k <= L_OFF_MAX}
            return out
        if t == ["RADD", "AD1", t[-1]] and t[-1][0] == "D" and t[-1][1:] in regs:
            r = t[-1][1:]
            out = drop(lambda h: h == r)
            out |= {(r, n + 1) for n in of(r) if n + 1 <= L_OFF_MAX}
            if r == "B":
                out = drop(lambda h: isinstance(h, tuple) and h[0] in ("b", "e"))
            return out
        if (w & 0o174000) in self.p.mri and w & 0o177700 != 0o143300:
            key = self.l_key(a)
            src = {"STA": "A", "STT": "T", "STX": "X"}.get(mn)
            if mn in STORES:
                if key is None:
                    return drop(lambda h: isinstance(h, tuple))
                width = WIDTH.get(mn, 1)
                gone = {(key[0], key[1] + k) for k in range(width)}
                out = drop(lambda h: h in gone)
                # an ENTER frame (is_enter) is lost by a store to its stack pointer s,B or into the stack's pages
                out = drop(lambda h: isinstance(h, tuple) and h[0] == "e" and (
                    (key[0] == "b" and h[1] in {key[1] + k for k in range(width)}) or
                    (key[0] == "m" and any((key[1] + k) >> 10 in self._e_pages(h) for k in range(width)))))
                if src is not None:
                    out |= {(key, n) for n in of(src)}
                return out
            dst = {"LDA": "A", "LDT": "T", "LDX": "X"}.get(mn)
            if dst is not None:
                out = drop(lambda h: h == dst)
                if key is not None:
                    out |= {(dst, n) for n in of(key)}
                return out
            if mn in ("JMP", "SKP", "BSKP"):
                return out
        # any other word: the registers it may write lose L
        for r in regs:
            if self.writes_reg(a, r) or (r == "A" and mn in ("LDD", "LDF", "ADD", "SUB", "AND", "ORA", "MPY", "SAA",
                                                             "AAA", "SHA", "SHD", "SHL", "RMPY", "RDIV", "LBYT",
                                                             "TRA", "IOX", "IOXT", "BLDA", "BLDC", "LDATX")) \
                    or (r == "T" and mn in ("LDF", "SAT", "AAT", "SHT", "LDT")) \
                    or (r == "D" and mn in ("LDD", "LDF", "SHD", "RMPY", "RDIV", "LDDTX")) \
                    or (r == "X" and mn in ("SAX", "AAX", "MIX3", "LDXTX")):
                out = drop(lambda h, r=r: h == r)
        if self.writes_reg(a, "B"):
            out = drop(lambda h: isinstance(h, tuple) and h[0] in ("b", "e"))
        return out

    def callee_effects(self, entry):
        """what code entered at entry can write, walked through its calls too: (words by address, B-block
        displacements written with B unchanged, writes B, stores to an address not known)"""
        if entry in self.eff_memo:
            return self.eff_memo[entry]
        self.eff_memo[entry] = (set(), set(), True, True)  # a loop back: not known
        mw, bw, wb, unk = set(), set(), False, False
        seen, todo = set(), [(entry, True)]
        while todo:
            a, bsame = todo.pop()
            if (a, bsame) in seen:
                continue
            seen.add((a, bsame))
            if len(seen) > 20000:
                unk = wb = True
                break
            s = self.st(a)
            w = self.mem.get(a)
            if w is None:
                continue
            mn = dr.decode(self.p, w)[0].split()[0] if dr.decode(self.p, w)[0].split() else ""
            if mn in STORES and (w & 0o174000) in self.p.mri:
                key = self.l_key(a)
                if key is None:
                    unk = True
                elif key[0] == "m":
                    for k in range(WIDTH.get(mn, 1)):
                        mw.add(key[1] + k)
                elif bsame:
                    for k in range(WIDTH.get(mn, 1)):
                        bw.add(key[1] + k)
                else:
                    unk = True
            b2 = bsame
            if self.writes_reg(a, "B"):
                wb, b2 = True, False
            if s["kind"]:
                continue
            nx = list(s["next"])
            if s["tail"] is not None:
                if s["tail"] < 0:
                    unk = wb = True
                else:
                    nx.append(s["tail"])
            if s["call"] is not None:
                if s["call"] < 0:
                    unk = wb = True
                else:
                    e2 = self.callee_effects(s["call"])
                    mw |= e2[0]
                    if b2:
                        bw |= e2[1]
                    wb = wb or e2[2]
                    unk = unk or e2[3]
                    nx += self.after_call(a, s)
            todo += [(x, b2) for x in nx]
        r = (mw, bw, wb, unk)
        self.eff_memo[entry] = r
        return r

    def callee_regs(self, entry):
        """the registers (of A, D, T, X, B) code entered at entry may write before it returns, walked through its calls
        too; None when not known. A word's writes are read with l_flow's own rules: the registers l_flow would drop
        from a holder set of all of them. Not known: an open or stopping word, a far jump or call through a cell whose
        value is not known, a called code whose returns are not shown, a MON, EXR, IOX/IOXT, TRA or any word l_flow
        does not decode (a monitor call or an internal-register read may write registers l_flow keeps). Used by
        l_after_call: a register that holds the caller's L stays its holder over such a call (S3IMED TCO 027007
        JPL I (013605, BSET/BSKP on A only), L07)."""
        memo = self.__dict__.setdefault("regs_memo", {})
        if entry in memo:
            return memo[entry]
        memo[entry] = None  # a loop back to entry: not known
        allr = frozenset((r, 0) for r in ("A", "D", "T", "X", "B"))
        out, seen, todo = set(), set(), [entry]
        while todo:
            a = todo.pop()
            if a in seen:
                continue
            seen.add(a)
            if len(seen) > 5000:
                return None
            w = self.mem.get(a)
            s = self.st(a)
            if w is None or s["kind"] in ("open", "stop"):
                return None
            t = dr.decode(self.p, w)[0].split()
            if not t or t[0] in ("MON", "EXR", "IOX", "IOXT", "TRA", "IRR", "IDENT", "LRB", "SRB"):
                return None
            if s["kind"] in ("ret", "ret1"):
                continue
            if s["call"] is None:
                kept = self.l_flow_pairs(a, allr)
                out |= {r for (r, _n) in allr if (r, 0) not in kept}
                # beyond l_flow: a destination field Dr (BSET ... DA, SHA/SAD forms) and the shifts
                out |= {k[1] for k in t[1:] if len(k) == 2 and k[0] == "D" and k[1] in "ADTXB"}
                out |= set({"SHA": "A", "SHT": "T", "SHD": "D", "SAD": "AD", "LBYT": "A"}.get(t[0], ""))
            if s["tail"] is not None:
                if s["tail"] < 0 or s["cell"] in self.written:
                    return None
                todo.append(s["tail"])
            if s["call"] is not None:
                if s["call"] < 0 or (s["cell"] is not None and s["cell"] in self.written):
                    return None
                sub = self.callee_regs(s["call"])
                if sub is None or "open" in self.returns(s["call"]):
                    return None
                out |= sub
                todo += self.after_call(a, s)
            todo += s["next"]
        memo[entry] = frozenset(out)
        return memo[entry]

    # The ENTER/LEAVE frame stack (round 6 of docs/measurements/npl-segment-003-S3CP-2026-12-22; used only with
    # --enter-leave-outte, as is b_call_rule; with it off no holder below is ever made). Read in 041-S3IMED (L07):
    # ENTER 027346 saves T, A, D at -153,B and X at -150,B, checks the stack pointer at -116,B against the limit
    # (SUB *+110 = 144744, JAP to 027452), then LDX -116,B; STD ,X (word 0 := A = the caller's X, word 1 := D, which
    # the caller set to its own L with COPY SL DD), keeps -200..-172,B in words 2-12, AAX 13; STX -116,B; restores
    # T, A, D, X and EXITs. LEAVE 027430: LDA -116,B; AAA -13; STA -116,B; COPY SA DX; SUB *+25 (= 144566, the
    # stack's base), JAN to 027452; LDF 2,X .. 10,X back into -200..-172,B; LDD ,X; COPY SA DX; COPY SD DL; LDF -153,B;
    # EXIT: P := word 1. 027417 and 027404 add MIN 1,X (one), 027371 two, then join LEAVE at 027437. So a routine
    # that does COPY SL DD; JPL I (ENTER) and later reaches LEAVE returns to its caller's L + the MIN 1,X count.
    # MIN 1,X skips only when the word becomes 0 (a caller whose L+n wraps past 177777); that skip is not followed,
    # the same as framed_min. The exit 027452 is not part of either shape: it is walked as code like any other.
    def _regs_written(self, a):
        """the registers (A, D, T, X, B, L) the word at a writes, by l_flow's rules plus a Dr field and the shifts
        (as callee_regs reads them)"""
        t = dr.decode(self.p, self.mem.get(a))[0].split()
        allr = frozenset((r, 0) for r in ("A", "D", "T", "X", "B", "L"))
        kept = self.l_flow_pairs(a, allr)
        out = {r for (r, _n) in allr if (r, 0) not in kept}
        out |= {k[1] for k in t[1:] if len(k) == 2 and k[0] == "D" and k[1] in "ADTXBL"}
        out |= set({"SHA": "A", "SHT": "T", "SHD": "D", "SAD": "AD", "LBYT": "A"}.get(t[0] if t else "", ""))
        if self.writes_reg(a, "L"):
            out.add("L")
        return out

    def _main_path(self, a, n=48):
        """the words from a to its EXIT on the way that does not branch: a conditional jump (the jump8 class) and MIN go
        on at the next word, a P-relative JMP at its target; [(address, text words)], None when the way meets any other
        branch, a call, a far jump, a stop or an open word"""
        out = []
        for _k in range(n):
            w = self.mem.get(a)
            if w is None:
                return None
            s = step(self.p, self.mem, a)
            t = dr.decode(self.p, w)[0].split()
            out.append((a, t))
            if w == RET_L:
                return out
            if s["kind"] or s["call"] is not None or s["tail"] is not None:
                return None
            if (w & 0o177400) == 0o124000 and len(s["next"]) == 1:
                a = s["next"][0]
            elif s["next"] == [a + 1] or (len(s["next"]) == 2 and a + 1 in s["next"] and
                                          ((w & 0o177400) in self.p.jump8 or t[0] == "MIN")):
                a += 1
            else:
                return None
        return None

    def _cell_value(self, a):
        """the word a P-relative memory reference at a names (SUB *+d): its value, None when not known"""
        w = self.mem.get(a)
        if w & 0o3400:
            return None
        c = wrap(a, a + dr.signed8(w & 0o377))
        return None if c in self.written else self.mem.get(c)

    def is_enter(self, a):
        """(s, k, limit) when the code at a is ENTER's shape: LDA s,B; SUB *+d (the limit); a conditional jump; LDX s,B;
        STD ,X with D and X not written since a and since the LDX; no later store into word 1 of the frame and no
        write of X before AAX k; STX s,B; EXIT, with B and L not written on the way. None else"""
        memo = self.__dict__.setdefault("enter_memo", {})
        if a in memo:
            return memo[a]
        memo[a] = None
        mp = self._main_path(a)
        if not mp:
            return None
        s = lim = None
        ix = isd = None
        for i, (x, t) in enumerate(mp):
            if {"B", "L"} & self._regs_written(x):
                return None
            if s is None and len(t) == 2 and t[0] == "LDA" and t[1].endswith(",B"):
                s = t[1][:-2]
            elif s is not None and lim is None and t[0] == "SUB" and len(t) == 2 and t[1].startswith("*"):
                lim = self._cell_value(x)
            elif s is not None and ix is None and t == ["LDX", s + ",B"]:
                ix = i
            elif ix is not None and isd is None and t == ["STD", ",X"]:
                isd = i
                break
        if None in (s, lim, ix, isd):
            return None
        if any("D" in self._regs_written(x) for (x, _t) in mp[:isd]):
            return None
        if any("X" in self._regs_written(x) for (x, _t) in mp[ix + 1:isd]):
            return None
        k = None
        for (x, t) in mp[isd + 1:]:
            if len(t) == 2 and t[0] == "AAX":
                k = int(t[1], 8) if re.match(r"^[0-7]+$", t[1]) else None
                rest = mp[mp.index((x, t)) + 1:]
                break
            if "X" in self._regs_written(x):
                return None
            if t[0] in STORES and len(t) == 2 and t[1].endswith(",X"):
                dsp = t[1][:-2] or "0"
                if not re.match(r"^[0-7]+$", dsp):
                    return None
                if int(dsp, 8) <= 1 < int(dsp, 8) + WIDTH.get(t[0], 1):
                    return None  # word 1 (the stored L) written again
        else:
            return None
        if not k or not any(t == ["STX", s + ",B"] for (_x, t) in rest):
            return None
        memo[a] = (-int(s[1:], 8) if s.startswith("-") else int(s, 8), k, lim)
        return memo[a]

    def is_leave(self, a):
        """(s, k, base, m) when the code at a is a LEAVE shape: LDA s,B; AAA -k; STA s,B; COPY SA DX (A not written
        between); SUB *+d (the base); then m words MIN 1,X and no other write of X or of word 1 of the frame; LDD ,X;
        COPY SD DL with D not written between; no write of L after it; EXIT; B not written on the way. P := word 1
        of the frame + m. None else"""
        memo = self.__dict__.setdefault("leave_memo", {})
        if a in memo:
            return memo[a]
        memo[a] = None
        mp = self._main_path(a)
        if not mp:
            return None
        if any("B" in self._regs_written(x) for (x, _t) in mp):
            return None
        i0 = next((i for i, (_x, t) in enumerate(mp) if len(t) == 2 and t[0] == "LDA" and t[1].endswith(",B")), None)
        if i0 is None or i0 + 3 >= len(mp):
            return None
        s = mp[i0][1][1][:-2]
        t1, t2, t3 = mp[i0 + 1][1], mp[i0 + 2][1], mp[i0 + 3][1]
        if not (len(t1) == 2 and t1[0] == "AAA" and re.match(r"^-[0-7]+$", t1[1]) and t2 == ["STA", s + ",B"]
                and t3 == ["COPY", "SA", "DX"]):
            return None
        k = int(t1[1][1:], 8)
        base, m, i4 = None, 0, None
        for i in range(i0 + 4, len(mp)):
            x, t = mp[i]
            if t == ["LDD", ",X"]:
                i4 = i
                break
            if base is None and t[0] == "SUB" and len(t) == 2 and t[1].startswith("*"):
                base = self._cell_value(x)
            if t == ["MIN", "1,X"]:
                m += 1
                continue
            if {"X", "L"} & self._regs_written(x):
                return None
            if t[0] in STORES and len(t) == 2 and t[1].endswith(",X"):
                dsp = t[1][:-2] or "0"
                if not re.match(r"^[0-7]+$", dsp) or int(dsp, 8) <= 1 < int(dsp, 8) + WIDTH.get(t[0], 1):
                    return None
            elif t[0] in STORES and (len(t) != 2 or not re.match(r"^-?[0-7]+,B$", t[1])):
                return None  # a store whose address is not known may hit the frame
        if i4 is None or base is None:
            return None
        i5 = None
        for i in range(i4 + 1, len(mp)):
            x, t = mp[i]
            if t == ["COPY", "SD", "DL"]:
                i5 = i
                break
            if {"D", "L"} & self._regs_written(x):
                return None
        if i5 is None:
            return None
        if any("L" in self._regs_written(x) for (x, _t) in mp[i5 + 1:-1]):
            return None
        memo[a] = (-int(s[1:], 8) if s.startswith("-") else int(s, 8), k, base, m)
        return memo[a]

    @staticmethod
    def _e_pages(h):
        """the 1K pages a stack holder ('e', s, k, limit) covers: the limit's and the frame above it"""
        return {h[3] >> 10, (h[3] + h[2] - 1) >> 10}

    def leave_returns(self, target, v):
        """the returns of a far jump or call to target when target is a LEAVE shape and v holds an ENTER frame of the
        same pointer and size whose base lies in the stack's pages: {'L+n'}; None when this does not apply"""
        hs = {k for k in v if isinstance(k, tuple) and (k[0] == "e" or (k[0] == "+" and k[2][0] == "e"))}
        if not hs or target < 0:
            return None
        lv = self.is_leave(target)
        if lv is None:
            return None
        out = set()
        for k in hs:
            h, n = (k[2], k[1]) if k[0] == "+" else (k, 0)
            if (h[1], h[2]) == (lv[0], lv[1]) and lv[2] >> 10 in self._e_pages(h) and n + lv[3] <= L_OFF_MAX:
                out.add("L+%d" % (n + lv[3]))
        return out or None

    def l_after_call(self, callee, v):
        """where the caller's L is held after a call: registers are lost (the call writes L, the called code may
        write any register); a word stays when the called code is shown not to write it (and not to store to an
        address that is not known); a word of the B block stays when the called code also leaves B alone"""
        if callee < 0:
            return frozenset()
        mw, bw, wb, unk = self.callee_effects(callee)
        kept = self.callee_regs(callee)
        out = set()
        for k in v:
            h = k[2] if isinstance(k, tuple) and k[0] == "+" else k
            if not isinstance(h, tuple):
                if kept is not None and h in ("A", "D", "T", "X", "B") and h not in kept:
                    out.add(k)  # a register the called code is shown not to write (callee_regs)
                continue
            if unk:
                continue
            if h[0] == "m" and h[1] not in mw:
                out.add(k)
            if h[0] == "b" and not wb and h[1] not in bw:
                out.add(k)
            if h[0] == "e" and not wb and h[1] not in bw and not any(x >> 10 in self._e_pages(h) for x in mw):
                # an ENTER frame stays when the called code leaves B, the stack pointer s,B and the stack's pages
                # alone (a called ENTER or LEAVE writes through ,X, so it is a store not known: unk)
                out.add(k)
        return frozenset(out)

    def writes_w4(self, entry):
        """can code entered at entry write word 4 of the B frame it was called with (B not changed on the way, into
        the code it calls too)? STZ/STA/STT/STX/STD/STF on 4,B (STD 3,B, STF 2,B and 3,B cover it too); MIN 4,B is
        the return-offset count and is not counted. Checked for the resident WDATA 003533 STA 4,B, BRELE 010653
        STZ 4,B and COMEN 027075 STA 4,B: no framed path of L07 006-S3FS calls them with B still its frame."""
        if entry in self.w4_memo:
            return self.w4_memo[entry]
        self.w4_memo[entry] = False  # a loop back to entry adds nothing
        seen, todo, hit = set(), [entry], False
        while todo and not hit:
            a = todo.pop()
            if a in seen:
                continue
            seen.add(a)
            w = self.mem.get(a)
            if w is None:
                continue
            t = dr.decode(self.p, w)[0].split()
            if len(t) == 2 and t[0] != "MIN" and ((t[0] in STORES and t[1] == "4,B") or (t[0] == "STD" and t[1] == "3,B")
                                                  or (t[0] == "STF" and t[1] in ("2,B", "3,B"))):
                hit = True
                break
            if self.writes_reg(a, "B"):
                continue
            s = self.st(a)
            if s["kind"]:
                continue
            todo += s["next"]
            if s["tail"] is not None and s["tail"] >= 0:
                todo.append(s["tail"])
            if s["call"] is not None and s["call"] >= 0:
                if self.writes_w4(s["call"]):
                    hit = True
                    break
                todo += self.after_call(a, s)
        self.w4_memo[entry] = hit
        return hit

    def text_end(self, entry):
        """the end byte when the routine at entry reads a text that stands after its call and returns past it, else
        None. Read from the code, the shape of 006-S3FS OUTRC (040730): it opens a frame (frame_entry), and from there
        LDX 4,B (054404) then LDA ,X 0 (046000) read the word at the return word; SAT n (171000+n) then SKP DA UEQ ST
        (142065) then JMP to MIN 4,B (040404) on to a far jump to SPOP (is_spop) is the exit when a byte equals n; every
        other path also counts MIN 4,B and loops back. So the call returns to the word after the first word that holds
        the byte n (high or low byte; OUTRC compares the high byte after SAD SHR 10, then the low byte).
        Every SAT n before such an exit must give the same n, and the exit must exist for both bytes (two exits)."""
        memo = self.__dict__.setdefault("text_memo", {})
        if entry in memo:
            return memo[entry]
        memo[entry] = None
        f0 = self.frame_entry(entry)
        if f0 is None:
            return None
        ws = [self.mem.get(x) for x in range(f0, f0 + 64)]
        if None in ws:
            ws = ws[:ws.index(None)]  # the end of the image: the words up to it
        # only the words the flow from f0 reaches inside the 64 (a call goes on at P+1 here, a far jump or a return
        # ends the path): TWODE 040704 ends in JMP I before OUTRC's words and must not take OUTRC's shape
        own, todo = set(), [f0]
        while todo:
            y = todo.pop()
            if y in own or not f0 <= y < f0 + len(ws):
                continue
            own.add(y)
            s = self.st(y)
            if s["kind"] or s["tail"] is not None:
                continue
            todo += s["next"]
            if s["call"] is not None:
                todo.append(y + 1)
        rd = any(ws[i] == 0o054404 and 0o046000 in ws[i + 1:i + 3] and f0 + i in own for i in range(len(ws) - 3))
        ends, exits = set(), 0
        for i in range(1, len(ws) - 1):
            if f0 + i in own and ws[i] == 0o142065 and (ws[i + 1] & 0o177400) == 0o124000:
                # T's value at the SKP: the nearest SAT n before it, no other write of T between (OUTRC: SAT 47 at
                # 040735 for the high byte at 040743, SAT 47 at 040762 right before the low byte's SKP)
                sat = None
                for j in range(i - 1, max(-1, i - 10), -1):
                    if (ws[j] & 0o177400) == 0o171000:
                        sat = ws[j] & 0o377
                        break
                    if self.writes_reg(f0 + j, "T"):
                        break
                if sat is None:
                    continue
                d = ws[i + 1] & 0o377
                t = f0 + i + 1 + (d - 256 if d > 127 else d)
                if self.mem.get(t) != 0o040404:
                    continue
                # the path after the MIN 4,B: straight words to a far jump to SPOP
                ok = False
                for y in range(t + 1, t + 4):
                    s = self.st(y)
                    if s["tail"] is not None:
                        ok = s["tail"] >= 0 and s["cell"] not in self.written and is_spop(self.p, self.mem, s["tail"])
                        break
                    if s["kind"] or s["call"] is not None:
                        break
                if ok:
                    ends.add(sat)
                    exits += 1
        if rd and len(ends) == 1 and exits >= 2:
            memo[entry] = ends.pop()
        return memo[entry]

    def text_after(self, a, n):
        """the words of the text after the call at a that ends at the first word holding byte n, or None (none in
        256 words)"""
        for k in range(1, 257):
            w = self.mem.get(a + k)
            if w is None:
                return None
            if (w >> 8) == n or (w & 0o377) == n:
                return list(range(a + 1, a + k + 1))
        return None

    def after_call(self, a, s, stack=()):
        if s["call"] < 0 or (s["cell"] is not None and s["cell"] in self.written):
            return [a + 1] if self.assume_return else []
        n = self.text_end(s["call"])
        if n is not None:
            tx = self.text_after(a, n)
            if tx is not None:
                return [tx[-1] + 1]
        r = self.returns(s["call"], stack)
        # an offset L+n that some path of the called code returns to is proved reachable, also when other paths are
        # not known ('open'); only with no proved offset does the strict walk stop here
        out = []
        if "open" in r and self.assume_return:
            out.append(a + 1)
        for x in r:
            if x.startswith("L+"):
                out.append(a + 1 + int(x[2:]))
        return sorted(set(out))

    def closure(self, entries):
        """(code words, data words {addr: reason}, open [(addr, why)], stops [(addr, why)]) reached from entries"""
        code, data, opens, stops = set(), {}, [], []
        todo = list(entries)
        first = set(entries)
        while todo:
            a = todo.pop()
            if a in code:
                continue
            if a in self.cell_words and a not in first:
                self.cell_hits.add(a)  # a pointer cell of a reached JPL I / JMP I (cell_words): not walked
                continue
            s = self.st(a)
            if s["kind"] == "stop":
                stops.append((a, s["why"]))
                continue
            code.add(a)
            for (t, n) in s["reads"] + s["writes"]:
                for k in range(n):
                    data.setdefault(wrap(t, t + k), "pointer cell" if t == s["cell"] else "operand")
            if s["kind"] == "open":
                opens.append((a, s["why"]))
                continue
            todo += [a + 1] if a in self.framed_min else s["next"]
            if s["tail"] is not None:
                if s["tail"] >= 0 and s["cell"] not in self.written:
                    todo.append(s["tail"])
                else:
                    opens.append((a, "far jump through a cell whose value is not known"))
            if s["call"] is not None:
                if s["call"] >= 0 and (s["cell"] is None or s["cell"] not in self.written):
                    todo.append(s["call"])
                    nx = self.after_call(a, s)
                    tn = self.text_end(s["call"])
                    for x in (self.text_after(a, tn) or []) if tn is not None else []:
                        data.setdefault(x, "inline text read by the called code (text_end)")
                    if "open" in self.returns(s["call"]):
                        opens.append((a, ASSUMED if self.assume_return else
                                      "the called code's returns are not known"))
                    elif not nx:
                        opens.append((a, "the called code does not return"))
                    todo += nx
                else:
                    opens.append((a, ASSUMED if self.assume_return else "call through a cell whose value is not known"))
                    todo += self.after_call(a, s)
        return code, data, opens, stops


def run(p, mem, proved, starts, assume_return=False):
    """the walk with the written cells settled: walk, collect the cells reached code writes, walk again until the set
    no longer grows. Returns the final state."""
    wk = Walk(p, mem, assume_return)
    cell_sets = {frozenset()}
    while True:
        nmin = len(wk.framed_min)
        for e in proved:
            wk.returns(e)  # finds the framed MIN 4,B words of entries no reached code calls
        code, data, opens, stops = wk.closure(proved)
        from_proved = set(code)
        accepted, refused = [], {}
        for s0 in sorted(starts):
            if s0 in code:
                accepted.append(s0)
                continue
            c2, d2, o2, st2 = wk.closure([s0])
            why = None
            if st2:
                why = "the walk meets %06o: %s" % st2[0]
            elif [o for o in o2 if o[1] != ASSUMED]:
                # a path whose end is not known (a computed jump, a call whose returns are not known): the start is not
                # shown to be a routine that ends
                why = "the walk has an open path at %06o: %s" % [o for o in o2 if o[1] != ASSUMED][0]
            elif any(x in data and x not in code for x in c2):
                # a word the proved code reads as data AND reaches as code (a call target whose address a literal
                # holds, 003752) is no conflict: only a word read as data and never reached as code
                why = "the walk reaches %06o, which the proved code reads or writes as data" % min(
                    x for x in c2 if x in data and x not in code)
            elif any(x in d2 and x not in code for x in c2):
                why = "the walk reaches %06o, which its own code reads or writes as data" % min(
                    x for x in c2 if x in d2 and x not in code)
            elif s0 in data and s0 not in code:
                why = "the proved code reads or writes it as data"
            if why:
                refused[s0] = why
                continue
            accepted.append(s0)
            code |= c2
            for k, v in d2.items():
                data.setdefault(k, v)
            opens += o2
        cells = set()
        for a in code:
            s = wk.st(a)
            if s["cell"] is not None and (s["call"] is not None or s["tail"] is not None):
                cells.add(s["cell"])
        if cells != wk.cell_words:
            # the pointer cells changed: walk again before any write of this pass is kept, so that no word walked
            # past a cell (006-S3FS 167327 STZ *-143, after the cell 167322) counts as writing a cell. The cells are
            # those of this pass's code (not a union: a cell read only by words an earlier pass walked past a cell
            # is no cell); a set of cells met twice is a loop the walk cannot settle, and it stops loudly
            key = frozenset(cells)
            if key in cell_sets:
                raise RuntimeError("segment-walk: the pointer cells do not settle (%d sets)" % len(cell_sets))
            cell_sets.add(key)
            wk.cell_words = set(cells)
            wk.cell_hits.clear()
            wk.cache.clear()
            wk.ret_memo.clear()
            wk.w4_memo.clear()
            wk.eff_memo.clear()
            wk.exr_win.clear()
            wk.exr_region.clear()
            wk.__dict__.pop("enter_memo", None)  # is_enter / is_leave read cells, which depend on wk.written
            wk.__dict__.pop("leave_memo", None)
            continue
        written = set()
        for a in code:
            s = wk.st(a)
            for (t, n) in s["writes"]:
                for k in range(n):
                    written.add(wrap(t, t + k))
        bad = set()
        for a in code:
            s = wk.st(a)
            succ = list(s["next"]) + [x for x in (s["tail"], s["call"]) if x is not None and x >= 0]
            if s["call"] is not None and s["call"] >= 0:
                succ += wk.after_call(a, s)
            for e, lo in wk.exr_win.items():
                if e in code and any(lo < x <= e and not (x == a + 1 and lo <= a < e) for x in succ):
                    bad.add(e)
            for e, (lo, region) in wk.exr_region.items():
                if e in code and a not in region and any(x in region and x != lo for x in succ):
                    bad.add(e)
        if written <= wk.written and bad <= wk.exr_bad and len(wk.framed_min) == nmin:
            return wk, code, data, opens, stops, accepted, refused, from_proved
        wk.written |= written
        wk.exr_bad |= bad
        wk.cell_hits.clear()
        wk.cache.clear()
        wk.ret_memo.clear()
        wk.w4_memo.clear()
        wk.eff_memo.clear()
        wk.exr_win.clear()
        wk.exr_region.clear()
        wk.__dict__.pop("enter_memo", None)
        wk.__dict__.pop("leave_memo", None)


def final_cells(wk, code):
    """the pointer cells of the JPL I / JMP I words in code (run's cells, read again from the final code)"""
    out = set()
    for a in code:
        s = wk.st(a)
        if s["cell"] is not None and (s["call"] is not None or s["tail"] is not None):
            out.add(s["cell"])
    return out


def browser_check(p, mem, kb, seg):
    """Our decoder and step against the browser's own lines of the segment's routines and of the resident common
    code: every code line's target ('-> N' a jump, '(N) = V' a pointer cell and its value, '= N' an operand). Returns
    (lines compared, differences)."""
    n, diff = 0, []
    for r in kb["routines"]:
        sg = r.get("segment") or ""
        if sg != seg:
            continue
        lo_only = sg.startswith("resident")
        for ln in r.get("lines", []):
            if ln["kind"] != "code":
                continue
            a = int(ln["addr"], 8)
            if lo_only and a >= mem.lo:
                # a resident word at or above the segment's load address is not mapped in this segment's page table
                continue
            if int(ln["word"], 8) != mem.get(a):
                diff.append("%06o: word %s, ours %s" % (a, ln["word"], mem.get(a)))
                continue
            n += 1
            t = ln.get("target") or ""
            s = step(p, mem, a)
            m = re.match(r"^-> ([0-7]+)$", t)
            if m:
                want = int(m.group(1), 8)
                got = s["next"][:1] if (mem.get(a) & 0o174000) == 0o124000 else s["next"][:1]
                ok = want in s["next"] or s["call"] == want
                if not ok:
                    diff.append("%06o %s: browser -> %06o, ours next %s call %s" % (
                        a, ln["text"], want, ["%06o" % x for x in s["next"]], s["call"]))
                continue
            m = re.match(r"^\(([0-7]+)\) = ([0-7]+)$", t)
            if m:
                cell, val = int(m.group(1), 8), int(m.group(2), 8)
                if s["cell"] != cell or mem.get(cell) != val:
                    diff.append("%06o %s: browser (%06o) = %06o, ours cell %s" % (a, ln["text"], cell, val, s["cell"]))
                continue
            m = re.match(r"^= ([0-7]+)$", t)
            if m:
                want = int(m.group(1), 8)
                if not any(x == want for x, _n in s["reads"] + s["writes"]):
                    diff.append("%06o %s: browser = %06o, ours %s" % (a, ln["text"], want, s["reads"] + s["writes"]))
                continue
    return n, diff


def before_kind(p, word, cls_before, is_number):
    """what stands in front of a run of number words the walk does not reach: (text, the word decoded)"""
    t = dr.decode(p, word)[0] if word is not None else ""
    head = "(code only if calls return) " if cls_before in ("code if calls return", "both if calls return") else ""
    if cls_before == "not reached":
        if is_number:
            return "after a word not reached", t
        return "after a word not reached (not a number line: a statement or declaration of the text)", t
    if cls_before == "data":
        return "after a data word", t
    mn = t.split()
    if word == RET_L:
        return head + "after EXIT", t
    if mn and mn[0] == "JMP" and "I" in mn[1:]:
        return head + "after a far jump (JMP I)", t
    if mn and mn[0] == "JMP":
        return head + "after a direct jump (JMP)", t
    return head + "after code", t


def not_reached_runs(p, number_addrs, cls, word_at, piece_of):
    """walk-not-reached.txt: the runs of words the whole text writes as numbers (number_addrs) that the walk does not
    reach (class not reached), one line each: first-last, words, the piece's name, what stands in front of the run"""
    out = []
    xs = sorted(x for x in number_addrs if cls.get(x, "not reached") == "not reached")
    k = 0
    while k < len(xs):
        j = k
        while j + 1 < len(xs) and xs[j + 1] == xs[j] + 1:
            j += 1
        lo, hi = xs[k], xs[j]
        b = lo - 1
        why, t = before_kind(p, word_at(b), cls.get(b, "not reached"), b in number_addrs)
        out.append("%06o-%06o %5d %-8s %s; word before: %06o %s" % (lo, hi, hi - lo + 1, piece_of(lo), why, b, t))
        k = j + 1
    return out


def write_not_reached(a, p, mem, cls):
    """--not-reached TEXT: the whole text compiled by our npl and assembled by our mac at the segment's start
    (disk-reverse whole_line_addresses); every line that is a number ("*153122") gives its word's address"""
    text = open(a.not_reached, encoding="latin-1").read()
    # the reason comments disk-reverse writes after a * line are no part of the words
    text = "\n".join(strip_reason(ln) for ln in text.split("\n"))
    work = a.o + ".lines"
    r = dr.whole_line_addresses(a, text, mem.lo, work)
    if r is None or r[2] != 0:
        print("--not-reached: the text did not compile", file=sys.stderr)
        return 1
    l2a = r[0]
    nums = set()
    for i, ln in enumerate(text.split("\n")):
        x = l2a.get(i + 1)
        if x is not None and number_word(ln) is not None and mem.get(x) == number_word(ln):
            nums.add(x)
    names = []
    if a.entries:
        for e in json.load(open(a.entries))["pieces"]:
            names.append((int(e["first"], 8), int(e["last"], 8), (e.get("names") or [""])[0] or ""))

    def piece_of(x):
        for lo, hi, nm in names:
            if lo <= x <= hi:
                return nm
        return ""
    lines = not_reached_runs(p, nums, cls, mem.get, piece_of)
    with open(a.not_reached_out, "w", encoding="latin-1", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    for fn in os.listdir(work):
        os.remove(os.path.join(work, fn))
    os.rmdir(work)
    print(json.dumps({"number words not reached": sum(int(ln.split()[1]) for ln in lines), "runs": len(lines)}),
          file=sys.stderr)
    return 0


# the emulator trace (006-S3FS measurement folder, trace-L07.md): a fetch is counted only where the fetched word equals
# the segment's word, but the trace line has no page table. A word that ran on level 1 only is code (it ran); the 5
# words seen on other levels and 056250 (one fetch, the weakest hit) are GUESS, NOT VALIDATED and are not taken.
EXECUTED_NOT_PROVED = (0o056250,)


def read_physical(path):
    """physical-L07.txt: '# ' comment lines, then one 'address word' pair (octal) per line"""
    out = {}
    for ln in open(path):
        t = ln.split()
        if t and not t[0].startswith("#"):
            out[int(t[0], 8)] = int(t[1], 8)
    return out


def read_executed(path):
    """the addresses of trace-executed.txt ("address count levels", octal) that ran on level 1 only"""
    out = []
    for ln in open(path):
        t = ln.split()
        if len(t) < 3 or ln.startswith("#"):
            continue
        x = int(t[0], 8)
        if t[2] == "1" and x not in EXECUTED_NOT_PROVED:
            out.append(x)
    return out


def number_word(ln):
    """the value of a number word line of the text ("*153122"), also indented or after a label as disk-reverse's
    layout_text writes it ("L1:    *153122"); None for any other line"""
    m = re.match(r"^(?:[A-Z0-9]+:)?\s*\*([0-7]+)\s*$", ln)
    return int(m.group(1), 8) if m else None


def strip_reason(ln):
    """a * line of the text without the reason comment disk-reverse writes after it, also when the * line is indented
    or follows a label (layout_text); any other line as it is"""
    if re.match(r"^(?:[A-Z0-9]+:)?\s*\*", ln):
        return ln.split(" % ")[0].rstrip()
    return ln


FENTR_MID = (0o146145, 0o146131)  # COPY SL DA, COPY SB DD: words 2 and 3 of the real sources' FENTR macro (05-SSCOM)


def _sdisp(w):
    d = w & 0o377
    return d - 0o400 if d & 0o200 else d


def fentr_cells(mem, a):
    """the two cells the FENTR prologue at a names (STD I (ASTCK; COPY SL DA; COPY SB DD; SAB n; JPL I (SPUSH, the macro of
    05-SSCOM), as the values in them; None when the five words at a are not that prologue"""
    w = [mem.get(a + k) for k in range(5)]
    if None in w:
        return None
    if (w[0] & 0o177400) != 0o021000 or (w[1], w[2]) != FENTR_MID or (w[3] & 0o177400) != 0o170000             or (w[4] & 0o177400) != 0o135000:
        return None
    c0, c4 = mem.get(a + _sdisp(w[0])), mem.get(a + 4 + _sdisp(w[4]))
    if c0 is None or c4 is None:
        return None
    return (c0, c4)


def prologue_starts(mem, starts, spans):
    """symbol-list starts that are code by their words: the start lies inside a proved routine (spans: (first, last) of
    the routine pieces of --entries), its five words are the FENTR prologue, and the prologue's cells hold the same
    values (ASTCK, SPUSH) as the prologue at the routine's own entry. Such a start is an entry of that routine like the
    proved one (IDEAB 061057 and DEABB 061101 inside MDEAB 061044, FILSYS-SYMBOLS: the same words as MDEAB's and SDEAB's
    prologues, which the walk reaches)."""
    out = []
    for s0 in sorted(starts):
        for (lo, hi) in spans:
            if lo < s0 <= hi:
                own = fentr_cells(mem, lo)
                if own is not None and fentr_cells(mem, s0) == own:
                    out.append(s0)
                break
    return out


def read_routine_spans(path):
    """(first, last) of each proved routine piece of disk-reverse's SEG.json"""
    doc = json.load(open(path))
    return sorted((int(e["first"], 8), int(e["last"], 8)) for e in doc["pieces"]
                  if e["kind"] == "routine" and e.get("status") in ("npl", "npl with * lines"))


def read_entries(path):
    doc = json.load(open(path))
    return sorted(int(e["first"], 8) for e in doc["pieces"]
                  if e["kind"] == "routine" and e.get("status") in ("npl", "npl with * lines"))


def main():
    ap = argparse.ArgumentParser()
    for opt in ("--mac", "--kb", "--carve", "--segment", "--symbols", "-o"):
        ap.add_argument(opt, required=True)
    ap.add_argument("--executed", action="append", help="trace-executed.txt of the emulator trace: every word that ran "
                    "on level 1 is an entry like a proved one (read_executed); may be given more than once, one file "
                    "per trace")
    ap.add_argument("--physical", help="words of physical memory read on the running machine (read_physical): "
                    "the words fetched after a POF")
    ap.add_argument("--entries",help="disk-reverse's SEG.json: the proved routine entries")
    ap.add_argument("--not-reached", help="disk-reverse's SEG.npl: list its number words the walk does not reach "
                    "(needs --npl and --not-reached-out)")
    ap.add_argument("--npl", help="with --not-reached: our npl")
    ap.add_argument("--not-reached-out", help="with --not-reached: the list to write (walk-not-reached.txt)")
    ap.add_argument("--enter-leave-outte", metavar="SEG", help="the ENTER/LEAVE/OUTTE rule (b_call_rule), off by "
                    "default: JPL I -37,B / -36,B / -35,B are walked as calls to the words SEG (a carved segment, e.g. "
                    "045-S3ISYS) holds at 144141 / 144142 / 144143. NOT PROVED: it takes B = 144200 at every such JPL "
                    "and SEG's page as page table 7's page at 144000 (seen in one run of nd100x only)")
    ap.add_argument("--window", action="append", metavar="LO-HI=SEG", help="the window rule (window_rule), off by "
                    "default: while walking, the words at LO-HI (octal) are SEG's (a carved segment, e.g. "
                    "026000-027777=041-S3IMED), so calls and jumps there are walked in them; code found there is not "
                    "a class of this segment's words. NOT PROVED: SEG's words mapped there whenever this segment runs "
                    "(seen in one run of nd100x only); may be given more than once")
    a = ap.parse_args()
    if a.not_reached and not (a.npl and a.not_reached_out):
        ap.error("--not-reached needs --npl and --not-reached-out")
    p = dr.load_perm(a.mac)
    imgs = dr.km.load_images(a.carve)
    seg_img = imgs[a.segment]
    res = next((v for k, v in imgs.items() if k.startswith("resident ")), None)
    mem = Memory(seg_img, res, read_physical(a.physical) if a.physical else None)
    if a.enter_leave_outte:
        mem.b_calls = b_call_rule(imgs[a.enter_leave_outte])
    for spec in a.window or []:
        mem.windows.append(window_rule(spec, imgs, seg_img))
    kb = json.load(open(a.kb))
    proved = read_entries(a.entries) if a.entries else []
    executed = sorted({x for f in (a.executed or []) for x in read_executed(f)})
    proved = sorted(set(proved) | {x for x in executed if mem.lo <= x <= mem.hi})
    syms = dr.read_symbols(a.symbols)
    starts = [x for x in syms if mem.lo <= x <= mem.hi]
    # a symbol-list start inside a proved routine whose words are that routine's FENTR prologue is an entry like it
    pro = prologue_starts(mem, starts, read_routine_spans(a.entries)) if a.entries else []
    proved = sorted(set(proved) | set(pro))
    n, diff = browser_check(p, mem, kb, a.segment)
    nr, diffr = browser_check(p, mem, kb, "resident SINTRAN-DATA_commoncode")
    wk, code, data, opens, stops, accepted, refused, from_proved = run(p, mem, proved, starts)
    wl, code_l, data_l, opens_l, stops_l, acc_l, ref_l, from_l = run(p, mem, proved, starts, assume_return=True)
    # the frame-word-4 assumption checked: every reached word that writes word 4 of the B frame (STZ/STA/STT/STX/MIN 4,B,
    # STD 3,B or 4,B, STF 2,B to 4,B). MIN 4,B is the return-offset count itself; the others would change a return word
    w4 = {"MIN 4,B": [], "other": []}
    for x in sorted(code_l | code):
        t = dr.decode(p, mem.get(x))[0].split()
        if len(t) == 2 and ((t[0] in STORES and t[1] == "4,B") or (t[0] == "STD" and t[1] == "3,B") or
                            (t[0] == "STF" and t[1] in ("2,B", "3,B"))):
            w4["MIN 4,B" if t == ["MIN", "4,B"] else "other"].append("%06o %s" % (x, " ".join(t)))
    cls = {}
    for x in range(mem.lo, mem.hi + 1):
        c, cl, d = x in code, x in code_l, x in data or x in data_l
        if c and d:
            cls[x] = "both"
        elif c:
            cls[x] = "code"
        elif cl and d:
            cls[x] = "both if calls return"
        elif cl:
            cls[x] = "code if calls return"
        elif d:
            cls[x] = "data"
        else:
            cls[x] = "not reached"
    counts = {}
    for v in cls.values():
        counts[v] = counts.get(v, 0) + 1
    data_all = dict(data_l)
    data_all.update(data)
    doc = {"segment": a.segment, "generator": "tools/npl/segment-walk.py", "how": __doc__.strip(),
           "browser_check": {"segment lines compared": n, "segment differences": diff,
                             "resident lines compared": nr, "resident differences": diffr},
           "entries": {"proved": len(proved), "symbol-list starts": len(starts), "prologue starts": ["%06o" % x for x in pro], "accepted": len(accepted),
                       "accepted if calls return": len(acc_l),
                       "refused": {"%06o" % k: v for k, v in sorted(refused.items())},
                       "refused if calls return": {"%06o" % k: v for k, v in sorted(ref_l.items())}},
           "counts": counts,
           "resident code reached": len([x for x in code if x < mem.lo
                                         and not any(wlo <= x <= whi for (wlo, whi, _i) in mem.windows)]),
           "code words reached only from symbol-list starts": len([x for x in code if x >= mem.lo
                                                                     and x not in from_proved]),
           "written cells": len(wk.written),
           "frame word 4 written": w4,
           "open": sorted({"%06o %s" % (x, w) for x, w in opens if mem.lo <= x <= mem.hi}),
           "open if calls return": sorted({"%06o %s" % (x, w) for x, w in opens_l if mem.lo <= x <= mem.hi}),
           "stops": sorted({"%06o %s" % (x, w) for x, w in stops + stops_l}),
           "pointer cells not walked as code (cell_words)": sorted("%06o" % x for x in wk.cell_hits | wl.cell_hits),
           "pointer cells not read by the final code": sorted("%06o" % x for x in wk.cell_words - final_cells(wk, code)),
           "class": {"%06o" % x: v for x, v in cls.items() if v != "not reached"},
           "from_proved_entries": sorted("%06o" % x for x in from_proved if x >= mem.lo),
           "data_reason": {"%06o" % x: data_all[x] for x in sorted(data_all) if mem.lo <= x <= mem.hi}}
    if a.enter_leave_outte:
        # only with the rule on, so that a walk with it off writes the same file as before the rule existed
        doc["rule enter-leave-outte"] = {
            "from": a.enter_leave_outte, "NOT PROVED": "B = 144200 at every JPL I -37,B / -36,B / -35,B, and the "
            "segment's page is page table 7's page at 144000 while this segment runs (seen in one run only)",
            "targets": {"-%o,B" % -d: "%06o" % v for d, v in sorted(mem.b_calls.items())},
            "JPL words walked by the rule": len([x for x in code | code_l if wk.st(x).get("b_rule")
                                                 or wl.st(x).get("b_rule")])}
    if a.window:
        # only with the rule on, so that a walk with it off writes the same file as before the rule existed
        doc["rule window"] = {
            "windows": list(a.window), "NOT PROVED": "the named segment's words are mapped at the window whenever this "
            "segment runs (seen in one run only); they are not this segment's words and are never written into its text",
            "window words reached as code": {sp: len([x for x in code if lo <= x <= hi])
                                             for sp, (lo, hi, _i) in zip(a.window, mem.windows)},
            "window words reached as code if calls return": {sp: len([x for x in code_l if lo <= x <= hi])
                                                             for sp, (lo, hi, _i) in zip(a.window, mem.windows)},
            "window code words": {sp: sorted("%06o" % x for x in code if lo <= x <= hi)
                                  for sp, (lo, hi, _i) in zip(a.window, mem.windows)}}
    with open(a.o, "w") as f:
        json.dump(doc, f, indent=1)
    print(json.dumps({"browser lines": n, "browser differences": len(diff), "resident lines": nr,
                      "resident differences": len(diffr), "counts": counts, "accepted": len(accepted), "accepted if calls return": len(acc_l),
                      "refused": len(refused), "open": len(doc["open"]), "stops": len(doc["stops"])}),
          file=sys.stderr)
    if a.not_reached:
        return write_not_reached(a, p, mem, cls)
    return 0


if __name__ == "__main__":
    sys.exit(main())
