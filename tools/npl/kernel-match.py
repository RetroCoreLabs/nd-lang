#!/usr/bin/env python3
"""kernel-match.py - prove which routines of a carved SINTRAN image come from which NPL source lines.

    python3 -I tools/npl/kernel-match.py --npl NPL --mac MAC --kb KB.json --carve VERSION_DIR
            --units L:UNIT_DIR:SOURCE_DIR [--units J:UNIT_DIR:SOURCE_DIR ...]
            --work WORK_DIR -o OUT.json [--sample N SAMPLE.json] [--marks LIBRARY-MARKS.SYMB.TXT]
            [--symbols SYMBOL-1-LIST.SYMB.TXT --prelude integer|symbol|value|uses [--open-as default|disp]
             [--prelude-out PRELUDE.json]]

Inputs:
  NPL, MAC      our NPL compiler and MAC assembler (src/npl/compiler, src/mac).
  KB.json       the sintran-browser file of one version (src/sintran-browser): its routine list
                (start address, names, segment) and its symbol list are used.
  VERSION_DIR   the carved version folder in NDInsight (tools/sintran-segment-carver/versions/
                K-VSX-500, L-VSX-500 or M-VSX-500): segments/<seg>.bin + .meta.json, resident/.
  --units V:UNIT_DIR:SOURCE_DIR  compilable units (Unn.npl or Jnn.npl, made by tools/npl/clean-unit.py
                and add-prelude.py) and the original files they were made from (the n-th file of
                SOURCE_DIR in name order is unit n). V names the source version (L = the s3vs-4
                listing, J = the version J generation). Each unit line is mapped back to its original
                line; when that map cannot be proved line by line, the unit is not used.

The rule (a routine is linked to source only when all of it holds):
  1. one of the routine's names in the version's symbol list (5 characters) is a label defined in a
     unit (the "symbol" column of `mac -L`);
  2. the words from that label up to the end of its SUBR ... RBUS block (the last word the block's
     lines emit, the literal pool after RBUS included) are compared with the image words from the
     routine's start address; every word must be equal, except
  3. a word that is an address in our assembly (it moves when the unit is assembled 10000B higher)
     may differ, and only when
       a. it points inside the compared range and the image word is the same place in the image
          (our word + (routine start - our label address)), or
       b. it points at a label of the unit whose name has exactly ONE value in the version's symbol
          lists, and the image word is that value.
     No other word may differ. Everything not proved this way is kind "none", with the reason.
"""
import argparse
import bisect
import json
import os
import re
import subprocess
import sys

SHIFT = 0o10000  # the second assembly is placed this many words higher, to find the address words

ADDR_COL = re.compile(r'^"?[0-7]{6}( |$)')


# ---------------------------------------------------------------------------------------------
# Comparison of one routine (pure, unit tested)
# ---------------------------------------------------------------------------------------------

def compare_range(img0, img1, o, n, labels, kimg, start, syms):
    """Compare n words of our unit from our address o with the kernel image from start.

    img0/img1: our words (dict address -> word) assembled at origin 0 and at origin SHIFT.
    labels: name -> our address (origin 0). kimg: object with get(address) -> word or None.
    syms: name -> set of values in the version's symbol lists.
    Returns a dict: equal, words, relocated (list), first_difference, reason."""
    by_addr = {}
    for name, a in labels.items():
        by_addr.setdefault(a, []).append(name)
    delta = start - o
    relocated = []
    for i in range(n):
        w0 = img0.get(o + i, 0)
        w1 = img1.get(o + i + SHIFT, 0)
        k = kimg.get(start + i)
        if k is None:
            return {"equal": False, "words": n, "relocated": relocated, "first_difference": i,
                    "reason": "word %d (%06o) is outside the carved image" % (i, (start + i) & 0xFFFF)}
        is_addr = ((w1 - w0) & 0xFFFF) == SHIFT
        if not is_addr:
            if w0 == k:
                continue
            return {"equal": False, "words": n, "relocated": relocated, "first_difference": i,
                    "reason": "word %d at %06o: ours %06o, image %06o" % (i, (start + i) & 0xFFFF, w0, k)}
        # an address word
        if o <= w0 < o + n and ((w0 + delta) & 0xFFFF) == k:
            relocated.append({"offset": i, "target": "+%o in the range" % (w0 - o), "value": "%06o" % k})
            continue
        hit = None
        for name in by_addr.get(w0, []):
            vals = syms.get(name)
            if vals is not None and len(vals) == 1 and k in vals:
                hit = name
                break
        if hit is not None:
            relocated.append({"offset": i, "target": hit, "value": "%06o" % k})
            continue
        names = by_addr.get(w0, [])
        return {"equal": False, "words": n, "relocated": relocated, "first_difference": i,
                "reason": "word %d at %06o: address word to %s, image %06o does not resolve to it"
                          % (i, (start + i) & 0xFFFF, ",".join(names) or "an unnamed place", k)}
    return {"equal": True, "words": n, "relocated": relocated, "first_difference": None, "reason": None}


def clean_line(raw):
    """The text clean-unit.py makes of one original line, for comparison: parity bit off, CR off,
    the address column off, control characters off."""
    line = "".join(chr(ord(c) & 0x7F) for c in raw.rstrip("\r"))
    line = ADDR_COL.sub("", line)
    return "".join(c for c in line if ord(c) >= 0x20)


# one or more quotes: two lines carry two or three ('""065352' in 09-CDR2, '"""131435' in 24-SYMBOLIC-DEBUGGER);
# all are listing marks (each such mark follows a *" library-mark line or a command line, measured by the carving
# session over the 25 J listings)
LISTING_QUOTE = re.compile(r'^"+[0-7]{6}( |$)')


def listing_quote_lines(listing_lines):
    """1-based numbers of the listing lines that have a quote in front of the six-digit address column.
    In the version J listings (NDInsight SINTRAN/NPL-SOURCE-2/NPL) that quote is on the line after a MAC line
    that holds a quote ('072731   *"-8XMSG', then '"072731   '); it stands before the address, so it is not
    source text. clean-unit.py drops it for the s3vs-4 units; NPL-CLEAN kept it ('" *98END=*', from
    '"072733   *98END=*' in 12-EX-MRES-SINA.NPL), and our npl then reads the quote as NPL text and never sees
    the MAC line. 348 such lines in the 25 J listings. A quote with no address after it ('"8STRN -CXCPU' in a
    macro body) is source text."""
    return {i + 1 for i, ln in enumerate(listing_lines) if LISTING_QUOTE.match(ln.rstrip("\r"))}


MCDEF_LINE = re.compile(r"^\)MCDEF\s+([0-9A-Z]+)(.*)$")
MACRO_PARAM = re.compile(r"\$[0-9A-Z]+")
MACRO_WORD = re.compile(r'(?:^|(?<=[\s,;"]))([0-9A-Z]+)(?=[\s;]|$)')


def _listing_row(raw):
    """(has an address, the text after the address column, parity bit and CR off) of one listing line"""
    line = "".join(chr(ord(c) & 0x7F) for c in raw.rstrip("\r"))
    m = LISTING_ADDR.match(line)
    return (True, m.group(3) or "") if m else (False, line)


def _folded(text):
    """text with every blank taken out: ND's listing prints a body line with its parameter put in, and the blanks
    round it moved ("$IDNO ;" printed "150          ;", PH-P2-CONFG-TAB.NPL)"""
    return "".join(text.split())


def listing_macro_expansions(listing_lines):
    """(the 1-based numbers of the listing lines that are a macro call's printed expansion, the 1-based numbers of the
    call lines whose following lines do not read as one).

    A macro is defined in the unit by a ")MCDEF NAME $P1,$P2" line (with an address); its body is the following lines,
    printed with no address, up to a "]" line. Under each call of it the listing prints: an empty line with no
    address, then every body line with the call's arguments put in for the $ parameters, each with an address, then
    one empty line with an address (where the "]" line stood). Read in the 45 L07 units (NDInsight
    SINTRAN/NPL-SOURCE/NPL): UIOX (IP-P2-1.NPL, 32 calls, body 6 lines), 11HDX (PH-P2-CONFG-TAB.NPL, 6 calls, body 2
    lines) and 0XXCC (the same file, 2 calls inside the one-line mark form '"8C1X2; 0XXCC'); 11HDF is defined there
    and not called. A macro of the build files (CNVBYADR, MP-P2-N500.NPL) has no printed expansion. A call is an
    addressed line, after the definition, with the macro's name as a word in its code (before a "%"), followed by the
    empty unaddressed line. The expansion is taken only when every line reads as the body (blanks not counted);
    otherwise the call line is named in the second list and nothing is taken."""
    rows = [_listing_row(x) for x in listing_lines]
    macros = {}            # name: (params, body lines)
    drop, bad = [], []
    i = 0
    while i < len(rows):
        addressed, text = rows[i]
        code = text.split("%", 1)[0]
        d = MCDEF_LINE.match(code.strip()) if addressed else None
        if d:
            end = next((k for k in range(i + 1, len(rows)) if rows[k][1].strip() == "]"), len(rows))
            macros[d.group(1)] = (MACRO_PARAM.findall(d.group(2).split("%", 1)[0]),
                                  [t for _a, t in rows[i + 1:end]])
            i = end + 1
            continue
        nxt = rows[i + 1] if i + 1 < len(rows) else (True, "")
        if not addressed or nxt[0] or nxt[1].strip() or not macros:
            i += 1
            continue
        call = next((m for m in MACRO_WORD.finditer(code) if m.group(1) in macros), None)
        if call is None:
            i += 1
            continue
        params, body = macros[call.group(1)]
        args = [a.strip() for a in code[call.end():].split(",")]
        # the longer parameter name first, so $NNO is not put in inside a longer $NNOX
        order = sorted(range(len(params)), key=lambda k: len(params[k]), reverse=True)
        want = []
        for b in body:
            for k in order:
                b = b.replace(params[k], args[k] if k < len(args) else "")
            want.append(_folded(b))
        want.append("")
        got = rows[i + 2:i + 2 + len(want)]
        if len(got) == len(want) and all(a and _folded(t.split("%", 1)[0]) == w for (a, t), w in zip(got, want)):
            drop.extend(range(i + 2, i + 3 + len(want)))
            i += 2 + len(want)
            continue
        bad.append(i + 1)
        i += 1
    return drop, bad


def strip_listing_quotes(unit_lines, linemap, qlines):
    """The unit lines with the leading quote taken off each line whose original line (linemap: unit line ->
    original line, both 1-based) is in qlines (listing_quote_lines). One line for one line."""
    out = list(unit_lines)
    for i, ln in enumerate(unit_lines):
        if linemap.get(i + 1) in qlines and ln.startswith('"'):
            # NPL-CLEAN left the address column on the two lines with two or three quotes ('""065352', J09 line 69;
            # '"""131435', J24 line 2803): it goes with the quotes
            out[i] = UNIT_QUOTE_ADDR.sub("", ln).lstrip('"')
    return out


UNIT_QUOTE_ADDR = re.compile(r'^"+[0-7]{6}(  ?|$)')

# The listings never print the "@" line that ends an @MAC block. Measured over the 25 version J listings and the 45
# s3vs-4 listings: the @MAC line is NPL text (address, three blanks); a block with lines in it ends with a ")9SLPL"
# line, at column 0 or after the address and two blanks (the form of a MAC-text line), and the line after it is NPL
# text again. In a block whose first printed line is NPL text already, nothing was printed: the code after it has
# addresses that grow (09-CDR2 line 64, RP-P2-MSYSU lines 712 and 754), so it was compiled as NPL.
MAC_START = re.compile(r'^"*[0-7]{6}   \s*@MAC\s*$')
NPL_FORM = re.compile(r'^"*[0-7]{6}   ')
BARE_ADDR = re.compile(r'^"*[0-7]{6}$')
SLPL_END = re.compile(r'^("*[0-7]{6}  )?\)9SLPL\s*$')


def mac_block_ends(listing_lines):
    """One dict per @MAC line of a listing: start (1-based listing line of @MAC), end (the listing line the "@"
    goes after: the @MAC line itself for an empty block, the ")9SLPL" line otherwise; None when no end is printed
    before the next @MAC or the end of the file), empty, and next_npl (the next line with text is NPL text)."""
    L = [ln.rstrip("\r") for ln in listing_lines]
    out = []
    for s, ln in enumerate(L):
        if not MAC_START.match(ln):
            continue
        end, empty = None, False
        k = s + 1
        while k < len(L) and (L[k].strip() == "" or BARE_ADDR.match(L[k])):
            k += 1
        if k < len(L) and NPL_FORM.match(L[k]) and not MAC_START.match(L[k]):
            end, empty = s, True
        else:
            for m in range(s + 1, len(L)):
                if MAC_START.match(L[m]):
                    break
                if SLPL_END.match(L[m]):
                    end = m
                    break
        nxt = None
        if end is not None:
            n = end + 1
            while n < len(L) and (L[n].strip() == "" or BARE_ADDR.match(L[n])):
                n += 1
            nxt = n < len(L) and bool(NPL_FORM.match(L[n]))
        out.append({"start": s + 1, "end": None if end is None else end + 1, "empty": empty, "next_npl": nxt})
    return out


def add_mac_ends(unit_lines, linemap, ends):
    """The unit lines with an "@" line put after the unit line that maps (linemap: unit line -> listing line) to
    each block end of mac_block_ends. Returns (new lines, the unit lines (1-based) an "@" was put after)."""
    want = {b["end"] for b in ends if b.get("end") is not None}
    out, added = [], []
    for i, ln in enumerate(unit_lines):
        out.append(ln)
        if linemap.get(i + 1) in want:
            out.append("@")
            added.append(i + 1)
    return out, added


def close_mac_blocks(unit_lines, linemap, listing_lines):
    """The unit lines with the "@" put back after each @MAC block end of LISTING_LINES (mac_block_ends,
    add_mac_ends; linemap: unit line -> listing line, 1-based). Returns (new lines, the unit lines an "@" was put
    after, the listing lines of the @MAC lines whose end is not printed: those blocks stay open)."""
    ends = mac_block_ends(listing_lines)
    new, added = add_mac_ends(unit_lines, linemap, ends)
    return new, added, [b["start"] for b in ends if b["end"] is None]


def listing_mac_ends(listing_lines):
    """close_mac_blocks for a unit that is the listing itself (the s3vs-4 NPL-SOURCE/NPL files): line i is
    listing line i."""
    return close_mac_blocks(listing_lines, {i + 1: i + 1 for i in range(len(listing_lines))}, listing_lines)


LISTING_ADDR = re.compile(r'^("*)([0-7]{6})(?:\s+(.*))?$')
LIB_LINE = re.compile(r"^@(LIB|ELIB)\b\s*([0-9A-Z]*)(-,)?\s*$")
NPL_WORD = re.compile(r"[0-9A-Z]+")


MARK_TEXT = re.compile(r'^\*"(.*)$')
MARK_TERM = re.compile(r"(-?)([0-9A-Z]+)")


def listing_rows(listing_lines):
    """The lines of a listing that have an address: [(address, text with the blanks around it off, is a listing-quote
    line)]."""
    rows = []
    for raw in listing_lines:
        m = LISTING_ADDR.match(raw.rstrip("\r"))
        if m:
            rows.append((int(m.group(2), 8), (m.group(3) or "").strip(), bool(m.group(1))))
    return rows


def _same_code(unit_text, listing_text):
    """True when a cleaned unit line UNIT_TEXT (blanks round it off) is listing line LISTING_TEXT with its comment
    maybe taken off: the listing text starts with it, or, for an empty unit line, has no code before a "%"."""
    if unit_text:
        return listing_text.startswith(unit_text)
    return listing_text.split("%", 1)[0].strip(" \t\f\r\v") == ""


def _listing_line_spans(listing_lines, unit_lines):
    """[(the listing address of each line of UNIT_LINES, the address of the next listing line that has one), or None
    when the line is not found]: the walk of listing_line_words. Either address is None when the listing gives none."""
    rows = []      # (address or None, text) of every listing line
    for raw in listing_lines:
        line = "".join(chr(ord(c) & 0x7F) for c in raw.rstrip("\r"))
        m = LISTING_ADDR.match(line)
        rows.append((int(m.group(2), 8), (m.group(3) or "").strip()) if m else (None, line.strip()))
    out = []
    j = 0
    for u in unit_lines:
        t = u.strip()
        k = next((x for x in range(j, len(rows)) if _same_code(t, rows[x][1])), None)
        if k is None:
            out.append(None)
            continue
        j = k + 1
        out.append((rows[k][0], next((a for a, _t in rows[k + 1:] if a is not None), None)))
    return out


def listing_line_words(listing_lines, unit_lines):
    """[the number of words the build wrote for each line of UNIT_LINES, or None]: UNIT_LINES is the listing with its
    address column off and maybe its comments too (tools/npl/clean-unit.py output, or that through the pilot's
    strip.py: some lines dropped, none added, the order kept), each found as the next listing line whose text, parity
    bit off, starts with the same code; an empty line is found as the next listing line with no code before a "%"
    (a comment line, an empty line, a form feed). A line's words run from its address to the
    address of the next listing line that has one; None when the line is not found, has no address, or the next
    address is lower (the listing jumps back: L07 U33 line 762). Read from ND's listing, so it holds for a statement
    our npl refused (L07 U02 line 941 "A:=0; AD SH 12=:DBUSTART": 5 words, the STD that decides DBUST the last)."""
    return [None if sp is None or sp[0] is None or sp[1] is None or sp[1] < sp[0] else sp[1] - sp[0]
            for sp in _listing_line_spans(listing_lines, unit_lines)]


def listing_line_addresses(listing_lines, unit_lines):
    """[ND's listing address of each line of UNIT_LINES, or None]: found the way listing_line_words finds them."""
    return [None if sp is None else sp[0] for sp in _listing_line_spans(listing_lines, unit_lines)]


def region_end(rows, i, starts):
    """The address of the first row after row I of ROWS (listing_rows) whose text the pattern STARTS matches, or of the
    last row when none does: where the region that row I opens ends."""
    return next((a for a, t, _q in rows[i + 1:] if starts.match(t)), rows[-1][0])


def listing_mark_names(listing_lines):
    """The MAC library marks the build that made a listing took, read from the listing's address column, the same way
    listing_lib_names reads @LIB: the text from a *"EXPR line (MAC text of an @MAC block, no quote before its
    address) to the next *" line or the end of the file is a region; a region whose address goes on wrote words, so
    EXPR was true (src/mac/src/mac_stmt.c eval_mark: the text after a "EXPR line is assembled only when EXPR is
    true). An EXPR of AND terms only (no "+") then gives every term: NAME was a mark, -NAME was not. A region with no
    words proves nothing (it can be empty), an EXPR with "+" proves no single name, a name given both ways proves
    nothing. A line with a ";" (*"8N500; 60  ;", L07 PH-P2-START-BASE.NPL) is a condition closed on its own line,
    so the address after it proves nothing: it is left out. Returns ([names proved marks], [names proved not marks],
    {every name met: why}), in order of first proof."""
    rows = listing_rows(listing_lines)
    seen = {}     # {name: set of proved values}
    order = []
    why = {}
    for i, (addr, text, quoted) in enumerate(rows):
        mm = MARK_TEXT.match(text)
        if mm is None or quoted or not mm.group(1).strip() or ";" in mm.group(1):
            continue
        expr = mm.group(1).split("%", 1)[0].strip()
        terms = MARK_TERM.findall(expr)
        wrote = region_end(rows, i, MARK_TEXT) > addr
        for neg, nm in terms:
            if nm not in seen:
                seen[nm] = set()
                order.append(nm)
            if wrote and "+" not in expr:
                seen[nm].add(not neg)
            elif nm not in why:
                why[nm] = "no words in any of its regions" if not wrote else "only in a + expression"
    on, off = [], []
    for nm in order:
        vals = seen[nm]
        if len(vals) == 2:
            why[nm] = "both: a mark in one region with words, not a mark in another"
        elif vals == {True}:
            why[nm] = "a mark: words after an AND-only line naming it"
            on.append(nm)
        elif vals == {False}:
            why[nm] = "not a mark: words after an AND-only line naming -%s" % nm
            off.append(nm)
    return on, off, why


def unit_marks(marks, on, off):
    """The library marks for one unit: the version's MARKS (parse_marks) less the names its listing proved not marks
    (OFF) and with the names it proved marks (ON) added at the end, MARKS' order kept."""
    out = [m for m in marks if m not in off]
    out.extend(m for m in on if m not in out)
    return out


def inert_marks(text):
    """(TEXT with every line that is only a library mark, '"EXPR' with no ';' on it, made empty, the number of lines
    made empty): the MAC text assembled as if no "EXPR line turned assembly off. The line count is kept, so the
    listing's line numbers stay. A line with a ';' ('"P1; SAA 1 ;"', a mark closed on its own line) is left. Used by
    all_units.py --marks-inert to measure the case of L07 U35 (RP-P2-CONFG): 016-S3SRPIT holds the words after
    *"8F5UD and after *"-8F5UD, *"8VSX0 and *"-8VSX0, *"8LAMU and *"-8LAMU, while one run of the real MAC with a
    name a mark leaves out the text after "-NAME (tests/mac/mark MM04; probe XS03 of 2026-12-28). How ND's build did
    it is not known.
    A kept line ('"SLP22;  SLD22', L07 U28 PH-P2-CONFG-TAB) is a test whose region runs to the next quote line, so
    after one the next quote line stays a quote: a bare '"' is kept (it closes the kept test), a mark line becomes a
    bare '"' (in MAC a '"EXPR' line inside an open region ends it and starts a new test, probe NK02 of
    docs/measurements/nd-l07-marks-2026-12-27). Emptied as well, U28 lost everything after line 309 (120/120)."""
    lines = text.split("\n")
    n = 0
    kept_open = False   # the last quote line was a kept test whose region no quote has closed yet
    for i, ln in enumerate(lines):
        s = ln.strip()
        if not s.startswith('"'):
            continue
        if ";" in s:
            # a kept test; '"P1; SAA 1 ;"' closes its own region (a second quote before any comment)
            kept_open = s.split("%", 1)[0].count('"') < 2
            continue
        lines[i] = '"' if kept_open else ""
        n += lines[i] != ln
        kept_open = False
    return "\n".join(lines), n


def listing_lib_names(listing_lines):
    """The @LIB names the build that made a listing took as true, read from the listing's address column: the text
    from an "@LIB N" line (no quote before its address) to the next @LIB/@ELIB line or the end of the file is a
    region; a region whose address goes on wrote words. Words after a plain "@LIB N" prove N true, words after an
    "@LIB N-," prove it false; a name with both proves nothing (J17 and RP-P2-MON-ADP show both,
    npl-lib-blocks-2026-12-20.md section 5). A name met in the unit's code outside @LIB lines (before a "%") is
    left to the compiler's own rule (true while undefined). Only one-name conditions are read.
    Returns ([the names proved true, in order of first @LIB], {every @LIB name: why it is or is not defined})."""
    rows = listing_rows(listing_lines)
    met = set()
    regions = {}   # {name: [(negated, words written)]}
    order = []
    for i, (addr, text, quoted) in enumerate(rows):
        lm = LIB_LINE.match(text)
        if lm is None:
            met.update(NPL_WORD.findall(text.split("%", 1)[0].upper()))
            continue
        if quoted or lm.group(1) != "LIB" or not lm.group(2):
            continue
        end = region_end(rows, i, LIB_LINE)
        nm = lm.group(2)
        if nm not in regions:
            regions[nm] = []
            order.append(nm)
        regions[nm].append((lm.group(3) is not None, end > addr))
    taken, why = [], {}
    for nm in order:
        plain = any(w for neg, w in regions[nm] if not neg)
        negw = any(w for neg, w in regions[nm] if neg)
        if nm in met:
            why[nm] = "met in the unit's code: the compiler decides"
        elif plain and negw:
            why[nm] = "both: words after @LIB %s and after @LIB %s-," % (nm, nm)
        elif negw:
            why[nm] = "false: words after @LIB %s-," % nm
        elif plain:
            why[nm] = "true: words after @LIB %s" % nm
            taken.append(nm)
        else:
            why[nm] = "no words in any of its regions"
    return taken, why


