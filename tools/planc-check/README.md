# planc-check - PLANC checks that run in seconds

Moved here from NDInsight (`SINTRAN/XMSG/tools/`, as of NDInsight commit 2b08aa08) on 2026-12-10,
when NDInsight stopped holding code and scripts. nd-lang's own linter (`src/planc/lint`) may take these
checks over later; until then they are moved as they were.

| File | What it does |
|---|---|
| `planc-lint.py` | Checks PLANC source (and MODE build files) for faults that each cost a compile cycle on a real machine. It runs its own self-test first and stops with exit code 3 if that fails. |
| `nd-listing-check.py` | Reads a compile listing and fails on any real `*** ERROR`, and when the listing stops before the last source line. |
| `fixtures/LINT-BADCASE.PLNC` | A source full of known faults, used to show the linter still finds them. |

## Running

```
python tools/planc-check/planc-lint.py [--ndinsight DIR] [--include-dir DIR] FILE.PLNC ...
python tools/planc-check/nd-listing-check.py LISTING EXPECTED-SOURCE-LINES
```

Exit codes of `planc-lint.py`: 0 clean, 1 problems found, 2 no files given, 3 self-test failed.

## The NDInsight data it reads

Two checks read data that stays in the NDInsight repository:

- the XMP routine-call check reads `Developer/Languages/Application/xmp-api.json`;
- the "do not redeclare a library name" check reads
  `Installation/Software/ND-10609/files/XMP-B02-DEFS.readable.txt`.

Name the root of an NDInsight checkout with `--ndinsight DIR` or the `NDINSIGHT` environment
variable. Without it those two checks are OFF, and the linter prints one line on stderr for each.
Before the move they found the files by a path relative to NDInsight's folders and turned
themselves off silently when the files were not there.

Checked 2026-12-10: run from here with `--ndinsight`, the output on the chat sources (CHATSV,
CHAT, CHATLIB) is identical to the original run in NDInsight.
