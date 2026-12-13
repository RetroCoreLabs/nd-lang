# S85 command lines at the @ prompt, and a 70B probe that printed nothing, lane 2 (2026-12-13)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), `tools/image/lane2-commands.sh` with
`ND_WORK_USER=SYSTEM`, the lines below typed at `@` as SYSTEM on terminal 1, fresh copy of the base pack.
Run by an AI session; no real ND hardware.

Why: the sintranx B2 sweep (sintranx BUGS S85) stopped programs that give these lines through 70B. These rows
are what the **@ prompt** does. They are **not** the 70B answer: the 70B probe (section 2) printed nothing,
so nothing below was built.

## 1. At the @ prompt

```
TER-MOD N N N N                                    -> @ (nothing printed)
TER-MOD N N N                                      -> @ (nothing printed)
CREATE-FILE XMSG-IN-L:OUTP 0                       -> @ (nothing printed; LIST-FILES then shows XMSG-IN-L:OUTP;1)
CREATE-FILE XMSG-IN-L:OUTP 0  (again)              -> FILE ALREADY EXISTS
SET-TEMPORARY-FILE (SYSTEM)TEMP-FILE-36D:TEMP      -> NO SUCH FILE NAME
SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-36D:TEMP"    -> @ (nothing printed; LIST-FILES then shows TEMP-FILE-36D:TEMP;1)
```

Seen: a space separates the TERMINAL-MODE answers as a comma does, and a fourth answer gave no message
(at the @ prompt); a `-` in a CREATE-FILE name is taken; SET-TEMPORARY-FILE takes a new name in quotes and
makes the file. Whether 70B from a program gives the same is NOT measured.

## 2. Probe MOYA (70B, the MONNC call form)

`tools/image/nd100-probes/MOYA.MAC`, built with `lane2-nd100.sh` (FMAC-1408D 0 diagnostics, BRF-LINKER-C01).
Three runs (cases in two orders, and once with N lines typed during the run): PMOYA printed nothing at all,
not even the first case header that comes before the first 70B; after 60 s and 120 s ESCAPE gave
`USER BREAK AT 2176B`, outside the program (BRF-LINKER: `FREE: P 000455-177777`). With N lines typed, the
first N ended at `@` with AMBIGUOUS COMMAND. The cause is not found. Not yet compared: MONNC itself on
today's pack; the MAC listing of MOYA.
