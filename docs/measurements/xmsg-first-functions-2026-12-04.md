# MON 200B XMSG: the first functions, measured on lane 2 (2026-12-04)

The functions NOTIS-DS-NO-D04 calls first, measured on lane 2 (nd100x running SINTRAN III K with
XMSG 210373M started), with the probes in `tools/image/nd100-probes/` run by
`tools/image/lane2-nd100.sh`. Every probe prints, per case, the case letter, `N` (the call returned
at P+1) or `S` (it skipped), then A D T X after the call, in octal. Function numbers are from
XMSG-VALUES-L.SYMB (in decimal there). ndmonlib's 200B door and its YAML
(`metadata/calls/200B_XMSGFunction.yaml`) are built from these results.

Every call returned at P+1; the status is in T (1 = done, negative = an XE error).

## MONXA: one of each

| Case | Call (T, registers in) | A | D | T | X |
|---|---|---|---|---|---|
| A | XFDUM (0), all 0 (NOTIS-DS's registers) | 010214 | 006707 | 1 | 1 |
| B | XFDUM, A=1111 D=2222 X=3333 | 010214 | 006707 | 1 | 1 |
| C | XFOPN (12B) | 7 | | 1 | |
| D | XFOPN again | 10 | | 1 | |
| E | XFP2M (27B), A=7 | 144 | 001666 | 1 | |
| F | XFP2M, A=0 | | | -22 | |
| G | XFCLS (13B), A=10B | | | 1 | |
| H | XFCLS 10B again | | | -22 | |
| I | XFGET (2), A=144B | 161610 | | 1 | |
| J | XFSND (14B) to port 7, the magic number of E | 1 | 001666 | 1 | 7 |
| K | XFRCV (15B), A=7 | 021666 | 161610 | 1 | 0 |
| L | XFREL (3), A=0 | | | -6 (XEIBP) | |
| M | XFDCT (1) | 0 | | 1 | |

## MONXB: message ids

- XFGET with NOTIS-DS's own registers (A=2000B, D=070672B, X=063170B): A=161610B, D and X as loaded.
- Each XFGET after it gives the next id, 3 words on: 161613B, 161616B, 161621B.
- An id given back with XFREL is the next one XFGET gives.
- XFGET 4705B: T=177753B (XEILM, -21), A as loaded. XFGET 4704B works.
- XFREL with A=0: T=177772B (XEIBP, -6).

## MONXC: port numbers

| Case | Call | A | D | X |
|---|---|---|---|---|
| A | XFOPN with A=161610B D=070672B X=063170B | 7 | 070672 | 063170 |
| B, C | XFOPN, XFOPN | 10, 11 | | |
| D | XFCLS 10B (the port of B) | 10 | | |
| E | XFOPN | 10 | | |
| F | XFCLS 7 (the port of A) | 7 | | |
| G | XFCLS 10B (the port of E) | 10 | | |
| H | XFOPN | 10 | | |
| I | XFP2M 10B | 144 | 002050 | |
| J | XFP2M 11B | 144 | 002362 | |

T was 1 in every case. XFCLS leaves A as loaded. So XFOPN gives the port closed last, not the lowest free one. On a fresh program the first was 7:
ports 1 to 6 were taken on lane 2. XMSG-COMMAND's LIST-PORTS and LIST-TASKS answer "Command not
recognised" in this XMSG version, so which programs hold them was not seen.

## MONXD: writing into a message and reading it back

The message is the one from XFGET 2000B (A=161610B). The buffer holds 96 letters.

| Case | Call | A | D | T | X |
|---|---|---|---|---|---|
| A | XFGET 2000B | 161610 | 0 | 1 | 0 |
| B | XFWRI (7) 132B bytes at 0 | 000335 | 000132 | 1 | 0 |
| C | XFWRI 3 bytes at -1 | 000335 | 3 | 1 | 177777 |
| D | XFWRI 2 bytes at 135B | 000335 | 2 | 1 | 000135 |
| E | XFMST (11B) | 0 | 0 | 1 | 000140 |
| F | XFREA (6) 144B bytes at 0 | 000421 | 000140 | 1 | 0 |
| G | XFRHD (4) | 040502 | 041504 | 1 | 042506 |
| H | XFWRI with XFRES (10007B), 2 bytes at -1 | 000335 | 2 | 1 | 177777 |
| I | XFMST | 0 | 0 | 1 | 000010 |
| J | XFREL | 161610 | 0 | 1 | 0 |
| K | XFWRI 2 bytes at 0, no message | 000335 | 2 | 177765 (XENDM) | 0 |
| L | XFDCT | 0 | 0 | 1 | 0 |

The words read back by case F (words 0, 1, 55B, 56B, 57B): 040502 041504 040502 041400 040502.
Word 56B is bytes 134B-135B: byte 134B is `C`, byte 135B is 0, so the 2 bytes at the odd
displacement 135B went to 136B. The length after D is 140B (96).

What follows from it:

- XFWRI returns the bytes written in D, and leaves A and X as loaded.
- X = -1 writes at the current displacement, not at the end of the message: after XFRHD (case G),
  the XFWRI with -1 wrote 2 bytes and the length became 10B, so the write went to byte 6.
- XFRES empties the message first (case H: length 10B, not 140B).
- XFRHD gives bytes 0 to 5 in A, D and X.
- XFMST of the program's own XFGET message: A 0, D 0, X its length.

## NOTIS-DS-NO-D04 after these

With these functions in ndmonlib, sintranx's MON-LOG of NOTIS-DS-NO-D04 shows calls 21 to 24
(XFDUM, XFGET 2000B, XFOPN, XFWRI 132B bytes at 0) done. Call 25 is XFSND with option bits
(T=023014B, A=0, D=132B, X=1): not measured yet, and it stops there by name.