def listing_unit_source(path, src_path, lst_path, work):
    """The text the unit file PATH is compiled from, given the original file SRC_PATH it was cleaned from and the
    listing LST_PATH with the address column: the unit file itself, or a copy WORK/<its file name> with the listing
    quotes taken off (strip_listing_quotes) and the "@" a listing never prints after an @MAC block put back
    (close_mac_blocks). The unit file is never changed; the line map is made from it as it is (align_unit).
    Returns (the file to compile, the unit lines whose quote was taken off, the unit lines an "@" was put after,
    the listing lines of the @MAC lines whose end is not found), or (None, [], [], []) when the line map or the
    line count does not fit."""
    ulines = open(path, encoding="latin-1").read().split("\n")
    raw = open(src_path, "rb").read().decode("latin-1").split("\n")
    if raw and raw[-1] == "":
        raw.pop()
    lm = align_unit(ulines[:-1] if ulines and ulines[-1] == "" else ulines, raw)
    lst_lines = open(lst_path, "rb").read().decode("latin-1").split("\n")
    if lm is None or len(lst_lines) != len(raw) + (1 if lst_lines and lst_lines[-1] == "" else 0):
        return None, [], [], []
    new = strip_listing_quotes(ulines, lm, listing_quote_lines(lst_lines))
    changed = [i + 1 for i in range(len(ulines)) if new[i] != ulines[i]]
    new, added, still_open = close_mac_blocks(new, lm, lst_lines)
    if changed or added:
        os.makedirs(work, exist_ok=True)
        path = os.path.join(work, os.path.basename(path))
        with open(path, "w", encoding="latin-1", newline="") as f:
            f.write("\n".join(new))
    return path, changed, added, still_open


def work_to_unit_lines(nwork, added):
    """{compiled line: unit line} for a text of NWORK lines made by add_mac_ends; an added "@" line maps to none."""
    out, u, after = {}, 0, set(added)
    w = 1
    while w <= nwork:
        u += 1
        out[w] = u
        if u in after:
            w += 1
        w += 1
    return out


# "EXPR/" at the start of a MAC statement, possibly with a word after it ("*-1/1@5SCIN+^", U09)
LOC_SET = re.compile(r"^\s*([^/;%]*[^/;%\s])\s*/")


def standin_overwrites(rows, mac_lines, names):
    """Addresses whose word is written again after a MAC statement "EXPR/" (it sets the location counter) where
    EXPR names one of NAMES (stand-ins with no value: our npl wrote each as NAME=*;0, a word of the unit itself).
    rows: (mac line, address, words, symbol) of the listing in order; mac_lines: the MAC text. Returns
    {address: (mac line, statement, [names])}. A rewrite after a location set with no such name ("*-1/", which the
    sources use on purpose) is not one."""
    written = set()
    cause = None
    out = {}
    seen_line = None
    for macline, addr, words, _sym in rows:
        if macline != seen_line:
            seen_line = macline
            text = mac_lines[macline - 1] if 0 < macline <= len(mac_lines) else ""
            for st in text.split("%")[0].split(";"):
                m = LOC_SET.match(st)
                if m:
                    hit = [n for n in re.findall(r"[A-Z0-9]+", m.group(1)) if n in names]
                    cause = (macline, st.strip(), hit) if hit else None
        for k in range(len(words)):
            a = addr + k
            if a in written and cause is not None and a not in out:
                out[a] = cause
            written.add(a)
    return out


def _dropped(line):
    s = line.strip().upper()
    return s.startswith("@DEV") or s == "@EOF"


def align_unit(unitlines, origlines):
    """Map unit line numbers (1-based) to original line numbers (1-based), line by line.
    The unit is a prelude of INTEGER lines, then the original lines cleaned, with @DEV and @EOF
    lines left out. Returns the map, or None when no prelude length gives an exact walk."""
    ulines = ["".join(c for c in u if ord(c) >= 0x20) for u in unitlines]
    olines = [clean_line(x) for x in origlines]
    pmax = 0
    while pmax < len(ulines) and re.match(r"^INTEGER \S+$", ulines[pmax]):
        pmax += 1
    for p in range(pmax, -1, -1):
        m = {}
        j = 0
        ok = True
        for i in range(p, len(ulines)):
            while j < len(olines) and _dropped(olines[j]):
                j += 1
            if j >= len(olines) or olines[j] != ulines[i]:
                ok = False
                break
            m[i + 1] = j + 1
            j += 1
        if ok and all(_dropped(x) or x.strip() == "" for x in olines[j:]):
            return m
    return None


# ---------------------------------------------------------------------------------------------
# Inputs
# ---------------------------------------------------------------------------------------------

class Image:
    """A carved image: big-endian words placed at a load address."""

    def __init__(self, path, base, first=0, nwords=None):
        """first, nwords: only the words first .. first + nwords - 1 of the file (all of it by default)"""
        data = open(path, "rb").read()
        data = data[2 * first:] if nwords is None else data[2 * first:2 * (first + nwords)]
        self.base = base
        self.words = [(data[i] << 8) | data[i + 1] for i in range(0, len(data) - 1, 2)]

    def get(self, addr):
        i = addr - self.base
        if 0 <= i < len(self.words):
            return self.words[i]
        return None


def load_images(carve):
    imgs = {}
    segdir = os.path.join(carve, "segments")
    for f in sorted(os.listdir(segdir)):
        if f.endswith(".meta.json"):
            stem = f[:-len(".meta.json")]
            meta = json.load(open(os.path.join(segdir, f)))
            binp = os.path.join(segdir, stem + ".bin")
            la = (meta.get("load_address") or {}).get("oct")
            if os.path.exists(binp) and isinstance(la, str):  # a segment without a load address is not used
                imgs[stem] = Image(binp, int(la, 8))
    resdir = os.path.join(carve, "resident")
    for f in sorted(os.listdir(resdir)):
        if f.endswith("DATA_commoncode.bin"):
            # base 0 (NDInsight tools/sintran-segment-carver/EXTRACTING-RESIDENT-CODE.md section 4)
            imgs["resident " + f[:-4]] = Image(os.path.join(resdir, f), 0)
        elif f.endswith("_rtloader.bin"):
            # MACM-AREA:DATA blocks 64-127 (EXTRACTING-RESIDENT-CODE.md section 2). Release manual ND-860230-6 section
            # 8.1 SYSTEM LAYOUT ON DISK: block 100B holds the error messages (seg addr 30000B, the words of segment
            # 014-S3ERRP), block 137B the RT-loader, 41B pages, seg addr 30000B. The image is the RT-loader alone.
            # Measured K05, L07, M06: file pages 37B-56B equal 004-S3RTL's pages 0-17B word for word (S3RTL is the
            # RT-loader segment at 030000); file pages 0-17B equal 014-S3ERRP. Not keyed "resident ": the resident
            # common code is the code below it.
            imgs["rtloader " + f[:-4]] = Image(os.path.join(resdir, f), 0o30000, (0o137 - 0o100) * 1024, 0o41 * 1024)
    place_by_segment_table(imgs)
    return imgs


SEGMENT_TABLE = "027-S3ISGT"  # "Image of segment table", load address 0, 8 words a segment (disk-reverse.py)


def segment_table_base(sgt, number):
    """The load address of segment `number` from its segment table record (8 words at 8 x number): LOGADR, word 2,
    holds the page table in bits 6-11 and the first page in bits 0-5 (006-S3FS round 38); a page is 1,024 words.
    None when there is no record or its length (word 3) is 0."""
    r = sgt[8 * number:8 * number + 8]
    if len(r) < 8 or not r[3]:
        return None
    return (r[2] & 0o77) * 1024


def place_by_segment_table(imgs):
    """Every numbered segment image whose meta.json base disagrees with its record in the segment table image takes
    the record's base. The record is the pack's own table; meta.json can carry a base from another source (L07
    075-S3SXROU: 120000 from a manual row of S3SXMK, segment-facts.json; the record gives 000000). Returns
    {key: (meta.json base, record base)} for every image moved; img.base_meta keeps the old base."""
    moved = {}
    sgt = imgs.get(SEGMENT_TABLE)
    if sgt is None:
        return moved
    for key in sorted(imgs):
        if len(key) < 4 or key[3] != "-" or not key[:3].isdigit() or "8" in key[:3] or "9" in key[:3]:
            continue  # only "NNN-NAME" keys with an octal number have a record
        b = segment_table_base(sgt.words, int(key[:3], 8))
        img = imgs[key]
        if b is not None and b != img.base:
            moved[key] = (img.base, b)
            img.base_meta = img.base
            img.base = b
    return moved


def read_macimg(path, shift=0):
    """Words of a `mac -o` image file, {address: word}. Our own format (src/mac/src/mac.h): magic, base(2),
    count, then count big-endian words. "MACIM2" has a 4-byte count (written now; holds 65,536, B46);
    "MACIMG" is the first form with a 2-byte count, still read."""
    data = open(path, "rb").read()
    if data[:6] == b"MACIM2":
        count_bytes = 4
    elif data[:6] == b"MACIMG":
        count_bytes = 2
    else:
        raise ValueError("not a MACIM2/MACIMG file: " + path)
    base = int.from_bytes(data[6:8], "big")
    first = 8 + count_bytes
    count = int.from_bytes(data[8:first], "big")
    if count > 65536 or len(data) < first + 2 * count:
        raise ValueError("bad word count in image file: " + path)
    out = {}
    for i in range(count):
        p = first + 2 * i
        out[(base + i) & 0xFFFF] = (data[p] << 8) | data[p + 1]
    return out


def parse_listing(path, continued=False):
    """Rows of `mac -L`: (mac line, address, [words], symbol).

    mac writes at most six words a row (src/mac/src/mac_stmt.c asm_list_flush, AL_WORDS_PER_ROW 6). A line that
    emits more (a )FILL literal pool of seven or more cells) goes on in rows of their own: blank "source" column,
    the address of the row's first word, the words, the ASCII column, and no symbol or statement. With
    continued=True each such row is read too, as a row of its own (same MAC line as the row before it, its own
    address, no symbol). continued=False skips them, as this function did before; disk-reverse.py calls it that
    way and reads those rows itself (listing_rows), so with True it would get each such word twice."""
    rows = []
    cols = None
    last = None
    for line in open(path, encoding="latin-1"):
        line = line.rstrip("\n")
        if line.startswith("source "):
            cols = [line.index(h) for h in ("addr", "emitted", "ascii", "symbol", "statement")]
            continue
        if cols is None:
            continue
        # the source column is "%-16s " (src/mac/src/mac_stmt.c asm_list_flush): a "file:line" longer than 16
        # characters pushes the rest of the row right by its extra characters, so the columns are read from there
        src = line.split(None, 1)[0] if line[:1].strip() else ""
        sh = max(0, len(src) + 1 - cols[0])
        c = [x + sh for x in cols]
        if not re.match(r"^\S+:\d+ ", line):
            # a continuation row: only spaces before the address column
            if continued and last is not None and line[:c[0]].strip() == "":
                addr_s = line[c[0]:c[1]].strip()
                words = [int(w, 8) for w in line[c[1]:c[2]].split() if re.match(r"^[0-7]{6}$", w)]
                if re.match(r"^[0-7]+$", addr_s) and words:
                    rows.append((last, int(addr_s, 8), words, ""))
            continue
        last = None
        macline = int(src.rsplit(":", 1)[1])
        addr_s = line[c[0]:c[1]].strip()
        if not re.match(r"^[0-7]+$", addr_s):
            continue
        words = [int(w, 8) for w in line[c[1]:c[2]].split() if re.match(r"^[0-7]{6}$", w)]
        sym = line[c[3]:c[4]].strip()
        rows.append((macline, int(addr_s, 8), words, sym))
        # only a row with words has continuation rows (asm_list_flush writes them for words 7 and on)
        last = macline if words else None
    return rows


# K05 and L07 right-align a 4-character name in 5 columns after the "^" ("175777/^ 8MT1"): in both
# files every 4-character name has that one blank and no 5-character name has it; M06 writes none.
MARK_LINE = re.compile(r"^[0-7]+/\^ ?([A-Z0-9]+)")


def parse_marks(text):
    """Library marks of one version from NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<v>/LIBRARY-MARKS.SYMB.TXT.

    Each "LOC/^NAME" line is a symbol the system build referred at LOC without defining it - a
    library mark (ND-60.096.01 3.2.3.10: a mark is true when the symbol is in the undefined symbol
    table). 0.SIN-GEN.NPL refers them the same way ("175777/8SCSI; 8SCOD"), which is why the LOC
    column is 175777 and the words after it. Lines of another form ("PN016=0" definitions in M06,
    the blank first line, the "@" last line) are not marks. What the "^" itself stands for is not
    checked; every such line is read as one mark. Returns the names once each, in file order."""
    out = []
    seen = set()
    for raw in text.split("\n"):
        m = MARK_LINE.match(raw.strip())
        if m and m.group(1) not in seen:
            seen.add(m.group(1))
            out.append(m.group(1))
    return out


def mark_args(marks):
    """mac options that set the marks: one "-m NAME" each (src/mac main.c, mac_reference_mark)."""
    args = []
    for nm in marks:
        args += ["-m", nm]
    return args


SYMLIST_LINE = re.compile(r"^ *([A-Z0-9]{1,5})=([0-7]{1,6})$")


def parse_symbol_list(text):
    """Outside names of one version from NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<v>/SYMBOL-1-LIST.SYMB.TXT:
    lines "NAME=octal", the name right-aligned in 5 columns. Lines with a comma name (",ST=000007")
    are left out. A name listed with more than one value is left out: which one a unit meant is not
    known. The list does not say what kind of name it is (variable, displacement, constant)."""
    vals = {}
    dup = set()
    for raw in text.split("\n"):
        m = SYMLIST_LINE.match(raw.rstrip("\r"))
        if not m:
            continue
        nm, v = m.group(1), int(m.group(2), 8)
        if nm in vals and vals[nm] != v:
            dup.add(nm)
        vals.setdefault(nm, v)
    return {k: v for k, v in vals.items() if k not in dup}


def parse_symbol_lists(files, nbase=1):
    """The version's symbol lists. FILES: (file name, text) pairs; the first NBASE are the base lists (SYMBOL-1-LIST),
    the rest the version's other lists (SYMBOL-2-LIST, FILSYS-SYMBOLS, RTLO-SYMBOLS, N500-SYMBOLS, XMSG-SYMBOL-LIST
    ...). The other lists only ADD: a name the base lists give a value keeps that value, even when another list
    gives it a different one (a segment-local name, a name of the ND-500 side); a name listed in the base lists with
    two values keeps having none. A name not in the base lists at all takes a value from the other lists only when
    it has exactly one value across them. Lines as in parse_symbol_list.
    Returns (base {name: value}, extra {name: value}, source {extra name: the first other list that has it},
    clashes {name: {"oct value": [files]}} for every name with more than one value across ALL the lists)."""
    seen = {}
    order = {}
    for k, (fname, text) in enumerate(files):
        for raw in text.split("\n"):
            m = SYMLIST_LINE.match(raw.rstrip("\r"))
            if not m:
                continue
            nm, v = m.group(1), int(m.group(2), 8)
            fl = seen.setdefault(nm, {}).setdefault(v, [])
            if fname not in fl:
                fl.append(fname)
            if k >= nbase:
                order.setdefault(nm, fname)
    basenames = {f for f, _t in files[:nbase]}
    # the base lists read exactly as before: one list, or several joined (parse_symbol_list)
    base = parse_symbol_list("\n".join(t for _f, t in files[:nbase]))
    extra, source, clashes = {}, {}, {}
    for nm, vs in seen.items():
        if len(vs) > 1:
            clashes[nm] = {"%06o" % v: fl for v, fl in sorted(vs.items())}
        in_base = any(f in basenames for fl in vs.values() for f in fl)
        if in_base:
            continue
        if len(vs) == 1:
            extra[nm] = next(iter(vs))
            source[nm] = order[nm]
    return base, extra, source, clashes


PRELUDE_LINE = re.compile(r"^INTEGER (\S+)$")


def prelude_names(lines):
    """The stand-in names: the leading "INTEGER NAME" lines add-prelude.py put before the unit."""
    out = []
    for ln in lines:
        m = PRELUDE_LINE.match(ln.rstrip("\r"))
        if not m:
            break
        out.append(m.group(1))
    return out


def rewrite_prelude(lines, mode, values, marks):
    """The unit text to compile, one line for one line (the line map stays valid).

    Every mode: a stand-in for a library mark is dropped (left as an empty line). A mark is true
    only while the symbol is referred and NOT defined (ND-60.096.01 3.2.3.10); the stand-in
    "INTEGER NAME" defines it in our MAC text (NAME=*;0) and so would switch every mark off.
    mode "integer": the other stand-ins stay.
    mode "symbol":  a stand-in the version's symbol list has becomes "SYMBOL NAME=octal" (NPL
                    writes it to MAC as NAME=octal, the way the unit's own SYMBOL/DISP names come
                    out); the NPL code for a use then is the code for a constant.
    mode "value":   the NPL text is not changed; rewrite_mac gives the stand-in its value."""
    out = list(lines)
    for i, nm in enumerate(prelude_names(lines)):
        if nm in marks:
            out[i] = ""
        elif mode == "symbol" and nm in values:
            out[i] = "SYMBOL %s=%o" % (nm, values[nm])
    return out


# ---------------------------------------------------------------------------------------------
# Mode "uses": each stand-in declared as the kind its uses in the unit need
# ---------------------------------------------------------------------------------------------

# Words whose operand must be a constant (O_CONST) in our npl, so a name there must be a SYMBOL:
#   BIT, NBIT         src/npl/compiler/stmt.inc, bit tests: "a bit number that is a variable ... ILL. ELEM";
#   SHZ SH SHR SHL BONE BZERO  expr.inc (the shift/bit words): "a count or bit number that is a variable:
#                     ILL. OPERATION"; ND-60.047.03 3.1.3: a SYMBOL is a compile-time value;
#   STEP              stmt.inc, FOR ... STEP: the step must be O_CONST.
CONST_WORDS = {"BIT", "NBIT", "SHZ", "SH", "SHR", "SHL", "BONE", "BZERO", "STEP"}


def canon5(text):
    """A name as NPL keeps it: the first five characters, upper case (ND-60.047.03 2.1.1)."""
    return text[:5].upper()


# Declaration words for decl_context, with the context a name on the right of "=" gets there.
#   INTEGER DOUBLE TRIPLE REAL POINTER ARRAY: "TYPE N=NAME" places N on NAME. Measured on NPL-1896D
#     (probes 2026-12-20, same result from our npl): NAME a DISP variable compiles (N=NAME in MAC);
#     NAME a SYMBOL is ERROR IN DECL -NAME- both outside and inside DISP ... PSID; NAME a global
#     INTEGER compiles outside DISP but is ERROR IN DECL inside it. So the one form that compiles in
#     every place is a DISP variable: context "equate".
#   SYMBOL N=EXPR, DISP NAME (the DISP header) and an initial value ":=EXPR": a constant. Measured:
#     "DISP SYWA=SYUWA" compiles with SYUWA a SYMBOL and is ILL. DISP with SYUWA a DISP variable;
#     "INTEGER POINTER P:=W*2+174000" compiles with W a SYMBOL: context "dconst".
DECL_TYPE_WORDS = {"INTEG", "DOUBL", "TRIPL", "REAL", "POINT", "ARRAY"}
DECL_CONST_WORDS = {"SYMBO", "DISP"}


def decl_context(src_lines, toks, first_line=1):
    """For tokens given as (line, class, text): {index: "equate" | "dconst"} for the names on the right
    of "=" or ":=" in a declaration (DECL_TYPE_WORDS, DECL_CONST_WORDS), and the set of names the unit
    declares itself (the declared names of those statements and of SUBR, and labels: a name followed
    by ":"), the declared names only from first_line on. A statement ends at a ";" (in the text
    between two tokens, or a ";" token) or at the end of the line; a "," at bracket depth 0 starts the
    next declared name. Under @ICR (up to @CR) the line end does not end a statement: a declaration
    whose line ends in a comma goes on on the next line (measured units U08, U34, U35: "SYMBOL RSC=2,"
    then "LBA=3," on the next line, under @ICR; npl.c reads @ICR the same way)."""
    ctx, declared = {}, set()
    kind, expect, rhs, depth, last_ln, last_end = None, False, None, 0, -1, 0
    icr, last_text = False, ""
    for i, (ln, cls, text, col, end) in enumerate(toks):
        line = src_lines[ln - 1] if 0 < ln <= len(src_lines) else ""
        if cls == "command":
            word = text.strip().upper()
            if word.startswith("@ICR"):
                icr = True
            elif word.startswith("@CR"):
                icr = False
            last_ln, last_end, last_text = ln, len(line), ""
            kind, expect, rhs, depth = None, False, None, 0
            continue
        if cls == "commandArg":
            continue
        new_line = ln != last_ln and not (icr and kind and last_text == ",")
        if ln != last_ln:
            last_end = 0
        if new_line or ";" in line[last_end:col] or text == ";":
            kind, expect, rhs, depth = None, False, None, 0
        last_ln, last_end, last_text = ln, end, text
        w = canon5(text.upper())
        if cls.startswith("word") and (w in DECL_TYPE_WORDS or w in DECL_CONST_WORDS or w == "SUBR"):
            if w in DECL_TYPE_WORDS and kind not in ("type", None):
                continue
            kind = "type" if w in DECL_TYPE_WORDS else ("subr" if w == "SUBR" else "const")
            expect, rhs, depth = True, None, 0
            continue
        if cls == "name":
            nm = canon5(text)
            if kind and expect:
                if ln >= first_line:
                    declared.add(nm)
                expect = False
            elif rhs:
                ctx[i] = rhs
            elif kind is None and i + 1 < len(toks) and toks[i + 1][0] == ln and toks[i + 1][2] == ":":
                if ln >= first_line:
                    declared.add(nm)
            continue
        if kind is None:
            continue
        if text == "(":
            depth += 1
        elif text == ")":
            depth -= 1
        elif text == "," and depth == 0:
            rhs, expect = None, True
        elif text == "=" and depth == 0 and rhs is None:
            rhs = "equate" if kind == "type" else "dconst"
        elif text == ":=" and depth == 0:
            rhs = "dconst"
    return ctx, declared


def unit_declared(src_lines, tokens, first_line):
    """The names the unit declares itself from first_line on (decl_context): declared names of its
    declarations and SUBR lines, and its labels."""
    return decl_context(src_lines, _token_list(src_lines, tokens), first_line)[1]


def missing_names(src_lines, tokens, standins, first_line):
    """Names the unit uses that neither the unit nor the stand-in prelude declares: on the right of a
    declaration (decl_context), or in a statement other than as the target of GO or CALL.
    add-prelude.py counts every name on a declaration line as declared, so "INTEGER MSEGM=D0" or
    "DISP SYWA=SYUWA" left D0 and SYUWA with no declaration at all (measured: ERROR IN DECL -D0- on
    NPL-1896D and ours alike), and it missed names such as FIXCRT in J14 "IF X=FIXCRT GO XCSEGS".
    Returns the names (5 characters), sorted."""
    toks = _token_list(src_lines, tokens)
    ctx, declared = decl_context(src_lines, toks)
    have = set(standins) | declared
    out = set()
    for i, (ln, cls, text, _c, _e) in enumerate(toks):
        if ln < first_line or cls != "name":
            continue
        nm = canon5(text)
        if nm in have:
            continue
        if i not in ctx:
            # a name in a statement: not one only jumped to or called (GO NAME, GO FAR NAME, CALL NAME need no
            # declaration: an entry or a label, stmt.inc do_go_call, measured T07)
            j = i - 1
            while j >= 0 and toks[j][0] == ln and toks[j][2].upper() == "FAR":
                j -= 1
            if j >= 0 and toks[j][0] == ln and toks[j][2].upper() in ("GO", "CALL") and toks[j][1].startswith("word"):
                continue
        out.add(nm)
    return sorted(out)


