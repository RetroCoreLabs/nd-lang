# Lane C, round 4 (2026-12-14): 2-bank start, memory between programs, PLANC-100-C, XROUT, BACKGAMMON

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`,
a private pack copy per run, terminal 1, user SYSTEM unless named). Each run had its own OUT-DIR under
`~/lc4-work/` (WSL), named below; transcripts were read in full. Done by an AI session; no real ND
hardware. The probes are hand-assembled ND-100 words in a :PROG file (header, Bank 1 from byte 512,
Bank 2 from byte 0x20200), each checked with `nd100-dis` before the run; the fill values are 012345B
(written as A by the readers) and 054321B (B), 0 is printed as 0, anything else as ?.

## 1. A 2-bank :PROG starts with PTM 1 (`l2-ptm`)

Probe PTMT: 2-bank, Bank 1 word 2000B = 1, Bank 2 word 2000B = 2; LDX, LDA ,X 0 of 2000B, print,
MON 33B, the same again. Lane 2 printed `22`, nd100x `12`. So status bit 0 (PTM) is 1 at the start of a
2-bank program, and its X-, B- and indirect references go to Bank 2 from the first instruction. The ND-100
rule (ND-06.014 section 2.3.5.2): "The alternative page table is used if the memory reference is not P
relative and status bit 0 (PTM) is 1". Built: nd100x e317fbc (test test_run_end
prog_two_bank_starts_with_ptm failed first).

MON 34B returns to the next word (probe P34, `l2-p34`: printed N), as nd100x does.

## 2. PLANC-100-C: AMBIGUOUS FILE NAME was the PTM start, not the name matching

- `l2-p100c`: lane 2 with PLANC-100-A-I01, -B-I01 and -C on SYSTEM: `PLANC-100-C` prints
  `- ND-100 PLANC COMPILER - JANUARY 20, 1984   VERSION E` and `*`.
- `l2-m50p`, probe M50P: MON 50B of `PLANC-100'` type `PROG'` with T 3 (what sintranx's PLANC-100-C gave)
  answers 057B on lane 2 too. So the name rule is the same; the program does not make that call there.
- nd100x shell trace: the program reads `LDA I -24` at 167613B. Through Bank 1 (PTM 0) that is 3, the path
  goes to the MON 50B. With PTM 1 the word comes from Bank 2 and the path differs. With e317fbc the shell
  prints the same banner and `*` as lane 2.

The change touched 42 of the 170 2-bank :PROG files in the test root, run in the nd100x shell before and
after (`~/lc4-work/cmp2`, outputs `NAME.OLD`, `NAME.NEW`). Of those read, several differ only in times or dump numbers;
not all 42 diffs were read. In these the run now gets further: ADA-INST-DD-A00 (`Initialising.....`), INSTALL-ADA-A00 (reaches 70B
SET-TEMPORARY-FILE), INSTALL-DS-D (copies files), P-BACKUP-25I (`BACKUP-SYSTEM / 25I`, `Ba-sy:`),
PLANC-100-C. UE-INSTALL-C now starts its installation. TLX-SERVICE-B01 differs because the first run
wrote its init file into the shared root.

## 3. Memory a program finds (`l2-mem` .. `l2-mem8`)

Probes: FL1 (1-bank, fills Bank 1 words 2000B-177777B), FL2 (2-bank, fills Bank 2 the same way through
PTM 1), FL0 (fills Bank 1 words 0-1777B, code at 2100B), FL3 (1-bank, MON 33B, then fills 2000B-177777B
through page table 2), RD1 and RD2 (1-bank / 2-bank, print the word at 1000B of every page 1-77B), RD3
(1-bank, MON 33B, then as RD1), PP1/PP2 (words 2000B, 2050B, 2500B, 3777B, 4000B, the code or Bank 2 at
2100B), PZ and PZ33 (words of page 0, without and after MON 33B), DMP (prints 116000B-116100B in octal).

| sequence | lane 2 |
|---|---|
| first program after log-in: RD1, RD2, PP1, PP2, PZ, DMP | all 0 |
| FL1, then RD1 / RD2 | RD1 all A, RD2 all 0 |
| FL2, then RD1 / RD2 | RD1 unchanged, RD2 all B |
| FL1, FL2, then PP1 / PP2 (words of their own pages outside their files) | AAAAA / BBBBB |
| FL0, then PZ | words 0, 50B, 1777B A (100B: ?) |
| LOGOUT, log in again, RD1, RD2 | all 0 |
| FL2, RD3, RD2 | RD3 all 0, RD2 all B |
| FL3, RD3, RD2, DMP | RD3 all B, RD2 all 0, DMP all 054321B |
| DMP33 (1-bank, MON 33B, LDA ,X of its own code) | its own code words |
| FL0, FL1, PZ33 | words 12B, 1777B, 4000B A |

So the memory is kept between the programs of a log-in, in both banks and in the pages a file only
partly fills. A log-in starts with zero memory. The 2-bank area (Bank 2) is apart from Bank 1, and a
1-bank program between two 2-bank programs does not change it. In these probes, a 1-bank program's page
table 2 after MON 33B showed and changed Bank 1. That disagrees with the PED-ENG-J measurement
(`nd100-compilers-shell-2026-11-30.md` section 14), and PED-ENG-J stops with ERRETURN 5B in the nd100x shell
when page table 2 is made equal to page table 1. It is left open as nd100x BUGS.md L1.

Built: nd100x 1c792da. nd100_run_load keeps the memory (cpu_reset_keep_memory), and a Bank 2 is loaded
over the 2-bank area as it was. A 1-bank program's page table 2 is still cleared. Test test_run_end
prog_memory_kept failed first. sintranx still gives each :PROG a new CPU (lane B's
`src/subsys/nd100/nd100.c`), so there the memory is still zero until that is changed.

## 4. XMSG-XROUT-L03 (`l2-xr1`, `l2-xr2`, user LANE2)

- First thing after log-in, `LOAD-BINARY XMSG-XROUT-L03`: `ERROR 00 AT  21661; ILLEGAL MONITOR CALL`, `142`.
- After the S98 order (ACCOUNTS-2183A, DUMPFL-2327A, F32-EXTR-2232B, PED-ENG-J, COS-COSP-VSX-E02,
  COS-FAU-VSX-E03, each started with LOAD-BINARY and ended with ESCAPE): `ERROR 24 AT 116036; PRIVILEGED
  INSTRUCTION`, as in `bpun-start-s98-2026-12-13.md`.

So XROUT's result depends on what the programs before it left in memory. Words 116000B-116100B are 0 for
the first program after a log-in (DMP).

## 5. G7 BACKGAMMON, not finished

- `l2-bg`: BACKGAMMON, PZFILL, BACKGAMMON on lane 2: both runs `BASIC RUN ERROR  AT ADDRESS 124662: ZERO
  OR NEGATIVE MARGIN`.
- `l2-zreg`: after a program that sets X T A D L B to 0 and is stopped with ESCAPE (so the next program
  starts with them, BUGS M99), BACKGAMMON gives the same error. Neither memory below its load range nor
  its start registers is the cause.
- The first program after a log-in finds all memory 0 (section 3), as nd100x gives it.
- In the nd100x shell trace the first monitor call is 11B GetBasicTime (at 157055B, from the statement at
  124662B), answered 0 0 there. That this value causes the error is a GUESS, NOT VALIDATED.
- An address-only `--breakpoint` on lane 2 stops in SINTRAN's own code at boot (167607B, 150005B), so
  the lane-2 trace of the program needs a breakpoint conditioned on the program's page table (DAP). Not
  done this round.
