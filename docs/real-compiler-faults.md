# Faults and strange behaviour of the real ND compilers and library

Collected 2026-10-14 from what this repository has already measured. Nothing here was measured
again for this page: every item names the entry it comes from, and that entry has the listing,
the probe and the full story. Where an entry does not say something, this page says so.
Exception: 1.26 (NPL) was measured on the oracle on 2026-10-18 and names its own probes.

The compilers: **PLANC-500 G** (ND-500), **PLANC-100 F** (ND-100). The library: **PLANC-LIB-F00**
(ND-500) and the ND-100 library routines (`5IDV`). "The manual" is the PLANC Reference Manual
ND-60.117.5; "RM n" is a line number in it, as the entries cite it.

"Ours" says what our compiler does about each item today, as the entry says it. The owner's rule
since 2026-10-13 is "copy the real compiler" (`PLAN.md` Q1 and Q2), so many items that were once
"written differences" (ours followed the manual) are now copied.

Sections:
1. Wrong code - the program computes something other than the source says
2. Strange but harmless - extra or missing words or instructions that change no result
3. The real library or compiler against the manual
4. The real compiler itself stops, traps or never finishes
5. The real linker (ND Linker B01) against its manual and itself

---

## 1. Wrong code

### 1.1 A narrow data-element is read back as the whole register (ND-500)
- **Real:** after `BY1 =: u1` the register counts as holding `u1`, and a later read of `u1` takes the whole register. `300 =: w; w =: u1; u1 =: w` with `u1` an `INTEGER RANGE (0:255)` prints 300. 19 shapes measured (`BE08C`, `D`, `R`: a type with a sign is read from memory and is right).
- **Why wrong:** the store cuts the value to the receiving type (manual 5.1, RM 6148, 6163): `u1` holds 44, so 44.
- **Probes:** `be/BE08`, `BE08A` to `BE08R`.
- **Recorded:** `BUGS.md` C8; `docs/be-nd500/byte-differences.md` 9.8 and 26; `PLAN.md` Q21.
- **Ours:** copies it on the ND-500 (card R1). The host still prints 44; the owner answered Q21 on 2026-10-14 that the host must print 300 too - not built yet.

### 1.2 A narrow in-value that is in W1 already is not cut (ND-500)
- **Real:** `m same` with m = 300 and an in-value of `INTEGER RANGE (0:255)` passes 300; `(m + 1) same` passes 301; `m =: b; b same` with a BYTE b passes 300 (the case of 1.1). A value loaded narrow is cut by its load.
- **Why wrong:** the manual's values are 44, 45 and 44. Probe `MK06`: word 300 into a BYTE argument prints 300 where the manual gives 44.
- **Probes:** `be/TS05`, `MK05`, `MK06`; the chat client at 6215B (`carriageRet =: b; b MON2(dev)`).
- **Recorded:** `BUGS.md` C8 round seven; `byte-differences.md` 13.5 and 24.
- **Ours:** copies it (card Q1B, 2026-10-13).

### 1.3 The out-value of a narrow routine is not cut (ND-500)
- **Real:** a routine with an out-value of `INTEGER RANGE (0:65535)` that returns 70000 gives 70000; `a + 1 RETURN` in a `(0:255)` routine with a = 255 gives 256; `rd(300)` of a BYTE routine prints 301.
- **Why wrong:** the manual's values are 4464, 0 and 45.
- **Probes:** `be/NW01`, `BE40`, `MK04`; places in CHAT, CHATMON, CHATUI, TESTUI (`MON1(...) =: c`).
- **Recorded:** `BUGS.md` C8 round four; `byte-differences.md` 10.6, 14.6 and 24.
- **Ours:** copies it (card Q1B). Note: `BE06` (a narrow in-value cut by the caller) was found to be RIGHT in the real code; it was held only for these out-value places.

### 1.4 A CASE compares one byte and jumps with the whole register (ND-500)
- **Real:** `a - 43 =: u; CASE u` with a = 300 and `u` an `INTEGER RANGE (0:255)`: the compare sees the byte, the jump uses the word, 257, in a table of three, and the program stops at address 0 (and `p(u)` prints 257). `MK02` prints 11 and then jumps to address 0 and stops.
- **Why wrong:** the manual gives 1 21 31 7 for `CS09`, and 11 11 7 for `MK02`.
- **Probes:** `be/CS09`, `MK01`, `MK02`; the chat client at 2146B and 2774B.
- **Under SINTRAN III** (lane 2, 2026-10-14): CS09 stops with `PROTECT VIOLATION` at its
  `JUMPG table(R2)` with R2 = 257 (logical address 0 of segment 0), where nd500x reads on and
  stops at address 0 (BUGS.md H18).
- **Recorded:** `BUGS.md` C8 round five; `byte-differences.md` 10.6, 11.4, 24 and 26.
- **Ours:** copies it (cards Q1B and R1).

### 1.5 `0 =: d; ++ d; d =: e` stores 0 into `e` (ND-500)
- **Real:** the register memory remembers "last stored with 0" and "last stored with 1", and an operation in place (`INCR`, `DECR`, `ADD2`, `SUB2`, `MUL2`, `DIV2`) does not forget them, so `d =: e` is written `W STZ e`. The probe prints 19.
- **Why wrong:** `d` holds 1 after the `++`, so the sum is 20. The entry notes that no line of the manual was looked up for this ("it is what the statements mean in any reading").
- **Probes:** `be/RM07`, `RM07A`, `RM07B`, `RM07C`.
- **Recorded:** `BUGS.md` C8; `byte-differences.md` 9.8 and 30.
- **Ours:** copies it on the ND-500 (card R5). The host prints 20; Q21 asks for the host to copy it - not built yet.

