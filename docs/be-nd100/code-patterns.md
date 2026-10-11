# What PLANC-100 F generates: a first catalogue

A start, in the form of `docs/be-nd500/code-patterns.md`. Source: the `NAME.CODE` files the
ND-100 oracle wrote on 2026-10-12 for `HELLO`, `GEN01` and `BE01` (`tools/oracle/
run-probes100.sh tests/oracle100/*.PLNC`, results under `oracle-out/nd100/NAME/`). A
`NAME.CODE` file is BRF-LINKER's `LIST-BRF-CODE` of the compiler's BRF object.

Two kinds of statement are kept apart here:

- **Listing**: copied from the `.CODE` file. That is a measurement.
- **Reading**: what the lines mean. A reading rests on the RM (`ND-60.117.5`, Appendix D 0.2,
  the ND-100 stack element and register use), on the BRF format digest in the NDInsight
  repository (`SINTRAN/File-Formats/BRF-FILE-FORMAT.md`), and on the instruction names the
  linker prints. A reading is not checked against the ND-100 instruction manual yet; section 7
  lists what is open.

## 0. How to read a `.CODE` file

```
   456     24 LNF       6
   456              44105 LDA * 105
   521     20 REF  5INIT
   522      2 LR        0
   527      6 AFR     527,522
```

Column 1 is the load address in octal, relative to the start of the unit. A line with a small
number and a name (`24 LNF`, `20 REF`, `2 LR`, `6 AFR`, `11 AFL`, `14 MAIN`, `17 BEG`, `32
LONG`, `21 END`, `23 EOF`) is a BRF control group: its number, its name, its arguments. A line
with a six-digit octal word is one loaded word, followed by that word printed as an
instruction. **Data words are printed as instructions too**: `44105 LDA * 105` at 456 in
`HELLO` is the two characters `HE` (110 105 octal).

The groups, from the BRF digest: `LNF n` = n words follow and are loaded as they are; `LR w` =
load w plus the unit's base (a relocated address); `REF name` = this word refers to the
external `name`; `AFR w1,w2` = add w1 to the word already loaded at w2; `AFL n` = move the load
address n words on, filling with zeros; `MAIN name` = this is the start address.

There are no source line numbers in the file. Which words belong to which statement is worked
out from the order of the source.

## 1. Data layout

All data of a module comes first, in declaration order, in the same area as the code (a
one-bank program; the load log says `FREE: P ...` and `PROGRAM-INFORMATION` gives an empty
data range).

`GEN01`, listing:

```
     1     11 AFL     455              INTEGER ARRAY : stack(0:300)   301 words = 455 octal
   456     24 LNF      45
   456                  1              INTEGER1 : b1 := 1
   457                  2              INTEGER  : w1 := 2
   460                  3              INTEGER1 : b2 := 3
   461                  4              INTEGER2 : h1 := 4
   462                  5              INTEGER1 : b3 := 5
   463                  0              INTEGER4 : w2 := 6             two words, high first
   464                  6
   465                  7              INTEGER1 : b4 := 7
   466                  1              BOOLEAN  : f1 := TRUE
   467                 10              INTEGER1 : b5 := 8
   470                101              BYTE : c1 := #A
   471                102              BYTE : c2 := #B
   472              40001              REAL : r1 := 1.5               three words
   473             140000
   474                  0
   475                 11              INTEGER1 : b6 := 9
   476              40220              REAL8 : r2 := 2.5              four words
   477                  0
   500                  0
   501                  0
   502                 12              INTEGER1 : b7 := 10
   503                  2              ENUMERATION (red, green, blue) : e1 := blue
   504                 13              INTEGER1 : b8 := 11
   505                 11              INTEGER RANGE (0:10) : g1 := 9
   506               1747              INTEGER RANGE (0:1000) : g2 := 999
   507                  1              INTEGER RANGE (0:100000) : g3 := 99999    two words
   510             103237
   511             177777              INTEGER RANGE (-1:1) : g4 := -1
   512                377              INTEGER RANGE (0:255) : g5 := 255
   513                400              INTEGER RANGE (0:256) : g6 := 256
   514             177600              INTEGER RANGE (-128:127) : g7 := -128
   515             177777              INTEGER RANGE (0:65535) : g8 := 65535
   516                 14              INTEGER1 : b9 := 12
   517                  0              INTEGER POINTER : p1 := NIL
   520                  0              INTEGER1 : b10
   521                  0              INTEGER : w3
   522                  0              INTEGER2 : h2
   523     11 AFL      10
   533     14 MAIN MAIN
```

