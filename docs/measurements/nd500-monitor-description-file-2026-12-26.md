# How the ND-500 monitor opens DESCRIPTION-FILE, and old :PSEG/:DSEG/:LINK domains (2026-12-26)

Read-only reading for boots 171 (Ada), 177 (FORTRAN-500 K02) and 182 (COBOL-500 J02).
Sources: the J04 monitor carve in NDInsight (`SINTRAN/ND500/nd-500-mon/`), the ND-500 Loader
Monitor manual ND-60.136.04A, the SINTRAN III Reference Manual ND-60.128.5, and the m18/m19 run logs.

## 1. What is read in the code (validated)

| Fact | Where |
|---|---|
| The monitor holds the name string `DESCRIPTION-FILE'` (with the closing apostrophe) and the type string `DESC`, side by side. | NDInsight `SINTRAN/ND500/nd-500-mon/nd-500-mon-j04.prog`, file words 241334B-241356B (two copies of the name, then `DESC`) |
| A second set: `DESCRIPTION-FILE'`, `DESCRIPTION-FILEW`, then `RX(SYSTEM)RX`. | same file, words 246605B-246620B |
| The error text is `DESCRIPTION FILE ERROR: ` followed by the file name. | same file, word 243534B |
| The open itself is MON 50B in a shared helper. It copies a name, adds `'`, copies a type, adds `'`, and does MON 50B. Only two MON 50B instructions exist in bank 1 (176471B, 177152B). | `nd-500-mon-j04.prog.asm` lines 64848-64905 |
| The monitor never reads segment content. Placing a domain is MON 60B: 055 START-PLACE, 006 ISEGLOAD per segment, 056 END-PLACE. The :PSEG and :DSEG are opened by SINTRAN inside 60B, not by a monitor 50B. | `nd-500-mon/RECOVER-DOMAIN-WORKER-AND-SEGMENT-LOAD-CARVED-2026-08-02.md` section 1-2 |
| The monitor J04 has no :LINK file type in its type tables and never opens a :LINK. | `nd-500-mon/CARVE-ANSWER-FOUR-OPEN-QUESTIONS-2026-08-17.md` Q3 |
| The DESC file entries (192-byte segment entries, domain entries) are read by seek+read on the open file number, not through the RFILE helper. | `nd-500-mon/CARVE-ANSWER-DESC-FIELD-OFFSETS-2026-08-11.md` |

## 2. What the manuals say (documented, not measured)

- A domain name is looked up in the description file of the current user; if not found, in that of
  user SYSTEM. A user name before the domain name is allowed, "with file system syntax"
  (ND-60.136.04A 8.1.1 PLACE-DOMAIN; ND-60.128.5 same text).
- Standard domains are looked up in a table first, before any description file is opened
  (ND-60.136.04A 8.2).
- An old domain is `:PSEG` + `:DSEG` + `:LINK` + an entry in the owner's `DESCRIPTION-FILE:DESC`
  (NDInsight `Developer/Workflow/CONVERT-DOMAIN-PSEG-DSEG-TO-DOM.md` 1.1). Running it needs the
  DESC entry and the :PSEG/:DSEG; per section 1 above the monitor itself never touches :LINK.

## 3. What m18/m19 did

- Ada run (`~/app-keep/sys-a-ins2-m18`, ND-500-MONITOR-20261226-012642-T36-4.LOG #95/#96):
  50B `LINKAGE-LOADER'` type `DOM'` gave 56B, then 50B `DESCRIPTION-FILE'` type `DESC'` gave 56B,
  then 64B printed `DESCRIPTION FILE ERROR: DESCRIPTION-FILE` and the monitor exited. The name sent
  has no user part - this matches the plain string in the monitor (section 1).
- COBOL-500 J02 / COBOL-85 K01 on m19: with the floppy entered, LIST-DOMAINS gave the same
  `DESCRIPTION FILE ERROR`. `ND (vol:FLOPPY-USER)COBOL-85-K01` gave 73B on 50B
  (ND-500-MONITOR-20261226-022331-T36-2.LOG lines 251-276), from ndmonlib's no-pages rule applied to
  a `(DIR:USER)` name (mon_file_table.c about 2741-2758; MON lane low confirmed it on main).
- ndmonlib already models the old format: mon_file_table.c about line 4875 counts
  `DESCRIPTION-FILE:DESC`, then `:PSEG`, then `:DSEG`; mon_60B_N500M.c builds `<domain>:PSEG` and
  `:DSEG` names for placement.

## 4. NOT VALIDATED (open)

- How the monitor builds the name for a user-prefixed domain (`(vol:USER)NAME`): whether it puts the
  prefix in front of `DESCRIPTION-FILE'` before the 50B. The caller of the open helper was not traced.
- What the `DESCRIPTION-FILEW` / `RX(SYSTEM)RX` strings are used for (a write open? the SYSTEM
  fallback?). Not traced.
- Why plain `DESCRIPTION-FILE` gives 56B in sintranx when the floppy is entered, while it works
  without a floppy. Real SINTRAN's answer for the same open is not measured; boots 171 and 182 type
  it on real SINTRAN.
- Whether real SINTRAN answers 56B or something else for the long-form ND on a floppy without
  a :DOM (boot 182).
