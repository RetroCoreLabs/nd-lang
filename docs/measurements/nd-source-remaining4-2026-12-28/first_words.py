#!/usr/bin/env python3
"""first_words.py RESULT.json UNIT GROUP ADDR [N] - the different words all_units.py itself compared in one label
group (the last round's "diffs": address, ours, L07, our MAC text), from the first one at or after ADDR (octal), and
the different word before it. This is the run's parting word as all_units compared it, without assembling again
(drift.py assembles the group itself; the two can disagree)."""
import json
import sys


def group_of(result, unit, gi):
    """The last round's group GI of UNIT in all_units.py's result list."""
    for u in result:
        if u["unit"] == unit:
            return u["rounds"][-1]["groups"][gi]
    raise KeyError(unit)


def main():
    res = json.load(open(sys.argv[1]))
    g = group_of(res, sys.argv[2], int(sys.argv[3]))
    at, n = int(sys.argv[4], 8), int(sys.argv[5]) if len(sys.argv) > 5 else 6
    d = g["diffs"]
    i = 0
    while i < len(d) and int(d[i][0], 8) < at:
        i += 1
    print("%s g%s from %s image %s equal %s/%s" % (sys.argv[2], sys.argv[3], g["from"], g["image"], g["equal"],
                                                  g["compared"]))
    if i > 0:
        print("  before: %s ours %s L07 %s  %s" % tuple(d[i - 1][:4]))
    for row in d[i:i + n]:
        print("  %s ours %s L07 %s  %s" % tuple(row[:4]))


if __name__ == "__main__":
    main()