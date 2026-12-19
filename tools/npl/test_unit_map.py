#!/usr/bin/env python3
"""Unit tests for tools/npl/unit-map.py (where each NPL unit sits in the carved images).

    python3 -I tools/npl/test_unit_map.py

Small made-up cases, no NDInsight files and no compiler: a unit given as three word images
(assembled at 0, at 10000B, and at 0 with every outside value + 1), a listing as rows, and
"images" built from word lists. Exit 0 when every case passes.
"""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("unit_map", os.path.join(HERE, "unit-map.py"))
um = importlib.util.module_from_spec(spec)
spec.loader.exec_module(um)
km = um.km
SHIFT = um.SHIFT

FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


class Img:
    """A made-up carved image: words at a base address (same interface as kernel-match's Image)."""

    def __init__(self, base, words):
        self.base = base
        self.words = list(words)

    def get(self, a):
        i = a - self.base
        return self.words[i] if 0 <= i < len(self.words) else None


# A made-up block of 10 words at our address 100: word 2 is an address inside the block (to our 105),
# word 6 an address to somewhere else, word 8 depends on an outside name; the rest fixed.
LO = 0o100
W = [0o111, 0o222, 0o105, 0o333, 0o444, 0o555, 0o7000, 0o666, 0o42, 0o777]
ADDR = {2, 6}
OUTSIDE = {8}
img0 = {LO + i: w for i, w in enumerate(W)}
img1 = {LO + i + SHIFT: ((w + SHIFT) & 0xFFFF if i in ADDR else w) for i, w in enumerate(W)}
imgp = {LO + i: (w + 1 if i in OUTSIDE else w) for i, w in enumerate(W)}

cls = um.word_classes(img0, img1, imgp, LO, len(W))
check("classes: address words", cls[2] == "addr" and cls[6] == "addr")
check("classes: outside-name word", cls[8] == "outside")
check("classes: fixed words", cls.count("fixed") == 7)


def kernel_copy(start):
    """The block as the release would hold it at start: internal address moved with the block,
    the other address and the outside word with other values."""
    k = list(W)
    k[2] = (0o105 + start - LO) & 0xFFFF
    k[6] = 0o12345
    k[8] = 0o17
    return k


# placed at 40100 in a segment loaded at 40000, padding around it
seg = Img(0o40000, [0o1] * 0o100 + kernel_copy(0o40100) + [0o2] * 50)
images = {"seg A": seg}
idx = {k: um.pair_index(v.words) for k, v in images.items()}
p = um.place_block(img0, cls, LO, images, idx)
check("placed by words", p["class"] == "words")
check("placed at 040100", p["where"] == [{"image": "seg A", "start": 0o40100}])
check("score: 7 of 7 fixed equal, run 4", p["best"]["equal"] == 7 and p["best"]["fixed"] == 7
      and p["best"]["run"] >= 4)
check("internal address agrees", p["best"]["internal"] == 1 and p["best"]["internal_agree"] == 1)

# the outside word alone must not count: a copy where only fixed words 0, 1 match is not placed
bad = list(kernel_copy(0o40100))
for i in (3, 4, 5, 7, 9):
    bad[i] = 0o5
p2 = um.place_block(img0, cls, LO, {"seg B": Img(0o40000, [0o1] * 0o100 + bad + [0o2] * 50)},
                    {"seg B": um.pair_index([0o1] * 0o100 + bad + [0o2] * 50)})
check("2 of 7 fixed equal: not placed", p2["class"] == "none")

# the same words at the same address in two images: placed, both listed
images2 = {"seg A": seg, "seg C": Img(0o40000, seg.words)}
idx2 = {k: um.pair_index(v.words) for k, v in images2.items()}
p3 = um.place_block(img0, cls, LO, images2, idx2)
check("same place in two images: placed, two images", p3["class"] == "words" and len(p3["where"]) == 2)

# the same words at two addresses: ambiguous
twice = Img(0o40000, [0o1] * 0o100 + kernel_copy(0o40100) + [0o3] * 10 + kernel_copy(0o40124) + [0o2] * 5)
p4 = um.place_block(img0, cls, LO, {"seg D": twice}, {"seg D": um.pair_index(twice.words)})
check("same words at two addresses: ambiguous", p4["class"] == "ambiguous")

