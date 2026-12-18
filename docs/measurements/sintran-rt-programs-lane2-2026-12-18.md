# SINTRAN III's own RT programs: DUMMY and STSIN (MON lane 2, 2026-12-18)

Ronny, 2026-12-18 (plan page question 2): sintranx gets SINTRAN's own RT program names, one at a time, DUMMY
first, each doing what the real one does. XMSG-FIDO-L03 looks up two of them with MON 151B before anything else
(sintranx MON-LOG, 2026-12-18: `DUMMY'` then `STSIN'`), and gave up with `Get_Dummy_RTD, position: 0, error # -1`
when either was missing.

## 1. What lane 2 shows

`tools/image/lane2-commands/RTDUMMY.cmds` (as SYSTEM):

```
LIST-RT-DESCRIPTION DUMMY
ACTIVE     ........  ......  ....  ....  .....  .....  .....  .....
       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY
INITIAL  :      0B      0B           10B   7B   2       0B
ACTUAL   :      0B      0B           10B   7B   2       0B
START ADDRESS:  40441B
ND-100 CPU TIME USED:    0 BASIC TIME UNITS
   P      X      T      A      D      L      S      B
 040442 000000 000000 000000 000000 000000 000000 000000

LIST-RT-DESCRIPTION STSIN
BACKGROUND PROGRAM
PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....
INITIAL  :     27B      5B           11B   7B   2     377B
ACTUAL   :      3B      5B           11B   7B   2       0B
START ADDRESS:   6101B   LAST STARTED:    32 SECS
ND-100 CPU TIME USED:    8 BASIC TIME UNITS
 042022 012117 012117 000004 177777 042012 000241 053622

LIST-RT-DESCRIPTION DMASRV
PASSIVE, INITIAL 131B 0B 1B 1B 2 62B, ACTUAL all 0, START ADDRESS 0B, registers all 0
```

DUMMY is always ACTIVE at priority 0, in the resident part (segments 0 and 0): from its name, start address and
priority it looks like SINTRAN's idle program, but that is NOT VALIDATED. STSIN is a background program.

`tools/image/nd100-probes/RTA151.MAC` (151B for `STSIN'` and `DUMMY'`, run with `tools/image/lane2-nd100.sh`):

```
012117      STSIN   (also the X and T in its LIST-RT-DESCRIPTION)
012071      DUMMY   (as probe MONMC A, moncall-151b-122b-343b-nd100-2026-12-11.md)
```

## 2. Built

ndmonlib 3382175: a list of SINTRAN's own RT programs (`MonSystem.sintran_rt`, DUMMY 012071B and STSIN 012117B)
that 151B looks in. Tests `test_mon_handlers` `test_nd100_151B` (DUMMY and STSIN, failed before). YAML 151B in
NDInsight 29db5605. What 27B, 152B and LIST-RT-DESCRIPTION give for them is not built yet (no word of their
descriptions is kept); DMASRV and the rest are not in the list yet.

## 3. XMSG-FIDO-L03 on sintranx afterwards

It no longer gives up at Get_Dummy_RTD. It sets privileged (XFPRV), opens its ports, names one `*XM-FIDO` with
XSNAM (XRSOK), and then loops in XMSG calls and 104B until ESCAPE, with no stop. The earlier lane-2 run (layout page,
round 6) ended with `Open_Ports, position: 2, error # 16963` (041103B) and `XMFIDO: ABORTS, cannot initialize`.
Why lane 2 failed there is NOT VALIDATED. One guess, to be checked: on lane 2 another program already holds
`*XM-FIDO`, so the XSNAM came back XRDDF. Checking it needs XMSG-FIDO run on lane 2 with a trace of its XMSG calls.
