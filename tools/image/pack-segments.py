#!/usr/bin/env python3
"""pack-segments.py IMAGE ROOT - make ROOT/SEGMENTS.JSON and ROOT/SEGMENTS/<octal>.SEG from a SINTRAN pack.

Reads the pack's own segment table (ndtool --segments -v) and writes it in the form ndmonlib reads
(ndmonlib src/support/mon_segments.c, ready(): "segments" entries name, number, file, pages, logad, sgsta;
the pages in SEGMENTS/<number in octal>.SEG, big-endian words, whole pages of 1024 words, mon_segment_pages).
- every segment with a name is written; an unnamed one ("-") is written only when a reentrant entry uses it,
  with an empty name (ndmonlib allows that) and its pages in SEGMENTS/<octal>.SEG like the others (chosen()).
  Before 2026-12-25 every unnamed one was left out, so BACKUP-SYSTEM-I (segment 130B of the FORTRAN500 pack)
  pointed at a segment the root did not have;
- a segment kept in memory only (no disk copy) gets pages 0: ndmonlib then says "no pages are kept";
- "file" is empty: these segments came from the pack, not from a :PROG;
- "reentrant" comes from segment 3 (S3CP), word 014002 on (NDInsight L-VSX-500 re/command-processor/REENTRANT-TABLE.md):
  4-word entries (name address in S3CP's space from 030000, segment, start, restart), 177777 in word 0 ends it,
  words 0 and 1 both 0 is an empty slot; the name text ends with an apostrophe. An entry with segment 177777 (an
  ND-500 standard domain) goes to SINTRANX/STANDARD-DOMAINS.json instead (standard_domains());
- "first_free" is left out, so ndmonlib's default applies.
Any old SEGMENTS.JSON and SEGMENTS folder in ROOT are replaced. IMAGE is only read (ndtool on a copy is the caller's job).
"""
import json, os, re, shutil, subprocess, sys, tempfile

def main(image, root):
    out = subprocess.run(["ndtool", "--segments", "-v", image], capture_output=True, text=True, check=True).stdout
    seg_dir = os.path.join(root, "SEGMENTS")
    if os.path.isdir(seg_dir):
        shutil.rmtree(seg_dir)
    os.makedirs(seg_dir)
    segs = []
    rows, info = [], {}
    for line in out.splitlines():
        m = re.match(r"\s*([0-7]{3})\s+(\S+)\s+[0-7]{6}\s+(\d+)\s+\d+\s+\d+\s+(\S+)", line)
        if not m:
            continue
        number = int(m.group(1), 8)
        rows.append((number, m.group(2)))
        info[number] = (int(m.group(3)), m.group(4), dict(re.findall(r"\b(LOGAD|SGSTA) ([0-7]{6})", line)))
    tmp = tempfile.mkdtemp(prefix="pack-seg-", dir=root)
    try:
        # segment 3 first: its reentrant table says which unnamed segments are needed
        write_segment(image, tmp, seg_dir, 3, dict(rows)[3], info[3])
        used = {e["segment"] for e in reentrant(seg_dir)}
        for number, name in chosen(rows, used):
            pages = write_segment(image, tmp, seg_dir, number, name, info[number])
            pages_in_table, kept, w = info[number]
            segs.append({"name": name, "number": number, "file": "", "pages": pages,
                         "logad": int(w.get("LOGAD", "0"), 8), "sgsta": int(w.get("SGSTA", "0"), 8)})
    finally:
        shutil.rmtree(tmp)
    json.dump({"segments": segs, "reentrant": reentrant(seg_dir)}, open(os.path.join(root, "SEGMENTS.JSON"), "w"), indent="\t")
    os.makedirs(os.path.join(root, "SINTRANX"), exist_ok=True)
    json.dump({"domains": standard_domains(seg_dir)},
              open(os.path.join(root, "SINTRANX", "STANDARD-DOMAINS.json"), "w"), indent="\t")
    print("segments", len(segs), "with pages", sum(1 for s in segs if s["pages"]))

def chosen(rows, used):
    """The (number, name) pairs to write, in table order: every named segment, and every unnamed one ("-")
    whose number is in used (the segments the reentrant entries name), with the name "" ."""
    out = []
    for number, name in rows:
        if name != "-":
            out.append((number, name))
        elif number in used:
            out.append((number, ""))
    return out

def export_file_name(number, name):
    """The file ndtool --export-segment <octal>B writes in -o DIR: NAME.seg for a named segment, SEG<octal>.seg
    for an unnamed one (seen on the FORTRAN500 pack, 2026-12-25: 3B gave S3CP.seg, 130B gave SEG130.seg)."""
    return (name + ".seg") if name else ("SEG%o.seg" % number)

