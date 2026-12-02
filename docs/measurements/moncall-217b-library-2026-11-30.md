# 217B with four arguments: the fault is in MON-CALL-LIB-A00, not in SINTRAN III (2026-11-30)

Who and where: the nd-lang session, 2026-11-30. Lane 2 is SINTRAN III VSX/500 L on the nd100x emulator with its
emulated ND-5000 (`tools/image/lane2-probes.sh`, a private copy of ND5000.IMG, user LANE2). Lane 1 is
the same PLANC-500 G and LINKER-B01 under `nd500x --monitor` (nd500x 57f6143 build,
`tools/oracle/planc500-oracle.sh`, a private root). No real ND hardware.

## 1. The question

Probe G2I (`moncall-214b-2026-11-30.md` section 3) stopped with a protect violation, a DATA write at
logical 13B, right after `MONITOR_CALL(217B, f, gw(4), gw(5), gw(6))`. The inference then was that
SINTRAN III writes RemoteFlag through a fifth argument word whether the call has one or not
(ndmonlib BUGS.md M29). That inference was wrong.

## 2. What PLANC compiles

The G2K listing (`OPTION OBLIST ON`) shows that `MONITOR_CALL` does not call the monitor. It calls
`#MON_P` of `(SYSTEM)MON-CALL-LIB-A00:NRF`, with the count, the monitor number and the arguments:

```
CALL #MON_P, 5B, B.34B:S (the number 217B), B.24B:S (f), IND(B.40B), IND(B.44B), IND(B.50B)
```

## 3. What the library does (nd500x instruction trace of G2K)

`#MON_P` calls an inner routine with seven arguments; for 217B that routine runs:

```
0x08000B79  w1 comp  #217B
0x08000B7F  callg    b.100B,$5B,IND(b.30B),IND(b.34B),IND(b.40B),IND(b.44B),IND(b.54B)   % the monitor, 5 arguments
0x08000B8C  w1 =:    b.104B
0x08000B8E  ifkgo    $174B                                                              % error return
0x08000B91  w stz    IND(b.50B)                                                         % RemoteFlag := 0
0x08000B96  w1 getbi IND(b.34B),$7B                                                     % bit 7 of DirIndex
0x08000BA3  w2 putbi IND(b.50B),$0B                                                     % into RemoteFlag bit 0
0x08000BA8  w3 :=    IND(b.34B);  w3 and #177B;  w3 =: IND(b.34B)                       % DirIndex bit 7 cleared
```

So the monitor gets FileNo, DirIndex, UserIndex, ObjectIndex and the caller's 6th argument
(RemoteSystem) as its 5th; RemoteFlag is made by the library from bit 7 of DirIndex. It does this
whatever number of arguments the caller gave, so with four or five the words it uses for RemoteFlag
and RemoteSystem are left over from earlier calls. This matches the manual's assembly_500 example
(ND-860228.2 EN page 221): "If bit 7 is set, SysId is a 5th parameter", and a four-argument CALLG
for a local file. The outputs the monitor writes go to the library's own words, which it copies to
the caller's variables afterwards.

## 4. Lane 2 against nd500x

| Probe | What it does | Lane 2 | nd500x |
|---|---|---|---|
| G2K | 217B with five arguments (5th a guard word), then four | protect violation, program address 5621B, logical 3B | protection violation at 0x08000B91 (= 5621B), data address 3 |
| G2M | 217B with six, then four, then five | protect violation, program address 6623B, logical 3B | protection violation at 0x08000D93 (= 6623B), data address 3 |
| G2N | 217B with six arguments on a new file | `101 0 0 0 11B 13B 0`, RemoteSystem buffer unchanged (252 x 24) | `101 0 0 0 11B 0 0`, buffer unchanged |

Same instruction, same address. The emulator already does what SINTRAN III and the ND-5000 do here;
nd500x needed no change. G2N differs only in the object index (13B on the pack; ndmonlib hands out
its own numbers, an emulator choice accepted by the owner).

G2L (G2K with a four-argument 50B between the two calls) did not run: the lane-2 machine stopped
answering at the link step after G2K's trap.

## 5. What changed

ndmonlib fc9f281: 217B no longer writes 0 into a 5th argument for a local file (it is SysId, written
for a remote file only); BUGS.md M29 closed; the YAML emulation block (ndmonlib and NDInsight
25f44670). Not measured: what SINTRAN III writes into SysId for a local file (the library's buffer,
which a PLANC probe cannot see).

ADA-COMPILER-A00 calls 217B with a four-argument CALLG of its own, which ndmonlib answers in the
manual's form.

## 6. The probe sources

G2K (G2L is the same with `opn(0, '"G2L-B"', 'DATA') =: fb` before `g4c(fa)`):

```
MODULE g2k
INTEGER ARRAY : stack(0:400)
INTEGER : oe, fa, fb, d, u, o, g5, k1, e1, k2, e2, s1, s2
INTEGER ARRAY : gw(0:11)
BYTES : crlf(0:1)
ROUTINE VOID,INTEGER (INTEGER, BYTES, BYTES) : opn(ac, nm, ty)    % 50B, as in G217
ROUTINE VOID,VOID (INTEGER) : g5c(f)
  ON ROUTINEERROR DO
    1 =: k1
    ERRCODE =: e1
  ENDON
  0 =: k1
  0 =: e1
  MONITOR_CALL(217B, f, d, u, o, g5)
ENDROUTINE
ROUTINE VOID,VOID (INTEGER) : g4c(f)                               % k2, e2
  MONITOR_CALL(217B, f, gw(4), gw(5), gw(6))
ENDROUTINE
PROGRAM : main
INTEGER : i
INISTACK stack
13 =: crlf(0)
10 =: crlf(1)
FOR i IN 0:11 DO
  123456B =: gw(i)
ENDFOR
opn(0, '"G2K-A"', 'DATA') =: fa
123456B =: g5
g5c(fa)
g5 =: s1
123456B =: g5
g4c(fa)
% then prints k1 e1 d u o s1, k2 e2 g5 oe, gw(0..11), each 'O8'
MONITOR_CALL(0B)
ENDROUTINE
ENDMODULE
```

G2N: one `MONITOR_CALL(217B, f, d, u, o, g5, g6(0))` with `g6` BYTES(0:63) filled with 252B and the
outputs set to 123456B first; prints fa, K, ERRCODE, d, u, o, g5 and `g6(0..23)`. G2M: G2N's call,
then G2K's four-argument call, then a five-argument one, printing only at the end.
