# SINTRAN state: 30B and 27B (2026-12-01)

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000; "the shell"
is nd100x `--shell` or nd500x `--shell`. No real ND hardware is used.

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

