#!/usr/bin/env python3
"""drift_fit.py - ../nd-source-drift-2026-12-27/drift.py run unchanged, fitted to the current macros.py.

  python3 -I with_macros.py --build-macros FILE drift_fit.py DRIFT-ARGS...

drift.py (commit b37f93069) calls macros.l07_distance(rows, i, values). Commit 882427f96 changed macros.py to
l07_distance(dist, i), with dist = label_distances(rows, values) made once per listing. Here drift's copy of the
macros module gets an adapter with the old signature that calls the new one (dist made once per rows list).
Nothing of drift.py or macros.py is copied."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import with_macros  # noqa: E402

DRIFT = os.path.join(HERE, "..", "nd-source-drift-2026-12-27", "drift.py")


def fit(drift):
    mc = drift.mc
    new = mc.l07_distance
    cache = {}

    def old_signature(rows, i, values):
        key = id(rows)
        if key not in cache:
            cache.clear()
            cache[key] = (rows, mc.label_distances(rows, values))
        return new(cache[key][1], i)

    mc.l07_distance = old_signature


def main():
    d = with_macros.load(DRIFT)
    fit(d)
    sys.argv = [DRIFT] + sys.argv[1:]
    d.main()


if __name__ == "__main__":
    main()