def write_segment(image, tmp, seg_dir, number, name, row):
    """Write SEGMENTS/<octal>.SEG for one segment and give its page count (0: kept in memory only, no disk copy).
    The export goes by octal number (ndtool: "NAME is the RT-loader name or the octal number"), so it works for
    an unnamed segment too."""
    pages, kept, w = row
    if kept == "memory" or pages == 0:
        return 0
    target = os.path.join(seg_dir, "%o.SEG" % number)
    if os.path.exists(target):
        return pages
    key = "%oB" % number
    subprocess.run(["ndtool", "--export-segment", key, "-o", tmp, image], capture_output=True, check=True)
    data = open(os.path.join(tmp, export_file_name(number, name)), "rb").read()
    if len(data) != pages * 2048:
        sys.exit("segment %oB: %d bytes, the table says %d pages" % (number, len(data), pages))
    open(target, "wb").write(data)
    return pages

S3CP_BASE, TABLE = 0o30000, 0o14002
DOMAINS = []   # names of the ND-500 standard-domain entries of S3CP's table, in table order

STDNA, STDNA_LEN, STDSN, STDSN_LEN, STD_SLOTS = 0o12070, 0o23, 0o22156, 0o142, 50

def standard_domains(seg_dir):
    """SINTRANX/STANDARD-DOMAINS.json entries (ndmonlib mon_standard_domains.c form: name, file, p, tha, dom)
    for the S3CP entries with segment 177777, read from segment 20B (S3SDT5, loaded at 0) of the same pack.
    Layout from the silent lane's reading of 20.SEG and N500-SYMBOLS (2026-12-25):
    - STDNA 012070B: 50 name records of 23B words (ESTDN 013756B); the name in words 0-5, ending with an
      apostrophe; P in words 12B-13B and THA in words 14B-15B, 32-bit, high word first. Read in the bytes of
      the wp1w and base packs: CAT-CAT5-B P 08000004 THA 0802357C, NC-A 08000004 0801E0F0, the values the
      ND-500 lane measured on lane 2.
    - STDSN 022156B: 142B-word entries, word 0 on the string "(PACK:USER)NAME:DOM;N'".
    - entry i of STDNA goes with entry i of STDSN: inferred from the parallel arrays (no pointer between them);
      the code that uses them (the ND-500 monitor's) is not carved.
    - the name may run past word 5 (LINKAGE-LOADER' fills words 0-7 on the ADA-A00 pack; the silent lane,
      2026-12-25); P and THA stay at words 12B-15B.
    - a new-format domain has two strings: its :PSEG file at word 0 and its :DSEG file at word 61B; an old one
      names its :DOM file in both. "dom" is true for a :DOM file only; "file" is the name without the type,
      as ndmonlib reads it (the ND-500 lane's hand-made entry for LINKAGE-LOADER has no "dom").
    No STDNA record of the name: the script stops by name."""
    d = open(os.path.join(seg_dir, "20.SEG"), "rb").read()
    w = lambda i: (d[2 * i] << 8) | d[2 * i + 1]
    def text(i, most):
        b, t = 2 * i, ""
        while chr(d[b]) != "'" and len(t) < most:
            t += chr(d[b] & 0o177)
            b += 1
        return t
    out = []
    for name in DOMAINS:
        slot = None
        for i in range(STD_SLOTS):
            if text(STDNA + STDNA_LEN * i, 2 * 0o12) == name:
                slot = i
                break
        if slot is None:
            sys.exit("segment 20B: no STDNA record for standard domain %s" % name)
        rec, sn = STDNA + STDNA_LEN * slot, STDSN + STDSN_LEN * slot
        m = re.match(r"\(([A-Z0-9-]+):([A-Z0-9-]+)\)([A-Z0-9-]+):(DOM|PSEG);\d+$", text(sn, 2 * STDSN_LEN))
        if not m:
            sys.exit("segment 20B: STDSN entry %d of %s is no domain file name" % (slot, name))
        out.append({"name": name, "file": "(%s)%s" % (m.group(2), m.group(3)),
                    "p": (w(rec + 0o12) << 16) | w(rec + 0o13), "tha": (w(rec + 0o14) << 16) | w(rec + 0o15),
                    "dom": m.group(4) == "DOM"})
        print("standard domain %s %s P %08X THA %08X" % (name, out[-1]["file"], out[-1]["p"], out[-1]["tha"]))
    return out

def reentrant(seg_dir):
    data = open(os.path.join(seg_dir, "3.SEG"), "rb").read()
    word = lambda i: (data[2 * i] << 8) | data[2 * i + 1]
    # main() reads the table twice; DOMAINS is filled again each time, never added to
    del DOMAINS[:]
    out, i = [], TABLE
    while word(i) != 0o177777:
        addr, seg, start, restart = word(i), word(i + 1), word(i + 2), word(i + 3)
        i += 4
        if addr == 0 and seg == 0:
            continue
        b, name = 2 * (addr - S3CP_BASE), ""
        while chr(data[b]) != "'":
            name += chr(data[b] & 0o177)
            b += 1
        if seg == 0o177777:
            # an ND-500 standard domain, not a reentrant subsystem: it goes to
            # SINTRANX/STANDARD-DOMAINS.json (standard_domains())
            DOMAINS.append(name)
            continue
        out.append({"name": name, "start": start, "restart": restart, "segment": seg})
    return out

if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
