# MON 64B WarningMessage and 65B ErrorMessage for codes above 377B (2026-12-11)

Question (sintranx PLAN.md H11): what SINTRAN III prints for an error code above 377B. 64B and 65B share one
worker (ERMSG 16714B / QERMS 16716B in the L07 carve, `mon-analysis/65B-ErrorMessage`), so 64B, which comes
back, can show many codes in one program. 65B with 127252B was measured before
(`moncall-65b-127252b-nd100-2026-12-11.md`: an empty text, the program ended).

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x, private copies of the base pack ND5000.IMG;
no real ND hardware), logged in as SYSTEM, `tools/image/lane2-nd100.sh`, one boot per probe:

- `tools/image/nd100-probes/MONRF.MAC`: 400B, 500B, ... 177700B (steps of 100B), then every code 7600B to 7777B.
  Ran to the end.
- `tools/image/nd100-probes/MONRG.MAC`: every code from 400B upwards. SINTRAN stopped it at 1101B.

Each code prints `E<code>:`, then what 64B printed, then `|`. 64B printed CR LF, the text, CR LF in every case.

## Results

The texts, as printed (trailing blanks kept), are in ndmonlib `metadata/sintran_error_texts_high.txt`: 1463
codes. Codes run on both boots (400B to 1100B in steps of 100B) gave the same text. Some rows:

| code | text |
|---|---|
| 400B-777B | (empty) |
| 1000B | `ND-500(0) error:      ND-500(0) open file table is full` |
| 1060B | `ND-500(0) error:      No such process` |
| 1065B-1077B | `ND-500(0) error:      Unknown` |
| 1100B | `ND-500(0) error:      ` (nothing after the blanks) |
| 2200B | `Microprogram error:   Memory error (Hardware fault)` |
| 3200B | `NOT ALLOWED NOW` |
| 7600B-7604B | `ND-500(0) trap:       ` |
| 7605B | `ND-500(0) trap:       Zero` |
| 7644B | `ND-500(0) trap:       Protect violation` (as G65E gave through 65B from the ND-500) |
| 101400B | `Octobus error:        Unknown` |
| 150700B | `ND-500(0) error:      Illegal in a SINTRAN-only system` |
| 127200B, 177700B | (empty) |

At 1101B MONRG printed `ND-500(0) error:      ` and then SINTRAN ended the program:

    ERROR 14 AT  60405; OUTSIDE SEGMENT BOUNDS
    PAGE NO.:    1167

with the error-device report `ERROR * 15B:16B ... BAK01.60405B / SINTRAN III Runtime System / Outside segment
bounds / Page number...........1167B`. So SINTRAN's lookup reads past its tables for some codes; what a code
not run gives cannot be told from its neighbours.

## Built

ndmonlib 8dc10bb (NDInsight 87be0971, nd500x 136639d, nd100x 374397f): 64B and 65B print the measured text for
every code in the data file; a code not in it stops by name (ndmonlib BUGS M47). Before, 64B printed an empty
text for every code above 377B, which was wrong for 1000B and others.
