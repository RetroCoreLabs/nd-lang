"""Search NDFS disc images for ND's prepared NPL output files (read only).

Opens every image under the given folders with NdfsFileSystem(read_only=True) and reports:
  - name hits: files named like ND build files (OB*, PIT3*, MRES*, BOUT*, S3VS*, GEN-LIB, SIN?-GEN,
    MACROES, SEMCHK, BPUN3) and every file of users S-S-J / SINTRAN* (as a list, not content);
  - content hits: text files (:SYMB :MAC :NPL :TEXT :LIST :OUT :DATA up to 8 MB) whose parity-stripped
    text holds a '% *"' line (NPL listing+object form) or a line that starts with '*"' (NPL conditional).
Prints one line per image opened or refused, so the denominator is in the output.

Usage (Windows python):  python npl-output-search.py ROOT [ROOT ...] > out.txt
Needs PYTHONPATH = <norskdata-ndfs>/ndfs-py/src.
"""
import fnmatch
import hashlib
import os
import re
import sys

from ndfs import NdfsFileSystem

IMG_EXT = {".img", ".ndfs", ".ima", ".dsk"}
SKIP_DIRS = {".git", "node_modules", "norskdata-software-archive", "$recycle.bin",
             "system volume information", "windows", "program files", "program files (x86)"}
NAME_GLOBS = ["OB*", "PIT3*", "MRES*", "BOUT*", "S3VS*", "GEN-LIB*", "SIN?-GEN*", "MACROES*",
              "SEMCHK*", "BPUN3*", "*-OBJ"]
USER_GLOBS = ["S-S-*", "SINTRAN*"]
TEXT_TYPES = {"SYMB", "MAC", "NPL", "TEXT", "LIST", "OUT", "DATA", "LIS", "LST"}
COND_RE = re.compile(rb"(?:^|[\r\n])(%? ?\*\"-?[0-9A-Z][0-9A-Z]*)")


def walk(root):
    if os.path.isfile(root):
        yield root
        return
    for d, dirs, files in os.walk(root):
        low = d.lower()
        if "retrocore" in low:
            dirs[:] = []
            continue
        dirs[:] = [x for x in dirs if x.lower() not in SKIP_DIRS and "retrocore" not in x.lower()]
        for f in files:
            if os.path.splitext(f)[1].lower() in IMG_EXT:
                yield os.path.join(d, f)


def main():
    seen_content = set()
    opened = refused = 0
    for root in sys.argv[1:]:
        for p in walk(root):
            try:
                if os.path.getsize(p) < 64 * 1024:
                    continue
                with open(p, "rb") as fh:
                    fs = NdfsFileSystem(fh.read(), read_only=True)
                objs = fs.get_object_entries()
            except Exception as e:  # report and go on: a refusal is a counted result, not hidden
                refused += 1
                print(f"REFUSED\t{p}\t{type(e).__name__}: {str(e)[:80]}", flush=True)
                continue
            opened += 1
            print(f"OPENED\t{p}\t{fs.get_directory_name()}\t{len(objs)} files", flush=True)
            for o in objs:
                full = f"({o.user_name}){o.object_name}:{o.type}"
                nm = o.object_name.upper()
                if any(fnmatch.fnmatch(nm, g) for g in NAME_GLOBS) or \
                        any(fnmatch.fnmatch(o.user_name.upper(), g) for g in USER_GLOBS):
                    print(f"NAME\t{p}\t{full}\t{o.bytes_in_file}", flush=True)
                if o.type.upper() not in TEXT_TYPES or o.bytes_in_file > 8 * 1024 * 1024:
                    continue
                try:
                    raw = fs.read_file(f"{o.user_name}/{o.object_name}:{o.type}", parity="none")
                except Exception as e:
                    print(f"READFAIL\t{p}\t{full}\t{e}", flush=True)
                    continue
                txt = bytes(b & 0x7F for b in raw)
                pct = txt.count(b'% *"')
                conds = COND_RE.findall(txt)
                if not pct and len(conds) < 3:
                    continue
                h = hashlib.sha1(txt).hexdigest()[:12]
                dup = " DUP" if h in seen_content else ""
                seen_content.add(h)
                first = [c.decode("latin-1") for c in conds[:5]]
                print(f"CONTENT{dup}\t{p}\t{full}\t{o.bytes_in_file}\tpct={pct}\tconds={len(conds)}"
                      f"\tsha1={h}\t{first}", flush=True)
    print(f"TOTAL opened={opened} refused={refused}", flush=True)


if __name__ == "__main__":
    main()