def _token_list(src_lines, tokens):
    """(line, class, text, col, end) per token of npl --tokens; the text is cut from the source line."""
    toks = []
    for t in tokens:
        ln = t["line"]
        line = src_lines[ln - 1] if 0 < ln <= len(src_lines) else ""
        end = t["end"] if t["end"] >= 0 else len(line)
        toks.append((ln, t["class"], line[t["col"]:end], t["col"], end))
    return toks


def wide_register(src_lines, toks, i):
    """The register AD or TAD that loads or stores the name at token i, or None: walk back on its line over
    the chain it ends (names, periods, a register before a period) and over ":=" / "=:" of a chained
    assignment, to a register that is followed by ":=" or "=:". A ";" between tokens ends the walk."""
    ln = toks[i][0]
    line = src_lines[ln - 1] if 0 < ln <= len(src_lines) else ""
    j = i - 1
    while j >= 0 and toks[j][0] == ln and ";" not in line[toks[j][4]:toks[j + 1][3]]:
        cls, text = toks[j][1], toks[j][2]
        if cls == "register" and toks[j + 1][2] in (":=", "=:"):
            r = text.upper()
            return r if r in WIDE_REGS else None
        if cls == "name" or text in (".", ":=", "=:") or cls == "register" and toks[j + 1][2] == ".":
            j -= 1
            continue
        return None
    return None


def name_uses(src_lines, tokens, names, first_line):
    """How each stand-in name is used in the unit, from the tokens of our npl's lexer (npl --tokens:
    line, col, end, class; the text is cut from the source line). Only lines >= first_line count
    (the prelude is not a use). Kinds of use:
      field  the name after a period (X.NAME, B.NAME, VAR.NAME);
      const  the operand of a word in CONST_WORDS (a FAR between is passed over);
      call   after CALL;  go  after GO;
      store  after =: , or before := ;
      index  followed by "(" (NAME(X), NAME(7)) and not after CALL: an array element. Measured on
             NPL-1896D: an index on a SYMBOL or a plain INTEGER is ILL. STATEMENT, on an INTEGER
             ARRAY it compiles (LDA ,X I (NAME);
      equate on the right of "=" in a typed declaration, dconst on the right of SYMBOL/DISP "=" or
             of ":=" (decl_context, with what was measured for each);
      read   any other place in an expression.
    A name inside a "..." quote is one token of class quote and is not read here: in a data
    expression a name not declared is an address that MAC resolves (npl.c, the quote expression:
    "a name not seen yet is an address to MAC", measured U05), so a quote needs no kind.
    Returns {name: {kind: count}}."""
    want = set(names)
    toks = _token_list(src_lines, tokens)
    ctx, _ = decl_context(src_lines, toks)
    out = {}
    for i, (ln, cls, text, _c, _e) in enumerate(toks):
        if ln < first_line or cls != "name":
            continue
        nm = canon5(text)
        if nm not in want:
            continue
        j = i - 1
        while j >= 0 and toks[j][0] == ln and toks[j][2].upper() == "FAR":
            j -= 1
        prev = toks[j] if j >= 0 and toks[j][0] == ln else (ln, "", "")
        nxt = toks[i + 1] if i + 1 < len(toks) and toks[i + 1][0] == ln else (ln, "", "")
        pw = prev[2].upper()
        if i in ctx:
            k = ctx[i]
        elif pw == ".":
            k = "field"
        elif canon5(pw) in CONST_WORDS and prev[1].startswith("word"):
            k = "const"
        elif pw == "CALL":
            k = "call"
        elif pw == "GO":
            k = "go"
        elif nxt[2] == "(":
            k = "index"
        elif pw == "=:" or nxt[2] == ":=" or (pw == "MIN" and prev[1].startswith("word")):
            # MIN NAME adds one to the word in memory: a variable (MIN of a SYMBOL is ILL. OPERATION -NAME- on
            # NPL-1896D, of an INTEGER it compiles; measured 2026-12-20)
            k = "store"
        else:
            k = "read"
        d = out.setdefault(nm, {})
        d[k] = d.get(k, 0) + 1
        # the width: the name loaded by "R:=" or stored by "R=:" with R = AD or TAD, or ending a chain so
        # loaded or stored, or stored further along "R:=NAME=:NAME2", needs a 2- or 3-word variable
        # (npl.h npl_reg_words; AD:=INTEGER is ILL. OPERATION, U06 CADRG; AD:=A=:B with B an INTEGER is
        # ILL. OPERATION -B- on NPL-1896D). The head of a chain is not widened: a chain's head must be a
        # one-word variable (DOUBLE head ILL. OPERATION, probes KB01..KB11). The walk stops at a ";".
        r = wide_register(src_lines, toks, i) if nxt[2] != "." else None
        if r:
            w = "words%d" % WIDE_REGS[r]
            d[w] = d.get(w, 0) + 1
    return out


# registers that load or store more than one word: AD 2 words (DOUBLE), TAD 3 words (REAL in our npl,
# W_REAL 3 words; ND-60.047.03 2.2: REAL is TRIPLE with the 48-bit format)
WIDE_REGS = {"AD": 2, "TAD": 3}


def choose_kind(uses):
    """The kind a stand-in needs for its uses, or ("conflict", why). Returns (kind, why, words).
      disp    "DISP v; INTEGER NAME; PSID": NAME=v, a DISP variable. Only a DISP variable may stand
              after a period (npl.c, the chain after a period: kind SK_VAR with attribute DISP, any other
              name is ERROR IN EXPR, measured K01 K11..K14, Y59; ND-60.047.03 3.1.2.2: a DISP variable
              is a displacement, it reserves no memory). A plain read or store of the same name is the
              B-relative form (3.1.2 "Disp variables are B-relative addressed", the Disp example on page
              3-8: M1 * M2 =: RES is LDA M1,B ... STA RES,B), so field with read/store is still disp.
      symbol  "SYMBOL NAME=v": a constant (3.1.3); needed after the CONST_WORDS.
      none    no declaration: CALL of a name not seen is an entry, JPL I (NAME (stmt.inc do_go_call,
              measured T07); CALL of an INTEGER is ILL. OPERATION (measured U02 CALL 9FLER). GO to a name
              not seen is a jump to a label of that name (do_go_call, JMP NAME).
      store   stores (and maybe reads), no field, no const: a variable is needed (a SYMBOL is not a
              place, 3.1.3 "not possible to change the value of a symbolic constant"); a global
              variable and a DISP variable both compile: NOT decided by the uses (see open_as).
      read    reads only: a constant, a global and a DISP variable all compile: NOT decided.
      unused  no use outside quotes.
    words: 2 or 3 when the name is loaded or stored by AD or TAD (WIDE_REGS), else 1. A wide name is
    a variable, never a SYMBOL (a SYMBOL is one value, 3.1.3).
    Conflicts: a field with a const, call or go use; call/go with any other use; const with store
    or with a wide use; two widths."""
    ks = {k for k in uses if not k.startswith("words")}
    wides = sorted(int(k[5:]) for k in uses if k.startswith("words"))
    # a name a declaration places another on needs a DISP variable, the same as a field; a name in a
    # SYMBOL, DISP-header or initial-value expression needs a constant (decl_context, measured there)
    if "equate" in ks:
        ks = (ks - {"equate"}) | {"field"}
    if "dconst" in ks:
        ks = (ks - {"dconst"}) | {"const"}
    if "index" in ks:
        bad = ks & {"field", "const", "call", "go"}
        if bad:
            return "conflict", "index and " + "/".join(sorted(bad)), 1
        return "array", None, wides[0] if len(wides) == 1 else 1
    if len(wides) > 1:
        return "conflict", "loaded/stored by AD and by TAD", 1
    words = wides[0] if wides else 1
    if "field" in ks:
        bad = ks & {"const", "call", "go"}
        if bad:
            return "conflict", "field and " + "/".join(sorted(bad)), words
        return "disp", None, words
    if ks & {"call", "go"}:
        bad = ks - {"call", "go"}
        if bad or wides:
            return "conflict", "call/go and " + "/".join(sorted(bad) + (["wide"] if wides else [])), words
        return "none", None, 1
    if "const" in ks and ("store" in ks or wides):
        return "conflict", "const and " + ("store" if "store" in ks else "wide"), words
    if "const" in ks:
        return "symbol", None, 1
    if "store" in ks:
        return "store", None, words
    if "read" in ks:
        return "read", None, words
    return "unused", None, words


def corpus_kinds(unit_uses):
    """The kind each name needs by its uses in all units together: {unit: {name: uses}} -> {name: kind}.
    Only units where the name is a stand-in or a missing name may be given (a unit that declares the
    name itself says nothing about the build's declaration). SINTRAN's NPL units are compiled with one
    set of pass-1 declarations for the whole build (npl-decompile-feasibility-2026-12-12.md section 2;
    the version's symbol lists give each name one value), so a name has one kind in every unit. Each
    unit's own choose_kind gives the evidence: disp (a field or an equate), symbol (a constant use),
    store (a variable: a SYMBOL cannot be changed, ND-60.047.03 3.1.3). Kinds:
      disp    a DISP variable in some unit, a constant in none;
      symbol  a constant in some unit, a DISP variable, a store or an array in none;
      store   stored in some unit, nothing else decided: a variable, global or DISP not decided.
    A name with no evidence or with evidence that disagrees is left out."""
    ev = {}
    for uses in unit_uses.values():
        for nm, u in uses.items():
            k = choose_kind(u)[0]
            if k in ("disp", "symbol", "store", "array"):
                ev.setdefault(nm, set()).add(k)
    out = {}
    for nm, e in ev.items():
        if "disp" in e and not e & {"symbol", "array"}:
            out[nm] = "disp"
        elif "symbol" in e and not e & {"disp", "store", "array"}:
            out[nm] = "symbol"
        elif e == {"store"}:
            out[nm] = "store"
    return out


def corpus_of(units_uses):
    """The evidence of all units for mode uses --corpus: UNITS_USES, the unit_uses result of every unit, in;
    (corpus_kinds of the names each unit does not declare, the names stored through a quote in any unit, the SUBR
    entries of all units) out - the corpus, corpus_q and corpus_e that compile_unit takes."""
    every, corpus_q, corpus_e = {}, set(), set()
    for i, uu in enumerate(units_uses):
        every[i] = uu[4]
        corpus_q.update(uu[5])
        corpus_e.update(uu[6])
    return corpus_kinds(every), corpus_q, corpus_e


def prelude_entry(cu):
    """What prelude-<v>.json holds for one unit compiled in mode uses (compile_unit result CU): its prelude lines,
    one for each stand-in line, and the kind decided for each name."""
    return {"lines": cu["prelude"], "kinds": {k: v[0] for k, v in cu["decided"].items()}}


def corpus_form(kind, ck, value=None):
    """The form for a name whose own uses give KIND (read, store, unused) when the other units give
    CK (corpus_kinds), or None to keep the unit's own default:
      disp elsewhere -> a DISP variable;
      store elsewhere, this unit only reads it, and its list value is outside -128..127 -> a global
      variable (the form a stored name gets). A stored name is a variable, global or DISP; a DISP
      variable is addressed B-relative with the 8-bit signed displacement of the instruction (ND-100
      memory reference instructions, ",B" mode: displacement -128..127), so a value outside that range
      cannot be a DISP variable's.
    Why the value test: measured on L07, 5CPUSTOPPED (value 177763 = -15) is stored in U20
    (MP-P2-N500.NPL), and there the image has a DISP variable: XTER500 at 145372 starts LDA -15,B
    (IF 5CPUSTOPPED><0) and OKRET has MIN -15,B (MIN 5CPUSTOPPED), 145450; U04's IF 5CPUSTOPPED><0
    (CC-P2-N500.NPL line 299) is SAA 177763, a constant, in the image at 022552-. So a store elsewhere
    alone does not make a global, and the kinds of one name differ between units; the link rule (every
    word equal) is the proof for each routine."""
    if kind not in ("read", "store", "unused") or ck is None:
        return None
    if ck == "disp":
        return "disp"
    if ck == "store" and kind in ("read", "unused") and value is not None:
        v = value - 0o200000 if value & 0o100000 else value
        if not -128 <= v <= 127:
            return "global"
    return None


TYPE_OF_WORDS = {1: "INTEGER", 2: "DOUBLE", 3: "REAL"}
# the longest stand-in line written: below the 127 characters NPL-1896D reads (npl.c, measured)
PRELUDE_LINE_MAX = 120


def uses_prelude(lines, values, marks, uses, open_as="default", missing=None, declared=None, corpus=None,
                 qpointers=None, entries=None, macwords=None):
    """mode "uses": the prelude lines rewritten by choose_kind, one line for one line. A name whose
    kind needs a value the list does not have keeps "INTEGER NAME" (no value is made up).
    The kinds the uses do not decide (store, read, unused, and a conflict) get, with open_as
    "default": store -> a global variable with the list's value as its address (its MAC word
    NAME=*;0 becomes NAME=v, rewrite_mac); read, unused and conflict -> SYMBOL NAME=v (the run-3 form),
    a wide read -> a global variable as for store;
    "disp": store and read (and wide ones) -> a DISP variable with the list's value.
    corpus ({name: kind} from corpus_kinds): before the open_as default, a store, read or unused name
    takes the form the other units' uses decide (corpus_form).
    qpointers (quoted_pointers): names declared "DISP v; INTEGER POINTER NAME; PSID", added to the stand-in
    lines after the missing names, the same way.
    entries (a set: the SUBR entry names of the other units, subr_entries; None = off): a stand-in whose only
    uses here are GO (kind none, with a go use), that the unit does not declare, and that is a SUBR entry
    of another unit or has a value in the symbol list, is declared as an entry with no body,
    "SUBR NAME; RBUS". Measured on NPL-1896D (probes QK07..QK11): GO to an entry declared that way is
    JMP I (NAME, and IF ... GO NAME is SKP .. UEQ then JMP I (NAME; GO to a name not seen is JMP NAME, and
    IF ... GO NAME is JAZ NAME; GO to a label of the same unit is JMP NAME. A plain JMP NAME has an 8-bit
    P-relative displacement, and a declared INTEGER cannot be a GO target (ILL. OPERATION), so a GO target
    outside the unit is reached in the image only through a declared entry. Seen on L07: U37 MSG
    (RP-P2-MONCALLS.NPL) GO RET is JMP I *+7 in the image at 102514; no unit of ours declares RET, it is a
    stand-in of U37 with value 10341 in SYMBOL-1-LIST. Not every such name has to be an entry in the real
    build; each routine is proved by the link rule only.
    macwords (a set: the permanent symbols of our mac, mac_words; None = off): a stand-in that is one of them and
    has no use at all in the NPL text gets no line. add-prelude.py reads the MAC text after a label as NPL
    ("REDOM: *PON": it stops at "*" only at the start of a statement), so it declared the instruction names of
    such lines; the real source does not declare them. Measured on NPL-1896D and the real MAC (ND-100 oracle,
    2026-12-20): "INTEGER PON" with "*PON" is "PON=*;0" and "PON" in the MAC text, and the real MAC answers
    ILL. MNEMONIC PON (our mac takes the variable's address); with no declaration "*PON" is 150410. A name the
    real compiler knows as a MAC word (IOF) is written ",IOF=*;0", so its * lines were right, but it is not
    declared in the source either.
    Returns (lines, {name: (kind, why)}, names whose MAC word gets the value)."""
    out = list(lines)
    decided = {}
    mac_value = set()
    qset = set(qpointers or ())
    for i, nm in enumerate(prelude_names(lines)):
        if nm in marks:
            out[i] = ""
            decided[nm] = ("mark", None)
            continue
        if macwords is not None and nm in macwords and not uses.get(nm):
            out[i] = ""
            decided[nm] = ("mac word", "a MAC instruction or register word used only in MAC text")
            continue
        if declared and nm in declared:
            # add-prelude.py did not see a declaration that goes on over a line end (@ICR) or one on a line it
            # skipped: the unit declares the name itself, and a stand-in would be a second declaration
            out[i] = ""
            decided[nm] = ("declared", None)
            continue
        kind, why, words = choose_kind(uses.get(nm, {}))
        if kind == "none" and "go" in uses.get(nm, {}) and (nm in (entries or ()) or entries is not None and nm in values) and nm not in qset:
            out[i] = "SUBR %s; RBUS" % nm
            decided[nm] = ("entry", "GO to a SUBR entry of another unit")
            continue
        if nm in qset and kind in QPTR_KINDS and words == 1:
            out[i] = disp_or_global(values[nm], "INTEGER POINTER", nm, mac_value)
            decided[nm] = ("quoted pointer", "stored to through a quote, so a POINTER (quote_stores); own uses: " + kind +
                           ("" if out[i].startswith("DISP") else "; " + DISP_NOT_FIT))
            continue
        has = nm in values
        typ = TYPE_OF_WORDS[words]
        form = kind
        cf = corpus_form(kind, (corpus or {}).get(nm), values.get(nm))
        if cf is not None:
            form = cf
            why = (why + "; " if why else "") + "%s by the uses in the other units" % cf
        elif kind in ("store", "read") and open_as == "disp":
            form = "disp"
        elif kind == "store" or (kind == "read" and words > 1):
            form = "global"
        elif kind in ("read", "unused", "conflict"):
            form = "symbol"
        elif kind == "array":
            form = "array"
        if kind == "none":
            out[i] = ""
        elif not has:
            if kind == "array":
                out[i] = "%s ARRAY %s" % (typ, nm)
            elif words > 1:
                out[i] = "%s %s" % (typ, nm)
            why = (why + "; " if why else "") + "no value in the symbol list"
        elif form == "disp":
            out[i] = disp_or_global(values[nm], typ, nm, mac_value)
            if not out[i].startswith("DISP"):
                why = (why + "; " if why else "") + DISP_NOT_FIT
        elif form == "global":
            out[i] = "%s %s" % (typ, nm)
            mac_value.add(nm)
        elif form == "array":
            # "INTEGER ARRAY NAME" is NAME=*;0 in MAC (measured NPL-1896D), its element code
            # LDA ,X I (NAME; the MAC word becomes NAME=v as for a global (rewrite_mac)
            out[i] = "%s ARRAY %s" % (typ, nm)
            mac_value.add(nm)
        elif form == "symbol":
            out[i] = "SYMBOL %s=%o" % (nm, values[nm])
        decided[nm] = (kind, why)
    # names no line declares (missing_names): their declarations are added to the last stand-in line,
    # after a ";", so no line number of the unit moves; only the kinds that have one form (disp,
    # symbol, array) and a value in the list are added, the rest are said in decided
    n = len(prelude_names(lines))
    for nm in sorted(missing or ()):
        kind, why, words = choose_kind(uses.get(nm, {}))
        if nm in qset and kind in QPTR_KINDS and words == 1:
            continue  # declared below as a quoted pointer
        if kind == "none" and "go" in uses.get(nm, {}) and (nm in (entries or ()) or entries is not None and nm in values):
            if n > 0 and _add_line(out, n, "SUBR %s; RBUS" % nm):
                decided[nm] = ("missing entry", "GO to a SUBR entry of another unit")
            else:
                decided[nm] = ("missing entry", "not added: no stand-in line with room")
            continue
        typ = TYPE_OF_WORDS[words]
        text = None
        cf = corpus_form(kind, (corpus or {}).get(nm), values.get(nm))
        if cf is not None and nm in values:
            why = (why + "; " if why else "") + "%s by the uses in the other units" % cf
        if nm not in values:
            why = (why + "; " if why else "") + "no value in the symbol list"
        elif n == 0:
            why = (why + "; " if why else "") + "the unit has no stand-in line to add it to"
        elif kind == "disp" or cf == "disp":
            text = disp_or_global(values[nm], typ, nm, mac_value)
            if not text.startswith("DISP"):
                why = (why + "; " if why else "") + DISP_NOT_FIT
        elif cf == "global":
            text = "%s %s" % (typ, nm)
            mac_value.add(nm)
        elif kind == "symbol" or (kind in ("read", "unused") and words == 1):
            # read only: the same form as a read-only stand-in (the run-3 SYMBOL form, not decided by the uses)
            text = "SYMBOL %s=%o" % (nm, values[nm])
        elif kind == "array":
            text = "%s ARRAY %s" % (typ, nm)
            mac_value.add(nm)
        elif kind in ("store", "read"):
            # stored, or loaded wide: a global variable whose MAC word gets the list's value, as a stand-in
            text = "%s %s" % (typ, nm)
            mac_value.add(nm)
        else:
            why = (why + "; " if why else "") + "kind %s is not added" % kind
        if text:
            # the first stand-in line, from the last one up, with room for it: a line of 128 or more
            # characters is TOO LONG INPUT LINE on NPL-1896D (npl.c, measured U02 U06)
            for j in range(n - 1, -1, -1):
                joined = out[j] + "; " + text if out[j] else text
                if len(joined) <= PRELUDE_LINE_MAX:
                    out[j] = joined
                    break
            else:
                why = (why + "; " if why else "") + "no room on the stand-in lines"
                if kind == "array":
                    mac_value.discard(nm)
        decided[nm] = ("missing " + kind, why)
    done = set(prelude_names(lines))
    for nm in qpointers or ():
        if nm in done:
            continue
        kind = choose_kind(uses.get(nm, {}))[0]
        if not (kind in QPTR_KINDS and choose_kind(uses.get(nm, {}))[2] == 1):
            decided[nm] = ("quoted pointer", "not added: its own uses give kind " + kind)
            continue
        text = disp_or_global(values[nm], "INTEGER POINTER", nm, mac_value)
        if n > 0 and _add_line(out, n, text):
            decided[nm] = ("quoted pointer", "stored to through a quote, so a POINTER (quote_stores)")
        else:
            decided[nm] = ("quoted pointer", "not added: no stand-in line with room")
    return out, decided, mac_value


# the kinds of the plain uses a DISP INTEGER POINTER also compiles for: none (GO NAME is JMP I,B NAME, measured
# QK05) and unused. Not read, store or a field: a plain use of a pointer goes through it (LDA I ,B NAME), not
# to its own word, so those uses would change their words; they are left to the kinds the uses give.
QPTR_KINDS = {"none", "unused"}



# ---------------------------------------------------------------------------------------------
# The declaration of an outside name from the image words
# ---------------------------------------------------------------------------------------------

# ND-100 memory reference instructions: operation in bits 15-11, X bit 10, I bit 9, B bit 8, a signed 8-bit
# displacement in bits 7-0 (ND-100 Reference Manual ND-06.014.2A, memory reference instructions). The operation
# words are the ones our mac writes for "OP 1" less 1 (assembled 2026-12-26, all 23 below).
MRI_OPS = {0o000000: "STZ", 0o004000: "STA", 0o010000: "STT", 0o014000: "STX", 0o020000: "STD", 0o024000: "LDD",
           0o030000: "STF", 0o034000: "LDF", 0o040000: "MIN", 0o044000: "LDA", 0o050000: "LDT", 0o054000: "LDX",
           0o060000: "ADD", 0o064000: "SUB", 0o070000: "AND", 0o074000: "ORA", 0o100000: "FAD", 0o104000: "FSB",
           0o110000: "FMU", 0o114000: "FDV", 0o120000: "MPY", 0o124000: "JMP", 0o134000: "JPL"}
MRI_X, MRI_I, MRI_B = 0o2000, 0o1000, 0o400
# the operations that load or store 2 or 3 words (LDD/STD a double word, LDF/STF the 48-bit float)
MRI_WIDE = {0o020000: "DOUBLE", 0o024000: "DOUBLE", 0o030000: "REAL", 0o034000: "REAL"}


def _mri(w):
    op = w & 0o174000
    return (op, w & (MRI_X | MRI_I | MRI_B), w & 0o377) if op in MRI_OPS else None


