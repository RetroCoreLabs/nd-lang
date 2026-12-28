#!/usr/bin/env python3
"""Search the ND software archive floppy catalogue for SINTRAN build material.

Run (WSL): python3 catalog-search.py ~/repos/norskdata-software-archive/catalog/floppies.json
Prints: every floppy whose volume name or a file name looks like SINTRAN L / L07 / a build,
every DMAC / MAC / FMAC file, and every :MODE / :SYMB / :JOB / :BATC file on those floppies.
Read only.
"""
import json
import re
import sys

ASM = re.compile(r"(^|[-(])(F?D?MAC|FMAC|DMAC|NORD-MAC|F32-F?MAC)[-:]", re.I)
BUILDISH = re.compile(r"(SINTRAN|S3|L07|-L0|GEN|BUILD|SYSG|SEGM|SYMB|MARK)", re.I)
TEXTTYPES = {"MODE", "JOB", "BATC", "SYMB", "SYMT", "TEXT", "CMDS", "DATA"}


def main(path):
    data = json.load(open(path))
    asm_hits = []
    for rec in data:
        vol = rec.get("volumeName") or ""
        files = (rec.get("ndfs") or {}).get("files") or []
        md5 = rec.get("md5")
        for f in files:
            if ASM.search(f["name"]):
                asm_hits.append((f["name"], f.get("bytes"), f.get("dateCreatedStr"), vol, md5))
        volhit = bool(re.search(r"SINTRAN|L07|-L0|S3", vol, re.I))
        texts = [f for f in files if f.get("type") in TEXTTYPES and BUILDISH.search(f["name"] + vol)]
        if volhit or texts:
            print("== %s  %s  product=%s ver=%s files=%d" % (vol, md5, rec.get("productId"),
                                                          rec.get("version"), len(files)))
            for f in files:
                if f.get("type") in TEXTTYPES or ASM.search(f["name"]):
                    print("     %-6s %-40s %8s %s %s" % (f.get("type"), f["name"], f.get("bytes"),
                                                     f.get("userName"), f.get("dateCreatedStr")))
    print("\n#### every assembler file in the catalogue")
    asm_hits.sort()
    for h in asm_hits:
        print("%-36s %8s %s  %-24s %s" % h)


if __name__ == "__main__":
    main(sys.argv[1])