### 1.6 A store through a pointer forgets nothing (ND-500)
- **Real:** `ADDR a =: p; c + 1 =: a; 7 =: IND(p); a =: d` stores the old register into `d`: 4 and 4. Also through a WRITE parameter, a local, and in a compare (`PT03`). In `GEN22` an index register loaded three statements earlier is used behind `9 =: IND(ip)` (wrong when `ip` points at `i`; the probe's output does not show it).
- **Why wrong:** `a` holds 7 after the store through `p`: 7 and 9 (no manual line looked up, says the entry).
- **Probes:** `be/PT01`, `PT03`, `gen/GEN22`.
- **Recorded:** `BUGS.md` C8 round three and nine; `byte-differences.md` 9.8, 15.6 and 31.
- **Ours:** copies it on the ND-500 (card R6). The host prints 7 and 9 (Q21, not built yet).

### 1.7 A pointer stored through a pointer to a pointer (ND-500)
- **Real:** with `qq` pointing at `q`, `ADDR r2 =: IND(qq)` and then `q.f1 + q.f2` goes on reading through the register that held the old `q`: 4 and 4; for an `INTEGER POINTER POINTER` 6 and 6.
- **Why wrong:** the manual gives 4 and 6; 6 and 7.
- **Probes:** `be/PL01`, `PL02`, `PL03`.
- **Recorded:** `BUGS.md` C8 round four; `byte-differences.md` 10.6 and 31.
- **Ours:** copies it (card R6). Before round four ours had the same fault by accident.

### 1.8 A handler overwrites a value the statement is still waiting on (ND-500)
- **Real:** one pool of frame words; a handler's part result and the part result of the statement it is called from get the same word. `f(m + 10) + bad(7) =: s` under a handler with `f(m) + f(m + 2) =: t` gives 14: the waiting 14 is overwritten with the handler's 4.
- **Why wrong:** the waiting value is 14 and the handler leaves 10, so 24. The entry says this was NOT checked against a line of the manual.
- **Probes:** `be/FL04`, `FL05`.
- **Recorded:** `BUGS.md` C9; `byte-differences.md` 12.3 and 32.
- **Ours:** copies it on the ND-500 (card R7), and since 2026-10-14 on the host too (PLAN.md A8, `docs/host/register-memory-on-host.md`): the host prints 14.

### 1.9 No return behind a CASE without ELSE whose groups all return (ND-500)
- **Real:** a routine whose last statement is such a CASE gets no RET; a value with no group runs on into the code of the next routine. The program prints 1 and stops. A trace of the real domain under nd500x (2026-10-14) shows how it stops: the CASE table sends the value 0 to the label behind the CASE, which is the ENTS of the next routine `g`, and that ENTS - reached by a jump, not by a CALL - traps. Whether a real ND-500 traps there too is not measured (`BUGS.md` H17).
- **Why wrong:** a value without a group should leave the CASE and the routine should return: 1 0 11 12 13 14 11 12 13 14. The entry says this reading was NOT checked against the manual text.
- **Probes:** `be/CS08`.
- **Recorded:** `BUGS.md` C12; `byte-differences.md` 10.3, 10.6 and 29.
- **Ours:** copies it on the ND-500 (card R4). The host stops the program by name at that place (`BUGS.md` H17): the trap is known only from the emulator.

### 1.10 FOR over an enumeration IN REVERSE never ends by itself (ND-500)
- **Real:** the round ends with `W DECR c; W TEST c; IF >>= GO`, a compare without sign. Below the first value comes -1, the largest number without sign, so the loop goes on. With a WHILE in the body it prints 3 5 12; without one it never ends. Same for a component of some bits (`PKU24`).
- **Why wrong:** RM 7157: with REVERSE the loop counts down and ends at the lowest value of the range: 3 5 8.
- **Probes:** `be/FR04`, `PKU24`.
- **Recorded:** `BUGS.md` C12; `byte-differences.md` 16.3 and 28.
- **Ours:** copies it (card R3); it is in the front end, so the host does the same.

### 1.10a The same on the ND-100: FOR over an enumeration IN REVERSE down to the first value (2026-12-23)
- **Real:** PLANC-100 F ends a round of `FOR d IN REVERSE mon:sun` with `LDA I d ; AAA -1 ; STA I d ; SKP DA MLST ;
  JMP top`: SKP DA MLST with no source compares A with 0 without sign, which never holds, so the JMP is always taken.
  Read from the object only; the program was not run (GUESS, NOT VALIDATED, from the instruction words: it does not
  end by itself, as on the ND-500).
- **Why wrong:** RM 7157, as 1.10.
- **Probes:** `tests/oracle100/SU05` (listing 561-565).
- **Ours:** does not copy it yet: IN REVERSE ours writes the INTEGER loop, which ends (BUGS.md B43). Counting up
  (SU05 513-520, 536-543) is the correct loop and ours copies it (lower.c for_choose_mode).

### 1.11 The limit of a FOR is read again every round (ND-500 and ND-100)
- **Real:** both compilers read a limit that is the name of a plain variable at every round; constants, operations, calls, components and elements are worked out once. With `1 =: limit` in the body: 1 1 1 4.
- **Why wrong:** RM 7146, 7148 (printed page 115): bounds are worked out at loop start, and a later change to them does not change how many rounds the loop runs: 3 5 4 4.
- **Probes:** `be/FR06`, `FR10` (FR10 on PLANC-100 F too).
- **Recorded:** `BUGS.md` C15; `byte-differences.md` 16.3 and 25.
- **Ours:** copies it (card Q2A).

### 1.12 The value of a store into a component of some bits is not cut (ND-500)
- **Real:** `m =: v.py =: n` with `py` a 3-bit `INTEGER RANGE (0:7)` hands the uncut register on: n is 13 (component 5) and 300 (component 4). `++ v.py =: n` hands the uncut register on too (8 after 7, where the component holds 0).
- **Why wrong:** RM 6148, 6163: the cut comes before the store and the store does not change the value: 5 and 4.
- **Probes:** `be/PKU08`, `PKU01`.
- **Recorded:** `BUGS.md` A2 (card R2 part); `byte-differences.md` 27.
- **Ours:** copies it on the ND-500 and on the host (card R2).

### 1.13 A component declared `= another` in a RECORD PACKED lies elsewhere (ND-500)
- **Real:** 8 or 16 bits declared `= g` END on the last byte of `g`, so 16 bits over the first byte start one byte in front of the record (offset -1). Bytes 1 2 3 4 read as 1 and 515.
- **Why strange:** RM 4541 says the two share storage; the earlier reading (and PLANC-100 F, probe `PKL1`) has them start at the same byte: 258 and 772. Whether PLANC-500 G is "wrong" depends on that reading; the entry treats the same start as the manual's reading.
- **Probes:** `dcl/PKR05`, `PKR08` to `PKR11`; `oracle100/PKL1`.
- **Recorded:** `BUGS.md` A18; `byte-differences.md` 33.
- **Ours:** copies it on the ND-500 and host (card R8); the ND-100 keeps the same start, as PLANC-100 F.

### 1.14 A range with a negative bound in a packed record gets too few bits (ND-500)
- **Real:** 52 ranges measured. (-1:1) gets 1 bit, (-3:3) 2, (-7:7) 3, (-129:127) 8, (-1000:1000) 10. Storing 1 into (-1:1) reads back -1; storing -1000 into (-1000:1000) reads back 24.
- **Why wrong:** RM 11998: enough bits to hold the values (2, 3, 4, 9, 11 for those ranges).
- **Probes:** `dcl/PKW01`, `PKW02`, `PKR02`.
- **Recorded:** `BUGS.md` A19; `docs/measurements/packed-2026-10-13.md` section 9.
- **Ours:** refuses every range the real compiler gets wrong; the ranges it gets right are built (`PKW03`). For the owner to decide.

### 1.15 `ADDR` of a component of some bits gives the wrong byte (ND-500)
- **Real:** taken without a message; `IND` of the address reads 0 where the component holds 3. The address is the
  first whole byte at or behind the component's top bit (pack word offset + ceil(bits above it / 8)), taken as the
  address of a component of the component's own type: `BY LADDR R.1B` for bits 1-3, `H LADDR R.2B` for (0:1000) at
  bits 9-18, `W LADDR R.3B` for (0:100000) at byte 3. The same byte as for a MONITOR_CALL parameter (2.23).
- **Probes:** `be/PKU03`, `PKU26` (record of the module, of the frame, behind a pointer), `PKU27` (12 places in all).
  **Recorded:** `BUGS.md` A2.
- **Ours (2026-12-22):** COPIED on the ND-500 layout - the same address, byte for byte (`packed_addr_offset` in
  `src/planc/fe/packed.inc`); the three probes equal G's objects and are on `tests/bytes/MATCH`. The ND-100 refuses it
  (PLANC-100 F not measured).

### 1.15a A BYTES declared `= a row of bits` longer than the row reads what follows (ND-500)
- **Real (PLANC-500 G):** `BYTES : wm(0:5) = pm` over the 4 bytes of `pm(0:2,0:9)` is taken with no message and takes
  no place of its own; `wm(4)`, `wm(5)` read the next bytes of the data area (73 54, the text `'I6'` of the routine
  behind it in the listing at 3120B). A store through it writes there too: `9 =: wa(5)` over `pa(0:15)` (2 bytes, 2
  bytes of fill) sets the second byte of the INTEGER behind, 258 -> 590082. A lowest index of 1 counts from the row's
  first byte (`wb(1)` is byte 0). PLANC-100 F does the same with its own layout (205 103 for PKU11).
- **Probes:** `be/PKU11`, `PKU28` to `PKU31`. **Recorded:** `BUGS.md` A2.
- **Ours (2026-12-22):** COPIED on the ND-500 layout (`lower_equivalence`, `src/planc/fe/lower.c`); the five probes
  equal G's objects (`tests/bytes/MATCH`).

### 1.16 A name declared twice with another type (ND-500)
- **Real:** `INTEGER : x := 1`, `INTEGER2 : x := 2`: the name uses the FIRST place with the SECOND type - `OUTPUT(1,'I8',x)` is `H WCONV` on the first two bytes of the word, `7 =: x` is `H MOVE` into them. The probe has warnings, so it has no output to compare.
- **Probes:** `dcl/RD01`, `DCL11`. **Recorded:** `BUGS.md` C14 ("a fault of the real compiler that is not copied").
- **Ours:** refuses it by name. (The same type twice is copied: the name keeps meaning the first.)

### 1.17 An INTEGER ARRAY passed to a STANDARD routine makes the program trap (ND-500) - section not sure
- **Real:** `sa(ia)` makes the real PROGRAM stop with `[MMU] TRAP: No data capability`; the listing shows nothing wrong.
- **Probes:** none kept ("no array parameter of a STANDARD routine is in any probe").
- **Recorded:** `byte-differences.md` 20.4 item 5; the skill file. Whether the cause is the compiler, the library or the emulator, and what ours does, the entries do not say.

### 1.18 `c / c` divides by 0 (ND-100)
- **Real:** `300 =: b ; b =: c ; c / c =: d` prints 0. The code is `LDA I b ; STA I c ; SAD SHR 20 ; COPY SA DT ; RDIV ST`: the compiler thinks A holds `c` and takes the divisor from A after `SAD SHR 20` made A the sign of the dividend. Division by 0 gives 0 on the ND-100.
- **Why wrong:** the manual gives 1.
- **More (2026-11-29, probe `oracle100/RC04`):** it is not only after a store. `c / c` with c loaded just before is `LDA I c ; SAD SHR 20 ; COPY SA DT ; RDIV ST` and prints 0; `c MOD c` the same with `COPY SD DA` and prints 300 (the dividend's low word); after `7 =: b ; b =: c` `c MOD c` prints 7. The memory of the compiler is not given up by `SAD SHR 20` when it chooses where the divisor comes from.
- **Probes:** `oracle100/RC03`, `RC04`. **Recorded:** `BUGS.md` D12; `docs/be-nd100/nd100-vs-nd500.md` 3a.
- **Ours:** copies it since 2026-11-29 (`binary_div` in `src/planc/be-nd100/emit100.c`): the same code and the same output.

### 1.19 A division by a BYTES element divides another number (ND-100)
- **Real:** `70 =: x ; x / sb(i)` with `sb(i)` 67 prints 3. Behind the `LBYT` the compiler loads `x` into A again, although `SAD SHR 20` had made A the high word of the dividend: it divides `x * 65536 + x`. `100 / sb(i)` prints 33; `x MOD sb(i - 1)` prints 70 for 70 MOD 66.
- **Why wrong:** RM 6288: a division gives its quotient - 1.
- **More (2026-11-29):** a constant dividend over a BYTES element is widened with its sign, `SAA 100 ; SAD SHR 20` (ELA 716-717), although both operands are never negative and a division of two such data-elements is `SWAP CLD SA DD`.
- **Probes:** `oracle100/ELA`, `EL8`. **Recorded:** `BUGS.md` D26; `docs/be-nd100/pair-patterns.md` 8.
- **Ours:** copies it since 2026-11-29 (`emit100_pair.inc`, `pair_arith`; the widening chosen in `binary` of `emit100.c`): the same object and the same output.

### 1.20 Division of -2147483648 by a large number, between constants and in the library (ND-100)
- **Real:** PLANC-100 F works constant divisions out with its own copy of `5IDV`, which is wrong for the dividend -2147483648 and a divisor of 32768 or more in size: `/ 65536` is -1, `/ 32768` -1, `/ (-32768)` -65536, `/ 65535` -1, `/ (-65536)` 1, `MOD 65536` -2147418112. The same `5IDV` runs in every compiled program, so programs get the same wrong results at run time.
- **Why wrong:** RM 6288: the quotient (-32768, -65536, 65536, -32768, 32768, 0).
- **Probes:** `oracle100/KGJ`. **Recorded:** `BUGS.md` D25; `docs/be-nd100/const-patterns.md`.
- **More (2026-11-29):** the routine's code was read from `tests/nd100-golden/LH.PROG` (the file is byte-swapped; `5IDV` lies at file word 3607B, the linked address plus 400B, to 3770B). It has two ways: a divisor from -32768 to 32767 goes to the machine's `RDIV ST` (3630-3637) and, when that overflows, to a three-step division (3640-3702); any other divisor to the shift-and-subtract loop (3703-3770). So `/ (-32768)` goes the first way, not the second: the old note "a divisor of 32768 or more in size" names the values, not the way.
- **Ours:** copies it since 2026-11-29: between constants the front end runs the routine's two ways word by word with 16-bit words (`src/planc/fe/fold100.inc`, `fold100_div`), so KGJ is the real object and prints the real values; at run time ours calls `5IDV` like the real compiler. Two things the routine needs that the manual does not give: what `RDIV` leaves in A and D on an overflow (ND-06.014 3-46 leaves them blank; ours keeps the low 16 bits of the quotient and the remainder, the one choice that gives the measured -2147483648 / 1 and / -1, KGA and KGD), and a divisor of -2147483648, where the real compiler never finishes (KGF) and ours gives the quotient.

### 1.21 The value of a call through a routine pointer is lost (ND-100)
- **Real:** `IND(fp)(21) =: g` with `fp` a routine that doubles prints 21; `IND(fp)(21) + 1 =: g` 22; `IND(fp)(h) =: g` with h = 4 prints 4. Code: `SAA 26 ; STA I g ; ... ; JPL ,X 0`: the statement is worked out with the ARGUMENT in place of the call, and the call comes after it with its value thrown away. As an argument of another pointer call it is right (`NP6` prints 10).
- **Why wrong:** the manual gives 42, 43, 8 (and 7 for the routine case).
- **Probes:** `oracle100/NP2`, `NP4`, `NP5`, `NP7`. **Recorded:** `BUGS.md` D44; `docs/be-nd100/routine-patterns.md` 11.
- **More (2026-12-23, probes `oracle100/NV01` to `NV08`):** the same in `IND(fp)(h + 1) =: g` (prints 5), `IND(fp)(3) * 5 =: g` (`SAA 17`, the argument folded with the 5; prints 15) and `IND(fp)(3) =: ia(2)` (prints 3); the argument the call gets is what A holds after the store. Right in F: as an argument of an ordinary call (`setg(IND(fp)(4))` 8, NV05), in OUTPUT (`OUTPUT(1,'I7',IND(fp)(7))` 14, NV04; tutorial T1204) and with two parameters (`IND(fq)(3, 4) =: g` 7, NV07). F gives a diagnostic for `IF IND(fp)(3) = 6` (ILLEGAL DATA TYPE, NV03) and a warning for `g + IND(fp)(3) =: g` (NV06).
- **Ours:** copies it since 2026-12-23 (`lower.c` `ptr_value_store100`, the IR mark `arg_in_a`): the store with the argument in place of the call (one value parameter of one word, an out-value of one word, a one-word place, not a stored 0), then the call with A as its argument; NP2, NP4, NP5, NP7, NQ8, NV01, NV02, NV08 the real object. As the whole argument of a call or the number of OUTPUT the ordinary call (`emit100_routines.inc` `call_prelim`, `ptr_arg`): NP6, NV04, NV05, T1204. Still refused by name: two parameters (NV07, right in F but one probe), and every other place of the value.

### 1.22 A handler writes over a value the statement is waiting on (ND-100)
- **Real:** a handler uses the same stack words for waiting values as the statements round it. When the call fails while `g + 1` waits, the handler writes `g + 3` over it: the probe prints 16.
- **Why wrong:** 11 - (-3) is 14; the manual (section 6.8) lets nothing in a handler change a value another statement is working out.
- **Probes:** `oracle100/HN7` (routine `share`). **Recorded:** `BUGS.md` D32.
- **Ours:** refuses a waiting value inside a handler. (Compare 1.8: on the ND-500 the same kind of fault is now copied.)

### 1.23 An inner routine that calls itself never ends (ND-100)
- **Real:** the return address of an inner routine is one word of the frame, and the second call writes over it; the probe `m + inner(m - 1)` never ended.
- **Probes:** the entry does not name one ("no `.out`, on no list").
- **Recorded:** `BUGS.md` D2 ("A PLANC-100 F defect, not copied"); `docs/be-nd100/routine-patterns.md` 10.
- **Ours:** not copied; the entry does not say which message ours gives.

### 1.24 `INTEGER1 ARRAY PACKED` is read without its sign (ND-100)
- **Real:** laid out and read exactly as BYTES (`LBYT` gives 0 to 255): `-2 =: pe(4) ; pe(4) =: n` prints 254, and `IF pe(4) < 0` does not hold.
- **Why wrong:** the manual gives INTEGER1 the values -128 to 127.
- **Probes:** `oracle100/PKN3`. **Recorded:** `BUGS.md` A20.
- **Ours:** refuses every data-element of that type by name. The owner decides.

### 1.25 FOR over a set IN REVERSE runs forward (ND-500)
- **Real:** `FOR d IN REVERSE u DO`, with `u` a set data-element, gets the warning `NOT IMPLEMENTED` at the FOR and is compiled as the same loop without REVERSE: the members come in rising order (`tue, fri, sun` prints 1 4 6; `0, 3, 17, 20` prints 0 3 17 20).
- **Why wrong:** RM 7157: IN REVERSE goes downwards. The compiler says it does not do it, and then does the other thing instead of refusing the program.
- **Probes:** `be/FS02` (linked in spite of the warning). **Recorded:** `BUGS.md` T9.
- **Ours:** copies it on the ND-500 and the host - the same warning, the forward loop, the real object (2026-10-14).

### 1.26 `V := A` with a variable on the left loads V and stores nothing, with 0 errors (NPL, ND-100)
- **Real:** NPL-1896D accepts a variable or an array element at the left of `:=` and writes a LOAD of it, then goes on with the right side as if A were the left. `WRITE:=A` gives `LDA WRITE` and no store (`MW02`, `MW01`); `AR(I):=A` gives `LDX ,I` and `LDA ,X I (AR`, the same two lines as `A:=AR(I)` (`VL01`); `AR(3):=A` gives `SAX 3` and `LDA ,X I (AR` (`VL05`); `V:=5` gives `LDA V` then `SAA 5` (`N36-VAR-ASSIGN`); `I1:=T` gives `LDA I1` then `COPY ST DA`, so A ends up holding T (`VL07`); `V2+1:=V1` gives `LDA V2`, `AAA 1`, `LDA V1` (`VL09`). The compiler counts no error for any of them. Only `=:` stores: `A=:AR(I)` gives `STA ,X I (AR` (`VL02`).
- **Why wrong:** the notation says the colon is on the side that receives the value: `A:=B` gives B to A, `A=:B` gives A to B, and the manual's own table calls `:=` "Load" and `=:` "Store" (ND-60.047.03, the table of arithmetical symbols) and says that `:=` in a declaration gives the left-hand variable the value on its right. A reader of `V:=A` expects a store into V. The manual does contain the rule that makes the compiler do what it does (a statement that starts with a constant, a symbol or a variable works on A, AD or TAD and begins by loading that register, and `:=` takes a register as its primary operand), and its exercises 1 and 2 list `I1 := T`, `I2 := 5 * I1` and `V2 + 1 := V1` without an answer. So the compiler follows the manual to the letter; the fault is that a statement which reads as a store loads instead, and the compiler gives no warning for it. `AR := A` with the bare array name is the only form refused (`ILL. ELEM -AR-`, `VL03`).
- **Probes:** `MW01`, `MW02`, `N36-VAR-ASSIGN`, `VL01` to `VL13` (all run on the oracle 2026-10-18; `VL12` `V:=A+1` and `VL13` `V=:A` are the neighbours). **Recorded:** `docs/npl/text-format.md` section 5.
- **The same rule in a FOR:** `FOR V:=0 TO 2 DO` with `V` an integer variable writes `LDA V` and `COPY DA` (A:=0) and no store of 0 into `V` (tutorial `ch15/T1502`). Run in `nd100x` 2026-10-18: with `V` holding 0 before the loop the body runs with A = 0, 1, 2; with `V` holding 7 it runs once, with A = 0. The manual says only that the integer variable is the control variable of the loop (3.2.5.5).
- **Ours:** copies it - the same text and the same console for all of them (`npl_unit`, 1475 probes equal on 2026-10-31).

### 1.27 In a `$*` line the parts of an operand are ORed or dropped, with no message (ND-100)
- **Real:** the inline assembler of PLANC-100 F adds the parts of an operand into the instruction word without asking whether the instruction has that field. `$* JAP n` gives 131012B, which is `JAZ`: the indirect flag 01000B of a PLANC name changes the condition bits of the jump (`IR01`, listing 530-537: JAP, JAN, JPC, JNC come out as JAZ, JAF, JXZ, JXN). `$* IOF 5` gives 150406B and `$* EXIT 5` is `COPY SL DX` (`IQ073`, `IQ049`): the number is added to an instruction that has no operand. Two numbers are added: `$* SAA 5 6` is `SAA 13B` and `$* LDA 5 5` is `LDA * 12B` (`IW11`, `IW12`). A name followed by a number or a sign is the name alone: `LDA n+2`, `LDA n-1`, `LDA n*2` and `LDA 5 + n` all give the word of `LDA n` (`IO01`, `IO02`, `IO04`, `IO49`), only `n+n` is an error (`IO03`). A routine name behind `LDA` turns the instruction into `JMP I *` (`IO24`: `LDA main`), a CONSTANT name is replaced by its value (`IE10`: `LDA k` gives `SAA 3`), and `SAA 5,` gives `JMP I *` (`IN30`). `,B` behind a data-element of the module adds the B bit 00400B to the `I` word and keeps its displacement, the distance from P to the word of the list that holds the address (`IO27`: `$* LDA ,B n` is 045417B at 500B, the `STA I 20` at 477B before it reaches the same word 517B); with the B bit the machine takes that displacement from B, so the instruction reads through the word at B+17B, not through the address of `n`. Behind a local, whose word is `,B` already, it changes nothing (`IX03`: `LDA l,B` is 044606B, `LDA ,B -172`).
- **Why wrong:** the line says one thing and the object does another; the ND-100 Reference Manual gives these bits another meaning for the jump instructions and gives IOF and EXIT no operand.
- **Probes:** as named. **Recorded:** `BUGS.md` A1; `docs/measurements/inline-asm100-2026-10-18.md`.
- **Ours:** copies the memory reference and constant forms (the flags are ORed as the real compiler does them), and since 2026-12-18 the added numbers (`IOF 5`, `EXIT 5`, `SAA 5 6`, `LDA 5 5`, `WAIT 1000` running into the opcode, AXS3) and the dropped number behind a name (`n+2`, `5 + n`), and `,B` behind a data-element of the module (IO25, IO27, IO38 to IO40, IZ01 to IZ22); `,B` behind a local or a parameter, a PLANC name behind a jump, a routine or a constant as operand and `SAA 5,` stay refused by name (`docs/measurements/inline-asm100-2026-10-18.md` section 7).

### 1.28 The in-value of a call through a routine pointer is not passed (ND-100)
- **Real:** `(5) IND(mp)` with `mp` pointing at `ROUTINE INTEGER,VOID : seti` (body `@ =: g`) prints 303: the code is `LDA * ; STA I mp ; LDX I mp ; JPL ,X 0 ; JPL I (5ERET`. The 5 is never loaded; A still holds the address of `seti` from `ADDR seti =: mp`, and `seti` stores that (octal 457 = 303). `5 IND(mp)` is `ILLEGAL DATA TYPE "IND"` and `IND(mp)(5)` is `ILLEGAL DATA TYPE`. The same kind of fault as 1.21.
- **Why wrong:** the manual passes the in-value to the routine.
- **Probes:** `oracle100/NQA`, `NQ9`. **Recorded:** `BUGS.md` D2, D44; `docs/measurements/pointer-calls-nd100-2026-10-19.md`.
- **Ours:** refuses a pointer call with an in-value by name.

### 1.29 `$* W1 =: 5` stores into a number, with no message (ND-500)
- **Real:** `$* W1 := n; W1 =: 5` compiles with 0 diagnostics and the object has `W1 =: 5B` (`ASM53`: the listing has the instruction and the constant 5B as its operand). The program runs and prints the unchanged `m`. A store needs a place; a number is none.
- **Why wrong:** the assembler checks nothing about the destination of `=:`; the manual says the ND-500 assembler is the model, and a constant is not a place to store into.
- **Probes:** `tests/oracle/pre/ASM53`. **Recorded:** `BUGS.md` A1; `docs/measurements/inline-asm500-2026-10-19.md`.
- **Ours:** copies it since 2026-12-03 (`src/planc/fe/asm500.inc`, the length in `src/planc/be-nd500/jumps.c`): the same object and the same output (ASM53, ASP11).

### 1.30 `n CONVERT REAL` of a constant from 128 up is a negative number (ND-500)
- **Real:** the constant is converted by the program, not by the compiler, and it is written in the smallest unsigned size: 0 as a word, 1 to 255 as a byte, 256 to 65535 as a halfword, more as a word (`BY FCONV 200B,F1`; `RL11`). The instruction reads the byte or the halfword with a sign, so `128 CONVERT REAL` is -128.0, `200 CONVERT REAL` -56.0, `255 CONVERT REAL` -1.0, `32768 CONVERT REAL` -32768.0 and `65535 CONVERT REAL` -1.0 (the program of `RL13` prints them under nd500x). 0 to 127, 256 to 32767 and 65536 and up are right. `-200 CONVERT REAL` is the negation of that, 56.0.
- **Why wrong:** the manual converts the number; a constant that fits in a byte or a halfword when written without sign is read with a sign.
- **Probes:** `tests/oracle/real/RL11` (the code), `RL13` (the printed values; `RL13` has no `.out` in `e2e_nd500`, the output is wrong). **Recorded:** `BUGS.md` B3.
- **Ours:** copies it (`eval_real_convert` in `src/planc/be-nd500/regs.inc`); the object is the real one.

### 1.31 A REAL literal reads 17 digits and drops the rest without changing the size (ND-500)
- **Real:** only the first 17 digits count, integer and fraction digits together, leading zeros included. `12345678901234567890.0` is 12345678901234567 (1.2345677E16, a thousand times too small); `0.000000000000000012345` (21 digits) is zero; `0.00000000000000012345` is 1.0E-16; `00000000000000001.5` is 1 and `000000000000000001.5` is zero (`RL18`, `RL24`).
- **Why wrong:** the manual gives a literal its value (RM 2.7.2); no limit of digits is stated in the lines read for this entry.
- **Probes:** `tests/oracle/real/RL18`, `RL24`. **Recorded:** `docs/measurements/real-literals-2026-10-19.md` section 3.
- **Ours:** copies it (`nd_double_from_text`, `src/planc/fe/realnum.c`).

### 1.32 A REAL literal in code is cut to 32 bits; the same literal as a start value is rounded (ND-500)
- **Real:** `3.14159 =: r` stores 0x40A487E7 (the top 32 bits of the double); `REAL : r := 3.14159` has the data word 0x40A487E8. `65536.7` is ...054B in code (fraction 44.8 cut to 44) (`RL14`, `RL15`, `RL18`, `RL20`, `RL25`, `RL27`).
- **Why wrong:** the manual says the plain conversion instruction does not round, and that a rounding conversion is a separate instruction (ND-05.009.4 15.2, 15.3); the compiler uses neither (no double to float conversion instruction runs in the compile).
- **Probes:** as listed. **Recorded:** `docs/measurements/real-literals-2026-10-19.md` sections 1 and 2.
- **Ours:** copies both (`nd_float_cut` for code, `nd_float_round` for start values).

### 1.33 The start value 5.8E76 is 0x80000000 (ND-500)
- **Real:** a START VALUE that rounds up from the largest float word 0x7FFFFFFF gets 1 added to the whole word, so the carry runs into the sign bit: `REAL : u := 5.8E76` has the data word 0x80000000. In code the same literal is 0x7FFFFFFF (`RL25`).
- **Why wrong:** floating overflow gives the largest value with the sign of the result (manual 6.5.1).
- **Ours:** copies it (`nd_float_round`).

### 1.34 #UTRE (OUTPUT of a REAL) reads eight bytes where the program stored four (PLANC-LIB-F00, ND-500)
- **Real:** the program stores the REAL with `F1 =: R.44B:S` (four bytes), and the library routine moves eight (`D MOVE B.44B,R.44B`, U 0666). The REAL is the high word of a double; the low word is the word behind it in the frame, whatever the stack held. It only changes the digits behind the 16th (`F22.18`, `E22.14`).
- **Why wrong:** the value printed is not the REAL stored, but the REAL with a word of the stack under it.
- **Ours:** `planc_utre` reads the host memory behind the value in the same place (`src/planc/runtime/planc_io.c`). The probes `RO01` to `RO04` (28 formats, about 3000 printed lines, all equal to nd500x) include `F22.18` and `F22.15`, which show the digits that the word behind changes; so the host frame holds the same word there. Not shown for every program: where the word behind comes from in a frame that was used differently (BUGS.md H21).

### 1.35 #UTRE is not exact: the digits come from D arithmetic and a table (PLANC-LIB-F00, ND-500)
- **Real:** the value is moved into 0.1 to 1.0 by one D multiply or divide with a power of ten from a table, 0.5 * 10**-n is added, and the digits are cut from the 64-bit fraction. One table entry is not the nearest double: 10**24 (data 075C) is one bit off; the other 76 entries and the constants 0.1, 0.5, log10(2) are the nearest (checked against exact fractions). A REAL that is exactly 1.0 prints as `1.000000000000000003` with `F22.18` (T1704: the product 1/3 * 3 is 1.0 after the rounding of the float multiply, and the printed digits are those of the D arithmetic that scaled it).
- **Why wrong:** the printed digits are not those of the stored value; the manual (RM chapter 9) promises no digits behind the accuracy of the type.
- **Ours:** `src/planc/runtime/planc_real_out.c` runs the same steps with the same constants (copied byte for byte from the library's data) on the ND-500's own D arithmetic (`src/planc/runtime/planc_real.c`), so the digits agree (T1704 and the 3000 lines of RO01 to RO04).

### 1.36 #UTRE with a value above 5.8E76 prints the star field and returns 0 (PLANC-LIB-F00, ND-500)
- **Real:** the star field is written (a blank and width - 1 stars), but the count the routine leaves in W1 is the count of characters written before it, which is 0 (U 0A34 loads the counter that the star field did not touch). `OUTPUT(...) =: n` gives 0, where #UTI4 gives minus the star field.
- **Why wrong:** the out-value is not the number of characters; the other output routines give minus their length.
- **Ours:** copies it.

### 1.37 OUTPUT of a REAL8 converts it to a 32-bit REAL first, so the D format prints no more digits than a REAL (ND-500)
- **Real:** `OUTPUT(1,'D14.4',d)`, `'F22.18'` and the other formats on a REAL8 write `D FCONR d,F1` (D FCONR with rounding, ND-05.009.4 15.3) and then call `#UTRE` with the REAL, the same call as for a REAL (`RD01` lines 13 to 15, `R8L12`, `R8A01`). Only 24 bits of the 55-bit significand reach the library. T1704 prints `1/3` as REAL8 and as REAL the same, `0.333333313465118408` (`F22.18`): about seven correct digits, none of the 16 a 55-bit significand could give (until 2026-11-23 nd500x rounded the `D FCONR` one bit wrong and the REAL8 line printed `0.333333373069763183`, BUGS.md H21 item 5). `REAL8 *3` prints `1.000000000000000003`, the same as REAL (the printed digits are those of `#UTRE`, entry 1.35).
- **Why wrong:** the type is named REAL8 for its 64 bits (the manual text on OUTPUT of a REAL8 was not re-read for this entry: not verified); a program that prints a REAL8 gets the digits of a REAL.
- **Probes:** `tests/oracle/real/RD01`, `R8L12`, `R8L13`, `R8A01`; tutorial `T1704`, `T1702`. **Recorded:** `docs/measurements/real8-2026-10-19.md` section 5.
- **Ours:** copies it (`IRX_DTOF` around the value of OUTPUT, `src/planc/fe/lower.c`).

### 1.38 A REAL8 start value, a literal or a CONVERT of a constant: the integer operand is used for a whole number, the REAL8 constant is the full double (ND-500)
- **Real:** `d := 3.14159` is the two words of the double the literal routine made, high word then low word, not rounded (`RL21`, `RL27`); in code `0.1` is `D MOVE 7731463146B'14631463146B,d` (the listing's octal for the high and the low word; `RD64`). The same text beside a REAL (`r =: 0.1`) is cut to 32 bits (entry 1.32). A literal beside a REAL8 in arithmetic (`d + 0.1`) is the 8-byte constant; a NAMED constant (`CONSTANT pi = 3.14159`) beside a REAL8 is not: it is the REAL word, converted by the program (`F DCONV +10051103747B,D1; D1 * d`, `RD71`), and stored into a REAL8 (`pi =: d`) it is the full double (`RD70`). So `d * 3.14159` and `d * pi` give different bits.
- **Why wrong:** a named constant stands for its literal; the two spellings of the same number do not give the same value.
- **Probes:** `tests/oracle/real/RL15`, `RL19`, `RL21`, `RL27`, `RD64`, `RD70`, `RD71`. **Recorded:** `docs/measurements/real8-2026-10-19.md` sections 3 and 4.
- **Ours:** copies both (`new_real8_const`, `to_real8` and `coerce_real_const` in `src/planc/fe/lower.c`).
### 1.39 A REAL literal at the ends of the range is wrong (PLANC-100 F, ND-100)
- **Real:** the literal is worked out from its first 17 digits and a net decimal exponent (the exponent minus the fraction digits among them). A net exponent below -76 gives ALL ZERO words (`1.0E-76`, `9.9E-76` and `7.0E-76` are 0.0; `1.0E-75` is right). A value from 2^255 up (`7.0E76`, `9.9E76`) gets T = 0 and the top mantissa bit cleared (`9.9E76` is `000000 055340 001651`, the right words are `040400 155340 001651`); `1.0E76` and `5.0E76` ... `9.9E75` are right. `EXPONENT IS TOO LARGE` comes at `E77` and above and at `E-77` and below, also for `0.0E99` (probes `RJ03`, `RJ04`, `RK04`, `docs/measurements/real-nd100-2026-10-19.md`).
- **Why wrong:** the literal does not have the value written.
- **How F gets these words (measured 2026-12-24, probes `RK06` to `RK09`, `RW01` to `RW07`):** F works the literal out in the four-word form, one step at a time: each of the 17 digits is "times 10, plus the digit" (so digits of more than 55 bits are cut, not rounded: `72057594037927939.0` is 2^56), then "times 10" once per step of a net exponent above 0, or one division by 10^k, which is itself made by k times "times 10". The exponent field has 9 bits and wraps: a value from 2^255 up gets the field e + 256 - 512, and a field of 0 is cut to T = 0 with no leading 1 (`6.0E76` is `000000 002246 145752`). A "times 10" step whose exponents add to 256 and is then normalised to 255 leaves bit 15 set: `4.0E76` is `140377 130336 062470`, a negative number, while `3.0E76` is right. The minus turns bit 15 only when word 0 of the four-word form is not 0, so `-5.8E76` is `000000 000072 153057`, positive. 26 values were predicted from these rules before F was run on them, and all 26 matched.
- **Ours:** copies all of it (`src/planc/fe/realnum100.c` `lit_wide`). A value from 2^255 up is never folded with another literal (not measured).

### 1.46 `++` and `--` on a REAL do not add or take 1 (PLANC-100 F, ND-100)
- **Real:** `++ g` is `LDF I g ; FAD * k ; STF I g` and `-- g` the same with `FSB`, where the operand at `k` is read as three words but the list holds the two words `1 1` and then whatever word comes next (an address word, a literal). With g = 5.0, `++ g` followed by `g CONVERT INTEGER` gives 5, and two `-- g` give 5 again (`RP02`, `RP07`). The value changes by a number near zero, not by 1.
- **Why wrong:** the manual gives `++`/`--` as add 1 / take 1; a REAL needs the three-word 1.0 (`040001 100000 000000`).
- **Ours:** refuses `++` and `--` on a REAL by name (BUGS.md nd100 D45): a copy would depend on the neighbours of the word in the list.

### 1.40 OUTPUT of a REAL prints the wrong digits for some values (nd100x, ND-100; NOT a fault of the library)
- **Cause found 2026-10-20:** nd100x does no shift for `SAD`/`SHA`/`SHT`/`SHD` with the count field 040 octal (the manual: 32 places right); the library's 5UTRE builds that shift with `EXR ST` (word 156640) when the exponent needs it. The library and the real compiler are right; the wrong text is the emulator's (`docs/measurements/real-nd100-d45-output-2026-10-20.md`). The text below is the first measurement, kept as it was written; its "Why wrong: not known" is closed by that note.
- **Real:** `OUTPUT(1,'F10.3',x)` prints `0.000` for 1.0, 2.0, 3.142857 (22/7 and 3142.857/1000) and 7.0, the star field for 0.318 (7/22), and the right text for 22.0, 29.0, 154.0, -15.0, 0.5 and 3142.857 (probes `RF0C`, `RF0D`, `RF05`, `RF08`). The E format of a value that is not a whole number prints garbage in the exponent that changes from one run to the next (`1.00000E-U9`, then `0.00000E-V2`, for 22/7); the E format of 7.0 prints `0.000E-3`. The arithmetic itself is right: `CONVERT INTEGER` of 22/7*1000 gives 3142 and `22/7*1000` printed in F format is `3142.857`.
- **Why wrong:** not known. The same library routine prints 3142.857 and 0.5 right, so the fault is in a path of 5RCVD or 5UTRE that only some values take. It is NOT verified whether the cause is the library, the nd100x emulator (one of its floating point instructions or a shift) or a real fault of the library. No instruction was isolated (see BUGS.md nd100 D45). A LITERAL goes the same way without 5RCVD: the compiler writes the four words itself, they decode to the right value, and `OUTPUT(1,'F8.3',1.0)` still prints `0.000` while 0.5, 10.0, 22.0 and 100.25 are right (`RM06`), so the cause is in 5UTRE or in nd100x, not in 5RCVD. The values that print wrong have the binary exponent 1, 2, 3 or -3 (the number is 0.1xxx times 2^e: 1.0, 1.5, 2.0, 2.5, 3.0, 7.0; 0.1); those with e = 0, 4, 5, 7, -5 are right (0.5, 10.0, 22.0, 100.25, 0.015625).
- **Ours:** the same code calls the same library, so the printed text is equal to the real program's. The probes that print such a value keep only deterministic lines.

### 1.41 A named REAL constant as a REAL8 parameter or RETURN value is the cut 32-bit word, but with a minus in front it is the full double (ND-500)
- **Real:** `show8(pi)` (a REAL8 parameter, `CONSTANT pi = 3.14159`) is `F DCONV $40A487E7,D1; D1 =: R.14` (the word the REAL literal is cut to, converted when the program runs), `show8(-pi)` is `D MOVE <the double of -3.14159>,R.14`, and so are `show8(-neg)` with `neg = -1.5` (the double of 1.5) and `-pi RETURN`; `show8(neg)` and `pi RETURN` are the converted word. A literal (`show8(3.14159)`) is always the double (`RD84`). So the same number reaches the routine with 24 bits or with 53 depending on a sign.
- **Why wrong:** a minus should not change the precision of a constant.
- **Probes:** `tests/oracle/real/RD84`. **Recorded:** `docs/measurements/real8-2026-10-19.md` section 5.
- **Ours:** copies it (`literal_double` with `allow_name` 2, `coerce_real_const` in `src/planc/fe/lower.c`).

### 1.42 A REAL8 constant is the integer operand when its first 32 bits are a whole number, so the low digits are lost (ND-500)
- **Real:** `1.0000000001 =: d` (REAL8) is `D MOVE $1,d`, `3.00000001` is `$3`, `32767.0000001` is `$7FFF`, `100.000000000001` is `$100`; `2.9999999999` (its cut word is below 3) and `0.9999999999` keep the 8-byte constant (`RL34`). The test is made on the 32-bit word the double is cut to, as for a REAL (`1.0000001` is the integer 1). The same rule shows in the fold: `3.3 / 1.1 =: d` is `$3` (the quotient is 3 plus one unit of the last place), `4.35 * 100.0` is `$435`, `1.15 * 100.0` is `$115`, `1.0 + 1.0E-16` is `$1` (`RL33`).
- **Why wrong:** a REAL8 literal or the sum of two keeps 54 bits in a double; here a program that adds `1.0E-16` to 1.0 at compile time gets exactly 1.
- **Probes:** `tests/oracle/real/RL33`, `RL34`. **Recorded:** `docs/measurements/real8-2026-10-19.md` section 4.1.
- **Ours:** copies it (`nd_double_whole` in `src/planc/fe/realnum.c` decides on the cut word).

### 1.43 Arithmetic between REAL literals is folded by the compiler, also a division by zero and an overflow, without a message (ND-500)
- **Real:** `0.1 + 0.2`, `(1.5 + 2.5) * 2.0`, `-(1.5 + 1.5)`, `ABS(1.5 - 3.0)`, `pi * 2.0` (`pi` a named constant) are one constant (`F MOVE word`, the integer operand when whole); `1.0 / 0.0` is the largest value `0x7FFFFFFF`, `-1.0 / 0.0` is `0xFFFFFFFF`, `0.0 / 0.0` and `0.0 * 5.0` are `F STZ`, `1.0E60 * 1.0E60` is the largest value, `1.0E-60 * 1.0E-60` is `F STZ` but `-1.0E-60 * 1.0E-60` is the word `0x80000000` (a zero with the sign bit); no message for any of them (`RL30`, `RL32`). A relation between two literals is not folded: `IF 1.5 < 2.5` is `F COMP2 const,const` with both constants (`RL28`, `RL31`). Beside a REAL8 the folded value stays a double (`d + (0.1 + 0.2)` is `D1 + <double>`, `RL31`).
- **Why wrong:** no message for a division by zero in a constant; the sign bit on a zero is not a number of the format (7.2.6 says an exponent of 0 is exactly zero).
- **Probes:** `tests/oracle/real/RL28`, `RL30` to `RL33`. **Recorded:** `docs/measurements/real8-2026-10-19.md` section 4.1.
- **Ours:** copies it (`fold_real` in `src/planc/fe/lower.c`, the signed operations of `src/planc/fe/realnum.c`); the negative underflow beside a REAL8 is refused by name (not measured).

### 1.44 A STANDARD routine gets the ADDRESS of a REAL for a REAL8 parameter, with no conversion (ND-500)
- **Real:** `st8(a)` with `a` a REAL (4 bytes) and the parameter a REAL8 is `CALL st8,$1,a` (the address of `a`); the routine reads 8 bytes from there. `sw8(a, e)`, `st4(d)` (a REAL8 for a REAL parameter) and the out-value of `sf8(a)` are the same: no `F DCONV` / `D FCONR` as for an ordinary routine (`RS30`). An operation is stored into a temporary of its OWN class and the address of that is passed. A literal is typed by the parameter (`st8(2.0)` is a REAL8 constant in the temporary).
- **Why wrong:** the routine sees the 4 bytes of `a` and 4 bytes of the next data-element as one REAL8; the same call to an ordinary routine converts.
- **Probes:** `tests/oracle/real/RS30`. **Recorded:** `docs/measurements/real8-2026-10-19.md` section 5.2.
- **Ours:** copies it (`lower_standard_arg` in `src/planc/fe/lower.c`).

### 1.45 `$REAL-PRECISION 8` or more makes EVERY REAL a REAL8, a later `$REAL-PRECISION 7` does not take it back, and OUTPUT then passes the 8 bytes (ND-500)
- **Real:** a directive of 8 or more in front of a module makes a plain REAL, `REAL PRECISION (6)`, a REAL literal and a named REAL constant all REAL8: the code is `D MOVE`, `D1 + ...`, the literal is the 8-byte constant (`RD56`, `RD57`, `RD59`, `RD66`). `OUTPUT` of any floating value, a declared REAL8 too, then writes the 8 bytes into `R.44B` (`D MOVE x,R.44B`, or `D1 =: R.44B`) and calls the same `#UTRE`, where without the directive a REAL8 is first converted with `D FCONR` (1.37); `INPUT` copies the 8 bytes back (`D MOVE R.44B,x`, `RD74`). The directive is not taken back: `15` then `7` in front of one module (`RD72`) or between two (`RD68`, `RD73`) leaves D code; `7` alone is the same object as none (`RD54`, `RD65`). Inside a module it is `COMMAND NOT PERMITTED WITHIN MODULES` (`RD58`, `RD60`).
- **Why wrong:** the manual (RM 11039) describes the directive as the number of digits of a REAL, 7 for 32 bits; that a smaller number could not lower it again was not stated (not verified in the manual text). What the library routine reads of the 8 bytes was not verified; the printed text of `RD56` and `RD57` is the text of the value.
- **Probes:** `tests/oracle/real/RD53` to `RD60`, `RD65` to `RD69`, `RD72` to `RD74`. **Recorded:** `docs/measurements/real8-2026-10-19.md` section 6.
- **Ours:** copies it (`NF_REAL_DOUBLE` on the module, `real_double` in `src/planc/fe/lower.c`; `wide_real` on the OUTPUT and INPUT statements); the message for the directive inside a module is not built, the compile is refused by name.

### 1.47 The `$*` assembler checks the width of no data-element: `H STZ n` with a word `n` is taken, and `W STZ 5` stores into a number (ND-500)
- **Real:** every typed word takes every letter its table row allows, and the operand is not looked at for its width: `H STZ n`, `BY STZ n`, `F STZ n`, `D STZ n` with `n` an INTEGER word compile with no message and the object has the instruction with the address of `n` and the width of the letter (probes `ASW13`). A number in a place that is written to compiles too (`W STZ 5`, `W1 =: 5` ASM53, `W MOVE n,5`): the object has the constant where the place should be. A register of another width than the letter is `WRONG REGISTER TYPE` (built for an F or D register with a W, F or D register of another letter after every operator, and `W1 := F2`: probes ASP22, ASP23). `F1 =: 5` and `D1 =: 6` compile like `W1 =: 5` (ASP21), and a number outside -32 to 31 there takes two bytes (`F1 =: 40`, `D1 =: -100`, ASP24). `W1 := W1 + 1` is BAD OPERAND but `W1 := 1 + W1` is ILLEGAL EXPRESSION (measured in a battery, not kept as probes).
- **Why wrong:** the manual gives each instruction its data types; a place that is written to is no number and a word is no halfword.
- **Probes:** `tests/oracle/pre/ASW13` to `ASW16`, ASM53. **Recorded:** `docs/measurements/inline-asm500-2026-10-21.md`; `BUGS.md` A1.
- **Ours:** copies the widths (the text is written as it stands); a number from -32 to 31 in a place is copied too, the real object byte for byte (ASM53, ASP11, ASP14; it needs nd500-as from pcc-nd500 commit 40aba44, an older one stops on it). A longer number in a place stops in the back end by name (not measured).

### 1.48 Blanks inside an assembler word: `W 1 := n`, `WSTZ n`, `IFKGO` are taken, `W S T Z n` and `GOLL` are not (ND-500)
- **Real:** the type letter, the register number and the words of `IF cond GO` are read without regard to blanks between them (`W 1 := n` is `W1 := n`, `WSTZ n` is `W STZ n`, `IFKGO` and `IF KGO` are `IF K GO`), but a word is never split: `W S T Z n`, `W1 ANDn`, `W1STZ n`, `GOLL`, `NOOPW1 := n` are all `OPERATION   NOT RECOGNIZED` (measured in a battery; kept: `ASN16`, `ASN22`).
- **Why strange:** no rule in the manual for where blanks may stand in an instruction.
- **Recorded:** `docs/measurements/inline-asm500-2026-10-21.md`.
- **Ours:** `WSTZ n` is taken as `W STZ n`; `W 1 := n`, `IFKGO` and `IF KGO` are not built and not claimed as NOT RECOGNIZED either (refused by name).

### 1.49 CONVERT INTEGER4 of a REAL of 2147483648 or more in size gives 0, also for -2147483648.0 (PLANC-1BANK-F00, ND-100)
- **Real:** -2147483648.0 gives 0, as a literal, as a literal in parentheses and from a REAL variable; 2147483648.0 gives 0 too. -2147483647.0, 2147483647.0, -2147483646.0, -1073741824.0 and -65536.0 are right. 0 diagnostics, no trap. Measured under SINTRAN III booted on nd100x (lane 2, 48-bit floating point). PLANC-500 G with the same two programs (REAL to INTEGER; nd500x shell, lane 1) gives -2147483648 for all forms of -2147483648.0; its 2147483647.0 is 2147483392, the literal cut to 32 bits (1.32).
- **Who makes the 0:** the run-time library. The compiler writes the right constant and calls `5RID` (`LDF * ; STF I r ; JPL I (5RID ; JPL I (5ERET ; STD I d`); the variable holds T 140040, A 100000, D 0, which is -2147483648.0. `5RID` takes the sign off, adds a constant too small to change the number, and takes the exponent less 32 (`AAA -40`). `JAN *2 ; SAA -40` follows: an exponent of 32 or more is replaced by a count of -32, and `EXR ST` runs `SAD ZIN` with that count (word 156640), which shifts all 32 bits out; then the sign is put back on 0. With an exponent of exactly 32 a count of 0 and the negation would give -2147483648. A literal without parentheses is CONVERTed first and negated after (`COPY CM2 SD DD ; COPY ADC CM1 SA DA` behind the call); with parentheses the negative constant is loaded; the result is the same.
- **Not the emulator:** read step by step in an nd100x trace of the program (nd100x shell, lane 1, the same output as lane 2). After the FAD T,A,D are unchanged (040040 100000 000000); the added number (035153 057712 000077) has an exponent more than 2000 below. `AAA -40` on 40 gives 0, so JAN does not jump; `SAD ZIN` with count field 40 octal is 32 places right (the manual: at most 32 right shifts, zeros in) and gives 0. DNZ is not used. The FAD, AAA, JAN, SAD, BSKP and EXR texts are in the ND-100 Reference Manual ND-06.014.
- **Why wrong:** -2147483648 fits in an INTEGER4 and CONVERT is to convert it (RM 6633-6679); the other values of 2147483648 and more do not fit, and the manual read (RM 6633-6679, 8652) says nothing about a value that does not fit.
- **PLANC-100 I** (Version I, July 22, 1988): its objects of CI41 and CI42, compiled in the nd100x shell (lane 1, 48-bit floating point), are byte-equal to those of PLANC-100 F; loaded with PLANC-1BANK-F00 under lane 2 both print what F's print. A compile on a machine with 32-bit floating point (lane 2) calls `5R4ID` in place of `5RID`; what that gives is not measured.
- **Probes:** `oracle100/CI41` (literals), `CI42` (variable), `oracle/real/CI51`, `CI52` (the PLANC-500 twins), 2026-12-02. **Recorded:** here.
- **Ours:** refuses it by name (`CONVERT between this type and REAL`, planc of 2026-12-01).

### 1.50 A data-element named as a register symbol is that symbol in a `$*` operand: `STA st` stores at `* 60` (ND-100)
- **Real:** with `INTEGER : st` declared, `$* STA st` is word 4060, `STA * 60`, and `$* LDA st` is `LDA * 60` (`SY01` a module data-element, `SY03` a local). 0 diagnostics. `OUTPUT` of `st` then prints the old value: 20 in `SY01`, 5 in `SY03`; the store goes to the word 60 octal behind the instruction, in `SY01` address 563 by the linker's map, which is inside the library routine `5UTBY`. `n` in the same program is right (`LDA I n`, `LDA ,B -171`).
- **Other names** (all declared as INTEGERs, then `$* STA name`):

  | Names | Code | Probe |
  |---|---|---|
  | SD SP SB SL SA ST SX | `STA *` 10 20 30 40 50 60 70, no message | `SY02` |
  | DD DP DB DL DA DT DX | `STA *` 1 2 3 4 5 6 7, no message | `SY02` |
  | I | `STA I *` (displacement 0), no message | `SY02` |
  | X B A T L P D GTE ALT SSLO LMP CCL CNT UNO BO | the data-element, `STA I *` through its word in the list | `SY02` |
  | EQL GEQ GRE LSS MGRE MLST UEQ ZRO ONE BCM BAC STS PGS PVL PID PIE IIC AD1 CLD CM1 CM2 SHR ZIN ROT LIN LDA JMP EXIT SSM SSO SSQ SSZ SSC SSTG OPR IRR | `ILL. INSTRUCTION/EXPRESSION`, one message each | `SY04` |

- **Why wrong:** the manual says a declared data-element may be an operand and that the assembler makes the reference to it, and only warns that a PLANC name may clash with an assembler mnemonic, with I (indirect on the ND-100) as its example (RM 11142-11144). It does not list the register symbols. The conflict is taken without a message for these 15 names, and the store is outside the data of the program. Same kind as 2.45 on the ND-500.
- **PLANC-100 I:** the objects of `SY01`, `SY02` and `SY03`'s sources were compiled under lane 2 (SINTRAN III on nd100x): `SY01`, `SY02`, `SY03` are byte-equal to F's, and `SY04` gives the same 36 errors.
- **Probes:** `oracle100/SY01` to `SY04` (`SY02` and `SY04` not started), 2026-12-02. F was run under SINTRAN III booted on nd100x (lane 2). **Recorded:** here.
- **Ours:** not copied (planc of 2026-12-01): takes the declared data-element in all four probes, without a message (`sta i Lp1` for `STA st`; `SY04` compiles).
---

## 2. Strange but harmless

### 2.1 R stored into a frame word nothing reads (ND-500)
`p(IND(IND(ppa)))`: `R =: B.24B` before `R := B.10B`; the word is never read and is free again at once, but the stack demand is one word more. Probes `be/PL04`, `PL05`. `BUGS.md` C20; `byte-differences.md` 35. **Ours:** copies it.

### 2.2 `ADDR x` becomes `LADDR` when a register holds x (ND-500)
When one of W1 to W4 holds `x`, `ADDR x` is `Wn LADDR x` in a new register and the old register is forgotten; otherwise the address is loaded as a number. "This rule changes no result of a program"; why the compiler does it was not read. Probes `be/PL01`, `PL02`, `PL03`. `byte-differences.md` 31. **Ours:** copies it.

### 2.3 Words of the frame that are never given back (ND-500)
- A MONITOR_CALL's descriptor words are never used again: `BE29` has a frame of 68B where 44B would do (`BUGS.md` "C12 and C10, round eleven/twelve").
- A text move takes eight frame bytes for the target's string descriptor even when the target is BYTES of the module and the bytes stay unused (`TM01`, `GEN03`; `BUGS.md` C9 round eight).
- The limit of a FOR that is worked out and a handler's return address take a pool word and never give it back (`be/FL01`; `BUGS.md` C9 round five).
**Ours:** copies all three.

### 2.4 A jump over the fill of a BYTES that can never be taken (ND-500)
For BYTES in the frame, `IF < GO` behind the store of a constant length jumps over the fill; the length is never below zero. Probe `BE33`. `docs/measurements/backend-2026-10-11.md` 1.20. **Ours:** at the time of that measurement ours left it out; the entry does not say what ours does now.

### 2.5 The fill loop of a BYTES takes a word no instruction names (ND-100)
The loop takes two words while it lasts, the counter and one behind it that nothing names (`72 =: one` gives a count word of 2). Probes `oracle100/FI1` to `FI4`. `BUGS.md` D34 ("Not understood"). **Ours:** takes and gives back the same two words.

### 2.6 Eight zero words in front of every main program (ND-100)
Every PLANC-100 F object has an `AFL 10` group of eight zero words in front of MAIN; what reads or writes them was not found. `BUGS.md` D3. **Ours:** writes them too.

### 2.7 A relation between two BYTES elements is two words longer than needed (ND-100)
`IF inBuf(textAt + i - 1) >< myName(i - 1)`: both sides are described first and A is saved and loaded again; the same result in two words less is possible. CHATARR listing 1732-1751. `BUGS.md` D24. **Ours:** CHATARR is now the real object word for word.

### 2.8 Messages given twice (both machines)
- PLANC-100 F: `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS` printed twice for one CASE (`BE09` line 56; `docs/be-nd100/nd100-vs-nd500.md` 2). PLANC-500 G gives no message there.
- PLANC-100 F: in a record body at module level, `CASE 1` with one `INCASE 1` and no ELSE gives `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS` 255 times on the ENDCASE line, each with `- IN RECORD SPECIFICATION` (531 diagnostics for a 16-line probe, `tests/oracle100-fe/K4P283`). PLANC-500 G gives no message there. Not in the F MANIFEST; ours as G.
- PLANC-500 G: `INISTACK INVOCATION MISSING` twice, on the statement and on the ENDROUTINE (`ch01/T0104`; `docs/tutorial/new-findings.md` B.3).
**Ours:** the entries do not say.

### 2.9 `BOOLEAN ARRAY PACKED (1:16)` is 3 bytes - not sure it belongs here
`SIZE` gives 3, not 2; `(0:15)` gives 2 (`ch09/T0903`, `PKD02`). `docs/tutorial/new-findings.md` D; `docs/measurements/frontend-2026-10-12.md` 9. The entries state the size and do not call it a fault. **Ours:** the entries do not say.

### 2.10 A set of more than 256 members is 32 bytes - not sure it belongs here
Both compilers warn `OUT OF RANGE` at such a type; the real object has 32 bytes, ours 40. Probe `SC03`. `BUGS.md` C13 (e), B5.

### 2.11 FOR over a set of numbers runs to the last bit, not to the last member (ND-500)
`FOR k IN ns` with `ns` of `INTEGER RANGE (0:40) SET` (eight bytes) tests the members 0 to 63 (`W LOOPI k,77B`), so
`k` ends the loop at 64, outside its type's range. Members 41 to 63 can never be in the set, so the loop does no
wrong work. Over an enumeration the loop stops at the last value (`W COMP2 d,6B`). Probe `be/FS01`. `BUGS.md` T9;
`docs/be-nd500/byte-differences.md` 44. **Ours:** copies it.

### 2.13 Odd messages for a start value (ND-500)
- A record start value with too FEW values gets `ILLEGAL SYNTAX ")"` twice; with too MANY, `EXPECTS ")"
  ILLEGAL SYNTAX ","` and then the warning `IDENTIFIER ALREADY SPECIFIED/DECLARED ""` - about a name that is
  empty. Probes `dcl/RS01` to `RS05`; tutorial program T0908.
- An ARRAY named by a predeclared word (INPUT, OUTPUT, ABS, even THEN) with a start value gets, after the
  warning, the error `MISPLACED STATEMENT ""` - a statement with no name, where nothing is misplaced - and
  `MISPLACED STATEMENT "BYTES"` for a BYTES. Without a start value the same name gets the warning only.
  Probes `dcl/SN01` to `SN09`; tutorial programs T1211, T1212.
`BUGS.md` T14. **Ours:** gives the same messages.

### 2.12 CONVERT of an enumeration value goes through a register (ND-500)
`d CONVERT INTEGER =: n` is `W1 := d; W1 =: n`, where the same CONVERT of an INTEGER is one `W MOVE i,n`. Same
value, one more instruction. Probe `be/CV01`. `BUGS.md` T9; `byte-differences.md` 44. **Ours:** copies it.

### 2.14 A `$*` with nothing behind it, not even a blank, takes the next line as its text (ND-100)
`$*` and a line end gives no empty line: the next line is read as the text of the `$*`, and its first character
that is not an assembler character is `ILL. CHARACTER` - at the NEXT line's number (`JB04`: `7 =: m` after it, line
8; `JB06`: a `$* lda n; sta m` after it, line 8). `$* ` with one blank is an empty line (`IO17`, `JB07`). **Ours:**
refuses the bare `$*` by name (`BUGS.md` A1). The same on PLANC-500 G (ND-500): `$*` alone, then `  7 =: m` is
`OPERATION   NOT RECOGNIZED` at the line of `7 =: m` (`ASM13`, line 10). **Ours (ND-500):** refuses it by name too.

### 2.15 The instruction word of a SHIFT whose count is worked out is stored and never read (ND-100)
`i SHIFT (j + 1)` is `... AND ; ADD ; COPY SA DT ; STA ,B t ; LDA I i ; EXR ST`: behind `COPY SA DT` the word that
is also in T goes into a word of the stack element, and nothing reads it. It happens when the count is not a plain
16-bit data-element, local or constant: a worked-out count, an element, a call, a 32-bit value (probes `XE3`, `XE4`,
`XK3`, `XK5`, `XUC`, `XT4`; a plain count has no such store: `XE1`, `XK1`). The word costs a place in the frame while
the shift lasts. `docs/measurements/shift-abs-pow-2026-10-18.md` 3. **Ours:** copies it.

### 2.16 `STT ,B t` behind an array element that an XOR or a division left in T (ND-100)
`OUTPUT(1,'I7',x XOR ia(2))` is `LDA I x ; SAX 2 ; LDT ,X I ia ; REXO ST DA ; SAD SHR 20 ; LDX ,B -176 ; STD ,X 12 ;
STT ,B -172 ; JPL I (5UTI4`: after the number is stored T is saved into a word of the stack element, and nothing reads
it. The same for a BYTES element (`XO56`), for an argument (`XO61`), for a condition (`IF (x XOR ia(2)) > 5`: the STT
stands right behind the REXO, in front of `SAT 5`, `XO66`) and for a division by a word element (`OUTPUT(1,'I7',x /
ia(2))`, `XO62`). There is none when the value is stored into a data-element or an element (`XO10`, `XO65`), when T
holds a data-element (`p XOR y`, `XO55`), when the element is the left operand (`XO64`), or behind `-`, `*`, `+`,
`AND` (`XO63`, `XO68` to `XO70`). So the real compiler counts T as holding the element's value until the end of the
statement and saves it in front of the first line that may change T. `docs/measurements/and-or-xor-2026-10-18.md` 5.
**Ours:** copies it (`pair_t_wait` in `emit100_pair.inc`).

### 2.17 A WRITE parameter copied back into an element is stored a second time into the stack element (ND-100)
`wr(ia(1), ia(2))` with two WRITE parameters is `... LDA ,X 6 ; SAX 1 ; STA ,X I ia ; STA ,B -172 ; LDX ,B -176 ; LDA ,X 7 ;
SAX 2 ; STA ,X I ia`: behind the copy-back of the FIRST parameter the value also goes into a word of the stack element, and
nothing reads it. The last parameter has none, and a plain data-element target never has. For 32 bits it is `STD ,B t` (`LS`:
`STD ,B -166`). The word is the first free single word (a pair for 32 bits) and stays in use to the end of the copy-back
(`XW01` to `XW18`; `docs/measurements/for32-write-bytes-2026-10-18.md` 2). **Ours:** copies it (`emit100_back.inc`).

### 2.18 `0 =: bytes` loads the base before the value (ND-100)
For a whole BYTES the loop is `SAA c ; LDT * (base) ; SBYT` for every constant from -128 to 127 except 0, which is `LDT * (base)
; SAA 0 ; SBYT`; a constant of 128 or more is `LDA * ; LDT * ; SBYT` (`XB08`, `XB10`, `XB14`, `XB09`). No reason is known; the
result is the same. **Ours:** copies it.

### 2.19 A 32-bit FOR variable ends its round by a compare in front of the add (ND-100)
The 16-bit loop adds 1 and compares the old value with the limit (`COPY AD1 SX DA ... SKP DX EQL ST`); the 32-bit loop compares
FIRST with `SKP DD EQL ST ; JMP ; SKP DA UEQ SL ; JMP` and adds behind it (`XF01`). A loop counting down compares the same way
and adds with `SAT -1 ; RADD ST DD ; RADD ADC DA ; AAA -1`, but `-- k4` as a statement is `SAT -1 ; COPY CM1 DL ; ... RADD ADC SL
DA` (`XF05`, `XF26`). The compare for equality means the loop does not end when it is entered with the start above the limit and
the bounds are not both constants only by the test in front of it; with two constants (`FOR k4 IN 5:3`) the compiler gives
`FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION` and a jump past the loop (`XF13`). **Ours:** copies it.

### 2.20 MININDEX of an array parameter of a STANDARD routine reads a word that is not the parameter (ND-500)
The parameter of a STANDARD routine is one word, the address for index 0; the compiler still writes `MININDEX(a,1)` as `W1 := B.30B`, the word of the frame behind it (where the descriptor would keep the lowest index). In probe `be/SA01` that word is the value slot of the routine and the program printed 2 for an array declared `(1:3)`. No bound travels with the array. `BUGS.md` PD2. **Ours:** copies it (probes `SA01` to `SA04` equal byte for byte).

### 2.21 INPUT of a number after an INPUT of a text gave 0 in probe IN12 (ND-500, not explained)
`IN12` reads two texts (`INPUT(1,'A4',..)` twice) and then a number (`INPUT(1,'I4',lp.n)`) from the lines `abcd`, `efgh`, `42`: the number is 0. `IN13` with the number alone reads 42 into the same kind of place, and `IN10` reads three texts in a row correctly. Not measured why (the rest of the second line, a blank line, or the library). A blank line between the lines did not change it. The compiled code is the same as ours (the object is equal); only the run is odd. **Ours:** same bytes, so the same run on nd500x.

### 2.22 A jump over more than 32767 bytes is written with the distance modulo 65536, no message (ND-500)
A jump has only a one-byte and a two-byte form (`docs/be-nd500/byte-differences.md` 8). When the body is longer
than 32767 bytes PLANC-500 G still writes the two-byte form, with the low 16 bits of the distance, and prints no
message: 0 diagnostics, the object links. The program then jumps to a wrong place. Probes `be/MJ01` (an `IF` over
52644 bytes, not taken: right), `MJ02` (the same `IF`, taken over the body: the run stops with a protection
violation (no program capability) at `0x07FFCDCA`), `MJ04` (the `GO` over an `ELSE` part: the same kind of stop at `0x07FFCDD3`), `MJ03`
(a `FOR` loop with a body of 52674 bytes, `LOOPI` opcode `E1`), `MJ05`, `MJ06` (`GO` backward): these three stop with
"page not valid" at `0x08010024` and `0x0801000C`. `BUGS.md` C7. **Ours:** the same bytes for a jump forward
(`MJ01`, `MJ02`, `MJ04` are the real object); backward also: `nd500-as` writes another opcode for
`LOOPI` (`BF`) and ends with a fault of its own for `GO` backward over 32768 bytes (checked with `go L1:h`), so the jump
is written as `.byte` lines with the same low 16 bits (`jumps.c`, `raw_jump`; probes `MJ03`, `MJ05`, `MJ06`, and `MJ07`
for a loop variable in the frame, `MJ08` for `FOR .. REVERSE`: objects and whole domains equal).

### 2.23 A component of some bits as a MONITOR_CALL parameter is passed by the address of another byte (ND-500)
`MONITOR_CALL(2B, dev, v.pc)` with `pc` a component of some bits of a RECORD PACKED compiles with 0 diagnostics and
passes `X LADDR R.K` with K the offset of the pack word plus the first byte that starts at or behind the first bit of
the component (ceil of the bit number counted from the top, divided by 8): for a component that starts at bit 1 the
byte at offset 1, which holds none of its bits. Probes `be/PKM10` (31 one-bit components, K = 0 for the first, 1 for
bits 1 to 8, 2 for 9 to 16, 3 for 17 to 24, 4 for 25 to 30), `PKM11` (widths 2 3 5 6 9 7), `PKM01` to `PKM08`. The same
fault as `ADDR` of such a component (`PKU03`, `BUGS.md` A2). The same address is passed when the component is the NUMBER of the
call (`PKM09`: `BY2 LADDR R.1B`, `W2 =: B.24B`, `IND(B.24B)` in the CALL) and when it lies in an element whose index is worked out
(`PKM12`, `PKM13`). `BUGS.md` PD5. **Ours:** the same address (the objects are the
real ones).

### 2.24 An array inside a record: the index goes through a word of the stack element, and 0 is stored two ways (ND-100)
`z1.zc(i + 1)` with `zc` an INTEGER array inside a record is `LDX I i ; AAX 1 ; STX ,B t ; LDT ,B t ; LDX * ; AAX k ; RADD ST DX`:
the index is worked out in X, saved to a word of the stack element and loaded into T, where `COPY SX DT` is one word and no
memory access. A plain data-element index goes into T directly (`LDT I i`). The constant 0 stored into such an element is
`STZ ,X 0` for every index; into an element of an ARRAY OF RECORDS it is `SAA 0 ; STA ,X n` (probes `oracle100/DRD6`,
`DRD9`, `DRB2`). A load of an array inside an element of an array of records saves the product with `STA ,B` and takes it back
with `LDT ,B`, where a load of a plain component of the same array uses `RADD SA DX` (`DRD4`, `DRA2`). The results are the same.
`docs/measurements/record-inner-arrays-nd100-2026-10-19.md` section 6. **Ours:** copies the index, the 0 and the load (built, `DRD4`, `DRQ3`; a variable index inside an element of an array of records stays refused, `DRQ1`, `BUGS.md` D15).

---

### 2.25 Two names equal in 7 characters: the loader says "Redefinition" and binds an import to the first (ND-100)
- **Real:** PLANC-100 F compiles two exports (also two ALIAS texts) that are the same in their first 7 characters with no message. The BRF
  loader then prints `Brl message: Redefinition. First applies  ABCDEFG....455` and loads on. A module that imports the second name gets the
  FIRST name's variable: `IMPORT (INTEGER : abcdefg2)` prints 5, the value of `abcdefg1` (probe `EXS11`; `EXS12` the other way). PLANC-500 G has
  no limit and binds the right variable.
- **Why wrong:** the import names a variable that the program has; the program reads another one.
- **Probes:** `oracle100-fe/EXS01`, `EXS02`, `EXS04`, `EXS05`, `EXS10` to `EXS12`; `oracle/dcl/EXS11`, `EXS12`.
- **Recorded:** `docs/measurements/export-names-2026-10-19.md`; `BUGS.md` PE1.
- **Ours:** refuses a module with such names (`mod_check_names`).

### 2.26 An array passed to a STANDARD routine: three words written, one read, the next argument over the second (ND-100)
- **Real:** a STANDARD routine takes one word per parameter, so `(INTEGER ARRAY, INTEGER WRITE)` has the array at B-172 and the INTEGER at B-171. The
  caller still writes the whole descriptor of the array, three words, with `STF ,X 6` (the address, the lowest index, the highest index)
  and the next argument is stored over the second of them: `STF ,X 6 ; LDA * ; STA ,X 7`. The callee reads only the first word (`LDA ,X I ,B -172`). When
  the array comes last the two extra words are written and never read; a STANDARD routine that passes its array parameter on loads three words from the
  frame, `LDF ,B -172`, of which the second is the next parameter, and the next argument is stored over it again (probes `NSA`, `NSM`, `NSN`, `NSO`).
- **Why strange:** the descriptor is written in full for a parameter that is one word. The results are right.
- **Recorded:** `docs/measurements/standard-routines-nd100-2026-10-19.md`; `BUGS.md` D2.
- **Ours:** copies it (`call_standard`, `desc_arg`).

### 2.27 `++` and `--` of an array element work out the ADDRESS of the element, not the element (ND-100)
- **Real:** `++ ia(2)` is `LDX * (a word that holds the address of ia) ; AAX 2 ; LDA ,X 0 ; AAA 1 ; STA ,X 0`; `++ ia(i)` is
  `LDT I i ; LDX * ; RADD ST DX ; LDA ,X 0 ; AAA 1 ; STA ,X 0`; `++ la(2)` for 32 bits is `LDX * ; AAX 4 ; LDD ,X 0 ; RINC DD ; RADD ADC DA ;
  STD ,X 0`. Everywhere else an element is reached as `SAX 2 ; LDA ,X I ia`. A plain data-element is the ordinary `LDA I i ; AAA 1 ; STA I i`
  (probes `XI15` to `XI20`).
- **Why strange:** the form of `ADDR(ia(2))` is used for the element; the results are right.
- **Ours:** refuses `++` and `--` of an element or a component by name (`incr_word`).

### 2.28 `++` as a value of a 32-bit place stays in A,D, and the next `+ 1` is a second `RINC` (ND-100)
- **Real:** `++ a4 + 1 =: c4` is `LDD I a4 ; RINC DD ; RADD ADC DA ; STD I a4 ; RINC DD ; RADD ADC DA ; STD I c4`: the value of the `++` is the
  pair A,D, and `+ 1` on a pair is `RINC DD` (probes `XI08`, `XI04`, `XI06`). **Ours:** copies the shapes measured (`incr_site`).

### 2.29 After a store through X, A is known to hold a data-element of the module, but not a word of the frame, and not after a BYTES store (ND-100)
- **Real:** `x =: ar(i).bi(3) ; x + 1 =: ar(i).bi(2)` has `LDA I x` once (A is kept over the `STA ,X 0`). With a parameter or a
  local in place of `x` the next statement loads it again: `v =: r.bi(2) ; v + 1 =: r.bs(1)` is `... STA ,X 0 ; LDA ,B v ; AAA 1`
  (probes `DRD3`, `DRP6`, `LXR1`). After a store into BYTES it is loaded again too (`x =: ar(i).bs(2) ; x + 1 =: ar(i).bs(3)`,
  `DRQ4`), and `x + ar(2).bi(j)` after `x =: ar(2).bi(i - 1)` loads the element first and adds x, `LDA ,X 0 ; ADD I x` (`DRQ2`),
  where the same thing after a plain store of x is `ADD ,X 0`. No rule is known that explains all of them: the real compiler
  keeps A for the next STORE of a data-element of the module over a store through X in an array inside a record and in an
  element of an array of records with an index that is worked out, and not for an operand. **Ours:** copies the measured cases
  (`rec_velem_keeps_a` for a data-element of the module only; not in an element with a constant index; not for BYTES).
- **Real:** the index of the element of an array of records that is worked out and then an index inside the record that is a
  variable: `ar(2).bi(j)` loads `LDT I j` once for nothing, and again after the product (`LDT I j ; LDT ,B t ; LDX * ; RADD ST
  DX ; LDT I j ; AAX 3 ; RADD ST DX`, probe `DRQ1`). A BYTES store does the same with X: `LDX I j ; LDT * ; LDX ,B t ;
  RADD SX DT ; AAT 1 ; LDX I j ; SBYT`. A word STORE has the same `LDT I j` for nothing, behind the load of the value
  (`x =: ar(i).bi(j)` is `... STA ,B t ; LDA I x ; LDT I j ; LDT ,B t ; LDX * ; RADD ST DX ; LDT I j ; AAX 3 ; RADD ST DX ;
  STA ,X 0`, probe `DRU1`), and so does such a word as the right operand of `+` (`... LDA ,B t1 ; LDT I j ; LDT ,B t2 ; ...
  ; ADD ,X 0`, probe `DRU7`). A BYTES LOAD has no extra load: `ar(i).bs(j) =: x` is `... STA ,B t ; LDX I j ; LDT * ; LDX ,B t
  ; RADD SX DT ; AAT 1 ; LDX I j ; LBYT` (`DRU1`), the same two `LDX I j` as the store. **Ours:** copies all of them
  (`reca_velem_load`, `reca_velem_store`, `reca_velem_binop`, `reca_velem_set` in `src/planc/be-nd100/emit100_rec.inc`); `DRQ1`,
  `DRU1` and `DRU7` are the real objects byte for byte.
- **Real:** such a word beside a value that has to be worked out keeps the product of the index in a word of the stack element
  even where it could stay in a register, and the order depends on the side: on the right the value waits first and A is loaded
  back (`(n + 1) + ar(i).bi(2)` is `LDA I n ; AAA 1 ; STA ,B t1 ; LDA I i ; SHA 2 ; STA ,B t2 ; LDA ,B t1 ; LDT ,B t2 ; LDX * ;
  RADD ST DX ; AAX 2 ; ADD ,X 0`, `DRU2`); on the left the product waits first and the value is worked out behind it, and for
  `-` the value waits too and the element is loaded (`ar(i).bi(2) - (n - 1)` is `... STA ,B t1 ; LDA I n ; AAA -1 ; STA ,B t2
  ; LDT ,B t1 ; ... ; LDA ,X 0 ; SUB ,B t2`, `DRU6`). `/` and a relation take the element into T (`LDT ,X 0 ; RDIV ST`,
  `LDT ,X 0 ; SKP`; `DRU5`, `DRU7`). **Ours:** copies them (`reca_velem_binop`); `DRU2`, `DRU5`, `DRU6`, `DRU7` are the real
  objects byte for byte.

### 2.30 `REAL PRECISION (n)`: 7 or less is a REAL, 8 or more a REAL8, and 0 or a negative number gives no message (ND-500)
- **Real:** the data-element after `REAL PRECISION (n)` has 4 bytes for n = 1, 5, 6, 7, 0 and -3, and 8 bytes for n = 8, 9, 10, 11, 12, 15, 16, 17, 18, 20, 21, 40 and 100; no message for any of them (`RD50`, `RD51`). A constant expression is taken: a named constant and `3+4` (`RD52`); a variable is `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME` and a cascade of messages, a real number `ILLEGAL DATA TYPE` (`RD51`). The same threshold holds for an array, a parameter and a local (`RD52`). The directive `$REAL-PRECISION 15` makes a plain `REAL` 8 bytes (`RD53`: the three data-elements lie at 2264B, 2274B, 2300B).
- **Ours:** `REAL PRECISION (n)` with a constant n is built (`src/planc/fe/parse.c`); a variable n and `$REAL-PRECISION` stay refused by name (BUGS.md B3).

### 2.31 A REAL literal is compared with 0.0 by its first word alone, and arithmetic on two literals is worked out wide (ND-100)
- **Real:** `g < 0.0`, `g <= 0.0`, `g > 0.0`, `g >= 0.0`, `g = 0.0`, `g >< 0.0` load only word 0 of `g` (`LDA I g`, the sign and exponent word) and use the skips and jumps of `a < 0` on an INTEGER (`JAP`, `SKP GRE SA`, `SKP LST SA`, `JAN`, `JAF`, `JAZ`); `0.0 < g` and any other literal go the general way `LDF ; FSB ; SKP DT ...` (`RM03`, `RM08`). `2.0 * 3.0`, `1.5 + 1.5`, `0.1 * 3.0`, `1.0 / 3.0` are worked out at compile time and written as one literal: in a form wider than 32 bits and then cut (not rounded) to 32 bits - `1.0 / 3.0` is `037777 125252 125252`, `0.1 * 3.0` is the cut of the exact 0.3 and `1.0 / 3.0 * 3.0` is exactly 1.0 (`RM07`, `RK02`). A literal in `OUTPUT` is turned into the four words of the output form by the compiler itself and 5RCVD is not called (`RM06`, `RK01`).
- **Ours:** the comparison with 0.0 and the literal in code are built (`emit100_real.inc`); the arithmetic on two literals and the OUTPUT of a literal are refused by name (BUGS.md nd100 D45).

### 2.32 A REAL `**` ends in the four-word form when it is part of a larger expression (ND-100)
- **Real:** `g ** n =: h` is `5RCVD` (g to four words), `5DXI`, `5DCVR` (back to a REAL): 5 ** 3 prints 125 (`RP01`, `RP05`). In `(h + 1.0) ** 2 * h` the result of `5DXI` is NOT turned back: it is copied, h is turned with `5RCVD` and the product is made in the four-word form, `5DCVR` comes last; it prints 180 (`RP06`). The conversion of a four-word number to a REAL is the same routine either way, so the value is right; only the code differs.
- **Ours:** builds `**` as the whole value stored, and as one side of a product in the four-word form, copied (RP06, `real_wide_mul`); a `**` elsewhere in an expression is refused by name (BUGS.md nd100 D45).

### 2.33 PLANC-500 G writes forward references, jump distances and frame sizes as patches (ND-500)
- **Real:** in the NRF file the compiler writes a reference to a label that is not defined yet as the base of the part (`ADA` or `APA` with the position negated, so the field is zero) and goes back when the label is defined: `PMO`, `FMO -n`, `ADI target` (`DCL02`, `DCL04`). The same is done for the frame size of `INIT`, `ENTM` and `ENTS` (written as zero, patched with `ADI` when the routine and its literals are written, before the data-elements declared behind it, `DL01`) and for the two-byte distance of a forward jump (written as `0001`, patched with a two-byte `ADI` of target - field, `JMP03`). Several references to one label are patched newest first (`GEN18`). Every patch starts with `PMO`, also in program mode; when the patches are done the mode the stream was in is set again. Every routine ends with `DMO` and `PMO` also when it is nested (nothing is written in the data, `GEN07`, `BE15`). Declared storage (`INTEGER : a`, a stack array) is `REP n` with `LDI 0`, n up to 127 with a one-byte number and from 128 with four bytes; the gap `.align` leaves is plain zero bytes (`KW01`). Each `MODULE` is its own `BEG` .. `END` with the addresses counted from the start of the module (`GEN09`).
- **Why it matters:** nothing for the program; the domain does not depend on it. It is the reason an NRF made from the a.out object needs marks from the compiler to be the real file.
- **Recorded:** `docs/measurements/emit-nrf-2026-10-20.md` section 4; `BUGS.md` N21.
- **Ours:** copied by `ndlink --emit-nrf` with the marks of `src/planc/be-nd500/emit.c` and `src/planc/be-nd500/jumps.c`: 203 of 203 probes are the real file, byte for byte (`emitnrf_bytes_nd500`).

### 2.34 PLANC-100 F keeps the pair of the left operand of a 32-bit `*`, `/`, `MOD` to the end of the statement (ND-100)
- **Real:** `i * 70000 =: q(i)`: the widened `i` waits in -157, is loaded for the call of `5IMU`, and the pair stays taken: the product goes to -155 and the doubled index to -153. A pair that held a sum of `+`/`-` or an index word is given back at its load (`QS30`, `QS15`). 22 probes.
- **Why strange:** nothing uses the pair again; three words of the frame more than needed.
- **Recorded:** `docs/measurements/product-slot-nd100-2026-10-21.md`; `BUGS.md` D13c.
- **Ours:** copied (`long_muldiv`, `statement`): LX2P, LX2M and QS01 to QS32 are the real object word for word. The same in an IF condition, an OUTPUT number and a call argument (QS40 to QS50). Also: a 32-bit product stored into an INTEGER or INTEGER2 element is cut to its low word (`COPY SD DA`) with no message (QS11, QS12, QS29); and inside an argument that is not the first the left operand is worked out before FREES moves and the product stays in its pair until it is used (QS43, QS48).

### 2.35 PLANC-500 G rounds a set up to a power of two of bytes, and works NOT of a set relation out as a value (ND-500)
- **Real:** the bytes of a set are 4, 8, 16 or 32: 65 to 96 members are 16 bytes, not 12 (SQ27, 19 ranges). A set operator on sets longer than a word takes the result word first and the count word second; the count is free again behind its loop (SQ01 to SQ24). `IF NOT d = e` between two sets is worked out as a value (flag, count, `W4 INV`, test), not folded into the jump (SQ25).
- **Why strange:** the manual says nothing about the size; the value form costs a flag word and four instructions.
- **Recorded:** `docs/measurements/set-temps-2026-10-21.md`; `BUGS.md` A3.
- **Ours:** the size, the order of the words and the free count are copied; SQ25 is open.

### 2.36 The number expression of a `$*` operand wraps at 32 bits without a message, and `RET` in the middle of a program does not end it (ND-500)
- **Real:** `W1 := 99999999999999999999` is 1661992959, `4294967296` is 0, `2147483647 + 1` is -2147483648, `-2147483648 / -1` is -2147483648: no BAD NUMBER, no overflow message (probes `ASE07` to `ASE10`, `ASE22`, `ASE23`). `$* RET` in the middle of the main program compiles to the one byte of `RET` and the program still prints its last `OUTPUT` (probes ASM32, `ASZ25`): why it goes on was not explained (the frame the startup builds is not read).
- **Why strange:** the manual says nothing of the range of an assembler number; a `RET` that does not return is not explained.
- **Recorded:** `docs/measurements/inline-asm500-2026-10-21.md`.
- **Ours:** copies the wrap (`asm500_expr.inc`); `RET` gives the same bytes, so the same run.
### 2.37 A CASE on an INTEGER warns OUT OF RANGE, writes the object, and the oracle then stops (ND-100)
- **Real:** PLANC-100 F gives `OUT OF RANGE` at the CASE for any selector that is not a range from 0 or 1 up to 255: a plain INTEGER or INTEGER2, a record component, an array element, a call, and every expression made of them (`k + 1`, `n MOD 4`, `k * 2`, `k - 1`, `- k`). It writes the object all the same and the object runs. The oracle script stops on a warning, so the first probes (CW6, CW7) had no `.out`; loading the BRF the compiler wrote with the real linker (`run-probes100.sh` on the `.BRF`) runs it. The code is `SAT`/`LDT * 255`, a compare, `COPY SA DX`, `LDX ,X I * table`, `JMP ,X 0` with a table of 256 words whatever the labels are. A selector that can be negative is compared signed and tested for the sign (`SKP DT GRE SA ; JMP else ; JAN else`); one that cannot is compared by magnitude, as a range is. A label outside 0 to 255 has its group written and no table entry.
- **Odd inside it:** `k + (0 - 1)` (a range plus the constant -1) is compared by magnitude, as if it could not be negative, while `k - 1` is signed (CZ5, CY1). `k - 0` writes no subtraction (CZ1). A constant selector from 128 to 255 gets no warning, 0 to 127 and everything outside 0 to 255 do (CU1 to CUF); a constant outside 0 to 255 is a `JMP` to the ELSE group followed by the dead code of a jump that is never reached (CV4, CV5, CU7 to CU9).
- **Why strange:** a CASE on an INTEGER is the plainest use of the statement and the manual allows it; the compiler warns about the ordinary case and the table is 256 words for a CASE of three groups.
- **Probes:** `oracle100/CW6`, `CW7`, `CX1` to `CX9`, `CY1` to `CYT`, `CZ1` to `CZM`, `CU1` to `CUF`, `CV1` to `CV8`, `ES3`. **Recorded:** `docs/measurements/case-integer-nd100-2026-10-21.md`; `docs/be-nd100/case-patterns.md` sections 5 and 6; `BUGS.md` D41.
- **Ours:** copied (`src/planc/be-nd100/emit100_case.inc`, `src/planc/fe/lower.c` `case_int_kind`), the warning too (`src/planc/fe/parse.c` `case_worked_out_100`). `k - 0` is refused by name.

### 2.38 A worked-out side of a set relation is stored in the order of the register numbers (ND-500)
- **Real:** PLANC-500 G works a side that is not a place (`(odds OR evens) = odds`) into a register first, the left side before the right, holds it, clears the flag, takes the count word, and then stores each held register into a new word of the pool of temporaries in the order of the REGISTER NUMBERS, not of the sides: with the left side in W4 and the right in W1 the right side gets the lower word (`W1 =: B.64B; W4 =: B.70B`), with the left in W1 and the right in W2 the left side does (`W1 =: B.74B; W2 =: B.100B`). Only then is the count cleared. The sides are always read through those words, never from the registers.
- **Why strange:** the value is in a register already and is stored only to be read back byte by byte; which side lies lower in the frame depends on which register the allocator happened to give.
- **Probes:** `be/NH06` lines 12 to 14, `be/NH02` line 13, `be/NH01`, `be/NH04`. **Recorded:** `docs/measurements/set-relation-worked-side-2026-11-28.md`; `BUGS.md` PD6.
- **Ours:** copied (`src/planc/be-nd500/regs.inc`, `setrel_worked_store`).

### 2.39 NOT in front of a relation between sets is not folded into the jump (ND-500)
- **Real:** `IF NOT d = e THEN` with two sets: PLANC-500 G works the relation out as a value into a flag word (the whole compare loop with `W SET1 flag`), then `W4 := flag; BI4 INV; W TEST W4; IF = GO`. A NOT in front of any other relation turns the jump round and writes no flag.
- **Why strange:** the loop could jump straight to the ELSE place, as it does without the NOT; the flag word, the load, the invert and the test are extra code.
- **Probes:** `dcl/SQ25` line 9; inside AND and OR the same, on either side, with `=` and `><` (`dcl/SQ28` lines 10 to 13, measured 2026-11-28). **Recorded:** `BUGS.md` A3.
- **Ours:** copied (`src/planc/be-nd500/regs.inc`, `val_jump`, case `IRX_BNOT`).

### 2.40 `$REAL-PRECISION` inside a module is an error, and a STANDARD routine takes no in-value (ND-500)
- **Real:** PLANC-500 G answers `$REAL-PRECISION n` inside a module, in its data part or inside a routine, with `COMMAND NOT PERMITTED WITHIN MODULES` and goes on; only between modules is the line taken. A STANDARD routine with any in-type but VOID (`ROUTINE STANDARD REAL,REAL : si4`, also INTEGER and REAL8) is `ILLEGAL DATA TYPE "<in-type>"` on the heading; the calls of that routine get no message.
- **Why strange:** the manual (RM 11039-11049) does not say where the command may stand, and says nothing against an in-value on a STANDARD routine, which a plain routine has.
- **Probes:** `real/RD58` lines 6, 8, 22, `real/RD60` line 11, `real/RS32` lines 6, 9, 12, `real/RS34` line 5. **Recorded:** `docs/measurements/real8-2026-10-19.md`; `BUGS.md` B3.
- **Ours:** copied (`src/planc/fe/directives.inc`, `in_module`; `src/planc/fe/parse.c`, `parse_routine_type`). What a parameter list behind such a heading does is fault 2.42.

### 2.41 The address of a record inside an element is taken again for every byte of a compare (ND-500)
- **Real:** `rb(2).q = a` and `rb(k).q >< a` (a record inside an element of an array of records, compared with a record of the module): PLANC-500 G puts `W3 := offset; BY RLADDR rb(W3); BY2 LADDR R.4B; W2 =: B.tmp` INSIDE the byte loop, before the load of the count, so the address of the element and of the inner record is worked out again for each byte. The count is then in W4 and the right side's byte in BY2; a data-element index is worked out once before the loop and kept in a word of the frame.
- **Why strange:** the address does not change in the loop; working it out once in front of it would do.
- **Probes:** `be/RK19` lines 19 and 20; the same inside the loop with the side on the RIGHT (`be/RK20`, copied) and on both sides or beside a record inside a record of the module (`be/RK21` lines 18 and 19, `be/RK22` lines 19 and 20, copied 2026-11-30): there BOTH addresses are worked out again for every byte and stored, one after the other, into the SAME word of the frame (`W2 =: B.tmp` for the left side, `W3 =: B.tmp` for the right), so the word is written twice per byte. **Recorded:** `BUGS.md` T8.
- **Ours:** copied (`src/planc/be-nd500/regs.inc`, `addr_side_elem`, `setrel_loop`).

### 2.42 A STANDARD routine with an in-value loses its parameters (ND-500)
- **Real:** after `ILLEGAL DATA TYPE "<in-type>"` on `ROUTINE STANDARD INTEGER,VOID (INTEGER) : sj(x)` (fault 2.40), PLANC-500 G reads the list of parameter types with no message but declares the routine with NO parameters. The list of names behind the routine's name is then `ILLEGAL SYNTAX "("` and `ILLEGAL SYNTAX "<first name>"` (with two names only the first is named) and the rest of the line is dropped; the names are not declared, so a use of one in the body is `ILLEGAL SYNTAX "<name>"`; a call with arguments is `ILLEGAL DATA TYPE "<routine>"`, one message for the statement. Without a list of names (`... (INTEGER) : sj`, called as `b sj`) there is no message beyond the first.
- **Why strange:** the parameter list is read and thrown away; one wrong in-type turns into messages on the names, the body and every call.
- **Probes:** `real/RS34` lines 8 and 14, `real/RS35` (no names), `real/RS36` lines 6 and 11 (two names), `real/RS37` lines 5 and 6 (a name used in the body), measured 2026-11-28. **Recorded:** `BUGS.md` B3.
- **Ours:** copied (`src/planc/fe/parse.c`: `parse_routine_type` sets `params_dropped`, `routine_formal_names` gives the two messages, `infix_call_step` the message at the call).

### 2.43 `REAL PRECISION` with a value that is not constant leaves its `)` to be a name (ND-500)
- **Real:** `REAL PRECISION (m) : qv` (m an INTEGER variable) is `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME`, and `REAL PRECISION (1.5) : qr` is `ILLEGAL DATA TYPE ""`. In both the `)` is not read: the declaration then says `EXPECTS ":" ILLEGAL SYNTAX ")"`, takes `)` as the name with the warning `IDENTIFIER ALREADY SPECIFIED/DECLARED ")"`, gives `ILLEGAL SYNTAX ":"` for the colon, and reads the name behind it as a new statement: `NOT PREVIOUSLY DECLARED "QV"`, then `EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT"` and the warning for `"END OF STATEMENT"`. Seven messages for each line.
- **Why strange:** one bad value in a bracket becomes seven messages, two of them about a `)` and an end of line taken as names; the data-element is never declared.
- **Probes:** `real/RD51` lines 10 and 11 (measured 2026-10-19, in `tests/oracle/MANIFEST` since 2026-11-28). Other kinds of value (a call, an expression with a variable) and the same inside a routine are not measured. **Recorded:** `BUGS.md` B3.
- **Ours:** copied (`src/planc/fe/parse.c`: `parse_real_type` gives the message and leaves the `)`, sets `resume`; `module_item_other` drops the `:`). A value of another kind is still refused by name.

### 2.44 A `%` comment on a `$*` line ends only at the end of the line (ND-500)
- **Real:** on a `$*` line a `%` starts a comment that runs to the end of the line. A second `%` does not end it (`W1 =: m %store it% W ADD2 n,m` is only `W1 =: m`), and a `;` behind it is in the comment too (`W1 := n % a comment ; W1 =: m` is only `W1 := n`). A line that is only a comment is nothing.
- **Why strange:** in PLANC text a comment ends at the next `%`; here it does not. The ND-100 compiler does the same on its `$*` lines (IO22).
- **Probes:** `pre/ASC01`, `pre/ASC02` (2026-11-29, in `tests/bytes/MATCH`). A `%` behind a string is not measured.
- **Ours:** copied (`src/planc/fe/asm500.inc`, parse_asm500). A string before the `%` is still refused by name.

### 2.45 A data-element named `R` is the register R in a `$*` operand (ND-500)
- **Real:** with `REAL : r, s, t`, the lines `$* F1 := r`, `$* F2 * r` and `$* F2 - r` are each `SYNTAX ERROR IN GENERAL OPERAND`; the lines with `s` and `t` compile. The same program with the data-element called `q` compiles with no message and prints `3.750 0.833 1.667`. The same with D registers and REAL8 (ASP07).
- **Why strange:** a declared PLANC name is hidden by the name of a register; the message does not say which name.
- **Probes:** `pre/ASP06`, `pre/ASP07`, `pre/ASP12` (2026-11-29); `pre/ASP89` (a REAL `r` after F1 with each of `:= + - * / =:`, and `F3 := R`) and `pre/ASP90` (the same with D and REAL8), 2026-12-12: every line with `r` or `R` is the message, the lines with `s` compile. `pre/ASP95` and `pre/ASP96` (2026-12-12): a RECORD named `r` gives the same message in every place of `BY SMVTR`, `BY SCOPT`, `BY SSPAN`, `W BLADDR`, `W RLADDR` and in `W1 := r`, `W1 =: r`, `W1 + r`, `W MOVE r,n`, `W MOVE n,r`, `W STZ r`, `W1 LADDR r`, `F1 := r`, `D1 =: r`, `TOS =: r`, `BY SMVTR r,n,5`, `W PLCCN r,n,n`; the same probes with the record named `g` (`pre/ASP88`, `pre/ASP91`) compile with no message and write the record's address. So the type does not matter, only the name. Other register names (`L`, `TOS`) as data-element names are not measured (`B` alone after a W register: ASP31). **Recorded:** `BUGS.md` A1.
- **More (2026-12-12):** `R` alone with NO data-element `R` declared gives the same message (`pre/ASP97`), so the name is read as the register before the symbol table is asked. `R` or `B` at the start of a longer operand (`r+1`, `r*2`, `b+1`) is SYNTAX ERROR IN GENERAL OPERAND; further in (`1+r`, `(r)`, `-r`, `1+b`) it is ILLEGAL EXPRESSION - declared or not (`pre/ASP98`).
- **Ours:** copied (`src/planc/fe/asm500_expr.inc`, a5_expression and a5e_name): `R` alone is SYNTAX ERROR IN GENERAL OPERAND in every word, declared or not; `R` or `B` at the start with `+ - *` glued behind the same; `R` or `B` further in, with no name before it and the end or `)` behind it, ILLEGAL EXPRESSION. Other places of R and B in an operand are refused by name.

### 2.46 A two-bank program has nine zero words in front of the main program and a 1 in the 5INIT block (ND-100)
- **Real:** with `$SEPARATE-DATA ON` the data-elements and the texts (strings, OUTPUT formats) are written in data mode and the code in program mode, each area counted from its own first word. In front of the main program stand NINE zero words (`AFL 11`), where every one-bank object has eight (`AFL 10`); and the word behind the length of the stack in the block behind `JPL I (5INIT` is 1, where it is 0 in a one-bank object (`455, 1, 0` against `455, 0, 0`). The instructions are otherwise the same.
- **Why strange:** the manual (RM 10984-10996) says only that code and data go into separate areas; neither the ninth word nor the 1 is written down, and what uses them is not known (`BUGS.md` nd100 D3 for the eight words).
- **Probes:** `oracle100/TB1`, `TB3` to `TB6` (two-bank, loaded with `PLANC-2BANK-F00`) against `TB2` and `TB7` (their one-bank twins), 2026-11-29. A two-bank program loads with `PLANC-2BANK-F00` in front of `PLANC-1BANK-F00`: the one-bank library then takes nothing and the program file is the same. **Recorded:** `BUGS.md` nd100 D49, `docs/measurements/two-bank-nd100-2026-11-29.md`.
- **Ours:** copied (`emit_data_part`, `print_texts`, `emit_unit` in `src/planc/be-nd100`; `aout2brf` writes DMO/PMO, LRD/LRP).

### 2.47 An INTEGER4 passed to an INTEGER value parameter loses its high word without a message (ND-100)
- **Real:** `p(q)` with `INTEGER4 : q` and `ROUTINE VOID,VOID (INTEGER) : p(v)` compiles with 0 diagnostics; the value is made in A,D as any 32-bit value and the LOW word is passed: `COPY SD DA ; LDX ,B -176 ; STA ,X 6`. With q = 70000 the routine gets 4464 (70000 - 65536). When A,D already hold q (behind `STD I q`) nothing is loaded; else `LDD I q` or `LDD ,B d` first.
- **Why strange:** a narrowing with no range check and no message; a reader of `p(q)` cannot see that the value is cut.
- **Probes:** `oracle100/I4P1` to `I4P6` (behind a store of a constant, loaded from memory, behind a product, `q + 1`, a local, two calls in a row) and `BE05` line 100, 2026-11-29. **Recorded:** `BUGS.md` nd100 D50.
- **Ours:** copied (`call_check_arg`, `call_args` in `src/planc/be-nd100/emit100_routines.inc`).

### 2.48 NEW ... IN goes to 5ERET on an error also when an ON ROUTINEERROR handler is in force (ND-100)
- **Real:** in a main program with `ON ROUTINEERROR DO ... ENDON` in force, every OUTPUT has `JPL * handler` behind its library call, but `NEW node IN heap =: q` has `JPL I (5NEW ; JPL I (5ERET`: an error exit of 5NEW would leave the program without running the handler.
- **Why strange:** the manual makes the handler the group of statements run when a call fails (RM 7549, section 6.8) and does not leave NEW out. Whether 5NEW ever takes its error exit was not measured (a full heap gives NIL, tutorial T1207 prints that).
- **Probes:** tutorial `T1207` (real code 646-647; the OUTPUT before it, 635-636), copied into `oracle100`, 2026-12-23. **Recorded:** `BUGS.md` nd100 D55.
- **Ours:** copied (`new_value` in `src/planc/be-nd100/emit100.c`).

### 2.49 `NIL =: ap` clears only the first word of an array pointer (ND-100)
- **Real:** PLANC-100 F writes `STZ I an` for `NIL =: an` with `an` an INTEGER ARRAY POINTER of the module: only the
  address word of the three-word descriptor is cleared; the lowest and highest index keep what they held. PLANC-500 G
  clears the whole descriptor (`BY BMOVE 0B,ap,14B`, probe `be/BE20` line 52).
- **Why strange:** NIL is the "pointer value that points nowhere" (RM, POINTER) for the whole data-element; after F's
  code MININDEX and MAXINDEX of the NIL pointer still give the bounds of the array it pointed to before. What a
  program reads there after NIL was not measured.
- **Probes:** `oracle100/SW03` (real object in `tests/nd100-golden`), 2026-12-23. **Recorded:** `BUGS.md` nd100 D55.
- **Ours:** copied (`lower_desc_store` in `src/planc/fe/lower.c`: on the ND-100 a store of 0 into the first word).

## 3. The real library and compiler against the manual

The library items 3.1 to 3.8 are from PLANC-LIB-F00 on the ND-500, read from its machine code
and checked by the probes `HSF01` and `HSF02`. The list is `docs/host/measurements.md` section 5,
"Where the real library differs from the manual"; the code with each point is
`src/planc/runtime/planc_io.c` (marked DIFFERS FROM THE MANUAL). **Ours:** the host runtime follows the
real library in all of 3.1 to 3.7 - "a change that makes a routine here agree with the manual
breaks the gate".

### 3.1 A number that does not fit its field (#UTI4)
One blank and width - 1 asterisks: `'I8'` of 123456789 is ` *******`, `'I2'` of -15 is ` *`. The manual (RM 10060) says such a field is filled with asterisks. A width of 1 prints nothing; a width of 0 counts down through every 32-bit number and prints 4294967295 asterisks.

### 3.2 No error exit for it (#UTI4)
RM 9738 promises ROUTINEERROR for errors in the input/output routines. The real routine returns the normal way with a negative count: `'I4'` of 12345 prints ` ***` and OUTPUT gives -4 (`ch04/T0405`).

### 3.3 Width 1 prints the digits anyway, without the sign (#UTI4)
`'I1'` of -15 prints 15; `I1` of 1234 prints 1234 (`ch04/T0401`).

### 3.4 Formats the manual does not have, or has otherwise (#UTI4)
- O and Z print the 32 bits as they are, never a minus sign (the manual has -5 in `'O6'` as 177773, a 16-bit number).
- Z that is too small prints the low digits, no asterisks. Z is taken only as a capital (`z4` of 8 prints `8` in decimal, no field); I, O and B are taken in either case.
- A letter the routine does not know (H, A, L ...) prints the value in decimal with no field (`ch04/T0409`).
- B (raw bytes) is not in the manual at all.
- -2147483648 is printed as its 11 characters whatever the width and the letter.

### 3.5 Text output (#UTBY)
- The manual has A and AL the other way round in one sentence (RM 10241) and right in its table: A puts the blanks in front, AL after.
- A text longer than the width is cut with A; with AL it is cut and FOLLOWED by a star field of `width` characters (`AL17` of 18 characters: 17 characters, a blank and 16 asterisks).
- `$` as a line end fills one position of the width but is two characters (15B, 12B).

### 3.6 BOOLEAN output (#UTBO)
`'Lw'` is w + 1 characters; RM 10261 puts the letter in the right-most of w positions. Any other letter, B as well, prints just the one letter.

### 3.7 The width can take a digit that lies one byte after the format text
The routine that reads the width (`getno`) reads one byte past the end of the format; if that byte is a digit it counts. Where a format text lies in the data therefore matters. `planc_io.c`, `getno`; point 11 of the list.

### 3.8 REMOVE and APPEND end the program
`REMOVE` of a record that is not in the list (an empty list too) ends the program with monitor call 0: no error exit, no handler. `APPEND` of a record already in the list does the same. The manual promises "no error indication" only for NIL and the empty list. Point 12 of the list; the skill file. **Ours:** the entries do not say.

### 3.8a REMOVE of NIL reads and clears the word at address 4 (ND-500)
- **Real:** `#REMV` walks the list comparing each element with the one to remove; the end
  mark of the list is NIL (0), so `NIL =: q; q REMOVE head:link` takes the end for the element:
  it reads the link of "element 0" (address 0 + 4) and clears it (`W3 := R2.0; W STZ R2.0` at
  0959H/095CH of BE19's domain). Under SINTRAN III (lane 2) address 4 lies in segment 0, which is
  no part of the domain: `PROTECT VIOLATION`, trap 36, the program stops (BE19, BE41, BE42).
  Under nd500x the read gives 0 and the write goes through, and the program goes on.
- **Manual:** promises "no error indication" for NIL (see 3.8) - the real library writes into
  a word that is not the program's.
- **Ours:** BUGS.md H18; what the host should do there is the owner's (PLAN.md B5).

### 3.8b NEW without IN heap reads the word at address 4 (ND-500)
- **Real:** `NEW node =: r` with no heap named passes 0 for the heap, and the library reads the
  heap's header at 0 + 4 (`W COMP2 B.20,R.4` at 07ADH of ND01's domain, R = 0). Under SINTRAN
  III: `PROTECT VIOLATION`, trap 36 (ND01). Under nd500x it reads 0 and goes on.
- **Manual:** not read yet for NEW without a heap.
- **Ours:** BUGS.md H18 (PLAN.md B5).

### 3.9 NEW and DISPOSE never call the handler in force (ND-500)
- **Real:** behind `CALL #NEW`, `#DEMAND` and `#DISPOSE` the compiler writes `IF K RET`, also while an `ON ROUTINEERROR` handler is in force; behind an ordinary call it writes `IF -K GO; CALL handler`. In `ch12/T1207` the eighth `NEW node IN heap` in a full array gives NIL and the handler prints nothing.
- **Why strange:** the manual promises ROUTINEERROR (RM 6.8), says `docs/tutorial/new-findings.md` A.8.
- **Probes:** `be/ND01`, `ch12/T1207`. **Recorded:** `byte-differences.md` 36; `docs/be-nd100/nd100-vs-nd500.md` 3b.
- **Ours:** copies it.

### 3.10 PLANC-100 F takes numbers too big for a 16-bit INTEGER without a message - not sure it belongs here
`100000 =: pr.k2` gives -31072, a start value `220000` gives 23392, a range `(0:100000)` is taken; all with `0 DIAGNOSTICS`, the value cut to its low 16 bits. `docs/be-nd100/nd100-vs-nd500.md` 3.1 (probes BE05, BE06, BE11, BE14). The entry does not compare this with the manual or call it a fault.

### 3.11 PLANC-100 F keeps more than a byte in one-byte types - not sure it belongs here
`INTEGER1` and `(0:255)` variables hold and print 300, 1000, 128 where the ND-500 prints 44, -24, -128. `docs/be-nd100/nd100-vs-nd500.md` 3.3, marked there "a reading"; whether PLANC-100 stores them in a whole word was not read. The entry does not call it a fault. Compare 1.24.

### 3.12 PLANC-100 F: division by 0 between constants
`7 / 0` is 1 and `7 MOD 0` is 7 (the compiler's own copy of `5IDV`). The manual gives division by 0 no value (`BUGS.md` D25). `docs/be-nd100/const-patterns.md`; the skill file. **Ours:** gives what the routine gives.

---

### 3.13 `$DATE` has a four-digit year and no leading zero in the day (ND-500)
The manual prints `month dd, 19yy`; PLANC-500 G gives `JANUARY 2, 2026`, `DECEMBER 31, 1999`. `$DATE` is also
not in the compiler's HELP list, but it works. Probe `pre/DT01` (the emulator's clock fixed), the tutorial
program T1509. `BUGS.md` B6; `docs/tutorial/new-findings.md` B.12. **Ours:** the same text.

PLANC-100 F gives the same form (probes `tests/oracle100/DT01` to `DT03`): `JUNE 8, 1988`. The date is the one
of the SINTRAN clock of the machine the compile runs on - the nd100x oracle machine starts on the pack's date,
1988-06-08, and SINTRAN of that pack has no command to set it, so only a day below 10 is measured on the ND-100.
Both compilers: a `$DATE` that stands alone as a statement is `MISPLACED STATEMENT ""` (the name is empty, as for a
number or a string in quotes) and the warning `EXPRESSION DOES NOT STORE A VALUE` that follows is reported on the
line AFTER the `$DATE`, also when a blank line or a comment lies between (probes `tests/oracle/pre/DT02`, `DT03`,
`DT05`, `DT06`; `tests/oracle100-fe/DT04`, `DT05`, `DT08`, `DT09`). Reading a `$` command takes the end of its
line. A string in quotes in the same place stays on its own line (`pre/DT04`, `oracle100-fe/DT06`). `n + $DATE`
is `ILLEGAL DATA TYPE "+"`, one line later too, and so is `n + 'ABC'` on its own line; ours does not give that
error for a string operand (`BUGS.md` A23). **Ours:** the same for the bare statement.

### 3.14 An octal number in a `$*` line wraps at 16 bits without a message (ND-100)
`$* SAA 1000000` is `SAA 0`, `SAA 17777777` is `SAA -1`, `SAA 20000177` is `SAA 127`, `SAA 177777777777` is `SAA -1`
(`IY01` to `IY07`, `IN17`). Only the low 16 bits count, and they must then lie in -200B to 177B; 100005B, 65536B (an
octal number) and 7777B are `ILL. INSTRUCTION/EXPRESSION`. The same family as 3.10. **Ours:** copies it.

### 3.14b A number in a `$*` line wraps at 32 bits without a message, and a data-element with a number is an error (ND-500)
`$* W1 + 99999999999` is `W1 + 11035563777B` (`ASM64`): the low 32 bits of the decimal number, no message. A number
without B is DECIMAL (`W1 := 20` is `24B`, `ASM9`; `ASM63`, `ASM27`), with B octal. Two numbers with `+` or `*` are
worked out (`5+1` and `2*3` are `6B`, `ASM43`, `ASM44`), but a data-element with a number added or taken away
(`W1 := n+1`, `n-1`) is `OPERATION   UPON WRONG DATA TYPE` (`ASM8`, `ASM42`) - the same expression that the ND-100
inline assembler takes as `n` alone (1.27). **Ours:** copies all of it (`src/planc/fe/asm500.inc`).

### 3.15 In the parameters of a call a "," goes on the operand of NOT, AND, OR and XOR (both compilers)
`r4(NOT a4, i)` with `r4` taking (INTEGER4, INTEGER) gets `*** ERROR - INVALID PARAMETER LIST "R4"` (probes `XX6`, `XX61`). It is
not the type: `r2(NOT i, j)` with two INTEGER parameters is the same error, and so is `r2(NOT 5, j)` (XN03, XN07, XN11, XN17). The
operand of NOT is read with the comma behind it, `NOT (i, j)`, which is ONE parameter: a routine with one parameter says `ILLEGAL
DATA TYPE "R1"` (XN35), `OUTPUT(1,'I7',NOT i, j)` says `ILLEGAL DATA TYPE "OUTPUT"` (XN37), `i + NOT j, k` says `ILLEGAL DATA TYPE
"+"` (XN06, XN15), `r2(i AND j, 3)` says `ILLEGAL DATA TYPE "AND"` (also OR, XOR: XN30 to XN32, XN43, XN44), and `NOT i = j, 3` says
`ILLEGAL DATA TYPE ","` (the list holds a BOOLEAN and an integer; XN33). The comma ends the operand of `=` and the other relations,
of IN, of the arithmetic operators and of `NOT` when it is the LAST parameter (`r2(i, NOT j)`, XN14), in brackets (`r2((NOT i), j)`,
XN20) and in an index list (`ia(NOT 1, 1)`, XN36, which gives no message). PLANC-500 G gives the same messages (XN03, XN07, XN13,
XN15, XN18 measured on both). **Ours:** copies it (`comma_list` in `src/planc/fe/parse.c`, `swallowed_list` in `src/planc/fe/types.inc`); XN36 differs
(ours: MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION).

### 3.16 A SHIFT count counts only its low six bits (ND-100)
The shift instruction has a 6-bit count field and the compiler writes `count AND 63` into it for a constant, and
`AND 77B` for any other count, with no test and no message: `i SHIFT 32` is the field 40B (the listing says `SHA SHR 40`; the program prints 5 for
i = 5), `i SHIFT 33` the field 41B (prints 0), `i SHIFT 64` is `SHA 0` (5), `i SHIFT 300` is the field 54B (0); the same for 32 bits
(probes `XD1` to `XDF`, `XJ0` to `XJJ`, `XE1`). The ND-500 manual line is not compared. **Ours:** copies it.

### 3.17 `**` is done in the size of its left side (ND-100)
`i ** 2` is the library routine `5IXI` in 16 bits, `a4 ** 2` is `5DIXDI` in 32 bits, and `2 ** a4` is `5IXI` too:
the constant 2 is a 16-bit base and the result is widened after. The exponent is one word whatever its size
(`COPY SD DA` for a 32-bit exponent: probes `XM2`, `XMD`). PLANC-500 G widens both operands first (`BE05`). What a
product that does not fit the size of the left side gives was not measured. **Ours:** copies the code
(`src/planc/fe/lower.c`, `binary`).

### 3.18 A declaration inside an inner block is not one: the line is a statement (both compilers)
PLANC-100 F and PLANC-500 G read `INTEGER : t`, `INTEGER ARRAY : t(0:3)` and `INTEGER : t := 5` as the first
line of a `THEN`, `ELSE`, `DO`, `FOR`, `INCASE` or handler list exactly as after a statement: `ILLEGAL SYNTAX ":"`
and then the messages of a name that was never declared (probes `FIB02` to `FIB12`, `FIB14`; `FB02` to `FB14` on G).
With `ARRAY` or `POINTER` behind the type word more messages follow on the same line (`ILLEGAL SYNTAX "T"`,
`INCOMPATIBLE DATA TYPES ":"`, `ILLEGAL DATA TYPE ""`; `FIB13`, `FIB15` to `FIB31`): the type word is read as an
operand and then a value of its type by the start-value reader (`docs/measurements/type-word-value-2026-12-11.md`).
`INTEGER POINTER` and `INTEGER POINTER t` make PLANC-500 G stop under nd500x after the first message, with no
summary line (`FB22`, `FB23`); PLANC-100 F goes on (`FIB22`, `FIB23`). Only a set constant (`dset (tue) =: gs`) may stand first in such a list; at the start of a routine body
the same line is `EXPECTS ":"`. **Recorded:** `BUGS.md` B4; `docs/measurements/inner-block-2026-10-18.md`.
**Ours:** copies the first message and the cascade of a plain type word, and since 2026-12-11 the ARRAY and
POINTER messages (`type_value_operand` in `src/planc/fe/parse.c`); FB22/FB23, `INTEGER ARRAY , t` and `INTEGER ARRAY ) t`
are open (`BUGS.md` B4).

### 3.19 INPUT of a REAL leaves nothing of its line for the next INPUT, and reads the old value first (ND-100, PLANC-100 F with PLANC-1BANK)
- **Real:** two INPUTs of INTEGERs or of an INTEGER and then a REAL read one typed line one after the other
  (`NIN3`, `NINC`: `00340012.500` gives 34 and 12.500). After an INPUT of a REAL the next INPUT does not go on in the
  same line: `INPUT(1,'F8.3',g) ; INPUT(1,'I4',n)` with `0012.5000034` typed waits for a new line (`NINB`, the
  program was stopped after 60 s with `USER BREAK AT 11127B`); with the two numbers typed as two lines it prints
  12.500 and 34. The same made `NIN5` (two REALs on one line) look as if it never ended. The manual does not say
  that a REAL ends the line. The compiler also loads the old value of the REAL and makes a REAL8 of it (`LDF I g ;
  JPL I (5RCVD`) before 5INRE writes over the four words (`NIN5` 512-535).
- **Ours:** writes the same code (`input_real` in `src/planc/be-nd100/emit100_input.inc`); what is typed is the library's
  business. The oracle script takes `|` in `%in=` as the end of a line so that such programs can be run.

### 3.20 MONITOR_CALL(503B, ...) gives the error return after a normal read, and a BYTES buffer shifts its parameters (ND-500, MON-CALL-LIB-A00)
- **Real:** the Monitor Call Package (`#MON_P`) hands 503B InputString its fourteen operands as they are (shape 21).
  After the monitor's normal return it tests a word of its own frame that it did not set (MP 08A7), and that word
  decides the error: probe `G503X` read `AB,CD` and RETURN whole (6 bytes) and still took the PLANC error exit with
  ERRCODE 1, then 2 - on SINTRAN III VSX/500 L (lane 2) and on nd500x alike. And as the operands go as they are, a
  BYTES array given as the buffer is three operands (its address and the addresses of its two bounds): every later
  parameter moves two places, so BreakStrat and EchoStrat are taken from data addresses 0 and the upper bound (G503W).
- **Why odd:** the manual's 503B has one buffer parameter and no error after a normal read.
- **Probes:** `G503T`, `G503U`, `G503V`, `G503W` (the BYTES form), `G503X` (the buffer as `ib(0)` of an INTEGER ARRAY:
  one operand). `docs/measurements/moncall-503b-432b-327b-2026-12-01.md` section 1.
- **Ours:** `src/planc/runtime/planc_mon_ndmon.c` `call_raw` does the same (it reads the same frame word).

### 3.21 A line of 151 characters or more is cut at 151, and the rest is read as a new line (PLANC-100 F)
- **Real:** PLANC-100 F reads 149 characters of a line (a tab counted as its blanks). A line of 150 is LINE IS TOO
  LONG and is dropped with its line end. A line of 151 or more: the first 151 places are dropped with LINE IS TOO
  LONG, and the rest, from place 152, is read as a line of its own - with the next line number, counted in LINES
  COMPILED, so every later line in the messages is one higher than in the file. The rest is checked again (150 or
  more of it is a second LINE IS TOO LONG). At exactly 151 the rest is empty and the line end alone is that line.
- **Why odd:** the text of a comment or a statement past place 151 is compiled as code, and the line numbers of
  every later message no longer match the file. PLANC-500 G simply refuses a line of 256 or more.
- **Probes:** `tests/oracle100-fe` LLA151 .. LLF170 (14 in the MANIFEST; LLA300, LLB255 beside them).
  `docs/measurements/planc100-f-line-limit-2026-12-09.md`.
- **Ours:** copied (`src/planc/fe/lexer.c` `line_too_long`, `--target 100`). Not copied yet: a name of more than ten
  characters shown in ten in the message that follows (BUGS.md P38).

## 4. The real compiler stops, traps or never finishes

### 4.1 `ABS` of a set after a text value: the compiler stops (ND-500)
`ABS set =: n` stops PLANC-500 G with no summary line (nd500x prints `[MMU] TRAP: No data capability! domain=1 segment=17 vaddr=0x8800B780`) when a text literal was used as a VALUE earlier in the module (third parameter of an `OUTPUT`). A text used as a format does no harm. `ch13/T1308` stops, `ch13/T1309` (two lines swapped) works. `docs/tutorial/new-findings.md` A.5; `docs/measurements/frontend-2026-10-12.md` 10. **Ours:** the entries do not say.

**Cause (traced 2026-11-23, compile of T1308 against T1309 under nd500x):** the compiler's own fault, a read past the end of one of its table nodes. It takes a node of 7 words (28 bytes; the size is in bits 7-15 of the node's second word) and marks it kind 4 (bits 28-31). The routine at 0x0801A533 then reads word 9 of that node (`W MOVE R.44B,B.34B` at 0x0801A578) and uses it as an index into the table at 0x0800B780 (`W MOVE $1000133600B(R2),B.34B` at 0x0801A5B0). Word 9 lies outside the 7-word node and is never written for it. In T1309 the node comes fresh from the end of the compiler's pool, word 9 is 0, and the compile works by chance. In T1308 the node is taken again from the free list (the search at 0x0800B8E4 finds the 7-word node 0x0801716C), word 9 still holds 0x20000000 from an earlier use, the index makes the address 0x8800B780 in segment 17, and the compiler leaves through its own exit. Every instruction in that chain (allocation, field stores, the read) was read in the trace; none of them is one nd500x is known to get wrong. So no emulator fix and no program change: `T1308` is in the tutorial to show the failure.

### 4.2 An array named `input` (ND-500)
`INTEGER ARRAY : input := (42, 7, 19)` gives the warning for a taken name and `MISPLACED STATEMENT ""` (`ch12/T1211`). Followed by `FOR i IN input DO` the compiler ends with its own trap, twice: `ND 500 TRAP NO. 00000007633B AT ADDR. 01000327565B`, and no summary line (`ch12/T1212`). `docs/tutorial/new-findings.md` A.6. **Ours:** not copied (`parse.c` `name_token`).

### 4.3 Declaring some keywords as names: never finishes (both machines)
**Owner ruling 2026-12-12:** a PLANC language rule - reserved words are not valid variable names. `DCL31` breaks that rule, and how PLANC-500 G behaves after that (the loop below) is not a compiler fault. The evidence below still documents what G does.

Declaring `NIL`, `TRUE`, `OVERFLOW`, `POINTERERROR`, `RANGEERROR`, `ROUTINEERROR`, `STACKERROR` or `INTEGER1` gives the warning and then PLANC-500 G never finishes (no summary line; "a fault of the compiler"). `DCL31`, which declares 40 keywords one per line, gives the warnings of lines 3 to 10 and then loops in line 10 (`BYTES`) on both lanes: the listing repeats line 10's pair `(ADI,4) DATA (#DCLC)+2264B` / `(FMO,4 #DCLC-2264B)` until the run is ended from outside (BUGS.md H18; "ends after 8 warnings" was a misreading of the console, corrected 2026-12-12).

How it loops, read 2026-12-12 in an nd500x trace of the compile limited to the routines named here (`planc500-oracle.sh`, trace through a pipe filtered to 08006A00H-08006E00H, 0800BD00H-0800C000H, 08013202H-08013400H and the trap handler):
- For every declared name the declaration reader passes the entry the name lookup found (local `b.18`) to the routine 08013202H (call at 08006C02H), after the tests at 08006BDDH (`b.14` against 0801146CH), 08006BE8H (bits 30-31 of word +24H) and 08006BF1H (bit 3 of byte +9). For a name that is a predeclared word this is the compiler's own built-in entry: in DCL31 08013FDAH (ALIAS), 08013F76H (ARRAY), 0801467CH (ASSERT), 0801480AH (ASSERTFALS), 08014E12H (BITS), 08013D04H (BOOLEAN), 08014DE2H (BYTE), 08014E42H (BYTES), all inside `PLANC-500-G00:DOM`'s data.
- 08013202H follows the word at +20H of the entry (`w move r.40B,b.34B` at 08013255H) and, for each record on that chain, reads byte +5, byte +4 and word +0 (0801327EH, 0801329CH, 080132FBH, 0801337BH, 08013380H) and puts the record at the head of a list in the table at 0800B514H indexed by byte +4 (08013384H-0801338BH, its old head into word +0). A zero word stops it (08013279H).
- The built-in entries are not records with such a chain. In the domain file word +20H is 0 for ALIAS, ARRAY, ASSERT, BOOLEAN, BYTE; 1 for BITS and BYTES; and for ASSERTFALS, an entry of 18H bytes, it is word +8H of the next entry (RANGEERROR at 08014822H): 00015241H, the halfword 0001 and the characters "RA".
- Pointers 1 and 15241H have no segment number, so each read through them is a protect violation (trap 36, segment 0 has no data capability, as SINTRAN III gives it on lane 2). The compiler's own trap handler (08021A4BH -> 08003A46H) sets the saved R of the register block to the segment of the saved B (`w2 and $F8000000` at 08003B10H, `w2 =: r.10H` at 08003B16H; the block at THA + 114H: trapping P, P, L, B, R as ND-05.009.4 figure 19 and the register table in chapter 2 give them) and returns with RETT, so the instruction runs again with R = 08000000H. Both bad pointers therefore become the same address 08000000H.
- The ASSERTFALS and BITS calls end. In the BYTES call the chain alternates between 00000001H and 00015241H without end (14 rounds traced, the trace then stopped by the filter): each record's word +0 is read from 08000000H and 08013384H writes the list head back into 08000000H, so the next record is always the other one. That is the loop; the listing pair is written again each round.
- Checked on this path against ND-05.009.4: the protect violation, ENTT's data area (figure 41, figure 19), RETT, PUTBI, DIV4, CHAIN (as in BUGS.md H18). No nd500x fault found on it. Lane 2 loops the same way, but it runs the same CPU code, so that is supporting evidence only.

In one lane-2 run of the first pass it waited instead in monitor call 120B WriteToFile (return address 1 411545B) until ESCAPE. Probes `KW07`, `KW09`, `KW12`, `KW16`, `KW25`, `KW28`, `KW32`, `DCL31`. On PLANC-100 F `KW16` (RANGEERROR) ends with ` - ASSERT VIOLATION AT 136747B` and no summary line. `docs/measurements/preprocessor-keywords-2026-10-11.md`; `docs/be-nd100/nd100-vs-nd500.md` 2; `docs/be-nd100/oracle-findings.md`. **Ours:** not copied.

### 4.4 Macros: two shapes that never finish (ND-500)
- An operator character directly in front of `$ENDMACRO` (body line `-&`, `$ENDMACRO` on the next): the compiler reads to the end of the file and ends without a summary line. Probe `MAC24`. **Ours:** refuses that shape with its own message.
- A macro with parameters called without `(`: `EXPECTS "(" ILLEGAL SYNTAX "END OF STATEMENT"`, then never finishes. Probe `MAC05`. **Ours:** the entry does not say.
`docs/measurements/macros-using-2026-10-12.md` 1.2 and 1.4.

### 4.5 Some errors in declarations are followed by no summary line (ND-500)
- An unknown type name in an imported routine's heading: `NOT PREVIOUSLY DECLARED`, five more messages, no summary line (`TYN09`, the chat source CHATXMS; `docs/measurements/frontend-2026-10-12.md` 1).
- A record component with the name of an earlier data-element: the probe never finished (`DCL58`; `docs/measurements/types-2026-10-12.md` 1).
- A module named with a taken name (`MODULE bits`, `convert`, `overflow`) and a main program without INISTACK end with `MISPLACED STATEMENT "ENDMODULE"` and no summary line (`ch05/T0508`, `ch01/T0104`; `docs/tutorial/new-findings.md` B.2, B.3). Not sure these two are a crash: the entry only says there is no summary line.
**Ours:** the entries do not say.

### 4.6 PLANC-100 F never finishes after `ARRAY BOUNDS MISSING`
`IMPORT` of an array without bounds: the two errors, then no summary line in 120 s. PLANC-500 G gives the same two errors and finishes. Probe `oracle100/BE34`. `docs/be-nd100/nd100-vs-nd500.md` 2; `BUGS.md` D18. **Ours:** refuses with a message of its own (no code).

### 4.7 PLANC-100 F never finishes the fragment CHATXMS
8 errors, then it never finishes. CHATXMS is a fragment (it uses a type from another file), so errors are right; the hang is the odd part. `docs/chat/status.md` (the PLANC-100 F table). **Ours:** the same first message.

### 4.8 PLANC-100 F never finishes a constant divided by -2147483648
The loop at 3331B of its `5IDV` copy does not end. Probe `oracle100/KGF` (on no list). `BUGS.md` D25; `docs/be-nd100/const-patterns.md`. **Ours:** gives the quotient, 0 or 1. **PLANC-500 G, measured 2026-11-30** (nd500x, the emulator; `planc500-oracle.sh` with the gate root `~/npc-oracle-root`): it does not loop or refuse. It works the division out while compiling and stores the quotient: `7 / (-2147483647 - 1)` is `W STZ` (0), `(-2147483647 - 1) / (-2147483647 - 1)` is `W SET1` (1), `-7 / (-2147483647 - 1)` is `W STZ` (0), `7 MOD (-2147483647 - 1)` is `W MOVE 7B` (7); 0 DIAGNOSTICS, the program prints `0 1 0 7` (KGF itself on PLANC-500 G: `W STZ`, prints 0). Source of the four-line probe (KGF5): KGF's frame with those four lines, each followed by `OUTPUT(1,'I12',l4)`.

### 4.9 An include file without `$EOF` - not sure it is a fault
The real compiler never comes back from an include file that does not end with `$EOF` (the source ends there). `docs/measurements/frontend-2026-10-12.md` 7; `docs/tutorial/15-compiler-commands.md`. **Ours:** does the same.

### 4.11 A trap inside the compiler after an array named INPUT (ND-500)
Tutorial program `ch12/T1212`: after `INTEGER ARRAY : input := (42, 7, 19, 3, 25)` gave its warning and
`MISPLACED STATEMENT ""` (2.13), `FOR i IN input DO` on line 16 makes PLANC-500 G print
`ND 500 TRAP NO. 00000007633B  AT ADDR. 01000327565B` twice as messages, and it never prints its summary line.
Measured 2026-12-11 under nd500x (`BUGS.md` T17): the compiler reads through a zero pointer (080145E0H, then
in a loop of two routines, 0801ACCEH and 0801AF75H, that call each other with no end); each read is a protect
violation the compiler's own handler takes and goes on from. After about 115 rounds the `ENTS` at 0801AF75H
(= `01000327565B`) overflows the stack, trap 27, and the compiler's handler prints `7633B` = 7600B + 27. Whether
SINTRAN III on the machine lets the compiler go on after the first read is the open point of `BUGS.md` H18.
**Ours:** gives the first two messages and no trap; the program is on `tests/tutorial/TEXT-OPEN`.

### 4.10 `x IN (set OR set)`: the compiler follows a zero name pointer (ND-500)
Probe `ch13/T1311`. The same program with the union stored in a set data-element first links and runs (`ch13/T1310`). `docs/tutorial/new-findings.md` A.7. **Ours:** the entry does not say.

What is seen depends on the emulator. Before nd500x trapped a read of segment 0 (BUGS.md H18) the compile ended with `0 DIAGNOSTICS` and the object referred to a symbol with an EMPTY name, which the linker reported as one undefined entry (`T1311.link`). Now the compile stops with no summary line (nd500x: `No data capability! domain=1 segment=0 vaddr=0x00000024` and more).

**Cause (traced 2026-11-23):** when the compiler writes the reference for the `IN` of a set expression, it takes the name node of the routine to call from word +6 of a node (`W MOVE R.6B,B.54B` at 0x0801ACD6 and again at 0x0801AD64). That word is 0 in both nodes it looks at. It then reads the name through that zero pointer (`W2 GETBF R.44B,$36B,$2B` at 0x0801AE45 with R = 0). Reading through address 0 is the compiler's mistake; the empty name in the old object was what the old nd500x gave for that read. Which compiler step should have filled word +6 was not traced. No emulator fix and no program change: `T1311` is in the tutorial to show the failure.

### 4.12 `d IN (odds OR evens)` in a routine: the compiler stops after the line (ND-500)
Probe `be/NH05` (a parameter `d` tested against the union of two set data-elements of `INTEGER RANGE (0:20) SET`, in a plain
routine). PLANC-500 G prints nothing more after the `COMPILE` command; nd500x logs MMU traps "No data capability"; the summary
line never comes, and the listing stops at the line (the code of that line is partly there). It is the same source form as 4.10, which
produced an object; whether the two differ by the place (main program there, routine here) or by the emulator is not known.
`NH05.diag` is empty, there is no golden object. `docs/measurements/nd500-for-and-nested-2026-10-18.md` 4. **Ours:** compiles it.

### 4.13 A FOR with a variable with sign and a limit without sign compares without sign (ND-500)
`FOR b1 IN 1:u2` with `b1` INTEGER1 and `u2` RANGE (0:255) (also two and four bytes, equal or bigger limit): no `LOOPI`; the
compares are `IF >>` and `IF <<=`. The manual (RM 7146 on) says nothing about it. Not run with a limit above the variable's
range. Probe `be/FX02`. **Ours:** the same code since 2026-10-18.

### 4.14 A set whose range starts at 1 is a set whose range starts at 0 (both compilers' front end, ND-500 code)
`TYPE s = INTEGER RANGE (1:20) SET` is taken with no message and everything is done as for `(0:20)`: 4 bytes (`(1:32)` is 8), the
value v is bit v from the top, the value 0 is a member that can be put in (`s (0, 21)` is taken with no message and sets bits 0 and
21), `NOT` turns all 32 bits (the value 0 and every value past 20 come out as members) with no mask, and `ABS` is the number of bits
the set has room for (32 for `(1:20)`, 64 for `(1:32)`). The object of a program with the range from 1 is the object of the same
program with the range from 0, except the start value. The manual gives the first member as 1 and no room for 0. Probes
`dcl/SL01` to `SL12` against `SM01`, `SM07`, `SM08`; `docs/measurements/set-from-one-2026-10-19.md`. **Ours:** the same since
2026-10-19.

### 4.15 A text in the index list of a name that is no array adds a warning with an internal name (PLANC-500 G only)
`k(1,'I4',n)`, `k('A')`, `output(1,'I4')` and `input(1,'I4',n)` with `k` an INTEGER (declared again as OUTPUT or INPUT, or not) give
the warning `ILLEGAL DATA TYPE "*ELSTR"` and then the error `ILLEGAL DATA TYPE`. PLANC-100 F gives the error alone. `*ELSTR` is a name
inside the compiler. Without a text in the list (`k(1,2,3)`, `output(n)`) there is no warning on either. Probes `dcl/STP01` to `STP10`,
`STD07`, `STD11`. **Ours:** the same since 2026-10-19.

### 4.16 MODULE with no name is "already declared" under its own name (PLANC-500 G only)
A line that holds `MODULE` and nothing else (or `MODULE ;`) gives `IDENTIFIER ALREADY SPECIFIED/DECLARED "MODULE"` - the word is
taken as its own name - and no other message; the module stays open. Probes `pre/CSX16` to `CSX19`, `CSX07`;
`docs/measurements/csx-constant-name-2026-10-19.md`. **Ours:** the same since 2026-10-19. PLANC-100 F not measured.

### 4.17 The warning FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION looks at one part of the list at a time (PLANC-100 F only)
F warns once for EACH range of two constants whose first is not below the second (`1:1`, `3:1`, `REVERSE 3:1`),
whatever else stands in the list: `FOR i IN 1:3,5:5` runs four times and `FOR i IN 3:1,5,6` twice, and both
get the warning; `2:1,1:1` gets it twice. A list of ONE value gets it too, a constant or a data-element
(`IN 5`, `IN n`), and that loop does run once; two values (`5,6`) do not. `3:1` runs no round at all, which the
text "maximum 1" does not say. `0:-5` is read with `:-` as one symbol (`EXPECTS "DO" ILLEGAL SYNTAX ":-"`), so
the range is `0` alone and gets the warning. PLANC-500 G gives no message for any of these (tests/oracle/be BE09
line 180, tests/tutorial/ch21/T2105). Probes tests/oracle100-fe ZF1 to ZF8, ZH1 to ZH8;
`docs/measurements/for-max-one-2026-11-22.md`. **Ours:** the same since 2026-11-22 (ZF5's last message: BUGS.md
B11).

### 4.18 `INTEGER POINTER` read as a value, then the end of the statement or an unknown name: the compiler reads through a zero type word (ND-500)
A line `INTEGER POINTER` or `INTEGER POINTER t` read as a statement (first line of an IF block) gives ILLEGAL
SYNTAX "END OF STATEMENT" or ILLEGAL SYNTAX "T", and then PLANC-500 G stops: no more message, no summary line.
Read in `nd500/planc-500-g00.asm` and seen in the nd500x instruction traces of both compiles: the pointer value
reader (`080091EB`, the piece `08009181`) takes the word's type word from its entry (`080091A9`, entry + 14H); it
is 0 for the end of the statement (entry `0801486A`) and for an unknown name (entry `08011608`), and the class
check `0800B455` reads through it (`0800B45F`, `getbf 4(R1)` with R1 = 0): a read of address 4 in segment 0.
nd500x traps it (`No data capability! domain=1 segment=0 vaddr=0x00000004`) and the compiler's own trap handler
(`08021A4B`) ends the compile. SINTRAN III on nd100x with its ND-5000 traps on reads of address 4 in segment 0 too
(PROTECT VIOLATION, BUGS.md H18); this probe was not run there. PLANC-100 F goes on: `INCOMPATIBLE DATA TYPES "END
OF STATEMENT"` (FIB22) and `ILLEGAL DATA TYPE` with no name (FIB23). Probes tests/oracle/dcl FB22, FB23;
`docs/measurements/type-word-value-2026-12-11.md` section 3. **Ours:** copied on the ND-500 by the compiler only
(`type_value_operand`, `stop_as_the_real_compiler` in `src/planc/fe/parse.c`): the first message, one message of ours
that says the real compiler stops here, and nothing more. The linter and the language server do not stop; they
read on after the first message, as for the quiet leave after malformed tokens (owner decision 2026-10-12;
unit test `diag_text.pointer_stop_is_the_compilers_only`). On the ND-100 FIB22 and FIB23 are copied. PLANC-100 F has the same fault for FIB23 but goes on: its class check
(`4C24`, called from the pointer value reader at `3D75`) reads word 1 of address 0 through the zero type word of T's
entry, which does not trap on the ND-100, finds class 0 and gives ILLEGAL DATA TYPE named by the entry at address 0,
so with no name (measured with breakpoints under nd100x, `docs/measurements/type-word-value-2026-12-11.md` section
3b; BUGS.md B4).

---

## 5. The real linker (ND Linker B01) against its manual and itself

Measured 2026-10-19 with hand-made NRF files (`docs/ndlink/measurements.md` section 14,
`tests/ndlink/order`). "Ours" is `ndlink`.

### 5.1 A module with no END group, a BEG inside a module, groups behind an END
- **Real:** none of the three is a fault to the linker. The end of a file ends a module like END (the names that start with 1EH stay in the table); a `BEG` inside a module only changes the language (LM 8216: "may not be nested"); groups behind an END run as if the module went on, in data mode too (probe `G1`: the byte lands in the program segment at the data load address).
- **Ours:** copies the first three; refuses `G1` by name (`BUGS.md` N8, N12).

### 5.2 A LIB with no DEF
- **Real:** a module whose `LIB ZZ` is never followed by a `DEF ZZ` is loaded with no message and ZZ stays undefined; LM 8249 says it must be defined.
- **Ours:** copies it (probe `F1O`).

### 5.3 Groups over a place that waits, and the definition that adds
- **Real:** the symbol value is ADDED to the bytes the place holds when the name is defined, not written over them; a group that loaded or added over the place before is therefore part of the sum (`D5A` to `D5Q`).
- **Ours:** copies it.

### 5.4 MIS ADD, SUB, MUL, DIV
- **Real:** a division by a symbol of value 0 stops the linker: `*** ND LINKER abortion ***` (`N1J`). A MIS with an undefined symbol drops the operation but writes it into the table entry (OPER 0 to 3).
- **Ours:** copies the entry; stops by name at the division by 0.

### 5.5 LDN with a two-byte count
- **Real:** loads nothing (`BUGS.md` N19b). **Ours:** loads the bytes; open.

### 5.6 A machine byte of 32 to 63 in BEG
- **Real:** the whole domain layout changes (FLAGS 70H, no data part, THA 0; `N10V44`). **Ours:** refuses by name.

### 5.7 A program segment that was never loaded upon
- **Real:** header size 0, not "used", and the message `Program segment 1 not loaded upon, segment not allocated.` although the line above it says `Program: 4B`. **Ours:** copies it.

---

## 6. The file routines: nd500x against SINTRAN III (G7, 2026-10-20)

The compiler is not at fault here: PLANC-500 G writes the same object for both programs on both lanes
(`lane2-probes.sh`: "NRF=same"). The difference is in the monitor calls under the library routines
`#FILO` and `#CLFI` (`BUGS.md` B10 part 2). Not verified: which handler of ndmonlib answers.

### 6.1 FILESIZE after random writes
- `ch19/T1905`: a file of one page made by `CreateFile`, two random writes of a 16-byte record (record 2, then record 0), then `FILESIZE(f)`. **SINTRAN III:** 1040. **nd500x:** 2048. Ours (the real object, run on nd500x): 2048; 1040 since ndmonlib 049fd15. Not measured: why SINTRAN III gives 1040.

### 6.2 CLOSE of a file number that was never opened
- `ch19/T1907`: `CLOSE(77)`. **SINTRAN III:** no error, the program goes on. **nd500x:** the `ON ROUTINEERROR` handler runs with code 90. Ours: as nd500x until ndmonlib 67a0037 (nd500x eedc750), since then no error, as SINTRAN III. Not measured: what the monitor manual says.

### 6.3 What the PLANC-LIB file routines do that nobody wrote down (read from the code, 2026-10-20)
Read with `nd500-dis` from the real domain; ours copies each (`src/planc/runtime/planc_filelib.c`, probes `tests/oracle/filelib/H01` to `H09` equal on nd500x and the host; `docs/measurements/file-routines-host-2026-10-20.md`).
- **A file name or type stops at the first character outside a set.** The copy loop of `#OPFI` takes a character only if it is in a 128-bit set (letters, digits, `:`, `;`, and `"` `(` `)` `+` `-` `.`) and ends the name at the first one that is not. `'H06DATA_X'` opens `H06DATA`; `' H06DATA'` (a blank first) is an empty name (error 47). The manual says nothing of it. A lower case letter is upper-cased (`AND 60H = 60H`, then minus 20H).
- **A name is cut at 149 characters and a type at 4; an empty type is `SYMB`.** `'DATAXYZ'` is `DATA`.
- **Blanks in the access text are skipped, the first two other characters count.** `'R  X'` is `RX` (code 3), not `R`. After the table lookup fails, `READ` and `WRITE` are compared with the whole text, so `'READ'` is code 11 and the monitor of nd500x answers 68. (An earlier note listed `R  X` as code 1; it is 3.)
- **OUTPUT and INPUT work on a word view of a BYTES array.** The library passes the lowest and highest index divided by 4 and the buffer address `address + 4 * (lowest / 4)`. For a lowest index that is not a multiple of 4 (an array `BYTES(5:12)`) the transfer starts before the first element. Measured with lowest index 4 and 8 only (probe H07). The byte count is the length rounded up to even; the value returned is `highest - lowest + 1`, not what the monitor moved.
- **The inner routine of `#OPFI` copies 150 name bytes**, including the bytes behind the terminator 27B. The monitor stops at the 27B, so nothing shows. Not verified: where the inner routine keeps its copy of the type.

---

## Looked at and left out

These come up in the same entries but the entries do not call them faults:
- `ON OVERFLOW` on the ND-100 (tests/oracle100 OV1 to OVQ): the handler is called with `JPL` behind the instruction, and the statement goes on with the A the handler left: `u + v =: g` stores 1000 when the handler is `cnt + 1000 =: cnt`. A product by 2 (`SHA 1`) is tested, `SHIFT` is not. The register memory of the real compiler holds across the test (`STA I g ; AAA 1`, OVJ). Ours copies all of it; no fault, but a program that reads the stored value gets what the handler left.
- `BE06`: a narrow in-value - the real code is right (every caller cuts it). `BUGS.md` C8 round four.
- `BE36`: after a narrow `DIV4` the rest of the register is zero - settled, not a fault. `BUGS.md` C8 round five.
- `PKU02`: `n :=: v.py` leaves `n` as it was - real, manual and ours agree (`:=:` is not an exchange). `BUGS.md` A2.
- `IN03`: `INPUT` into an INTEGER value parameter is refused with `ILLEGAL DATA TYPE "INPUT"`. `BUGS.md` T1 records it as a measured message (ours says "not compiled yet"), not as a fault.
- `ON OVERFLOW` on the ND-500 compiles to a handler nothing calls: "by design, no fault of either compiler" (traps are off by default). `docs/be-nd100/nd100-vs-nd500.md` 3.6.
- A stack array that is too small: no message at all (`ch10/T1014`); the manual says `STACKERROR` is not built in (RM 6.8). The endless loop first seen was made by nd500x, not by the compiler: its ENTS did nothing when the stack was full. The ND-500 control store (CONT-STORE-10611 002421B-002425B) sets the STO status bit and builds the frame past the top of the stack when STO is not enabled; nd500x now does that and the program ends, printing a wrong second number and stopping before its last lines. `docs/BUGS.md` P7.
- A wrong type in an `IMPORT` inside one file is not caught (`ch14/T1406`); the manual compares the pair only when both modules are nested in another (RM 8.3).
- `ERRETURN` with no handler: the ND-500 main program goes on, the ND-100 stops with a message (`BE04`; `nd100-vs-nd500.md` 3.4). Not compared with the manual there.

## Lexer leftovers (C11, 2026-10-19)

- PLANC-500 G, `tests/oracle/lex/LEX114`: `INTEGER : assertfalsex` then `1 =: assertfalsex` (a name whose first ten characters are the keyword ASSERTFALSE) gives three messages and then no summary line: the compiler prints `*EXIT` and `ILLEGAL MODULE TERMINATION` and leaves. PLANC-100 F on the same text (`tests/oracle100-fe/FLEX101`) finishes with `13 LINES COMPILED. 3 DIAGNOSTICS.`.
- Both compilers look a name up on its first ten characters, so `ENUMERATIONX`, `ENDROUTINEX`, `ASSERTFALSEX` are the reserved words; the message shows ten characters (`ASSERTFALS`, `ENDROUTINE`). Any name in a message is shown in ten characters on both compilers, also a user's name of 11, 16 or 40 characters, in NOT PREVIOUSLY DECLARED, ILLEGAL SYNTAX, IDENTIFIER ALREADY SPECIFIED/DECLARED, ILLEGAL DATA TYPE, ILLEGAL OPERAND FOR STORE OPERATOR and the routine name in front of the message (probes NMA1 to NMA6 in `tests/oracle100-fe` and `tests/oracle/dcl`, 2026-12-09).
- Both compilers: `$` followed by a character that is no letter, digit or operator character drops that character together with the `$` (`1 =: a $) 2 =: b` stores both), but `$1` and `$+` are a command word and give INVALID COMMAND for the rest of the line (`LEX96`, `LEX97`, `LEX115` to `LEX124`).
- PLANC-500 G (K2, 2026-12-11): `$` goes on with a run of operator characters, so `+$`, `+$+`, `<$` are one token each and give ILLEGAL SYNTAX "+$" and so on (scanner `08000F6E`; probes `LEX77`, `LEX136` to `LEX140`). The manual does not say `$` can be part of an operator token.
- PLANC-500 G (K2, 2026-12-11): the text writer of the messages (`080039A8`) writes a line end for every `$` in a text and goes on on the next line. So ILLEGAL SYNTAX "+$" is printed as `ILLEGAL SYNTAX "+` and the closing `"` on a line of its own; `+$+` as `"+` and `+"`. The same in the listing file. The `.diag` files of the probes keep only the first line; `tests/unit/test_diag_text.c` compares ours up to its first `$`. Ours keeps the whole text in one message.
- PLANC-500 G (K2, 2026-12-11): `1 =: assertfalsex` gives ILLEGAL OPERAND FOR STORE OPERATOR "ASSERTFALS" and then ILLEGAL SYNTAX "ASSERTFALS" - two messages for one word. ASSERTFALSE has symbol kind 2EH (also OVERFLOW, POINTERERROR, RANGEERROR, ROUTINEERROR, STACKERROR); the store refuses it (`0800F500`), the expression's catcher (`0800E41E`) stops at it at once because kinds 18H-2FH end its skip, so the word is read again as the start of the next statement. PLANC-100 F gives the same two messages (`FLEX101`). Ours copies it (`store_target_refused` in `src/planc/fe/parse.c`).

## INISTACK and standard words used wrong (C9, 2026-10-21)

- PLANC-500 G, `tests/oracle/dcl/STI03`, `STM02`, `STM06`: `INISTACK` followed by `=:`, a number or the end of the statement (second INISTACK of the main program) gives four messages for one mistake: EXPECTS "(" ILLEGAL SYNTAX "x", ILLEGAL SYNTAX "x", EXPECTS ")" ILLEGAL SYNTAX "x", INVALID ARRAY FOR INISTACK INVOCATION "INISTACK". The last names the word, not the token. A number is printed as "".
- `STM07`, `STM09`: `INISTACK (n + 1)` asks for ")" at the "+" and then checks `n` as the array; `INISTACK (stack, n)` asks for ")" at the "," and then reads the "," again as ILLEGAL SYNTAX.
- `STM04`: `INISTACK stack(0)` (a second INISTACK) is taken and the statement gets EXPRESSION DOES NOT STORE A VALUE, as if the INISTACK stored nothing.
- `STL24`, `STL28`: `close(n) =: n` and `dispose(n) =: n` are ILLEGAL DATA TYPE with the word, but `CLOSE(f)` alone with an INTEGER `f` is taken (`file/FI02`). The check is on the store, because the routine has no value.
- `STL19`: `bit_position(n)` with a plain INTEGER prints INVALID PARAMETER LIST "BIT_POSITI", the word cut to ten letters; `bit_size(n)` and `size(n)` take the same text without a message.
- `STD06`, `SMD01`-`SMD25` (2026-12-11): MOD, SHIFT, AND, OR, XOR or IN declared as a data-element (in the module or in the routine) and then written behind a value is read as a call that needs a parameter list in brackets, and the list is refused: `2 mod (3)` gives INVALID PARAMETER LIST "MOD"; `2 mod 3` gives EXPECTS "(" ILLEGAL SYNTAX "" first and then the same. A plain variable in that place (`2 w 3`) gives two NO STORE warnings instead. Built; `docs/BUGS.md` A6.
- `CSX22`, `CSX28`: before the module, `7 RETURN` gives MISPLACED STATEMENT and ILLEGAL DATA TYPE with no warning, and `7 OUTPUT` gives EXPECTS "(" with no warning; but `7 ELSE`, `7 ENDIF`, `7 FOR`, `7 CASE`, `7 WHILE`, `7 ROUTINE` all give the warning first (`CSX23` to `CSX27`, `CSX29`). Only ELSE and ENDIF are built; `docs/BUGS.md` B2.

## Start values of an array of three dimensions (2026-11-23)

- PLANC-500 G and PLANC-100 F, `tests/oracle/be/DA3E` (first form, not kept): `INTEGER ARRAY ARRAY ARRAY :
  cube(0:1,0:2,1:3) := (1,2,...,777)`, one flat list of 18 values, gives ILLEGAL SYNTAX "" and INCONSISTENT
  DIMENSIONS "CUBE". The form both take is one list per dimension: `(((1,2,3),(11,12,13),(21,22,23)),(...))`
  (the probe as it is now). Our front end takes the flat list without a message: `docs/BUGS.md` P6.

## An equivalence of another type or size (DCL09, 2026-11-29)

- **Real, both compilers:** `REAL : rl2 = i2` over an INTEGER, `INTEGER : k = r` over a REAL and `REAL8 : d = i2`
  over an INTEGER are taken with 0 DIAGNOSTICS. The bytes where the other data-element starts are read and written with
  the equivalence's own type and size, nothing converted, and a bigger type runs on into the data-elements declared after
  it. PLANC-500 G, listing of `tests/oracle/dcl/EQR1`: `F MOVE` from and to the address of `i2` (#DCLC-20B). PLANC-100 F
  (`tests/oracle100/EQR1`): `1.5 =: rl2` sets `i2`, `i3`, `i4` to 16385 -16384 0 (the three words of the REAL); `-2.25`
  gives -16382 -28672 0; `REAL8 : d = i2` with `0.5 =: d` sets four words, 16384 0 0 0 (`EQR3`).
- **Odd, ND-100 (`EQR2`):** with `REAL : r := 1.0` and `INTEGER : k = r`, `3 =: k` puts 3 into the first word of the
  REAL (its sign and exponent word, which was 040001B); the program then prints r as 4.000000, as if the exponent were
  counted in fourteen bits with the 040000B offset wrapping round. Whether that is the PLANC-1BANK output routine, the
  floating-point instructions or nd100x is not known (nd100x only, no real ND-100).
- **Odd, ND-100 (`EQR3`):** 0.5 as a REAL8 is the four words 040000B 0 0 0, where the REAL 1.5 is 040001B 140000B 0:
  the top bit of the mantissa of a REAL8 is not stored. Measured only; the REAL8 format is not decoded further here.
- **Odd, ND-100 object (`EQR2`):** the word that holds the address of `r` and `k` (the same address, 456) is there
  twice in the real object: PLANC-100 F keeps one address word per data-element NAME, not per address. The same in
  `EQR1` (`rl2`), `EQR3` (`d`, also for the OUTPUT of `d`) and `DA3D` (`flat = cube`). Each word lies where its name is
  first used. Ours since 2026-11-29 the same (`ir_expr.equiv`, `content_of_name`; `docs/BUGS.md` P5 item 4): the four
  objects are equal to the real ones and are in e2e_nd100.
- **Ours:** the same output on the PC, the ND-500 and the ND-100 (`lower_equivalence`, `src/planc/fe/lower.c`).

### INPUT on the ND-100: three forms measured 2026-11-29 (not faults, the shapes)
- **Real:** `INPUT(1,'I4',ia(i))` is the head of OUTPUT, `JPL I (5INI4 ; JPL I (5ERET ; STA ,B t ; LDX ,B -176 ; LDD ,X 12 ; COPY SD DA ; LDX I i ; STA ,X I ia` (NIN6). Into an INTEGER4: `LDD ,X 12 ; STD I q`, no `COPY SD DA` (NIN7). Into a REAL8: the address of the REAL8 at X+12 and `5INRE`, and NOTHING stored behind the call - no word for the count of characters, which `5INI4` always gets (NIN8).
- **Odd:** the word for A behind `5INI4` is taken even when nothing uses it, as before (NIN1 to NIN4); behind `5INRE` it is not.
- **Probes:** `oracle100/NIN6`, `NIN7`, `NIN8`. **Recorded:** `BUGS.md` D46. A REAL (`NIN5`, 'F8.3' and 'E12.5') did not come back to SINTRAN on the oracle machine with the text typed: not measured.
- **Ours:** the same objects and output.
- **Real (measured later the same day):** into `ia(i + 1)` the index is worked out into X straight behind `5ERET`, BEFORE the
  count in A is saved, and X is then saved too and loaded back for the store: `LDX I i ; AAX 1 ; STA ,B t ; STX ,B t2 ; LDX ,B
  -176 ; LDD ,X 12 ; COPY SD DA ; LDX ,B t2 ; STA ,X I ia` (`NING`). With a constant or a plain data-element as the index the
  index is loaded only at the store (`NIN6`). Into a component of a record of the module the number is stored through X:
  `COPY SD DA ; LDX * r ; STA ,X 1` (`NINF`). **Ours:** the same objects and output (`input_int`,
  `src/planc/be-nd100/emit100_input.inc`).

## The 1987 instruction words in `$*` (ND-500, ASP50 and ASP51, 2026-12-05)

- **Real:** PLANC-500 G takes `W PLCCN`, `W NCPLC`, `BY WHOLE`, `BY RHOLE`, `BY MHOLE` and `BY SSMOV`, each with
  **three** data-element operands, and writes the codes FFFD, FFFE, FE9D, FE9E, FE9F and FE77 (the real object of
  `tests/oracle/pre/ASP51`; the routine is never called). With two operands, `W PLCCN aa,bb` and `BY WHOLE aa,bb`
  are MISSING OPERAND(S); `MHOLE aa`, `W MHOLE`, `W SSMOV`, `SSMOV aa,bb` and `MHOLE`, `SSMOV` alone are
  OPERATION NOT RECOGNIZED (`ASP50`).
- **The manual (ND-05.009.4):** W PLCCN FFFDH (15.15), W NCPLC FFFEH (15.16), BY RHOLE FE9EH (16.26.1) and BY
  WHOLE FE9DH (16.26.2) are '87 extensions with **two** operands. FE9FH is `TOSSP := <operand>`, "special load of
  TOS" (16.30), one operand; the name MHOLE is not in the manual. FE77H, `SSMOV`, is "reserved for future use" in
  the code table. The manual describes no third operand for any of them and no operation for SSMOV.
- **The real ND-500 Assembler 2.15** (January 1982) knows none of them (`docs/measurements/asm500-unknown-words-2026-12-05.md`).
- **What runs them:** nd500x and RetroCore's ND-500 CPU decode PLCCN only, with two operands (their own comment
  notes the three of PLANC-500); NCPLC, WHOLE, RHOLE, FE9F and FE77 are not decoded by either (2026-12-05).
- **The compiler's own table** (decoded from `PLANC-500-G00.DOM` in NDInsight `SINTRAN/ND500-APPS/PLANC-500-G00`,
  offset 334B5H, each entry name, flags word, code): `WHOLE 06C0 FE9D`, `RHOLE 06C0 FE9E`, `MHOLE 06C0 FE9F` - one
  family with one flags word, so one operand shape; then `PLCCN 00C0 FFFD`, `NCPLC 00C0 FFFE`. `SSMOV 0180 FE77` sits
  with `BMOVE 0180 FD20 FE78 FE79 FE7A FE7B`. The name TOSSP is not in the compiler (its stack words are `TOS :=` FDBD
  and `TOS =:` FDC9).
- **FE9F, two meanings:** the manual's TOSSP (one operand) against the compiler's MHOLE, the third NUCLEUS hole
  operation. MHOLE is a NUCLEUS name in NDInsight's ND-5000 references (with SEND, RECVE, GETINF), and the NUCLEUS
  move call has three functions: read, write, insert. ND-5000 microcode B30 (supporting evidence only, not proof for
  the ND-500) has WHOLE's entry going to a routine `MHOLE` with a three-way table `MHOLE_READ`, `MHOLE_WRIT`,
  `MHOLE_INSE`, and a separate "load TOS special" entry `LOATSP`; its link from the code FE9F to the TOS routine was
  made by matching names with the manual, not from the machine. Inference, medium confidence: the code was given out
  twice - the compiler knows a design with three hole instructions, the 1987 manual gives FE9F to TOSSP.
- **Not known:** what a real ND-500 does with FE9F; what the third operand of the hole words and of PLCCN and NCPLC
  is (perhaps the NUCLEUS function code or a length - a guess); what FE77 does. What would settle it: the only real
  ND-500 control store (`CONT-STORE-10611.DATA`: does FE9F reach a hole or a TOS routine), an older ND-500 manual or
  the NUCLEUS programmer's manual, or a real ND program that uses FE9F.

## ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN: what ends a routine (RRQ1 to RRQ3, 2026-12-09)

PLANC-100 F and PLANC-500 G give the same warnings, on the line of the `ENDROUTINE` (probes RRQ1, RRQ2,
RRQ3 in `tests/oracle/dcl` and `tests/oracle100-fe`; NMA6). The check looks only at the shape of the
last statement, not at where the program can go:

- **A loop never ends the routine,** even `DO` / `1 RETURN` / `ENDDO`, which can only be left by its
  RETURN; the same for `DO WHILE` and `FOR` with a RETURN inside (RRQ1 r4 to r6). A `GO` as the last
  statement gets the warning too (r11).
- **A CASE ends the routine when every INCASE group, and the ELSE group if there is one, ends with a
  RETURN** - also without ELSE (r8). F then gives REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE
  PARTS twice for the same CASE, and still no RETURN warning.
- **ERRETURN with no value does not end the routine, RETURN with no value does.** In a routine with an
  out-value both give ILLEGAL DATA TYPE; after `ERRETURN` the RETURN warning follows (RRQ2 t9), after
  `RETURN` it does not (TYP09 q6).
- A body with no statement (empty, or only a nested routine) gets the warning (r1, RRQ3 o1); a
  statement after the last RETURN gets it (r12). Every out-value type measured gets it (RRQ2: BOOLEAN,
  INTEGER1, INTEGER2, INTEGER4, REAL, enumeration, pointers, BYTE).

Not measured: a handler (`ON ... DO`) or a labelled RETURN as the last statement; our front end gives
no warning for them.

## A parameter of the caller as a WRITE or READ WRITE argument (RWA1 to RWA4, RWB1 to RWB11, 2026-12-10)

Measured the same on PLANC-100 F and PLANC-500 G. When an argument is a
formal parameter of the calling routine (or of a routine around it), its access must hold the access
of the parameter it is given for; a value parameter counts as READ. Else the call gets ILLEGAL DATA
TYPE with the name of the routine called (`"P"`, `"VTWRIT"`), not the WRITE message:

- for a READ WRITE parameter: a value, READ or WRITE parameter is refused (RWA1);
- for a WRITE parameter: a value or READ parameter is refused (RWA2);
- for a READ parameter: a WRITE parameter is refused (RWA3);
- a local, a module data-element and an array element are taken everywhere.

The same twelve pairs (value, READ, WRITE, READ WRITE parameter of the caller passed to a READ,
WRITE and READ WRITE parameter) for each type, RWB1 to RWB11: BOOLEAN, INTEGER1, INTEGER2, INTEGER4,
REAL, an INTEGER POINTER and an enumeration are refused exactly as INTEGER. BYTES (RWB6), a record
(RWB7) and a whole INTEGER ARRAY (RWB10) get no message for any of the twelve: for them the access
of the caller's parameter is not looked at. A set was not measured.

A number, an expression and a named constant for a WRITE or READ WRITE parameter get INVALID ACTUAL
PARAMETER, FORMAL PARAMETER DECLARED AS WRITE. The odd part is the message: the
refusal of a parameter has nothing to do with its type, it is the same rule as a store into a
parameter that is not WRITE (`... =: n`, also ILLEGAL DATA TYPE, BE25). What the manual says about it
was not read for this. The way round is a local: `n =: cnt` and pass `cnt` (SCREEN.PLNC
wText, as ND's own 5WTEXT).

## A statement refused before the module still runs (CSX22 to CSX28, 2026-12-11)

PLANC-500 G, read in `nd500/planc-500-g00.asm` and followed in nd500x traces. Before the first
MODULE a statement gets MISPLACED STATEMENT and is then carried out all the same: the catcher of
the module's statement list resumes behind the order check in parse states 1 and 2 (`0800463A`,
`08004692`). So one wrong line gives the messages of two readings: `7 FOR` is MISPLACED STATEMENT
"", the warning, MISPLACED STATEMENT "FOR", and then the FOR's own ILLEGAL SYNTAX and EXPECTS
"ENDFOR" on the next line (CSX25); `7 WHILE` gives MISPLACED STATEMENT "WHILE" and WHILE NOT INSIDE
LOOP for the same word (CSX27).

`7 RETURN` before any routine: RETURN after a value takes the versions of the routine being
compiled (`08008E7C`, `0800F2D7`); with no routine that word is zero, the version check reads the
entry at address 0 and gives ILLEGAL DATA TYPE with no name (`0800A74A`; trace: `r` is 0 at
`0800A727`). Inside a routine without an out-value the same line names RETURN (TYP09).

## A REFERENCE routine inside a routine does not work (AQ07, 2026-12-11)

PLANC-500 G, probe `tests/oracle/be/AQ07` (BUGS.md C22). `ROUTINE REFERENCE VOID,INTEGER (INTEGER) :
inner(k)` declared inside `outer(m)`, body `k * m RETURN`, called `inner(3) RETURN`: 0 diagnostics,
but the program prints an empty line where 12 is expected. The listing shows why the two sides do
not fit: the routine is made as a routine inside a routine (`ENTD; L =: B.34B:S`, reads
`W1 := IND(B.40B)`, leaves with `CLRK; JUMPG B.34B:S`), while the call is made as a REFERENCE call
(`W MOVE 3B,B.50B:S; CALL inner,1B,B.50B:S; IF K RET`). The user guide warns of it (UG 10031: "not
executed correctly"). Ours, on the ND-500: copies it byte for byte, so our program prints the same
empty line (`be/AQ07` in `tests/bytes/MATCH`, 2026-12-11). On the host and in .snx the manual is the
rule: refused by name ("a REFERENCE routine inside a routine on the host"). PLANC-100 F with the
same source (tools/oracle/planc100-oracle.sh, 2026-12-11): 0 diagnostics, and the program prints
`12` - the fault is PLANC-500 G's only. Ours refuses REFERENCE on the ND-100 (not measured further).

## Three sources the compiler never finishes (QD24, QD56, QD33, QE34, 2026-12-11)

PLANC-500 G under nd500x, plan C13. No summary line in any of them, so none is in the MANIFEST.

- An enumeration name used in two ENUMERATION lists (QD24) or twice in one list (QD56): nine
  messages on the line (ILLEGAL SYNTAX "<name>" first), then the compiler runs on with no more
  output until the oracle's time limit stops it.
- `ABS` of a set (QD33: `OUTPUT(1,'I8',ABS s1)`; QE34: the same after a set constant): the compiler
  ends with no message and no summary line (nd500x reports the program as exited). So what ABS of a
  set gives (manual: the size of the base type, RM 5713 and 5734) cannot be measured on PLANC-500 G.

Ours gives the nine messages of QD24 and QD56 and stops normally; for `ABS` of a set ours gives no
message. Not copied: a compile that never ends is not a behaviour to build.

## A GO into a USING block, and misspelled words that stop the compile (QK06 to QK08, QK12, 2026-12-11)

Plan C13, seventh round.

- A GO from outside a USING block to a label inside it (QK12): PLANC-500 G takes it with no
  message; `f + 10 =: f` after the label leaves v1.f at 1, so the record of the USING is not set
  up when the block is entered that way. PLANC-100 F gives ILLEGAL SYNTAX "USING" and QUALIFIER
  REQUIRED FOR THIS RECORD COMPONENT "F" on the same source. Ours gives no message and the host
  program stops (BUGS.md B12); not copied, as what the real program wrote was not looked at.
- `INITSTACK stack`, `INSTACK stack` (QK06, QK07) and a routine ended with `ENDROUTIN` (QK08):
  the messages come (NOT PREVIOUSLY DECLARED, EXPECTS ":", INISTACK INVOCATION MISSING,
  MISPLACED STATEMENT "ENDMODULE"), then neither compiler prints a summary line. So these probes
  are not in the MANIFESTs. Ours gives the same messages and stops normally.

## Odd things met in C13 round 8 (QK19 to QK44, 2026-12-11)

- `EXPORT (` followed by any word but SYSTEM (QK19): the word is dropped with no message and the
  token after it is read as the first exported name, so `EXPORT (COMMON) xs` gives ILLEGAL SYNTAX
  ")" (PLANC-500 G 08005D80-08005DC3, the text compared with "SYSTEM" only; the same messages on
  PLANC-100 F). IMPORT knows both SYSTEM and COMMON. Copied.
- After that, `xs` is read as an unknown type, and the later `INTEGER : xs` gets only the warning
  IDENTIFIER ALREADY SPECIFIED/DECLARED: every later use still finds the unknown type, so the
  data element can never be used (QK19). Copied for this shape.
- `@` or a character constant (`##`) as a routine name (QK21, QK25): ERROR IDENTIFIER ALREADY
  SPECIFIED/DECLARED, named after the last name the symbol reader looked up, the ":" before it
  (080070D9 calls 0800514A with the entry for an unknown name). Both compilers. Copied.
- A malformed routine name (`&&`, QK20) leaves the heading before the routine is entered, so the
  body is read as module statements and the ENDROUTINE is MISPLACED STATEMENT. Copied.
- A compiler command inside the parameter list of a macro call (QK30, QK42 to QK44, PLANC-500 G):
  the command is carried out, the rest of its line (the closing ")" too) is lost, and the list goes
  on on the next line. Not copied yet (BUGS.md B12).

## An index list behind ADDR or a pointer (PLANC-100 F, K5, 2026-12-11)

- **Real (PLANC-100 F):** ADDR takes the name alone, and an index list behind it is an index of the pointer ADDR gives. Any `(` behind a pointer (`ADDR ia(2)`, `ADDR n(2)` with n an INTEGER, `ip(2)`, `(ADDR ia)(2)`) reads the first index and then gives ERROR MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION, though the operand is no array; the rest of the statement is not read (`ADDR ia(2,3,4)` and `ADDR ia(2)(3)` give that one message), the next statement is. A fault in the first index is given instead (`ADDR ia(zz)`: ILLEGAL SYNTAX "ZZ"); `ADDR ia()` is ILLEGAL SYNTAX ")". PLANC-500 G answers the same sources with ILLEGAL SYNTAX ")" and other messages (`docs/measurements/planc100-f-vs-g-2026-10-18.md`). Probes FADP01 to FADP13, FDCL50, FADQ01 to FADQ11 of `tests/oracle100-fe`.
- **Ours:** copied for the ND-100 target (`parse_postfix` and `prefix_one_param` in `src/planc/fe/parse.c`).
- **Real (PLANC-100 F):** behind `IND(ip)` (ip an INTEGER POINTER) an index list is read as a list and then the statement gets ERROR ILLEGAL DATA TYPE with no name, as `3 =: n(2)` does: `IND(ip)(2) =: n`, `n2 + IND(ip)(2) =: n` and `IND(ip)(2).x =: n` give that one message, `IND(ip) (2` gives EXPECTS ")" first, `IND(ip)(zz)` and `IND(ip)(2,zz)` give ILLEGAL SYNTAX "ZZ" alone; a statement behind `;` is read on (FADQ12 to FADQ18). **Ours:** copied for the ND-100 target (`prefix_one_param`); PLANC-500 G not measured.
- **Real (PLANC-100 F and PLANC-500 G):** a record component with the name of a CONSTANT gets the warning IDENTIFIER ALREADY SPECIFIED/DECLARED, and then the name is still the constant: `k1 =: n` has no message, `6 =: v.k1` is IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT "K1" (F probes FDKQ01, FDKQ02; G: DCL58 line 17 has no message). A component named like a data-element or a routine takes the name over (QUALIFIER REQUIRED, DCL58 lines 16 and 18). On F the component named like the CONSTANT takes no word in the record: a record of `a1`, `k1`, `c1` is 2 words with `c1` at word 1, the same record with `k2` is 3 words with `c1` at word 2 (the BRF of FDKQ05 and FDKQ06). **Ours:** copied for the ND-100 target (`declare_find_old`, `declare_how`, `postfix_field`; message PLANC079); on PLANC-500 G the layout is not measured (G never finishes DCL58) and G is left as it was.
- **Real (PLANC-100 F, PLANC-500 G the same for DCL05):** a run of operator characters that is no operator (`[`, `]`; `{` is folded to `[`) where a statement starts at the outer level of a module is read like a name that is not declared: NOT PREVIOUSLY DECLARED "[", then the type of an unknown declaration. A `:` behind it is taken; otherwise EXPECTS ":" and the word there is the first declared name. The declared names are a LIST: each `,` takes one more word, a name that is not declared or another such run silently, any other word with the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "<word>" (a number is named ""). The list ends at any other word, which starts the next statement on the same line. An array start value that begins with such a run or with a name that is not declared (`INTEGER ARRAY : ia(1:3) := [1,2,3]`, `:= qz`) gives ILLEGAL SYNTAX "<word>" and leaves the word, which then starts the next statement: that is the nine messages of DCL05 / FDCL05. A plain INTEGER with `:= [7]` gives the one message. Probes FDCL05, FDCL06, FDLV01 to FDLV22 of `tests/oracle100-fe`. Read in F's code (word addresses of bank 1, traced with `nd100x -t`): the word reader 514B looks a run of operator characters up in the operator table (5182 calls 50AA); with no entry it takes the symbol record of an unknown name (2EE1) and kind 01 (5186-518D), so `[`, `]` and `qz` are the same to the parser. The array start value reader 3C10 takes a list only behind `(` (3C3E-3C41); any other word is put back (54AF) and 54E8 asks for a string (3C66-3C68); it is none, so ILLEGAL SYNTAX "<word>" (5573-5574, raiser 2025) and the word is put back once more (554A): so on F a number, a declared name, a keyword, `-`, `#A` and `1.5` give the message too (`:= 7` FDLV19, `:= stack` FDLV20, `:= INTEGER` FDLV21); a string start value does not reach 3C3E. The declared-name loop: after a name the next word is read (2DB5); a `,` (2DB7) reads one more and goes round for it (2DBA-2DC9, back to 29D8); another word is put back (2DC4) and ends the list. A `,` at the end of a line skips the line end (2DBC-2DBE): the first word of the next line is the next name (FDLV22). **Ours:** copied (`declare_init`, `unknown_type_statement`, `misplaced_value` in `src/planc/fe/parse.c`); the wider start value rule and the `,` at a line end for the ND-100 target only (PLANC-500 G was measured for `[`, `]` and an unknown name only; a `;` behind the `,` not measured). Not copied: a line `[1 2]` alone at the outer level ends F with ` - ASSERT VIOLATION AT 136747B` after three messages (a fault, as KW16; not in the MANIFEST).
- **Real (PLANC-100 F):** DCL31 (40 keywords declared as data-elements) ends after the fourth warning with ` - ASSERT VIOLATION AT 136747B` and no summary line, as KW16 does (section 4); probe FDCL31. **Ours:** not copied, as for KW16 (section 4): ours gives the same four warnings first and then goes on to the end; FDCL31 is not in the MANIFEST of `tests/oracle100-fe` because that test compares finished probes only.
- **Real (PLANC-100 F):** a message inside an IMPORT makes the next routine of that IMPORT a routine with a body. Read in `nd100/PLANC-100-F00.PROG` (word addresses of bank 1) and traced with `nd100x -t`: IMPORT (2555) sets the parse state (data cell 1BE3) to 4 at 2558-2559; the message raiser (2025) puts it back to 1 when it is 4 or 5 (202F-2038), for every message; the routine declaration (2E95) takes the declaration path only in state 4 (2F7E-2F81), otherwise it reads the heading of a definition (state 2 at 3047-3048), and the lines after it are that routine's body. So FTYN09 (`IMPORT (ROUTINE VOID, xraddr (BYTES) : xraddrof)`) gives NOT PREVIOUSLY DECLARED "XRADDR" and then what `ROUTINE VOID, VOID (BYTES) : xraddrof)` gives at the outer level: EXPECTS "(" ILLEGAL SYNTAX ")" (305B-305E), IDENTIFIER ALREADY SPECIFIED/DECLARED "XRADDROF" (the parameter loop finds no new name, 3064-3069, raiser 20B6), MISPLACED STATEMENT "INISTACK" in the program declared inside it, MISPLACED STATEMENT "ENDMODULE" inside the routine. Then F reads on past the end of the source and never finishes (the shell lane stops it waiting for input; after `EXIT` it says ILLEGAL MODULE TERMINATION). Also measured: the end of a heading asks for the end of the statement (3147-315A, ILLEGAL SYNTAX "<word>", the word left) and the body's statement list says ILLEGAL SYNTAX "<word>" once more (1CB1-1CD5); `PROGRAM : main` among the declarations of a routine is a routine declared inside it with no message (299F takes PROGRAM as a type of class B). Probes FTYN09, FTYN21 to FTYN26 (IMPORT forms), FRHD01 to FRHD07 (the heading forms at the outer level) of `tests/oracle100-fe`. **Ours:** the messages copied for the ND-100 target (`import_reads_definition`, `parse_routine`, `stmt_list_statement` in `src/planc/fe/parse.c`; checked in `t_texts_match_planc100` without the summary line); the never-ending read is not copied: ours ends at the end of the source. PLANC-500 G gives one more warning on TYN09 (ILLEGAL SYNTAX "MAIN" on line 5); its code was not read and G is left as it was.
- **Where ASSERT VIOLATION AT 136747B sits (PLANC-100 F):** 136747B is BDE7, a `JPL I` to EE9A, the routine that prints ` - ASSERT VIOLATION` (its text lies at byte EE8E*2 of bank 1). BDE7 is reached from BD1B and BD1D: a routine that packs a record into a byte buffer (`SBYT` into the buffer at B-155) checks its record code (B-156) against 0..77B and jumps to BDE7 when it is outside, otherwise it goes on through the table at BD1E-BD20. BDE7 is also the table entry of record code 0 (BD1E-BD20). Measured with `nd100x -t` (record code in B-156 at BD18): the line `[1 2]` alone brings 4081h and FDCL31 4ED4h, both above 77B (BD19-BD1B); KW16 brings 0 and gets there through the table (BD1C-BD20). Where 4081h and 4ED4h come from was not read.

## Doubtful spec rows, round 9 (QL probes, 2026-12-11)

- **Real (PLANC-500 G and PLANC-100 F):** `$EN-MA` does not close a macro, though `$endm` and `$MA` are taken as cut names (QL04, QL10, QL12). A macro left open, by `$EN-MA` or by no `$ENDMACRO` at all, makes the compiler end with no message and no summary line (QL05, QL09, QL11): nothing says the rest of the file was swallowed. **Ours:** refused by name.
- **Real (PLANC-500 G):** two routines in two nested modules of one compilation under the same ALIAS link with no linker message, and each call reaches its own routine (QL21, prints 7 8), against RM 9460 ("cannot be both nested"). **Ours:** nested modules refused by name on the host.
- **Real (PLANC-500 G and PLANC-100 F):** `MONITOR_CALL` with a parameter short, one too many, or a REAL parameter is taken with no message (QL08), and its VOID out-value can be stored (`MONITOR_CALL(11B, tm) =: g`, QL06). **Ours:** the same messages (none); the stored form is refused by name on the host.

## POLY in inline assembly: the listing loses step, and no check of the degree (ASP80 to ASP82, 2026-12-11)

- **Real (PLANC-500 G):** `Fn POLY x,m,cm,...,c0` (ND-05.009.4 section 12.3: the degree m must be a positive constant below 256, and m+1 coefficients follow) is taken with no message whatever m is and however many operands follow: `F1 POLY fa,fb` (a data-element as the degree, no coefficient), `F3 POLY fa,2,fb` (degree 2, one coefficient), `F4 POLY fa,0,fb,fc,fd` (degree 0, three coefficients), `F3 POLY fa,-1,fb`, nine operands, and ten to forty operands (`F1 POLY fa,1,fb,fc,fd,fa,fb,fc,fd,fa`, `D1 POLY da,9,...` with twelve, `F1 POLY a,a,...` with 13, 16, 20, 25, 30 and 40; probes ASP117, ASP122, 2026-12-12 - more than forty was not tried). The object holds the opcode and exactly the operands written (`tests/bytes/golden/ASP80.NRF`, `ASP82.NRF`). What the ND-500 does with such a line at run time was not run. **Ours:** the same bytes (`src/planc/be-nd500/emit.c` raw_long_written_line), no message, as the real one.
- **Real (PLANC-500 G):** its own listing (`NAME.LIST`) prints a POLY line with a data-element or a negative number as the degree with UNREASONABLE NO. OF OPERANDS behind it, and from there decodes the bytes that follow as other instructions (ASP80 lines 14 and 15, ASP82 lines 22 and 24 and those behind them; ASP82 line 12 has degree 6 and six coefficients, and the listing takes the first bytes of line 13 as the seventh, printing line 13 as `W1.` and `D1 LIND` with no message: `IF = GO`, `W4.`, `INIT` where the next POLY stands). The object itself is right. So the bytes of POLY are read from the NRF, never from the listing. **Ours:** not copied (ours writes no listing).

## BYTES "= other" longer than the row or record it lies on (PLANC-100 F, D8, 2026-12-11)

- **Real (PLANC-100 F):** `BYTES : w(0:n) = other` over a row of bits or a packed record shorter than the BYTES is taken with no message. The BYTES takes no place of its own; its bytes past the end of `other` are the bytes of the data-elements declared after it, read and written with the plain BYTES code (`SAX n ; LDT * ; LBYT` / `SBYT`). Probes in `tests/oracle100`: PKQW (`wa(0:5)` over `pa(0:15)`: wa(2) to wa(5) are the INTEGERs k and m behind the row, `7 =: wa(2)` changes k), PKQX (`ww(0:11)` over an 8-byte record: ww(8), ww(9) are k), PKQY (`wm(0:5)` over the row of two dimensions `pm(0:2,0:9)`, 4 bytes: wm(4), wm(5) are j), PKQZ (`wb(0:4)` over `pb(1:16)`: wb(4) is the first byte of the next row; `wc(0:2)` over `pc(0:9)`: wc(2) is the top byte of k). So a store through such a BYTES silently changes other data-elements. PLANC-500 G reads past the row too (PKU11 prints 73 54 there), its code for it not measured. **Ours:** copied for the ND-100 target (`lower_equivalence` in `src/planc/fe/lower.c`); on the ND-500 refused by name.

## TYPEOF that finds no data element, where an operand is wanted: MISPLACED STATEMENT with no word (K4P86, K4P96, 2026-12-12)

`TYPEOF 5`, `TYPEOF (5)`, `TYPEOF undec` as a statement after another statement (parse state 4). The
type reader's TYPEOF part (`0800815E`) reports `(`, the name and `)` and gives type 0. The value
reader of the operand (`08009377` from `0800E72A`, then `08008C70`, `08008D5B`) reads the class
through that type at `08008D63` (getbf 4 of R, R = 0). Under nd500x the read traps, the compiler's
own trap handler (`08003A46`) runs and the read is done again with R = `08000000`: class 0, which
the jump table `08009E68` sends to `08008E35`, MISPLACED STATEMENT named by the type entry 0, so the
message has no word. Seen in an nd500x trace of the compile. PLANC-100 F prints the same. Copied in
`parse_typeof_operand` (parse.c). Not checked on a real ND-500: what the trap does there.

## IF with a comparison at module level: ND 500 TRAP NO. 7634B, twice, and no summary line (K4P112, 2026-12-12)

- **Real (PLANC-500 G):** `IF a > 1 THEN ENDIF` among the declarations of a module (no routine before
  it) gives MISPLACED STATEMENT "IF" on its line, and at ENDMODULE
  `ND 500 TRAP NO. 00000007634B  AT ADDR. 01000004210B` twice; the summary line never comes. Measured
  2026-12-12 under nd500x (`planc500-oracle.sh`, trace with `TRACEF`): the code generator asks for the
  work place of the comparison (`0801C9E4`, call at `0801CB1B` to `08013202`, which calls the pad
  routine `0800CE90`) with a type pointer of 0; the read `w1 := r.44B` at `0800CF02` is a protect
  violation (address 24H), the compiler's trap handler takes it and the read is done again with
  R = `08000000`. Later a call at `0800BD8F` (from `0800CD3A`) comes back with the error flag K set and
  I1 = -1; each routine above it (`0800CD40`, `080135B0`, `0801CB21`, `0801C9CC`) passes the K on with
  `ifkret`, until the `ifkret` at `08000888` (= `01000004210B`) in the outermost frame has no frame
  to return to: nd500x reports "IFKRET ... Stack underflow (PREVB=0)", trap 28 (7600B + 34B). It
  happens twice. Read 2026-12-12 (trace, register values): the operand `0801C9E4` hands on (word +8
  of the entry `08016BB0`, `0801C9FC`) is the item at `08016A30`, class DH, made by the declaration
  reader for `INTEGER : a` (`0800654B` -> `0800B79A`); its word +14H, where `0800CE90` takes the type
  (`0800CF00`), is 0. The data element `a` itself (`080169FC`) has +14H = `08013CA4`, and with it the
  same `0800CE90` ran without a trap while the declaration was read. Why `0801C9E4` takes the item
  and not the data element is not read. `0800BD8F` is in `0800BD40`, which takes an entry out of a
  name table: bucket from the first two characters of the name (bit 0 of byte +9 set: (first shifted
  3) XOR second, AND 7FH; else bucket 80H), then `08021122` takes the entry out of that bucket's
  chain and, when it is not in it, sets K with I1 = -1 (`0802114E`) - the K that goes up to the
  `ifkret` at `08000888`. Not checked on a real ND-500. **PLANC-100 F:** only MISPLACED STATEMENT "IF", then its summary line
  (`tests/oracle100-fe/K4P112`). **Ours:** the MISPLACED STATEMENT, no trap, as F (G's
  `tests/oracle/dcl/K4P112.diag` has no summary line, so the G comparison leaves it out).

## A routine refused inside a record stays entered; ENDROUTINE later runs with no routine (K4P90, 2026-12-12)

- **Real (PLANC-500 G):** `PROGRAM : m2` and `ROUTINE VOID,VOID : s` inside a record inside a routine
  are each entered (`08007219`: `08008E68` = the routine, `08008E38` one deeper) before the order
  check `0800728E` refuses them; the error leaves the routine declaration `08006EFA` and nothing is
  put back. The first ENDROUTINE is met by the record's list and then by P's list; each runs the routine end
  `08007863` (the list's ENDROUTINE case `080047FA`, while `08008E38` > 0) with `08008E68` still at S, and
  returns; P's `08006EFA` then takes the word and puts back its saved `08008E68` = 0 at `08007561`, so no
  routine name is printed from the next line on, while `08008E38` still counts P (traced 2026-12-13,
  `docs/measurements/k4-routine-levels-2026-12-13.md`; `080076A9`, called before it, is the INISTACK check).
  The ENDROUTINE of P two lines later runs the routine end at module level with `08008E34` = 2,
  `08008E38` = 1 and `08008E68` = 0: `080076C2` and `080078E2`-`080078EA` read through the zero
  pointer (25 traps, none printed: the compiler's own handler `08003A46`, called by the library's trap routine `08021A4B`, sets the saved R to `08000000` and the read runs again there, on the zero bytes the :DOM file has at the start of its data; traced 2026-12-13, `docs/measurements/k4-statement-codes-2026-12-13.md`), and what is found there
  gives WARNING ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN and WARNING NOT PREVIOUSLY DECLARED "M2"
  on that line, though P has no out-value. Measured 2026-12-12 under nd500x (`planc500-oracle.sh`,
  trace with `TRACEF`, frames followed by the B register); probe `tests/oracle/dcl/K4P90`. Not
  checked on a real ND-500. **PLANC-100 F:** does not finish on the probe. **Ours:** the same messages (`orphan_heading`,
  `orphan_end_run`, `routine_body_and_end` in parse.c; the warning comes from the routine end with no
  routine, not from reads through 0, which are not modelled); on PLANC-100 F refused by name.
- **Real, the same with only `PROGRAM : m2` in the record (2026-12-13, probe
  `tests/oracle/dcl/K4P256`):** the ENDROUTINE behind the record and a statement ends m2 only, so the
  lines after it, which stand at the outer level of the module in the source, are still read inside
  P: `INTEGER : z` gets no message (state 3), `q + 1 =: q` none, then `INTEGER : y` in state 4 gives
  ERROR ILLEGAL SYNTAX ":", `PROGRAM : main` and `INISTACK stack` MISPLACED STATEMENT, and the
  ENDROUTINE of line 17 (it ends P) gives WARNING ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN only: the
  ENDROUTINE of line 10 ran the routine end with `08008E68` at M2, so M2 is not named. With `ROUTINE VOID,VOID : s`
  in the record as well and a statement behind the record (`K4P255`) the messages are those of K4P90,
  the two warnings at line 12 (the ENDROUTINE behind the statement). Measured under nd500x (`run-probes.sh`); not checked on a real ND-500. **PLANC-100
  F:** K4P256 the same messages without the WARNING ILLEGAL SYNTAX "M2" of line 7
  (`tests/oracle100-fe/K4P256`); K4P255 does not finish, as K4P90. **Ours:** the same messages on G and F (in both MANIFESTs).

## ENDMODULE inside a record body ends the module, and the record body goes on (K4P367, K4P368, 2026-12-13)

- **Real (PLANC-500 G and PLANC-100 F alike):** ENDMODULE inside a record body at the outer level of a module runs the
  module's end (`080053FF`) and returns with code 0 (`080047E5`), so the same statement list reads on, outside the module
  and with the record flag still set. A MODULE statement behind it starts a module whose errors get "- IN RECORD
  SPECIFICATION" (`tests/oracle/dcl/K4P368`); an ENDRECORD and the rest of the module behind it (`K4P367`) give 11
  messages and no summary line on both (G: three `No data capability` traps in the nd500x log). The list ends only at
  the end of the input, with code 3 from the byte reader (`0800007A`) and no message, which is why K4P78 says nothing
  after its ENDMODULE. K4P368 prints `13 LINES COMPILED` for a file of 10 lines on both (not looked into). Measured under
  nd500x (`docs/measurements/k4-statement-codes-2026-12-13.md`); not checked on a real ND-500. **Ours:** the same for
  K4P368 and K4P78; K4P367 is not compared (the real compilers do not finish) and ours gives other messages from line 7.

## Doubtful spec rows, round 11 (QN probes, 2026-12-12)

- **Real (PLANC-500 G):** `OUTPUT(1,'I4',ABS weekend)`, `weekend` a SET, ends the compiler with no
  message and no summary line; nd500x logs `[MMU] TRAP: No data capability! domain=1 segment=17
  vaddr=0x8800B780` twice, the same trap as the `ABS set =: n` entry of section 4 (QN20 with no start
  value, QN01 with one, QN02 after six messages). Here the only text in the module is the format
  `'I4'`, so that entry's "a text used as a format does no harm" does not cover this case. `ABS weekend
  =: n` and then `OUTPUT(1,'I4',n)` compiles and prints 7 (QN18, QN19). **PLANC-100 F:** compiles all
  three and prints 7. **Ours:** compiles, no message (QN01 and QN20 equal on F; not in the G MANIFEST).
- **Real:** `5# =: int` (the manual's first store example as printed): PLANC-500 G gives ERROR ILLEGAL
  CHARACTER, PLANC-100 F only WARNING EXPRESSION DOES NOT STORE A VALUE, both on the same line (QN09).
  **Ours:** the same per target.

## Doubtful spec rows, round 12 (QO probes, 2026-12-12)

- **Real (both):** the PRIORITY clause of a routine heading, described in the User Guide (UG 9763), is
  not in PLANC-500 G or PLANC-100 F: `ROUTINE INTEGER,INTEGER : dblp PRIORITY +` gives ILLEGAL SYNTAX
  "PRIORITY" and five more messages on both (QO03). **Ours:** equal on F; on G one message short (BUGS.md B18).
- **Real (PLANC-500 G):** the stack given to INISTACK is not checked on calls: 50 calls, each with a
  21-word local array, on a 61-word stack run to the end and print the right answer (QO06); 20000 calls
  with a 201-word array stop the run in nd500x with a page fault and no text (QO15). **PLANC-100 F:** both
  print ` - STACK OVERFLOW AT 000100B` and stop. **Ours:** no messages on either; the run not compared.
- **Real (PLANC-100 F):** `$LOAD` alone on the first line answers NO SUCH FILE NAME on the terminal and
  the compile ends after 2 lines with 0 diagnostics (QO07). PLANC-500 G: INVALID COMMAND. **Ours:**
  INVALID COMMAND on both (BUGS.md B19).
- **Real (PLANC-500 G):** an included file with no `$EOF` and the module not complete: the listing
  shows the next line of the including file with a line number, but no more is read and the compile
  ends with ILLEGAL MODULE TERMINATION and no summary (QO09). **PLANC-100 F:** waits for terminal input
  there. **Ours:** ILLEGAL MODULE TERMINATION, as PRE07.
- **Real (PLANC-500 G):** after INBT (MON 1B) on a file that is not open, with an ON ROUTINEERROR
  handler, the store target holds 4 whatever it held before and whatever file number was given
  (QO13, QM23). **Ours:** refuses MONITOR_CALL 1B by name.

## A whole array as an inline assembly operand: the address of element 0, even outside the bounds (ASP112, ASP115, 2026-12-12)

- **Real (PLANC-500 G):** an array of the module alone after a special register (`TOS =: a1` with
  a1(1:4), `L =: a2` with a2(-2:3)) or in POLY (`F1 POLY fa,1,ra,fc`) is taken with no message and the
  address written is the one element 0 would have, also when 0 is not an index of the array (for
  a1(1:4) the word before the array). The manual (RM App. A) says nothing of a whole array as an
  operand. **Ours:** the same address (`src/planc/fe/lower.c` lower_asm_statement), the object byte for byte
  (`tests/bytes/golden/ASP112.NRF`, `ASP115.NRF`).

## Inline assembly: no type check of a data-element, and F/D LIND and CIND that the assembler refuses (ASP123 to ASP127, 2026-12-12)

- **Real (PLANC-500 G):** every typed word and register word takes a data-element of any number type or a
  BOOLEAN in any place with no message and writes its address - `W SMOVE x,x` with a REAL, `BY BMOVE
  u,u,u` with a REAL8, `H1 := u`, `F1 SQRT n` with an INTEGER (1788 lines, ASP123 to ASP125). The
  instruction then reads the bytes there as its own type. `Fn LIND`, `Dn LIND`, `Fn CIND`, `Dn CIND` are
  compiled (FF D0, D4, D8, DC + n - 1) though nd500-as and the listing do not know them as such: the
  listing prints them as other words (ASP127). **Ours:** the same address and the same bytes
  (`src/planc/fe/lower.c` lower_asm_statement, `src/planc/be-nd500/emit.c` raw_long_written_line), the objects byte for
  byte.

## Doubtful spec rows, round 13 (QP probes, 2026-12-12)

- **Real (PLANC-500 G):** the 4 stored after a failed INBT (QO13 above) is no error value: after an ON
  ROUTINEERROR handler the code stores register W1 into the target, and W1 holds what the handler's last
  call gave back, here the width from its OUTPUT: 6 with `'I6'` (QP24; read in an nd500x instruction trace of
  QO13). **Ours:** refuses MONITOR_CALL 1B by name.
- **Real (PLANC-100 F):** after an ON OVERFLOW handler, running goes on inside the expression with the value
  the handler left in the A register: `32767 =: a`, `a + 1 + 1 =: b` prints 9 from the handler, then b is 5
  (handler with `'I4'`, QP25) or 7 (`'I6'`, QP26). **PLANC-500 G:** the handler is never reached (QP25 prints
  2 and 32769). **Ours:** messages equal; the run not compared.
- **Real (both):** `$I` is taken as `$INCLUDE`, not as a cut `$IF`: `$I FALSE $THEN` looks for a file FALSE,
  G answers NO SUCH FILE NAME on the terminal, and neither compile ends (QP06). `$EO` is `$EOF` (QP02).
  The `$IF` words cannot be cut (`$TH`, `$ENDI`, `$ELS`: INVALID COMMAND, QP10, QP17, QP18), and inside a
  FALSE `$IF` a cut `$ENDI` is passed over, so the compile ends with no summary (QP05). **Ours:** BUGS.md B22.
- **Real (PLANC-100 F):** after INVALID COMMAND, AMBIGUOUS COMMAND or ILLEGAL MODULE TERMINATION on a
  command line, F also gives ILLEGAL SYNTAX on the next line (")" in QP03, QP10, QP17, QP18; "JUNK" in
  QP02); G does not. **Ours:** as G (BUGS.md B22).
- **Real (PLANC-500 G):** a `$CONSTANT` and a `$MACRO` given in one COMPILE are still there in the next
  COMPILE of the same start of the compiler (QP11, QP12). **Ours:** one file per run (BUGS.md B24).

## An INLINE routine invoked inside the body of another INLINE routine: no summary line, G stops on an assert (K4P222, 2026-12-13)

- **Real (both):** `10/R2 ILLEGAL INLINE INVOCATION` on the invocation inside the expanded body (G gives it when
  the source kind word 080073C4 is 1, 08007DB2; the INLINE expansion itself pushes kind 1 at 08007E8B-08007E8F).
  After it neither compiler prints a summary line. **PLANC-500 G** stops with `ASSERT VIOLATION AT 01000016001`.
  The same for r1 invoked in its own body (K4P361 `8/R1`), from a PROGRAM (K4P362 `15/R2`) and three deep (K4P365,
  r3 -> r4 -> r2 -> r1: `13/R4`, the line of the outermost invocation, the name of the routine being expanded).
  With the invocation inside an IF of the body (K4P366) both give one more message before they stop: `14/R2 MISSING
  KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON` on the ENDROUTINE of the invoking routine r3, still named R2.
  **Ours:** the message, then the compile stops (`inline_expand` in parse.c); the K4P366 extra message is not given
  (PLAN.md row K6).
- **Real (both), not a fault but easy to read as one:** the body of an INLINE routine gives no message at its
  declaration (K4P360: an undeclared name; K4P363: no ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN there). Every
  invocation reads the body again and gives its messages again, on the line of the invocation (K4P359: NOT
  PREVIOUSLY DECLARED "Q" on lines 7 and 9; K4P363: two invocations on one line, the two messages twice on line 7).
  **Ours:** the same.

## A LABEL READ placed in front of a statement: no summary line on either compiler (K4P244, 2026-12-13)

- **Real (both):** `LABEL READ : lab` in a routine, then `lab : 1 =: n`. **PLANC-500 G** prints no message and no
  summary line; the compiler program exits (nd500x: "program exited", 214073 instructions). **PLANC-100 F** prints
  no summary line either. What the label placing (G `0800D33C`, class D at `0800D37C`) does with a READ label is not
  read. **Ours:** refuses the placing of a LABEL READ or WRITE by name (`parse_label_statement`), so K4P244 is in
  neither MANIFEST (PLAN.md row K4).

## A ":" range as the left operand of a store: ILLEGAL SYNTAX ":" only after the store (K4P237, K4P246-K4P249, 2026-12-13)

- **Real (both):** `n : 1 =: n` (n INTEGER), `(n : 1) =: n`, `n : 1 :=: n`, `n : 1 + 2 =: n` and `n : 1 =: n =: n`
  each give one `ILLEGAL SYNTAX ":"` on the line, and the rest of the statement is dropped. **PLANC-500 G** holds
  `n : 1` as an operator node; the store puts its target back and reads it as an expression of strength 12 (`0800F4D7`-`0800F4FC`: `0800C618`,
  12 into b.0xB4, `0800E416`), and only then looks at the left operand
  (`0800F5F8`-`0800F62F`): a node of class 1 whose operation code is 2EH (",")
  or 2FH (":") gives ILLEGAL SYNTAX with the operator's text (descriptor `0800A704`, `0800500A`), so the message
  names the ":" and not the store operator. `n : 1` alone is only the warning EXPRESSION DOES NOT STORE A VALUE
  (K4P250). **Ours:** the same messages (`store_step`, parse.c); "," as the left operand is not measured.

## IND as a statement warns, ADDR does not (K4P257, K4P260, 2026-12-13)

- **Real (both):** in a routine body, the statement `IND(ip)` (ip INTEGER POINTER) gives
  `WARNING - EXPRESSION DOES NOT STORE A VALUE`; the statement `ADDR(q)` gives nothing, though neither
  stores a value. **PLANC-500 G** keeps a list of operation codes that count as a store at `0800D496`
  (01, 02, 1B, 1C, 2B, 2C, 27, 1D-1F, 33, 30); IND is 29H, ADDR 19H, both outside it, but neither
  reaches the list. Read in instruction traces: before it, the entry of the result node (+6) is looked at; a
  class other than 0BH (an operator) gives the warning at `0800D451`-`0800D467` (descriptor `0800A424`, the
  same text), and with class 0BH a node kind other than 1 gives nothing (`0800D47A`-`0800D481`). `ADDR(q)` is a
  node of kind 6 with the ADDR entry: nothing. IND does not make an operator node: its node (kind 7) takes the
  entry of its operand, so `IND(ip)` has the entry of ip (class 8) and warns, while `IND(ADDR(q))` has ADDR's
  entry and does not (K4P262), though both are the same value. `SIZE(q)` and `BIT_SIZE(q)` are constants and
  warn (K4P263, K4P267). `SUCC(q)` and `PRED(q)` give
  `ILLEGAL DATA TYPE "SUCC"` / `"PRED"` instead (K4P258, K4P259). **Ours:** the same on every probe (K4P257-K4P268, built in parse.c
  `std_call_statement_value`); IND of another operand and BIT_POSITION as a statement are refused. The table of codes:
  `docs/measurements/operation-codes-planc500g-2026-12-13.md`.

## $DEBUG-MODE in module-library mode: G refuses it, F takes it (K4P280, 2026-12-13)

- **PLANC-500 G:** `$MODULE-LIBRARY-MODE ON` before the module and `$DEBUG-MODE ON` inside it give
  `ERROR - ILLEGAL COMMAND IN MODULE-LIBRARY-MODE` on the DEBUG-MODE line. The DEBUG-MODE case of the command
  reader (`08002BE0`) tests bit 7 of `0800710C` before it stores the ON/OFF value in `080070E0`.
- **PLANC-100 F:** the same source gives no message (0 DIAGNOSTICS).
- **Ours:** refuses `$MODULE-LIBRARY-MODE ON` by name, so neither answer is copied yet. The read is in
  `docs/measurements/k4-g-routines-2026-12-13.md`.

## $MODULE-LIBRARY-MODE in debug mode: G refuses it, F takes it (K4P285, 2026-12-13)

- **PLANC-500 G:** `$DEBUG-MODE ON` before the module and `$MODULE-LIBRARY-MODE ON` inside it give
  `ERROR - ILLEGAL COMMAND IN DEBUG-MODE` on the MODULE-LIBRARY-MODE line. The MODULE-LIBRARY-MODE case of
  the command reader (`08002F2E`) tests `080070E0` and, when it is set, jumps past the ON/OFF reader and
  past the set of bit 7 of `0800710C`, so the command is not carried out. This is the mirror of K4P280.
- **PLANC-100 F:** the same source gives no message (0 DIAGNOSTICS).
- **Ours:** as G on the ND-500 (PLANC091, `directives.inc`). On the ND-100 it refuses
  `$MODULE-LIBRARY-MODE ON` by name, as before. K4P285 is in the G MANIFEST only.

## A list of values after IN is a set of its first member's type (K4P309-K4P312, 2026-12-13)

- **Real (PLANC-500 G and PLANC-100 F alike):** the version check of "," (`0800AA14`, operation code 2EH)
  gives the list the type of a new set whose member is the type of the first member (`0800AB88`), or of a
  range in it (`0800AB6E`, `0800AB7B`). So with `col : c` and `fru = ENUMERATION (apple, pear)`,
  `c IN (apple, red)` is `ILLEGAL DATA TYPE "IN"` (K4P309) while `c IN (red, apple)` is taken (TYP05 line
  63); `i IN (apple, 1)` is `ILLEGAL DATA TYPE "IN"` (K4P310) while `i IN (1, red)` is taken (TYP05 line
  64). A range beside a value of the other class, `i IN (1:2, red)`, is `ILLEGAL DATA TYPE ","` (K4P312).
  The order of the members decides whether the program compiles.
- **Ours:** as the real compilers (`in_list_base`, types.inc), for integer and enumeration members.

## An index of the wrong type: a warning on G only (K4P287-K4P289, K4P320-K4P323, 2026-12-13)

- **PLANC-500 G:** `ma(b, 1) =: n` on a one-dimension INTEGER ARRAY with b a BOOLEAN gives `WARNING -
  ILLEGAL DATA TYPE "BOOLEAN"` before `MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION`; a pointer gives
  `WARNING - ILLEGAL DATA TYPE ""`, a record `WARNING - ILLEGAL DATA TYPE "REC"`; with one index the warning
  alone (K4P321, K4P322). A REAL index gives nothing (K4P320, K4P323). The warning is given by `0800FEC8`
  for a class other than 4, 5 and 7 (docs/measurements/k4-g-routines-2026-12-13.md).
- **PLANC-100 F:** no warning.
- **Ours:** as G on the ND-500 target, as F on the ND-100 (`postfix_index`, parse.c).

## A range of two pointers: a message about dot notation (K4P317, 2026-12-13)

- **Real (PLANC-500 G and PLANC-100 F alike):** `ip : ip =: ip`, with ip an INTEGER POINTER, gives
  `ERROR - IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD "IP"`; there is no dot in the line. On G two
  pointers pass `0800B455` and go on to `0800B32E` twice, once for each side, which checks the pointer
  implied range "first : link" (RM 3332): the record each side points at must have a component with the
  right operand's name. Any two pointers that do not fit get the dot-notation texts, named by the right
  operand (K4P324-K4P346; docs/measurements/k4-g-routines-2026-12-13.md, third round).
- **Ours:** as the real compilers (`range_dot_check`, types.inc), both MANIFESTs.

## A pointer implied range after IN is TRUE for every pointer (K4P347, K4P350-K4P353, 2026-12-13)

- **Real (PLANC-500 G and PLANC-100 F alike, measured with the programs run):** in a list of three nodes
  linked through `nxt`, `IF p IN (h:nxt) THEN 1 =: i ENDIF` sets i to 1 with p = ADDR n2, ADDR n3, h, NIL,
  and p never set. No value of p was found for which it is FALSE. What the code does was not read.
- **What G writes (listings read 2026-12-18):** one call of the library routine `#NIP` - `W2 := address of h; W1 := p; W3 := link offset; CLRK; CALL #NIP,0B; IF K RET; W TEST W1; IF = GO` (docs/measurements/cross-compiler-gaps-2026-12-17.md, row 4). Why `#NIP` answers TRUE was not read.
- **Ours:** on the ND-500 the same code, the six objects equal G's byte for byte (lower.c in_pointer_range); our objects were not run. ND-100 and host: refused by name.

## INCASE with a pointer range: F gives REQUIRE ELSE 256 times (K4P331, 2026-12-13)

- **PLANC-500 G:** `CASE i` / `INCASE ip:ip` gives `WARNING - OUT OF RANGE` and `IDENTIFIER USED IN DOT
  NOTATION IS NOT A RECORD "IP"`, 2 diagnostics.
- **PLANC-100 F:** the same two, then `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS` 256 times on
  the ENDCASE line, 258 diagnostics.
- **Ours:** as G on both targets; K4P331 is in the G MANIFEST only.

## INLINE: an OUTPUT in the body gets the error exit of a routine, also in the main program (IL03, 2026-12-13)

- **Real (PLANC-500 G):** `ROUTINE INLINE VOID,VOID (INTEGER) : show(v)` with the body `OUTPUT(1,'I6',v)`,
  invoked from the PROGRAM: behind each `CALL #UTI4` stands `IF -K GO 12B ; R := B.0B:S ; R := R.10B:S ;
  TOS := R.0B:S ; RETK`, the exit of a routine, where an OUTPUT written in the PROGRAM itself has `IF K RET`
  (IL01 line 12). The manual says ON ROUTINEERROR does not work correctly in INLINE routines (R-050). The program
  prints the same either way when OUTPUT gives no error; an error was not tried.
- **Ours:** the error exit of the invoking routine. Recorded: `docs/measurements/inline-code-2026-12-13.md`.

## A routine refused inside a record gets its routine end twice: F stops on an assert (K4P90, K4P255, K4P370-K4P372, 2026-12-13)

- **Real (PLANC-100 F):** a ROUTINE heading inside a record inside a routine is refused (MISPLACED STATEMENT) but
  stays the current routine. When the record's list and then the routine body's list both meet the same
  ENDROUTINE (line 9 of K4P90), both run the routine end on it. F prints G's messages up to there, then
  ` - ASSERT VIOLATION AT 136747B` and no summary line. Traced on nd100x (octal word addresses of
  PLANC-100-F00:PROG): the first routine end stores a word in +14 of the routine entry (`101775`), the second takes
  word 1 of the address it finds there as an operation code (`101716`), which is above 77B, and `135535` jumps to
  its assert at `136747` (check at `136431`). With one routine end per refused routine (K4P373) F gives G's
  messages and finishes. **PLANC-500 G** runs the same two routine ends and goes on
  (`docs/measurements/k4-routine-levels-2026-12-13.md`).
- **Ours:** on the ND-100 the compiler gives F's messages and stops at the second routine end
  (`orphan_end_run` in parse.c); the linter and the language server read on as on G.

## MONITOR_CALL with no parameters: a call with no number (STJ29, STK29, STH12, 2026-12-18)

- **Manual:** RM ND-60.117.5 p.200: the first parameter of MONITOR_CALL must be an INTEGER (the number) or
  a BYTES constant (the name).
- **Real (PLANC-500 G, the listings read):** the bare name `monitor_call` compiles without a message to
  `CALL #MON_P,0B; IF K RET` - the count 0 and no number at all - and, used as a value, W1 after it
  (`monitor_call =: n`: `W1 =: n`; `monitor_call + 1 =: n`: `W1 + 1B; W1 =: n`). `1 =: monitor_call` (STH12)
  is the same call; the 1 is not stored anywhere. PLANC-100 F was not measured.
- **Ours:** on the ND-500 the bare name and the value of any MONITOR_CALL are G's code (`monitor_call_expr`
  in lower.c); STJ29 and STK29 give G's object byte for byte (on tests/bytes/MATCH since 2026-12-22, each with
  its real domain linked with MON-CALL-LIB-A00 and PLANC-LIB). The store into the name (STH12) stays refused
  ("a store into this kind of data-element"); the host and the ND-100 refuse the bare name.

## ARRAY-INDEX-CHECK: a constant outside its bounds beside a data-element index is no warning but code that always fails (K4P227, K4P228, 2026-12-18)

PLANC-500 G, `$OPTION ARRAY-INDEX-CHECK ON`, `a` declared `a(0:2,0:3)`. A constant index outside its bounds
alone (`a(5,1)`) gives the warning ARRAY INDEX OUT OF RANGE; beside an index that is a data-element it gives
none, and the run-time test is written so that every path reaches the failing instruction `W1 LIND W1,1B,0B`:
`a(5,n)` starts with `GO` to it (K4P227); `a(n,5)` ends the test of `n` with `IF > GO +2`, which jumps to
the very instruction it would fall into anyway (K4P228). RM ND-60.117.5 p.262 says each access "will be
checked at either compile time or during execution"; it does not say a check known to fail at compile time
is left for the run. Ours copies both forms (src/planc/fe/lower.c, index_check_statement).

## Nested modules: routines in an outer module, one ALIAS on two routines, no DEF for a nested EXPORT (MOD08, QL21, QL20, 2026-12-18)

PLANC-500 G. A source with MODULEs nested in a module gives the object of ONE module: one BEG and one
END, the data and the routines of every nested module in the outer module's one data area and one
program area, in source order (MOD08: the nested module's `q` at data 0B, the outer `stack` at 4B). Against
RM ND-60.117.5:
- RM p.221, section 8.5 ("If modules are nested, routines and executable code may only be within the innermost
  module"): MOD08 has its PROGRAM in the outer module, after a nested module; G gives 0 diagnostics and
  compiles it.
- An EXPORT in a nested module writes no DEF into the object (QL20, QL21: neither `r1` nor its ALIAS);
  the routine is reachable only from inside the object. RM p.220, section 8.5, says a nested module behaves "exactly
  the same as if the inner module was removed and compiled as a separate module"; a separate module
  would write the DEF.
- QL21: two routines of two nested modules carry the same ALIAS `'XSAME'`; G gives no message and calls
  each by its offset in the program area (the ALIAS is never used). The run prints 7 and 8.
Ours copies all three (src/planc/fe/lower.c, flatten_module). Measured on the ND-500 only; the ND-100 and
the host back ends refuse nested modules by name.

## $LIBRARY-MODE / $MODULE-LIBRARY-MODE: the program's own modules are left out by the linker (CMD11, CMD07, QG15, 2026-12-18)

PLANC-500 G, objects read group by group (gap list row 16, docs/measurements/cross-compiler-gaps-2026-12-17.md).
- `$LIBRARY-MODE ON` over a module that exports nothing writes no mark: the object is the one without the
  command (CMD06, CMD28, QG13). RM ND-60.117.5 p.260 says the option "will generate a preceding BRF or NRF
  library mark for each outer level module"; G writes one only for a module that exports, one LIB group per
  exported name (CMD11: `LIB SHARED` in front of `DDF SHARED`).
- CMD11: the marked module comes first in the file, the module that uses `shared` after it. ND Linker B01
  skips the marked module (nothing wants `SHARED` yet when it is read) and ends with "1 undefined entries
  ... SHARED". The manual's example does not say the order in one file matters.
- `$MODULE-LIBRARY-MODE ON` (CMD07, QG15): G writes a module with the data only (`DDF STACK@CMD`, `DDF N@CMD`:
  the module's name after `@`), then one module per routine with `LIB MAIN`, `DEF MAIN@CMD`, `DRF STACK@CMD`.
  The library routines are named with the module too: `REF #UTI4@CMD`, `REF #UTBY@CMD`, names the real
  PLANC-LIB does not define. The PROGRAM itself becomes a library module, so the linker never loads it
  (CMD07: "Program 4B", "Program segment 1 not loaded upon") and the run traps. RM p.260: "every routine
  on the first level in a module becomes a separate library module" - it does not except the PROGRAM.
Ours: the first shape is copied (src/planc/fe/directives.inc, lower.c); CMD11, CMD07 and QG15 are refused by
name (BUGS.md B32). Measured on the ND-500 only.

## INISTACK twice at the start of the main program: only the last one is compiled (INI08, STI10, STM03, STM10, 2026-12-18)

PLANC-500 G, listings and objects read (gap list row 11, docs/measurements/cross-compiler-gaps-2026-12-17.md).
- `INISTACK stack` followed straight by `INISTACK a2` (STM10): the one INIT at the head of the program takes
  `a2` and its size; the first INISTACK leaves no code at all. Two of the same array (INI08, STI10) give the
  object of one. RM ND-60.117.5 section 8.6 (p.175) says the array "will remain the current stack until another
  INISTACK invocation" - a second invocation as a run-time step; G folds it into the INIT instead.
- `INISTACK (stack)` (STM03) is `INISTACK stack`; the manual gives only the form without brackets.
- The size operand of INIT is the shortest constant: 40 bytes (STM10, `a2(0:9)`) is CD and one byte
  (`(LDI,2) 50B`), 244 bytes and more are CE and two bytes, as in every other word G writes.
Ours: copied for a second INISTACK before any other statement of the main program (src/planc/fe/lower.c,
ir.h stack_again; src/planc/be-nd500/emit.c write_entry). Not measured and refused by name: INISTACK after
another statement, a second INISTACK in a routine that is not the main program, -g with a second INISTACK,
a stack of 31 bytes or less. Measured on the ND-500 only; the ND-100 and the host back ends refuse a second
INISTACK by name.

## Stores of parts of arrays: eight frame bytes taken and never used, no bound check on a part of a part (K4P402, QD42, QE50, K4P411, K4P412, QE31, 2026-12-18)

PLANC-500 G, listings and objects read (gap list rows 12 to 14, docs/measurements/cross-compiler-gaps-2026-12-17.md).
- A part of an INTEGER array as a side of a move (`ia(1:3) =: ib(1:3)`, K4P402, QD42, QE50) and a part of a
  part (`ia(1:3)(1:2) =: ib`, K4P411; BYTES K4P412) build their descriptors in twelve bytes of the frame each,
  and then take eight bytes more per side that no instruction uses: INIT's frame is 74B where the code
  reaches only B.54B. A value stored into a part (`9 =: a(2:3)`, QE31) takes no such eight bytes.
- A part of a part is cut out of the inner part's descriptor (`W3 LADDR IND(B.24B)(W2)`) without any test
  that the outer bounds lie inside the inner ones; only the target gets `IF < GO` (a part with no elements).
- The length `highest + (1 - lowest)` is written without the add when the lowest index is 1
  (`W3 := 3B; W3 =: B.24B`), for INTEGER (K4P402) and BYTES (K4P412) alike.
Ours: copied (src/planc/fe/lower.c sub_array_argument, sub_array_text_move, fill_part_array;
src/planc/be-nd500/regs.inc text_side_sub, val_text_move, val_fill_wide). The manual's rules for parts were
not read again for this entry. Not measured and refused by name: a part and a whole array that is not BYTES,
a part of a part as the target, a value into a part of BYTES or of a parameter, a value that is no constant,
a row of an INTEGER ARRAY ARRAY (BUGS.md B33). Measured on the ND-500 only; the ND-100 and the host refuse
these by name.

## Start values with no bounds for an array of arrays: the first inner list fixes the row length (QF36, QF37, QF42, QF43, 2026-12-18)

PLANC-500 G, listings and objects read (gap list row 15, docs/measurements/cross-compiler-gaps-2026-12-17.md).
RM ND-60.117.5 p.102 says that with a list of start values "the index set may be omitted" and the implicit
bounds are "zero (0) and the number of elements minus one"; it does not say how the bounds of the SECOND
dimension of an array of arrays (or of a BYTES ARRAY given texts) are found. G:
- takes both from 0: as many rows as the outer list, each row as long as the FIRST inner list or text
  (`((1,2),(3,4))`, QF36: MAXINDEX 1 in both dimensions, `a(1,1)` is the fourth word, `W2 := 3B`;
  `('ab','cd')`, QF37: MAXINDEX(ba,1) 1);
- fills a shorter later row with zeros behind its values (`((1,2,3),(4,5))`, QF42: words 1 2 3 4 5 0;
  `('abc','de')`, QF43: bytes abcde and a 0 byte), as RM p.102 says for fewer values than elements;
- gives ERROR INITIALIZATION VALUES OVERFLOW DECLARED SIZE for a later row LONGER than the first (QF03,
  QF34; src/planc/fe/parse.c, declare_init).
Ours: copied (src/planc/fe/parse.c declare_init; src/planc/fe/lower.c, the bounds of the declaration).
Not measured: three levels, a list that mixes lists and single values. Measured on the ND-500 only; the
ND-100 refuses the form by name.

## BIT(word, bit): a read is a jump into a word of the frame, a bit number in a data-element a byte register (QR11, QR14, QE38, 2026-12-18)

PLANC-500 G, listings and objects read (gap list rows 1 and 2, docs/measurements/cross-compiler-gaps-2026-12-17.md).
RM ND-60.117.5 p.198: BIT stores or reads one bit of a data-element, `BIT(int,3)` is "bit 3 (the fourth bit
from the right)"; the next sentence of the manual calls the same bit "the third bit". G counts from the bottom,
bit 0 the lowest: `8 =: i; BIT(i,3)` gives TRUE (QR14 prints 1). G:
- reads BIT not as the one-bit component of a RECORD PACKED is read (`Wn GETBI word,bit; W MOVE Wn,b`), but as a
  relation as a value: `W STZ B.24B; W1 GETBI i,3B; IF = GO; W SET1 B.24B; W MOVE B.24B,b` - the register of
  the GETBI is never used, only the flag it leaves, and the frame grows by that word (QR14, QR11);
- loads a bit number that is a data-element as a WORD (`W1 := n`) and gives it to GETBI as the BYTE register
  (`W2 GETBI i,BY1`, QR11). What a bit number above 255 or below 0 does was not measured;
- stores TRUE as a one-bit component is stored: `W1 := 1B; W1 PUTBI i,3B` (QE38).
Ours: copied (src/planc/fe/lower.c std_bit; src/planc/be-nd500/regs.inc val_jump_wordbit; ir.h IRX_WORDBIT).
Not measured and refused by name: a store of anything but TRUE, a bit number that is not a constant in a store,
a bit number that is an operation, BIT of anything but an INTEGER data-element. Measured on the ND-500 only;
the ND-100 and the host refuse BIT by name.

## $OPTION SQUEEZE changes nothing in PLANC-500 G's object

- **Manual:** RM ND-60.117.5 (COMPILER COMMANDS, p.258-259): with `$OPTION SQUEEZE ON` "optimization of
  memory requirements and execution speed will be attempted by the compiler"; the index names it
  "option SQUEEZE, for code optimization on ND-100".
- **Real PLANC-500 G:** the objects of probes pre/OPT2 (`SQUEEZE ON`), pre/OPT6 (`SQ ON`) and pre/OPT8 (the
  name alone) are byte for byte the object of pre/OPT4, the same program without the option; pre/QG11 is
  the object of the same program without it. G's $OPTION case 08002AE7 stores nothing (taken to be
  SQUEEZE's case from the order of the names in G's table; see cross-compiler-gaps-2026-12-17.md row 8).
- **Ours:** the ND-500 takes the option and changes nothing (src/planc/fe/directives.inc,
  option_command). PLANC-100 F is not measured: the ND-100 and the host refuse the option by name.

## EXPORT ... ALIAS 'x' OR 'y' writes the plain name; ALIAS on a predeclaration goes nowhere (EXS04, QH01, QH02, QJ10, 2026-12-18)

- **Manual:** RM ND-60.117.5 p.260 ($LIBRARY-MODE): "If the EXPORTED identifier has one or more ALIAS names, an
  ALIAS must be present in the EXPORT statement as well as in each relevant routine declaration", and the
  EXPORT may then read `EXPORT ... ALIAS 'name' [OR 'name']...`. Section 7.1 / 8.4: the ALIAS is the name the
  loader sees.
- **Real PLANC-500 G** (objects read with ndlink --dump-nrf, gap list row 17 in
  docs/measurements/cross-compiler-gaps-2026-12-17.md), all without $LIBRARY-MODE and with 0 diagnostics:
  - `EXPORT first ALIAS 'ABCDEFG1'` on an INTEGER: `DDF ABCDEFG1` (dcl/EXS04);
  - `EXPORT r1 ALIAS 'XR1', r2 ALIAS 'XR2'`, no ALIAS on the routines: `DEF XR1`, `DEF XR2`, and each call in
    the same module is `REF XR1` / `REF XR2` (exp/QH02);
  - `EXPORT r1 ALIAS 'XR1' OR 'YR1'`, no ALIAS on the routine: `DEF R1` and `REF R1` - the plain name; neither
    text of the list is in the object (exp/QH01). Why G drops the list was not read in its code;
  - `ROUTINE VOID,VOID : r1? ALIAS 'XR1'`, r1 not exported: no DEF or REF at all, the call by offset
    (`APA #PCLC...`), the full declaration later without ALIAS (exp/QJ10).
- **Ours:** copied for the ND-500 (src/planc/fe/lower.c link_alias_of, lower_exports; parse.c
  predeclare_routines). Not measured and refused by name: an ALIAS in both the EXPORT and the declaration; an
  ALIAS on a predeclaration of an exported routine, of a main program or of a list of names. PLANC-100 F not
  measured: the ND-100 and the host refuse all four forms by name (ir.h export_alias).

## "name MOD 4" in a RECORD PACKED puts the component over the ones in front of it (MD06, 2026-12-19)

- **Manual** (RM ND-60.117.5, "MOD" on a component, line 5257 of the transcription): the component is placed
  at a multiple of the value. Nothing is said of a packed record.
- **Real PLANC-500 G** (SIZE printed, places read from the stores in the listing; MD06 and two probes run
  2026-12-19, gap list row 22 in docs/measurements/cross-compiler-gaps-2026-12-17.md): a component of whole
  bytes with MOD 4 that fits into the pack word in use starts at the START of that word, over the components
  already there: `INTEGER1 : c; INTEGER2 : a MOD 4` is SIZE 2 with a and c both at byte 0; `BOOLEAN : b;
  INTEGER1 : c MOD 4` is SIZE 1, c at byte 0 over b's bit. One that does not fit starts at the next multiple
  of 4 behind the bits used (`INTEGER1 : c; INTEGER : a MOD 4`: a at 4, SIZE 8). Other MOD values do not
  follow this: MOD 8 and MOD 16 after one INTEGER1 put the component at 8 and 16, MOD 1, 2 and 3 at 1, 2 and
  3.
- **Ours:** copied for MOD 4 on a component of 8, 16 or 32 plain bits on the ND-500 (src/planc/fe/layout.inc
  layout_packed_mod4). Every other MOD in a packed record, and every one on the ND-100 (PLANC-100 F gives
  SIZE 6 for MD06's record, tests/oracle100 RMD2), stays refused by name (BUGS.md, the row 22 note at the end of A19).

## "i IN array" is the index set; for a row of an array of arrays the descriptor is built twice (K4P162, K4P165, 2026-12-19)

- **Manual** (RM ND-60.117.5, p.149, the IN operator): the second operand is a list of values or implied
  ranges, or a set. An array as the second operand is not named.
- **Real PLANC-500 G** (gap list rows 3 and 5 in docs/measurements/cross-compiler-gaps-2026-12-17.md): an
  array stands for its index set, as in `FOR i IN array` (CP 6.5): `i IN a` with `a(0:2)` is `W TEST i;
  IF < GO out; W COMP2 i,2B; IF > GO out` (K4P162, prints 1 for i = 2). `i IN m(1)` with
  `m(0:2,0:2)` builds the descriptor of the row in the frame once for the lowest index and once more, in a
  second word triple, for the highest: `W MOVE 2B,B.34B; W STZ B.30B; W2 := 3B; W1 LADDR m(W2); W1 =:
  B.24B; W3 := B.30B; W COMP2 i,W3; IF < GO out; W MOVE 2B,B.50B; W STZ B.44B; W4 LADDR m(W2); W4 =:
  B.40B; W1 := B.50B; W COMP2 i,W1; IF > GO out` - the bounds are constants, yet each is stored, read back
  into a register and compared from there; the frame grows by 24 bytes for it.
- **Ours:** copied on the ND-500 (src/planc/fe/lower.c lower_in and in_array_row; ir.h IRX_ROW_BOUND;
  src/planc/be-nd500/regs.inc row_desc_build). Both objects equal G's. A row of an array of arrays that is
  not a module array of words with a constant row, and both forms on the ND-100, stay refused by name; the
  host refuses the row form by name.

## ERRETURN in the main program is RETK out of the frame INIT made (QF20, 2026-12-19)

- **Real PLANC-500 G** (gap list row 20 in docs/measurements/cross-compiler-gaps-2026-12-17.md): `5
  ERRETURN` in the main program after INISTACK is `W1 := 5B; R := B.0B; R := R.10B; TOS := R.0B; RETK` -
  the old top of stack put back as in a routine with a stack of its own, then a return with K set from
  the frame INIT made, which has no caller. The RM (ND-60.117.5 p.146, ERRETURN statement) speaks of
  leaving a routine; a main program is not covered there (not found). Under nd500x the probe prints 1
  and the OUTPUT behind the ERRETURN does not run.
- **Ours:** copied on the ND-500 (src/planc/be-nd500/regs.inc val_return_stmt). A main program without
  INISTACK, the ND-100 and the host stay refused by name.

## ROUTINE DOMAIN leaves through ALT; DOMAIN and STANDARD REFERENCE calls have no IF K RET (K4P128, QG17, QG18, 2026-12-19)

- **Manual:** the User Guide ND-860117-6 (p.178) says of DOMAIN only "For ND internal use"; RM ND-60.117.5
  does not name it. STANDARD and REFERENCE are described one at a time (User Guide p.166: REFERENCE is like
  STANDARD, parameters by address, but with in-values, array dimensions and ERRETURN); the two together are
  not described.
- **Real PLANC-500 G** (gap list row 18 in docs/measurements/cross-compiler-gaps-2026-12-17.md):
  `ROUTINE DOMAIN VOID,VOID : r` with INISTACK in it is made as an ordinary routine with a stack of its own
  (`ENTM stack,...`), but its way out reads the old top of stack through the alternative data segment:
  `R := B.0B; R := ALT(R.10B); TOS := ALT(R.0B); RET` (bytes 18 40, 18 C8 82, FD BD C8 80, 80), where an
  ordinary routine with INISTACK has no ALT (BE28). Its call is `CALL r,0B` with no IF K RET behind it.
  `ROUTINE STANDARD REFERENCE` and `ROUTINE REFERENCE STANDARD` give the same object: the routine is the
  REFERENCE routine (`ENTS; W1 := IND(B.24B)`), the call is the REFERENCE call (`W MOVE 4B,B.24B; CALL
  f,1B,B.24B`) but without the IF K RET a REFERENCE call has (AQ02). Under nd500x K4P128 prints 1, QG17 and
  QG18 print 5.
- **Ours:** copied on the ND-500 (src/planc/fe/lower.c lay_out_signature; ir.h no_kret;
  src/planc/be-nd500/emit.c leave, after_call; jumps.c counts the ALT byte). DOMAIN with parameters, an
  in-value, an out-value, without INISTACK, with a call or an ERRETURN in it; STANDARD REFERENCE with an
  in-value or an array parameter; either one called outside the main program or where a handler is in
  force; inside a routine; the ND-100 and the host stay refused by name.

## INLINE STANDARD passes a constant as a value and reads it as an address (QH05, QH06, 2026-12-19)

- **Manual:** RM ND-60.117.5, the list of routine modifiers (INLINE, STANDARD): INLINE puts the routine's code in place of each
  invocation; STANDARD gives the FORTRAN/COBOL calling sequence, and the appendix on STANDARD routines says each
  parameter word "contains the address of the data-element", for an expression the address of a temporary.
  Nothing says how the two go together.
- **Real PLANC-500 G** (gap list row 25 in docs/measurements/cross-compiler-gaps-2026-12-17.md): QH05
  `ROUTINE INLINE STANDARD VOID,INTEGER (INTEGER) : f(x)` and QH06 `ROUTINE STANDARD INLINE ...`, body
  `x + 1 RETURN`, `f(4) =: n`, both 0 diagnostics and the same object: `W MOVE 4B,B.24B; W1 := IND(B.24B);
  W1 + 1B; GO 2B; W1 =: n`. The 4 itself goes into the slot, then is used as an address: under nd500x the
  program stops at once, "protection violation at program address 1 24B, data address 0 4B".
- **Ours:** copied on the ND-500 for this shape only (src/planc/fe/lower.c inline_standard_measured,
  lower_inline_call; the GO 2B in src/planc/be-nd500/regs.inc eval_node). Other forms, the ND-100 and the host
  stay refused by name.

## IMPORT does not check the type the exporting module gives (EXS06, 2026-12-19)

- **Manual:** RM ND-60.117.5 section 8.3 (p.212): the declaration in an IMPORT "is the same as the
  declaration of the data-element in the module containing the original declaration".
- **Real PLANC-500 G** (gap list row 24 in docs/measurements/cross-compiler-gaps-2026-12-17.md): in EXS06
  module cmd has `IMPORT (REAL : shared)` and module lib, in the same file, `EXPORT shared` with
  `INTEGER : shared := 5`. G gives no message; the read is `F MOVE (DRF SHARED),R.44B`, the four bytes of the
  INTEGER taken as a REAL, and under nd500x the program prints `    0.0000`. An IMPORT (SYSTEM) or
  IMPORT (COMMON) of a data-element that is not used (QJ05, QK17) leaves nothing in the object.
- **Ours:** copied on the ND-500 (src/planc/fe/lower.c lower_imports, check_imports): no check of the
  type across modules, the REAL read with F MOVE through the DRF. REAL8, a used IMPORT (SYSTEM)/(COMMON),
  the ND-100 and the host stay refused by name.

## An INCASE range with a data-element as its end names no value, with no message (K4P397, 2026-12-19)

- **Manual:** RM ND-60.117.5 p.111 (the CASE statement): a value-list "is a list of integer or enumeration
  literal values", it "may be expressed as an implied range"; "if the value-lists do not contain all possible
  values, an ELSE must be present".
- **Real PLANC-500 G** (gap list row 27 in docs/measurements/cross-compiler-gaps-2026-12-17.md): dcl/K4P397,
  `CASE r` (r an `INTEGER RANGE (0:7)`), `INCASE 1 : x` (x an INTEGER of the module), `1 =: b`, no ELSE. 0
  diagnostics, no REQUIRE ELSE, no message for the data-element in the list. The member walk sets no member
  (traced: 0800D190 reached, 0800D1AF not), so the table has one entry: `BY COMP2 r,limit; IF >> GO end;
  BY1 := r; JUMPG table(W1)`, the limit word 0, the one entry the end of the CASE. The group is compiled
  behind it (`W SET1 b; GO 2B`) and is never reached, whatever x holds.
- **Ours:** copied on the ND-500 for this shape (src/planc/fe/lower.c case_unknown_end; the front end lets
  it pass, src/planc/fe/types.inc check_incase). Such a range beside other values or with an ELSE group, a
  first end that is not a constant, the ND-100 and the host stay refused by name.

## A REAL as an array index is taken with no message and cut to a word (K4P323, 2026-12-19)

- **Manual:** RM ND-60.117.5 p.100 (OCR page marker): the elements of an array are "uniquely identified by
  an index value from a continuous integer range or from a range of values of an enumeration set". A REAL
  index is not described.
- **Real PLANC-500 G** (gap list row 28 in docs/measurements/cross-compiler-gaps-2026-12-17.md): dcl/K4P323,
  `ma(x) =: n` with `ma(1:3)` an INTEGER ARRAY and `x` a REAL of the module. 0 diagnostics. The code is
  `F WCONV x,W1; W MOVE ma(W1),n` - the instruction `x CONVERT INTEGER` makes (the fraction dropped), then
  the element as for an INTEGER index.
- **Ours:** copied on the ND-500 for this shape (src/planc/fe/lower.c, dims_index). A REAL index on any
  other array or of any other form, the ND-100 and the host stay refused by name.

## CALL lines carry UNREASONABLE NO. OF OPERANDS in the listing but count as no diagnostic (ASP139, ASP140, 2026-12-19)

- **Manual:** ND-05.009.4 (ND-500 Reference Manual), CALL: `CALL <<subr. addr.>>,<<no of arg/s/BY>>,
  <arg1>,...`, opcode 0C3H; "When using CALL the address follows the instruction code in the following four
  bytes"; "The ENTF and ENTFN instructions are followed by the address of the local data area" (ENTF 0DDH,
  ENTFN 0DEH). RM ND-60.117.5 does not list the words PLANC-500 G takes after `$*`.
- **Real PLANC-500 G** (gap list row 29 in docs/measurements/cross-compiler-gaps-2026-12-17.md): pre/ASP139
  and pre/ASP140. `$* CALL n,m` and `$* CALLG n,m` have UNREASONABLE NO. OF OPERANDS behind their line in the
  listing, yet the compile ends with 0 DIAGNOSTICS and the object is written. The first operand of CALL, ENTF
  and ENTFN is written as the manual says, four bytes with no operand byte; a number there is four bytes too
  (`ENTF 5` DD 00 00 00 05, `ENTF -3` DD FF FF FF FD, `CALL 5,m` C3 00 00 00 05 C4 ..), so `ENTF 5` names
  address 5. The listing's disassembly of these lines is out of order and partly wrong (it is not the object).
- **Ours:** copied on the ND-500 (src/planc/be-nd500/emit.c raw_plain_line); no message is given, as on G.

## ADDR of a worked-out value is the address of a word of the frame that holds it (QF09, 2026-12-19)

- **Manual:** RM ND-60.117.5 p.197 (OCR page marker): "The ADDR standard routine takes as a parameter, an
  identifier of any data type ... It will return the address in memory of the corresponding data element."
  p.90: a pointer may be started with `ADDR(10)`, "the address of the integer constant 10". An expression
  such as `a + 1` under ADDR in a statement is not described.
- **Real PLANC-500 G** (gap list row 30 in docs/measurements/cross-compiler-gaps-2026-12-17.md): exp/QF09,
  `ADDR (a + 1) =: p` with INTEGER a and INTEGER POINTER p, 0 diagnostics. The code is `W1 := a; W1 + 1B;
  W1 =: B.24B:S; W2 LADDR B.24B:S; W2 =: p`: the value goes into the first free word of the frame and p
  gets that word's address. `OUTPUT(1,'I8',IND p)` then prints 1. The load of `IND p` that follows takes
  W1 (`R := W2; W1 := R.0B:S`), so after the LADDR W1 no longer counts as holding the word. Whether G
  forgets W1 at the LADDR or at the store into the word was not read in G's code (NOT VALIDATED); ours
  forgets it at the LADDR, which gives QF09's bytes and changes no other probe of tests/bytes/MATCH.
- **Ours:** copied on the ND-500 for `+` of two 4-byte INTEGER values (src/planc/fe/lower.c std_addr,
  src/planc/be-nd500/regs.inc addr_load). Every other value under ADDR, the ND-100 and the host stay
  refused by name.

## A routine declared twice, two PROGRAMs, and a name exported by two modules are taken (QH13, QR01, EXS05, 2026-12-19)

- **Manual:** not read for these cases in this round (NOT VALIDATED whether RM ND-60.117.5 forbids them).
- **Real PLANC-500 G** (gap list row 32): exp/QH13 declares `ff` twice in one module (INTEGER, then INTEGER2
  parameter), 0 diagnostics; both routines are in the object and `ff(b)` after them calls the second. dcl/QR01
  has two `PROGRAM`s in one module, 0 diagnostics, and two MSA groups in the object; ND Linker B01 keeps the
  first ("Redefinition of Main Start Address ... ignored"). dcl/EXS05 has two modules of one file export
  `shared`; both DDF groups are in the object and the linker keeps the first ("Redefinition of SHARED ...
  ignored"), the program prints 5.
- **Ours:** QH13 copied on the ND-500 (src/planc/be-nd500/emit.c own_routine_label). QR01 and EXS05 copied
  2026-12-20: one object per module, a further PROGRAM of a module is `planc_start_K`, and ndlink keeps the first
  of each with B01's warning text (docs/BUGS.md B35).

## MAC: `)KILL` of an undefined name forgets only its newest forward reference (FMAC-1408D, 2026-12-21)

- **Manual:** ND-60.096.01 `)KILL` not read for this case in this round (NOT VALIDATED what it says about forward
  references to a symbol that is still undefined).
- **Real MAC** (ND-100 oracle, docs/measurements/mac-kill-forward-refs-2026-12-21.md): with two or more references,
  `)KILL` drops only the newest; the older ones are filled by the next definition of the same name, with no
  diagnostic for the dropped one. Seen in NPL output: FE08 (`GO QX` twice before `SUBR AA,QX`).
- **Ours:** copied in src/mac (cmd_kill, sym_intern); test [34] in src/mac/tests/test_mac.c holds the real bytes.

## NPL: BONE / BZERO refuse the bit number written as the number 0 (BZ01..BZ65, 2026-12-21)

- **Manual:** not checked for this case (NOT VALIDATED what the NPL manual says about bit 0).
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/BZ*.npl): `A BONE 3` is `BSET ONE DA 30`, but a bit
  number written as the plain number `0` (or `00`) is `ILL. OPERATION -BONE-` / `-BZERO-` for every register (A, X,
  T, B, D, L, K) and for the zero register (`0 BZERO 0`). The same bit 0 written `"0"`, `-0` or as a `SYMBOL N=0` is
  taken: `0 BZERO "0"` is `BSET ZRO 0`, `A BONE -0` is `BSET ONE DA 0`. What came before stays written (`5 BONE 0`
  keeps `SAA 5`; `A BONE 3 BZERO 0` keeps the first `BSET`), and `IF A><V BZERO 0` keeps its `LDT V`. The bit tests
  take the plain 0: `IF A BIT 0 GO S` is `BSKP ZRO DA 0`. Two neighbours measured in the same round:
  `IF K BIT ...` (also C) is `ILL. ELEM -BIT-` while `IF K NBIT ...` is taken; and `IF 0 BIT n` tests the zero
  register field (`BSKP ONE 0`, nothing loaded), while `IF 5 BIT 0` loads A first (`SAA 5`, `BSKP ONE DA 0`).
  A quote that is not a constant after BONE/BZERO/SHZ names the last name it read (`0 BONE "1+N"` is `-N-`).
- **Ours:** copied in src/npl/compiler (expr.inc do_expr_stmt and word_on_t, stmt.inc cond_one).

## NPL: a statement that starts `0+R` keeps the zero register as its destination (RQ01..RQ58, 2026-12-21)

- **Manual:** not checked for this case (NOT VALIDATED what the NPL manual says about `0+R`).
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/RQ*.npl): `0+X` is `RADD SX` with no destination
  field, and every later step of the statement also works on the zero register, one register command each with no
  destination field: `0+X+1` is `RADD SX AD1`, `0+X+1+1` adds `RADD AD1`, `-1` is `RADD CM1`, `+0` is `RADD`, `-0`
  is `RSUB`, `+A`, `-A`, `/\A`, `\/A` are `RADD SA`, `RSUB SA`, `RAND SA`, `RORA SA`. The statement computes nothing
  that is kept: `0+X+1=:V` writes `RADD SX AD1` and then `STZ (V`, so V gets 0, not X+1, and `0+X+1=:A` is `COPY DA`.
  0 errors for all of them. `+5`, `*A`, `-C` and a `+C` that does not follow a register are `ILL. OPERATION`, after the
  `RADD SX` is written; the element is the operand when it is a name (`-C-`, `-A-`), otherwise the last name read
  (`0+X+5` is `-X-`). `A:=0+X+1` is not this case: it is `COPY DA`, `RADD SX DA AD1`.
- **The neighbour, not a fault:** `X+0+1` is one command, `RADD DX AD1` (A, T, D, L, B, P alike), and `X+0+C` is
  `RADD DX ADC`, the same fold as `X+A+1` / `X+A+C`; `X+0-1` and `X+0+2` are `RADD DX` and then `AAX` (RQ01..RQ31).
- **Ours:** copied in src/npl/compiler/expr.inc (do_zero_target, and the `+0` case of do_expr_stmt).

## NPL: `R:=0+1` and `R:=0+C` are one COPY; `+C` is legal only as the modifier of the step it follows (RK01..RK65, 2026-12-21)

- **Manual:** not checked for this case (NOT VALIDATED what the NPL manual says about `+C`).
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/RK*.npl): `R:=0+1` is `COPY DR AD1` and `R:=0+C` is
  `COPY DR ADC`, for A, D, T, L, X, B, P alike (RK01..RK12, RK35, RK36). Only the first `+1` or `+C` folds:
  `A:=0+C+1` is `COPY DA ADC`, `AAA 1`; `D:=0+C+1` is `COPY DD ADC`, `RADD DD AD1`; `A:=0-1` is `COPY DA`,
  `AAA 177777`. `A:="0"+1` is `SAA 0`, `AAA 1`: the quoted 0 is the number, not the zero register.