# blocks_of: SUBR ... RBUS from rows (npl line, address, words, symbol)
lines = ["INTEGER X", "SUBR AA,BB", "AA: A:=1", "BB: A:=2", "RBUS", "SUBR CC", "RBUS", "SUBR DD", "DD: X:=2", "RBUS"]
rows = [(3, 0o10, [1, 2], "AA"), (4, 0o12, [3], "BB"), (9, 0o20, [4, 5, 6], "DD")]
bl = um.blocks_of(rows, lines)
check("blocks_of: three blocks", len(bl) == 3)
check("blocks_of: first block 10..12, names", bl[0]["lo"] == 0o10 and bl[0]["n"] == 3 and bl[0]["names"] == ["AA", "BB"])
check("blocks_of: empty block has no words", bl[1]["n"] == 0)

# unit_placement: range and source order in the main image
blocks = [
    {"lo": 0, "n": 4, "placement": {"class": "words", "where": [{"image": "S", "start": 0o500}]}},
    {"lo": 4, "n": 2, "placement": {"class": "none", "where": []}},
    {"lo": 6, "n": 3, "placement": {"class": "words", "where": [{"image": "S", "start": 0o520}]}},
    {"lo": 9, "n": 3, "placement": {"class": "words", "where": [{"image": "T", "start": 0o100}]}},
]
up = um.unit_placement(blocks)
check("unit placement: main image S, 500..522", up["image"] == "S" and up["lo"] == 0o500 and up["hi"] == 0o522)
check("unit placement: two in source order, T listed", up["in_source_order"] == 2 and up["other_images"] == {"T": 1})

# anchors: label AA at our 1 (in block 0, placed at 500) -> 501; list says 501 (agree), BB says 777
labels = {"AA": 1, "BB": 2, "ZZ": 5}
lists = {"SYMBOL-1-LIST.SYMB.TXT": {"AA": 0o501, "BB": 0o777, "ZZ": 0o1234}}
an = {x["name"]: x for x in um.check_anchors(labels, blocks, lists)}
check("anchor agrees", an["AA"]["agree"] is True)
check("anchor disagrees", an["BB"]["agree"] is False and an["BB"]["words_place"] == 0o502)
check("anchor by name only", an["ZZ"]["agree"] is None)

# a hole in a block's range (an address no line emitted) is a gap: not compared
clsg = um.word_classes(img0, img1, imgp, LO, len(W), set(range(LO, LO + 10)) - {LO + 4})
check("gap: unemitted address", clsg[4] == "gap" and clsg.count("fixed") == 6)
holed = kernel_copy(0o40100)
holed[4] = 0o12
sg = um.score_at(img0, clsg, LO, Img(0o40100, holed), 0o40100)
check("gap: not compared", sg["fixed"] == 6 and sg["equal"] == 6)

# entry labels: SUBR names cut to 5 characters, labels of the unit, not on a stand-in line
cu = {"lines": ["INTEGER QQ", "SUBR CHNSWPAGES,QQ", "RBUS"],
      "labels": {"CHNSW": (0o20, 2), "QQ": (0o0, 1), "OTHER": (0o30, 2)}, "twice": set()}
el = um.entry_labels(cu, [{"names": ["CHNSWPAGES", "QQ"]}])
check("entry labels: 5 characters, stand-in left out", el == {"CHNSW": 0o20})

# pair_diff: where both images are loaded, count and ranges of differing words
pa = Img(0o100, [1, 2, 3, 4, 5, 6])
pb = Img(0o102, [3, 9, 9, 6, 7])
pd = um.pair_diff(pa, pb)
check("pair_diff: overlap 4, 2 differ, one range", pd["overlap"] == 4 and pd["differ"] == 2
      and pd["ranges"] == [[0o103, 0o104]])

# pick_image: a placed block over a word where the two images differ picks the image equal to ours
segE = Img(0o40000, seg.words)
alt = list(seg.words)
alt[0o100 + 3] = 0o7777           # a fixed word (offset 3) differs in the second image
segF = Img(0o40000, alt)
pk = um.pick_image(img0, cls, LO, 0o40100, {"E": segE, "F": segF})
check("pick_image: one differing fixed word, E equal, F not",
      pk["words"] == [3] and pk["equal"] == {"E": 1, "F": 0})
pk2 = um.pick_image(img0, cls, LO, 0o40100, {"E": segE, "G": Img(0o40000, seg.words)})
check("pick_image: identical images give no word", pk2["words"] == [])

print("%d failed" % len(FAILS))
sys.exit(1 if FAILS else 0)
