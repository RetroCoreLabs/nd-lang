# The rows that print nothing, stop on a file, or give END OF FILE at load, against lane 2 (2026-12-23)

Silent-rows lane (lane 7). Round 55 of the test system (`~/ts55-work`, `res-r55-1.json` and `res-r55-2.json`,
sorted with the runner's own rule, `scripts/runner.py` `kind_of`) against what lane 2 prints for the same
program, started the same way. Lane 2 = SINTRAN III VSX/500 L on nd100x. Run and read by an AI session; no real ND
hardware.

Buckets: "prints nothing" 86 rows, "stops on a file" 26 rows, "END OF FILE at load" 17 rows.

Marks:
- **SAME**: lane 2 prints the same on the user's terminal (for "prints nothing": nothing either).
- **SAME, address**: the same, but a USER BREAK address differs. Lane 2's own runs give different break addresses.
- **DIFFERS**: lane 2 prints something else; the first differing call is named and the row is sent on.
- **set-up**: the difference comes from what the test root holds, not from a MON rule.

"SAME" says the printed text matches. It does not say every call underneath was compared. The ESCAPE answers in
the 34B/33B/27B/323B loop rows differ in places; that is already open as BUGS M129, not counted here.

## Result

| Bucket | Rows | SAME | DIFFERS | set-up only |
|---|---|---|---|---|
| prints nothing | 86 | 86 | 0 | 0 |
| stops on a file | 26 | 20 | 2 (already sent on) | 4 |
| END OF FILE at load | 17 | 17 | 0 | 0 |

No new first-differing MON call came out of these 129 rows. Nothing new was routed to the MON lanes.

Round 54 against round 55: the text before HELP is the same in all three buckets, except PICDISP-02, whose first line
lost a dot after the `+` (control bytes taken out; a damaged line on both rounds, not compared on lane 2, NOT
VALIDATED). So the round-54 comparison page holds for round 55.

## Prints nothing (86 rows)

Where lane 2's text comes from:

| Rows | Lane 2 | Source |
|---|---|---|
| PICDISP-04, CC-COM-100, FMAC-1920C, DB-SEGMENT-D:BPUN, DB-GRAFS:BPUN, FILE-EXTRACT, INST-BG-500-C02, INSTALL-TLX-B01, DS-BSSEG-D04:BPUN, DS-DSSEG-D04:BPUN, DS-SUBSTITUTE, WERRA-TEXT-PROC, BG-RAST-C04, MAKEDRL-F02, Z, XBU0001R, UE-RENAME-A01, UEER-RENAME-D00, UE-RUN-NO-B02, UE-MEMAIN-NO-B01, UE-PMAN-NO-B00, UE-FUNC-NO-B01, UE-LOGIN-NO-B00, TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C (25) | nothing on the user's terminal (SAME or SAME, address) | [round54-vs-lane2-2026-12-23.md](round54-vs-lane2-2026-12-23.md) |
| The 34B/33B/27B/323B loop rows: BA-SEG1-D04, BG-PR1/2/3-EN-C04, BG-UI1/2-EN-C04, DRAW1/2/3-B04, DS-SEG1/2-D04, ID-UTIL-B04N, IR-DB/EDIT/SERO/START-SW-G03, NCALC-S2-SW-D03, TF-UTIL-N09, WP-CMD/EDITOR/IO/RES/SPOL-N09, OEB-FIRE2-EN-A00, OEC-EDIT-A00, OES-NEXT-A00, OR-ADUTILITY/COMMAND/DISPLAY/EDITOR/INVEDIT/JULIE/UTILITY-C00, OWS-MAIN/UTIL-B00, PG-BATCH-2/3, PG-EDITOR, PG-JULIE, PG-PAGINATE, PG-UTILITY (-K66), SSY-PSHA/SECO-A05, TLX-RP1-B00, UE-MEUTIL-C03, UE-MEUTIL-NO-B01, UE-PMAN-EXT-C03, FILE-MAN-PRI-B00, FM-SIN-NO-C00, PLANC-100-B-I01 (50) | nothing on the user's terminal. The loop itself was traced on lane 2 only for OEC-EDIT-A00 (27B at 45B, 323B at 303B, then on to 34B/33B) and WP-SPOL-N09 (the same 34B/33B/27B/323B loop, about 10000 rounds in 40 s, laneB `segfil1c`); for the others only the screen was compared | lane-c-round13/14/15 pages, `~/p12-evidence/lane2-silent-compare.tsv`, the plan's M129 row |
| ACCRT-F00:BPUN, COS-FA-SERV-E04, FTP-SERVER-C07, X25-CLEAR-C00, XMSG-KERNEL-L03:BPUN (5) | nothing on the user's terminal | [lane-c-round13-2026-12-14.md](lane-c-round13-2026-12-14.md) |
| TCCOM, TELNET-SERV-B05, XMSG-FIDO-L03, NFS-FSTAD-A00 (4) | nothing on the user's terminal; text on device 2 (the console) | lane-c-round13 |
| VISI-SERVER-A05 (1) | nothing in 60 s; ESCAPE `USER BREAK AT 75276B` | [200b-xmsg-rows-lane2-2026-12-17.md](200b-xmsg-rows-lane2-2026-12-17.md) |
| COS-XFTRA-E02 (UTILITY) (1) | nothing in 60 s, HELP not echoed, ESCAPE `USER BREAK AT 57163B` (sintranx: 57162B) | new lane-2 run, this page: WSL `~/silent-lane/R-COS-XFTRA-E02-c` (typed on the console, logged in as UTILITY, not on terminal 2 as the runner does) |

### Text on device 2

Five rows print on device 2 (SINTRAN's console) on lane 2: TCCOM, TELNET-SERV-B05, XMSG-FIDO-L03, NFS-FSTAD-A00 and
XBU0001R. Read in round 55's MON logs: sintranx also sends their text through 2B OutByte with T=2 (XMSG-FIDO-L03
`...cannot initialize.`, NFS-FSTAD-A00 `...unknown port name`, XBU0001R `...status=21`, TELNET-SERV-B05 and TCCOM
lines of their own). XMSG-FIDO-L03 gets there earlier than lane 2, at 151B (plan question 2). Whether the text
reaches sintranx's terminal 1: the round-56 "term1" field is empty for all of the first 90 rows, these included.
NOT VALIDATED which of the two it is (the text does not reach terminal 1, or the field is not filled); sent to the
core lane.

## Stops on a file (26 rows)

From [round54-vs-lane2-2026-12-23.md](round54-vs-lane2-2026-12-23.md); round 55's text is the same.

- SAME (most also set-up, both sides miss the same file): ACC-S-32-203900A, ACC-S-48-203899B, DATABASE-GENERAT,
  IDB-SIMULATOR, IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02, MELD-LINKER, NORA-FRANZ-LINK (the 120B error 132B not
  compared), NORA-LINKER, PICASSO-LINKER, PICDISP-01/02/03/05/06/11/12/22, STAR-TREK (20).
- set-up only: PICDISP-07, -08, -09 (the root holds their TAG-NAMES files under user RT); UE-MEMAIN-C03 (its NDPF
  file is not in the root). Already sent to the core lane.
- DIFFERS: INSTALL-DS-D (`NO SUCH PAGE`, 317B/321B) and UE-RUN-C03 (317B error text, BUGS M192). Already sent to the
  MON lane high (200B and up).

## END OF FILE at load (17 rows)

All 17 SAME: lane 2 also prints `END OF FILE` and goes back to @ (application lane, `~/app-l2/bp53`, written in
the plan by nd-lang 52e609af4): ENCOS-SER-B0..B3-B01, ENCOSE0-DUMP, XDA0002 (UTILITY); TCP-SER-B0..B3-D02 (TCP-IP);
FS, CONFIGURATIO-C08 (RONNY); DMAC-1915G, INSTRUCTION-B, MEMTOF-2326A, RTC (BPUN-FILES); RONNY (SYSTEM).

## Round 56

Round 56 (`~/ts56-work`) was still running when this was written. In its first 90 rows, no row in these three
buckets changed its kind or its text before HELP against round 55.
