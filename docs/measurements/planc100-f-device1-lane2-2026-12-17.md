# PLANC-100 F reads device 1 for T0104, T1501, T1502: shell lane against lane 2 (2026-12-17)

Question (from `cross-compiler-gaps-2026-12-17.md`, section "Emulator / monitor-call faults"): in nd100x `--shell`,
real PLANC-100 F compiling the tutorial programs T0104, T1501 and T1502 stops with
`[STOP] MON 1B: the program waits for input on device 1B and the input has ended` at P=166141B. Why does F read
device 1 for these sources, and what does booted SINTRAN give it?

What was run (AI session, no real ND hardware): `tools/oracle/planc100-oracle.sh --batch` with the three sources,
`ORACLE_NO_RUN=1`, `ORACLE_TIMEOUT=60`, its own work folder, three times:

| run | lane | include folder (`ORACLE_INCLUDE`) |
|---|---|---|
| boot-noinc | SINTRAN only (`ORACLE_SHELL=0`, booted SINTRAN on nd100x, the script's default pack) | none |
| boot-inc | SINTRAN only | `tests/tutorial/ch15` (holds `T15INC1.SYMB`, MANIFEST line 21) |
| shell-inc | shell lane, falls back to SINTRAN (`ORACLE_SHELL=1`) | `tests/tutorial/ch15` |

## Output (compile.log, `$` = line end)

T0104, the same on every lane that reached it (boot-noinc, boot-inc, and the SINTRAN fallback of shell-inc):

```
*COMPILE T0104:PLNC,"T0104:LIST","T0104"$
      3/MAIN  *** ERROR   - INISTACK INVOCATION MISSING$
      4/MAIN  *** ERROR   - INISTACK INVOCATION MISSING$
      5/MAIN  *** ERROR   - MISPLACED STATEMENT "ENDMODULE"$
*EXIT$
ILLEGAL MODULE TERMINATION$
*
```

summary.txt on SINTRAN: `compile: failed (the compiler did not come back in 60 s, see compile.log)`. The shell lane
stopped at the MON 1B (shell-fallback.tsv: `T0104 compile T0104 1 INBT [STOP] MON 1B ... at P=166141: A=000001
D=000047 T=000000 X=000240 B=000426 L=000030`).

T1501 and T1502 without the include folder (boot-noinc):

```
*COMPILE T1501:PLNC,"T1501:LIST","T1501"$
$
NO SUCH FILE NAME$
*EXIT$
ILLEGAL MODULE TERMINATION$
*
```

T1501 and T1502 with the include folder, on SINTRAN (boot-inc) **and on the shell lane (shell-inc, no fallback)**:
`17 LINES COMPILED. 0 DIAGNOSTICS.` (T1501) and `13 (6)/MAIN *** ERROR - ILLEGAL OPERAND FOR STORE OPERATOR
"NOSUCHNAME"`, `16 LINES COMPILED. 1 DIAGNOSTICS.` (T1502), then `*EXIT` and `@`. These are the tutorial's own
`.diag` files.

## What it means

- F reads device 1 because it does not finish: when the module is not closed properly (T0104's errors, or a
  `$INCLUDE` file it cannot open), `EXIT` answers `ILLEGAL MODULE TERMINATION` and F prompts `*` again and
  reads the terminal for its next command. **Booted SINTRAN does exactly the same**: it waits there, and the oracle
  gives up after the timeout. SINTRAN does not "compile" these; it writes the listing and the diagnostics before
  the hang, and the oracle keeps those files. The shell lane stops at the same read, because its typed input has
  ended. ndmonlib stops by name there, which is its rule. So the shell lane and lane 2 agree; this is not a
  monitor-call fault.
- T1501 and T1502 fell back only because their include file was missing. With `ORACLE_INCLUDE=tests/tutorial/ch15`
  the shell lane compiles both, with the expected diagnostics. GUESS, NOT VALIDATED: the cross-compiler run gave
  no include folder for these two (its command line was not found in this round).
- T0104 fails in F by design (the tutorial's `.diag` shows the three errors). It will always leave F waiting at
  `*`, on both lanes.

## What is needed

- ndmonlib: nothing.
- The oracle (`tools/oracle/planc100-oracle.sh` / `shell100.py`), not this lane's job: (1) pass
  `ORACLE_INCLUDE=tests/tutorial/ch15` (or whatever folder the MANIFEST names) for the tutorial; (2) after a
  compile that ends in `ILLEGAL MODULE TERMINATION`, treat "F waits at `*`" as the result on both lanes. The shell
  lane could keep the files written before the stop, as the SINTRAN lane does, instead of falling back.

## NOT VALIDATED

- What F does with more input at that `*` (another `EXIT`, or an ESCAPE): not typed in this round.
- That P=166141B is F's command-read routine: not read in F's code.
