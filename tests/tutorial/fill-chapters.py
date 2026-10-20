#!/usr/bin/env python3
"""fill-chapters.py - put the real files into the tutorial chapters.

A chapter in docs/tutorial never holds a program or an output that somebody typed in.
It holds a marker line, and under it a code block:

    <!-- file: ch01/T0101.PLNC -->
    ```text
    ...
    ```

This script replaces what is inside every such block with the file the marker names
(a path below tests/tutorial): the source (.PLNC), the real compiler's messages (.diag)
or what the program printed (.out). Run it from anywhere, after tests/tutorial/run.sh:

    python tests/tutorial/fill-chapters.py          fill the blocks
    python tests/tutorial/fill-chapters.py --check  change nothing; exit 1 if a block
                                                    differs from its file

Empty lines at the end of a file are not shown. For a .out that takes away, among
others, the line end the emulator's shell prints before "-- program exited".
It also checks that every program in MANIFEST is quoted somewhere and that every
quoted program is in MANIFEST or in ND100.

ND100 lists the programs that PLANC-100 F (the ND-100 compiler) was run on, one a line,
with the same files beside them (NAME.diag, NAME.out). They are no part of MANIFEST: the
gates tutorial_nd500 and tutorial_host build for the ND-500 and the host. A line may end
with "same=PATH": the program is a copy of that MANIFEST program (the same source run on
the other compiler), and this script fails when the two sources differ.
"""
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).resolve().parent
DOCS = HERE.parent.parent / "docs" / "tutorial"
MARK = re.compile(r"^<!-- file: (\S+) -->\s*$")


def block_for(rel):
    path = HERE / rel
    if not path.is_file():
        raise SystemExit(f"fill-chapters: no such file: tests/tutorial/{rel}")
    text = path.read_text(encoding="ascii", errors="strict").replace("\r\n", "\n")
    lines = [ln.rstrip("\n") for ln in text.split("\n")]
    while lines and lines[-1].strip() == "":
        lines.pop()
    if any(ln.startswith("```") for ln in lines):
        raise SystemExit(f"fill-chapters: a line of {rel} starts with a code fence")
    return ["```text"] + lines + ["```"]


def fill(md, quoted):
    old = md.read_text(encoding="utf-8").replace("\r\n", "\n").split("\n")
    new = []
    i = 0
    while i < len(old):
        line = old[i]
        new.append(line)
        m = MARK.match(line)
        i += 1
        if not m:
            continue
        rel = m.group(1)
        if not rel.endswith(".SYMB"):       # an include file is no program
            quoted.add(rel.rsplit(".", 1)[0])
        if i >= len(old) or not old[i].startswith("```"):
            raise SystemExit(f"fill-chapters: {md.name}: no code block under the marker for {rel}")
        i += 1
        while i < len(old) and not old[i].startswith("```"):
            i += 1
        if i >= len(old):
            raise SystemExit(f"fill-chapters: {md.name}: the code block for {rel} is not closed")
        i += 1
        new.extend(block_for(rel))
    return old, new


def main():
    check = "--check" in sys.argv[1:]
    quoted = set()
    differs = 0
    for md in sorted(DOCS.glob("*.md")):
        old, new = fill(md, quoted)
        if old != new:
            differs += 1
            if check:
                print(f"differs from the files: docs/tutorial/{md.name}")
            else:
                md.write_text("\n".join(new), encoding="utf-8", newline="\n")
                print(f"filled: docs/tutorial/{md.name}")
    manifest = set()
    for ln in (HERE / "MANIFEST").read_text(encoding="ascii").splitlines():
        if ln.strip() and not ln.startswith("#"):
            manifest.add(ln.split()[0])
    nd100 = {}
    nd100_file = HERE / "ND100"
    if nd100_file.is_file():
        for ln in nd100_file.read_text(encoding="ascii").splitlines():
            if ln.strip() and not ln.startswith("#"):
                f = ln.split()
                nd100[f[0]] = f[1][5:] if len(f) > 1 and f[1].startswith("same=") else None
    bad = 0
    for name, twin in sorted(nd100.items()):
        if twin is not None:
            a = (HERE / (name + ".PLNC")).read_bytes().replace(b"\r\n", b"\n")
            b = (HERE / (twin + ".PLNC")).read_bytes().replace(b"\r\n", b"\n")
            if a != b:
                print(f"{name}.PLNC is not the same source as {twin}.PLNC")
                bad += 1
        if name not in quoted:
            print(f"in ND100 but quoted in no chapter: {name}")
            bad += 1
        if not (HERE / (name + ".diag")).is_file():
            print(f"never run on PLANC-100 (no .diag): {name}")
            bad += 1
    for name in sorted(manifest - quoted):
        print(f"in MANIFEST but quoted in no chapter: {name}")
        bad += 1
    for name in sorted(quoted - manifest - set(nd100)):
        print(f"quoted in a chapter but not in MANIFEST or ND100: {name}")
        bad += 1
    for name in sorted(manifest):
        if not (HERE / (name + ".diag")).is_file():
            print(f"never run (no .diag): {name}")
            bad += 1
    if bad or (check and differs):
        sys.exit(1)


if __name__ == "__main__":
    main()
