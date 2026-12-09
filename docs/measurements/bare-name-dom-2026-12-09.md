# A program name with no type and :DOM files at the @ prompt (lane 2, 2026-12-09)

Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (an ND-500 system; no real ND
hardware). One run by Claude on a private copy of the pack, `tools/image/lane2-commands.sh` with
`tools/image/lane2-commands/DOMF1.cmds`, user LANE2, clock 16 December 1988.

Question: does a bare name typed at the @ prompt find NAME:DOM on an ND-500 system, and in what order
against :PROG and :BPUN?

## Files

Made as LANE2 with COPY-FILE (each answered `@` only); LIST-FILES ,TERMINAL then showed:

```
FILE 0 : (PACK-ONE:LANE2)KEYD:DOM;1      copy of (SYSTEM)HELLO:DOM
FILE 1 : (PACK-ONE:LANE2)ZB:PROG;1       copy of (SYSTEM)FMAC-1408D:PROG
FILE 2 : (PACK-ONE:LANE2)ZB:DOM;1        copy of (SYSTEM)HELLO:DOM
FILE 3 : (PACK-ONE:LANE2)ZC:BPUN;1       copy of (SYSTEM)DMAC-1915G:BPUN
FILE 4 : (PACK-ONE:LANE2)ZC:DOM;1        copy of (SYSTEM)HELLO:DOM
FILE 5 : (PACK-ONE:LANE2)QWDOMA:DOM;1    copy of (SYSTEM)HELLO:DOM
FILE 6 : (PACK-ONE:LANE2)WHO:DOM;1       copy of (SYSTEM)HELLO:DOM
```

SYSTEM has HELLO:DOM and PHELLO:DOM and no other HELLO or PHELLO program file.

## What was typed and what SINTRAN III printed

| Typed | Case | Printed |
|---|---|---|
| `HELLO` | :DOM only in SYSTEM | `"HELLO"`, `NO SUCH FILE NAME`, empty line |
| `PHELLO` | :DOM only in SYSTEM | `"PHELLO"`, `NO SUCH FILE NAME`, empty line |
| `KEYD` | :DOM only in the own folder | `"KEYD"`, `NO SUCH FILE NAME`, empty line |
| `KEYD:DOM` | the same with its type | empty line, `NO SUCH PAGE`, empty line |
| `QWD` | shortened name of QWDOMA:DOM | `"QWD"`, `NO SUCH FILE NAME`, empty line |
| `ZB` | ZB:PROG and ZB:DOM | ran ZB:PROG (`- MACF -`, `IMAGE-FILE :`), left with ESCAPE: `USER BREAK AT  160066B` |
| `ZC` | ZC:BPUN and ZC:DOM | `"ZC"`, `NO SUCH FILE NAME`, empty line |
| `WHO` | WHO:DOM there, WHO a short form of WHO-IS-ON | the WHO-IS-ON list (`===>      1  LANE2`, `670  SYSTEM`) |
| `ND KEYD` | control | `HELLO from C!`, `program HELLO terminated`, times: the :DOM is good |

## Result

On this ND-500 system a name with no type **never** finds a :DOM: not in SYSTEM, not in the own
folder, not shortened. With a :PROG of the same name the :PROG runs. A :DOM runs through the ND-500
monitor (`ND KEYD`). A command's short form stays the command. Typed with its type, a :DOM is loaded
as an ND-100 program and refused with NO SUCH PAGE.

New beside the question: `ZC` with ZC:BPUN (and ZC:DOM) gave NO SUCH FILE NAME, so a :BPUN is not
found without its type either (before this run it was "not measured", and ndmonlib stops by name).

This confirms section 3 of `sintran-commands-2026-12-02.md` (HELLO and PHELLO gave NO SUCH FILE
NAME) and widens it to the own folder, a shortened name and a :PROG or :BPUN of the same name.
Finding a :DOM by its bare name in sintranx is therefore the owner's extension, not SINTRAN III's
behaviour (ndmonlib 4853570, `mon_file_set_program_dom`, off unless the host turns it on).
