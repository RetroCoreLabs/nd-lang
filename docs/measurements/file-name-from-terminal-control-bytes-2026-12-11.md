# MON 50B with the file name read from the terminal: control bytes and ctrl-A on an empty line (2026-12-11)

Question (sintranx PLAN.md H9, `src/docs/not-implemented-stops.md` in the sintranx repository row 16): what does SINTRAN III do with a control
byte other than RETURN and ctrl-A in a file name that 50B OpenFile reads from the terminal (ND-100 form, X 0),
and with ctrl-A on the empty line? ndmonlib stopped both by name; DITAP and ADVENTURE-RAW reached those stops.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x, a private copy of the base pack ND5000.IMG, no
telnet port; no real ND hardware), logged in as SYSTEM.

## 1. Probe and run

- `tools/image/nd100-probes/MONQZ.MAC`: MONQY.MAC (50B with X 0, D 1, T 0, A the address of `PROG'`) six times
  instead of two. Each case prints `n:`, then the call's result: ` S` (skip) or ` N` (P+1) and A D T X in octal.
- `tools/image/lane2-nd100.sh /tmp/... MONQZ.MAC` with `RUN_KEYS` (each line typed after 3 quiet seconds):
  `PMON\002QZ\r|PMON\010QZ\r|PMON\177QZ\r|\001PMONQZ\r|PMON\030QZ\r|PMON\027QZ\r`.

## 2. What it printed (the raw console bytes, bit 7 off)

    1:PMON\x02QZ\r N 000021 000001 000000 000000
    2:PMON\x08QZ\r N 000021 000001 000000 000000
    3:PMONQZ\r N 000021 000001 000000 000000
    4:\x01PMONQZ\r S 000101 000001 000000 000000
    5:PMON\x18QZ\r N 000021 000001 000000 000000
    6:PMON\x17QZ\r N 000021 000001 000000 000000

| case | typed | result |
|---|---|---|
| 1 | ctrl-B (002B) inside the name | echoed; P+1, A 021B (Illegal character in parameter), D T X kept |
| 2 | BACKSPACE (010B) inside | echoed; P+1, 021B; it did not take back the byte before it |
| 3 | DEL (177B) inside | nothing echoed for it; P+1, 021B |
| 4 | ctrl-A on the empty line, then PMONQZ | ctrl-A echoed as 001B and did nothing; skip, A 101B: PMONQZ:PROG opened |
| 5 | ctrl-X (030B) inside | echoed; P+1, 021B |
| 6 | ctrl-W (027B) inside | echoed; P+1, 021B |

The line was read up to RETURN in every case, as in MONQY.

## 3. Built

ndmonlib 1e22447 (`src/handlers/mon_50B_OpenFile.c`, test `test_mon_handlers`: 2 checks failed before, 0 after):
a control byte in the name gives 021B at P+1 after RETURN; ctrl-A on the empty line does nothing. Still stopped by
name: ctrl-A taking back a control byte (not measured), a name ending in a space, the host's input ending (a
SINTRAN terminal has no end). YAML 50B in both copies (NDInsight 3ad68e69). Pins: nd500x 1e6ceb1, nd100x 8de6795.

Not checked: whether DITAP and ADVENTURE-RAW now get past this call; the echo of DEL in ndmonlib (the echo is the
terminal layer's, ndmonlib BUGS M36).