- **The odd part:** `+C` adds the carry only as the modifier of the one register step just before it: `A:=A+C`,
  `A:=B+C`, `A:=0+C`, `A:=A+B+C`, `A:=0+B+C`. Everywhere else `+C` is `ILL. OPERATION -C-`, the code before it kept:
  `A+C` and `B+C` as a statement (no code at all), `A:=V+C`, `A:=5+C`, `A:="0"+C`, `A:=0+1+C`, `A:=A+1+C`,
  `A:=0+C+C`, `T:=A+C+C`, `A:=A-B+C`, `A:=A/\B+C`, `A:=A=:T+C`. So `A+C` alone cannot add the carry to A, while
  `A:=A+C` can (COPY SA DA ADC).
- **Ours:** copied in src/npl/compiler/expr.inc (the `:=` case and the `+C` case of do_expr_stmt).

## NPL: GO FAR through a POINTER is ILL. OPERATION; GO POINTER is not (JI06..JI15, 2026-12-21)

- **Manual:** not checked for this case (NOT VALIDATED what the NPL manual says about GO FAR to a POINTER).
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/JI*.npl): `GO QQ` with QQ an INTEGER POINTER is
  `JMP I QQ` (JI01, docs/measurements/npl-segment-006-S3FS-2026-12-21/probes-round20), but `GO FAR QQ` and `CALL FAR QQ` are `ILL. OPERATION` and write an empty line in place of the
  jump: a local INTEGER POINTER, one declared `=?` and given room later, a DISP pointer, a DOUBLE POINTER alike
  (JI06..JI09, JI13), each one again (JI15). The statement after a `;` on the same line is still compiled (JI12).
  `IF A=0 GO FAR QQ` writes the compare (`SKP DA UEQ`), no jump, `ILL. OPERATION -GO-`, and its generated label
  `,0001` is listed in `)KILL` but never written (JI11). `CALL QQ` without FAR is equal to ours (JI14); GO FAR to a
  global POINTER is ILL. OPERATION as GO to it is (JI10).