def image_kind(ours, image, addr, value, cell):
    """The declaration one image word asks for, or None. OURS: our instruction word at ADDR; IMAGE: the image word
    there; VALUE: the outside name's list value; CELL(a): the image word at address a (None when not in the image).
    Only when both are the same memory reference operation and the address modes (X, I, B) differ; the image word
    itself must then confirm the value:
      disp     image ",B" direct, its displacement = the value's low 8 bits: a B-relative variable, "DISP v" (ND-60.047.03
               3.1.2: DISP variables are B-relative addressed);
      pointer  image "I ,B" with that displacement: a DISP INTEGER POINTER (a CALL or GO through it is JPL I v,B);
      entry    image "I" P-relative JMP/JPL and the cell it goes through holds the value: GO/CALL to an entry declared
               "SUBR NAME; RBUS" (uses_prelude: GO to a declared entry is JMP I (NAME, measured QK07..QK11);
      global   image "I" P-relative of any other operation and the cell holds the value: a global variable whose
               address is the value (its MAC word NAME=*;0 becomes NAME=v, rewrite_mac).
    An X-relative image word decides nothing (X adds a register, the name is not the whole address).
    Measured on XC-P2-1 (U43, L07): NCBRK, CURMA, WT10..WT13, DODMA, the seven hand decisions of pilot 2."""
    a, b = _mri(ours), _mri(image)
    if a is None or b is None or a[0] != b[0] or a[1] == b[1] or b[1] & MRI_X:
        return None
    k = image_mode_kind(image, addr, value, cell)
    return None if k == "xfield" else k


def image_mode_kind(image, addr, value, cell):
    """What the image word IMAGE at ADDR alone says of a name of list VALUE, or None: "xfield" (",X" direct, its
    displacement = the value's low 8 bits: a field off X), "disp" (",B" direct, the same check), "pointer" ("I ,B",
    the same check), "entry" / "global" ("I" P-relative JMP/JPL, or another operation, through a cell CELL(a) holding
    the value). Not a memory reference word, or no check met: None. The address mode rules of image_kind."""
    b = _mri(image)
    if b is None:
        return None
    mode, disp = b[1], b[2]
    if mode & (MRI_B | MRI_X):
        if disp != value & 0o377 or (mode & MRI_X and mode & (MRI_B | MRI_I)):
            return None
        if mode & MRI_X:
            return "xfield"
        return "pointer" if mode & MRI_I else "disp"
    if mode == MRI_I:
        if cell(_cell_target(addr, disp)) != value:
            return None
        return "entry" if b[0] in (0o124000, 0o134000) else "global"
    return None


def _cell_target(addr, disp):
    """The address a P-relative memory reference word at ADDR with 8-bit displacement DISP reads."""
    return (addr + _sext8(disp)) & 0xFFFF


def array_cell_kind(ours, image, addr, value, cell):
    """"global" when the image word IMAGE at ADDR is the same operation as OURS (our word, its modes from the MAC
    text), both ",X I" P-relative, the cell the image word reads (CELL(a)) holds the list VALUE, and VALUE does not
    fit a DISP (disp_fits); else None. ",X I" P-relative is an array element through a cell holding the array's
    address (LDA ,X I (NAME, uses_prelude "array"), so the cell holding the value says the name is that address.
    A DISP variable would give the same cell when its value fits, so only a value that does not fit decides: the real
    NPL refuses that DISP (ILL. DISP), and a global INTEGER, whose MAC word becomes NAME=v (rewrite_mac), writes the
    value. Measured on L07 U44 (XC-P2-2.NPL "INTEGER ARRAY 9CLOC=9CLO0,X9CLOC=9CLO1"): ADD ,X I at 027400.. through
    cells 027406 = 004127 and 027413 = 004130, the list values of 9CLO0 and 9CLO1; the hand probe of
    nd-source-segment-060-2026-12-26 with INTEGER 9CLO0 / 9CLO1 gave both words and no npl error."""
    a, b = _mri(ours), _mri(image)
    if a is None or b is None or a[0] != b[0] or a[1] != MRI_X | MRI_I or b[1] != MRI_X | MRI_I:
        return None
    if disp_fits(value) or cell(_cell_target(addr, b[2])) != value:
        return None
    return "global"


# The single-word operations whose 2- or 3-word forms the image can have in their place, same mode and displacement:
# a DISP variable declared INTEGER that the image loads or stores as a DOUBLE (LDD/STD) or a REAL (LDF/STF).
WIDE_OF = {0o044000: (0o024000, 0o034000), 0o004000: (0o020000, 0o030000)}


def width_kind(ours, image, value, addr=None, cell=None):
    """"disp" when OURS (our LDA/STA word) and IMAGE are the same mode, ",X" or ",B" direct, the image operation is
    the wide form of ours (WIDE_OF: LDD/LDF for LDA, STD/STF for STA) and its displacement is the list VALUE's low
    8 bits; "global" when both are "I" P-relative, the image operation is the wide form and the cell it reads
    (CELL(a), OURS at ADDR) holds VALUE (image_mode_kind); else None. image_decl then takes the width from the image
    word (MRI_WIDE): "DISP v; DOUBLE NAME; PSID", "DOUBLE NAME".
    Measured in L07 (docs/measurements/nd-source-shifts-2026-12-26): U12 MEMAD (value 15, prelude DISP INTEGER)
    is LDD 15,X / STD in the image where our npl writes LDA ,X MEMAD; U11 ABAD3 (23) the same. The global form:
    L07 U20 135314 LDD I (5HIST (cell 110062) where ours, with the prelude's INTEGER 5HIST, writes LDA I; the real
    NPL writes LDD I (CD for a global DOUBLE CD (tests/npl/probes EDA400B)."""
    a, b = _mri(ours), _mri(image)
    if a is None or b is None or b[0] not in WIDE_OF.get(a[0], ()) or a[1] != b[1]:
        return None
    if b[1] == MRI_I:
        if addr is None or cell is None:
            return None
        return "global" if image_mode_kind(image, addr, value, cell) == "global" else None
    if b[1] not in (MRI_X, MRI_B) or b[2] != value & 0o377:
        return None
    return "disp"


def disp_array_kind(ours, image, value):
    """"disparray" when OURS is ",X I" P-relative (an element of a global array through the cell holding its
    address: LDA ,X I (NAME) and IMAGE is the same operation ",X ,B" with displacement = the list VALUE's low 8 bits;
    else None. That word is an element of an array in the B area: the real NPL-1896D writes "DISP 42; INTEGER ARRAY
    PUNDF; PSID" then X:=PUNDF(A) as LDX ,X ,B PUNDF, word 056442 (probe SH03, 0 errors), the word L07 U12 has where
    our npl, with the prelude's global INTEGER ARRAY PUNDF, writes LDX ,X I (PUNDF and a pool cell
    (docs/measurements/nd-source-shifts-2026-12-26: PUNDF, and U11 RERRC, RHSTA, WERRC, WHSTA)."""
    a, b = _mri(ours), _mri(image)
    if a is None or b is None or a[0] != b[0] or a[1] != MRI_X | MRI_I or b[1] != MRI_X | MRI_B:
        return None
    return "disparray" if b[2] == value & 0o377 else None


# Argument instructions our npl writes for a SYMBOL (its value in the instruction), the memory reference operation
# the image has in their place for a DISP name, and the forms of it that are measured: "cell", P-relative direct
# through a cell holding the value (A:=X+"QQ" is ADD (QQ for a DISP QQ, AAA 3 for SYMBOL QQ=3: real NPL probes SH07,
# SH08; "LP5MF"-"MFUNC"+B=:B is SAA 177766 for SYMBOL LP5MF=177766 and LDA (LP5MF for an INTEGER or a DISP LP5MF:
# real NPL probes QS01..QS08, docs/measurements/nd-source-all-units-2026-12-26.md, L07 U06 044104); "b", ",B" direct
# with displacement = the value (a DISP variable: U12 SUSI3 SAT/LDT 26,B, U21 MPRFU SAA/LDA 20,B, U42 TDTAF SAT/LDT
# 15,B, TDTAL SAX/LDX 16,B, read in docs/measurements/nd-source-shifts-2026-12-26); "global", "I" P-relative through
# a cell holding the value (a global INTEGER at that address, its MAC word NAME=v: real NPL-1896D writes a global
# INTEGER G as LDA I (G for "G;" and A:=G, ADD I (G for A+G, LDT I (G for T:=G, LDX I (G for X:=G: probes KR01,
# D14-GLOBAL-INT, NK02, EQA05, IN24, IN33; SYMBOL G=73 as SAA 73, KR02; L07 U31 033556 "LGCOLDSTART;", LDA I through
# a cell holding 73). The "cell" form of SAT and SAX was not run on the real compiler, so it is not taken.
ARG_OPS = {"AAA": (0o060000, ("cell", "global")), "SAA": (0o044000, ("b", "cell", "global")),
           "SAT": (0o050000, ("b", "global")), "SAX": (0o054000, ("b", "global"))}


def arg_kind(op, image, addr, value, cell):
    """The kind one use of a SYMBOL in an argument instruction gives. OP: our MAC operation (ARG_OPS); IMAGE: the image word at ADDR; VALUE: the list value; CELL(a): the image word at a. "disp" ("b", "cell")
    or "global" when the image has ARG_OPS' operation in one of the forms it names and that form holds the value;
    else None. An image word equal to
    ours says nothing: the row is found by the value alone (arg_rows), so "1=:MTOR" on a line naming RTRES (value 1)
    is SAA 1 in both, and taking that as "RTRES is a SYMBOL" made L07 U16's DISP RTRES a SYMBOL (first try)."""
    want = ARG_OPS.get(op)
    b = _mri(image)
    if want is None or b is None or b[0] != want[0]:
        return None
    if "b" in want[1] and b[1] == MRI_B and b[2] == value & 0o377:
        return "disp"
    if "cell" in want[1] and b[1] == 0 and cell(_cell_target(addr, b[2])) == value:
        return "disp"
    if "global" in want[1] and b[1] == MRI_I and cell(_cell_target(addr, b[2])) == value:
        return "global"
    return None


# The argument instruction the image has in place of our memory reference word for a SYMBOL: the reverse of ARG_OPS.
# Real NPL writes a bare SYMBOL as its value in the argument instruction (probe K28: SYMBOL ABCD=20, A:=ABCD+1 is
# SAA 20; SH08: SYMBOL QQ=3, A:=X+"QQ" is AAA 3). Masks: the operation and its register field, without the argument.
SYMBOL_ARG_OF = {0o060000: 0o172400, 0o044000: 0o170400, 0o050000: 0o171000, 0o054000: 0o171400}


def symbol_kind(ours, image, value):
    """"symbol" when OURS is a P-relative memory reference word (direct or "I", no ,X / ,B: our use of a global
    INTEGER, LDA/ADD I (NAME) and IMAGE is the argument instruction of the same operation (SYMBOL_ARG_OF: ADD -> AAA,
    LDA -> SAA, LDT -> SAT, LDX -> SAX) whose signed 8-bit argument is the list VALUE; else None. A value outside
    -128..127 does not fit the argument (disp_fits), so it decides nothing. Measured in L07 U30 043620: our
    ADD I (LPTBS, the image AAA 20, LPTBS's list value 20 (docs/measurements/nd-source-remaining-2026-12-27)."""
    a = _mri(ours)
    if a is None or a[1] & (MRI_X | MRI_B) or a[0] not in SYMBOL_ARG_OF or not disp_fits(value):
        return None
    if image & 0o177400 != SYMBOL_ARG_OF[a[0]] or image & 0o377 != value & 0o377:
        return None
    return "symbol"


def disp_fits(value):
    """True when VALUE (a 16-bit word) is in -128..127, the only DISP values the real NPL-1896D takes: 177600 taken,
    177577, 200, 376, 377, 400, 170376 refused with ERROR, ILL. DISP (probes EDA0..EDS377, tests/npl/probes)."""
    v = value & 0xFFFF
    return v <= 0o177 or v >= 0o177600


# why a stand-in of the DISP form is a global in the prelude (disp_or_global); the base-field rule (base_decls) can
# still give its displacement from the image
DISP_NOT_FIT = "the list value does not fit a DISP (ILL. DISP): a global with the list value"


def disp_decl(value, typ, name):
    """"DISP v; TYP NAME; PSID", or None when VALUE does not fit a DISP (disp_fits): the real NPL-1896D answers
    ERROR, ILL. DISP and takes the declarations after it as globals, so the name gets a cell NAME=*;0 (probes EDA200,
    EDA400B; L07 U36: the prelude's DISP 144061 for BC1SE, a BFIELD field at -117, wrote a cell before MNADP)."""
    return "DISP %o; %s %s; PSID" % (value, typ, name) if disp_fits(value) else None


def disp_or_global(value, typ, name, mac_value):
    """The prelude text of a stand-in of the DISP form: disp_decl, or when VALUE does not fit a DISP the global
    "TYP NAME" whose MAC word gets the list value (NAME added to MAC_VALUE, as for every global stand-in): the real
    compiler would take the declaration after its ILL. DISP as a global too, but with a cell NAME=*;0 of its own,
    a word ND's code does not have (L07 U36: BC1SE=*;0 and BPIUS=*;0 before MNADP, where 016-S3SRPIT holds the
    words before the unit). The names a global was right for are kept: L07 U44 9CLO0/9CLO1 (INTEGER, by the image)."""
    t = disp_decl(value, typ, name)
    if t is None:
        mac_value.add(name)
        return "%s %s" % (typ, name)
    return t


def image_decl(kind, name, value, image):
    """The prelude text for an image_kind / refused_kind KIND; the type of a disp field or a global from the image
    operation (MRI_WIDE). A DISP whose value is outside -128..127 gives None: the real compiler refuses it
    (disp_fits), so no declaration of that form can be right."""
    typ = MRI_WIDE.get(image & 0o174000, "INTEGER")
    if kind == "disp":
        return disp_decl(value, typ, name)
    if kind == "pointer":
        return disp_decl(value, "INTEGER POINTER", name)
    if kind == "disparray":
        # only the INTEGER form was run on the real compiler (SH03); a wide array in a DISP was not
        return disp_decl(value, "INTEGER ARRAY", name) if typ == "INTEGER" else None
    if kind == "entry":
        return "SUBR %s; RBUS" % name
    if kind == "symbol":
        return "SYMBOL %s=%o" % (name, value)
    return "%s %s" % (typ, name)


# ---------------------------------------------------------------------------------------------
# The declaration of an outside name at a statement our npl refused (the six general rules of
# docs/measurements/nd-source-errors-2026-12-26/README.md). A refused statement writes no word, so image_kind has
# nothing of ours to compare with: the source form of the name stands in for our word, and the image words where
# the statement's code sits (after our last word before it) must confirm the list value.
# ---------------------------------------------------------------------------------------------

# a name in the source: letters and digits with at least one letter (5TSTATUS, CINDADDR); the canon5 form is matched
SRC_NAME = re.compile(r"[0-9A-Z]*[A-Z][0-9A-Z]*")
# the words before a bit number (BONE N, NBIT N, BZERO N; ND-60.047.03 bit operators) and before a jump target
BIT_WORDS = {"BONE", "BZERO", "NBIT", "BIT"}
JUMP_WORDS = {"CALL", "GO"}
# when one statement holds the name in more than one form, the first form of this list decides
REFUSED_FORMS = ("quoted_store", "quoted_field", "field_store", "field", "store", "call", "bit", "add")
# ND-100 stores (the image word of "=:NAME"): STZ STA STT STX STD STF
MRI_STORES = {0o000000, 0o004000, 0o010000, 0o014000, 0o020000, 0o030000}
# the jumps a CALL / GO through a DISP INTEGER POINTER is written as (JPL I v,B; JMP I v,B, measured QK05)
MRI_JUMPS = {0o124000, 0o134000}


def _name_places(part, name):
    """(text before, between quotes) of every place NAME (canon5) stands in the NPL text PART, in order."""
    quote = False
    for m in re.finditer(r'"|' + SRC_NAME.pattern, part):
        tok = m.group(0)
        if tok == '"':
            quote = not quote
            continue
        before = part[:m.start()]
        if canon5(tok) == name and not before[-1:].isalnum():
            yield before, quote


def quoted_only(source, name):
    """True when NAME (canon5) stands in the NPL text SOURCE, and every place it stands is between quotes ("P")."""
    places = [q for part in source.upper().split(";") for _b, q in _name_places(part, name)]
    return bool(places) and all(places)


def _name_forms(part, name):
    """The REFUSED_FORMS of every place NAME (canon5) stands in the statement text PART."""
    forms = set()
    for before, quote in _name_places(part, name):
        lead = before.rstrip()
        if quote:
            # the text before the opening quote decides: X."P" or =:"P"
            lead = lead[:lead.rfind('"')].rstrip() if '"' in lead else lead
            if lead.endswith("=:"):
                forms.add("quoted_store")
            elif lead.endswith("."):
                forms.add("quoted_field")
            continue
        words = lead.split()
        prev = words[-1] if words else ""
        if lead.endswith("."):
            # =:R.N stores into the field; any other R.N reads it
            reg = re.sub(r"[0-9A-Z]+$", "", lead[:-1].rstrip()).rstrip()
            forms.add("field_store" if reg.endswith("=:") else "field")
        elif lead.endswith("=:"):
            forms.add("store")
        elif prev in JUMP_WORDS:
            forms.add("call")
        elif prev in BIT_WORDS:
            forms.add("bit")
        elif lead.endswith(("+", "-")):
            forms.add("add")
    return forms


def refused_form(source, name):
    """The form NAME (canon5) has in the NPL text SOURCE (the refused statement), the first of REFUSED_FORMS it
    has, or None:
      quoted_field  X."P" (rule 1)          quoted_store  =:"P" (rule 1)
      field         X.N, unquoted (rule 2)  store         =:N (rule 3)
      field_store   =:X.N, unquoted (rule 2, the field stored to)
      call          CALL N, GO N (rule 6)   bit           BONE N, NBIT N, BZERO N (rule 4)
      add           R+N, R-N (rule 4)."""
    forms = set()
    for part in source.upper().split(";"):
        forms |= _name_forms(part, name)
    for f in REFUSED_FORMS:
        if f in forms:
            return f
    return None


def _bit_number(w):
    """The bit number of an ND-100 bit instruction word (BSET/BSKP 174000/175000, BSTC .. BORA 176000/177000):
    bits 6-3 (our mac: "BSKP ZRO DA 170" is 175175 for bit 17, assembled 2026-12-26), or None."""
    return (w >> 3) & 0o17 if w & 0o174000 == 0o174000 else None


def refused_kind(form, value, words, cell):
    """The kind of a name of list VALUE in the refused-statement FORM, from the image WORDS there ([(address,
    word)]), or None: the first word that confirms it, as (kind, word).
      quoted_field  an ",X" word, displacement = the value's low 8 bits: the name holds X's address -> "pointer";
      quoted_store  an ",B" direct store with that displacement (the name's own word gets the address) -> "pointer";
      field         an ",X" or ",B" direct word with that displacement that is no store -> "disp" (width from the
                    operation); field_store the same with a store word. The real NPL-1896D reads a field it is not
                    storing to (IF CSVXX.HDLCS=0 is LDA ,X HDLCS, probe KR09) and stores one after =: (0=:X.HDLCS is
                    STZ ,X HDLCS, KR11); a store word where a read stands is another statement's (L07 U30: STD ,X 0
                    where our refused IF CSVXX.HDLCSELECTION=0 was placed made HDLCS a DOUBLE against its LDA ,X 0);
      store         a store word: ",B" -> "disp", "I ,B" -> "pointer", "I" P-relative through the value -> "global";
      call          JMP/JPL "I ,B" with that displacement -> "pointer";
      bit           a bit instruction whose bit number is the value -> "symbol";
      add           an AAA/AAB/AAT/AAX word whose 8-bit argument is the value -> "symbol"."""
    for addr, w in words:
        if w is None:
            continue
        k = image_mode_kind(w, addr, value, cell)
        op = w & 0o174000
        if form == "quoted_field" and k == "xfield":
            return "pointer", w
        if form == "quoted_store" and k == "disp" and op in MRI_STORES:
            return "pointer", w
        stored = op in MRI_STORES
        if form in ("field", "field_store") and k in ("xfield", "disp") and stored == (form == "field_store"):
            return "disp", w
        if form == "store" and op in MRI_STORES and k in ("disp", "pointer", "global"):
            return k, w
        if form == "call" and k == "pointer" and op in MRI_JUMPS:
            return "pointer", w
        if form == "bit" and _bit_number(w) == value:
            return "symbol", w
        if form == "add" and w & 0o177000 in (0o172000, 0o173000) and w & 0o377 == value & 0o377:
            return "symbol", w
    return None


def _find_decl(lines, name):
    """Where the prelude LINES declare NAME: (line index, its ";" parts, first part, end part) with a
    "DISP v; ...; PSID" triple and a "SUBR NAME; RBUS" pair taken whole, or None."""
    pat = re.compile(r"(?<![0-9A-Z])" + re.escape(name) + r"(?![0-9A-Z])")
    for i, line in enumerate(lines):
        parts = [p.strip() for p in line.split(";")]
        for j, p in enumerate(parts):
            if pat.search(p):
                a, b = j, j + 1
                if j > 0 and parts[j - 1].startswith("DISP") and j + 1 < len(parts) and parts[j + 1] == "PSID":
                    a, b = j - 1, j + 2
                elif p.startswith("SUBR") and j + 1 < len(parts) and parts[j + 1] == "RBUS":
                    b = j + 2
                return i, parts, a, b
    return None


def current_decl(lines, name):
    """The declaration text the prelude LINES give NAME ("DISP v; INTEGER NAME; PSID" whole, _find_decl), or None.
    A part alone is not the declaration: "INTEGER 9CLO0" inside "DISP 4127; INTEGER 9CLO0; PSID" is a DISP variable,
    so asking whether a new text is already there must compare this whole text."""
    fd = _find_decl(lines, name)
    return None if fd is None else "; ".join(fd[1][fd[2]:fd[3]])


def _decl_shape(text):
    """(DISP or not, width word) of a declaration text: the width is DOUBLE / REAL, or INTEGER for the rest."""
    width = "DOUBLE" if "DOUBLE" in text else "REAL" if re.search(r"(?<![0-9A-Z])REAL ", text) else "INTEGER"
    return text.startswith("DISP"), width


DISP_DECL = re.compile(r"^DISP ([0-7]+); (INTEGER|INTEGER POINTER) ([0-9A-Z]+); PSID$")


def merge_decls(texts):
    """The one declaration the declaration TEXTS of one name (from different uses) give, or None when they disagree.
    One text is itself. "DISP v; INTEGER N; PSID" with "DISP v; INTEGER POINTER N; PSID" (same v, same N) is the
    pointer: the real NPL-1896D loads and stores a DISP INTEGER POINTER as a word ",B" direct ("LRSA"=:D is
    LDA ,B LRSA, probe QK04), the same word a DISP INTEGER gives, so the ",B" uses say nothing against the uses
    through it (I ,B; X."P"). L07 U06 TRNSF (-12): JPL I -12,B, LDA -12,X (X."TRNSF") and LDA -12,B. Any other
    pair (another width, another value, another kind) is a real conflict."""
    ts = set(texts)
    if len(ts) == 1:
        return next(iter(ts))
    got = [DISP_DECL.match(t or "") for t in ts]
    if None in got or len({(m.group(1), m.group(3)) for m in got}) != 1:
        return None
    ptr = [t for t, m in zip(ts, got) if m.group(2) == "INTEGER POINTER"]
    return ptr[0] if len(ptr) == 1 else None


# how far each way, and over how many of our words before a refused statement, statement_shift looks
SHIFT_REACH = 8
SHIFT_BACK = 4


def _same_form(ours, image):
    """True when our word OURS and the image word IMAGE are one instruction at two places: equal, or the same P-relative
    memory reference operation and mode (no ,B, and ,X only with I) whose displacement differs: a literal cell or
    a jump target reached from another place."""
    if ours == image:
        return True
    a = _mri(ours)
    if a is None or ours & 0o177400 != image & 0o177400:
        return False
    return not a[1] & MRI_B and (not a[1] & MRI_X or a[1] & MRI_I)


