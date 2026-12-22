# A program file of no pages started through 70B and 317B, lane 2 (2026-12-22)

MON lane low, for ndmonlib BUGS M42. An empty :PROG is made with CREATE-FILE EMPTYP:PROG,0 and then started from a
program. Run by an AI session on SINTRAN III VSX/500 L on nd100x (lane 2); no real ND hardware. The bytes are from
each run's session log (the transcripts drop CR).

## ND-100 programs (SYSTEM on terminal 1)

`tools/image/lane2-nd100.sh` assembled the probes; `tools/image/lane2-commands.sh` then ran the lines on the pack it
left (`lane2-commands/M2C.cmds` for M2CE).

| Probe | Call | Printed | Return | The next program (PMOZS, 321B function 7) |
|---|---|---|---|---|
| M2CE | 317B 'EMPTYP' | CR LF `NO SUCH PAGE` CR LF | P+1 (the probe printed RN and went on) | 0 0 |
| M70E (M2CE with MON 70) | 70B 'EMPTYP' | CR LF `NO SUCH PAGE` CR LF | P+1, the same | 0 0 |
| typed at @ | `EMPTYP` | CR LF `NO SUCH PAGE` CR LF CR LF, then @ | - | 000022B 000003B 0 (error 22B kept) |

## ND-500 program (LANE2)

`tools/image/lane2-probes.sh` with `LANE2_LINK_ALL=1`, probe `tools/image/nd500-probes/G31E.PLNC`: 70B
`CREATE-FILE EMPTYP:PROG,0` (normal return), prints `BEFORE`, then 317B `'EMPTYP'`.

Printed after `BEFORE`: CR LF `NO SUCH PAGE` CR LF CR LF, then @. The line the probe prints after the call (`AFTER`)
never came: the ND-500 program ended. That differs from the ND-100 side, which came back at P+1.

Not measured: the last error after it, a :PROG with pages from an ND-500 program, a shortened name, SYSTEM's empty
:PROG.

## Built

ndmonlib aae1bfb (ND-100 70B and 317B) and 07fa17f (ND-500 317B).
