#!/usr/bin/env python3
"""segment-walk.py - our own control-flow walk of one carved SINTRAN segment's words.

    python3 -I tools/npl/segment-walk.py --mac MAC --kb KB.json --carve VERSION_DIR --segment SEG
            --symbols SEG.symbols.txt [--entries SEG.json] -o WALK.json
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
                            NOT PROVED (round 34 of the 006-S3FS README, for the owner): that no code outside the
                            reached words, and no store through ,X, ,B or I, writes the cell at run time.
                            Round 35 tried to prove it from the segment's disk SGSTA (word 6 of the segment record,
                            5WPM = bit 15; L07 006-S3FS 062001, no write permit). It does not hold yet, so the rule
                            is unchanged: a page with WPM = 0 cannot be written through paging (ND-06.014, page
                            table bit 15), but LDATX/STATX/STZTX/STDTX write physical memory whether paging is on
                            or off (ND-06.014 3.3.10), and the L07 words hold 118 such stores at displacement 6,
                            the SGSTA word (STATX 60, STZTX 60, STDTX 50/60, in 23 images), none of them ruled out.
  JPL (same addressing)     a call: the target is walked as an entry. The flow goes on at P+1 when the called code
                            can return to L (EXIT 146142, LEAVE, ELEAV, or a far jump to code that returns), at P+2
                            when it can return to L+1 (146542). When its returns are not known (a jump computed at
                            run time on its way), the flow does NOT go on: the words after the call stay not reached
                            and the call is listed under "open".
  JAP JAN JAZ JAF JPC JNC JXZ JXN (the jump8 class of the table)  P+d and P+1.
  SKP, BSKP, MIN            P+1 and P+2.
  EXIT, 146542              a return (to L, to L+1).
  LEAVE, ELEAV              open: P is loaded from the stack frame's LINK word (ND-06.029.1).
  EXR                       P+1 (and P+2 when a value is a skip) when every value of the register is proved from
                            the words before it and is a bit operation or a skip (Walk.exr_next); else open.
  EXR (exr_flow)            also P+1 when the register's values are carried through a loop from the first word nothing
                            above falls into, and every value is a bit operation, a skip or TRA (resident ERRFATAL).
  POF                       open: the next word is fetched from physical memory, which the words do not hold.
  any other register operation into P, JMP/JPL with ,X or ,B: not followed, listed under "open".
  any other memory reference P-relative: the word at P+d is data (two words for LDD/STD, three for LDF/STF and the
                            floating instructions); with I, P+d is a pointer cell and the word(s) it names are data.
  a word decode cannot write as an instruction, or the word 000000: the path stops, listed under "stops".
Entries: every proved routine entry (--entries, disk-reverse's SEG.json: pieces of kind routine) and every address of
the segment's symbol list. A symbol-list name proves a name, not code: its address is a walk candidate, kept only when
its own walk meets no stop, has no open path (every path ends in a proved return or in code already walked), and
reaches no word that the proved code or its own code reads or writes as data without reaching it as code; else the
start is refused by name with the reason. A symbol-list address inside a proved routine whose five words are that
routine's FENTR prologue (the same ASTCK and SPUSH cells; prologue_starts) is an entry like the proved one.
A pointer cell of a reached JPL I / JMP I that a path reaches (a skip or return offset onto a literal pool) is not
walked and is open. A store or load through a pointer cell (I P-relative) names a word not known (l_key).
Framed routines (COPY SL DA, a call of the push routine, L07 resident 003752, then a far jump to SPOP 003776): no
return is proved for them. SPOP runs ADD I and STA I through the cell 004007 (RTREF=004007, L07 SYMBOL-1-LIST) before
LDD 4,B reads the return word, and the words do not bound the value in RTREF, so they do not show that the store
misses the frame's words 4 and 5. MIN 4,B is an ordinary MIN (P+1 and P+2).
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
# LEAVE 140136 and ELEAV 140137 load P from the stack frame's LINK word (B-200), not from L (ND-06.029.1 ND-110
# Instruction Set, Stack Instructions, LEAVE and ELEAV). What LINK holds when they run is not in the words, so they are
# open (round 34 of the 006-S3FS README; before, they were returns to L like EXIT, after kb_flow.c kb_classify).
FRAME_LEAVE = (0o140136, 0o140137)
WIDTH = {"LDD": 2, "STD": 2, "LDF": 3, "STF": 3, "FAD": 3, "FSB": 3, "FMU": 3, "FDV": 3}
ASSUMED = "call: its return is not shown; the flow goes on at P+1 (the browser's rule)"
STORES = ("STZ", "STA", "STT", "STX", "STD", "STF", "MIN")
# POF turns paging off, so the word after it is fetched from physical memory at the same address (ND-06.014, POF/PON).
# Physical memory is not in the segment's words (the L07 resident ERRFATAL 000241 POF, 000243 JPL I to physical 031346
# was read on one running machine and given as a file of physical words until round 34 of the 006-S3FS README), so
# the path after a POF is open.
POF = 0o150404


def wrap(a, x):
    """address x in the 16-bit address space (a: the word that names it, kept for the callers)"""
    return x & 0xFFFF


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

    def __init__(self, seg_img, res_img):
        self.seg, self.res = seg_img, res_img
        self.lo = seg_img.base
        self.hi = seg_img.base + len(seg_img.words) - 1

    def get(self, x):
        if self.lo <= x <= self.hi:
            return self.seg.get(x)
        if self.res is not None and x < self.lo:
            return self.res.get(x)
        return None


def step(p, mem, a, cell_values=True):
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
    if w in FRAME_LEAVE:
        out.update(kind="open", why="%s: P from the stack frame's LINK word, not shown by the words" % text)
        return out
    if w == RET_L:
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
                # cell_values=False (the proved walk, round 37 of the 006-S3FS README): the cell's carved value is
                # not the target, because no word shows that nothing writes the cell at run time (point A)
                target = wrap(a, v) if v and cell_values else None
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
    if w == POF:
        out.update(kind="open", why="POF: the next word is fetched from physical memory, which the words do not hold")
        return out
    if 0o144000 <= w <= 0o147377 and w & 7 == 2:
        out.update(kind="open", why="P is set from a register (%s)" % text)
        return out
    out["next"] = [a + 1]
    return out


class Walk:
    def __init__(self, p, mem, assume_return=False, cell_values=True):
        # assume_return: a call whose returns are not shown goes on at P+1 all the same, as the browser's walk does
        # (kb_flow.c: "A call that never returns is not detected"). Words reached only that way are counted apart.
        self.p, self.mem, self.assume_return = p, mem, assume_return
        # cell_values=False: the proved walk. No JMP I / JPL I follows a cell's carved value, and no EXR value is
        # taken from the words (exr_next / exr_flow read register values loaded from words: the same point A)
        self.cell_values = cell_values
        self.cache = {}
        self.written = set()
        self.ret_memo = {}
        self.eff_memo = {}
        self.exr_win = {}  # EXR address: first word of the run its value is read from
        self.exr_bad = set()  # EXRs whose run a reached jump lands inside
        self.exr_region = {}  # EXR address: (first word, the words exr_flow read its values over)
        # the pointer cells of reached JPL I / JMP I (P-relative): words the reached code reads as an address to call
        # or jump to. A path onto one (a return offset or a skip that lands on the routine's literal pool) is not
        # walked as an instruction AND is open: the words do not show whether that path runs, so the word is not
        # code and the path is no proved end (cell_hits, and "open"). Until round 34 of the 006-S3FS README such a
        # path was dropped as if it never ran (L07 006-S3FS 056561-056575 through the skip of 056557 MIN 35,B,
        # 167321-167346 through 167317 CALL 034062).
        self.cell_words = set()
        self.cell_hits = set()
        # run(): the pointer cells of a swing that no final code reads, and the sets of the swing (empty: no swing)
        self.unsettled = set()
        self.unsettled_sets = []

    def st(self, a):
        if a not in self.cache:
            s = step(self.p, self.mem, a, self.cell_values)
            if s["kind"] == "open" and s["why"].startswith("EXR") and a not in self.exr_bad and self.cell_values:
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

    def returns(self, entry, stack=()):
        """how code entered at entry returns: a set of 'L+n' (n = 0, 1, ...: to the caller's L + n) and 'open' (not
        known). Without a frame: EXIT returns to L+0 and 146542 to L+1 only while L is still the caller's (no call and
        no write of L on the path before; else 'open'). A framed routine (push, then SPOP) gets no L+n from its frame:
        SPOP stores through RTREF before it reads the return word (the module's notes), so its far jump to SPOP is
        'open' like any far jump the caller's L is not proved for."""
        if entry in self.ret_memo:
            return self.ret_memo[entry]
        if entry in stack or len(stack) > 50:
            return {"open"}
        res = set()
        todo, seen = [(entry, frozenset(["L"]))], set()
        while todo:
            st0 = todo.pop()
            if st0 in seen:
                continue
            seen.add(st0)
            a, v = st0
            if a in self.cell_words and a != entry:
                res.add("open")  # a pointer cell of a reached JPL I / JMP I: whether it runs is not shown (cell_words)
                continue
            s = self.st(a)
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
                if s["call"] < 0 or "open" in self.returns(s["call"], stack + (entry,)):
                    res.add("open")
                nxt += self.after_call(a, s, stack + (entry,))
                v2 = self.l_after_call(s["call"], v)
            else:
                v2 = self.l_flow(a, v)
            todo += [(x, v2) for x in nxt]
        self.ret_memo[entry] = res
        return res

    def l_key(self, a):
        """the word a memory reference at a names, as a key: ('m', address) for direct P-relative, ('b', d) for d,B;
        None for I P-relative, ,X, ,B ,X, I ,B and the rest. With I the word is named by the cell's value at run time,
        and code that is not in the words can write a cell (SPOP's STA I through RTREF 004007, which no word of S3FS
        or of the resident words writes: round 30 of the 006-S3FS README). Until round 34 an I reference through a
        cell no reached code writes was taken as a reference to the cell's carved value."""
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
        return None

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
                out = drop(lambda h: isinstance(h, tuple) and h[0] == "b")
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
                out = drop(lambda h: isinstance(h, tuple) and h[0] == "b")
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
            out = drop(lambda h: isinstance(h, tuple) and h[0] == "b")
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
        return frozenset(out)

    def after_call(self, a, s, stack=()):
        if s["call"] < 0 or (s["cell"] is not None and s["cell"] in self.written):
            return [a + 1] if self.assume_return else []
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
                self.cell_hits.add(a)  # a pointer cell of a reached JPL I / JMP I (cell_words): not walked, open
                opens.append((a, "a pointer cell of a reached JPL I / JMP I: whether this path runs is not shown"))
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
            todo += s["next"]
            if s["tail"] is not None:
                if s["tail"] >= 0 and s["cell"] not in self.written:
                    todo.append(s["tail"])
                else:
                    opens.append((a, "far jump through a cell whose value is not known"))
            if s["call"] is not None:
                if s["call"] >= 0 and (s["cell"] is None or s["cell"] not in self.written):
                    todo.append(s["call"])
                    nx = self.after_call(a, s)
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


def run(p, mem, proved, starts, assume_return=False, cell_values=True):
    """the walk with the written cells settled: walk, collect the cells reached code writes, walk again until the set
    no longer grows. Returns the final state."""
    wk = Walk(p, mem, assume_return, cell_values)
    cell_sets = [frozenset()]
    union_mode = False
    while True:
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
        if union_mode:
            # after a swing the cells only grow: a cell the code of the union walk reads is added to the union
            cells = cells | wk.cell_words
        if cells != wk.cell_words:
            # the pointer cells changed: walk again before any write of this pass is kept, so that no word walked
            # past a cell (006-S3FS 167327 STZ *-143, after the cell 167322) counts as writing a cell. The cells are
            # those of this pass's code (not a union: a cell read only by words an earlier pass walked past a cell
            # is no cell).
            # A set of cells met twice is a swing (K05 006-S3FS: 281 and 278 cells, 154755, 155042 and 155044 come
            # and go; the only path to each one's reader runs through the cell word itself). The words do not show
            # which set holds, so neither is picked: the cells become the union of the sets of the swing. Blocking
            # more cells only removes paths, so the code of the union walk is reached under every set of the swing;
            # a word reached only under some of them lies past a word that reached code reads as a pointer cell, and
            # stays open (cell_hits). The cells of the union that no final code reads are named (unsettled)
            key = frozenset(cells)
            if not union_mode and key in cell_sets:
                swing = cell_sets[cell_sets.index(key):]
                cells = set().union(*swing)
                union_mode = True
                wk.unsettled_sets = swing
            else:
                cell_sets.append(key)
            wk.cell_words = set(cells)
            wk.cell_hits.clear()
            wk.cache.clear()
            wk.ret_memo.clear()
            wk.eff_memo.clear()
            wk.exr_win.clear()
            wk.exr_region.clear()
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
        if written <= wk.written and bad <= wk.exr_bad :
            if union_mode:
                wk.unsettled = wk.cell_words - final_cells(wk, code)
            return wk, code, data, opens, stops, accepted, refused, from_proved
        wk.written |= written
        wk.exr_bad |= bad
        wk.cell_hits.clear()
        wk.cache.clear()
        wk.ret_memo.clear()
        wk.eff_memo.clear()
        wk.exr_win.clear()
        wk.exr_region.clear()


def final_cells(wk, code):
    """the pointer cells of the JPL I / JMP I words in code (run's cells, read again from the final code)"""
    out = set()
    for a in code:
        s = wk.st(a)
        if s["cell"] is not None and (s["call"] is not None or s["tail"] is not None):
            out.add(s["cell"])
    return out


def browser_check(p, mem, kb, seg, same=None):
    """Our decoder and step against the browser's own lines of the segment's routines and of the resident common
    code: every code line's target ('-> N' a jump, '(N) = V' a pointer cell and its value, '= N' an operand). SAME:
    the segments whose carved words and base equal SEG's (disk-reverse.py equal_word_segments), their routines read
    as SEG's. Returns (lines compared, differences)."""
    n, diff = 0, []
    for r in kb["routines"]:
        sg = r.get("segment") or ""
        if sg not in (same or [seg]):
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


def proved_entries(entries, own, tables):
    """the entries whose address the segment's own symbol list names, or a word of an entry-address table holds
    (TABLES: disk-reverse's entry_table_starts, MCTAB; rounds 37 and 38 of the 006-S3FS README). A routine start of
    disk-reverse's SEG.json that rests only on the browser's walk (reached through a cell's carved value, point A) or
    only on a SYMBOL-1-LIST name (that list also holds plain numbers, SGSTA=000006) is no entry of the proved walk."""
    return sorted(x for x in entries if x in own or x in tables)


def read_entries(path):
    doc = json.load(open(path))
    return sorted(int(e["first"], 8) for e in doc["pieces"]
                  if e["kind"] == "routine" and e.get("status") in ("npl", "npl with * lines"))


def main():
    ap = argparse.ArgumentParser()
    for opt in ("--mac", "--kb", "--carve", "--segment", "--symbols", "-o"):
        ap.add_argument(opt, required=True)
    ap.add_argument("--entries",help="disk-reverse's SEG.json: the proved routine entries")
    ap.add_argument("--not-reached", help="disk-reverse's SEG.npl: list its number words the walk does not reach "
                    "(needs --npl and --not-reached-out)")
    ap.add_argument("--npl", help="with --not-reached: our npl")
    ap.add_argument("--not-reached-out", help="with --not-reached: the list to write (walk-not-reached.txt)")
    a = ap.parse_args()
    if a.not_reached and not (a.npl and a.not_reached_out):
        ap.error("--not-reached needs --npl and --not-reached-out")
    p = dr.load_perm(a.mac)
    imgs = dr.km.load_images(a.carve)
    seg_img = imgs[a.segment]
    res = next((v for k, v in imgs.items() if k.startswith("resident ")), None)
    mem = Memory(seg_img, res)
    kb = json.load(open(a.kb))
    proved = read_entries(a.entries) if a.entries else []
    syms = dr.read_symbols(a.symbols)
    starts = [x for x in syms if mem.lo <= x <= mem.hi]
    # a symbol-list start inside a proved routine whose words are that routine's FENTR prologue is an entry like it
    pro = prologue_starts(mem, starts, read_routine_spans(a.entries)) if a.entries else []
    proved = sorted(set(proved) | set(pro))
    n, diff = browser_check(p, mem, kb, a.segment, dr.equal_word_segments(a.carve, imgs, a.segment))
    nr, diffr = browser_check(p, mem, kb, "resident SINTRAN-DATA_commoncode")
    wk, code, data, opens, stops, accepted, refused, from_proved = run(p, mem, proved, starts)
    wl, code_l, data_l, opens_l, stops_l, acc_l, ref_l, from_l = run(p, mem, proved, starts, assume_return=True)
    # the proved walk: entries a list names only, no cell value, no EXR value (round 37 of the 006-S3FS README). Its
    # code words are the only ones disk-reverse writes as code (proved_code)
    tables = dr.entry_table_starts(imgs, kb, a.segment)[0]
    proved_p = sorted(set(proved_entries(proved, set(syms), tables)) | set(pro))
    _wp, code_p, _dp, opens_p, _sp, acc_p, ref_p, _fp = run(p, mem, proved_p, starts, cell_values=False)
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
           "resident code reached": len([x for x in code if x < mem.lo]),
           "code words reached only from symbol-list starts": len([x for x in code if x >= mem.lo
                                                                     and x not in from_proved]),
           "written cells": len(wk.written),
           "open": sorted({"%06o %s" % (x, w) for x, w in opens if mem.lo <= x <= mem.hi}),
           "open if calls return": sorted({"%06o %s" % (x, w) for x, w in opens_l if mem.lo <= x <= mem.hi}),
           "stops": sorted({"%06o %s" % (x, w) for x, w in stops + stops_l}),
           "pointer cells not walked as code (cell_words)": sorted("%06o" % x for x in wk.cell_hits | wl.cell_hits),
           "pointer cells not read by the final code": sorted("%06o" % x for x in wk.cell_words - final_cells(wk, code)),
           "class": {"%06o" % x: v for x, v in cls.items() if v != "not reached"},
           "proved_walk": {"entries": len(proved_p),
                           "entries not taken": ["%06o" % x for x in proved if x not in proved_p],
                           "symbol-list starts accepted": len(acc_p), "refused": len(ref_p),
                           "open": len({x for x, _w in opens_p if mem.lo <= x <= mem.hi})},
           "proved_code": sorted("%06o" % x for x in code_p if mem.lo <= x <= mem.hi),
           "from_proved_entries":sorted("%06o" % x for x in from_proved if x >= mem.lo),
           "data_reason": {"%06o" % x: data_all[x] for x in sorted(data_all) if mem.lo <= x <= mem.hi}}
    # a swing of the pointer cells (run): named only when there is one, so a walk without one writes what it wrote
    for nm, w in (("walk", wk), ("walk if calls return", wl), ("proved walk", _wp)):
        if w.unsettled_sets:
            doc["pointer cells that do not settle (%s)" % nm] = {
                "sets of the swing (sizes)": [len(x) for x in w.unsettled_sets],
                "cells taken as the union, read by no final code": sorted("%06o" % x for x in w.unsettled)}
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