def statement_shift(ours, getw, end):
    """How many words (-SHIFT_REACH..SHIFT_REACH) the image has the code of a refused statement away from END, the
    address after our last word before it. OURS: {address: our word}; GETW(a): the image word at a. The shift is the
    one nearest 0 where our SHIFT_BACK words before END all stand in the image (_same_form); 0 when none does (the
    words at END are then read, as before). Our code before the statement can be longer or shorter than the image's
    (a name of another kind there): L07 U30 line 1103 X.SWHDEV=:HDEV, our words before one word later than the
    image's, LDA 4,X one word before END.
    GETW may be the get of a LocalImage (the image seen from our addresses): the search on the plain image comes
    first, as without it; only when it finds nothing and the view's shift at END is beyond SHIFT_REACH (a place the
    plain search cannot reach) is the fit looked for through the view (L07 U36 GTSEG, 21 words on). A view shift
    within reach adds nothing the plain search did not try: L07 U38 line 134, `IF "BFIELD".PASSTYPE=0`, nothing fits
    at 132604, where the image has the statement, and the view (moved 2 there) found a false fit at 132606. The
    image address of END + the shift returned is LocalImage.start_of(END + shift)."""
    # a LocalImage by what it has, not by its class: errs.py loads its own copy of this module
    view = getattr(getw, "__self__", None)
    if not hasattr(view, "found_at"):
        view = None
    s = _statement_fit(ours, view.getw if view else getw, end)
    if view is None:
        return 0 if s is None else s
    if s is None:
        far = abs(((view.at(end) - end + 0x8000) & 0xFFFF) - 0x8000) > SHIFT_REACH
        x = _statement_fit(ours, getw, end) if far else None
        if x is not None:
            return view.found_at(end + x, view.at(end + x)) - end
        s = 0
    return view.found_at(end + s, end + s) - end


def _statement_fit(ours, getw, end):
    """statement_shift's search on one image reader: the shift nearest 0, or None when none fits."""
    back = [ours.get(end - k) for k in range(1, SHIFT_BACK + 1)]
    if None in back:
        return None
    for s in sorted(range(-SHIFT_REACH, SHIFT_REACH + 1), key=lambda x: (abs(x), x)):
        imgs = [getw(end - k + s) for k in range(1, SHIFT_BACK + 1)]
        if None not in imgs and all(_same_form(o, i) for o, i in zip(back, imgs)):
            return s
    return None


# how far each way local_shifts looks for the image's place of our words, from the shift it had before. L07 U24
# (MP-P2-PIOC-DRIV), placed by PILER alone: our words 31 above the image's at the unit start (25 of them literal cells
# of names the image addresses ",B"), so the reach is more than that.
LOCAL_REACH = 40


def _window_fits(ours, getw, start, s, k):
    """True when our K words from START all stand in the image S words away (_same_form) and at least one of them is
    an equal word that is not 000000 (a run of zeros or of displacement-only matches is found anywhere)."""
    real = False
    for a in range(start, start + k):
        o, i = ours.get(a), getw((a + s) & 0xFFFF)
        if o is None or i is None or not _same_form(o, i):
            return False
        real = real or (o == i and o != 0)
    return real


def local_shifts(ours, getw, reach=LOCAL_REACH, k=SHIFT_BACK):
    """{our address: S}, the image has our word at address + S. OURS: {address: our word} of one group, compared at
    the group's distance; GETW(a): the image word at a. Going up through our words from shift 0, each word keeps the
    shift before it when our K words before it stand there (_window_fits); else the shift nearest the one before
    (within REACH) where the K words before it stand, else the K words after it; else it keeps the shift before.
    When the shift the K words before give does not hold the word's own operation (_same_operation) and the K words
    after it stand at a shift that does, that one is taken: the first word after the image's extra words.
    A group placed by one label has our code before that label longer or shorter than the image's (a name the image
    addresses ",B" is a literal cell in ours, L07 U24: STA I (PIXLB at our 100257 is STA ,B 43 at 100307, 30 words
    on), so its uses are read in the image at their own place (name_rows WHERE), not at the group's distance."""
    out, s = {}, 0
    order = lambda x: (abs(x - s), x)

    def fit(start):
        return next((x for x in sorted(range(s - reach, s + reach + 1), key=order)
                     if _window_fits(ours, getw, start, x, k)), None)

    for a in sorted(ours):
        hit = fit(a - k)
        if hit is None or not _same_operation(ours[a], getw((a + hit) & 0xFFFF)):
            # the word right after a place where the image has words ours has not: the K words before it still
            # stand at the old shift, the K after it at the new one, and its own operation says which it belongs to
            # (L07 U15 072207, LDX (5234 at 0 against 146151, LDX I at 16 after the 16 words of missing source)
            after = fit(a + 1)
            if after is not None and (hit is None or _same_operation(ours[a], getw((a + after) & 0xFFFF))):
                hit = after
        if hit is not None:
            s = hit
        out[a] = s
    return out


def _same_operation(ours, image):
    """True when OURS and IMAGE are equal, or the same memory reference operation in any address mode (the mode is
    what image_kinds reads, so it may differ)."""
    if image is None:
        return False
    if ours == image:
        return True
    a, b = _mri(ours), _mri(image)
    return a is not None and b is not None and a[0] == b[0]


def local_place(ours, getw):
    """The function our address -> the image address of our word there (local_shifts), for name_rows WHERE."""
    return LocalImage(getw, local_shifts(ours, getw)).place


class LocalImage:
    """The image seen from our addresses: get(a) is the image word at at(a), our address A moved by the local_shifts
    shift of our nearest word at or below A (0 below the first). statement_shift looks only SHIFT_REACH words each way,
    so a refused statement read through this view is found near where our words before it stand in the image, not
    near our own address: L07 U36 GTSEG (`A:="FREDS"+"BFIELD".BPIUSIX`) is at 124424 in 016-S3SRPIT, ours at 124403,
    the shift grown to 21 over the group by the `@LIB CXCPU` code L07 holds and ours not."""

    def __init__(self, getw, shifts):
        self.getw = getw
        self.keys = sorted(shifts)
        self.shifts = shifts
        self.starts = {}

    def place(self, a):
        """The image address of our word at A (its own shift, 0 when A holds no word of ours): local_place."""
        return (a + self.shifts.get(a, 0)) & 0xFFFF

    def at(self, a):
        """The image address of our address A, by the shift of our nearest word at or below it."""
        i = bisect.bisect_right(self.keys, a) - 1
        return (a + (self.shifts[self.keys[i]] if i >= 0 else 0)) & 0xFFFF

    def get(self, a):
        return self.getw(self.at(a))

    def found_at(self, a, image):
        """Keep IMAGE as the image address statement_shift found for the view address A; returns A."""
        self.starts[a & 0xFFFF] = image & 0xFFFF
        return a

    def start_of(self, a):
        """The image address of the view address A that statement_shift returned (found_at), else at(A)."""
        return self.starts.get(a & 0xFFFF, self.at(a))


def split_decls(seen):
    """({name: text}, {name: [texts]}) from SEEN {name: set of declaration texts}: a name given one text is decided,
    a name given more is a conflict."""
    decls, conflicts = {}, {}
    for n, ts in seen.items():
        if len(ts) == 1:
            decls[n] = next(iter(ts))
        else:
            conflicts[n] = sorted(ts)
    return decls, conflicts


def refused_decls(records, src_lines, plines, values, at):
    """The declarations the six rules give at our npl's refused statements. RECORDS: npl --messages=json records
    (line, classic, element); SRC_LINES: the compiled unit.npl lines; PLINES: its prelude lines; VALUES: list
    values; AT(record): (the image words where the refused statement's code sits as [(address, word)], CELL(a) the
    image word at any address), or None.
    The record's element (canon5) is decided by its source form (refused_form) and refused_kind. For an
    ILL. OPERATION the other outside names of the same statement are decided too, but changed only when their
    image operation has another width than their declaration (rule 3: X.SUSDP=:SCCDP is refused at the store, the
    wrong one is SUSDP). A name declared for MAC only ("*N=v", rule 5) is decided like any other; apply_decls puts
    the NPL declaration in place of the MAC part. Returns ({name: text}, {name: [texts]} for names given two)."""
    seen = {}
    for r in records:
        el = canon5(r.get("element") or "")
        if el not in values or not 0 < r["line"] <= len(src_lines):
            continue
        got_at = at(r)
        if not got_at or not got_at[0]:
            continue
        words, cell = got_at
        source = src_lines[r["line"] - 1].upper()
        parts = [p for p in source.split(";") if el in {canon5(n) for n in SRC_NAME.findall(p)}]
        names = [el]
        if "ILL. OPERATION" in r["classic"]:
            for p in parts:
                for n in SRC_NAME.findall(p):
                    n5 = canon5(n)
                    if n5 in values and n5 not in names:
                        names.append(n5)
        for n in names:
            form = refused_form(source, n)
            got = refused_kind(form, values[n], words, cell) if form else None
            text = image_decl(got[0], n, values[n], got[1]) if got else None
            if text is None:
                continue
            fd = _find_decl(plines, n)
            now = "; ".join(fd[1][fd[2]:fd[3]]) if fd else ""
            if now == text:
                continue
            if n != el and (not now or _decl_shape(now)[0] != _decl_shape(text)[0]
                            or _decl_shape(now)[1] == _decl_shape(text)[1]):
                continue
            seen.setdefault(n, set()).add(text)
    return split_decls(seen)


# R+"N1-N2" / R-"N1+N2": a register plus or minus a quoted sum of two names (ND-60.047.03: a quoted text is a MAC
# expression), and the argument instruction that adds a constant to each register (AAB AAA AAT AAX)
QUOTED_SUM = re.compile(r'(?<![0-9A-Z."])([ABTX])\s*([+-])\s*"([0-9A-Z]+)([+-])([0-9A-Z]+)"')
ADD_ARG_OF = {"B": 0o172000, "A": 0o172400, "T": 0o173000, "X": 0o173400}


def quoted_sum_decls(records, src_lines, values, at):
    """The SYMBOL a name in no list has, from a refused statement R+"U-K" (any order of U and K, + or -) where K has a
    list value and U none: the first image word where the statement's code sits that adds a constant to R
    (ADD_ARG_OF) gives the sum, U is solved from it and declared "SYMBOL U=v". Real NPL takes a quoted sum of two
    SYMBOLs as one argument (T+"BRRSR-BRRDR" is AAT 1, probe NQ06) and refuses an INTEGER in it (ILL. OPERATION,
    NQ01); our npl refuses the sum while U has no declaration. RECORDS, SRC_LINES, VALUES, AT: as refused_decls.
    Measured: L07 U19 T+"RDCR-WDCR" (WDCR 17), AAT -1 in the image at all three places. Returns ({name: text},
    {name: [texts]})."""
    seen = {}
    for r in records:
        if not 0 < r["line"] <= len(src_lines):
            continue
        got_at = at(r)
        if not got_at or not got_at[0]:
            continue
        for m in QUOTED_SUM.finditer(src_lines[r["line"] - 1].upper()):
            reg, sign, n1, op, n2 = m.groups()
            c1, c2 = canon5(n1), canon5(n2)
            if (c1 in values) == (c2 in values):
                continue
            arg = next((w for _a, w in got_at[0] if w is not None and w & 0o177400 == ADD_ARG_OF[reg]), None)
            if arg is None:
                continue
            total = _sext8(arg & 0o377) * (1 if sign == "+" else -1)   # = n1 op n2
            if c1 in values:
                unknown, v = c2, (total - values[c1]) * (1 if op == "+" else -1)
            else:
                unknown, v = c1, total - values[c2] * (1 if op == "+" else -1)
            seen.setdefault(unknown, set()).add("SYMBOL %s=%o" % (unknown, v & 0xFFFF))
    return split_decls(seen)


MAC_NAME = re.compile(r"(?<![0-9A-Z])[0-9A-Z]*[A-Z][0-9A-Z]*(?![0-9A-Z])")


MRI_BY_NAME = {v: k for k, v in MRI_OPS.items()}
MAC_LITERAL = re.compile(r"^\(([0-7]+)$")


def mac_instruction(text):
    """The memory reference word our MAC line TEXT asks for, from the text (operation, I, ,X, ,B; displacement 0),
    or None. Our assembled word cannot be used when the operand does not fit the displacement: "JMP WT10" with WT10
    a SYMBOL 33542 is 157542, the value added over the operation bits."""
    toks = text.split()
    if not toks or toks[0] not in MRI_BY_NAME:
        return None
    w = MRI_BY_NAME[toks[0]]
    for tk in toks[1:]:
        if tk == "I":
            w |= MRI_I
        elif tk.startswith(",X"):
            w |= MRI_X
        elif tk.startswith(",B"):
            w |= MRI_B
    return w


MAC_EQUATE = re.compile(r"^\s*([0-9A-Z]{1,5})=([0-9A-Z]{1,5})\s*$")


def mac_equates(mac_lines, names):
    """{local: outside name} for every MAC line "LOCAL=NAME" of MAC_LINES whose right side is one of NAMES and whose
    left side is not. Our npl writes an array placed on a name ("INTEGER ARRAY 9CLOC=9CLO0", XC-P2-2.NPL) that way.
    A local equated to two different names is left out."""
    out, bad = {}, set()
    for ln in mac_lines:
        m = MAC_EQUATE.match(ln)
        if not m or m.group(2) not in names or m.group(1) in names:
            continue
        if out.get(m.group(1), m.group(2)) != m.group(2):
            bad.add(m.group(1))
        out[m.group(1)] = m.group(2)
    return {k: v for k, v in out.items() if k not in bad}


def name_rows(rows, mac_lines, names, values, getw, line_names=None, equated=False, quoted_lines=None, where=None):
    """Every listing row that is a use of one outside name: (name, address, our word, image word, quoted). QUOTED is
    True when QUOTED_LINES ({MAC line: outside names that stand only between quotes on its NPL line}, quoted_only)
    has the name for the row's MAC line (quoted_use_kind reads it). ROWS: parse_listing
    rows (MAC line, address, words, symbol); MAC_LINES: the MAC text the listing numbers; NAMES: the outside names;
    VALUES: their list values; GETW(a): the image word at a. A row counts when its MAC line is a memory reference
    instruction (mac_instruction: ours is read from the text) whose operand names exactly one outside name, and the
    image has a word there. A literal operand "(v" (a SYMBOL is written as its value) counts when LINE_NAMES ({MAC line:
    outside names on its NPL line}) has exactly one name of value v. A local name a MAC line "LOCAL=NAME" equates to
    an outside name (our npl's "INTEGER ARRAY 9CLOC=9CLO0" is "9CLOC=9CLO0") counts as that outside name only with
    EQUATED True, and then only such rows are given (the uses array_cell_kind reads). WHERE(a): the image address of
    our word at a (local_place); the address given is then the image's (a cell is read from there). None: the same
    address."""
    alias = mac_equates(mac_lines, names) if equated else {}
    for macline, addr, words, _sym in rows:
        if not words or not 0 < macline <= len(mac_lines):
            continue
        text = mac_lines[macline - 1]
        ours = mac_instruction(text)
        parts = text.split(None, 1)
        if ours is None or len(parts) < 2:
            continue
        ops = [tk for tk in parts[1].split() if tk != "I"]
        if equated:
            hit = [alias[t] for t in MAC_NAME.findall(" ".join(ops)) if t in alias and alias[t] in values]
        else:
            hit = [n for n in MAC_NAME.findall(" ".join(ops)) if n in names and n in values]
        if not hit and not equated and len(ops) == 1 and MAC_LITERAL.match(ops[0]):
            hit = line_names_of_value(line_names, macline, names, values, int(MAC_LITERAL.match(ops[0]).group(1), 8))
        if len(set(hit)) != 1:
            continue
        at = where(addr) if where else addr
        img = getw(at)
        if img is not None:
            yield hit[0], at, ours, img, hit[0] in (quoted_lines or {}).get(macline, ())


LISTING_LABEL = re.compile(r"^([0-9A-Z]+)\s*:(?!=)")


def listing_labels(listing_lines):
    """{name (canon5): listing address} of every label ND's listing defines ("ADDRESS   NAME: ...", parity bit off;
    "NAME:=" is a store, not a label). A name defined on more than one line (U26's two CDELAY) is left out: which
    one a use means is not known from the listing."""
    seen = {}
    for addr, text, _quote in listing_rows(listing_lines):
        m = LISTING_LABEL.match("".join(chr(ord(c) & 0x7F) for c in text))
        if m:
            seen.setdefault(canon5(m.group(1)), []).append(addr)
    return {n: a[0] for n, a in seen.items() if len(a) == 1}


def listing_fit_values(labels, values):
    """{name: the L07 address to place the label by}, for the labels whose L07 value does
    not fit ND's listing. LABELS: {name: listing address} (listing_labels); VALUES: {name: L07 value}. Every label
    with a value has an offset k = value - listing address. In listing order, a label whose k is the k of the label
    before or after it fits (the listing and L07 agree on the words between them); in a unit of one label, or one
    where no two neighbours agree, every label is left as it is (nothing to check it against). A label whose k is
    neither is another program's symbol of the same name (L07 U26 WR500 is N500-SYMBOLS' 105454, listing 055756, the
    labels round it all k 156; U31 CLADV is FILSYS-SYMBOLS' 035231, listing 032516, the labels round it k 0): when
    the nearest labels that fit, one each side, agree on one k (or there is one), its address is listing address +
    that k. When they disagree the label is left as it is: the listing's offset can change inside a unit (U06: 376,
    0, 13, 16), so a lone k there proves nothing. Labels left as they are, are not in the result."""
    order = sorted((a, n) for n, a in labels.items() if n in values)
    ks = [(values[n] - a) & 0xFFFF for a, n in order]
    fits = [len(order) < 2 or ks[i] in [ks[j] for j in (i - 1, i + 1) if 0 <= j < len(order)]
            for i in range(len(order))]
    if not any(fits):
        return {}   # no two neighbours agree: nothing to judge a label by
    out = {}
    for i, (a, n) in enumerate(order):
        if fits[i]:
            continue
        # the nearest labels that fit, one each side (two foreign labels can stand next to each other)
        near = [ks[j] for j in (next((j for j in range(i - 1, -1, -1) if fits[j]), None),
                                next((j for j in range(i + 1, len(order)) if fits[j]), None)) if j is not None]
        # neighbours that disagree (U06: the listing's offset changes 376, 0, 13, 16 inside the unit) prove nothing
        if near and len(set(near)) == 1 and (a + near[0]) & 0xFFFF != values[n]:
            out[n] = (a + near[0]) & 0xFFFF
    return out


def listing_distance(first_line_addr, label_listing_addr, label_value, our_first):
    """The distance (value - our address) at which a group's first word stands where ND's listing puts its line, moved
    by the group's label's offset k = L07 value - listing address: FIRST_LINE_ADDR the listing address of the NPL line
    of the group's first word, LABEL_LISTING_ADDR and LABEL_VALUE the label's listing address and L07 value,
    OUR_FIRST our address of that word. None when an address is not known. L07 U35 (RP-P2-CONFG): MNCFG 125047 in the
    listing, 125205 in L07 (k 136); the unit's first DATA row is at 124305 in the listing, 124443 in 016-S3SRPIT."""
    if None in (first_line_addr, label_listing_addr, label_value, our_first):
        return None
    return (first_line_addr + label_value - label_listing_addr - our_first) & 0xFFFF


def place_lone_groups(groups, equal_at, holds=None, more=None):
    """The distance to compare each label group at. GROUPS: [(distance, labels)] in our address order (a group is
    neighbouring labels with one distance, value - our address); EQUAL_AT(i, d): the equal words of group i at
    distance d. A group of two or more labels keeps its distance: they agree on it. A group one label alone places
    takes the distance used for the group before it when that gives strictly more equal words: a local label can
    share its name with another unit's L07 symbol (L07 U11's CHSEN has U12's value: 1 of 407 words equal there, the
    words in step at the group before's distance; U21's and U42's ERR; docs/measurements/nd-source-shifts-2026-12-26).
    The distance of the group after it (its labels' own) is a candidate too: L07 U13's ERR after SEGIN/LRU has
    another program's value, 1 equal word there and at the group before's distance, 25 of 27 at the group after's
    (docs/measurements/nd-source-all-units-2026-12-26.md, section "Rows 3, 5, 7 of nd-source-remaining3"). The group
    takes the candidate with the most equal words; its own distance wins a tie, then the group before's.
    HOLDS(i, d), when given: True when the word at group i's label is equal at distance d. A label whose own word is
    equal at its own distance has a value that fits, and the group keeps it: L07 U39's 5SWRT, first round, 25 of 91
    equal at its own distance and 65 at the next group's, because our text is one word short before it until the image
    rules declare SWPIN (moved, that declaration is not found and the unit ends at 1993 of 2020, not 2020 of 2021).
    MORE, when given: {i: [more candidate distances for group i]}, judged the same way after the two neighbours
    (listing_distance: L07 U35's one label MNCFG stands after all our words, and our text is shorter than L07's
    before it, so its own distance puts the group's words 333B words above their place: 124776, not 124443)."""
    out = []
    for i, (d, labels) in enumerate(groups):
        if len(labels) < 2 and not (holds is not None and holds(i, d)):
            near = ([out[-1]] if i > 0 else []) + ([groups[i + 1][0]] if i + 1 < len(groups) else [])
            near += (more or {}).get(i, [])
            best = equal_at(i, d)
            for c in near:
                if c != d:
                    e = equal_at(i, c)
                    if e > best:
                        d, best = c, e
        out.append(d)
    return out


def line_names_of_value(line_names, macline, names, values, v):
    """The outside names (NAMES, with a list value in VALUES) on the NPL line of MAC line MACLINE (LINE_NAMES:
    {MAC line: names}, may be None) whose value is V: a SYMBOL written as its value ("(v", "AAA v") is that name
    when it is the only one."""
    return [n for n in sorted((line_names or {}).get(macline, ())) if n in names and values.get(n) == v]


MAC_OCTAL = re.compile(r"^[0-7]+$")


def arg_rows(rows, mac_lines, names, values, getw, line_names):
    """Every listing row whose MAC line is an argument instruction of ARG_OPS with an octal operand v ("AAA 105")
    and whose NPL line has exactly one outside name of value v (line_names_of_value): (name, address, operation,
    image word). Rows the image has no word for are left out."""
    for macline, addr, words, _sym in rows:
        if not words or not 0 < macline <= len(mac_lines):
            continue
        toks = mac_lines[macline - 1].split()
        if len(toks) != 2 or toks[0] not in ARG_OPS or not MAC_OCTAL.match(toks[1]):
            continue
        hit = line_names_of_value(line_names, macline, names, values, int(toks[1], 8) & 0xFFFF)
        img = getw(addr)
        if len(hit) == 1 and img is not None:
            yield hit[0], addr, toks[0], img


QUOTED_TEXT = re.compile(r'"([^"]*)"')
QUOTED_TERM = re.compile(r"\s*([+-]?)\s*([0-9A-Z]+)")


def quoted_terms(source, names):
    """Every quoted text of the NPL text SOURCE that is two or more outside names (canon5 in NAMES) joined by + and
    -, as a tuple of (sign, name): 'X+"X5BACTIVEQ-X5NACTIVEQ"' is ((1, "X5BAC"), (-1, "X5NAC")). A quoted text with
    any other term (a number, a name not in NAMES, another operator) is left out: its value is not known from the
    lists."""
    out = []
    for m in QUOTED_TEXT.finditer(source.upper()):
        text, terms, pos = m.group(1).strip(), [], 0
        while pos < len(text):
            t = QUOTED_TERM.match(text, pos)
            if t is None or t.end() == pos or (terms and not t.group(1)):
                terms = None
                break
            terms.append((-1 if t.group(1) == "-" else 1, canon5(t.group(2))))
            pos = t.end()
        if terms and len(terms) > 1 and all(n in names for _s, n in terms):
            out.append(tuple(terms))
    return out


