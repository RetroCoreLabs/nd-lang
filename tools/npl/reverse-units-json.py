#!/usr/bin/env python3
"""reverse-units-json.py - the NPL that reverse NPL wrote for each routine of the SINTRAN units, as one JSON file for the
kernel browser (kind "generated").

    python3 -I tools/npl/reverse-units-json.py --version V --records ROUTINES.jsonl
            [--match MATCH.json] [--unit-map UNIT_MAP.json] -o OUT.json

Inputs:
  ROUTINES.jsonl  the records of ctest npl_rev_units (tests/npl/test_nplrev_units.c, NPLREV_UNITS_OUT=DIR writes
                  DIR/routines.jsonl): per routine its unit, names, unit lines, status (npl, npl with * lines, refused,
                  not compiled, failed), reason, closeness (same of of original statements) and the NPL text.
  MATCH.json      tools/npl/kernel-match.py's file of the same version (docs/measurements/npl-kernel-match-2026-12-19/
                  match-V.json): a routine of kind "source" with the same unit and a shared name is LINKED (every word
                  equal); its segment and start are taken.
  UNIT_MAP.json   tools/npl/unit-map.py's file of the same version (docs/measurements/npl-unit-map-2026-12-20/
                  unit-map-V.json): a block with the same unit and the same unit lines whose class is "words" is PLACED;
                  its images and starts are taken (several when segments share the code).
Only routines that came back as NPL get their text in the file; the others are listed with status and reason.
Nothing is guessed: a routine neither linked nor placed has no address.
"""
import argparse
import json
import sys


def name_set(names):
    """the names of a record ("A,B") cut to the five characters the symbol lists keep"""
    return {n.strip()[:5] for n in names.split(",") if n.strip()}


def linked_index(match):
    """(unit, five-character name) -> {segment, start} for every routine of kind "source" """
    out = {}
    for r in match.get("routines", []):
        if r.get("kind") != "source" or "unit" not in r:
            continue
        for n in r.get("names", []):
            out[(r["unit"], n[:5])] = {"segment": r.get("segment"), "start": r.get("start")}
    return out


def placed_index(umap):
    """(unit, first line, last line) -> list of {image, start} for blocks of class "words" """
    out = {}
    for u in umap.get("units", []):
        for b in u.get("blocks", []):
            if b.get("class") == "words" and b.get("where"):
                out[(u["unit"], b["lines"][0], b["lines"][1])] = b["where"]
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--version", required=True)
    ap.add_argument("--records", required=True)
    ap.add_argument("--match")
    ap.add_argument("--unit-map")
    ap.add_argument("-o", required=True)
    a = ap.parse_args(argv)
    linked = {}
    placed = {}
    if a.match:
        with open(a.match, encoding="utf-8") as f:
            linked = linked_index(json.load(f))
    if a.unit_map:
        with open(a.unit_map, encoding="utf-8") as f:
            placed = placed_index(json.load(f))
    routines = []
    with open(a.records, encoding="utf-8") as f:
        for line in f:
            if not line.strip():
                continue
            r = json.loads(line)
            e = {
                "kind": "generated",
                "unit": r["unit"],
                "names": r["names"].split(","),
                "unit_lines": r["lines"],
                "status": r["status"],
            }
            if r["status"].startswith("npl"):
                e["closeness"] = {"same": r["same"], "of": r["of"],
                                  "share": round(r["same"] / r["of"], 3) if r["of"] else None}
                e["npl"] = r["npl"]
            else:
                e["reason"] = r["reason"]
            where = None
            for n in sorted(name_set(r["names"])):
                if (r["unit"], n) in linked:
                    where = dict(linked[(r["unit"], n)], how="linked (kernel-match: every word equal)")
                    break
            if where is None and (r["unit"], r["lines"][0], r["lines"][1]) in placed:
                where = {"images": placed[(r["unit"], r["lines"][0], r["lines"][1])],
                         "how": "placed (unit-map: fixed words found)"}
            if where is not None:
                e["where"] = where
            routines.append(e)
    doc = {
        "version": a.version,
        "kind": "generated",
        "generator": "src/npl/reverse (npl-rev) through tests/npl/test_nplrev_units.c and tools/npl/reverse-units-json.py",
        "proof": "each npl text compiles with our NPL compiler to the routine's own MAC text, byte for byte",
        "closeness": "original statements unchanged in the generated text (comments and blanks dropped, split at ;)",
        "routines": routines,
    }
    with open(a.o, "w", encoding="utf-8", newline="\n") as f:
        json.dump(doc, f, indent=1)
        f.write("\n")
    n_text = sum(1 for e in routines if "npl" in e)
    n_where = sum(1 for e in routines if "where" in e)
    print("%s: %d routines, %d with NPL text, %d with an address" % (a.o, len(routines), n_text, n_where))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
