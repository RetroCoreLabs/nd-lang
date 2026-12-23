# SINTRAN state in the shells: 30B and 27B, and the records (2026-12-01)

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000; "the shell"
is nd100x `--shell` or nd500x `--shell`. No real ND hardware is used. Plan: `src/docs/plan-sintran-state.md` in the sintranx repository.

## 1. 30B GetOwnRTAddress on lane 2

Probe MONRB (`tools/image/nd100-probes/MONRB.MAC`, run with `tools/image/lane2-nd100.sh`): MON 30B
with A 0 and D T X loaded 1111 2222 3333, then 27B with the address 30B gave, then 27B with 0.

    0 023337 000000 000000 000000
    1 N 000000 000116 002222 003333
    000000 001055 000000 001104 000000 000000 042105 000403
    007775 122407 001100 040010 106536 030465 000041 146661
    014567 000401 100016 042312 000000 000000 050260 052525
    052525 052525 052525 052525 052525
    2 N 000000 000116 005555 006666     (the 29 words the same as case 1)

- 30B: A 023337B; D, T and X 0 after the call, whatever they held.

**Correction (2026-12-23).** The D T X 0 above and the "27B with 023337B" case are probe faults. In MONRB,
`STA RTA`, `STD RD`, `STT RT` and `STX RX` after the MON 30 are 128 or more words from their targets; MAC wrapped
the displacement with no diagnostic (PMONRB.PROG: 004210 020200 010200 014200), so the stores missed, the
untouched zeros were printed, and RTA stayed 0, so both 27B calls used 0. Its STD (A and D as a pair) also made
every "D" shown for 27B the A before it (116B, the letter N). Probe MR27 (MONRB with its data in reach and D stored
alone) gives 30B A 023337B with D T X as loaded, and 27B with 023337B and with 0 the same 26 words, D T X as
loaded (lane 2, WSL ~/laneB-keep/qmr27).
- 27B with 023337B and 27B with 0 give the same 26 words.
- The probe cannot tell whether 30B skips: with a skip the store of the result is passed over and
  case 1 runs with 0, which gives the same words. P+1 is taken from the manual's MAC example
  (`MON 30` / `STA RTPRO`).

Probe G30R (`tools/image/nd500-probes/G30R.PLNC`, PLANC-500 G and ND Linker B01 on lane 2,
`tools/image/lane2-probes.sh` with `LANE2_LINK_ALL=1`), two calls:

     1 N      0        23337
     2 N      0        23337

Normal return, ERRCODE 0, RTDescrAddress 023337B, from an ND-500 program as from an ND-100 one.

023337B is BAK01: NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/SYMBOL-2-LIST.SYMB.TXT` line 175,
`BAK01=023337`. BAK01 is the
background RT program of terminal 1, as the manual says: "Background programs get the RT
description address of the RT program which controls the terminal."

## 2. 27B: what the shells can and cannot give

Word 9 of the saved registers was 122362B in MONRA and 122407B in MONRB (two boots); word 3 (a
time) 001266B and 001104B. Words 8..15 were the same in both calls of each run though the
registers at the call differed: SINTRAN III writes the register block when it takes BAK01 off the
CPU, not at a monitor call. The shells never take a program off the CPU, so they never have those
words. The other words are SINTRAN III's own state of BAK01: status and priority bits, the next
start time, the start address 042105B and segments 1 and 3 (SINTRAN code, not the user program),
queue links, active segments, ACTPRI bits, the register block address 050260B. A is the connected
devices (CNCNT not carved) and D 116B (not known why).

So 27B stays a stop by name in ndmonlib 097c039, and the stop names these words. Its ND-100 calling
form (A the list: the address of RTProgram, the buffer; back at P+1) is in the YAML.

## 3. The records and the rerun of the shells

ndmonlib 097c039 holds the state of the monitor calls in three records (`include/ndmon/mon_session.h`):
MonSystem (shared), MonSession (one per user), MonProgram (one per running program). 30B answers
the session terminal's background RT program from MonSystem's table (only BAK01 entered). nd100x
05de5bf fills the program record from the shell's loader; nd500x 3bb682b takes the new ndmonlib.

| Check | Result |
|---|---|
| ndmonlib ctest | 13 of 13 passed (terminal_types skipped, as before: no VTM file given) |
| `gen_mon_calling.py --check`, `generate_mon_status.py --check` | up to date, no mismatches |
| nd100x ctest | 109 of 109 passed |
| nd500x ctest | 65 of 65 passed |
| MAC-1415C on MONQL:MAC (wrapped as section 17 of nd100-compilers-shell-2026-11-30.md, with parity), nd100x shell | 000000 DIAGNOSTICS, MOBJ.BRF 1240 bytes, `cmp` equal with the MOBJ:BRF of the same run on lane 2 (lane2-commands.sh, user LANE2, MAC-1415C:PROG from the Tingo image) |
| PLANC-500 G, `planc500-oracle.sh` on be/AD01 | diagnostics and output equal to the stored `.diag` and `.out`; NRF and listing equal to `oracle-out/AD01` |
| the same, `ND500X_PIN_CLOCK=1`, nd500x with ndmonlib f65f455 against 097c039 | :DOM, NRF, listing, output and diagnostics byte-equal |
| PLANC-500 G on dcl/ADP01 | diagnostics equal to the stored `.diag`; NRF and listing equal to `oracle-out/ADP01` |

The AD01 :DOM of `oracle-out` (2026-11-23) differs from today's in 9 bytes: the two link-lock bytes
(taken from the clock) and seven date bytes (30 against 10, the whole-decade date shift added after
it was made). The pinned old-against-new run above is the check that ndmonlib 097c039 changed
nothing.