def quoted_sum_rows(rows, mac_lines, values, getw, quoted_sums):
    """Every listing row whose MAC line is "AAA v" and whose NPL line has a quoted sum (QUOTED_SUMS: {MAC line:
    [quoted_terms]}) of list value v (16 bits): (names of the sum, address, image word, v). Rows the image has no word
    for are left out. Only AAA: the real NPL-1896D's AAA / ADD (cell forms of a quoted sum are measured (KR04..KR07),
    the others not."""
    for macline, addr, words, _sym in rows:
        if not words or not 0 < macline <= len(mac_lines):
            continue
        toks = mac_lines[macline - 1].split()
        if len(toks) != 2 or toks[0] != "AAA" or not MAC_OCTAL.match(toks[1]):
            continue
        img = getw(addr)
        if img is None:
            continue
        v = int(toks[1], 8) & 0xFFFF
        for terms in (quoted_sums or {}).get(macline, ()):
            if all(n in values for _s, n in terms) and sum(s * values[n] for s, n in terms) & 0xFFFF == v:
                yield [n for _s, n in terms], addr, img, v


def quoted_use_kind(kind, image, quoted):
    """The kind of a use from the kind its image word IMAGE gives (KIND): "pointer" in place of "disp" when the use is
    QUOTED (the name stands only between quotes on its NPL line, name_rows) and IMAGE is a one-word ",B" direct
    word; else KIND. Real NPL-1896D writes "DV" of a DISP INTEGER as its value (X:="DV" is LDX (DV, probe QX01) and
    refuses it stored to (A=:"DV": ILL. OPERATION, QX02), and writes "DV" of a DISP INTEGER POINTER as the pointer's
    own word ",B" direct, loaded and stored (LDX ,B DV, STA ,B DV, QX03; QK04): a ",B" direct word on a quoted use
    is only the pointer's. Probes QX01..QX03 in docs/measurements/nd-source-all-units-2026-12-26.md (U30 section,
    2026-12-27): L07 U30 X:="CINDADDR" (LDX ,B -35), read as "disp", flipped CINDA between the two forms every round."""
    b = _mri(image)
    if quoted and kind == "disp" and b is not None and b[1] == MRI_B and b[0] not in MRI_WIDE:
        return "pointer"
    return kind


def image_kinds(rows, mac_lines, names, values, getw, line_names=None, quoted_lines=None, quoted_sums=None,
                where=None):
    """The image_kind of every outside name, from our listing: every use name_rows gives (the arguments are its own);
    a quoted use's kind through quoted_use_kind; a quoted sum of SYMBOLs (QUOTED_SUMS, quoted_sum_rows) that our npl
    writes as AAA v and the image adds through a cell holding v (arg_kind "cell") makes every name of the sum "disp":
    the real NPL-1896D writes that cell when any one name of the sum is a DISP (W+"V1-V2" with V1 or V2 or both DISP,
    probes KR04..KR06) and AAA v only when all are SYMBOLs (KR07). Which of the names ND declared DISP that word does
    not say; all DISP is one declaration the real compiler writes the image's word for.
    Returns ({name: kind}, {name: [kinds]}, {name: image word}): a name whose rows give more than one kind is
    left out of the first and put in the second. WHERE: the image address of each of our words (name_rows), for the
    name uses; the argument and quoted-sum rows are read at their own address."""
    seen = {}
    for name, addr, ours, img, quoted in name_rows(rows, mac_lines, names, values, getw, line_names,
                                                   quoted_lines=quoted_lines, where=where):
        v = values[name]
        k = (image_kind(ours, img, addr, v, getw) or width_kind(ours, img, v, addr, getw)
             or disp_array_kind(ours, img, v)
             or symbol_kind(ours, img, v))
        k = quoted_use_kind(k, img, quoted)
        if k:
            seen.setdefault(name, []).append((k, img))
    # a SYMBOL in an argument instruction against the image's memory reference word (arg_kind)
    for name, addr, op, img in arg_rows(rows, mac_lines, names, values, getw, line_names):
        k = arg_kind(op, img, addr, values[name], getw)
        if k:
            seen.setdefault(name, []).append((k, img))
    for sum_names, addr, img, v in quoted_sum_rows(rows, mac_lines, values, getw, quoted_sums):
        if arg_kind("AAA", img, addr, v, getw) == "disp":
            for n in sum_names:
                seen.setdefault(n, []).append(("disp", img))
    # an array placed on an outside name: only through its MAC equate (an array declared on the name itself is the
    # name's own array, "INTEGER ARRAY NAME", and its ",X I" cell holds the value too)
    for name, addr, ours, img, _q in name_rows(rows, mac_lines, names, values, getw, line_names, equated=True,
                                               where=where):
        k = array_cell_kind(ours, img, addr, values[name], getw)
        if k:
            seen.setdefault(name, []).append((k, img))
    kinds, conflicts, iwords = {}, {}, {}
    for nm, ks in seen.items():
        if len({k for k, _ in ks}) == 1:
            kinds[nm] = ks[0][0]
            iwords[nm] = ks[0][1]
            continue
        # the kinds of one name that are one declaration (merge_decls: a DISP INTEGER POINTER loaded ,B direct)
        texts = {image_decl(k, nm, values[nm], w): (k, w) for k, w in ks}
        one = merge_decls(texts) if None not in texts else None
        if one is not None:
            kinds[nm], iwords[nm] = texts[one]
        else:
            conflicts[nm] = sorted({k for k, _ in ks})
    return kinds, conflicts, iwords


def clash_values(rows, mac_lines, names, values, clashes, getw, line_names=None, where=None):
    """{name: value} for the outside names NAMES holds that have no list value because the lists give them more than
    one (parse_symbol_lists' CLASHES {name: {"oct value": [files]}}): the one candidate value the image words at our
    uses confirm. A use (name_rows with the candidate as the name's value, the other arguments as there) confirms a
    value when image_mode_kind gives a kind for it: an ",B" / ",X" word whose displacement is the value's low 8 bits,
    or an "I" P-relative word through a cell holding the value. A name is given a value only when exactly one of its
    candidates is confirmed by at least one use; none or two: left out (it stays a name with no value).
    Measured on L07 U30 PH-P2-OPPSTART: CSGNO is 170404 in SYMBOL-2-LIST and 000002 in N500-SYMBOLS, so it had no
    value; every one of its 20 uses is ",B 4" in the image (STT 010404 at 042026, STA 004404 at 050664, LDA 044404,
    MIN 040404), which 170404 confirms (base 170400, SBFIELD) and 2 does not
    (docs/measurements/nd-source-all-units-2026-12-26.md, "Three runs read" 2026-12-28)."""
    out = {}
    for name in names:
        if name in values or name not in clashes:
            continue
        confirmed = []
        for oct_value in clashes[name]:
            v = int(oct_value, 8)
            for _n, addr, _ours, img, _q in name_rows(rows, mac_lines, (name,), {name: v}, getw, line_names,
                                                     where=where):
                if image_mode_kind(img, addr, v, getw) is not None:
                    confirmed.append(v)
                    break
        if len(confirmed) == 1:
            out[name] = confirmed[0]
    return out


def read_symbol_lists(symdir, lists):
    """[(list name, text)] of the lists LISTS (names without .SYMB.TXT) that exist in SYMDIR, in that order: the
    FILES argument of parse_symbol_lists."""
    files = []
    for nm in lists:
        p = os.path.join(symdir, nm + ".SYMB.TXT")
        if os.path.exists(p):
            files.append((nm, open(p, encoding="latin-1").read()))
    return files


# ---------------------------------------------------------------------------------------------
# Outside names of a BASE field. A name whose list value does not fit a DISP (disp_fits) but whose image uses are
# ",B" or ",X" is a variable of a base field: the register holds the base, the displacement is value - base
# (docs/measurements/nd-source-disp-base-2026-12-26/README.md: U30's SBFIELD names on 170400 = SBFIE, U14's
# PERR..PEAERR on 005055 = B14, ND's "X := "B14"" then X.PERR; ND-60.047.03 3.1.2.1, BASE BA is BA=*+200 and a base
# variable is LDA BVAR1-BA,B). The prelude form is "DISP d; <type> NAME; PSID" with d = value - base: a BASE block
# would put the block's words into the unit (its variables are NAME=*;0, probe D18-BASE), DISP d is the one form that
# writes only the use word, ",B d" or ",X d" after a period (probes BS03, BS04).
# ---------------------------------------------------------------------------------------------

BASE_MIN_NAMES = 2   # a base given by one name only is not evidence (single uses scatter, the README's "other units")
# The image's own load of a base into the register its uses go through (measured in the L07 resident image, U30 and
# U14, docs/measurements/nd-source-all-units-2026-12-26.md "base from the image's own load"):
#   ,B uses: LDA (v then COPY SA DB as the next word (ND's "SBFIELD"=:B; 042671, 044503, 044507 ... in U30);
#   ,X uses: LDX (v (ND's X := "B14"; 054527 in U14, 4 words before STA ,X PERR).
# "(v" is a P-relative direct load whose cell holds v. Other forms (LDX I of a cell, COPY SA DX) were not seen and are
# not taken. The routine of a use ends, going back, at an EXIT (146142, the word RBUS and RETURN write).
COPY_SA_DB = 0o146153
EXIT_WORD = 0o146142
OP_LDA, OP_LDX = 0o044000, 0o054000


def _sext8(d):
    return d - 0o400 if d & 0o200 else d


def image_base(word, value):
    """(base, kind) the image WORD says for a name of list VALUE, or None: an ",B" word (direct "disp" or "I ,B"
    "pointer") or an ",X" direct word ("disp", a field after a period) gives base = value - signed displacement.
    ",X" with I or B, and any other mode, give None."""
    b = _mri(word)
    if b is None:
        return None
    mode = b[1]
    if not mode & (MRI_B | MRI_X) or (mode & MRI_X and mode & (MRI_B | MRI_I)):
        return None
    return (value - _sext8(b[2])) & 0xFFFF, "pointer" if mode & MRI_I else "disp"


def literal_load(getw, addr):
    """(operation, value) of a P-relative direct memory reference word at ADDR, VALUE the word in the cell it
    addresses ("LDA (v" written by MAC as a word of the literal pool), or None. GETW(a): the image word at a."""
    w = getw(addr)
    m = _mri(w) if w is not None else None
    if m is None or m[1] != 0:
        return None
    v = getw((addr + _sext8(m[2])) & 0xFFFF)
    return None if v is None else (m[0], v)


LITERAL_NAME = re.compile(r"\(\s*([A-Z0-9]{1,5})\b")


def literal_cells(rows, mac_lines, getw, lo, hi, values):
    """[(name, address, our cell, image cell)] for every word of ROWS (parse_listing rows) in [LO, HI) whose MAC line
    has one literal "(NAME", NAME in VALUES, written as a P-relative memory reference (no ,X and no ,B) both in ours
    and in the image (GETW(a): the image word at a), with the same operation and I bit in both and the image cell
    holding NAME's value: the pool cell each side reads for that use. A line with two literals, or an image cell
    with another word, is left out (the use is not the same instruction there)."""
    out = []
    for ml, addr, words, _s in rows:
        if len(words) != 1 or not lo <= addr < hi or not 0 < ml <= len(mac_lines):
            continue
        names = LITERAL_NAME.findall(mac_lines[ml - 1].upper())
        if len(names) != 1 or names[0] not in values:
            continue
        iw = getw(addr)
        a, b = _mri(words[0]), (_mri(iw) if iw is not None else None)
        if a is None or b is None or a[:2] != b[:2] or a[1] & (MRI_X | MRI_B):
            continue
        cell = _cell_target(addr, b[2])
        if getw(cell) != values[names[0]] & 0xFFFF:
            continue
        out.append((names[0], addr, _cell_target(addr, a[2]), cell))
    return out


def base_loaded(getw, addr, base, word):
    """True when the image, going back from the use WORD at ADDR to the start of its routine (an EXIT word, or the
    end of the image), loads BASE into the register the use goes through: ",B" LDA (base then COPY SA DB, ",X"
    LDX (base. GETW(a): the image word at a."""
    b = _mri(word)
    if b is None or not b[1] & (MRI_B | MRI_X):
        return False
    via_b = bool(b[1] & MRI_B)
    a = (addr - 1) & 0xFFFF
    while True:
        w = getw(a)
        if w is None or w == EXIT_WORD:
            return False
        got = literal_load(getw, a)
        if got is not None and got[1] == base:
            if via_b and got[0] == OP_LDA and getw((a + 1) & 0xFFFF) == COPY_SA_DB:
                return True
            if not via_b and got[0] == OP_LDX:
                return True
        a = (a - 1) & 0xFFFF
        if a == addr:
            return False


def listing_base_uses(rows, mac_lines, names, values, getw, line_names=None, quoted_lines=None, where=None):
    """The uses of outside names whose value does not fit a DISP, from our listing (name_rows, the same arguments):
    [(name, address, image word, GETW)] for every row where the image word is the same memory reference operation as
    ours (GETW goes with each use: base_loaded reads the image before it). WHERE: as name_rows."""
    out = []
    for name, addr, ours, img, quoted in name_rows(rows, mac_lines, names, values, getw, line_names,
                                                   quoted_lines=quoted_lines, where=where):
        if disp_fits(values[name]):
            continue
        a, b = _mri(ours), _mri(img)
        if a is not None and b is not None and a[0] == b[0]:
            # a quoted use whose image word is ,B direct is the pointer's own word (quoted_use_kind)
            kind = quoted_use_kind("disp", img, quoted)
            out.append((name, addr, img, getw) + (("pointer",) if kind == "pointer" else ()))
    return out


# The source forms that make a name a DISP INTEGER POINTER: real NPL-1896D takes =:"P" and X."P" for a pointer
# (STT ,B P and LDA ,X P, probes QK01, QK04) and refuses a quoted DISP INTEGER stored to (ILL. OPERATION, QK03)
QUOTED_FORMS = ("quoted_store", "quoted_field")


def refused_base_uses(records, src_lines, values, at):
    """The same for the statements our npl refused (refused_decls's RECORDS, SRC_LINES, VALUES, AT): every outside
    name of the refused statement whose value does not fit a DISP and that stands after a period or is stored to
    (refused_form "field" / "field_store" / "store"), with every image word where the statement's code sits:
    [(name, address, image word, GETW)], GETW the image reader AT gives with the words.
    A quoted name in those places (refused_form "quoted_store" / "quoted_field") is a pointer whatever the image
    word's mode (QUOTED_FORMS): its uses are [(name, address, image word, GETW, "pointer")].
    Words that are not this name's use give bases that scatter; base_decls keeps only a base many names agree on."""
    out = []
    for r in records:
        if not 0 < r["line"] <= len(src_lines):
            continue
        got_at = at(r)
        if not got_at or not got_at[0]:
            continue
        source = src_lines[r["line"] - 1].upper()
        for n in dict.fromkeys(canon5(x) for x in SRC_NAME.findall(source)):
            form = refused_form(source, n)
            if n not in values or disp_fits(values[n]) or form not in ("field", "field_store", "store") + QUOTED_FORMS:
                continue
            getw = got_at[1] if len(got_at) > 1 else None
            kind = ("pointer",) if form in QUOTED_FORMS else ()
            out.extend((n, a, w, getw) + kind for a, w in got_at[0] if w is not None)
    return out


def base_decls(uses, values):
    """The declarations of base-field names. USES: [(name, address, image word, GETW)] (listing_base_uses,
    refused_base_uses); VALUES: the list values. Each use gives a base (image_base). A base counts when two checks
    hold: (1) the image loads it into the register of at least one of its uses, in that use's routine before it
    (base_loaded); (2) a list symbol that is none of its names has it as its value (SBFIE=170400, B14=005055,
    BFIEL=144200). Each name takes the counted base most of its uses give (a tie between two: no declaration). Its
    kind and width: those of its uses on that base, all the same (image_decl with d = value - base); otherwise it is
    a conflict.
    Returns ({name: text}, {name: [texts]}, {base: [names]}, {candidate base: (loaded, [list symbols])}); a candidate
    is a base given by at least BASE_MIN_NAMES names (the rule before the load check) or loaded."""
    per = {}
    loaded = set()
    for u in uses:
        n, a, w, g = u[:4]
        got = image_base(w, values[n])
        if got:
            # a use's own kind (refused_base_uses: a quoted name is a pointer) before the image word's mode
            per.setdefault(n, []).append((got[0], u[4] if len(u) > 4 else got[1], w))
            if got[0] not in loaded and g is not None and base_loaded(g, a, got[0], w):
                loaded.add(got[0])
    by_base = {}
    for n, us in per.items():
        for b, _k, _w in us:
            by_base.setdefault(b, set()).add(n)
    at_value = {}
    for n, v in values.items():
        at_value.setdefault(v & 0xFFFF, set()).add(n)
    checks = {}
    for b, ns in by_base.items():
        if len(ns) >= BASE_MIN_NAMES or b in loaded:
            checks[b] = (b in loaded, sorted(at_value.get(b, set()) - ns))
    bases = {b: by_base[b] for b, (ld, syms) in checks.items() if ld and syms}
    decls, conflicts = {}, {}
    for n, us in per.items():
        count = {}
        for b, _k, _w in us:
            if b in bases:
                count[b] = count.get(b, 0) + 1
        if not count:
            continue
        top = max(count.values())
        best = [b for b, c in count.items() if c == top]
        if len(best) != 1:
            continue
        d = (values[n] - best[0]) & 0xFFFF
        texts = {image_decl(k, n, d, w) for b, k, w in us if b == best[0]}
        one = merge_decls(texts) if None not in texts else None
        if one is not None:
            decls[n] = one
        else:
            conflicts[n] = sorted(t for t in texts if t is not None)
    return decls, conflicts, {b: sorted(ns) for b, ns in bases.items()}, checks


def apply_decls(lines, decls):
    """The prelude LINES with the declaration of each name in DECLS ({name: text}) replaced by text: the
    ";"-separated part that names it, with "DISP v; ...; PSID" around it and "SUBR NAME; RBUS" taken whole; also a
    "*NAME=v" MAC part (_find_decl). A name no line declares is added (_add_line). An empty text removes the
    declaration. A line the replacement makes longer than PRELUDE_LINE_MAX is split at a ";" into lines that fit
    (_split_line). Returns (lines, [names that found no room])."""
    out = list(lines)
    noroom = []
    for name, text in decls.items():
        fd = _find_decl(out, name)
        if fd is None:
            if text and not _add_line(out, len(out), text):
                noroom.append(name)
            continue
        i, parts, a, b = fd
        parts[a:b] = []
        if text:
            _insert_part(parts, a, text)
        out[i:i + 1] = _split_line([x for x in parts if x])
    return out, noroom


def _split_line(parts):
    """The ";" PARTS as one line, or as several lines of at most PRELUDE_LINE_MAX characters, cut between parts.
    NPL takes a declaration over two lines: "DISP 177766" / "INTEGER POINTER TR" / "PSID" on three lines is
    accepted by the real NPL-1896D (probe EA04 of nd-source-errors-2026-12-26). A single part longer than the
    limit stays on a line of its own."""
    lines = [""]
    for p in parts:
        joined = lines[-1] + "; " + p if lines[-1] else p
        if len(joined) <= PRELUDE_LINE_MAX or not lines[-1]:
            lines[-1] = joined
        else:
            lines.append(p)
    return lines


def parse_mac_words(text):
    """The names of the permanent symbols in the JSON of mac --grammar (instructions, register and skip
    fields, MAC's own words)."""
    return {p["text"] for p in json.loads(text).get("permanentSymbols", ())}


def mac_words(mac):
    """parse_mac_words of our mac's --grammar."""
    r = subprocess.run([mac, "--grammar"], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, check=True)
    return parse_mac_words(r.stdout.decode("latin-1"))


def _insert_part(parts, at, text):
    """Put TEXT into the ";" PARTS of one prelude line at index AT, or, for an NPL text (not starting "*"), at the
    first "*" MAC part when that comes before AT. NPL reads the rest of a line after a "*" as MAC text (its ";" parts
    too), so an NPL declaration after a "*NAME=v" part would be MAC text, not a declaration (seen in
    nd-source-segment-060-2026-12-26: "SUBR 5ACTI; RBUS" put after "*ID13=33666" left 5ACTI undeclared, ILL.
    OPERATION -5ACTI-). The MAC text after the "*" keeps its parts and their order."""
    if not text.startswith("*"):
        star = next((k for k, p in enumerate(parts) if p.startswith("*")), len(parts))
        at = min(at, star)
    parts.insert(at, text)


def _add_line(out, n, text):
    """Add TEXT as a ";" part to the first of the n stand-in lines, from the last one up, with room for it
    (PRELUDE_LINE_MAX, as for the missing names), never after a "*" MAC part of the line (_insert_part). Returns True
    when it was added."""
    for j in range(n - 1, -1, -1):
        parts = [p.strip() for p in out[j].split(";") if p.strip()]
        _insert_part(parts, len(parts), text)
        joined = "; ".join(parts)
        if len(joined) <= PRELUDE_LINE_MAX:
            out[j] = joined
            return True
    return False


# the MAC line our npl writes for a stand-in INTEGER (rewrite_mac): "NAME=*;0", one ";0" a word
STANDIN_MAC_LINE = re.compile(r"^([A-Z0-9]{1,5})=\*(?:;0)+$")


def standin_mac_names(text):
    """The names of TEXT's stand-in lines (STANDIN_MAC_LINE), in text order: npl's MAC text before rewrite_mac."""
    return [m.group(1) for m in map(STANDIN_MAC_LINE.match, text.split("\n")) if m]


def rewrite_mac(text, standins, values):
    """mode "value": our npl writes a stand-in INTEGER as the MAC line "NAME=*;0" (a word of the
    unit). For a stand-in the symbol list has, that line becomes "NAME=octal": the NPL code for
    each use stays the code for an INTEGER variable, and MAC puts the version's value into it, as
    it would for a variable another unit declared."""
    want = {nm for nm in standins if nm in values}
    out = []
    for ln in text.split("\n"):
        m = STANDIN_MAC_LINE.match(ln)
        if m and m.group(1) in want:
            ln = "%s=%o" % (m.group(1), values[m.group(1)])
        out.append(ln)
    return "\n".join(out)


def literal_only_names(mac_text):
    """The names of MAC_TEXT whose every use is a literal "(NAME" (an instruction operand, as npl writes CALL and GO to
    an outside name: JPL I (XRTAC). A name with any other use (an operand, a "*" MAC line, a quote) is not one."""
    lit, other = set(), set()
    for m in re.finditer(r"(\(?)\b([A-Z0-9]+)\b", mac_text.upper()):
        (lit if m.group(1) else other).add(m.group(2))
    return lit - other


def lines_after_unit(lines, defs):
    """LINES with the values DEFS ("-d NAME=octal" pairs, mac_defines AFTER) put on new "*NAME=octal; ..." lines right
    after the unit's last RBUS line, so after the unit's last )FILL: in the real build these names were not defined
    yet where the unit uses them (fifteenth run). The lines before keep their numbers; every line stays under 128
    characters (prelude_with_defines). Returns (lines, the 1-based number of the last RBUS line, after which they go),
    or (LINES, None) when there is nothing to put or no RBUS line."""
    if not defs:
        return lines, None
    last = None
    for i, ln in enumerate(lines):
        if re.match(r"^\s*RBUS\b", ln.upper()):
            last = i
    if last is None:
        return lines, None
    new, cur = [], ""
    for d in defs[1::2]:
        cand = "*" + d if not cur else cur + "; " + d
        if cur and len(cand) >= 128:
            new.append(cur)
            cand = "*" + d
        cur = cand
    new.append(cur)
    return lines[:last + 1] + new + lines[last + 1:], last + 1


