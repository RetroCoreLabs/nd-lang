# LIST-SEGMENT - show where a segment lies (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2 (SINTRAN III VSX/500 L on nd100x, the base pack), boot 209, as SYSTEM. The
manual test is test 139.

**What it does:** prints, for one segment, its first page, its length, its segment file, its disc address, its
access and its kind. The segment is given by name or by number.

## On real SINTRAN III (boot 209)

After `LOAD-REENTRANT-SEGMENT` made the segments LRSI and LRSJ (see
[LOAD-REENTRANT-SEGMENT](LOAD-REENTRANT-SEGMENT.md)):

```
@LIST-SEGMENT LRSI

FIRST PAGE:       110B LENGTH:          7B
SEGMENT FILE:       0B MASS. ADR:   17763B
WPM RPM FPM
DEMAND REE-SUB OK

@LIST-SEGMENT LRSJ

FIRST PAGE:       110B LENGTH:          7B
SEGMENT FILE:       0B MASS. ADR:   17772B
WPM RPM FPM
DEMAND REE-SUB OK

@
```

Both have first page 110B and length 7B; the second lies 7 pages after the first on the disc (17763B, 17772B).
What `WPM RPM FPM` and `DEMAND REE-SUB` stand for is not read here; NOT VALIDATED.

## In sintranx (build m23)

| Typed | sintranx printed |
|---|---|
| `LIST-SEGMENT LRSI` | `LIST-SEGMENT: not done: LIST-SEGMENT of a segment: SINTRAN's own segment table, not kept here`, `@` |
| `LIST-SEGMENT` | `SEGMENT (NAME OR NUMBER (OCT)): `; RETURN gives `ILLEGAL SEGMENT NUMBER`, `@` |

sintranx stops by name for a segment, because it keeps no SINTRAN segment table (and LOAD-REENTRANT-SEGMENT makes
none). The question with no parameter was not run on real SINTRAN III; NOT VALIDATED. What sintranx should do is
plan question Q127.