- **The odd part:** FAR asks for a jump through a pool word, `JMP I (NAME`; for a pointer the jump is already
  indirect, and the compiler refuses the pair rather than writing either form.
- **Ours:** copied in src/npl/compiler/stmt.inc (do_go_call, and the IF cond GO case).

## NPL: a jump to a name carried from an earlier SUBR lists it in `)KILL`, in every SUBR that jumps (KL01..KL14, 2026-12-21)

- **Manual:** not checked for this case.
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/KL*.npl): a name that a SUBR only quotes (`A:="SPOP"`)
  or uses as the value of a declaration (`INTEGER POINTER QQ:=SPOP`, `INTEGER ARRAY AR:=(SPOP,XPOP)`) and never
  defines is not in that SUBR's `)KILL`. When a later SUBR jumps to it, by `GO`, `GO FAR` or `IF cond GO FAR`, the name
  is in that SUBR's `)KILL`, as an undefined name (on a line of its own, an empty line before it when it is the
  first), and again in each later SUBR that jumps to it (KL01, KL04..KL06, KL09, KL11, KL14). `CALL SPOP` writes
  `JPL I (SPOP` and does not list it (KL07); a quote in the later SUBR does not list it (KL08). Defined in the later
  SUBR it is listed as any label (KL13); jumped to in one SUBR and defined in the next, it is listed in both (KL12).
  A jump in the same SUBR as the declaration is listed there too (KL10).
