#!/usr/bin/env python3
"""places.py ACCOUNT.json CARVE [N] - account.py's N largest unexplained places, first word decoded on both sides.

Per place: unit, label group, first different address, words in the place, image, the NPL line of the first word,
our word and the image word decoded (../nd-source-shifts-2026-12-26/shifts.py decoder, NDInsight nd100_disasm), and
the P-relative displacement difference when both words are the same operation and mode (a literal pool cell or a
target that is k words away in the image: k is the shift there)."""
import importlib.util
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("shifts", os.path.join(HERE, "..", "nd-source-shifts-2026-12-26",
                                                                    "shifts.py"))
shifts = importlib.util.module_from_spec(spec)
spec.loader.exec_module(shifts)


def prel_shift(ours, img, text):
    """image displacement - ours, when both words have the same high byte (operation and mode) and the decoder
    shows a P-relative operand ("*"): the low 8 bits are the signed displacement."""
    if ours is None or img is None or (ours >> 8) != (img >> 8) or "*" not in text:
        return None
    sd = lambda w: (w & 0o377) - (0o400 if w & 0o200 else 0)
    return sd(img) - sd(ours)


def main():
    acc = json.load(open(sys.argv[1]))
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 10
    decode = shifts.decoder(os.path.abspath(os.path.join(sys.argv[2], "..", "..", "..")))
    for p in acc["places"][:n]:
        a = int(p["first"], 8)
        w = int(p["ours"], 8)
        i = None if p["image"] is None else int(p["image"], 8)
        print("%s group %d at %s, %d words, %s, NPL %d: %s" % (p["unit"], p["group"], p["first"], p["words"],
                                                               p["image_key"], p["first_npl"], p["npl_text"][:70]))
        print("    ours  %s %s   | MAC %s" % (p["ours"], decode(w, a), p["mac"][:40]))
        print("    image %s %s   | P-relative shift %s" % (p["image"], decode(i, a), prel_shift(w, i, decode(w, a))))


if __name__ == "__main__":
    main()