(The right-hand column is added here from the source; the middle column of the listing, the
word printed as an instruction, is left out.)

What the listing shows:

- **Every simple variable takes at least one whole 16-bit word.** `INTEGER1`, `BYTE`,
  `BOOLEAN`, an enumeration, and every range that fits 16 bits take one word each. There is no
  byte packing and no padding question for simple variables: they follow each other word by
  word. This is why `INTEGER1` arithmetic is not cut to 8 bits on the ND-100
  (`nd100-vs-nd500.md` 3.3).
- `INTEGER` and `INTEGER2` are one word. `INTEGER4` is two words, high word first.
- A range that does not fit 16 bits (`0:100000`) gets two words. A range `0:65535` gets one.
- `REAL` is three words (the 48-bit format; the machine was started with `fpp = 48`). `REAL8`
  is four words.
- A pointer is one word; `NIL` is 0.
- `TRUE` is 1.
- An array of `INTEGER` is one word per element (`stack(0:300)`: `AFL 455`).
- `BYTES` is packed two characters to a word, the first character in the high byte
  (`HELLO`: `msg(0:11) := 'HELLO, WORLD'` is the six words `44105 46114 47454 20127 47522
  46104` at 456 to 463).
- Between the data and the first code there is an `AFL 10` (eight zero words) in all three
  probes. What they are for is open.

## 2. Program entry and exit

`HELLO`, listing:

```
   474     14 MAIN MAIN
   474             171400 SAX 0
   475             135024 JPL I * 24          -> word at 521: REF 5INIT
   476                  0                      patched by "AFR 0,476" at the end
   477      2 LR        1                      address 1, relocated: the array "stack"
   500                455                      301: the number of words in "stack"
   501                  0
   502                  0
   503             170401 SAA 1               first statement of the program
   ...
   520             135006 JPL I * 6           -> word at 526: REF 5QUIT
   521     20 REF  5INIT
   ...
   526     20 REF  5QUIT
```

Reading: the main program starts with `SAX 0` and a call (`JPL I`) of the runtime routine
`5INIT`, followed in line by five words that `5INIT` takes: a word that is patched at the end
of the routine (section 3), the address of the stack array named in `INISTACK`, its size in
words, and two zero words. RM Appendix D: "5INIT is invoked from main programs and from
routines with INISTACK invocations". The program ends with a call of `5QUIT`.

`GEN01`, whose main program is only `INISTACK stack`, is exactly that and nothing more:
`SAX 0`, `JPL I` to `5INIT`, the five words, `JPL I` to `5QUIT`.

Calls of runtime routines and of other externals always go through a word that holds the
address: `JPL I * n`, where the word `n` further on is a `REF name` group. These address words
are collected after the code of each routine.

## 3. Routine entry and exit

`BE01`, `ROUTINE VOID,VOID : r0` with the body `g + 1 =: g`, listing:

```
   460             146547 COPY AD1 SL DX      entry point
   461             135006 JPL I * 6           -> 467: REF 5ENTR
   462                  0                      patched by "AFR 0,462"
   463              45005 LDA I * 5           -> 470: LR 456, the address of g
   464             172401 AAA 1
   465               5003 STA I * 3           -> 470 again
   466             135003 JPL I * 3           -> 471: REF 5LEAV
   467     20 REF  5ENTR
   470      2 LR      456
   471     20 REF  5LEAV
   472      6 AFR       0,462
```