- **The odd part:** the name is entered once, in the first SUBR, but behaves as a new local label of each SUBR that
  jumps to it, so the MAC text kills a symbol it never defined, once per SUBR.
- **Ours:** copied in src/npl/compiler/stmt.inc (do_go_call, and the IF cond GO case).

## NPL: the rest of a line over 128 characters is read as a line of its own (LT01..LT17, 2026-12-21)

- **Manual:** not checked for this case.
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/LT*.npl; docs/measurements/npl-segment-006-S3FS-2026-12-21
  probes-round23 LL01..LL16): a line of 127 characters is read whole; from 128 the compiler prints `***** TOO LONG
  INPUT LINE` (not counted as an error), keeps the first 127 characters and drops the 128th. The characters from the
  129th on are read as the next line, with a line number of their own, and compiled as any line: `A:=5` there writes
  `SAA 5` (LT01, LT07, LT11), `*SAA 5` writes `SAA 5` (LT02, LT08, LT12), `+2+3` is `ERROR IN EXPR.` (LT04, LT10,
  LL16), lower-case `xx` is `ERROR IN ELEMENT` and loses the line after it (LT03, LT09, LT13, LL04), `XX` is `ILL. ELEM
  -XX-` and loses the line after it (LT14). This holds after a `*` MAC line, a statement and a `%` comment alike; inside
  a comment the comment ends at the cut, so its tail is read as source.