def literal_value_groups(mac_text, values):
    """(the names and numbers of MAC_TEXT's literals "(X", {16-bit value: the literals of that value}): a literal's
    value is its octal number, a NAME=octal line of MAC_TEXT, or VALUES (the version's lists); a literal with none of
    these is in no group. Two literals in one group share a pool cell in the real MAC when both are known at their
    use, and get a cell each when they are defined after it (fifteenth run, src/mac/tests/test_mac.c [33])."""
    up = mac_text.upper()
    local = {m.group(1): int(m.group(2), 8) for m in re.finditer(r"^\s*([A-Z0-9]{1,5})\s*=\s*([0-7]+)\s*$", up, re.M)}
    lits = set(re.findall(r"\(\s*([A-Z0-9]+)", up))
    groups = {}
    for t in lits:
        if re.match(r"^[0-7]+$", t):
            v = int(t, 8)
        elif t in local:
            v = local[t]
        elif t in values:
            v = values[t]
        else:
            continue
        groups.setdefault(v & 0xFFFF, set()).add(t)
    return lits, groups


def build_definition_lines(listing_lines, npl_declarations=False):
    """{name: the 0-based line of LISTING_LINES (ND's build listing, NDInsight SINTRAN/NPL-SOURCE/s3vs-4.symb) where
    it is first defined}: a MAC "NAME=" at the start of the text or after a ";", or a label "NAME:" ("A=:X" is a
    store, "X:=" an assignment; the text after "%" is a comment and not read). NPL_DECLARATIONS: also the names of
    NPL type declarations (npl_declared_names), and a listing line's address read after a leading '"'; used by the
    measurements only (pool_cells.py), not by the harness's late stand-ins."""
    out = {}
    rx = re.compile(r"(?:^|;)\s*([A-Z0-9]{1,5})\s*(?:=(?![:=])|:(?!=))")
    addr = re.compile(r"^\"?[0-7]{6}" if npl_declarations else r"^[0-7]{6}")
    for i, ln in enumerate(listing_lines):
        t = addr.sub("", ln.split("%", 1)[0])
        for m in rx.finditer(t):
            out.setdefault(m.group(1), i)
        if npl_declarations:
            for nm in npl_declared_names(t):
                out.setdefault(nm, i)
    return out


_NPL_DECL_TYPES = ("INTEGER", "DOUBLE", "TRIPLE", "BYTE", "BYTES", "REAL")
_NPL_DECL_WORDS = ("ARRAY", "POINTER")


def npl_declared_names(text):
    """The SINTRAN symbols (first five characters) an NPL type declaration statement TEXT declares: "INTEGER A,B(5),
    C:=v" / "DOUBLE D=A" (ARRAY and POINTER words skipped). The items are split at the commas outside brackets, and
    each item's leading name is taken: an initial value or an alias's right side is not declared here. [] for any
    other statement (a DISP field line starts with DISP)."""
    words = text.split()
    if not words or words[0] not in _NPL_DECL_TYPES:
        return []
    rest = text.strip()[len(words[0]):]
    for w in _NPL_DECL_WORDS:
        rest = re.sub(r"^\s*" + w + r"\b", "", rest)
    items, depth, cur = [], 0, ""
    for ch in rest.split(";", 1)[0]:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            items.append(cur)
            cur = ""
        else:
            cur += ch
    items.append(cur)
    out = []
    for it in items:
        m = re.match(r"\s*([A-Z0-9]+)", it)
        if m and not m.group(1).isdigit():
            out.append(m.group(1)[:5])
    return out


def build_eof_lines(listing_lines):
    """The 0-based lines of LISTING_LINES (ND's build listing) that are an "@EOF" command: each ends one chain of
    units read one after another ("@DEV (S-S-L)X:NPL ... @DEV 1", then the next). A "% @EOF" comment is not one."""
    return [i for i, ln in enumerate(listing_lines) if re.match(r'^"?[0-7]{6}\s+@EOF\s*$', ln.rstrip("\r"))]


def lines_in_groups(rows, ranges, nplof):
    """{NPL line: group index} for the NPL lines whose words lie in a group. ROWS: our listing at origin 0
    (parse_listing, continued); RANGES: [(first, end address) at origin 0] per group, in group order; NPLOF: the NPL
    line of each MAC line (our npl's unit.map; MAC line ml is NPLOF[ml - 2], the listing's line 1 being the origin
    line). A line whose words lie in two groups is in the first. The groups must be the ones the words were compared
    in, not a second grouping of the labels: L07 U30 line 3075 (X.DMVDFLOGNO) lost its group when a grouping made
    again without the round's label fits no longer had the same labels as the round's group."""
    out = {}
    for gi, (lo, hi) in enumerate(ranges):
        for ml, addr, _w, _s in rows:
            k = ml - 2
            if lo <= addr < hi and 0 <= k < len(nplof):
                out.setdefault(nplof[k], gi)
    return out


def build_unit_line(listing_lines, stem):
    """The 0-based line of the "@DEV (S-S-L)STEM:NPL" line that starts unit STEM in ND's build listing, or None."""
    want = "@DEV (S-S-L)%s:NPL" % stem
    for i, ln in enumerate(listing_lines):
        if want in ln:
            return i
    return None


def late_stand_ins(mac_text, names, values):
    """The NAMES (stand-ins rewrite_mac gave a "NAME=octal" line at the top) that the real build had not defined yet
    where the unit uses them, by the rule mac_defines uses for AFTER: every use is a literal "(NAME"
    (literal_only_names, the NAME=octal line itself not counted) and another literal of the unit has the same value
    (literal_value_groups). Defined at the top, our mac shares one cell for them; defined after the unit, each gets
    its own, as in the image. L07 U30 045077: LDX (LSMPT and LDX (LSIPT, both 63; ND's listing defines both in the
    generation text after U30 (s3vs-4.symb line 79744, U30's use at line 20409). Sorted list."""
    want = set(names)
    defs = re.compile(r"^\s*([A-Z0-9]{1,5})\s*=\s*[0-7]+\s*$")
    uses = "\n".join(ln for ln in mac_text.split("\n") if not (defs.match(ln) and defs.match(ln).group(1) in want))
    only = literal_only_names(uses)
    _lits, groups = literal_value_groups(mac_text, values)
    late = set()
    for v, ts in groups.items():
        if len(ts) > 1:
            late.update(t for t in ts if t in want and t in only)
    return sorted(late)


def define_after(mac_text, names, after=None):
    """MAC_TEXT with the "NAME=octal" line of each of NAMES made an empty line (the lines keep their numbers) and the
    same definitions, in text order, on new lines after the last line, or after line AFTER (0-based) when given:
    the names are defined after their use, as late_stand_ins finds them in the real build. AFTER is for a text whose
    end our mac does not assemble (L07 U30: the lines after its last word are skipped, so names put at the very end
    stay undefined and get their value in front by mac -d, sharing a cell again)."""
    want = set(names)
    if not want:
        return mac_text
    out, moved = [], []
    for ln in mac_text.split("\n"):
        m = re.match(r"^\s*([A-Z0-9]{1,5})\s*=\s*[0-7]+\s*$", ln)
        if m and m.group(1) in want:
            moved.append(ln.strip())
            ln = ""
        out.append(ln)
    if moved and after is not None and 0 <= after < len(out) - 1:
        return "\n".join(out[:after + 1] + moved + out[after + 1:])
    text = "\n".join(out)
    if not moved:
        return text
    sep = "" if text.endswith("\n") or not text else "\n"
    return text + sep + "\n".join(moved) + "\n"


LOCATION_SET = re.compile(r"^(\s*)([-+]?[0-9A-Z]+(?:\s*[-+]\s*[0-9A-Z]+)*)(\s*/.*)$", re.S)
MAC_TERM = re.compile(r"[0-9A-Z]+")
# a location set "*EXPR/" whose EXPR (after the leading "*") holds a shift "@" (shift_location_sets)
STAR_SHIFT_SET = re.compile(r"^(\s*)\*([-+0-9A-Z@ ]*@[-+0-9A-Z@ ]*?)(\s*/.*)$", re.S)


def text_labels(mac_text):
    """({names the MAC text defines at a place: "NAME=*..." or the label form "NAME,"}, {names it defines by a value
    that is not a plain octal number: "NAME=EXPR"}), 5-character names (canon5)."""
    places, other = set(), set()
    for ln in mac_text.split("\n"):
        for st in ln.split(";"):
            m = re.match(r"^\s*([0-9A-Z]+)\s*(=|,)\s*(.*)$", st)
            if not m:
                continue
            name, how, rest = canon5(m.group(1)), m.group(2), m.group(3).strip()
            if how == "," or rest.startswith("*"):
                places.add(name)
            elif not re.fullmatch(r"[0-7]+", rest):
                other.add(name)
    return places, other


def shift_location_sets(mac_text, d):
    """MAC_TEXT placed D words further on, for a text that sets its own location: every location set "EXPR/" (our
    mac, src/mac/src/mac_stmt.c: the statement's EXPR before a '/' sets the location counter) whose EXPR is made only
    of numbers and of names the text does not define at a place becomes "EXPR+D/", so the words after it move by D as
    an ORIGIN/ line in front moves everything else (place.assemble). L07 U03 (CC-P2-COMMON): "*P2CCC/" with
    P2CCC=17307 from the lists put every group at 017307 + its own offset whatever the distance asked for. Left as
    they are: an EXPR with "*" (relative to the location, it moves already), with a name the text defines at a place
    (L07 U05's "*MTNKD/0;...": MTNKD is the unit's own array, so it moves already), and an EXPR the text gives some
    other value or that is not a sum of terms. Returns (text, [(0-based line, statement)] of the ones left as they
    are for the last two reasons: their place is not known)."""
    if not d:
        return mac_text, []
    places, other = text_labels(mac_text)
    out, unknown = [], []
    for i, ln in enumerate(mac_text.split("\n")):
        sts = ln.split(";")
        for k, st in enumerate(sts):
            head = st.split("%", 1)[0]
            m = STAR_SHIFT_SET.match(st)
            if m and "/" in head:
                # "*...@.../": a shift of the location is not a sum, so the set does not move with an ORIGIN/ in
                # front (L07 U13 "*-1@-12+1@12/" goes to the same 2000 at every distance). Worked out on the
                # location D back and moved by D; MAC goes left to right, so "*-D" is the first term.
                sts[k] = "%s*-%o%s+%o%s" % (m.group(1), d & 0xFFFF, m.group(2), d & 0xFFFF, m.group(3))
                continue
            if "/" not in head or "*" in head.split("/", 1)[0] or "#" in head.split("/", 1)[0]:
                continue
            m = LOCATION_SET.match(st)
            if not m:
                if "," not in head.split("/", 1)[0]:
                    unknown.append((i, st.strip()))
                continue
            terms = {canon5(t) for t in MAC_TERM.findall(m.group(2)) if not re.fullmatch(r"[0-7]+", t)}
            if terms & places:
                continue
            if terms & other:
                unknown.append((i, st.strip()))
                continue
            sts[k] = "%s%s+%o%s" % (m.group(1), m.group(2), d & 0xFFFF, m.group(3))
        out.append(";".join(sts))
    return "\n".join(out), unknown


def only_zero_words(get, lo, hi):
    """True when every word GET(address) gives in [lo, hi) is 000000 (addresses it has no word for are left out):
    an image that holds only zeros over a range holds no program there. L07 U24 (MP-P2-PIOC-DRIV): the group of
    PILER is 43 of 695 equal in 004-S3RTL and 13 other images, every one of the 43 our 000000 data cells, and 42 in
    017-S3SMPIT, where the unit's code is (PILER's own words equal there)."""
    seen = False
    for a in range(lo, hi):
        w = get(a)
        if w is None:
            continue
        if w:
            return False
        seen = True
    return seen


def mac_defines(undefined, values, mac_text, marks, added=(), after=None, refused=None):
    """mac -d arguments for the names our mac leaves undefined at the end of a unit's assembly (mac -u):
    a name used only in a "*" MAC line, or only in a quote, gets no stand-in, and our mac assembles an
    undefined name as 0. In the real build the unit is assembled with the others, so the name has the
    value it has at the end of the whole build, the value in the version's symbol list. Left out: a
    library mark (it must stay undefined to be a mark), a name in a library-mark condition line (a line
    starting with a quote: a condition tests whether the name is undefined, ND-60.096.01 3.2.3.10, so
    defining it would change which text is assembled), a name with no value in the list, and a name
    used in a literal "(NAME" whose value another literal of the unit has (an octal number, a name of the
    list, or a name the MAC text defines as NAME=octal). The case: U20 5XACT, L07 132426. JPL I (XRTAC and
    JPL I (RTACT, both 013552 in SYMBOL-1-LIST, are two pool cells in the image (132443, 132444); with
    both names given before their use our mac shares one cell, and the next cell, LDX (S500S, is
    LDX *+11 in ours and LDX *+12 in the image. (S500S is 115542, SYMBOL-2-LIST, not 013552.)
    Measured on the real MAC (fifteenth run, src/mac/tests/test_mac.c [33]): two literal names with the
    same value share one cell when both are defined before their use, and get a cell each when they are
    defined after it (after the )FILL, or between the use and the )FILL); a number literal and a name
    defined before its use share a cell too. So, with AFTER given, such a name used ONLY as "(NAME"
    (literal_only_names) goes into AFTER ("-d" pairs, put after the unit's last RBUS by
    lines_after_unit) and gets its value there, as in the real build, where it was not defined yet at
    its use. A name that also has other uses stays undefined (REFUSED, if given, gets it): a forward
    reference in those other uses was not measured. Without AFTER every such name stays undefined, as
    before. A literal name with a value no other literal has gets its value at the start (GO to an entry
    of another unit is JMP I (NAME, uses_prelude entries: with NAME undefined our pool cell would be 0);
    defined before or after, it has a cell of its own either way."""
    cond = set()
    for ln in mac_text.split("\n"):
        t = ln.strip()
        if t.startswith('"'):
            cond.update(re.findall(r"[A-Z0-9]+", t.upper()))
    up = mac_text.upper()
    # a label of the unit itself ("NAME=*") gets no value from the other lists (ADDED: the names whose value came
    # from them, parse_symbol_lists): K05 U26 XONRE=* and XONRE=043447 in SYMBOL-2-LIST; with the value given, the
    # label was read at the value line and U26's routines lost their labels. Names of the base list keep the
    # treatment they had before (K05 U20 NSTOP, U37 ERR, J16 MORET are given their value as in the thirteenth run).
    cond.update(n for n in re.findall(r"^\s*([A-Z0-9]{1,5})\s*=\s*\*", up, re.M) if n in added)
    lits, lit_vals = literal_value_groups(mac_text, values)
    only = literal_only_names(mac_text) if after is not None else set()
    late = set()
    for t in lits:
        v = values.get(t)
        if v is None:
            cond.add(t)
        elif len(lit_vals.get(v & 0xFFFF, ())) > 1:
            # with AFTER: a name used only as "(NAME" is defined after the unit instead (lines_after_unit), so it
            # gets a cell of its own, as in the real build; a name with other uses would then be a forward reference
            # in those uses too, which was not measured, so it stays refused
            (late if t in only else cond).add(t)
            if t not in only and refused is not None and t in undefined:
                refused.append(t)
    out = []
    for nm in undefined:
        if nm in marks or nm in cond or nm not in values:
            continue
        if nm in late:
            after += ["-d", "%s=%o" % (nm, values[nm])]
            continue
        out += ["-d", "%s=%o" % (nm, values[nm])]
    return out


def prelude_with_defines(prelude, defs):
    """The prelude lines with the values of mac_defines (DEFS, "-d NAME=octal" pairs) in them, as MAC text
    "*NAME=octal", one per line from the first line on and round again; the line count is kept (the unit's line map
    stays valid). npl copies a "*" line to the MAC text and declares no NPL name, so the unit is assembled with the same
    values with no mac -d option (checked: same words in every unit and version), and a reader of the prelude file
    (prelude-<v>.json) gets them too: without them a name such as PION, used only in a "*" MAC line (J06 BDOUT
    "*PION; POF; EXIT"), was 000000 in every compile from that file. SYMBOL NAME=octal is not used: it declares an NPL
    name and changes the code where the unit uses it (U27 T:=DRIVE, LDT (DRIVE with mac -d, SAT 177777 with SYMBOL).
    A "*" takes the rest of its line, so a line gets one "*" part, at its end; more values share it, split by ";".
    No line grows to 128 characters: npl, as the real NPL-1896D, reads the leftover of a line of 128 or more as more
    text (npl.c; M06 J09 gave three ERROR IN ELEMENT at column 128 when the lines were let grow). A value is put on
    the next line in turn that has room. Returns (lines, the "-d" pairs that fit on no line: they stay mac -d)."""
    out = list(prelude)
    if not out:
        return out, list(defs)
    started = set()
    left = []
    for k, d in enumerate(defs[1::2]):
        for j in range(len(out)):
            i = (k + j) % len(out)
            if i in started:
                new = out[i] + "; " + d
            else:
                new = "*" + d if out[i] == "" else out[i] + "; *" + d
            if len(new) < 128:
                started.add(i)
                out[i] = new
                break
        else:
            left += ["-d", d]
    return out, left


QUOTE_ONE_NAME = re.compile(r'^"([A-Z0-9]+)"$')


def quote_stores(src_lines, tokens, first_line):
    """The names stored to through a quote of one name, "NAME", from line first_line on: {name: count}.
    A store is the quote right after "=:" or after the word MIN, or the quote at the end of a chain
    (R."NAME", V."NAME") whose head comes right after "=:". No ";" may stand between the tokens.
    Measured on NPL-1896D (probes QK01..QK06 in tests/npl/probes, Y13, Y14, K04, K08): a store to a
    quoted name compiles only when the name is a POINTER; it is the pointer's own word (DISP: STA ,B NAME,
    A=:X."NAME" is STA ,X NAME, MIN "NAME" is MIN ,B NAME). A quoted INTEGER or SYMBOL stored to is
    ILL. OPERATION -NAME- (QK03, Y13, K08), and a name nobody declared the same (GF01) with no word."""
    toks = _token_list(src_lines, tokens)
    out = {}
    for i, (ln, cls, text, col, _e) in enumerate(toks):
        if ln < first_line or cls != "quote":
            continue
        m = QUOTE_ONE_NAME.match(text.upper())
        if not m:
            continue
        line = src_lines[ln - 1] if 0 < ln <= len(src_lines) else ""

        def prev(j):
            # the token before j on the same line with no ";" between, or None
            if j - 1 < 0 or toks[j - 1][0] != ln or ";" in line[toks[j - 1][4]:toks[j][3]]:
                return None
            return j - 1

        p = prev(i)
        stored = False
        if p is not None and (toks[p][2] == "=:" or toks[p][2].upper() == "MIN" and toks[p][1].startswith("word")):
            stored = True
        elif p is not None and toks[p][2] == ".":
            # walk back over the chain to its head, then look for =: before it
            j = p
            while j is not None and (toks[j][2] == "." or toks[j][1] in ("name", "register", "quote")):
                j = prev(j)
            stored = j is not None and toks[j][2] == "=:"
        if stored:
            nm = canon5(m.group(1))
            out[nm] = out.get(nm, 0) + 1
    return out


def quoted_pointers(qstores, have, corpus_q, values):
    """The DISP pointers to declare for quoted names: a name stored to through a quote in this unit
    (qstores, quote_stores) or in another unit (corpus_q, a set), not in HAVE (the unit's own
    declarations), with a value in the symbol list between -128 and 127.
    Only a POINTER can be stored to through a quote (quote_stores, measured). Whether the pointer is a
    DISP pointer or a global one the uses do not decide; the DISP form is the one a B displacement can
    hold (8-bit signed), and each routine is proved by the link rule (every word equal) only.
    Returns sorted names."""
    out = []
    for nm in sorted(set(qstores) | set(corpus_q or ())):
        if nm in have or nm not in values:
            continue
        v = values[nm] - 0o200000 if values[nm] & 0o100000 else values[nm]
        if -128 <= v <= 127:
            out.append(nm)
    return out


def subr_entries(src_lines, tokens, first_line):
    """The names a unit declares as SUBR entries ("SUBR A, B"), from first_line on (a set): the names after
    the word SUBR up to the end of the statement (a ";" or the line end)."""
    toks = _token_list(src_lines, tokens)
    out = set()
    on = False
    last_ln, last_end = -1, 0
    for ln, cls, text, col, end in toks:
        line = src_lines[ln - 1] if 0 < ln <= len(src_lines) else ""
        if ln != last_ln or ";" in line[last_end:col] or text == ";":
            on = False
        last_ln, last_end = ln, end
        if cls.startswith("word") and canon5(text.upper()) == "SUBR":
            on = ln >= first_line
            continue
        if on and cls == "name":
            out.add(canon5(text))
    return out


def unit_uses(npl, unit):
    """The uses of a unit's stand-in and missing names it does not declare itself (for corpus_kinds),
    and what uses_prelude needs: (names, missing, uses, declared, own, qstores, entries); qstores: the names
    stored to through a quote (quote_stores) that the unit does not declare itself; entries: its SUBR
    entry names (subr_entries)."""
    ulines = open(unit, encoding="latin-1").read().split("\n")
    tk = subprocess.run([npl, "--tokens", unit], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                        stderr=subprocess.DEVNULL)
    names = prelude_names(ulines)
    tokens = json.loads(tk.stdout.decode("latin-1") or "[]")
    missing = missing_names(ulines, tokens, names, len(names) + 1)
    uses = name_uses(ulines, tokens, names + missing, len(names) + 1)
    declared = unit_declared(ulines, tokens, len(names) + 1)
    own = {nm: u for nm, u in uses.items() if nm not in declared}
    qstores = {nm: n for nm, n in quote_stores(ulines, tokens, len(names) + 1).items() if nm not in declared}
    entries = subr_entries(ulines, tokens, len(names) + 1)
    return names, missing, uses, declared, own, qstores, entries


