# A text or BYTES moved into BYTES on the ND-100: the library routine 5MOVE

`src/planc/be-nd100/emit100_move.inc` cites this file as "MV n". Every listing line is copied
by a script from a `NAME.CODE` file: the real BRF-LINKER's `LIST-BRF-CODE` of the object
the real PLANC-100 F wrote for `tests/oracle100/NAME.PLNC`. Addresses and words are
octal; listing addresses are one higher than load addresses. Measured 2026-10-12 on the
probes TM1 (texts and BYTES of the module; on the `must` list of the gate), TM2 (BYTES
parameters) and TM3 (an INTEGER array, BYTES that do not start at 0) - the last two are
measured and not built, see section 4.

## 1. The call - built

`'abcdef' =: b6` with `BYTES : b6(0:5)` (TM1). The source is written like an array
argument into words 6 to 10B of the new stack element, the target into 11B to 13B, a
pair of words is loaded into A and D, and `5MOVE` is called; the word after the call is
the error exit, as after every call:

```
510    170405 SAA 5
511    144151 SWAP CLD SA DD
512     50166 LDT * 166
513     54602 LDX ,B - 176
514     32006 STF ,X 6
515    170405 SAA 5
516    144151 SWAP CLD SA DD
517     50162 LDT * 162
520     32011 STF ,X 11
521     24161 LDD * 161
522    135162 JPL I * 162
523    135162 JPL I * 162
```

The words the instructions go through: the text, the address of `b6`, the pair, `5MOVE`
and `5ERET`:

```
704        20 REF 5MOVE
757        20 REF 5MOVE
702        24 LNF 2
702         1 STZ * 1
703         1 STZ * 1
```

`src =: b8` between two BYTES of the module is the same call with the address of `src`
as the source (TM1):

```
637    170403 SAA 3
640    144151 SWAP CLD SA DD
641     50064 LDT * 64
642     54602 LDX ,B - 176
643     32006 STF ,X 6
644    170407 SAA 7
645    144151 SWAP CLD SA DD
646     50054 LDT * 54
647     32011 STF ,X 11
650     24056 LDD * 56
651    135106 JPL I * 106
652    135106 JPL I * 106
```

## 2. The pair in A and D

Every move of bytes has the pair (1, 1), each time as a pair of words of its own in the
list (TM1 has five moves and five pairs: 702, 711, 716, 723, 726). `ia =: ib` between two
`INTEGER ARRAY (0:3)` has the pair (2, 1) (TM3):

```
514    170403 SAA 3
515    144151 SWAP CLD SA DD
516     50067 LDT * 67
517     54602 LDX ,B - 176
520     32006 STF ,X 6
521    170403 SAA 3
522    144151 SWAP CLD SA DD
523     50063 LDT * 63
524     32011 STF ,X 11
525     24062 LDD * 62
526    135063 JPL I * 63
527    135063 JPL I * 63
607        24 LNF 2
607         2 STZ * 2
610         1 STZ * 1
```

So A is the number of bytes in one element. D was 1 in every case measured; what it
stands for is not known (nothing was measured that makes it another number).

## 3. What is moved

From what the programs printed (TM1: `abcdef`, `ABcdef`, `abc`, `wxyz5678`, `ABc`): as
many elements as the SHORTER of the two has. `'AB' =: b6` leaves `b6(2:5)` as they were;
`'abcdefgh' =: b3` moves three characters; `src =: b8` with four bytes in `src` leaves
the last four of `b8`. That is the library's work.

## 4. Measured, not built

**A BYTES parameter as source or target** (TM2): its three words go from the stack
element into the new one with `LDF ,B d ; STF ,X k`, as for an array argument
(`data-patterns.md` 2.4). `'xy' =: p ; q =: g4 ; q =: p` with `p` a `BYTES WRITE`
parameter and `q` a BYTES parameter:

```
466    170401 SAA 1
467    144151 SWAP CLD SA DD
470     50034 LDT * 34
471     54602 LDX ,B - 176
472     32006 STF ,X 6
473     34606 LDF ,B - 172
474     32011 STF ,X 11
475     24030 LDD * 30
476    135031 JPL I * 31
477    135031 JPL I * 31
500     34611 LDF ,B - 167
501     54602 LDX ,B - 176
502     32006 STF ,X 6
503    170403 SAA 3
504    144151 SWAP CLD SA DD
505     50024 LDT * 24
506     32011 STF ,X 11
507     24023 LDD * 23
510    135017 JPL I * 17
511    135017 JPL I * 17
512     34611 LDF ,B - 167
513     54602 LDX ,B - 176
514     32006 STF ,X 6
515     34606 LDF ,B - 172
516     32011 STF ,X 11
517     24015 LDD * 15
520    135007 JPL I * 7
521    135007 JPL I * 7
```

The back end writes this (it is `desc_arg`), but our front end refuses a store into a
BYTES parameter for every target (`not compiled yet: a store of a whole array that is
not BYTES, or of a BYTES parameter`), so no probe of the gate reaches it: `BUGS.md` D19.
A BYTES parameter that is not WRITE as the target is `*** ERROR   - ILLEGAL DATA TYPE` in
PLANC-100 F.

**A whole INTEGER array stored into another** (TM3, section 2), and **BYTES that do not
start at index 0 as the target**: `d4 =: c8` with `c8(2:9)` (TM3) - the target's three
words are the address for index 0, 2 and 11B:

```
546    170403 SAA 3
547    144151 SWAP CLD SA DD
550     50045 LDT * 45
551     54602 LDX ,B - 176
552     32006 STF ,X 6
553    170411 SAA 11
554    146151 COPY SA DD
555    170402 SAA 2
556     50040 LDT * 40
557     32011 STF ,X 11
560     24037 LDD * 37
561    135030 JPL I * 30
562    135030 JPL I * 30
```

The front end refuses a whole array that is not BYTES for every target; BYTES with a
lowest index other than 0 goes through `desc_arg` like an argument and is not in a probe
of the gate.
