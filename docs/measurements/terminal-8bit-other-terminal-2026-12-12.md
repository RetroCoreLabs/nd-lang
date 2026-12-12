# 336B function 12B on a terminal other than the console (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack, user SYSTEM.
For ndmonlib BUGS M127: LINKER-B01 in a sintranx desktop window (terminal 44B) stopped at 336B function 12B
(set or reset 8-bit unmodified input and output) with the array [44B, 0], its own terminal.

The probe `tools/image/nd100-probes/MONIG.MAC` (the frame and printed line of MONIF,
`d100-copy-connect-to-2026-12-09.md`) was built and run on terminal 1 with `lane2-nd100.sh`, then run on the telnet
terminal 39 (47B) with `tools/image/lane2-commands/MNG2.cmds` (`LANE2_TELNET_PORT=auto`). Every case: function
12B, length 2, D=1, T=0, X=0; array words 3 and 4 are 5 and 44B before the call.

## Results

Terminal 1 and terminal 39 printed the same lines (case, N = P+1, A D T X after the call, the four array words):

```
A N 000356 000001 000000 000000  000047 000000 000005 000044   [47B, 0]
B N 000356 000001 000000 000000  000047 000001 000005 000044   [47B, 1]
C N 000356 000001 000000 000000  000001 000000 000005 000044   [1, 0]
D N 000356 000001 000000 000000  000000 000000 000005 000044   [0, 0]
E N 000356 000001 000000 000000  000044 000000 000005 000044   [44B, 0]
F N 000356 000001 000000 000000  000001 000001 000005 000044   [1, 1]
```

Every case gave P+1 with 356B NOT 8 BITS CHARACTER LENGTH; the array and D T X were kept. The device word and the
status word make no difference on a line with 7-bit characters, whether the program runs on the console or on
another terminal, and whether the device word names the own terminal (47B on terminal 39), another one or 1.

## Not measured

A line with 8-bit characters; the call from an ND-500 program on terminal 39 (the ND-500 form was measured on the
console only, G336P, `moncall-144b-write-2026-12-02.md`).
