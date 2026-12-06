# LIST-RT-DESCRIPTION of started RT programs - lane 2, run RTL7 (2026-12-06)

Lane 2: SINTRAN III VSX/500 L on nd100x, console logged in as SYSTEM, run with
`tools/image/lane2-commands.sh` and `tools/image/lane2-commands/RTL7.cmds`. No real ND hardware. Run by
Claude for the owner. Files: REGSA:BRF and LOOPA:BRF (sintranx `src/tests/data`, assembled on lane 2 by
FMAC-1408D). REGSA on segment 135 priority 50 (ends at once with MON 0); LOOPA (prints L, loops for
ever) on segment 136 priority 1. Pauses between the LIST-RT-DESCRIPTION lines are waits for a text that
never comes (1, 2, 4, 8, 15, 30, 45, 60, 90, 120, 180, 300 s; the emulated clock does not run at the
host's pace, so the SECS shown are SINTRAN's own).

Read so far (not yet built; ndmonlib BUGS M74):

- LAST STARTED is printed in SECS from 3 SECS up to 53 SECS, then as `N MINS   S SECS`
  (`1 MINS   27 SECS` ... `15 MINS    6 SECS`). RTL3 showed `22 BASIC TIME UNITS` right after a start,
  so the change from units to seconds lies below 3 SECS; where exactly is not measured.
- A program that runs (LOOPA, priority 1) shows the state line `ACTIVE     ........` and
  `ND-100 CPU TIME USED:    3 SECS` (CPU time also switches to SECS).
- After ABORT LOOPA: see the raw text below.

Not settled by this run: the exact boundary of BASIC TIME UNITS vs SECS, HOURS, and the CPU-time
boundary.

## Raw console text (transcript, from RT REGSA on)

```
[typed: RT REGSA]
RT REGSA

@000000 000000 000000 000000 000000 000000

[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     3 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 1 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     8 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 2 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:    14 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 4 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:    22 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 8 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:    34 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 15 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:    53 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 30 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     1 MINS   27 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 45 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     2 MINS   16 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 60 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     3 MINS   20 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 90 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     4 MINS   54 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 120 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:     6 MINS   58 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 180 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:    10 MINS    2 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: ]
[no 'NEVERMATCH' within 300 s after: ]


@
[typed: LIST-RT-DESCRIPTION REGSA]
LIST-RT-DESCRIPTION REGSA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    135B      0B            1B   1B   2      50B
ACTUAL   :    135B      0B            1B   1B   2      50B

START ADDRESS:      0B   LAST STARTED:    15 MINS    6 SECS
ND-100 CPU TIME USED:    0 BASIC TIME UNITS

   P      X      T      A      D      L      S      B      
 000045 000011 000022 000044 000033 000064 000000 000055


@
[typed: RT-LOADER]
RT-LOADER


REAL TIME LOADER,  SINTRAN III VSX - L

*
[typed: NEW-SEGMENT 136,2,,,]
NEW-SEGMENT 136,2,,,
*
[typed: DECLARE-PROGRAM LOOPA]
DECLARE-PROGRAM LOOPA
RT-DESCRIPTION ADDRESS: 
[typed: ]

*
[typed: LOAD LOOPA,136,]
LOAD LOOPA,136,
*
[typed: END-LOAD]
END-LOAD
*
[typed: CHANGE-RT-DESCRIPTION]
CHANGE-RT-DESCRIPTION
RT-PROGRAM: 
[typed: LOOPA]
LOOPA
PRIORITY: 
[typed: 1]
1
SEGMENT ONE: 
[typed: 136]
136
SEGMENT TWO: 
[typed: ]

START ADDRESS: 
[typed: ]

RING: 
[typed: 2]
2
INITIAL PAGE TABLE: 
[typed: ]

ALTERNATIVE PAGE TABLE: 
[typed: ]

*
[typed: EXIT-LOADER]
EXIT-LOADER

@
[typed: RT LOOPA]
RT LOOPA

@L
[typed: LIST-RT-DESCRIPTION LOOPA]
LIST-RT-DESCRIPTION LOOPA

ACTIVE     ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    136B      0B            1B   1B   2       1B
ACTUAL   :    136B      0B            1B   1B   2       1B

START ADDRESS:      0B   LAST STARTED:     3 SECS
ND-100 CPU TIME USED:    3 SECS

   P      X      T      A      D      L      S      B      
 000004 000000 000001 000114 000000 000000 000000 000000


@
[typed: ]
[no 'NEVERMATCH' within 3 s after: ]


@
[typed: LIST-RT-DESCRIPTION LOOPA]
LIST-RT-DESCRIPTION LOOPA

ACTIVE     ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    136B      0B            1B   1B   2       1B
ACTUAL   :    136B      0B            1B   1B   2       1B

START ADDRESS:      0B   LAST STARTED:    10 SECS
ND-100 CPU TIME USED:    9 SECS

   P      X      T      A      D      L      S      B      
 000004 000000 000001 000114 000000 000000 000000 000000


@
[typed: ]
[no 'NEVERMATCH' within 10 s after: ]


@
[typed: LIST-RT-DESCRIPTION LOOPA]
LIST-RT-DESCRIPTION LOOPA

ACTIVE     ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    136B      0B            1B   1B   2       1B
ACTUAL   :    136B      0B            1B   1B   2       1B

START ADDRESS:      0B   LAST STARTED:    23 SECS
ND-100 CPU TIME USED:   23 SECS

   P      X      T      A      D      L      S      B      
 000004 000000 000001 000114 000000 000000 000000 000000


@
[typed: ABORT LOOPA]
ABORT LOOPA

@
[typed: LIST-RT-DESCRIPTION LOOPA]
LIST-RT-DESCRIPTION LOOPA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    136B      0B            1B   1B   2       1B
ACTUAL   :    136B      0B            1B   1B   2       1B

START ADDRESS:      0B   LAST STARTED:    27 SECS
ND-100 CPU TIME USED:   25 SECS

   P      X      T      A      D      L      S      B      
 000004 000000 000001 000114 000000 000000 000000 000000


@
[typed: ]
[no 'NEVERMATCH' within 5 s after: ]


@
[typed: LIST-RT-DESCRIPTION LOOPA]
LIST-RT-DESCRIPTION LOOPA

PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....

       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY 
INITIAL  :    136B      0B            1B   1B   2       1B
ACTUAL   :    136B      0B            1B   1B   2       1B

START ADDRESS:      0B   LAST STARTED:    37 SECS
ND-100 CPU TIME USED:   25 SECS

   P      X      T      A      D      L      S      B      
 000004 000000 000001 000114 000000 000000 000000 000000


@


```
