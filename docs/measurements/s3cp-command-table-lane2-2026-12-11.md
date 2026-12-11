# The doubled records of 3COMT at the @ prompt, lane 2 (2026-12-11)

Why: SINTRAN III's command table 3COMT (L07 carve, NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/cmdtable-L07.generated.md`) holds
STOP-SYSTEM (records 13 and 14), RESTART-SYSTEM (65, 66) and COLD-START (124, 125) twice. ndmonlib kept
each name once, so a shortening of one of them found one command. Does the lookup count both records
(AMBIGUOUS COMMAND), or skip one (PROTECTED COMMAND for a user without the class)?

How: `tools/image/lane2-commands.sh` (SINTRAN III VSX/500 L on nd100x, the base pack ND5000.IMG, a
private copy), logged in as the work user LANE2, which SET-UNAV shows is refused class-2 commands. Run
by Claude for the owner. No real ND hardware was used. Commands typed, one a line, each with RETURN:

```
COLD           AMBIGUOUS COMMAND
STOP-SYS       AMBIGUOUS COMMAND
RESTART-S      AMBIGUOUS COMMAND
COLD-START     PROTECTED COMMAND
STOP-SYSTEM    PROTECTED COMMAND
RESTART-SYSTEM PROTECTED COMMAND
SET-UNAV       PROTECTED COMMAND
```

Each answer was framed as CR LF, the text, CR LF, an empty line, then `@`.

Read: the lookup walks all 256 records; a shortening that fits both records of a doubled command
fits two, AMBIGUOUS COMMAND. The whole name is an exact match, which COMAB returns at once (carve
section 2), so the class check is reached: PROTECTED COMMAND. HELP,,, prints the doubled names twice
(`sintran-commands-2026-11-30.md`), the same table.

Also typed (not used): `UPDAT` asked `MINUTE:`; the next line `WHO` was taken as its answer and gave
ILLEGAL PARAMETER.

Used by: ndmonlib `tools/gen_s3cp_cmdtable.py` (the generated 3COMT, `src/support/mon_s3cp_cmdtable_gen.c`),
the @ prompt lookup in `src/support/mon_command_line.c`, and `test/unit/test_command_line.c` (command_class).
