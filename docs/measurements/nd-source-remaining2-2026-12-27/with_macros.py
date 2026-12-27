#!/usr/bin/env python3
"""with_macros.py - run an existing measurement script with the rebuilt build-file macros assembled in front of
every unit, as all_units.py --build-macros does, without changing or copying the script.

  python3 -I with_macros.py --build-macros FILE [--set NAME=V1,V2,...] SCRIPT.py SCRIPT-ARGS...

The scripts of ../nd-source-errors-2026-12-26 (errs.py), ../nd-source-remaining-2026-12-27 (account.py) and
../nd-source-drift-2026-12-27 (drift.py) pass their --mac to place.assemble, which takes the mac program or a
list [program, MAC texts in front] (../nd-source-pilot2-2026-12-26/place.py). all_units.py makes that list from
--build-macros; these scripts have no such option, so without this their listings would not be the text that
all_units.py compared. Here argparse's result gets mac = [mac, FILE...] before the script's main() runs.

--set NAME=V1,V2 replaces a module-level tuple/set of the script before main() (account.py: MACROS, CNV - the
build-file macro names it puts in class 3; with the rebuilt macros only the 5 left out of L07-BUILD-MACROS.MAC are
still written by our mac as one bare word). An empty value gives an empty tuple."""
import argparse
import importlib.util
import os
import sys


def load(path):
    """The script at PATH as a module (its __main__ block not run), with its own folder on sys.path."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(path)))
    spec = importlib.util.spec_from_file_location(os.path.splitext(os.path.basename(path))[0], path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def with_mac_list(files):
    """Make every later ArgumentParser.parse_args() give mac = [mac] + FILES when it has a string mac."""
    orig = argparse.ArgumentParser.parse_args

    def parse_args(self, *a, **k):
        o = orig(self, *a, **k)
        if isinstance(getattr(o, "mac", None), str):
            o.mac = [o.mac] + files
        return o

    argparse.ArgumentParser.parse_args = parse_args


def main():
    files = []
    sets = []
    argv = sys.argv[1:]
    while argv and argv[0] in ("--build-macros", "--set"):
        (files if argv[0] == "--build-macros" else sets).append(argv[1])
        argv = argv[2:]
    script = argv[0]
    with_mac_list([os.path.abspath(f) for f in files])
    m = load(script)
    for s in sets:
        name, _eq, vals = s.partition("=")
        kind = type(getattr(m, name))
        setattr(m, name, kind(v for v in vals.split(",") if v))
    sys.argv = [script] + argv[1:]
    m.main()


if __name__ == "__main__":
    main()