- **The odd part:** a comment or a MAC line that runs over the edge turns its tail into NPL source.
- **Ours:** copied in src/npl/compiler/npl.c (lex_source_from, `rest`). A name alone followed by a `*` line loses that
  MAC line only (LT15), copied in eat_next_stmt.

## NPL: a name quoted in a SUBR and declared outside every SUBR later is a global name (KZ01..KZ06, KV01..KV06, 2026-12-21)

- **Manual:** not checked for this case.
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/KZ*.npl, KV*.npl): `INTEGER POINTER L2:=FCCLD` in a SUBR,
  then `INTEGER ARRAY FCCLD:=(1,2)` outside every SUBR, then more SUBRs: FCCLD is in no `)KILL` line, neither of the
  SUBR that quoted it nor of a later one (KZ01..KZ06). A jump target declared as a variable in the same SUBR
  (`GO L2` then `INTEGER POINTER L2:=5`, INTEGER, DOUBLE, ARRAY) is listed once in `)KILL`, in the place the jump
  gave it, with no empty line (KV01..KV05).
- **Also measured, not copied yet:** `INTEGER FCCLD=?` outside every SUBR and then `INTEGER ARRAY FCCLD:=(1,2)` is
  `ERROR, DOUBLE DEF` and writes an empty line for the array (round 23 FP01); our npl takes it with no message.