def compile_unit(npl, mac, unit, work, marks=(), mode="integer", values=None, open_as="default", corpus=None,
                 define_undefined=False, corpus_q=None, corpus_e=None, macwords=None, defines_in_prelude=True,
                 extra_values=None):
    """Compile one unit with our npl and assemble it twice (origin 0 and SHIFT), with the version's
    library marks set and the stand-in prelude treated as MODE says (rewrite_prelude). The unit
    file itself is never changed: the text compiled is written into WORK. Returns a dict.
    EXTRA_VALUES: values from the version's other symbol lists (parse_symbol_lists), for names VALUES does not have.
    They are used only for the names our mac leaves undefined (mac_defines: pool cells and word values), never for
    how the prelude declares a name (a name such as 41ITA, U42, stays the variable it was without a value)."""
    name = os.path.splitext(os.path.basename(unit))[0]
    d = os.path.join(work, name)
    os.makedirs(d, exist_ok=True)
    values = values or {}
    def_values = dict(values)
    for k, v in (extra_values or {}).items():
        def_values.setdefault(k, v)
    ulines = open(unit, encoding="latin-1").read().split("\n")
    src = os.path.join(d, name + ".npl")
    decided, mac_value = {}, set()
    if mode == "uses":
        names, missing, uses, declared, _own, qstores, _entries = unit_uses(npl, unit)
        qptr = None
        if corpus_q is not None:
            # quoted pointers (quote_stores): only with --corpus, as the other evidence from the other units
            qptr = quoted_pointers(qstores, set(declared), corpus_q, values)
        text_lines, decided, mac_value = uses_prelude(ulines, values, set(marks), uses, open_as, missing, declared,
                                                      corpus, qptr, corpus_e, macwords)
    else:
        text_lines = rewrite_prelude(ulines, mode, values, set(marks))
    npre = len(prelude_names(ulines))
    given, left, late, after_at, after_lines, refused = [], [], [], None, [], []
    # Pass 1 compiles the prelude as made. With --define-undefined the values mac_defines finds then go into the
    # prelude lines (prelude_with_defines) and pass 2 compiles that prelude, so the words come from the prelude
    # alone - the same text prelude-<v>.json holds. A unit with no prelude line keeps the mac -d options.
    # The values mac_defines puts in LATE (literal-only names whose value another literal of the unit has) go on new
    # lines after the unit's last RBUS instead (lines_after_unit): defined after their use, each gets its own pool
    # cell, as the real MAC does (fifteenth run). prelude-<v>.json holds them as "after_rbus".
    for npass in (1, 2):
        with open(src, "w", encoding="latin-1", newline="\n") as f:
            f.write("\n".join(text_lines))
        macf, diag, mapf = (os.path.join(d, name + x) for x in (".mac", ".diag", ".map"))
        for p in (macf, diag, mapf):
            if os.path.exists(p):
                os.remove(p)
        subprocess.run([npl, src, macf, diag, mapf], stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        # the messages again as JSON, for their line numbers (npl --messages=json; the MAC text is the same)
        jdiag = os.path.join(d, name + ".diag.json")
        subprocess.run([npl, "--messages=json", src, os.devnull, jdiag], stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        err_lines = []
        if os.path.exists(jdiag):
            try:
                err_lines = [m["line"] for m in json.load(open(jdiag, encoding="latin-1"))
                             if m.get("severity") == "error"]
            except ValueError:
                err_lines = []
        routines = routine_ranges(text_lines, npre)
        clean = sum(1 for a, b in routines if not any(a <= e <= b for e in err_lines))
        nerr = len(err_lines)
        if not os.path.exists(macf):
            return None
        text = open(macf, encoding="latin-1").read()
        if mode == "value":
            text = rewrite_mac(text, prelude_names(ulines), values)
        if mode == "uses":
            text = rewrite_mac(text, sorted(mac_value), values)
            with open(macf, "w", encoding="latin-1", newline="\n") as f:
                f.write(text)
        if npass == 2 or not (define_undefined and defines_in_prelude and mode == "uses" and npre):
            break
        u = subprocess.run([mac] + mark_args(marks) + ["-u", "-o", os.devnull, macf], stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        given = mac_defines(re.findall(r"^UNDEFINED: (\S+)", u.stdout.decode("latin-1"), re.M), def_values, text,
                            set(marks), extra_values or {}, late, refused)
        if not given and not late:
            break
        if given:
            new_prelude, left = prelude_with_defines(text_lines[:npre], given)
            text_lines = new_prelude + text_lines[npre:]
        nbefore = len(text_lines)
        text_lines, after_at = lines_after_unit(text_lines, late)
        if after_at is None:
            late = []
        else:
            after_lines = text_lines[after_at:after_at + len(text_lines) - nbefore]
    mac1 = os.path.join(d, name + ".shift.mac")
    with open(mac1, "w", encoding="latin-1", newline="\n") as f:
        f.write("%o/\n" % SHIFT + text)
    lst, img0p, img1p = (os.path.join(d, name + x) for x in (".lst", ".0.img", ".1.img"))
    defs = []
    if given or late:
        # the values that fit on no prelude line (prelude_with_defines) stay mac -d options
        defs = left
    elif define_undefined:
        u = subprocess.run([mac] + mark_args(marks) + ["-u", "-o", os.devnull, macf], stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        undef = re.findall(r"^UNDEFINED: (\S+)", u.stdout.decode("latin-1"), re.M)
        defs = mac_defines(undef, def_values, text, set(marks), extra_values or {})
    for src, img, extra in ((macf, img0p, ["-L", lst]), (mac1, img1p, [])):
        subprocess.run([mac] + mark_args(marks) + defs + extra + ["-o", img, src], stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if not os.path.exists(img):
            return None
    npl_of_mac = [int(x) for x in open(mapf).read().split()] if os.path.exists(mapf) else []
    rows = []
    for macline, addr, words, sym in parse_listing(lst, continued=True):
        nl = npl_of_mac[macline - 1] if 0 < macline <= len(npl_of_mac) else 0
        rows.append((nl, addr, words, sym))
    # stand-ins with no value: a non-empty prelude line for a name the symbol list does not have. A location set
    # "NAME/" with such a name moves the counter to a word of the unit itself (standin_overwrites).
    noval = {nm for i, nm in enumerate(prelude_names(ulines))
             if i < len(text_lines) and text_lines[i].strip() and nm not in values}
    overwritten = standin_overwrites(parse_listing(lst, continued=True), text.split("\n"), noval)
    labels = {}
    twice = set()
    for nl, addr, words, sym in rows:
        if after_at is not None and nl > after_at:
            # a value put after the unit's last RBUS (lines_after_unit) is not a label of the unit
            continue
        if sym and re.match(r"^[A-Z0-9]{1,5}$", sym):
            if sym in labels and labels[sym][0] != addr:
                twice.add(sym)
            labels.setdefault(sym, (addr, nl))
    return {"name": name, "rows": rows, "labels": labels, "twice": twice,
            "img0": read_macimg(img0p), "img1": read_macimg(img1p),
            "lines": ulines, "prelude": text_lines[:len(prelude_names(ulines))], "decided": decided,
            "routines": len(routines), "routines_clean": clean, "errors": nerr,
            "mac_defines": (given or defs)[1::2] + late[1::2],
            "mac_defines_not_in_prelude": defs[1::2] if (given or late) else None, "overwritten": overwritten,
            "after_rbus": {"after_line": after_at, "lines": after_lines} if late else None,
            "literal_names_refused": sorted(set(refused))}


def routine_ranges(lines, first):
    """(first line, last line) of each SUBR ... RBUS body, 1-based, from line index `first` on."""
    out = []
    start = None
    for i in range(first, len(lines)):
        s = lines[i].strip().upper()
        if re.match(r"^SUBR\b", s):
            start = i + 1
        elif re.match(r"^RBUS\b", s) and start is not None:
            out.append((start, i + 1))
            start = None
    return out


# ---------------------------------------------------------------------------------------------
# One routine
# ---------------------------------------------------------------------------------------------

def block_range(cu, label):
    """Our address range [o, o+n) of a label: to the last word its SUBR ... RBUS block emits."""
    o, nl = cu["labels"][label]
    rb = None
    for i in range(nl - 1, len(cu["lines"])):
        s = cu["lines"][i].strip().upper()
        if s.startswith("RBUS"):
            rb = i + 1
            break
    if rb is None:
        return None
    hi = None
    for rnl, addr, words, sym in cu["rows"]:
        if nl <= rnl <= rb and addr >= o and words:
            end = addr + len(words) - 1
            hi = end if hi is None or end > hi else hi
    if hi is None:
        return None
    return o, hi - o + 1


def try_candidate(cu, label, routine_start, kimg, syms):
    br = block_range(cu, label)
    if br is None:
        return None, ("label %s in %s: no RBUS after it, or its block emits no words in our assembly "
                      "(with the library marks given)" % (label, cu["name"]))
    o, n = br
    ow = sorted(a for a in cu.get("overwritten", {}) if o <= a < o + n)
    if ow:
        ml, st, names = cu["overwritten"][ow[0]]
        return None, ("label %s in %s: refused, %d of its words are written over after MAC line %d '%s' "
                      "(stand-in %s has no value, so the location counter went back into the unit)"
                      % (label, cu["name"], len(ow), ml, st, " ".join(names)))
    labels = {k: v[0] for k, v in cu["labels"].items() if k not in cu["twice"]}
    res = compare_range(cu["img0"], cu["img1"], o, n, labels, kimg, routine_start, syms)
    if not res["equal"]:
        return None, "label %s in %s (%d words): %s" % (label, cu["name"], n, res["reason"])
    if cu.get("linemap") is None:
        return None, "label %s in %s: words equal, but the unit's lines could not be mapped to the original file" % (label, cu["name"])
    delta = routine_start - o
    lines = {}
    for rnl, addr, words, sym in cu["rows"]:
        for k in range(len(words)):
            a = addr + k
            if o <= a < o + n and rnl in cu["linemap"]:
                lines.setdefault(cu["linemap"][rnl], set()).add((a + delta) & 0xFFFF)
    src = cu["src_lines"]
    out_lines = []
    for ln in sorted(lines):
        out_lines.append({"line": ln, "text": clean_line(src[ln - 1]).rstrip(),
                          "addresses": ["%06o" % a for a in sorted(lines[ln])]})
    return {
        "kind": "source",
        "file": cu["src_name"],
        "first_line": out_lines[0]["line"] if out_lines else None,
        "last_line": out_lines[-1]["line"] if out_lines else None,
        "source_version": cu["version"],
        "unit": cu["name"],
        "check": {"label": label, "words_compared": n, "words_equal": n - len(res["relocated"]),
                  "address_words": res["relocated"],
                  "how": "our npl+mac words from label %s to the end of its SUBR..RBUS block equal "
                         "the image words; address words allowed only as the rule says" % label},
        "lines": out_lines,
    }, None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--npl", required=True)
    ap.add_argument("--mac", required=True)
    ap.add_argument("--kb", required=True)
    ap.add_argument("--carve", required=True)
    ap.add_argument("--units", action="append", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("-o", required=True)
    ap.add_argument("--sample", nargs=2, metavar=("N", "FILE"))
    ap.add_argument("--marks", help="the version's LIBRARY-MARKS.SYMB.TXT (NDInsight SINTRAN/NPL-SOURCE/"
                    "SYMBOLS/<v>); every mark in it is set for every unit's assembly")
    ap.add_argument("--symbols", action="append", default=[],
                    help="a symbol list of the version (NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<v>), given once per "
                         "file, SYMBOL-1-LIST.SYMB.TXT first: values for the stand-in names; a name takes a value only "
                         "when it has one value across all the lists given (parse_symbol_lists)")
    ap.add_argument("--prelude", choices=("integer", "symbol", "value", "uses"), default="integer",
                    help="what a stand-in name becomes (rewrite_prelude, uses_prelude); default integer")
    ap.add_argument("--open-as", choices=("default", "disp"), default="default",
                    help="mode uses: the form for names whose uses do not decide the kind (uses_prelude)")
    ap.add_argument("--prelude-out", help="write the prelude lines of every unit as JSON (mode uses)")
    ap.add_argument("--corpus", action="store_true",
                    help="mode uses: a name a unit's uses leave undecided takes the kind the other units' uses "
                         "decide (corpus_kinds)")
    ap.add_argument("--listings", action="append", default=[], metavar="V:DIR",
                    help="the listings with the address column the V units were cleaned from (the n-th file of DIR "
                         "in name order is unit n; for J: NDInsight SINTRAN/NPL-SOURCE-2/NPL); the quote a listing "
                         "puts in front of the address column is taken off those unit lines (listing_quote_lines)")
    ap.add_argument("--define-undefined", action="store_true",
                    help="give the names our mac leaves undefined their symbol-list value (mac_defines)")
    a = ap.parse_args()

    kb = json.load(open(a.kb))
    syms = {}
    for s in kb["symbols"]:
        for nm in s["names"]:
            syms.setdefault(nm["name"], set()).add(int(s["addr"], 8))
    imgs = load_images(a.carve)
    marks = parse_marks(open(a.marks, encoding="latin-1").read()) if a.marks else []
    # the first --symbols list is the base (SYMBOL-1-LIST, as read before); the others only add values, for names
    # the base list does not have, and only to mac_defines (compile_unit extra_values)
    values, extra_values, value_source, several_values = parse_symbol_lists(
        [(os.path.basename(f), open(f, encoding="latin-1").read()) for f in a.symbols], 1)
    # names whose value comes from one of the other lists: name -> units our mac gave that value in
    extra_used = {}
    compiled = {"units": 0, "no_diagnostics": 0}

    units = []
    prel_out, kinds, conflicts = {}, {}, []
    corpus = None
    corpus_q = None
    corpus_e = None
    # The text each unit is compiled from: the unit file, or a copy in WORK/<V>/_src with the listing quotes taken
    # off (strip_listing_quotes). The unit file is never changed; the line map is made from the unit file as it is.
    listing_dirs = dict(x.split(":", 1) for x in a.listings)
    unit_src, unit_quotes, unit_mac_ends = {}, {}, {}
    for spec in a.units:
        ver, udir, sdir = spec.split(":", 2)
        srcs = sorted(f for f in os.listdir(sdir) if f.upper().endswith(".NPL"))
        lsts = sorted(f for f in os.listdir(listing_dirs[ver]) if f.upper().endswith(".NPL")) if ver in listing_dirs else []
        for uf in sorted(f for f in os.listdir(udir) if re.match(r"^[UJ]\d+\.npl$", f)):
            path = os.path.join(udir, uf)
            unit_src[ver + uf] = path
            idx = int(re.sub(r"\D", "", uf)) - 1
            if not (0 <= idx < len(lsts) and 0 <= idx < len(srcs)):
                continue
            src, changed, added, still_open = listing_unit_source(
                path, os.path.join(sdir, srcs[idx]), os.path.join(listing_dirs[ver], lsts[idx]),
                os.path.join(a.work, ver, "_src"))
            if src is None:
                print("listing quotes: %s not used (line map or line count)" % uf, file=sys.stderr)
                continue
            # a block whose end is not found stays open, named on stderr
            for s in still_open:
                print("@MAC end not found: %s listing line %d" % (uf, s), file=sys.stderr)
            unit_src[ver + uf] = src
            if changed:
                unit_quotes[ver + uf] = changed
            if added:
                unit_mac_ends[ver + uf] = added
    if a.corpus and a.prelude == "uses":
        every = []
        for spec in a.units:
            ver, udir, _sdir = spec.split(":", 2)
            for uf in sorted(f for f in os.listdir(udir) if re.match(r"^[UJ]\d+\.npl$", f)):
                every.append(unit_uses(a.npl, unit_src[ver + uf]))
        corpus, corpus_q, corpus_e = corpus_of(every)
    overwrite_units = {}
    defined_names = 0
    defined_not_in_prelude = 0
    # mode uses: the permanent symbols of our mac; a stand-in that is one and is used only in MAC text gets no line
    macwords = mac_words(a.mac) if a.prelude == "uses" else None
    for spec in a.units:
        ver, udir, sdir = spec.split(":", 2)
        srcs = sorted(f for f in os.listdir(sdir) if f.upper().endswith(".NPL"))
        ufiles = sorted(f for f in os.listdir(udir) if re.match(r"^[UJ]\d+\.npl$", f))
        for uf in ufiles:
            idx = int(re.sub(r"\D", "", uf)) - 1
            cu = compile_unit(a.npl, a.mac, unit_src[ver + uf], os.path.join(a.work, ver), marks,
                              a.prelude, values, a.open_as, corpus, a.define_undefined, corpus_q, corpus_e,
                              macwords, extra_values=extra_values)
            compiled["units"] += 1
            dg = os.path.join(a.work, ver, uf[:-4], uf[:-4] + ".diag")
            ndg = 0
            if os.path.exists(dg):
                ndg = sum(1 for ln in open(dg, encoding="latin-1") if ln.strip())
            compiled["diagnostic_lines"] = compiled.get("diagnostic_lines", 0) + ndg
            if cu is not None and ndg == 0:
                compiled["no_diagnostics"] += 1
            if cu is None:
                print("compile failed: %s" % uf, file=sys.stderr)
                continue
            defined_names += len(cu["mac_defines"])
            defined_not_in_prelude += len(cu["mac_defines_not_in_prelude"] or ())
            errs = cu["errors"]
            compiled["error_records"] = compiled.get("error_records", 0) + errs
            compiled["units_with_no_errors"] = compiled.get("units_with_no_errors", 0) + (errs == 0)
            compiled["routines"] = compiled.get("routines", 0) + cu["routines"]
            compiled["routines_clean"] = compiled.get("routines_clean", 0) + cu["routines_clean"]
            for d in cu["mac_defines"]:
                nm = d.split("=", 1)[0]
                if nm in extra_values:
                    extra_used.setdefault(nm, []).append(cu["name"])
            prel_out[cu["name"]] = prelude_entry(cu)
            if cu["after_rbus"]:
                # values put on new lines after the unit's last RBUS (lines_after_unit): AFTER_LINE is the 1-based number
                # of that RBUS line in the compiled text, LINES the new lines that follow it
                prel_out[cu["name"]]["after_rbus"] = cu["after_rbus"]
            if cu["literal_names_refused"]:
                # names in a literal "(NAME" left with no value: another literal has the same value and the name has
                # uses outside a literal too (mac_defines), so it was not put after the unit
                prel_out[cu["name"]]["literal_names_refused"] = cu["literal_names_refused"]
            if unit_quotes.get(ver + uf):
                # the unit lines (1-based) whose leading quote is a listing mark and was taken off for the compile
                prel_out[cu["name"]]["listing_quotes_removed"] = unit_quotes[ver + uf]
            if unit_mac_ends.get(ver + uf):
                # the unit lines (1-based) an "@" line was put after in the compiled copy: the end of an @MAC block,
                # which the listing never prints (mac_block_ends); compiled line numbers after it are one higher
                prel_out[cu["name"]]["mac_ends_added"] = unit_mac_ends[ver + uf]
            if cu["overwritten"]:
                # words of this unit our assembly writes over after "NAME/" with a stand-in that has no value: the
                # routines holding them are refused (try_candidate); a tool compiling from this prelude cannot trust them
                causes = {}
                for adr, (ml, st, nms) in sorted(cu["overwritten"].items()):
                    c = causes.setdefault(ml, {"mac_line": ml, "statement": st, "names": nms, "words": 0,
                                               "first": "%06o" % adr})
                    c["words"] += 1
                prel_out[cu["name"]]["words_overwritten"] = list(causes.values())
                overwrite_units[cu["name"]] = list(causes.values())
            for k, (kind, why) in cu["decided"].items():
                kinds[kind] = kinds.get(kind, 0) + 1
                if kind == "conflict":
                    conflicts.append({"unit": cu["name"], "name": k, "why": why})
            cu["version"] = ver
            cu["linemap"] = None
            if 0 <= idx < len(srcs):
                raw = open(os.path.join(sdir, srcs[idx]), "rb").read().decode("latin-1").split("\n")
                if raw and raw[-1] == "":
                    raw.pop()
                # the line map is made from the unit file as it is (with the listing quotes, as NPL-CLEAN has them)
                olines = open(os.path.join(udir, uf), encoding="latin-1").read().split("\n")
                ul = olines[:-1] if olines and olines[-1] == "" else olines
                cu["linemap"] = align_unit(ul, raw)
                if cu["linemap"] is not None and unit_mac_ends.get(ver + uf):
                    # the compiled copy has an "@" line more after each block end: its line numbers go through
                    # work_to_unit_lines first
                    w2u = work_to_unit_lines(len(ul) + len(unit_mac_ends[ver + uf]), unit_mac_ends[ver + uf])
                    cu["linemap"] = {w: cu["linemap"][u] for w, u in w2u.items() if u in cu["linemap"]}
                cu["src_name"] = srcs[idx]
                cu["src_lines"] = raw
            print("%s -> %s: line map %s" % (uf, srcs[idx] if 0 <= idx < len(srcs) else "?",
                                             "proved" if cu["linemap"] else "FAILED"), file=sys.stderr)
            units.append(cu)

    out = []
    counts = {"routines": 0, "source": 0, "none_no_label": 0, "none_words_differ": 0,
              "none_other": 0}
    reasons = {}
    for r in kb["routines"]:
        counts["routines"] += 1
        names = [n["name"] for n in r.get("names", [])]
        entry = {"start": r["start"], "segment": r.get("segment"), "names": names}
        kimg = imgs.get(r.get("segment") or "")
        if kimg is None:
            entry.update({"kind": "none", "why": "routine's image not loaded (segment %s)" % r.get("segment")})
            counts["none_other"] += 1
            out.append(entry)
            continue
        start = int(r["start"], 8)
        proved, why = [], []
        for nm in names:
            for cu in units:
                # a label on a prelude line is a stand-in declaration, not source: not a candidate
                if (nm in cu["labels"] and nm not in cu["twice"]
                        and cu["linemap"] is not None and cu["labels"][nm][1] in cu["linemap"]):
                    res, w = try_candidate(cu, nm, start, kimg, syms)
                    if res:
                        proved.append(res)
                    else:
                        why.append(w)
        if proved:
            entry.update(proved[0])
            if len(proved) > 1:
                entry["also_proved"] = [{"file": p["file"], "source_version": p["source_version"],
                                         "first_line": p["first_line"], "last_line": p["last_line"]}
                                        for p in proved[1:]]
            counts["source"] += 1
        elif why:
            entry.update({"kind": "none", "why": "; ".join(why)})
            counts["none_words_differ"] += 1
            for w in why:
                key = re.sub(r"label \S+ in \S+ \(\d+ words\): ", "", w)
                key = re.sub(r"word \d+ at [0-7]+:.*", "a word differs", key)
                key = re.sub(r"label \S+ in \S+: ", "", key)
                reasons[key] = reasons.get(key, 0) + 1
        else:
            entry.update({"kind": "none", "why": "no label with any of the routine's names in the source"})
            counts["none_no_label"] += 1
        out.append(entry)

    # each name whose value came from a list other than the first, the units that used it, and the linked routines
    # of those units
    extra_doc = []
    for nm in sorted(extra_used):
        us = sorted(set(extra_used[nm]))
        extra_doc.append({"name": nm, "value": "%06o" % extra_values[nm], "list": value_source[nm], "units": us,
                          "linked_routines": sorted({"%s (%s)" % (e["check"]["label"], e["start"])
                                                     for e in out if e["kind"] == "source"
                                                     and e.get("unit") in us})})
    doc = {"version": kb.get("version"), "generator": "tools/npl/kernel-match.py",
           "rule": __doc__.split("The rule")[1].strip(),
           "library_marks": {"file": os.path.basename(a.marks) if a.marks else None, "count": len(marks)},
           "prelude": {"mode": a.prelude, "open_as": a.open_as, "symbol_lists": [os.path.basename(f) for f in a.symbols],
                       "names_with_several_values": several_values,
                       "names_with_one_value": len(values),
                       "names_added_from_other_lists": len(extra_values),
                       "corpus_kinds": len(corpus) if corpus is not None else None,
                       "mac_undefined_given_values": defined_names if a.define_undefined else None,
                       "mac_given_values_not_in_prelude": defined_not_in_prelude if a.define_undefined else None},
           "values_from_extra_lists": extra_doc,
           "units_compiled": compiled,
           "listing_quotes_removed": {k[len(k) - len("Jnn.npl"):-4]: len(v) for k, v in sorted(unit_quotes.items())},
           "mac_ends_added": {k[len(k) - len("Jnn.npl"):-4]: v for k, v in sorted(unit_mac_ends.items())},
           "units_with_words_overwritten": overwrite_units,
           "prelude_kinds": kinds, "prelude_conflicts": conflicts,
           "counts": counts,
           "reasons_when_a_label_was_found": reasons, "routines": out}
    with open(a.o, "w") as f:
        json.dump(doc, f, indent=1)
    if a.prelude_out:
        with open(a.prelude_out, "w") as f:
            json.dump({"version": kb.get("version"), "generator": "tools/npl/kernel-match.py --prelude " + a.prelude,
                       "format": "units: {unit: {lines: the unit's first len(lines) lines replaced by these, "
                                 "one for one (an empty string is an empty line); kinds: {name: kind}; "
                                 "after_rbus (some units): {after_line: N, lines: [...]}, the lines put in after "
                                 "line N of the compiled text (its last RBUS line); literal_names_refused (some "
                                 "units): names in a literal left with no value}}",
                       "values_from_extra_lists": extra_doc,
                       "units": prel_out}, f, indent=0)
    print(json.dumps(counts), json.dumps(reasons), json.dumps(compiled), file=sys.stderr)
    if a.sample:
        n = int(a.sample[0])
        src = [e for e in out if e["kind"] == "source"]
        dif = [e for e in out if e["kind"] == "none" and e["why"].startswith("label")]
        nol = [e for e in out if e["kind"] == "none" and not e["why"].startswith("label")]
        pick = src[:n // 2]
        pick += dif[:(n - len(pick)) // 2 + (n - len(pick)) % 2]
        pick += nol[:n - len(pick)]
        pick += (src + dif)[len(pick):n] if len(pick) < n else []
        sdoc = dict(doc)
        sdoc["routines"] = pick[:n]
        sdoc["note"] = "sample: up to half linked routines, then routines whose label was found but the words differ, then routines with no label"
        with open(a.sample[1], "w") as f:
            json.dump(sdoc, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