Reading:

- A routine starts with `COPY AD1 SL DX` and a call of `5ENTR`, with one word in line after
  the call. A routine ends by calling `5LEAV` (RM Appendix D: `5ENTR` builds the stack element,
  `5LEAV` is for RETURN and ENDROUTINE, `5ERET` for ERRETURN).
- The in-line word is filled in by an `AFR` group that comes after the routine's last word,
  when the compiler knows the number. The numbers in `BE01`:

  | routine | parameters and locals in the source | AFR value | slots the code uses |
  |---|---|---|---|
  | `r0` | none | 0 | none |
  | `r1(p)` | p | 1 | B-172 |
  | `r3(p,q,r)` | p, q, r | 4 | B-172, -171, -170 and a temporary at -167 |
  | `sub(p,q)`, result INTEGER | p, q | 3 | B-172, -171 |
  | `twice`, in-value and result INTEGER | none | 1 | B-172 (the in-value is stored there) |
  | `addto(p)`, in-value and result INTEGER, local x | p, x | 3 | B-172 (p), -171 (in-value), -170 (x) |
  | `fact(n)`, result INTEGER | n | 2 | B-172 |
  | `loc(p)`, result INTEGER, locals x, y, z | p, x, y, z | 5 | B-172 (p), -170 (x), -167 (y), -166 (z) |

  For `r0`, `r1`, `r3`, `twice` and `addto` the value is the number of words of the stack
  element the code uses after the fixed part. `sub`, `fact` and `loc` have one more than the
  code is seen to use; all three have no in-value and an INTEGER result. Whether that word is
  kept for the result is a guess and is open.
- A global is reached through an address word after the routine (`LDA I * 5` -> `LR 456`),
  not by a direct address.
- Parameters and locals are addressed from the B register with negative offsets: the first
  parameter is `,B - 172` (octal), as the RM table says (LINK -200, PREVB -177, FREES -176,
  EOS -175, SYS -174, ERRCODE -173, first parameter -172).

## 4. A call

`BE01`, in `fact(n)`: `n * fact(n-1) RETURN`, listing:

```
   566              44606 LDA ,B - 172        n
   567             172777 AAA - 1             n - 1
   570              54602 LDX ,B - 176        X := FREES, where the new stack element will be
   571               6006 STA ,X 6            the parameter, word 6 of the new element
   572             134363 JPL * - 15          call fact (its entry point, 555)
   573             135005 JPL I * 5           -> 600: REF 5ERET
   574             120606 MPY ,B - 172        result (in A) times n
   575             135002 JPL I * 2           -> 577: REF 5LEAV   (RETURN, value in A)
```

Reading:

- The caller writes the parameters straight into the place where the callee's stack element
  will be: `X := FREES` (the caller's `B - 176`), then parameter k goes to `X + 6 + k`. Word 6
  of an element is the callee's `B - 172`, so B points 200 (octal) words past the start of the
  element, as in the RM table.
- A scalar parameter declared without `READ`/`WRITE` is passed as its **value** here (`STA ,X
  6` of `n - 1`).
- The result of a routine comes back in the A register (RM Appendix D: BOOLEAN, BYTE,
  INTEGER1, INTEGER2, ENUMERATION in A).
- **The word after every call is `JPL I` to `5ERET`.** Together with the entry instruction
  `COPY AD1 SL DX` (the link register plus one is copied to X) this is read as the two-exit
  call of `docs/ir.md` section 6: a normal return comes back one word after the link, an
  ERRETURN comes back at the link and so runs the `JPL I 5ERET`, which passes the error on to
  the caller's caller. The run of `BE04` fits: an ERRETURN with no handler anywhere ends in the
  runtime's `NO ROUTINEERROR HANDLER, ERRETURN=000007B`. The single instructions were not
  stepped in the emulator to prove this reading.
- A routine in the same module is called directly (`JPL * - 15`), a runtime routine through
  an address word.

## 5. A store and an add

From section 3: `g + 1 =: g` with `g` a global is

```
   LDA I * 5        load g through its address word
   AAA 1            add the constant 1 to A
   STA I * 3        store to g through the same address word
```

and from `BE01`, `loc(p)`: `p =: x`, `x + 1 =: y`, `3 =: z`, `y + z RETURN` with locals is

```
   604              44606 LDA ,B - 172        p
   605               4610 STA ,B - 170        =: x
   606             172401 AAA 1               x + 1   (x is still in A)
   607               4611 STA ,B - 167        =: y
   610             170403 SAA 3               3
   611               4612 STA ,B - 166        =: z
   612              60611 ADD ,B - 167        z + y   (z is still in A)
   613             135002 JPL I * 2           -> 5LEAV
```

What the listing shows: the compiler keeps track of what is in A across statements (no reload
of `x` or `z`), small constants are loaded with `SAA n` and added with `AAA n`, and a multiply
by a constant uses a constant word after the routine (`r3`: `MPY * 11` with the words 144 and
12 octal, 100 and 10, in an `LNF 2` group). `@ * 2` in `twice` is a shift: `SHA 1`.

## 6. OUTPUT and a BYTES parameter

`HELLO`: `OUTPUT(1,'A12',msg)`, listing:

```
   503             170401 SAA 1               the device number 1
   504              54602 LDX ,B - 176        X := FREES
   505               6006 STA ,X 6            first parameter
   506             170402 SAA 2
   507             144151 SWAP CLD SA DD
   510              50012 LDT * 12            -> 522: the address of the text 'A12'
   511              32007 STF ,X 7            three words at X+7
   512             170413 SAA 13
   513             144151 SWAP CLD SA DD
   514              50007 LDT * 7             -> 523: LR 456, the address of msg
   515              32012 STF ,X 12           three words at X+12
   516             135006 JPL I * 6           -> 524: REF 5UTBY
   517             135006 JPL I * 6           -> 525: REF 5ERET
   ...
   522      2 LR        0                      becomes 527 through "AFR 527,522"
   523      2 LR      456
   527              40461                      'A1'
   530              31000                      '2' and a zero byte
```

Reading: `OUTPUT` with an `A` format is a call of the runtime routine `5UTBY` with three
parameters. A BYTES value is passed as **three words**, written with one `STF` (which stores
T, A and D): the address in T, zero in A, and the upper index in D (2 for the three characters
of `'A12'`, 13 octal = 11 for `msg(0:11)`). The format text is a constant placed after the
routine's address words. The entry map of `BE01`, which only uses `I` formats, has `5UTI4` where `HELLO` has `5UTBY`.

## 7. Open

- The addresses in a `.CODE` file are one higher than the linker's entry map for the same
  program (`HELLO`: `MAIN` at 474 in the listing, `MAIN.......473` in the map; `PROG` header
  start word 0473). Whether the listing counts from 1 or the load base differs was not worked
  out. The same question decides what `LR 1` in the `5INIT` words points at.
- The eight zero words (`AFL 10`) between the data and the first code.
- The extra word in the `AFR` value of `sub`, `fact` and `loc` (section 3).
- The two zero words after the stack size in the `5INIT` words.
- Every instruction reading above (`COPY AD1 SL DX`, `SWAP CLD SA DD`, `STF`, `JPL I`) is from
  the linker's instruction names and the RM, not from the ND-100 reference manual or a traced
  run.
- Not looked at yet: IF and loops, array indexing, records, BYTES moves, INTEGER4 and REAL
  arithmetic, `ON` handlers, `IMPORT`/`EXPORT`, two-bank code. The listings are there for the
  probes that compile: `oracle-out/nd100/BE02`, `BE03`, `BE05`, `BE06`, `BE10`, `BE11`, `BE12`,
  `BE14`, `BE33`, `TRAP1` to `TRAP3` after a run of `run-probes100.sh`.
