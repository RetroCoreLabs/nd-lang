# MON 164B SaveSegment as DMAC-1915E gives it at )9TSS (lane 2, 2026-12-22)

MON lane low. Why: on sintranx, DMAC-1915E stops at `)9TSS` on ND-100 MON 164B (ndmonlib BUGS M181).

## How it was run

`tools/image/lane2-commands.sh`, user SYSTEM, a private copy of the base pack with
`(SYSTEM)DMAC-1915E:PROG` (from the sintranx test root) and a 7-line `APPM1:MAC` put on it. The source file was a
host text file with CR LF line ends and no parity bit. nd100x ran with its debugger on a private port. The
commands were `DMAC-1915E`, `)9ASSM APPM1:MAC,,"APPM1:BRF"`, `)9TSS`, then `FILE-STATISTICS APPM1:BRF,TERMINAL`.
The breakpoints were at 136711B and 136715B. The emulator was stopped by its recorded PIDs.

## Result

- The assembly did not go as on sintranx: each source line gave `**** ERROR AT: 000001 **** ILL. CHARACTER`,
  then `I/O-ERROR` and `NO SUCH PAGE`. The source file's form (no parity) is the likely cause; not checked.
- `)9TSS` reached the MON 164 instruction (word 153164B) at 136711B with A=136723B D=042323B T=0 X=0 L=136703B.
  These are the registers sintranx showed at its stop. The parameter list word at 136723B is 136724B, and that
  word holds 7.
- After one step: P=136712B (P+1), A=136723B, D=042323B.
- A second MON 164 at 136715B: A=136725B, list word 137260B, which holds 7. After one step: P=136716B, A=136725B.
- The words read from 136700B: 146142 170777 135003 124003 153000 137267 045015 131003 044016 153164 045013
  131003 044013 153164 171400 050011 146164 050010 153133 136724 000007 137260 136723 136725.
- After that, back at @, it printed `ERROR 00 AT 136723; ILLEGAL MONITOR CALL` / `133` and the runtime error
  block (`Monitor call number...133B`). The word at 136722B is 153133B (MON 133).

## What is still open

- What segment 7 is on this machine, and so what "write back the changed pages" means for it in ndmonlib.
- Whether the 133B answer comes from the failed assembly. A run with the source in SINTRAN's own text form
  would settle it.
