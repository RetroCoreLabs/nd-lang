# Where BYTES lies when its lowest index is odd, and where an exported array points

Measured 2026-10-13 on the real PLANC-100 F with the probes `tests/oracle100/DA6`, `DA10`
(BYTES of the module), `MX1` + `MX2` (a module that exports arrays and one that imports
them), `ELB` and `ELC`; DA10 and MX are written by `tools/oracle/probes100/genp9.py`, ELB
and ELC by `genp8.py`. The listing lines are copied out of the linker's `LIST-BRF-CODE`
by `tools/oracle/gendoc100.py` from `tools/oracle/doc-templates/place-patterns.tpl`.
All of it is built and on the `must` list of the gate. It closes two points of
`BUGS.md` nd100 D13 and extends `data-patterns.md` 2.7 and `module-patterns.md` 2.

## 1. The rule: the byte of index k is byte k counted from a word

A BYTES element is read and written with `LBYT` / `SBYT`: X the index, T a WORD address,
the address for index 0. So a BYTES data-element takes the words from the one that
holds the byte of its lowest index to the one with its highest, and when the lowest
index is odd ONE UNUSED BYTE stands in front of the first element. With two dimensions
the index is the one both make together, "first * length of the second + second".

| declaration | lowest index | words | the word for index 0 |
|---|---|---|---|
| `b1(1:4)` | 1 | 3 | the first word |
| `b3(3:3)` | 3 | 1 | one word in front |
| `BYTES ARRAY : c2(1:3, 1:4)` | 5 | 7 | two words in front |
| `BYTES ARRAY : b2(1:16, 1:16)` | 17 | 129 | 8 words in front |
| `BYTES ARRAY : b4(2:3, 0:3)` | 8 | 4 | 4 words in front (no unused byte) |

The data area of DA10 - `m1`, `b1(1:4)`, `m2`, `b6(1:3) := 'xyz'` (the x in the LOW
byte of its first word), `m3`, `c2(1:3, 1:4)`, `m4`, `c3(0:1, 1:3)`, `m5`, `b7(3:7)`:

```
456         1 LF 0 STZ *
457        11 AFL 3
462        24 LNF 4
462         0 STZ *
463       170 STZ * 170
464     74572 ORA ,B 172
465         0 STZ *
466        11 AFL 7
475         1 LF 0 STZ *
476        11 AFL 4
502         1 LF 0 STZ *
503        11 AFL 3
506        24 LNF 13
506         0 STZ *
507         0 STZ *
510         0 STZ *
511         0 STZ *
```

Built in the front end (`fe_bytes_pad` in `src/planc/fe/layout.inc`: the size of a
data-element of the module and where its start value begins, for the ND-100 only) and
in `bytes_index0` of `src/planc/be-nd100/emit100_data.inc` (the word for index 0). The
descriptor of such BYTES as an argument or in `OUTPUT` has its real bounds: `SAA 4 ;
COPY SA DD ; SAA 1 ; LDT * ; STF` for `b1(1:4)`.

Refused: BYTES with a NEGATIVE odd lowest index (a warning of PLANC-100 F, `NEGATIVE
BOUND ILLEGAL`). Not measured, and laid out as before: such BYTES as a component of a
record or declared in a routine (both are refused for the ND-100 for other reasons).

## 2. The entry of an exported array is the word for index 0 - also for INTEGER4 and BYTES

The whole head of MX2, which exports `INTEGER4 ARRAY : lfour(1:16)`, `BYTES ARRAY :
btwo(1:16, 1:16)`, `bthree(1:3, 0:2)`, `bfour(2:3, 0:3)`, `BYTES : bone(1:4)`, `INTEGER4
ARRAY : nfour(-1:2)` and `BYTES ARRAY : bfive(0:1, 1:3)`:

```
1          17 BEG *** new BRF - unit ***
1          32 LONG
1          12 SRL 177777
177777     16 ENTR LFOUR
177777     12 SRL 1
1          11 AFL 40
41         12 SRL 31
31         16 ENTR BTWO
31         12 SRL 41
41         11 AFL 201
242        12 SRL 241
241        16 ENTR BTHREE
241        12 SRL 242
242        11 AFL 5
247        12 SRL 243
243        16 ENTR BFOUR
243        12 SRL 247
247        11 AFL 4
253        16 ENTR BONE
253        11 AFL 3
256        12 SRL 260
260        16 ENTR NFOUR
260        12 SRL 256
256        11 AFL 10
266        16 ENTR BFIVE
266        11 AFL 4
```

| declaration | first word | ENTR at | rule |
|---|---|---|---|
| `INTEGER4 ARRAY : lfour(1:16)` | 1 | 177777 | first word - 2 * lowest index |
| `BYTES ARRAY : btwo(1:16, 1:16)` | 41 | 31 | lowest index 17: 8 words in front |
| `BYTES ARRAY : bthree(1:3, 0:2)` | 242 | 241 | lowest index 3: 1 word in front |
| `BYTES ARRAY : bfour(2:3, 0:3)` | 247 | 243 | lowest index 8: 4 words in front |
| `BYTES : bone(1:4)` | 253 | 253 | lowest index 1: the first word, no SRL |
| `INTEGER4 ARRAY : nfour(-1:2)` | 256 | 260 | first word + 2 |
| `BYTES ARRAY : bfive(0:1, 1:3)` | 266 | 266 | lowest index 1: no SRL |

The chat server CHATSV has the same in its real object: `memberMagic(1:16)` at 23 with
`ENTR` at 21, `memberName(1:16, 1:16)` at 66 with `ENTR` at 56 (`mod_entry_shift` in
`src/planc/be-nd100/emit100_mod.inc`). Still refused: an exported array of RECORDS with index 0
away from its first element (not measured).

## 3. A store into an element: the value's index in X, the place's index worked out (ELB)

The one order `store-patterns.md` section 6 left out. `sb(i - 1) =: sa(i * 5)`: the
index of the value stays in X while the index of the place is worked out, and is saved
with `STX` only if that needs X (the second form, `sb(i - 1) =: sa(ia(k) * 2)`, is in
the probe):

```
642     55136 LDX I * 136
643    173777 AAX - 1
644     45134 LDA I * 134
645    120144 MPY * 144
646      4606 STA ,B - 172
647     50143 LDT * 143
650    142200 LBYT
651     54606 LDX ,B - 172
652     50141 LDT * 141
653    142600 SBYT
```

## 4. A parameter or local that X holds is loaded from X (ELC)

`1 =: ia(n) ; n + 5 =: m` with the local `n`: `COPY SX DA`, as for a data-element of the
module (`store-patterns.md` 5). It was the last word in which the chat source CHATVT
differed from its real object.

```
612    170401 SAA 1
613     54610 LDX ,B - 170
614      7136 STA ,X I * 136
615    146175 COPY SX DA
616    172405 AAA 5
617      4611 STA ,B - 167
```