- **Ours:** copied in src/npl/compiler/stmt.inc (define_var).

## MAC: the listing file shows the source only, so a )FILL's words are seen in no listing (2026-12-21)

- **Real MAC** (ND-100 oracle, `)9ASSM NAME:MAC,"NAME:LST"` through npl-oracle.sh with ORACLE_MAC=1, one probe of three literals and a )FILL, not kept): the LST file
  holds the source lines only, with no addresses and no words; the literal pool that `)FILL` writes appears nowhere.
- **Ours:** `mac -L` (our own address listing, not a MAC feature) and `mac -S` (the debugger's source map) now give
  every word of a line, a `)FILL` of any size included (src/mac/src/mac_stmt.c, al_record).

## MAC: macro bodies, )KILL with ';' and a subtracted forward symbol (MG, MH, MK probes, 2026-12-21)

Measured on the real MAC (ND-100 oracle lane, npl-oracle.sh ORACLE_MAC=2; probes in
docs/measurements/npl-segment-006-S3FS-2026-12-21/probes-round24) with the macros of NPL-SOURCE-2 05-SSCOM.NPL:
- **`]` after body text on one line** (`A=6; ]`) ends the macro body; the text before it is the last body line (MG05, MH03).
- **`)KILL A; A=$PAR +1`**: the names of )KILL end at `;`, the rest of the line is assembled (MH10: DATA twice, 0
  diagnostics). **`SAA -A; JMP I (SPOP; )KILL A`**: a )KILL after `;` kills (MH07).
- **SDATA (`A=6`) after DATA with no )KILL A between** is ALREADY DEFINED A (MG03).
- **Odd:** an argument instruction whose operand SUBTRACTS a symbol not yet defined (`SAA -X`, `SAA 2-X`) is
  ILL. EXPRESSION at that line, even when X is defined later (MK01, MK05); a plain forward `SAA X` is no error (MK02,
  MK03). So a second FLEAV after the first one's )KILL A is an error (MH05). The word kept after the error was not
  measured.
- **Odd, the object after that error (round 25):** the word with ILL. EXPRESSION is `INHB` (022) in the BRF, and the
  real MAC writes NOTHING after it: no later word, no literal cell, no AFR (MK01, MK04, MK05 are BEG INHB only; MH05
  ends with INHB at the second FLEAV, the cells of the `)FILL` after it are missing). Every INHB in the 622 probe
  objects of tests/npl/probes is the last group too.
- **A forward argument reference in the BRF (round 25):** `SAA X` before `X=3` is `LR 170400` (the word with the
  constant part) and, at `X=3`, `AFR 000003 000001` (MK02); a name that is killed and never defined leaves the LR and no
  AFR (MK03). Measured with constant part 0 and an absolute name only.
- **Ours:** copied in src/mac/src/mac_macro.c (macro_capture_line) and mac_stmt.c (the )KILL split, arg8_subtracts);
  tests in src/mac/tests/test_mac.c [9b]. Macro body lines in our `-L` listing and `-S` map now carry the call line.
  Round 25: mac_stmt.c (ARG8 forward: LR + AFR; ILL. EXPRESSION word: INHB), mac_symtab.c (MAC_FIX_ARG8 writes the
  AFR), mac_brf.c (brf_write stops after an INHB word); test [35] in test_mac.c. All 23 round-24 probes now give the
  real MAC's BRF.

## PLANC-500 G: an empty RANGE, a VOID data-element and a LABEL READ take a word; a store chain reads its index again (row 33, 2026-12-22)

- **Real:** `INTEGER RANGE (5:1)` (lowest bound above the highest), also (300:1), (-1 : -5), (200:100), is one
  word of 4 bytes with 0 diagnostics; `7 =: c` of (-1 : -5) reads back 7 and `3 =: y` of (5:1) prints 3 - a value
  outside the range is stored and read as a whole word (tests/oracle/dcl QD25, QF02, QV02). The manual says nothing
  of an empty range. **Ours:** the same (layout.inc, the column EMPTY); refused on the ND-100, not measured there.
- **Real:** `VOID : v` and `VOID READ : v` of the module take 4 bytes of data (QD23, QG04, QV01); a `VOID : v`
  in a routine takes a frame word (QV01: the INTEGER behind it is B.30B). **Ours:** the same (the routine local
  since round two of row 33, storage_of in lower.c).
- **Real:** `LABEL READ : l1` inside a routine takes 4 bytes in the MODULE's data area (QD34, QV01); at the
  module level it is MISPLACED STATEMENT "LABEL" (QD30). **Ours:** the same since round two (layout.inc, place).
- **Real:** `2 =: b =: c(b)` loads b from memory again for the index (W4 =: b; W1 := b; W4 =: c(W1)) although W4
  holds it; `0 =: c(1) =: c(2)` writes the second store as W STZ, while `0 =: b =: k` stores the register twice
  (QE21, QN10, QV03). **Ours:** the same (regs.inc, val_store).

## PLANC-500 G: row 33, round two - code it leaves out, names it writes, places it picks (2026-12-22)

- **Real:** a statement that is only an operand - `q`, `a(r)`, `ADDR(q)`, `ADDR(a(r))` - makes no code at all;
  `q + r` alone is worked out (W1 := q; W1 + r) and thrown away. `q`, `a(r)` and `q + r` get WARNING EXPRESSION
  DOES NOT STORE A VALUE, ADDR gets none (tests/oracle/dcl K4P257, exp QV04). **Ours:** the same (lower.c,
  operand_only_statement).
- **Real:** `INTEGER READ : ir` declared in a routine lies in the MODULE's data area, not in the frame (dcl QV05,
  2270B), like `LABEL READ`. The manual says nothing of where it lies. **Ours:** the same on the ND-500.
- **Real:** an exported `INTEGER : one ALIAS 'UNO'` is defined as ONE (DDF ONE) but every use of it is DRF UNO, so
  the link of the program alone ends with 2 undefined entries (exp QV06); in a list `INTEGER : two, three, four
  ALIAS 'QUATRO'` with all three exported the object holds FOUR and no QUATRO (QM19). **Ours:** writes the same
  object (ir.h, def_plain).
- **Real:** `EXPORT (SYSTEM) xs` defines the data-element as #XS and reaches it through DRF #XS (exp QK18). The
  manual does not say what (SYSTEM) does to the name. **Ours:** the same for a data-element; a routine is refused.
- **Real:** DISPOSE writes W1 := pointer even when W1 holds the pointer already (exp QH16, QV07). **Ours:** the same.
- **Real:** `FOR i IN s` over an INTEGER RANGE (0:7) SET runs i up to 7 (W LOOPI i,7B), over a (0:40) set up to 63:
  the members rounded up to a power of two, less one, not the range's highest value (exp QE45, be FS01). **Ours:**
  the same.
- **Real:** `CASE d` with d of INTEGER RANGE (0:9) and `INCASE 12` takes 12 into the jump table (limit 14B, 13
  entries) with no message, although d can never be 12 (dcl NIC03). **Ours:** the same.

## PLANC-500 G: rows 31 and 33, round three (2026-12-22)

- **Real:** at a label written in the source (`out : statement`) every register is forgotten, also when the
  label is reached only by falling into it and no GO names it: behind `USING v1 ... ENDUSING`, `out :
  OUTPUT(1,'I4',v1.f)` loads v1.f into W1 (R := v1; W1 := R.0B), although W1 still holds the address of v1
  (exp QJ12 with a GO from inside the USING, QV08 with a GO from an IF behind it, QV09 with no GO). With no
  label G keeps the register past ENDUSING (exp USE02, W3 is used). The manual says nothing of registers at a
  label. **Ours:** the same (regs.inc, val_label_stmt; ir.h, source_label).
- **Real:** `IF s = 'hello' THEN` with BYTES s is the value form of the relation without its frame word: W1 CLR;
  W2 CLR; BY SCOPA s,text,0B; IF >< GO past the THEN part (gen GEN28 line 14). **Ours:** the same for `=` with
  the jump on false; the other forms are refused by name.
- **Real:** an exported routine named by operator characters (`EXPORT +! , *!`) is defined and referenced in
  the object under that name, (DEF,0 +!=#PCLC), (REF,0) +! (exp QK16). **Ours:** not compiled: nd500-as takes
  no such name (BUGS.md, QK16).

## PLANC-500 G: rows of arrays of arrays and arrays of two dimensions as sides of a store (rows 12 and 26, 2026-12-22)

- **Real:** a row of an array of arrays of words, `m(1) =: m(2)`, is a W SMOVE between two descriptors of eight
  bytes, each filled from the row's descriptor of twelve bytes: W SUB3 highest,lowest,B.d; Wn := lowest;
  Wn MULAD 4B,address; Wn =: B.d+4; W INCR B.d (gen GEN21 line 39; exp QV10, QV11 with H SMOVE and MULAD 2B,
  QV12, QV13). Every side's twelve bytes come first, then every eight; a row of BYTES (BR01) builds the target's
  twelve before the source's descriptor, which is the same order. The manual says only that a row of an array of
  arrays is an array. **Ours:** the same.
- **Real:** a store between arrays of two dimensions (a whole INTEGER ARRAY ARRAY, or a plane `c(2)` of an array
  of three dimensions) is a call of the library routine #MOVF with both descriptors of two dimensions in the
  parameter block, W1 := size of an element * 200000B + 2 (1000002B for words, 400002B for halfwords) and no IF K
  RET behind the call; behind it W1 is the next register given out, although the call before had left W1 the
  newest (dcl QL14 line 12, exp QV14). **Ours:** the same.

## NPL: a list does not go on at the next line outside @ICR; under @ICR a command with no ; waits for one (SL01..SL31, 2026-12-22)

- **Manual:** not checked for this case.
- **Real sources:** every declaration list that goes on after a `,` at the end of a line in the 142 SINTRAN NPL sources
  stands between `@ICR` and `@CR` (SUBR in CC-P2-N500 179, IP-P2-SEGADM 445, MP-P2-N500 1246, MP-P2-TAD 363,
  07-SINB-X 182, 09-CDR2 497, 20-COS-TAD-POF-CODE 1164; INTEGER ARRAY in RP-P2-ACCRT 49; data lists in parentheses
  and GOSW lists the same). None goes on in the `@CR` mode.
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/SL*.npl): under `@ICR` a SUBR or INTEGER ARRAY list goes
  on over the next lines, also over a comment line, an empty line and more than one line (SL03..SL06, SL12). Without
  `@ICR` the element after the `,` is the line end, and the error names the last name read: `SUBR XQA,XQB,` is
  `ILL. ELEM -XQB-` (SL01, SL14), `INTEGER V,` and `INTEGER ARRAY V(2),` are `DOUBLE DEF` (SL10, SL11), a data list
  `(1,2,` is `ERROR IN DATA EXPR -V-` (SL13). The statement after that line end is lost with it: a whole line, one
  statement of `INTEGER W; INTEGER ZZ` (SL17), a command line (`@ICR`, SL18), or the first entry label after a SUBR
  (SL14). A comment after the `,` changes nothing (SL19, SL22). A `,` then `;` gives the same error and loses nothing
  (SL15, SL16).
- **Under @ICR, a command with no `;`:** `@CR` with no `;` takes effect at the next `;` in the source, and the lines
  up to it are compiled as source (SL23 SL24 SL25 SL28); when no `;` comes, END OF FILE (SL26, Y624..Y626). A label
  defined on such a line, before the `;`, is written but not listed in `)KILL` (SL28; with `@CR;`, or without @ICR, it
  is listed: SL29..SL31). Why is not known.
- **The odd part:** the error names the name before the `,`, not the next line's; the line after it is lost.
- **Ours:** copied in src/npl/compiler/npl.c (skip_stmt: a `,` then the line end loses the next statement;
  lex_source_from: `cmd_wait`) and stmt.inc (do_subr: ILL. ELEM after a `,` that ends the list). The `)KILL` of
  SL28 is not copied: SL28 is in tests/npl/probes/OPEN.

## NPL: a POINTER at the head of a period chain is ILL. OPERATION outside a SUBR, LDX I NAME inside one (PK01..PK16, 2026-12-22)

- **Manual:** not checked for this case.
- **Real sources:** SINTRAN units U37 (`INTEGER POINTER PPTTIF:=TTIFIELD` in a SUBR, then `PPTTIF.FLAGB=:SVFLAGB`) and
  U42 (`INTEGER POINTER TTIF:=TTIFIELD` in SUBR BSCPC, then `A:=L=:TTIF."LRSA"`).
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/PK*.npl): an INTEGER POINTER declared inside the SUBR heads a
  chain as an INTEGER does: `LDX I NAME`, then the chain goes on, with or without a value in the declaration
  (`A:=RT.ACT` is `LDX I RT` `LDA ,X ,ACT`, PK04, PK05; `A:=L=:RT.ACT` stores, PK10; `RT.ACT.ACT`, PK16). When the name
  after the period is a quote or a plain INTEGER the `LDX I` stays and the error is `ERROR IN EXPR. -NAME-` (PK01..PK03,
  PK14, PK15). The same chain through a POINTER declared outside every SUBR is `ILL. OPERATION -RT-` with nothing
  written (PK06..PK08, PK13, and KB06 KB07), and so is a DOUBLE POINTER inside the SUBR (PK11).
- **The odd part:** where the pointer was declared decides whether the chain compiles. And `L=:RT.ACT` alone (PK09) is
  `LDX I RT` and then `ILL. OPERATION -,ACT-`, while `A:=L=:RT.ACT` (PK10) compiles the store.
- **Ours:** copied in src/npl/compiler/npl.c (parse_operand, the VAR.D1 chain head: a pointer is refused only when it
  is not local).

## NPL: a DISP value outside -128..127 is ILL. DISP and its names become global words (EDA*, EDN377, EDS377, 2026-12-26)

- **Manual:** not checked for this case.
- **Real sources:** kernel-match's generated preludes for ND's own NPL units write DISP values such as 170376 and
  177766 (docs/measurements/nd-source-errors-2026-12-26/README.md).
- **Real NPL-1896D** (ND-100 oracle, probes tests/npl/probes/EDA*.npl, EDN377, EDS377): `DISP v` is taken when the 16-bit
  word of v is -128..127: 0, 177, 177600, -200 (EDA0, EDA177, EDA177600, EDAM200). Every other value is
  `ERROR, ILL. DISP`: 200, 376, 400, 177577, -201, and `100+100` (EDA200, EDA376, EDA400B, EDA177577, EDAM201,
  EDA100P100), also in a SUBR (EDS377) and as `DISP DN=377` (EDN377, then `A:=DN` is `ILL. ELEM -DN-`).
- **The odd part:** the refused DISP does not drop its declarations: they are written as global words (`CS=*;0`,
  `CD=*;0;0`), so `X.CS` is `ERROR IN EXPR. -CS-` while `A:=CS` compiles as `LDA I (CS` (EDA400B). A global INTEGER
  declared after that PSID is `ILL. OPERATION` in `G:=2` (EDA400B). The limit is the 8-bit displacement of a `,B` / `,X`
  memory reference, but the compiler checks it at the DISP, not at the use.
- **Ours:** copied (src/npl/compiler/stmt.inc disp_value_fits, do_disp takes the path of a DISP of a variable).

## NPL: `A+"P"` with P a POINTER adds the pointer's own word; only A takes it (EA13, EQA01..EQA18, 2026-12-26)

- **Manual:** not checked for this case.
- **Real sources:** SINTRAN unit U40 `A + "NDPRO" =:X` (NDPRO a DISP INTEGER POINTER).
- **Real NPL-1896D** (probes tests/npl/probes/EQA*.npl): after A, `+ - /\ \/ *` with a quoted POINTER name is one memory
  instruction on the pointer's own word, reached as the pointer is: `ADD ,B NP` (DISP pointer), `ADD LP` (pointer of
  the SUBR), `ADD I (GP` (pointer outside every SUBR), `ADD ,B ,DP` (a DOUBLE POINTER is one word here too). `V+"NP"`
  loads V into A first (EQA08); `+1` after it is `AAA 1` (EQA09). T, X, AD as the register (EQA03, EQA04, EQA07, EQA15,
  EQA17) and `A XOR "NP"` (EQA14) are `ILL. OPERATION` naming the pointer (`-,DP-` for the DOUBLE POINTER).
- **The odd part:** a quote of an INTEGER is its address as a literal (`ADD (NI`, EQA13), a quote of a POINTER is the
  pointer's word itself, and `X:=A+"NP"` (EQA15) is refused because X is then the register.
- **Ours:** copied (src/npl/compiler/expr.inc, the operator loop: O_PTRSELF after an operator; the XOR element).

## PLANC-100 F: a routine name behind LDA, STA or ADD in `$*` is JMP I to the routine; RETURN alone is a REF word (2026-12-24)

- **Probes** (tests/oracle100, real objects in tests/nd100-golden, PLANC-100 F under nd100x, 0 diagnostics each):
  IO24 `$* LDA main`, AU03 `$* LDA dbl`, AU04 `$* STA main`, AU10 `$* ADD dbl`, AU08 (a call of dbl, then `$* LDA
  dbl`), AU11 (two such lines), AU09 `$* JPL dbl`.
- **Real PLANC-100 F:** the word is 125020B, JMP I to the word of the list that holds the routine's entry address
  (LR 460 for dbl, LR 470 for main), whatever LDA, STA or ADD said: the instruction's own code is dropped, and the
  program jumps into the routine when the line is reached (AU03 and AU04 run until the oracle stops them, `USER
  BREAK`). The word is the one the calls of the routine use (AU08). JPL gives JPL I to that word, a call (AU09).
- **The same family, not built:** `$* RETURN` (IM138, AU07) is a word of its own with REF RETURN at it, in place of
  an instruction; `$* SAA 5,` (IN30) is JMP I to a word with REF ","; `$* FOO` and `$* JMP FOO` (AU01, AU05) are
  ILL. REFERENCE(S). Why RETURN and "," become outside names and FOO does not was not found.
- **Ours:** copied for LDA, STA, ADD and JPL (src/planc/fe/asm100.inc a1_mem, format 103 in
  src/planc/be-nd100/emit100_asm.inc); the rest stays refused by name (BUGS.md B42).

## PLANC-100 F: two imported names alike in their first seven characters become one outside name (2026-12-24)

- **Probes** (tests/oracle100 NS71 to NS75, real objects in tests/nd100-golden): two imported routines `sleepera` and
  `sleeperb` (NS71), `SLsleep` and `SLsleepShort` as in the SLIB include (NS72, NS74, NS75), two imported INTEGERs
  `countera`, `counterb` (NS73).
- **Real PLANC-100 F:** no message. Each name keeps a word of its own in the list, both words carry REF of the same
  seven characters (REF SLEEPER twice, REF SLSLEEP twice, REF COUNTER twice), so both names reach whatever the
  loader binds to that one symbol. A name that is not used writes no word (NS72, NS75).
- **Ours:** the same for two imported routines (src/planc/be-nd100/emit100_mod.inc mod_two_imported_routines); two
  imported data-elements stay refused (the register memory would take them for one).

## NPL: the number 0 into a one-bit register is ILL. OPERATION; "0" is taken (FK01..FK28, 2026-12-25)

- **Probes** (tests/npl/probes FK01..FK28, real NPL-1896D on the ND-100 oracle lane): `R:=0`, `R:=1` and `R:="0"` for
  each of K Z Q O C M; `K:=0; GO L4`; `K:=0` after a GO and in a chain of statements; `K:=2`, `K:=-0`, `K:=00`, `K:=0B`
  and `K:=ZZ` with `SYMBOL ZZ=0`.
- **Real NPL-1896D:** `R:=1` is BSET ONE SSR. `R:="0"`, `R:=-0` and `R:=ZZ` (ZZ=0) are BSET ZRO SSR. The bare number
  (`R:=0`, `R:=00`) is `ERROR, ILL. OPERATION -R-` and writes no word, on all six registers; the rest of the line goes
  on (`K:=0; GO L4` keeps its JMP). `K:=2` is the same error, `K:=0B` names `-0B-`.
- **Why it matters:** the decompiler texts wrote `K:=0`; the real compiler left six words out of 025-S3IRPIT.
- **Ours:** copied (src/npl/compiler/expr.inc CONST_LOAD: the ZRO row takes only a 0 that is not the bare number).
  npl-rev writes BSET ZRO SSR as `R:="0"`.

## NPL: GO and GO FAR to a name not known in the SUBR list it as UNDEF; no error (GU01..GU08, 2026-12-25)

- **Probes** (tests/npl/probes GU01..GU08): `GO FAR LOGPH` and `GO LOGPH` with LOGPH given only by a MAC line
  `*LOGPH=10376`, with no definition at all, in two SUBRs, after a POINTER that names it; `CALL LOGPH` for comparison.
- **Real NPL-1896D:** 0 errors. The word is JMP I (LOGPH (JMP LOGPH for GO), the MAC text gets `)KILL LOGPH` after the
  SUBR, and the listing gets a line `%****UNDEF: LOGPH`. CALL LOGPH gives JPL I (LOGPH with no UNDEF line and no KILL.
  The `*LOGPH=` line passes to MAC, so the word still gets the value; the KILL takes the name away after the SUBR.
- **Ours:** already the same on all eight probes.

## NPL: an UNDEF name after a full `)KILL` line of 8 names gets an empty line before it (UK01..UK12, 2026-12-25)

- **Probes** (tests/npl/probes UK01..UK12, real NPL-1896D, 0 errors each): one SUBR with 7, 8, 9, 15 or 16 local
  labels that come before an undefined name (`GO FAR RET`, `GO RET`) in the hash order of `)KILL`; two undefined names
  in a row; a defined name after the undefined one; the undefined name first; and the SUBR CRARR of L07 025-S3IRPIT.
- **Real NPL-1896D:** names go 8 to a `)KILL` line, and an undefined name starts a line of its own. When the line
  before it holds 1 to 7 names it is written and the undefined name follows on the next line (UK01 7 names, UK03 9,
  UK10 15). When it holds exactly 8, the real compiler writes the 8 names, then an EMPTY line, then the undefined
  name (UK02, UK04 16 names, UK05, UK06, UK08 with `GO`, UK12 CRARR). A second undefined name right after the first
  gets no empty line (UK05, UK09). This is the same thing as the empty line before an undefined name that is first
  (GU01, Y31..Y38): a full line is written when the ninth name comes, and an undefined name then ends the line it
  finds, even when that line is still empty.
- **Effect:** only the MAC text: an empty line assembles to nothing (L07 025 and K05 025 texts, same words and BRF).
- **Ours:** copied (src/npl/compiler/stmt.inc flush_kill, kill_line_end).

## MAC: an absolute location line starts an area that the object counts from 0 (MO01..MO17, 2026-12-25)

- **Probes** (tests/mac/origin, real MAC FMAC-1408D, 000000 DIAGNOSTICS each).
- **Real MAC:** places in the object count from 1 (A is A+1 in SRL, AFR and LR) until a line `N/` with an absolute
  value. That line is SFL N, and from there a place is the address itself: AFR target and position, a P-relative
  placeholder (minus the place of the instruction), and LR of a label defined there. A location line with an address
  (`*3/`, `V/`) is SRL and goes on in the area of that address: `V/` with V from the first area goes back to counting
  from 1 (MO16). A label keeps the counting of the area it was defined in (MO11: LR 000002 inside an absolute area).
- **Ours:** copied (src/mac/src/mac_brf.c brf_origin, brf_place, brf_sym_value). docs/npl/brf-output.md still says
  `N/` is SRL N+1; that row was measured on `*N/` lines only.

## MAC: a displacement outside -200..177 is RANGE EXCEEDED; I and I ,X make a number P-relative (RA, RB, RC probes, 2026-12-25)

- **Probes** (tests/mac/range RA01..RA18, RB01..RB22, RC01..RC06, real MAC FMAC-1408D, each at 026001 after `26000/`).
- **Real MAC:** the displacement of a memory reference or a conditional jump must be -200..177 octal, or the line
  prints `**** ERROR AT: <address> **** RANGE EXCEEDED` and counts one diagnostic. A number operand is an ADDRESS, made
  P-relative, in every mode without ,B where the hardware adds P: no mode, `I`, and `I ,X` (((P)+D)+(X)). So
  `LDX I 30,X` at 037352 is RANGE EXCEEDED (RA01..RA03); `LDX I *+30,X` is the word 057030 (RB15). With `,X` alone or
  `,B` the number is D itself (`LDA ,X 177` taken, `LDA ,X 200` refused). After an absolute location line the place
  is the address: `LDA I 26200` at 026001 is D = 177 (RB07).
- **The word written anyway:** opcode and modes plus D as a 16 bit number, plus 0400 when bit 7 of D is 1. `LDA ,X 200`
  is 046600, `LDA I 30` at 026001 is 017027 (the borrow runs into the opcode).
- **No check on a forward reference:** `LDA L` with L 200 words on (RC01) or `JAZ L` (RC05) gives no diagnostic; the
  AFR group adds the full value.
- **Ours:** copied (src/mac/src/mac_symtab.c mac_rel8_word, mac_stmt.c). Our mac without -B (the TSS image path) still
  reads a number with no mode as D.

## MAC: the table holds 3584 names; the 3585th is TABLE FULL / LOCAL and the assembly ends (TJ, TK, TL probes, 2026-12-25)

- **Probes** (tests/mac/range TJ01..TJ07, TL01..TL05; TK01..TK08 and TG01..TG06 in the measurement page).
- **Real MAC:** 3584 names defined with `NAME=*` assemble; the definition of the 3585th prints
  `**** ERROR AT: <address> **** TABLE FULL / LOCAL`, and no word from that line on is written (the BRF stops there).
  A `)KILL` gives a place back (TJ03, TJ04). A name that is only used (a forward reference, also in a literal) takes no
  place until it is defined (TJ05, TJ06, TK07). A `)KILL` of a name never seen takes none (TK02). A literal takes none
  (TK04). Each `)MCDEF` takes one, and a `)KILL` of the macro's name gives it back (TL01..TL05).
- **Ours:** copied (src/mac/src/mac_symtab.c mac_local_take, sym_take_local; mac_macro.c; mac_cmd.c). Not measured: a
  second `)MCDEF` of the same name, and `)PCL`.
- **What a text does about it:** names declared outside every SUBR are in no KILL list the NPL writes. disk-reverse.py
  `kill_after_last_use` writes `*)KILL` lines for them after the RBUS that follows their last use, when the text fills
  the table; the real NPL passes such a line on (tests/npl/probes NK01, NK02).

## MAC: a literal of a name defined after its use gets a cell per use; still undefined at the )FILL, one cell (LP01..LP09, 2026-12-26)

- **Probes:** tests/mac/literal LP01..LP09 (MAC text, BRF, console log and the BRF groups in octal of each), the real
  FMAC-1408D on the ND-100 oracle lane, 0 diagnostics each.
- **Real MAC:** the uses of `(NAME` made while NAME is not defined each get a cell of their own when NAME is defined
  before the `)FILL` (LP02: 3 x `JPL I (QX`, 2 x `JMP I (QY`, both defined before the `)FILL`: 5 cells, in the order
  of the uses; LP08: `QZ=5` before the `)FILL`, 3 uses, 3 cells holding 5). When NAME is still undefined at the
  `)FILL`, all those uses share one cell, at the place of the first use's cell (LP01: QY defined after the `)FILL`, 1
  cell with both references, between the QX cells; LP05, LP09). A literal whose value is known at the use shares a
  cell as before: a number (LP03), a name defined earlier (LP04), `(QX+1` after QX's definition (LP06); such a use
  never shares the cell of an earlier use made before the definition (LP06: 2 uses before, 2 after: 3 cells). A
  second `)FILL` starts a new pool (LP05). With no `)FILL` at all the real MAC writes no pool (LP07).
- **Odd:** the manual does not say a cell may be shared or not depending on where the name is defined. Seen in L07
  065-S3SIPIT (U12 of docs/measurements/nd-source-shifts-2026-12-26): CHSEN, defined before the `)FILL`, has 3
  cells; ERRET, defined after it, has 1.
- **Ours:** copied (src/mac/src/mac_expr.c literal_intern makes a cell per use of an undefined name; mac_cmd.c
  literal_merge_undefined makes the cells of a name still undefined at the `)FILL` one). Before, ours always shared.

## NPL: ILL. OPERATION on a load names the last name read, not the operand or the register (IN01..IN52, 2026-12-26)

- **Probes** (tests/npl/probes IN01..IN52): `R:=operand` for R in A B T X D, the operand a quoted BASE name, a quoted
  INTEGER, a quoted BASE field, a quoted DISP field, a quoted SYMBOL, a number, a variable, a flag word and unknown names.
- **Real NPL-1896D:** when the register cannot load the operand (B and D cannot load an address, D cannot load a
  number), the element is the last name the statement read. Inside a quote that is the last name of the quote:
  `B:="SBF"` -SBF-, `B:="SBF+1"` -SBF-, `B:="1+IV"` -IV-, `D:="SY"` -SY- (SY a SYMBOL). A flag word is a name too:
  `A:=Q`, `A:=K`, `A:=Z`, `A:=O`, `A:=M` name the flag. With no name after the register it is the register: `D:=5` -D-.
- **Ours:** copied (src/npl/compiler/expr.inc err_op_rq).

## MAC: a macro parameter at a line end swallows the line end; `*` splits a term (FMAC-1408D, 2026-12-27)

- **Manual:** ND-60.096.01 sec 4.2.9.2: a dummy parameter is replaced only when a blank or the line end follows it,
  and that character is not copied. Sec 3.2.1.3: `*` is the special symbol whose value is the location counter;
  sec 3.2.1.4 names `+`, `-` and `@` as the only operators, so `*` is no multiply.
- **Real MAC** (ND-100 oracle, tests/mac/macro): a parameter at the end of a body line takes the line end with it,
  so the next body line is the rest of the same line (`SAA $FLD` then `SWAP SB DX`, called with 3, is the one word
  `SAA 3SWAP SB DX`, XM08). A line still open when the body ends is dropped: the call writes no word (XM06, XM12,
  XM14), and the open line does not run into the body of the next call (XM13). `5*10` is `5 + * + 10` and `5*` is
  `5 + *` (XM07, XM11). `*` as the first word of the program is `LR 1` (ours gives the same; why 1 was not read,
  XM11). An undefined name (`3SWAP`) writes `LR 0` with no diagnostic (XM08, XM11).
- **Ours:** copied (macro_expand in src/mac/src/mac_macro.c, the `*` term split in eval_expr, mac_is_number in
  src/mac/src/mac_expr.c). Not copied: the undefined name keeps our undefined-operand error (the word is the same).
  Not measured: `-5*10` (ours adds the `*` term, as after a blank), a parameter followed by `,` or `;` (ours
  replaces it, as before).

## PLANC-500 G: ABS of a set wider than 31 elements loads a byte register with a two-byte constant (ABSSET, BE22, 2026-12-31)

- **Manual:** ND-05.009.4, Table 13 "Treatment of constants as operands" (page 119): for a BY operand a `:H`
  (two-byte, `0CEH`) constant is IOS, illegal operand specifier. The legal form is a `:B` constant (`CD`).
- **Real PLANC-500 G** (nd500x, tools/oracle/planc500-oracle.sh): `ABS big =: i` with `big` an
  `INTEGER RANGE (0:99) SET` lists `(LDI,4) BY1 := 200B` and writes `04 CE 00 80` (BY2 gives `05 CE 00 80`,
  tests/bytes/golden/BE22.NRF). 128 fits in one byte, so `04 CD 80` would be legal. A set of 31 elements or fewer
  gives a one-byte constant and is legal. Inline assembly such as `$* BY1 =: 500` (ASP57, ASP65-ASP67, ASP69)
  gives the same illegal form; that is the programmer's text, not the compiler's choice.
- **On an emulator:** nd500x and RetroCore trap on it (trap 34), for ND-500 and ND-5000 (Ronny's decision,
  2026-12-31). A program that reaches such an ABS stops there.
- **Ours:** copied (`by1 := $128:h`, the same bytes). Affected tests: tests/oracle/be/BE22.PLNC,
  tests/tutorial/ch13/T1307.PLNC, tests/oracle100/SU06.PLNC built for the ND-500, and the ASP inline-assembly
  tests named above.
