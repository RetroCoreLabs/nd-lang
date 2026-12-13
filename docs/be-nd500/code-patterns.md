# What PLANC-500 G emits - measured code and data patterns

Measured 2026-10-11 with the oracle (`tools/oracle/run-probes.sh`): the real PLANC-500 G compiler,
the real ND Linker B01 and the real `PLANC-LIB`, all run under the nd500x emulator. Every listing
below was produced by a probe in `tests/oracle/gen/` (`GENnn.PLNC`, with `.diag` and `.out` beside
it). Nothing here comes from memory. What was not measured is in the last section.

The manual is the authority for what an instruction means. Where a meaning is given here it is
cited: `ND5 nnnn` is a line of `ND-05.009.4 EN ND-500 Reference Manual.md`, `RM nnnn` a line of
`ND-60.117.5 EN PLANC Reference Manual.md`, `UG nnnn` a line of
`ND-860117-6-EN PLANC - User Guide and Reference Manual.md` (all in the NDInsight repository,
`Reference-Manuals/`). Where no citation stands, only the bytes and the compiler's own text are
claimed.

## 0. How to read the listings

Each block shows source lines of the probe and, under each, what the compiler emitted for it:

```text
  36  r0                                               <- source line 36 of the probe
        P  172B: CALL #PCLC+37'777777605B,0B  | C3 <P:0B> 00
        ^  ^     ^                              ^
        |  |     |                              the bytes in the NRF file
        |  |     the compiler's own text from its listing (OPTION OBLIST ON)
        |  address inside the module, octal
        P = program (code), D = data
```

- The compiler prints one instruction in several pieces (one per NRF group). The pieces are joined
  here into one line and the group tags (`(LDI,2)`, `(ADA,4)` ...) are left out. The text itself
  is what the compiler printed. The raw piece-by-piece form is in `oracle-out/<probe>/<probe>.LIST`
  after a run.
- The line number the compiler prints beside a piece is not always the line the code belongs to
  (the listing runs a few source lines ahead). The blocks here are sorted by address and each
  piece is put under the line it really belongs to.
- Bytes: two hex digits per byte. `<D:2264B>` stands for four bytes that hold the address of
  offset 2264B (octal) in this module's data area - in the NRF file an `ADA` group, plus an `ADI`
  patch where the compiler filled the address in later. `<P:15B>` is the same for an address in
  this module's code (`APA` group). `<REF NAME>` is four bytes the linker fills with the address of
  a program symbol of another module, `<DRF NAME>` the same for a data symbol.
- All numbers in the compiler's text are octal (`24B` = 20). `B.24B:S` is the local variable at
  B + 20. `#DCLC+37777777770B` is "data load counter minus 10B" - the compiler writes every data
  address relative to the place the data counter has reached, which is why the same variable shows
  different text in different probes; the `<D:...>` in the byte column is the plain offset.

### Operand bytes seen

The byte that says how an operand is addressed, as it came out in the probes. The names and the
rule for each are from the manual's survey of addressing modes (ND5 2955-3030).

| Bytes | Compiler text | Manual name (ND5 2955-3030) | Seen in |
|---|---|---|---|
| `00`..`1F` | `5B` | short constant 0..31 | everywhere |
| `3C`..`3F` seen | `-1B` = `3F`, `-2B` = `3E`, `-4B` = `3C` | short constant, negative (how far down the short form goes was not measured; -64 already uses `CD`) | GEN10, GEN21 |
| `CD xx` | `77B`, `300B` | byte constant, -128..127 except the short range | GEN10 |
| `CE xx xx` | `200B`, `177577B` | halfword constant, -32768..32767 | GEN10 |
| `CF xx xx xx xx` | `+303240B` | word constant; also an address used as a value | GEN10, GEN22 |
| `40+n` | `B.24B:S` (`45`) | local, short displacement, address = B + 4n | everywhere |
| `C1 dd` | `B.26B` (`C1 16`) | local, byte displacement (used when the offset is not a multiple of 4, or too big for the short form) | GEN06 |
| `80+n` | `R.24B:S` (`85`) | record, short displacement, address = R + 4n | every call |
| `C9 dd` | `R.26B` (`C9 16`) | record, byte displacement | GEN06, GEN22 |
| `C4 aaaaaaaa` | `#DCLC+...` | absolute address | everywhere |
| `E0+r aaaaaaaa` | `#DCLC+...(W1)` (`E0`), `(W2)` = `E1` | absolute, post-indexed by register r+1; the index is scaled by the operand size | GEN03, GEN21 |
| `D4+r dd` | `B.50B(W1)` (`D4 28`) | local, post-indexed, byte displacement | GEN06, GEN26, GEN35 |
| `C5 dd` | `IND(B.24B)` (`C5 14`) | local indirect, byte displacement | GEN34 |
| `E4+r dd` | `IND(B.24B)(W2)` (`E5 14`) | local indirect, post-indexed | GEN08, GEN22, GEN35 |
| `F4+r dd` | `W1.4B` (`F4 04`), `W2.0B` = `F5 00` | pre-indexed: address = register + displacement | GEN08, GEN22, GEN29 |
| `D0+r` | `W1` (`D0`), `W2` = `D1`, `W3` = `D2`, `W4` = `D3` | register | GEN12 |

Jumps (`GO`, `IF rel GO`, `LOOPI`, `LOOPD`) carry a signed distance counted from the first byte of
the jump instruction itself (ND5 3844-3850). Each has a one-byte and a two-byte form; see 6.2.

## 1. Module data layout

The data area of a module is laid out in the order of the declarations. The compiler switches the
NRF file to data mode (`DMO`) for declarations and to program mode (`PMO`) for code. Zero-filled
elements are written as a repeat group (`REP`) of a zero byte.

### 1.1 Simple types: size, alignment, padding

Probe `GEN01`. An `INTEGER1` is put between the other declarations so the padding shows.

```text
   2  INTEGER ARRAY : stack(0:300)
        D    0B: DATA 0B                              | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ..(1204 bytes)
   3  INTEGER1 : b1 := 1
        D 2264B: DATA 1B                              | 01
   4  INTEGER : w1 := 2
        D 2265B: DATA 0B                              | 00 00 00
        D 2270B: DATA 2B                              | 00 00 00 02
   5  INTEGER1 : b2 := 3
        D 2274B: DATA 3B                              | 03
   6  INTEGER2 : h1 := 4
        D 2275B: DATA 0B                              | 00
        D 2276B: DATA 4B                              | 00 04
   7  INTEGER1 : b3 := 5
        D 2300B: DATA 5B                              | 05
   8  INTEGER4 : w2 := 6
        D 2301B: DATA 0B                              | 00 00 00
        D 2304B: DATA 6B                              | 00 00 00 06
   9  INTEGER1 : b4 := 7
        D 2310B: DATA 7B                              | 07
  10  BOOLEAN : f1 := TRUE
        D 2311B: DATA 0B                              | 00 00 00
        D 2314B: DATA 1B                              | 00 00 00 01
  11  INTEGER1 : b5 := 8
        D 2320B: DATA 10B                             | 08
  12  BYTE : c1 := #A
        D 2321B: DATA 101B A                          | 41
  13  BYTE : c2 := #B
        D 2322B: DATA 102B B                          | 42
  14  REAL : r1 := 1.5
        D 2323B: DATA 0B                              | 00
        D 2324B: DATA 10064000000B @P                 | 40 D0 00 00
  15  INTEGER1 : b6 := 9
        D 2330B: DATA 11B                             | 09
  16  REAL8 : r2 := 2.5
        D 2331B: DATA 0B                              | 00 00 00
        D 2334B: DATA 10064000000B @P                 | 40 D0 00 00
        D 2340B: DATA 0B                              | 00 00 00 00
  17  INTEGER1 : b7 := 10
        D 2344B: DATA 12B                             | 0A
  18  ENUMERATION (red, green, blue) : e1 := blue
        D 2345B: DATA 0B                              | 00 00 00
        D 2350B: DATA 2B                              | 00 00 00 02
  19  INTEGER1 : b8 := 11
        D 2354B: DATA 13B                             | 0B
  20  INTEGER RANGE (0:10) : g1 := 9
        D 2355B: DATA 11B                             | 09
  21  INTEGER RANGE (0:1000) : g2 := 999
        D 2356B: DATA 1747B  g                        | 03 E7
  22  INTEGER RANGE (0:100000) : g3 := 99999
        D 2360B: DATA 303237B                         | 00 01 86 9F
  23  INTEGER RANGE (-1:1) : g4 := -1
        D 2364B: DATA 377B                            | FF
  24  INTEGER RANGE (0:255) : g5 := 255
        D 2365B: DATA 377B                            | FF
  25  INTEGER RANGE (0:256) : g6 := 256
        D 2366B: DATA 400B                            | 01 00
  26  INTEGER RANGE (-128:127) : g7 := -128
        D 2370B: DATA 200B                            | 80
  27  INTEGER RANGE (0:65535) : g8 := 65535
        D 2371B: DATA 0B                              | 00
        D 2372B: DATA 177777B                         | FF FF
  28  INTEGER1 : b9 := 12
        D 2374B: DATA 14B                             | 0C
  29  INTEGER POINTER : p1 := NIL
        D 2375B: DATA 0B                              | 00 00 00
        D 2400B: DATA 0B                              | 00 00 00 00
  30  INTEGER1 : b10
        D 2404B: DATA 0B                              | 00
  31  INTEGER : w3
        D 2405B: DATA 0B                              | 00 00 00
        D 2410B: DATA 0B                              | 00 00 00 00
  32  INTEGER2 : h2
        D 2414B: DATA 0B                              | 00 00
```

Pattern, in plain words:

- `INTEGER`, `INTEGER4`, `BOOLEAN`, `REAL`, enumerations and pointers take 4 bytes and start on an
  address that is a multiple of 4. The gap before them is filled with zero bytes.
- `INTEGER2` takes 2 bytes on an even address. `INTEGER1` and `BYTE` take 1 byte, no alignment.
- `REAL8` takes 8 bytes and starts on a multiple of 4 (2334B here, not a multiple of 8).
- `BOOLEAN` `TRUE` is the word 1. An enumeration value is its position counted from 0
  (`blue` = 2), as a word.
- `INTEGER RANGE` takes the smallest of 1, 2 or 4 bytes that holds the range. `(0:255)` is one
  byte (unsigned), `(-128:127)` and `(-1:1)` one byte (signed), `(0:256)`, `(0:1000)` and
  `(0:65535)` two bytes, `(0:100000)` four. A two-byte range is aligned on an even address.
- `NIL` is four zero bytes.
- An element without a start value is zero-filled (`REP` of a `00` byte); it takes the same place
  as one with a start value.
- All values are stored high byte first.
- Finding: the bytes for the REAL start values are not right. `1.5` and `2.5` both came out as
  `40 D0 00 00`. See 9.1 - real literals cannot be trusted in this lane.

### 1.2 Arrays, BYTES, records, sets, pointers

Probe `GEN02`.

```text
   3  INTEGER1 : m1 := 1
        D 2264B: DATA 1B                              | 01
   4  INTEGER ARRAY : ia(1:3) := (10,20,30)
        D 2265B: DATA 0B                              | 00 00 00
        D 2270B: DATA 12B                             | 00 00 00 0A
        D 2274B: DATA 24B                             | 00 00 00 14
        D 2300B: DATA 36B                             | 00 00 00 1E
   5  INTEGER1 : m2 := 2
        D 2304B: DATA 2B                              | 02
   6  INTEGER2 ARRAY : ha(0:2) := (1,2,3)
        D 2305B: DATA 0B                              | 00
        D 2306B: DATA 1B                              | 00 01
        D 2310B: DATA 2B                              | 00 02
        D 2312B: DATA 3B                              | 00 03
   7  INTEGER1 ARRAY : ba(0:2) := (4,5,6)
        D 2314B: DATA 4B                              | 04
        D 2315B: DATA 5B                              | 05
        D 2316B: DATA 6B                              | 06
   8  INTEGER ARRAY ARRAY : ib(0:1,0:2) := ((1,2,3),(4,5,6))
        D 2317B: DATA 0B                              | 00
        D 2320B: DATA 1B                              | 00 00 00 01
        D 2324B: DATA 2B                              | 00 00 00 02
        D 2330B: DATA 3B                              | 00 00 00 03
        D 2334B: DATA 4B                              | 00 00 00 04
        D 2340B: DATA 5B                              | 00 00 00 05
        D 2344B: DATA 6B                              | 00 00 00 06
   9  INTEGER1 : m3 := 3
        D 2350B: DATA 3B                              | 03
  10  BYTES : bs(0:4) := 'hello'
        D 2351B: DATA 15031266154B hell               | 68 65 6C 6C
        D 2355B: DATA 157B o                          | 6F
  11  INTEGER1 : m4 := 4
        D 2356B: DATA 4B                              | 04
  12  BYTES : bt(1:3)
        D 2357B: DATA 0B                              | 00 00 00
  13  TYPE prec = RECORD
  14  INTEGER1 : k1
  15  INTEGER : k2
  16  INTEGER1 : k3
  17  INTEGER2 : k4
  18  ENDRECORD
  19  prec : pr := (1,2,3,4)
        D 2362B: DATA 1B                              | 01
        D 2363B: DATA 0B                              | 00
        D 2364B: DATA 0B                              | 00
        D 2365B: DATA 0B                              | 00
        D 2366B: DATA 2B                              | 00 00 00 02
        D 2372B: DATA 3B                              | 03
        D 2373B: DATA 0B                              | 00
        D 2374B: DATA 4B                              | 00 04
  20  INTEGER1 : m5 := 5
        D 2376B: DATA 5B                              | 05
  21  TYPE qrec = RECORD PACKED
  22  INTEGER1 : q1
  23  INTEGER : q2
  24  INTEGER1 : q3
  25  INTEGER2 : q4
  26  ENDRECORD
  27  qrec : qr := (1,2,3,4)
        D 2377B: DATA 1B                              | 01
        D 2400B: DATA 2B                              | 00 00 00 02
        D 2404B: DATA 3B                              | 03
        D 2405B: DATA 0B                              | 00
        D 2406B: DATA 4B                              | 04
  28  INTEGER1 : m6 := 6
        D 2407B: DATA 6B                              | 06
  29  TYPE day = ENUMERATION (mon, tue, wed, thu)
  30  day SET : week := (mon, wed)
        D 2410B: DATA 24000000000B                    | A0 00 00 00
  31  INTEGER1 : m7 := 7
        D 2414B: DATA 7B                              | 07
  32  INTEGER RANGE (0:40) SET : big := (0,1,9,40)
        D 2415B: DATA 0B                              | 00 00 00
        D 2420B: DATA 30020000000B @@                 | C0 40 00 00
        D 2424B: DATA 40000000B                       | 00 80 00 00
  33  INTEGER1 : m8 := 8
        D 2430B: DATA 10B                             | 08
  34  prec POINTER : pp := NIL
        D 2431B: DATA 0B                              | 00 00 00
        D 2434B: DATA 0B                              | 00 00 00 00
  35  INTEGER ARRAY POINTER : ap
        D 2440B: DATA 0B                              | 00 00 00 00 00 00 00 00 00 00 00 00
  36  BYTES POINTER : bp
        D 2454B: DATA 0B                              | 00 00 00 00 00 00 00 00 00 00 00 00
  37  INTEGER1 : m9 := 9
        D 2470B: DATA 11B                             | 09
```

Pattern:

- An array is its elements one after the other, nothing in front (no descriptor is stored with the
  array). It is aligned as its element type is. Two dimensions: the last index runs fastest
  (`ib(0,0) ib(0,1) ib(0,2) ib(1,0) ...`).
- `BYTES` is one byte per character, no alignment, no length stored.
- A record that is not PACKED aligns every component as it would be aligned on its own, counted
  from the START OF THE RECORD (`k1` at 0, three zero bytes, `k2` at 4, `k3` at 8, one zero byte,
  `k4` at 10; 12 bytes). The record itself was put straight after the element before it, with no
  padding: `pr` starts at 2362B, so its `INTEGER` component `k2` lies at 2366B, which is not a
  multiple of 4. A record variable is not aligned in the data area. (Whether that holds after
  every kind of element: see "Not yet measured".)
- A `RECORD PACKED` has no gaps at all: `q1` at 0, `q2` at 1..4, `q3` at 5, `q4` at 6..7 (the
  listing prints its two bytes `00` and `04` as two one-byte pieces); 8 bytes.
- A set is a row of bits, the first member in the top bit of the first byte (`mon` and `wed` of
  four days = `A0`). A set of 4 or 7 members took 4 bytes, a set of 41 members took 8 bytes
  (GEN02, GEN26): the size came out as a multiple of 4 bytes, on a multiple of 4. (UG 5733 gives
  "(NumberOfElements + 7) / 8"; that is not what was measured for these.)
- A pointer to a simple type or a record is 4 bytes. A pointer to an array (`INTEGER ARRAY
  POINTER`, `BYTES POINTER`) is 12 bytes: it holds the array descriptor of 1.5.

### 1.3 READ data and constants

Probe `GEN03`.

```text
   3  CONSTANT c5 = 5, c6
   4  CONSTANT big = 100000
   5  INTEGER READ : ro := 77
        D 2264B: DATA 115B    M                       | 00 00 00 4D
   6  BYTES READ : crlf := (15B,12B)
        D 2270B: DATA 15B                             | 0D
        D 2271B: DATA 12B                             | 0A
   7  INTEGER ARRAY READ : tab(0:2) := (7,8,9)
        D 2272B: DATA 0B                              | 00 00
        D 2274B: DATA 7B                              | 00 00 00 07
        D 2300B: DATA 10B                             | 00 00 00 08
        D 2304B: DATA 11B                             | 00 00 00 09
   8  INTEGER : a, b
        D 2310B: DATA 0B                              | 00 00 00 00
        D 2314B: DATA 0B                              | 00 00 00 00
   9  BYTES : s(0:9)
        D 2320B: DATA 0B                              | 00 00 00 00 00 00 00 00 00 00
  10  PROGRAM : main
        P    0B: INIT #DCLC+37'777775446B,+0B,2264B   | DC <D:0B> CF 00 00 00 1C CE 04 B4
  11  INISTACK stack
  12  c5 =: a
        P   15B: W MOVE 5B,#DCLC+37777777756B         | 1A 05 C4 <D:2310B>
  13  big =: b
        P   24B: W MOVE +303240B,#DCLC+37777777762B   | 1A CF 00 01 86 A0 C4 <D:2314B>
  14  ro =: a
        P   37B: W MOVE #DCLC+37777777732B,#DCLC+37777777756B | 1A C4 <D:2264B> C4 <D:2310B>
  15  tab(1) =: b
        P   52B: W1 := 1B                             | 0C 01
        P   54B: W MOVE #DCLC+37777777742B(W1),#DCLC+37777777762B | 1A E0 <D:2274B> C4 <D:2314B>
```

Pattern:

- A `CONSTANT` emits nothing. Where it is used the value stands in the instruction (`c5` gives the
  short constant `05`, `big` the word constant `CF 00 01 86 A0`).
- `READ` data is emitted exactly like other data, in the same data area, and is read from memory
  like a variable (`ro =: a` is a memory-to-memory move).

### 1.4 String literals

Probe `GEN03`. The literals and their descriptors are emitted into the data area after the code
of the routine that uses them, each use on its own (the same text used twice is stored twice,
see `'I8'` in GEN20 or GEN24).

```text
  16  'abc' =: s
        P   67B: W1 CLR; W2 CLR                       | 84 85
        P   71B: BY SMOVE #DCLC+37777775446B,#DCLC+37777775446B | FD 67 C4 <D:2340B> C4 <D:2350B>
  17  'abcde' =: s
        P  105B: W1 CLR; W2 CLR                       | 84 85
        P  107B: BY SMOVE #DCLC+37777775446B,#DCLC+37777775446B | FD 67 C4 <D:2370B> C4 <D:2400B>
  18  OUTPUT(1,'A3','xyz')
        P  123B: R := B.10B:S                         | 18 42
        P  125B: W SET1 R.24B:S                       | 4D 85
        P  127B: BY BMOVE #DCLC+37777775446B,R.30B:S,14B | FD 20 C4 <D:2420B> 86 0C
        P  140B: BY BMOVE #DCLC+37777775446B,R.44B:S,14B | FD 20 C4 <D:2434B> 89 0C
        P  151B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  157B: IF K  RET                            | 9D
  19  OUTPUT(1,'A2',crlf)
        P  160B: R := B.10B:S                         | 18 42
        P  162B: W SET1 R.24B:S                       | 4D 85
        P  164B: BY BMOVE #DCLC+37777775446B,R.30B:S,14B | FD 20 C4 <D:2454B> 86 0C
        P  175B: BY BMOVE #DCLC+37777775446B,R.44B:S,14B | FD 20 C4 <D:2470B> 89 0C
        P  206B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  214B: IF K  RET                            | 9D
  20  ENDROUTINE
        P  215B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
        D 2332B: DATA 141B a                          | 61
        D 2333B: DATA 142B b                          | 62
        D 2334B: DATA 143B c                          | 63
        D 2335B: DATA 0B                              | 00 00 00
        D 2340B: DATA 3B                              | 00 00 00 03
        D 2344B: DATA #DCLC+37777777766B              | <D:2332B>
        D 2350B: DATA 12B                             | 00 00 00 0A
        D 2354B: DATA #DCLC+37777777744B              | <D:2320B>
        D 2360B: DATA 14130461544B abcd               | 61 62 63 64
        D 2364B: DATA 145B e                          | 65
        D 2365B: DATA 0B                              | 00 00 00
        D 2370B: DATA 5B                              | 00 00 00 05
        D 2374B: DATA #DCLC+37777777764B              | <D:2360B>
        D 2400B: DATA 12B                             | 00 00 00 0A
        D 2404B: DATA #DCLC+37777777714B              | <D:2320B>
        D 2410B: DATA 101B A                          | 41
        D 2411B: DATA 63B 3                           | 33
        D 2412B: DATA 170B x                          | 78
        D 2413B: DATA 171B y                          | 79
        D 2414B: DATA 172B z                          | 7A
        D 2415B: DATA 0B                              | 00 00 00
        D 2420B: DATA #DCLC+37777777770B              | <D:2410B>
        D 2424B: DATA 0B                              | 00 00 00 00
        D 2430B: DATA 1B                              | 00 00 00 01
        D 2434B: DATA #DCLC+37777777756B              | <D:2412B>
        D 2440B: DATA 0B                              | 00 00 00 00
        D 2444B: DATA 2B                              | 00 00 00 02
        D 2450B: DATA 101B A                          | 41
        D 2451B: DATA 62B 2                           | 32
        D 2452B: DATA 0B                              | 00 00
        D 2454B: DATA #DCLC+37777777774B              | <D:2450B>
        D 2460B: DATA 0B                              | 00 00 00 00
        D 2464B: DATA 1B                              | 00 00 00 01
        D 2470B: DATA #DCLC+37777777600B              | <D:2270B>
        D 2474B: DATA 0B                              | 00 00 00 00
        D 2500B: DATA 1B                              | 00 00 00 01
  21  ENDMODULE
```

Pattern:

- A literal is its characters, put where the data counter stands (no alignment in front), then
  zero bytes up to the next multiple of 4, then its descriptor.
- A literal that is the source or target of a string move gets a **string descriptor** of 8
  bytes: length in bytes (word), then the address (word). `'abc' =: s` makes two of them: one for
  the literal (`3`, address of the text) and one for `s` (`12B` = 10, address of `s`).
  The move itself is `W1 CLR; W2 CLR` and `BY SMOVE source-descriptor, target-descriptor`
  (string move, ND5 8334-8362: moves until the source ends or the target is full).
- A literal (or a BYTES variable) passed to a routine gets an **array descriptor** of 12 bytes
  instead - see 1.5 - and is copied into the callee's frame with `BY BMOVE descriptor, R.x, 14B`.
- `OUTPUT(1,'A3','xyz')` stores the format text and the string as ONE run of characters
  (`A3xyz`) with two array descriptors pointing into it.

### 1.5 Array descriptors

An array descriptor is three words: the address the array would have for index 0 (the address of
the first element minus low-bound times element size), the low bound, the high bound. Evidence:

- `'I8'` at 2340B gets the descriptor `<D:2340B>, 0, 1` (GEN03 above; low 0, high 1).
- `ia(0:4)` at 2274B gets `<D:2274B>, 0, 4`; `bs(0:7)` gets `<its address>, 0, 7` (GEN08, 3.4).
- A descriptor built at run time for `NEW iarr(1:5)` stores low and high, then computes
  `low * -4 + address of the block` as the first word (GEN23, 7.4).
- A local array `loc(1:4)` at B.24B is passed as `B.20B` (four bytes below its first element),
  `1`, `4` (GEN35, 3.4).

Descriptors of global arrays are constants in the data area (after the code of the routine), made
once per use.

### 1.6 EXPORT and IMPORT

Probe `GEN09` (two modules in one file).

```text
   1  MODULE gen09a
   2  EXPORT xg, xr, xf
   3  INTEGER : xg
        D    0B: DATA 0B                              | 00 00 00 00
   4  ROUTINE VOID,VOID (INTEGER) : xr(p)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 18
   5  p =: xg
        P    6B: W MOVE B.24B:S,XG                    | 1A 45 C4 <DRF XG>
   6  ENDROUTINE
        P   15B: RET                                  | 80
   7  ROUTINE INTEGER,INTEGER : xf
        P   16B: ENTS +0B                             | B8 CF 00 00 00 18
        P   24B: W1 =: B.24B:S                        | 20 45
   8  @ + 1 RETURN
        P   26B: W1 + 1B                              | 54 01
        P   30B: RET                                  | 80
   9  ENDROUTINE
  10  ENDMODULE
```

```text
  15  PROGRAM : main
        P    0B: INIT #DCLC+37'777775510B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
  16  INISTACK stack
  17  xr(5)
        P   15B: R := B.10B:S                         | 18 42
        P   17B: W MOVE 5B,R.24B:S                    | 1A 05 85
        P   22B: CALL XR,0B                           | C3 <REF XR> 00
        P   30B: IF K  RET                            | 9D
  18  xg =: h
        P   31B: W MOVE XG,#DCLC+37777777774B         | 1A C4 <DRF XG> C4 <D:2264B>
  19  6 =: xg
        P   44B: W MOVE 6B,XG                         | 1A 06 C4 <DRF XG>
  20  h xf =: h
        P   53B: W1 := #DCLC+37777777774B             | 0C C4 <D:2264B>
        P   61B: CALL XF,0B                           | C3 <REF XF> 00
        P   67B: IF K  RET                            | 9D
        P   70B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
```

Pattern:

- An exported routine gets a `DEF` group with its name at the address of its entry instruction;
  exported data gets a `DDF` group. The listing shows them as `(DEF,0 XR=#PCLC)` and
  `(DDF,0 XG=#DCLC)` (`oracle-out/GEN09/GEN09.LIST`). The names are in upper case.
- In the importing module a call is `CALL` with a `REF` group in place of the address, and a data
  access is the normal absolute operand `C4` with a `DRF` group in place of the address.
  The instructions are otherwise the same as for the module's own routines and data.
- The addresses in the listing start again at 0 for the second module.

## 2. Program and routine entry and exit

### 2.1 `PROGRAM : main`, `INISTACK stack`, `ENDROUTINE`

Probe `GEN04` - the smallest program.

```text
   1  MODULE gen04
   2  INTEGER ARRAY : stack(0:300)
        D    0B: DATA 0B                              | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ..(1204 bytes)
   3  PROGRAM : main
        P    0B: INIT #DCLC+37'777775514B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
   4  INISTACK stack
   5  ENDROUTINE
        P   15B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
   6  ENDMODULE
```

The same with the NRF groups as the compiler lists them (`REP` = repeat the next group, `MSA` =
main start address, `ADA` = data address; the last lines name the groups that load no bytes -
`BEG`, `MSA`, `END` - and the `ADI` patch that fills in the stack demand):

```text
   1  MODULE gen04
        P     0B: (BEG,2 0B 2B)                            |
   2  INTEGER ARRAY : stack(0:300)
        D     0B: (REP,4 2264B)                            |
        D     0B: . (LDI,1) DATA 0B                        | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ..(1204 bytes)
   3  PROGRAM : main
        P     0B: (MSA,0)                                  |
        P     0B: (LDI,1) INIT                             | DC
        P     1B: (ADA,4) #DCLC+37'777775514B,             | <D:0B>
        P     5B: (LDI,1)                                  | CF
        P     6B: (LDI,4) +0B,                             | 00 00 00 14
        P    12B: (LDI,3) 2264B                            | CE 04 B4
   4  INISTACK stack
   5  ENDROUTINE
        P    15B: (LDI,6) CALL 37'0B,0B                    | C3 F8 00 00 00 00
   6  ENDMODULE
        D  2264B: (END,0)                                  |
   7
  other group: P 0B BEG 0002
  other group: P 0B MSA
  other group: P 6B ADI-into-bytes 00000014
  other group: D 2264B END
```

Pattern:

- The NRF module starts with `BEG` (language code 2 = PLANC) and the code of the main program is
  marked with `MSA` (main start address).
- `PROGRAM` + `INISTACK stack` together are ONE instruction: `INIT`, bytes `DC`, then the address
  of the stack array as four plain bytes (no operand byte in front), then the stack demand of the
  main program as a word constant (`CF` + 4 bytes), then the size of the whole stack array in
  bytes as a halfword constant (`CE 04 B4` = 1204 = 301 elements of 4 bytes).
  Meaning of the three operands: ND5 7758-7790 (bottom of stack, stack demand of main program,
  total system stack demand; B := bottom, B.SP := bottom + demand, TOS := bottom + total).
- The stack demand is written as `+0B` and patched at the end of the routine (an `FMO` group that
  steps back to the four bytes and an `ADI` group that adds the number). It is 24B = 20 when the
  main program needs no temporaries, and grows by what it needs (30B in GEN20, 40B in GEN08).
- `ENDROUTINE` of the main program is `CALL 37'0B,0B`: bytes `C3 F8 00 00 00 00` - a `CALL` whose
  four address bytes are `F8 00 00 00` and whose argument count is 0. What stands at that address
  was not looked up; the oracle's run log shows the program ending there.
- The stack array is plain zero-filled data (1204 bytes at data offset 0 here).

Not in this probe: a routine that is not the main program but holds an `INISTACK` starts with
`ENTM` in place of `ENTS` and restores `TOS` before `RET` (probe `GEN34`):

```text
  11  ROUTINE VOID,VOID : sub
        P   33B: ENTM #DCLC+37'777777150B,+0B,624B    | DF <D:2264B> CF 00 00 00 14 CE 01 94
  12  INISTACK stk2
  13  1 =: g
        P   50B: W SET1 #DCLC+37777777774B            | 4D C4 <D:3110B>
  14  ENDROUTINE
        P   56B: R := B.0B:S; R := R.10B:S            | 18 40 18 82
        P   62B: TOS := R.0B:S                        | FD BD 80
        P   65B: RET                                  | 80
```

### 2.2 Routines: entry, exit, parameters, RETURN, ERRETURN

Probe `GEN05`.

```text
   4  ROUTINE VOID,VOID : r0
        P    0B: ENTS +0B                             | B8 CF 00 00 00 14
   5  1 =: g
        P    6B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2264B>
   6  ENDROUTINE
        P   14B: RET                                  | 80
   7  ROUTINE VOID,VOID (INTEGER) : r1(p)
        P   15B: ENTS +0B                             | B8 CF 00 00 00 18
   8  p =: g
        P   23B: W MOVE B.24B:S,#DCLC+37777777770B    | 1A 45 C4 <D:2264B>
   9  ENDROUTINE
        P   32B: RET                                  | 80
  10  ROUTINE VOID,VOID (INTEGER,INTEGER,INTEGER) : r3(p,q,r)
        P   33B: ENTS +0B                             | B8 CF 00 00 00 20
  11  p + q + r =: g
        P   41B: W1 := B.24B:S                        | 0C 45
        P   43B: W1 + B.30B:S                         | 54 46
        P   45B: W1 + B.34B:S                         | 54 47
        P   47B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2264B>
  12  ENDROUTINE
        P   55B: RET                                  | 80
  13  ROUTINE VOID,VOID (INTEGER WRITE) : rw(p)
        P   56B: ENTS +0B                             | B8 CF 00 00 00 18
  14  5 =: p
        P   64B: W MOVE 5B,B.24B:S                    | 1A 05 45
  15  ENDROUTINE
        P   67B: RET                                  | 80
  16  ROUTINE VOID,VOID (INTEGER READ WRITE) : rrw(p)
        P   70B: ENTS +0B                             | B8 CF 00 00 00 18
  17  p + 1 =: p
        P   76B: W INCR B.24B:S                       | 4F 45
  18  ENDROUTINE
        P  100B: RET                                  | 80
  19  ROUTINE INTEGER,INTEGER : twice
        P  101B: ENTS +0B                             | B8 CF 00 00 00 18
        P  107B: W1 =: B.24B:S                        | 20 45
  20  @ * 2 RETURN
        P  111B: W1 * 2B                              | 6C 02
        P  113B: RET                                  | 80
  21  ENDROUTINE
  22  ROUTINE VOID,INTEGER (INTEGER) : loc(p)
        P  114B: ENTS +0B                             | B8 CF 00 00 00 28
  23  INTEGER : x, y
  24  INTEGER1 : z
  25  p =: x
        P  122B: W MOVE B.24B:S,B.34B:S               | 1A 45 47
  26  x + 1 =: y
        P  125B: W1 := B.34B:S                        | 0C 47
        P  127B: W1 + 1B                              | 54 01
        P  131B: W1 =: B.40B:S                        | 20 48
  27  3 =: z
        P  133B: BY MOVE 3B,B.44B:S                   | 19 03 49
  28  y RETURN
        P  136B: RET                                  | 80
  29  ENDROUTINE
  30  ROUTINE VOID,VOID (INTEGER) : fail(p)
        P  137B: ENTS +0B                             | B8 CF 00 00 00 18
  31  IF p = 0 THEN RETURN ENDIF
        P  145B: W TEST B.24B:S                       | 44 45
        P  147B: IF >< GO 3B                          | C6 03
        P  151B: RET                                  | 80
  32  p ERRETURN
        P  152B: W1 := B.24B:S                        | 0C 45
        P  154B: RETK                                 | 81
  33  ENDROUTINE
```

Pattern:

- Entry of an ordinary routine: `ENTS` with the stack demand as a word constant - `B8 CF` and four
  bytes - always the word form, also for small numbers. The number is written as `+0B` and filled
  in by a patch (`FMO` + `ADI` groups) at the end of the routine. (ND5 7909-7918: the demand includes the 20 bytes of PREVB, RETA, SP, AUX
  and N.)
- Exit at `ENDROUTINE` and at `RETURN`: `RET` (`80`).
- A routine with an in-value stores it on entry: `W1 =: B.x` (the in-value arrives in W1).
- `expr RETURN`: the value is brought into W1 (if it is not there already), then `RET`.
  `@ * 2 RETURN` is `W1 * 2B`, `RET`.
- `expr ERRETURN`: the value is brought into W1, then `RETK` (`81`; ND5 8154: return and set the
  K flag). No store into an ERRCODE location is emitted in the routine that fails; the handler in
  the caller stores W1 into `B.14B` itself (6.7).
- Value parameters are read straight from the frame: the first at `B.24B`, the next at `B.30B`,
  `B.34B`.
- A `WRITE` or `READ WRITE` parameter is an ordinary frame slot in the callee (`5 =: p` is
  `W MOVE 5B,B.24B:S`). The copy back is done by the caller (3.2).
- Line 28, `y RETURN`, emitted only `RET`: W1 still held the value of `y` from line 26. The
  compiler remembers what a register holds - see 4.6.

### 2.3 The stack frame as the compiler uses it

Probe `GEN06`.

```text
   4  ROUTINE VOID,VOID : fa
        P    0B: ENTS +0B                             | B8 CF 00 00 00 18
   5  INTEGER : x
   6  1 =: x
        P    6B: W SET1 B.24B:S                       | 4D 45
   7  ENDROUTINE
        P   10B: RET                                  | 80
   8  ROUTINE VOID,INTEGER : fb
        P   11B: ENTS +0B                             | B8 CF 00 00 00 1C
   9  INTEGER : x
  10  1 =: x
        P   17B: W SET1 B.30B:S                       | 4D 46
  11  x RETURN
        P   21B: W1 := B.30B:S                        | 0C 46
        P   23B: RET                                  | 80
  12  ENDROUTINE
  13  ROUTINE VOID,VOID (INTEGER) : fc(p)
        P   24B: ENTS +0B                             | B8 CF 00 00 00 1C
  14  INTEGER : x
  15  p =: x
        P   32B: W MOVE B.24B:S,B.30B:S               | 1A 45 46
  16  ENDROUTINE
        P   35B: RET                                  | 80
  17  ROUTINE VOID,INTEGER (INTEGER) : fd(p)
        P   36B: ENTS +0B                             | B8 CF 00 00 00 20
  18  INTEGER : x
  19  p =: x
        P   44B: W MOVE B.24B:S,B.34B:S               | 1A 45 47
  20  x RETURN
        P   47B: W1 := B.34B:S                        | 0C 47
        P   51B: RET                                  | 80
  21  ENDROUTINE
  22  ROUTINE VOID,VOID : fe
        P   52B: ENTS +0B                             | B8 CF 00 00 00 40
  23  INTEGER1 : a
  24  INTEGER : b
  25  INTEGER2 : c
  26  INTEGER1 : d
  27  REAL8 : e
  28  INTEGER ARRAY : arr(0:3)
  29  BYTES : s(0:4)
  30  INTEGER1 : z
  31  1 =: a
        P   60B: BY SET1 B.24B:S                      | FC 87 45
  32  2 =: b
        P   63B: W MOVE 2B,B.30B:S                    | 1A 02 46
  33  3 =: c
        P   66B: H MOVE 3B,B.34B:S                    | FC 14 03 47
  34  4 =: d
        P   72B: BY MOVE 4B,B.36B                     | 19 04 C1 1E
  35  5 =: arr(2)
        P   76B: W1 := 2B                             | 0C 02
        P  100B: W MOVE 5B,B.50B(W1)                  | 1A 05 D4 28
  36  6 =: z
        P  104B: BY MOVE 6B,B.75B                     | 19 06 C1 3D
  37  ENDROUTINE
        P  110B: RET                                  | 80
  38  ROUTINE INTEGER,VOID (INTEGER,INTEGER) : ff(p,q)
        P  111B: ENTS +0B                             | B8 CF 00 00 00 20
        P  117B: W1 =: B.34B:S                        | 20 47
  39  @ + p + q =: g
        P  121B: W1 + B.24B:S                         | 54 45
        P  123B: W1 + B.30B:S                         | 54 46
        P  125B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
  40  ENDROUTINE
        P  133B: RET                                  | 80
  41  ROUTINE VOID,VOID (INTEGER1,INTEGER2,BOOLEAN,REAL8,INTEGER1) : fg(a,b,c,d,e)
        P  134B: ENTS +0B                             | B8 CF 00 00 00 28
  42  a =: g
        P  142B: BY WCONV B.24B:S,W1                  | FD 4B 45 D0
        P  146B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
  43  b =: g
        P  154B: H WCONV B.26B,W2                     | FD 50 C1 16 D1
        P  161B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2264B>
  44  e =: g
        P  167B: BY WCONV B.44B:S,W1                  | FD 4B 49 D0
        P  173B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
  45  ENDROUTINE
        P  201B: RET                                  | 80
  46  ROUTINE VOID,INTEGER1 (INTEGER1) : fh(p)
        P  202B: ENTS +0B                             | B8 CF 00 00 00 18
  47  INTEGER1 : x
  48  p =: x
        P  210B: BY MOVE B.24B:S,B.26B                | 19 45 C1 16
  49  x RETURN
        P  214B: BY1 := B.26B                         | 04 C1 16
        P  217B: RET                                  | 80
  50  ENDROUTINE
```

Layout, from these routines (offsets from B, octal as the compiler prints them, decimal in
brackets):

| Offset | What | Evidence |
|---|---|---|
| 0B, 4B, 10B, 14B, 20B | PREVB, RETA, FREES (the manual of the machine calls it SP), ERRCODE (AUX), N: 20 bytes | RM 12329-12338; `ENTS +24B` for a routine with nothing local (`r0` in GEN05) |
| 24B (20) on | the parameters, in the order written, each aligned as its type (`fg`: INTEGER1 at 24B, INTEGER2 at 26B, BOOLEAN at 30B, REAL8 at 34B, INTEGER1 at 44B) | `fg` |
| after the parameters | ONE slot for the in-value and/or out-value, of that type's size (4 bytes for INTEGER, 1 byte for INTEGER1). A routine with neither has no slot. The in-value is stored into it on entry. No store of the out-value into it was seen: the out-value is returned in a register. | `ff` and `twice` (GEN05) store the in-value into it. For an out-value the slot shows only as a gap: `fb` (x at 30B, not 24B), `fd` (x at 34B), `fh` (parameter 24B, local 26B) |
| after that | the locals, in the order declared, each aligned as its type (`fe`: 24B, 30B, 34B, 36B, array at 50B, INTEGER1 at 75B; the REAL8 at 40B and the BYTES at 70B are not accessed in the probe and follow from the gaps) | `fe` |
| after that | areas of nested routines and handlers (2.4, 6.7), then temporaries | GEN07, GEN20, GEN12 |
| size | rounded up to a multiple of 4 (`loc` in GEN05: 33 bytes used, `ENTS +50B`; `fe`: 62 used, `+100B`) | - |

What the registers are, as used:

- **B** is the frame of the running routine.
- **R** is loaded by the caller with `R := B.10B:S` (FREES: where the next frame will lie), and
  the caller writes the parameters at `R.24B` on - the same offsets the callee reads as `B.24B`.
  R is also used as the base of a record (`R := address`, then `R.offset`).
- **W1** carries the in-value into a routine and the out-value back (BY1 for a one-byte result,
  F1 for REAL - GEN29; the manual: UG 5699-5705).

Narrow values: an `INTEGER1` or `INTEGER2` read into an `INTEGER` uses `BY WCONV src,Wn` /
`H WCONV src,Wn` (`FD 4B`, `FD 50`).

### 2.4 Nested routines

Probe `GEN07`. The code of a nested routine is emitted BEFORE the code of the routine around it
(`inner` at 0B, `in2` at 20B, `outer` at 33B).

```text
   4  ROUTINE VOID,INTEGER (INTEGER) : outer(p)
        P   33B: ENTS +0B                             | B8 CF 00 00 00 34
   5  INTEGER : x
   6  ROUTINE VOID,INTEGER (INTEGER) : inner(q)
        P    0B: ENTD                                 | 9C
        P    1B: L =: B.40B:S                         | FD C0 48
   7  INTEGER : y
   8  q + x =: y
        P    4B: W1 := B.44B:S                        | 0C 49
        P    6B: W1 + B.34B:S                         | 54 47
        P   10B: W1 =: B.54B:S                        | 20 4B
   9  y + p RETURN
        P   12B: W1 + B.24B:S                         | 54 45
        P   14B: CLRK                                 | FE 03
        P   16B: JUMPG B.40B:S                        | B4 48
  10  ENDROUTINE
  11  ROUTINE VOID,VOID : in2
        P   20B: ENTD                                 | 9C
        P   21B: L =: B.60B:S                         | FD C0 4C
  12  7 =: x
        P   24B: W MOVE 7B,B.34B:S                    | 1A 07 47
  13  ENDROUTINE
        P   27B: CLRK                                 | FE 03
        P   31B: JUMPG B.60B:S                        | B4 4C
  14  p =: x
        P   41B: W MOVE B.24B:S,B.34B:S               | 1A 45 47
  15  in2
        P   44B: CALL #PCLC+37'777777753B,0B          | C3 <P:20B> 00
        P   52B: IF K  RET                            | 9D
  16  inner(3) RETURN
        P   53B: W MOVE 3B,B.44B:S                    | 1A 03 49
        P   56B: CALL #PCLC+37'777777721B,0B          | C3 <P:0B> 00
        P   64B: IF K  RET                            | 9D
        P   65B: RET                                  | 80
  17  ENDROUTINE
```

Pattern:

- A nested routine has no frame of its own. Its entry is `ENTD` (`9C`; ND5 7878-7900: no
  initialization, return address goes to L) followed by `L =: B.x` - it saves the return address
  in a slot of the frame of the routine around it.
- Its parameters, value slot and locals are slots in that same frame, after the outer routine's
  own (here: `outer` has p 24B, value slot 30B, x 34B; `inner` has its L slot 40B, q 44B, value
  slot 50B, y 54B; `in2` has its L slot 60B; total `ENTS +64B`).
- The caller stores the parameter straight into that slot (`W MOVE 3B,B.44B:S`) - no
  `R := B.10B` - and calls with `CALL address,0B`, followed by `IF K RET` like any call.
- Exit of a nested routine: `CLRK` and `JUMPG B.x` (jump through the saved return address;
  `FE 03`, `B4 48`). The out-value is in W1.
- Variables of the outer routine are reached directly as `B.x` (`x` is `B.34B` in all three).

## 3. Calls

### 3.1 Calling a routine: 0, 1 and 3 parameters, in-value, out-value

Probe `GEN05` (the routines are in 2.2).

```text
  34  PROGRAM : main
        P  155B: INIT #DCLC+37'777775504B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
  35  INISTACK stack
  36  r0
        P  172B: CALL #PCLC+37'777777605B,0B          | C3 <P:0B> 00
        P  200B: IF K  RET                            | 9D
  37  r1(7)
        P  201B: R := B.10B:S                         | 18 42
        P  203B: W MOVE 7B,R.24B:S                    | 1A 07 85
        P  206B: CALL #PCLC+37'777777606B,0B          | C3 <P:15B> 00
        P  214B: IF K  RET                            | 9D
  38  r3(1,g,3)
        P  215B: R := B.10B:S                         | 18 42
        P  217B: W SET1 R.24B:S                       | 4D 85
        P  221B: W MOVE #DCLC+37777777770B,R.30B:S    | 1A C4 <D:2264B> 86
        P  230B: W MOVE 3B,R.34B:S                    | 1A 03 87
        P  233B: CALL #PCLC+37'777777577B,0B          | C3 <P:33B> 00
        P  241B: IF K  RET                            | 9D
  39  rw(g)
        P  242B: CALL #PCLC+37'777777613B,0B          | C3 <P:56B> 00
        P  250B: IF K  RET                            | 9D
        P  251B: R := B.10B:S                         | 18 42
        P  253B: W MOVE R.24B:S,#DCLC+37777777770B    | 1A 85 C4 <D:2264B>
  40  rrw(h)
        P  262B: W MOVE #DCLC+37777777774B,R.24B:S    | 1A C4 <D:2270B> 85
        P  271B: CALL #PCLC+37'777777576B,0B          | C3 <P:70B> 00
        P  277B: IF K  RET                            | 9D
        P  300B: R := B.10B:S                         | 18 42
        P  302B: W MOVE R.24B:S,#DCLC+37777777774B    | 1A 85 C4 <D:2270B>
  41  g twice =: h
        P  311B: W1 := #DCLC+37777777770B             | 0C C4 <D:2264B>
        P  317B: CALL #PCLC+37'777777561B,0B          | C3 <P:101B> 00
        P  325B: IF K  RET                            | 9D
        P  326B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2270B>
  42  loc(4) =: g
        P  334B: R := B.10B:S                         | 18 42
        P  336B: W MOVE 4B,R.24B:S                    | 1A 04 85
        P  341B: CALL #PCLC+37'777777552B,0B          | C3 <P:114B> 00
        P  347B: IF K  RET                            | 9D
        P  350B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2264B>
  43  loc(4)
        P  356B: R := B.10B:S                         | 18 42
        P  360B: W MOVE 4B,R.24B:S                    | 1A 04 85
        P  363B: CALL #PCLC+37'777777530B,0B          | C3 <P:114B> 00
        P  371B: IF K  RET                            | 9D
  44  fail(0)
        P  372B: R := B.10B:S                         | 18 42
        P  374B: W STZ R.24B:S                        | 4A 85
        P  376B: CALL #PCLC+37'777777540B,0B          | C3 <P:137B> 00
        P  404B: IF K  RET                            | 9D
  45  ENDROUTINE
        P  405B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
```

Pattern:

- No parameters: `CALL address,0B` then `IF K RET`. The address is four plain bytes after `C3`
  (an `APA` group: a program address of this module); the `0B` is the argument count, always 0
  for ordinary routines (UG 5683). `IF K RET` (`9D`) passes an error return on to the caller's
  caller (ND5 8158).
- With parameters: `R := B.10B:S`, then one store per parameter into `R.24B`, `R.30B`, `R.34B`
  ..., then the `CALL`. A constant is stored with `W MOVE c,R.x` (`W SET1` for 1, `W STZ` for 0),
  a variable with `W MOVE var,R.x`, a value that is in a register with `Wn =: R.x`.
- In-value: `W1 := value` just before the `CALL`.
- Out-value: in W1 after the call; `Wn =: target`. An out-value that is not used needs nothing
  (`loc(4)` on line 43).
- Line 40: `R := B.10B:S` is missing before the parameter store. R had been loaded with that
  value on line 39 (at 251B, after the call) and nothing changed it since - see 4.6.

Probe `GEN06`, calls with parameters of other sizes and with in-value plus parameters:

```text
  53  fa
        P  235B: CALL #PCLC+37'777777542B,0B          | C3 <P:0B> 00
        P  243B: IF K  RET                            | 9D
  54  fb =: g
        P  244B: CALL #PCLC+37'777777544B,0B          | C3 <P:11B> 00
        P  252B: IF K  RET                            | 9D
        P  253B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
  55  fc(1)
        P  261B: R := B.10B:S                         | 18 42
        P  263B: W SET1 R.24B:S                       | 4D 85
        P  265B: CALL #PCLC+37'777777536B,0B          | C3 <P:24B> 00
        P  273B: IF K  RET                            | 9D
  56  fd(2) =: g
        P  274B: R := B.10B:S                         | 18 42
        P  276B: W MOVE 2B,R.24B:S                    | 1A 02 85
        P  301B: CALL #PCLC+37'777777534B,0B          | C3 <P:36B> 00
        P  307B: IF K  RET                            | 9D
        P  310B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
  57  fe
        P  316B: CALL #PCLC+37'777777533B,0B          | C3 <P:52B> 00
        P  324B: IF K  RET                            | 9D
  58  3 ff(4,5)
        P  325B: R := B.10B:S                         | 18 42
        P  327B: W MOVE 4B,R.24B:S                    | 1A 04 85
        P  332B: W MOVE 5B,R.30B:S                    | 1A 05 86
        P  335B: W1 := 3B                             | 0C 03
        P  337B: CALL #PCLC+37'777777551B,0B          | C3 <P:111B> 00
        P  345B: IF K  RET                            | 9D
  59  fg(1,2,TRUE,1.0,5)
        P  346B: R := B.10B:S                         | 18 42
        P  350B: BY SET1 R.24B:S                      | FC 87 85
        P  353B: H MOVE 2B,R.26B                      | FC 14 02 C9 16
        P  360B: W SET1 R.30B:S                       | 4D 86
        P  362B: D STZ R.34B:S                        | 4C 87
        P  364B: BY MOVE 5B,R.44B:S                   | 19 05 89
        P  367B: CALL #PCLC+37'777777544B,0B          | C3 <P:134B> 00
        P  375B: IF K  RET                            | 9D
  60  fh(6) =: g
        P  376B: R := B.10B:S                         | 18 42
        P  400B: BY MOVE 6B,R.24B:S                   | 19 06 85
        P  403B: CALL #PCLC+37'777777576B,0B          | C3 <P:202B> 00
        P  411B: IF K  RET                            | 9D
        P  412B: BY WCONV BY1,W2                      | FD 4B D0 D1
        P  416B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2264B>
  61  ENDROUTINE
        P  424B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
```

- Each parameter is stored with the instruction of its own size (`BY`, `H`, `W`, `D`) at its
  aligned offset in the next frame.
- In-value with parameters (line 58): parameters first, then `W1 := in-value`, then `CALL`.
- A one-byte out-value comes back in BY1 and is widened by the caller: `BY WCONV BY1,W2`.
- Line 59 passes the REAL8 literal `1.0` as `D STZ` - that is the faulty real literal of 9.1,
  not a pattern.

### 3.2 WRITE parameters

Lines 39 and 40 of `GEN05` above:

- `WRITE` only (`rw(g)`): nothing is stored before the call. After `CALL` and `IF K RET` the
  caller loads `R := B.10B:S` again and copies the slot back: `W MOVE R.24B:S,g`.
- `READ WRITE` (`rrw(h)`): the value is stored before the call as for a value parameter, and
  copied back after it in the same way.
- The copy back stands after `IF K RET`, so it is skipped when the routine returned with
  ERRETURN.

### 3.3 Calls to another module

See 1.6 (`GEN09`): the same instructions, `REF`/`DRF` groups in place of the addresses.

### 3.4 Arrays, BYTES and records as parameters and in-values

Probe `GEN08`.

```text
  11  ROUTINE VOID,VOID (INTEGER ARRAY) : pa(v)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 20
  12  v(1) =: g
        P    6B: W2 := 1B                             | 0D 01
        P   10B: W1 := IND(B.24B)(W2)                 | 0C E5 14
        P   13B: W1 =: #DCLC+37777777724B             | 20 C4 <D:2264B>
  13  ENDROUTINE
        P   21B: RET                                  | 80
  14  ROUTINE VOID,VOID (BYTES) : pb(s)
        P   22B: ENTS +0B                             | B8 CF 00 00 00 20
  15  s(1) =: c
        P   30B: W2 := 1B                             | 0D 01
        P   32B: BY1 := IND(B.24B)(W2)                | 04 E5 14
        P   35B: BY1 =: #DCLC+37777777730B            | 1C C4 <D:2270B>
  16  ENDROUTINE
        P   43B: RET                                  | 80
  17  ROUTINE VOID,VOID (rec) : pr(r)
        P   44B: ENTS +0B                             | B8 CF 00 00 00 18
  18  r.b =: g
        P   52B: R := B.24B:S                         | 18 45
        P   54B: W MOVE R.4B:S,#DCLC+37777777724B     | 1A 81 C4 <D:2264B>
  19  ENDROUTINE
        P   63B: RET                                  | 80
  20  ROUTINE VOID,VOID (rec WRITE) : pw(r)
        P   64B: ENTS +0B                             | B8 CF 00 00 00 18
  21  5 =: r.b
        P   72B: R := B.24B:S                         | 18 45
        P   74B: W MOVE 5B,R.4B:S                     | 1A 05 81
  22  ENDROUTINE
        P   77B: RET                                  | 80
  23  ROUTINE rec,VOID : pin
        P  100B: ENTS +0B                             | B8 CF 00 00 00 18
        P  106B: W1 =: B.24B:S                        | 20 45
  24  @.b =: g
        P  110B: W MOVE W1.4B,#DCLC+37777777724B      | 1A F4 04 C4 <D:2264B>
  25  ENDROUTINE
        P  120B: RET                                  | 80
  26  ROUTINE VOID,VOID (INTEGER ARRAY WRITE) : pv(v)
        P  121B: ENTS +0B                             | B8 CF 00 00 00 20
  27  7 =: v(2)
        P  127B: W1 := 7B                             | 0C 07
        P  131B: W2 := 2B                             | 0D 02
        P  133B: W1 =: IND(B.24B)(W2)                 | 20 E5 14
  28  ENDROUTINE
        P  136B: RET                                  | 80
  29  PROGRAM : main
        P  137B: INIT #DCLC+37'777775440B,+0B,2264B   | DC <D:0B> CF 00 00 00 20 CE 04 B4
  30  INISTACK stack
  31  pa(ia)
        P  154B: R := B.10B:S                         | 18 42
        P  156B: BY BMOVE #DCLC+37777775440B,R.24B:S,14B | FD 20 C4 <D:2340B> 85 0C
        P  167B: CALL #PCLC+37'777777610B,0B          | C3 <P:0B> 00
        P  175B: IF K  RET                            | 9D
  32  pb(bs)
        P  176B: R := B.10B:S                         | 18 42
        P  200B: BY BMOVE #DCLC+37777775440B,R.24B:S,14B | FD 20 C4 <D:2354B> 85 0C
        P  211B: CALL #PCLC+37'777777610B,0B          | C3 <P:22B> 00
        P  217B: IF K  RET                            | 9D
  33  pb('abc')
        P  220B: R := B.10B:S                         | 18 42
        P  222B: BY BMOVE #DCLC+37777775440B,R.24B:S,14B | FD 20 C4 <D:2374B> 85 0C
        P  233B: CALL #PCLC+37'777777566B,0B          | C3 <P:22B> 00
        P  241B: IF K  RET                            | 9D
  34  pr(r1)
        P  242B: W2 := #DCLC++37777777770B            | 0D CF <D:2330B>
        P  250B: R := B.10B:S                         | 18 42
        P  252B: W2 =: R.24B:S                        | 21 85
        P  254B: CALL #PCLC+37'777777567B,0B          | C3 <P:44B> 00
        P  262B: IF K  RET                            | 9D
  35  pw(r1)
        P  263B: W2 := #DCLC++37777777770B            | 0D CF <D:2330B>
        P  271B: R := B.10B:S                         | 18 42
        P  273B: W2 =: R.24B:S                        | 21 85
        P  275B: CALL #PCLC+37'777777566B,0B          | C3 <P:64B> 00
        P  303B: IF K  RET                            | 9D
  36  r1 pin
        P  304B: W1 := #DCLC++37777777770B            | 0C CF <D:2330B>
        P  312B: CALL #PCLC+37'777777565B,0B          | C3 <P:100B> 00
        P  320B: IF K  RET                            | 9D
  37  pv(ia)
        P  321B: R := B.10B:S                         | 18 42
        P  323B: BY BMOVE #DCLC+37777775440B,R.24B:S,14B | FD 20 C4 <D:2410B> 85 0C
        P  334B: CALL #PCLC+37'777777564B,0B          | C3 <P:121B> 00
        P  342B: IF K  RET                            | 9D
  38  pa(ia(1:2))
        P  343B: W MOVE 2B,B.34B:S                    | 1A 02 47
        P  346B: W MOVE 1B,B.30B:S                    | 1A 01 46
        P  351B: W2 := #DCLC++37777777734B            | 0D CF <D:2274B>
        P  357B: W2 =: B.24B:S                        | 21 45
        P  361B: R := B.10B:S                         | 18 42
        P  363B: BY BMOVE B.24B:S,R.24B:S,14B         | FD 20 45 85 0C
        P  370B: CALL #PCLC+37'777777407B,0B          | C3 <P:0B> 00
        P  376B: IF K  RET                            | 9D
  39  ENDROUTINE
        P  377B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
        D 2340B: DATA #DCLC+37777777734B              | <D:2274B>
        D 2344B: DATA 0B                              | 00 00 00 00
        D 2350B: DATA 4B                              | 00 00 00 04
        D 2354B: DATA #DCLC+37777777744B              | <D:2320B>
        D 2360B: DATA 0B                              | 00 00 00 00
        D 2364B: DATA 7B                              | 00 00 00 07
        D 2370B: DATA 141B a                          | 61
        D 2371B: DATA 142B b                          | 62
        D 2372B: DATA 143B c                          | 63
        D 2373B: DATA 0B                              | 00
        D 2374B: DATA #DCLC+37777777774B              | <D:2370B>
        D 2400B: DATA 0B                              | 00 00 00 00
        D 2404B: DATA 2B                              | 00 00 00 02
        D 2410B: DATA #DCLC+37777777664B              | <D:2274B>
        D 2414B: DATA 0B                              | 00 00 00 00
        D 2420B: DATA 4B                              | 00 00 00 04
```

Pattern:

- An array or BYTES parameter is passed as its 12-byte descriptor (1.5), copied into the callee's
  frame: `BY BMOVE descriptor,R.24B:S,14B` (block move of 12 bytes). For a global array the
  descriptor is a constant in the data area. `WRITE` makes no difference (line 37).
- The callee indexes through the first word of the descriptor: `W2 := index`,
  `W1 := IND(B.24B)(W2)` (`0C E5 14`) - local indirect, post-indexed. The frame slot of an array
  parameter is 12 bytes (`ENTS +40B` = 32 for one array parameter).
- A sub-array (`ia(1:2)`, line 38) gets a descriptor built at run time in temporaries of the
  caller (high bound, low bound, then the address as a word constant `CF`), which is then block
  moved like any other.
- A record parameter is passed as its address: `W2 := address-as-word-constant` (`0D CF` + 4
  address bytes), `W2 =: R.24B:S`. The callee does `R := B.24B:S` and reads `R.offset`.
  `WRITE` makes no difference (nothing is copied back).
- A record in-value is its address in W1 (`W1 := address`, `CALL`). The callee stores it
  (`W1 =: B.24B:S`) and reads components pre-indexed: `W MOVE W1.4B,g` (`1A F4 04`).

A local array passed on, and bounds taken from a parameter (probe `GEN35`):

```text
   4  ROUTINE VOID,INTEGER (INTEGER ARRAY) : sum(v)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 30
   5  INTEGER : i, t
   6  0 =: t
        P    6B: W STZ B.50B:S                        | 4A 4A
   7  FOR i IN MININDEX(v,1):MAXINDEX(v,1) DO
        P   10B: W1 := B.30B:S                        | 0C 46
        P   12B: W1 =: B.44B:S                        | 20 49
        P   14B: W2 := B.34B:S                        | 0D 47
        P   16B: W2 =: B.54B:S                        | 21 4B
        P   20B: W1 COMP W2                           | 34 D1
        P   22B: IF >  GO 17B                         | C8 0F
   8  t + v(i) =: t
        P   24B: W1 := B.50B:S                        | 0C 4A
        P   26B: W2 := B.44B:S                        | 0D 49
        P   30B: W1 + IND(B.24B)(W2)                  | 54 E5 14
        P   33B: W1 =: B.50B:S                        | 20 4A
   9  ENDFOR
        P   35B: W LOOPI B.44B:S,B.54B:S,-11B         | BF 49 4B F7
  10  t RETURN
        P   41B: W1 := B.50B:S                        | 0C 4A
        P   43B: RET                                  | 80
  11  ENDROUTINE
  12  ROUTINE VOID,VOID : user
        P   44B: ENTS +0B                             | B8 CF 00 00 00 38
  13  INTEGER ARRAY : loc(1:4)
  14  BYTES : nm(0:5)
  15  INTEGER : k
  16  FOR k IN 1:4 DO
        P   52B: W SET1 B.54B:S                       | 4D 4B
  17  k =: loc(k)
        P   54B: W1 := B.54B:S                        | 0C 4B
        P   56B: W MOVE W1,B.20B(W1)                  | 1A D0 D4 10
  18  ENDFOR
        P   62B: W LOOPI B.54B:S,4B,-6B               | BF 4B 04 FA
  19  sum(loc) =: g
        P   66B: W1 LADDR B.20B:S                     | FD 3C 44
        P   71B: R := B.10B:S                         | 18 42
        P   73B: W1 =: R.24B:S                        | 20 85
        P   75B: W SET1 R.30B:S                       | 4D 86
        P   77B: W MOVE 4B,R.34B:S                    | 1A 04 87
        P  102B: CALL #PCLC+37'777777675B,0B          | C3 <P:0B> 00
        P  110B: IF K  RET                            | 9D
        P  111B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2264B>
  20  'abcdef' =: nm
        P  117B: W2 LADDR B.44B:S                     | FD 3D 49
        P  122B: W2 =: B.64B:S                        | 21 4D
        P  124B: W MOVE 6B,B.60B:S                    | 1A 06 4C
        P  127B: IF <  GO 14B                         | CA 0C
        P  131B: W1 CLR; W2 CLR                       | 84 85
        P  133B: BY SMOVE #DCLC+37777775510B,B.60B:S  | FD 67 C4 <D:2300B> 4C
  21  OUTPUT(1,'A6',nm)
        P  143B: R := B.10B:S                         | 18 42
        P  145B: W SET1 R.24B:S                       | 4D 85
        P  147B: BY BMOVE #DCLC+37777775510B,R.30B:S,14B | FD 20 C4 <D:2314B> 86 0C
        P  160B: W1 LADDR B.44B:S                     | FD 3C 49
        P  163B: W1 =: R.44B:S                        | 20 89
        P  165B: W STZ R.50B:S                        | 4A 8A
        P  167B: W MOVE 5B,R.54B:S                    | 1A 05 8B
        P  172B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  200B: IF K  RET                            | 9D
  22  ENDROUTINE
        P  201B: RET                                  | 80
```

- For a local array the caller builds the descriptor straight in the next frame: `W1 LADDR
  B.20B:S` (address for index 0), `W1 =: R.24B:S`, low bound to `R.30B`, high bound to `R.34B`.
- `MININDEX(v,1)` and `MAXINDEX(v,1)` of an array parameter are read from the descriptor in the
  frame: `B.30B` and `B.34B`.

### 3.5 Other kinds of call

Probe `GEN29`: REAL in- and out-value, BOOLEAN out-value, recursion, a call through a routine
pointer, a record as out-value.

```text
  11  ROUTINE REAL,REAL : half
        P    0B: ENTS +0B                             | B8 CF 00 00 00 18
        P    6B: F1 =: B.24B:S                        | 24 45
  12  @ / 2.0 RETURN
        P   10B: F1 / 0B                              | 7C 00
        P   12B: RET                                  | 80
  13  ENDROUTINE
  14  ROUTINE VOID,BOOLEAN (INTEGER) : pos(p)
        P   13B: ENTS +0B                             | B8 CF 00 00 00 20
  15  p > 0 RETURN
        P   21B: W STZ B.34B:S                        | 4A 47
        P   23B: W TEST B.24B:S                       | 44 45
        P   25B: IF <= GO 4B                          | CE 04
        P   27B: W SET1 B.34B:S                       | 4D 47
        P   31B: W1 := B.34B:S                        | 0C 47
        P   33B: RET                                  | 80
  16  ENDROUTINE
  17  ROUTINE VOID,INTEGER (INTEGER) : fact(n)
        P   34B: ENTS +0B                             | B8 CF 00 00 00 1C
  18  IF n <= 1 THEN 1 RETURN ENDIF
        P   42B: W COMP2 B.24B:S,1B                   | 2E 45 01
        P   45B: IF >  GO 5B                          | C8 05
        P   47B: W1 := 1B                             | 0C 01
        P   51B: RET                                  | 80
  19  n * fact(n-1) RETURN
        P   52B: W2 := B.24B:S                        | 0D 45
        P   54B: W2 - 1B                              | 61 01
        P   56B: R := B.10B:S                         | 18 42
        P   60B: W2 =: R.24B:S                        | 21 85
        P   62B: CALL #PCLC+37'777777751B,0B          | C3 <P:34B> 00
        P   70B: IF K  RET                            | 9D
        P   71B: W1 * B.24B:S                         | 6C 45
        P   73B: RET                                  | 80
  20  ENDROUTINE
  21  ROUTINE VOID,VOID (INTEGER) : setg(p)
        P   74B: ENTS +0B                             | B8 CF 00 00 00 18
  22  p =: g
        P  102B: W MOVE B.24B:S,#DCLC+37777777744B    | 1A 45 C4 <D:2264B>
  23  ENDROUTINE
        P  111B: RET                                  | 80
  24  ROUTINE VOID,rec : getr
        P  112B: ENTS +0B                             | B8 CF 00 00 00 18
  25  r1 RETURN
        P  120B: W1 := #DCLC++37777777760B            | 0C CF <D:2300B>
        P  126B: RET                                  | 80
  26  ENDROUTINE
  27  rtype POINTER : rp
  28  PROGRAM : main
        P  127B: INIT #DCLC+37'777775454B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
  29  INISTACK stack
  30  x half =: x
        P  144B: F1 := #DCLC+37777777744B             | 10 C4 <D:2270B>
        P  152B: CALL #PCLC+37'777777625B,0B          | C3 <P:0B> 00
        P  160B: IF K  RET                            | 9D
        P  161B: F1 =: #DCLC+37777777744B             | 24 C4 <D:2270B>
  31  IF pos(g) THEN 1 =: g ENDIF
        P  167B: R := B.10B:S                         | 18 42
        P  171B: W MOVE #DCLC+37777777740B,R.24B:S    | 1A C4 <D:2264B> 85
        P  200B: CALL #PCLC+37'777777612B,0B          | C3 <P:13B> 00
        P  206B: IF K  RET                            | 9D
        P  207B: W TEST W1                            | 44 D0
        P  211B: IF =  GO 10B                         | C4 08
        P  213B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
  32  pos(g) =: f
        P  221B: R := B.10B:S                         | 18 42
        P  223B: W MOVE #DCLC+37777777740B,R.24B:S    | 1A C4 <D:2264B> 85
        P  232B: CALL #PCLC+37'777777560B,0B          | C3 <P:13B> 00
        P  240B: IF K  RET                            | 9D
        P  241B: W1 =: #DCLC+37777777750B             | 20 C4 <D:2274B>
  33  fact(5) =: g
        P  247B: R := B.10B:S                         | 18 42
        P  251B: W MOVE 5B,R.24B:S                    | 1A 05 85
        P  254B: CALL #PCLC+37'777777557B,0B          | C3 <P:34B> 00
        P  262B: IF K  RET                            | 9D
        P  263B: W1 =: #DCLC+37777777740B             | 20 C4 <D:2264B>
  34  OUTPUT(1,'I8',g)
        P  271B: R := B.10B:S                         | 18 42
        P  273B: W SET1 R.24B:S                       | 4D 85
        P  275B: BY BMOVE #DCLC+37777775454B,R.30B:S,14B | FD 20 C4 <D:2330B> 86 0C
        P  306B: W1 =: R.44B:S                        | 20 89
        P  310B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  316B: IF K  RET                            | 9D
  35  ADDR setg =: rp
        P  317B: W2 := #PCLC++37777777553B            | 0D CF <P:74B>
        P  325B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2320B>
  36  IND(rp)(42)
        P  333B: R := B.10B:S                         | 18 42
        P  335B: W MOVE 52B,R.24B:S                   | 1A CD 2A 85
        P  341B: CALLG #DCLC+37777777774B,0B          | B5 C4 <D:2320B> 00
        P  350B: IF K  RET                            | 9D
  37  OUTPUT(1,'I8',g)
        P  351B: R := B.10B:S                         | 18 42
        P  353B: W SET1 R.24B:S                       | 4D 85
        P  355B: BY BMOVE #DCLC+37777775454B,R.30B:S,14B | FD 20 C4 <D:2350B> 86 0C
        P  366B: W MOVE #DCLC+37777777740B,R.44B:S    | 1A C4 <D:2264B> 89
        P  375B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  403B: IF K  RET                            | 9D
  38  getr =: r2
        P  404B: CALL #PCLC+37'777777505B,0B          | C3 <P:112B> 00
        P  412B: IF K  RET                            | 9D
        P  413B: W2 := #DCLC++37777777764B            | 0D CF <D:2310B>
        P  421B: R := W1                              | 18 D0
        P  423B: BY BMOVE R.0B:S,W2.0B,10B            | FD 20 80 F5 00 08
  39  ENDROUTINE
        P  431B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
```

Pattern:

- A REAL in-value goes in F1 and the REAL out-value comes back in F1.
- A BOOLEAN out-value comes back in W1 (`W TEST W1` after the call for `IF pos(g)`).
- Recursion needs nothing special: `fact` calls its own entry address.
- `ADDR routine` is the entry address as a word constant (`0D CF <P:74B>`). A call through the
  pointer is `CALLG pointer-variable,0B` (`B5` + operand + count) followed by `IF K RET`;
  parameters are passed as for `CALL`.
- A record out-value comes back as an address in W1; the caller copies the record with
  `BY BMOVE R.0B:S,W2.0B,10B` after `R := W1` and `W2 := address of the target`.

Probe `GEN34`: routines declared `STANDARD`.

```text
   5  ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER WRITE) : st(p,q)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 1C
   6  p + 1 =: q
        P    6B: W1 := IND(B.24B)                     | 0C C5 14
        P   11B: W1 + 1B                              | 54 01
        P   13B: W1 =: IND(B.30B)                     | 20 C5 18
   7  ENDROUTINE
        P   16B: RET                                  | 80
   8  ROUTINE STANDARD VOID,INTEGER (INTEGER) : sf(p)
        P   17B: ENTS +0B                             | B8 CF 00 00 00 1C
   9  p * 2 RETURN
        P   25B: W1 := IND(B.24B)                     | 0C C5 14
        P   30B: W1 * 2B                              | 6C 02
        P   32B: RET                                  | 80
  10  ENDROUTINE
```

```text
  17  st(5,g)
        P  103B: W MOVE 5B,B.24B:S                    | 1A 05 45
        P  106B: CALL #PCLC+37'777777671B,2B,B.24B:S,#DCLC+37777777774B | C3 <P:0B> 02 45 C4 <D:3110B>
  18  sf(g) =: g
        P  122B: CALL #PCLC+37'777777674B,1B,#DCLC+37777777774B | C3 <P:17B> 01 C4 <D:3110B>
        P  135B: W1 =: #DCLC+37777777774B             | 20 C4 <D:3110B>
```

- A STANDARD routine is called with the argument count and one ADDRESS operand per parameter in
  the `CALL` itself (`CALL addr,2B,B.24B:S,g`), and there is no `IF K RET` after it. A constant
  argument is first stored in a temporary (`W MOVE 5B,B.24B:S`).
- Inside, every parameter is reached indirectly: `W1 := IND(B.24B)`.

## 4. Stores and expressions on integers

### 4.1 Storing constants

Probe `GEN10`.

```text
   6  0 =: a
        P   15B: W STZ #DCLC+37777777760B             | 4A C4 <D:2264B>
   7  1 =: a
        P   23B: W SET1 #DCLC+37777777760B            | 4D C4 <D:2264B>
   8  -1 =: a
        P   31B: W MOVE -1B,#DCLC+37777777760B        | 1A 3F C4 <D:2264B>
   9  2 =: a
        P   40B: W MOVE 2B,#DCLC+37777777760B         | 1A 02 C4 <D:2264B>
  10  63 =: a
        P   47B: W MOVE 77B,#DCLC+37777777760B        | 1A CD 3F C4 <D:2264B>
  11  64 =: a
        P   57B: W MOVE 100B,#DCLC+37777777760B       | 1A CD 40 C4 <D:2264B>
  12  127 =: a
        P   67B: W MOVE 177B,#DCLC+37777777760B       | 1A CD 7F C4 <D:2264B>
  13  128 =: a
        P   77B: W MOVE 200B,#DCLC+37777777760B       | 1A CE 00 80 C4 <D:2264B>
  14  255 =: a
        P  110B: W MOVE 377B,#DCLC+37777777760B       | 1A CE 00 FF C4 <D:2264B>
  15  256 =: a
        P  121B: W MOVE 400B,#DCLC+37777777760B       | 1A CE 01 00 C4 <D:2264B>
  16  -2 =: a
        P  132B: W MOVE -2B,#DCLC+37777777760B        | 1A 3E C4 <D:2264B>
  17  -64 =: a
        P  141B: W MOVE 300B,#DCLC+37777777760B       | 1A CD C0 C4 <D:2264B>
  18  -65 =: a
        P  151B: W MOVE 277B,#DCLC+37777777760B       | 1A CD BF C4 <D:2264B>
  19  -128 =: a
        P  161B: W MOVE 200B,#DCLC+37777777760B       | 1A CD 80 C4 <D:2264B>
  20  -129 =: a
        P  171B: W MOVE 177577B,#DCLC+37777777760B    | 1A CE FF 7F C4 <D:2264B>
  21  32767 =: a
        P  202B: W MOVE 77777B,#DCLC+37777777760B     | 1A CE 7F FF C4 <D:2264B>
  22  32768 =: a
        P  213B: W MOVE +100000B,#DCLC+37777777760B   | 1A CF 00 00 80 00 C4 <D:2264B>
  23  -32768 =: a
        P  226B: W MOVE 100000B,#DCLC+37777777760B    | 1A CE 80 00 C4 <D:2264B>
  24  -32769 =: a
        P  237B: W MOVE +37777677777B,#DCLC+37777777760B | 1A CF FF FF 7F FF C4 <D:2264B>
  25  65536 =: a
        P  252B: W MOVE +200000B,#DCLC+37777777760B   | 1A CF 00 01 00 00 C4 <D:2264B>
  26  1000000 =: a
        P  265B: W MOVE +3641100B,#DCLC+37777777760B  | 1A CF 00 0F 42 40 C4 <D:2264B>
```

Pattern:

- `0 =: v` is `W STZ v` (`4A`), `1 =: v` is `W SET1 v` (`4D`). Any other constant is
  `W MOVE constant,v` (`1A`).
- The constant takes the shortest form that holds it: one byte for 0..31 and the small negative
  numbers seen (-1 = `3F`, -2 = `3E`); `CD` + 1 byte for -128..127 outside that (32 is `CD 20`,
  GEN27); `CE` + 2 bytes for -32768..32767; `CF` + 4 bytes beyond.
- The same holds for a constant operand of any instruction (`W1 + +303240B` in 4.2).

### 4.2 Operators on INTEGER (32 bits)

Probe `GEN11`. `a`, `b`, `c` are global INTEGERs.

```text
   6  a + b =: c
        P   15B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P   23B: W1 + #DCLC+37777777770B              | 54 C4 <D:2270B>
        P   31B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
   7  a - b =: c
        P   37B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P   45B: W2 - #DCLC+37777777770B              | 61 C4 <D:2270B>
        P   53B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
   8  a * b =: c
        P   61B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P   67B: W1 * #DCLC+37777777770B              | 6C C4 <D:2270B>
        P   75B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
   9  a / b =: c
        P  103B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  111B: W2 / #DCLC+37777777770B              | 79 C4 <D:2270B>
        P  117B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  10  a ** b =: c
        P  125B: W1 IXI #DCLC+37777777764B,#DCLC+37777777770B | FC D0 C4 <D:2264B> C4 <D:2270B>
        P  141B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  11  a ** 2 =: c
        P  147B: W2 IXI #DCLC+37777777764B,2B         | FC D1 C4 <D:2264B> 02
        P  157B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  12  a MOD b =: c
        P  165B: W1 DIV4 #DCLC+37777777764B,#DCLC+37777777770B,W3 | FC 7C C4 <D:2264B> C4 <D:2270B> D2
        P  202B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  13  a SHIFT b =: c
        P  210B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  216B: W4 := #DCLC+37777777770B             | 0F C4 <D:2270B>
        P  224B: W SHA W2,BY4                         | FC AD D1 D3
        P  230B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  14  a SHIFT 3 =: c
        P  236B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  244B: W SHA W1,3B                          | FC AD D0 03
        P  250B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  15  a SHIFT -3 =: c
        P  256B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  264B: W SHA W2,-3B                         | FC AD D1 3D
        P  270B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  16  ABS a =: c
        P  276B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  304B: W1 ABS                               | FF 08
        P  306B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  17  -a =: c
        P  314B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  322B: W2 NEG                               | 91
        P  323B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  18  ++ a
        P  331B: W INCR #DCLC+37777777764B            | 4F C4 <D:2264B>
  19  -- a
        P  337B: W DECR #DCLC+37777777764B            | 51 C4 <D:2264B>
  20  a AND b =: c
        P  345B: W4 AND #DCLC+37777777764B            | E7 C4 <D:2264B>
        P  353B: W4 =: #DCLC+37777777774B             | 23 C4 <D:2274B>
  21  a OR b =: c
        P  361B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  367B: W1 OR #DCLC+37777777770B             | A0 C4 <D:2270B>
        P  375B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  22  a XOR b =: c
        P  403B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  411B: W2 XOR #DCLC+37777777770B            | A5 C4 <D:2270B>
        P  417B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  23  NOT a =: c
        P  425B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  433B: W1 INV                               | 98
        P  434B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  24  a + 1 =: a
        P  442B: W INCR #DCLC+37777777764B            | 4F C4 <D:2264B>
  25  a - 1 =: a
        P  450B: W DECR #DCLC+37777777764B            | 51 C4 <D:2264B>
  26  a + 5 =: a
        P  456B: W ADD2 #DCLC+37777777764B,5B         | 53 C4 <D:2264B> 05
  27  a + b =: a
        P  465B: W ADD2 #DCLC+37777777764B,#DCLC+37777777770B | 53 C4 <D:2264B> C4 <D:2270B>
  28  a * 2 =: c
        P  500B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  506B: W2 * 2B                              | 6D 02
        P  510B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  29  a + 100000 =: c
        P  516B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  524B: W1 + +303240B                        | 54 CF 00 01 86 A0
        P  532B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  30  a - 5 =: c
        P  540B: W2 := #DCLC+37777777764B             | 0D C4 <D:2264B>
        P  546B: W2 - 5B                              | 61 05
        P  550B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  31  5 - a =: c
        P  556B: W1 := 5B                             | 0C 05
        P  560B: W1 - #DCLC+37777777764B              | 60 C4 <D:2264B>
        P  566B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  32  5 / a =: c
        P  574B: W2 := 5B                             | 0D 05
        P  576B: W2 / #DCLC+37777777764B              | 79 C4 <D:2264B>
        P  604B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  33  a / 5 =: c
        P  612B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  620B: W1 / 5B                              | 78 05
        P  622B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  34  a MOD 5 =: c
        P  630B: W2 DIV4 #DCLC+37777777764B,5B,W4     | FC 7D C4 <D:2264B> 05 D3
        P  641B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
  35  a AND 7 =: c
        P  647B: W1 := #DCLC+37777777764B             | 0C C4 <D:2264B>
        P  655B: W1 AND 7B                            | E4 07
        P  657B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2274B>
  36  2 ** a =: c
        P  665B: W2 IXI 2B,#DCLC+37777777764B         | FC D1 02 C4 <D:2264B>
        P  675B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2274B>
```

Pattern (register n is whichever the compiler picked, see 4.6):

| Source | Emitted | Opcode bytes for W1..W4 |
|---|---|---|
| load | `Wn := x` | `0C 0D 0E 0F` |
| store | `Wn =: x` | `20 21 22 23` |
| `+` | `Wn + x` | `54 55 56 57` |
| `-` | `Wn - x` | `60 61 62 63` |
| `*` | `Wn * x` | `6C 6D 6E 6F` |
| `/` | `Wn / x` | `78 79 7A` (W4 not seen) |
| `**` | `Wn IXI base,exponent` - no load first, both operands in the instruction | `FC D0`, `FC D1` |
| `MOD` | `Wn DIV4 a,b,Wm` - no load first; the value stored afterwards is `Wn`, a second register `Wm` is named as third operand (ND5 6317-6319: divide with remainder; which register gets what was not looked up) | `FC 7C`, `FC 7D` |
| `SHIFT` | `W SHA Wn,count`; a variable count is loaded into W4 and written `BY4` | `FC AD` |
| `ABS` | `Wn ABS` | `FF 08` (W1) |
| unary `-` | `Wn NEG` | `91` (W2); `nd500-as` gives `90` for W1 |
| `AND` `OR` `XOR` | `Wn AND x`, `Wn OR x`, `Wn XOR x` | `E4`..`E7`, `A0`..`A3`, `A4`..`A7` |
| `NOT` | `Wn INV` | `98`..`9B` |
| `++ a`, `a + 1 =: a` | `W INCR a` | `4F` |
| `-- a`, `a - 1 =: a` | `W DECR a` | `51` |
| `a + k =: a`, `a + b =: a` | `W ADD2 a,k` - add into memory, no register | `53` |
| `=:` variable to variable | `W MOVE a,b` | `1A` |
| `a :=: b` | `Wn := a`, `W SWAP b,Wn` - nothing more; `a` itself is not written (GEN10 line 29). The old value of `b` is left in Wn for what follows (`i :=: j =: i` adds `Wn =: i`, probe EXP01) | `52` |

- A binary operator takes its left operand into a register, then works on it with the right
  operand straight from memory or as a constant. A constant on the left is loaded
  (`W1 := 5B`, `W1 - a`).
- The result of a store stays in the register and goes on (`a =: b =: c` is one load and two
  stores, GEN10 line 28).
- Line 20, `a AND b`, emitted `W4 AND a` with no load: W4 still held `b` from line 13. See 4.6.

### 4.3 Nested expressions: register use and temporaries

Probe `GEN12`. `f` is a routine `VOID,INTEGER (INTEGER)`.

```text
   9  (a + b) * (c + d) =: e
        P   30B: W1 := #DCLC+37777777754B             | 0C C4 <D:2264B>
        P   36B: W1 + #DCLC+37777777760B              | 54 C4 <D:2270B>
        P   44B: W2 := #DCLC+37777777764B             | 0D C4 <D:2274B>
        P   52B: W2 + #DCLC+37777777770B              | 55 C4 <D:2300B>
        P   60B: W2 * W1                              | 6D D0
        P   62B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2304B>
  10  (a + b) * (c + d) + (a - b) * (c - d) =: e
        P   70B: W3 := #DCLC+37777777754B             | 0E C4 <D:2264B>
        P   76B: W3 + #DCLC+37777777760B              | 56 C4 <D:2270B>
        P  104B: W4 := #DCLC+37777777764B             | 0F C4 <D:2274B>
        P  112B: W4 + #DCLC+37777777770B              | 57 C4 <D:2300B>
        P  120B: W4 * W3                              | 6F D2
        P  122B: W1 := #DCLC+37777777754B             | 0C C4 <D:2264B>
        P  130B: W1 - #DCLC+37777777760B              | 60 C4 <D:2270B>
        P  136B: W2 := #DCLC+37777777764B             | 0D C4 <D:2274B>
        P  144B: W2 - #DCLC+37777777770B              | 61 C4 <D:2300B>
        P  152B: W2 * W1                              | 6D D0
        P  154B: W2 + W4                              | 55 D3
        P  156B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2304B>
  11  ((a+b)*(c+d)) / ((a-b)*(c-d) + (a*b) / (c*d+1)) =: e
        P  164B: W3 := #DCLC+37777777754B             | 0E C4 <D:2264B>
        P  172B: W3 + #DCLC+37777777760B              | 56 C4 <D:2270B>
        P  200B: W4 := #DCLC+37777777764B             | 0F C4 <D:2274B>
        P  206B: W4 + #DCLC+37777777770B              | 57 C4 <D:2300B>
        P  214B: W4 * W3                              | 6F D2
        P  216B: W1 := #DCLC+37777777754B             | 0C C4 <D:2264B>
        P  224B: W1 - #DCLC+37777777760B              | 60 C4 <D:2270B>
        P  232B: W2 := #DCLC+37777777764B             | 0D C4 <D:2274B>
        P  240B: W2 - #DCLC+37777777770B              | 61 C4 <D:2300B>
        P  246B: W2 * W1                              | 6D D0
        P  250B: W3 := #DCLC+37777777754B             | 0E C4 <D:2264B>
        P  256B: W3 * #DCLC+37777777760B              | 6E C4 <D:2270B>
        P  264B: W4 =: B.24B:S                        | 23 45
        P  266B: W4 := #DCLC+37777777764B             | 0F C4 <D:2274B>
        P  274B: W4 * #DCLC+37777777770B              | 6F C4 <D:2300B>
        P  302B: W4 + 1B                              | 57 01
        P  304B: W3 / W4                              | 7A D3
        P  306B: W3 + W2                              | 56 D1
        P  310B: W1 := B.24B:S                        | 0C 45
        P  312B: W1 / W3                              | 78 D2
        P  314B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2304B>
  12  a + (b + (c + (d + (a + (b + (c + d)))))) =: e
        P  322B: W2 := #DCLC+37777777764B             | 0D C4 <D:2274B>
        P  330B: W2 + #DCLC+37777777770B              | 55 C4 <D:2300B>
        P  336B: W2 + #DCLC+37777777760B              | 55 C4 <D:2270B>
        P  344B: W2 + #DCLC+37777777754B              | 55 C4 <D:2264B>
        P  352B: W2 + #DCLC+37777777770B              | 55 C4 <D:2300B>
        P  360B: W2 + #DCLC+37777777764B              | 55 C4 <D:2274B>
        P  366B: W2 + #DCLC+37777777760B              | 55 C4 <D:2270B>
        P  374B: W2 + #DCLC+37777777754B              | 55 C4 <D:2264B>
        P  402B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2304B>
  13  a - (b - (c - (d - (a - (b - (c - d)))))) =: e
        P  410B: W1 := #DCLC+37777777764B             | 0C C4 <D:2274B>
        P  416B: W1 - #DCLC+37777777770B              | 60 C4 <D:2300B>
        P  424B: W4 := #DCLC+37777777760B             | 0F C4 <D:2270B>
        P  432B: W4 - W1                              | 63 D0
        P  434B: W3 := #DCLC+37777777754B             | 0E C4 <D:2264B>
        P  442B: W3 - W4                              | 62 D3
        P  444B: W2 := #DCLC+37777777770B             | 0D C4 <D:2300B>
        P  452B: W2 - W3                              | 61 D2
        P  454B: W1 := #DCLC+37777777764B             | 0C C4 <D:2274B>
        P  462B: W1 - W2                              | 60 D1
        P  464B: W4 := #DCLC+37777777760B             | 0F C4 <D:2270B>
        P  472B: W4 - W1                              | 63 D0
        P  474B: W3 := #DCLC+37777777754B             | 0E C4 <D:2264B>
        P  502B: W3 - W4                              | 62 D3
        P  504B: W3 =: #DCLC+37777777774B             | 22 C4 <D:2304B>
  14  a * b + c * d + a * c + b * d =: e
        P  512B: W2 := #DCLC+37777777754B             | 0D C4 <D:2264B>
        P  520B: W2 * #DCLC+37777777760B              | 6D C4 <D:2270B>
        P  526B: W1 := #DCLC+37777777764B             | 0C C4 <D:2274B>
        P  534B: W1 * #DCLC+37777777770B              | 6C C4 <D:2300B>
        P  542B: W1 + W2                              | 54 D1
        P  544B: W4 := #DCLC+37777777754B             | 0F C4 <D:2264B>
        P  552B: W4 * #DCLC+37777777764B              | 6F C4 <D:2274B>
        P  560B: W4 + W1                              | 57 D0
        P  562B: W3 := #DCLC+37777777760B             | 0E C4 <D:2270B>
        P  570B: W3 * #DCLC+37777777770B              | 6E C4 <D:2300B>
        P  576B: W3 + W4                              | 56 D3
        P  600B: W3 =: #DCLC+37777777774B             | 22 C4 <D:2304B>
  15  f(a) + f(b) =: e
        P  606B: R := B.10B:S                         | 18 42
        P  610B: W MOVE #DCLC+37777777754B,R.24B:S    | 1A C4 <D:2264B> 85
        P  617B: CALL #PCLC+37'777777160B,0B          | C3 <P:0B> 00
        P  625B: IF K  RET                            | 9D
        P  626B: R := B.10B:S                         | 18 42
        P  630B: W MOVE #DCLC+37777777760B,R.24B:S    | 1A C4 <D:2270B> 85
        P  637B: W1 =: B.24B:S                        | 20 45
        P  641B: CALL #PCLC+37'777777136B,0B          | C3 <P:0B> 00
        P  647B: IF K  RET                            | 9D
        P  650B: W1 + B.24B:S                         | 54 45
        P  652B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2304B>
  16  a + f(b) =: e
        P  660B: R := B.10B:S                         | 18 42
        P  662B: W MOVE #DCLC+37777777760B,R.24B:S    | 1A C4 <D:2270B> 85
        P  671B: CALL #PCLC+37'777777106B,0B          | C3 <P:0B> 00
        P  677B: IF K  RET                            | 9D
        P  700B: W1 + #DCLC+37777777754B              | 54 C4 <D:2264B>
        P  706B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2304B>
  17  (a + b) * f(c) + (c + d) * f(a) =: e
        P  714B: W2 := #DCLC+37777777754B             | 0D C4 <D:2264B>
        P  722B: W2 + #DCLC+37777777760B              | 55 C4 <D:2270B>
        P  730B: R := B.10B:S                         | 18 42
        P  732B: W MOVE #DCLC+37777777764B,R.24B:S    | 1A C4 <D:2274B> 85
        P  741B: W2 =: B.24B:S                        | 21 45
        P  743B: CALL #PCLC+37'777777034B,0B          | C3 <P:0B> 00
        P  751B: IF K  RET                            | 9D
        P  752B: W1 * B.24B:S                         | 6C 45
        P  754B: W2 := #DCLC+37777777764B             | 0D C4 <D:2274B>
        P  762B: W2 + #DCLC+37777777770B              | 55 C4 <D:2300B>
        P  770B: R := B.10B:S                         | 18 42
        P  772B: W MOVE #DCLC+37777777754B,R.24B:S    | 1A C4 <D:2264B> 85
        P 1001B: W1 =: B.24B:S                        | 20 45
        P 1003B: W2 =: B.30B:S                        | 21 46
        P 1005B: CALL #PCLC+37'777776772B,0B          | C3 <P:0B> 00
        P 1013B: IF K  RET                            | 9D
        P 1014B: W1 * B.30B:S                         | 6C 46
        P 1016B: W1 + B.24B:S                         | 54 45
        P 1020B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2304B>
  18  f(f(a) + f(b)) =: e
        P 1026B: R := B.10B:S                         | 18 42
        P 1030B: W MOVE #DCLC+37777777754B,R.24B:S    | 1A C4 <D:2264B> 85
        P 1037B: CALL #PCLC+37'777776740B,0B          | C3 <P:0B> 00
        P 1045B: IF K  RET                            | 9D
        P 1046B: R := B.10B:S                         | 18 42
        P 1050B: W MOVE #DCLC+37777777760B,R.24B:S    | 1A C4 <D:2270B> 85
        P 1057B: W1 =: B.24B:S                        | 20 45
        P 1061B: CALL #PCLC+37'777776716B,0B          | C3 <P:0B> 00
        P 1067B: IF K  RET                            | 9D
        P 1070B: W1 + B.24B:S                         | 54 45
        P 1072B: R := B.10B:S                         | 18 42
        P 1074B: W1 =: R.24B:S                        | 20 85
        P 1076B: CALL #PCLC+37'777776701B,0B          | C3 <P:0B> 00
        P 1104B: IF K  RET                            | 9D
        P 1105B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2304B>
  19  a =: b
        P 1113B: W MOVE #DCLC+37777777754B,#DCLC+37777777760B | 1A C4 <D:2264B> C4 <D:2270B>
  20  b + 1 =: c
        P 1126B: W2 := #DCLC+37777777760B             | 0D C4 <D:2270B>
        P 1134B: W2 + 1B                              | 55 01
        P 1136B: W2 =: #DCLC+37777777764B             | 21 C4 <D:2274B>
  21  c + a =: d
        P 1144B: W2 + #DCLC+37777777754B              | 55 C4 <D:2264B>
        P 1152B: W2 =: #DCLC+37777777770B             | 21 C4 <D:2300B>
```

Pattern:

- Each side of an operator that is itself an expression is worked out in its own register, then
  the two registers are combined (`W2 * W1`). The result is in the register of the RIGHT side
  for `+` and `*` (line 9: `W2 * W1`, store W2), and the left operand's register is the first
  operand for `-` and `/` (`W1 / W3`, line 11).
- Brackets on the right of `+` are worked from the inside out and the outer operands are added on
  (line 12 is one register and seven adds); for `-` every level takes a new register (line 13).
- All four registers W1..W4 are used. When a fifth value is needed, a register is saved in a
  temporary of the frame and loaded back later (`W4 =: B.24B:S` ... `W1 := B.24B:S`, line 11).
- A register that holds a value across a call is saved in a temporary before the `CALL`
  (`W1 =: B.24B:S`) and the value is used from memory afterwards (`W1 + B.24B:S`) - it is not
  loaded back (lines 15, 17). Parameters of the call are stored before the save.
- Temporaries lie after the locals; in a main program they start at B.24B and the stack demand in
  `INIT` grows to cover them.

### 4.4 INTEGER2 and INTEGER1, and mixing sizes

Probe `GEN13`. `h1..h3` INTEGER2, `b1..b3` INTEGER1, `w` INTEGER.

```text
   8  h1 + h2 =: h3
        P   15B: H1 := #DCLC+37777777760B             | 08 C4 <D:2264B>
        P   23B: H1 + #DCLC+37777777762B              | FC 38 C4 <D:2266B>
        P   32B: H1 =: #DCLC+37777777764B             | FC 10 C4 <D:2270B>
   9  h1 * h2 =: h3
        P   41B: H2 := #DCLC+37777777760B             | 09 C4 <D:2264B>
        P   47B: H2 * #DCLC+37777777762B              | FC 49 C4 <D:2266B>
        P   56B: H2 =: #DCLC+37777777764B             | FC 11 C4 <D:2270B>
  10  b1 + b2 =: b3
        P   65B: BY1 := #DCLC+37777777766B            | 04 C4 <D:2272B>
        P   73B: BY1 + #DCLC+37777777767B             | FC 34 C4 <D:2273B>
        P  102B: BY1 =: #DCLC+37777777770B            | 1C C4 <D:2274B>
  11  h1 =: w
        P  110B: H WCONV #DCLC+37777777760B,W3        | FD 50 C4 <D:2264B> D2
        P  120B: W3 =: #DCLC+37777777774B             | 22 C4 <D:2300B>
  12  w =: h1
        P  126B: H3 =: #DCLC+37777777760B             | FC 12 C4 <D:2264B>
  13  b1 =: w
        P  135B: BY WCONV #DCLC+37777777766B,W4       | FD 4B C4 <D:2272B> D3
        P  145B: W4 =: #DCLC+37777777774B             | 23 C4 <D:2300B>
  14  w =: b1
        P  153B: BY4 =: #DCLC+37777777766B            | 1F C4 <D:2272B>
  15  b1 =: h1
        P  161B: BY HCONV BY4,H2                      | FD 4A D3 D1
        P  165B: H2 =: #DCLC+37777777760B             | FC 11 C4 <D:2264B>
  16  h1 =: b1
        P  174B: BY2 =: #DCLC+37777777766B            | 1D C4 <D:2272B>
  17  h1 + w =: w
        P  202B: H WCONV #DCLC+37777777760B,W3        | FD 50 C4 <D:2264B> D2
        P  212B: W3 + #DCLC+37777777774B              | 56 C4 <D:2300B>
        P  220B: W3 =: #DCLC+37777777774B             | 22 C4 <D:2300B>
  18  b1 + h1 =: w
        P  226B: BY HCONV BY2,H4                      | FD 4A D1 D3
        P  232B: H4 + #DCLC+37777777760B              | FC 3B C4 <D:2264B>
        P  241B: H WCONV H4,W1                        | FD 50 D3 D0
        P  245B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2300B>
  19  b1 + w =: h1
        P  253B: BY WCONV BY2,W3                      | FD 4B D1 D2
        P  257B: W1 + W3                              | 54 D2
        P  261B: H1 =: #DCLC+37777777760B             | FC 10 C4 <D:2264B>
  20  5 =: h1
        P  270B: H MOVE 5B,#DCLC+37777777760B         | FC 14 05 C4 <D:2264B>
  21  5 =: b1
        P  300B: BY MOVE 5B,#DCLC+37777777766B        | 19 05 C4 <D:2272B>
  22  0 =: h1
        P  307B: H STZ #DCLC+37777777760B             | 49 C4 <D:2264B>
  23  1 =: h1
        P  315B: H SET1 #DCLC+37777777760B            | FC 88 C4 <D:2264B>
  24  0 =: b1
        P  324B: BY STZ #DCLC+37777777766B            | 48 C4 <D:2272B>
  25  300 =: h1
        P  332B: H MOVE 454B,#DCLC+37777777760B       | FC 14 CE 01 2C C4 <D:2264B>
  26  ++ h1
        P  344B: H INCR #DCLC+37777777760B            | 4E C4 <D:2264B>
  27  -- b1
        P  352B: BY DECR #DCLC+37777777766B           | FC 8C C4 <D:2272B>
  28  h1 / h2 =: h3
        P  361B: H1 := #DCLC+37777777760B             | 08 C4 <D:2264B>
        P  367B: H1 / #DCLC+37777777762B              | FC 50 C4 <D:2266B>
        P  376B: H1 =: #DCLC+37777777764B             | FC 10 C4 <D:2270B>
  29  h1 MOD h2 =: h3
        P  405B: H2 DIV4 #DCLC+37777777760B,#DCLC+37777777762B,H4 | FC 31 C4 <D:2264B> C4 <D:2266B> D3
        P  422B: H2 =: #DCLC+37777777764B             | FC 11 C4 <D:2270B>
  30  -h1 =: h2
        P  431B: H1 := #DCLC+37777777760B             | 08 C4 <D:2264B>
        P  437B: H1 NEG                               | FE 0C
        P  441B: H1 =: #DCLC+37777777762B             | FC 10 C4 <D:2266B>
  31  ABS b1 =: b2
        P  450B: BY3 := #DCLC+37777777766B            | 06 C4 <D:2272B>
        P  456B: BY3 ABS                              | FF 02
        P  460B: BY3 =: #DCLC+37777777767B            | 1E C4 <D:2273B>
  32  h1 SHIFT 2 =: h2
        P  466B: H4 := #DCLC+37777777760B             | 0B C4 <D:2264B>
        P  474B: H SHA H4,2B                          | FC AC D3 02
        P  500B: H4 =: #DCLC+37777777762B             | FC 13 C4 <D:2266B>
  33  h1 =: h2
        P  507B: H MOVE #DCLC+37777777760B,#DCLC+37777777762B | FC 14 C4 <D:2264B> C4 <D:2266B>
  34  b1 =: b2
        P  523B: BY MOVE #DCLC+37777777766B,#DCLC+37777777767B | 19 C4 <D:2272B> C4 <D:2273B>
  35  h1 :=: h2
        P  536B: H1 := #DCLC+37777777760B             | 08 C4 <D:2264B>
        P  544B: H SWAP #DCLC+37777777762B,H1         | FC BF C4 <D:2266B> D0
  36  b1 - b2 =: b3
        P  554B: BY3 := #DCLC+37777777766B            | 06 C4 <D:2272B>
        P  562B: BY3 - #DCLC+37777777767B             | FC 3E C4 <D:2273B>
        P  571B: BY3 =: #DCLC+37777777770B            | 1E C4 <D:2274B>
  37  h1 AND h2 =: h3
        P  577B: H4 := #DCLC+37777777760B             | 0B C4 <D:2264B>
        P  605B: H4 AND #DCLC+37777777762B            | FC 97 C4 <D:2266B>
        P  614B: H4 =: #DCLC+37777777764B             | FC 13 C4 <D:2270B>
```

Pattern:

- The same instructions with the data type `H` (halfword) or `BY` (byte) in place of `W`, working
  on the registers named `H1..H4` and `BY1..BY4` (the low part of the same four registers; the
  listing uses the register operand bytes `D0..D3` for all three widths).
- Many `H` and some `BY` instructions have two-byte opcodes starting with `FC`
  (`H1 + x` = `FC 38`, `H1 =: x` = `FC 10`, `H MOVE` = `FC 14`, `BY1 + x` = `FC 34`); the loads
  are one byte (`H1 :=` = `08`, `BY1 :=` = `04`), and so are `BY1 =:` (`1C`), `BY MOVE` (`19`),
  `H STZ` (`49`), `BY STZ` (`48`), `H INCR` (`4E`).
- Narrow to wide: `BY WCONV src,Wn` (`FD 4B`), `H WCONV src,Wn` (`FD 50`), `BY HCONV src,Hn`
  (`FD 4A`).
- Wide to narrow: the value is taken into a register and the low part is stored
  (`w =: h1` is `H3 =: h1` when W3 holds `w`; `w =: b1` is `BY4 =: b1`).
- Mixed operands: the narrower one is widened first, then the operation is done in the wider
  size (`b1 + h1 =: w`: `BY HCONV`, `H4 + h1`, `H WCONV H4,W1`, store). The widening to the
  target size is done AFTER the operation, in the size of the wider operand.

Probe `GEN31`: INTEGER RANGE variables. `u1`, `u2` are `(0:255)`, `v1` is `(0:65535)`, `s1` is
`(-100:100)`.

```text
  12  u1 =: w
        P   15B: BY1 := #DCLC+37777777750B            | 04 C4 <D:2264B>
        P   23B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2304B>
  13  w =: u1
        P   31B: BY1 =: #DCLC+37777777750B            | 1C C4 <D:2264B>
  14  v1 =: w
        P   37B: H2 := #DCLC+37777777752B             | 09 C4 <D:2266B>
        P   45B: W2 =: #DCLC+37777777770B             | 21 C4 <D:2304B>
  15  w =: v1
        P   53B: H2 =: #DCLC+37777777752B             | FC 11 C4 <D:2266B>
  16  s1 =: w
        P   62B: BY WCONV #DCLC+37777777756B,W3       | FD 4B C4 <D:2272B> D2
        P   72B: W3 =: #DCLC+37777777770B             | 22 C4 <D:2304B>
  17  u1 + u2 =: u1
        P  100B: BY ADD2 #DCLC+37777777750B,#DCLC+37777777751B | FC 17 C4 <D:2264B> C4 <D:2265B>
  18  u1 + 1 =: w
        P  114B: BY1 := #DCLC+37777777750B            | 04 C4 <D:2264B>
        P  122B: BY1 + 1B                             | FC 34 01
        P  125B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2304B>
  19  v1 * 2 =: w
        P  133B: H2 * 2B                              | FC 49 02
        P  136B: W2 =: #DCLC+37777777770B             | 21 C4 <D:2304B>
  20  u1 =: v1
        P  144B: BY1 := #DCLC+37777777750B            | 04 C4 <D:2264B>
        P  152B: H1 =: #DCLC+37777777752B             | FC 10 C4 <D:2266B>
```

- A range that starts at 0 is read with a plain narrow load and then used as the wide register
  (`BY1 := u1`, `W1 =: w`) - no `WCONV`. A range with a negative bound is read with `BY WCONV`.
  (What the narrow load does to the upper part of the register: not looked up.)

### 4.5 Booleans and relations

See section 5.

### 4.6 The compiler remembers what registers and variables hold

This is not one construct but it decides the bytes of many. The listings below are read here as:
the compiler keeps track, along straight-line code, of which variable's value a register holds
and of constants it has stored, and leaves out loads it does not need. That is a reading of the
listings - no manual was found that states it - and each case is given with its evidence.

Probe `GEN30`:

```text
   7  a + 1 =: b
        P   15B: W1 := #DCLC+37777777760B             | 0C C4 <D:2264B>
        P   23B: W1 + 1B                              | 54 01
        P   25B: W1 =: #DCLC+37777777764B             | 20 C4 <D:2270B>
   8  b =: c
        P   33B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2274B>
   9  b + 2 =: d
        P   41B: W2 := #DCLC+37777777764B             | 0D C4 <D:2270B>
        P   47B: W2 + 2B                              | 55 02
        P   51B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2300B>
  10  a =: d
        P   57B: W MOVE #DCLC+37777777760B,#DCLC+37777777774B | 1A C4 <D:2264B> C4 <D:2300B>
  11  IF a = 0 THEN 1 =: c ENDIF
        P   72B: W TEST #DCLC+37777777760B            | 44 C4 <D:2264B>
        P  100B: IF >< GO 10B                         | C6 08
        P  102B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2274B>
  12  b + 3 =: d
        P  110B: W1 := #DCLC+37777777764B             | 0C C4 <D:2270B>
        P  116B: W1 + 3B                              | 54 03
        P  120B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2300B>
  13  a + 1 =: b
        P  126B: W2 := #DCLC+37777777760B             | 0D C4 <D:2264B>
        P  134B: W2 + 1B                              | 55 01
        P  136B: W2 =: #DCLC+37777777764B             | 21 C4 <D:2270B>
  14  l1 : b + 4 =: d
        P  144B: W1 := #DCLC+37777777764B             | 0C C4 <D:2270B>
        P  152B: W1 + 4B                              | 54 04
        P  154B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2300B>
  15  a + 1 =: b
        P  162B: W2 := #DCLC+37777777760B             | 0D C4 <D:2264B>
        P  170B: W2 + 1B                              | 55 01
        P  172B: W2 =: #DCLC+37777777764B             | 21 C4 <D:2270B>
  16  5 =: a
        P  200B: W MOVE 5B,#DCLC+37777777760B         | 1A 05 C4 <D:2264B>
  17  a + 1 =: c
        P  207B: W3 := #DCLC+37777777760B             | 0E C4 <D:2264B>
        P  215B: W3 + 1B                              | 56 01
        P  217B: W3 =: #DCLC+37777777770B             | 22 C4 <D:2274B>
  18  a =: d
        P  225B: W MOVE #DCLC+37777777760B,#DCLC+37777777774B | 1A C4 <D:2264B> C4 <D:2300B>
```

What the probes show:

- Line 8, `b =: c` right after `a + 1 =: b`: only `W1 =: c`. W1 is known to hold `b`.
- Line 9 loads `b` again into ANOTHER register (W2) although W1 holds it.
- After an `IF ... ENDIF` (line 12) and after a label (line 14) values are loaded again.
- GEN11 line 20: `a AND b` is `W4 AND a` - W4 had been loaded with `b` seven statements earlier.
- GEN05 line 28: `y RETURN` is just `RET` - W1 held `y` from two statements earlier, and a store
  of a constant into a byte variable in between did not disturb it.
- GEN14 line 22: `FALSE =: f` then `f =: g` is `W STZ g`. GEN31 line 22: `green =: e1` then
  `e1 =: e2` is `W SET1 e2`. A constant stored into a variable is remembered and stored again.
  But `5 =: a` then `a + 1 =: c` loads `a` and adds (line 17 above): no arithmetic is done at
  compile time on a remembered value.
- GEN14 line 28: `IF f THEN` is `W TEST W1` - W1 held `f`.
- R is remembered too: `R := B.10B:S` is left out when R still holds it (GEN05 line 40), and
  `R := address of record` is done once for several component accesses (GEN22 lines 17-20).

Which register is picked for a new value: the probes show W1 and W2 used in turn for simple
statements, and W3 and W4 coming in when W1 and W2 hold remembered values. The exact rule was
not worked out - see "Not yet measured". A back end that must give the same bytes has to copy
both the remembering and the picking.

## 5. Booleans and relations

Probe `GEN14`. `a..d` INTEGER, `f`, `g`, `h` BOOLEAN.

```text
   7  a = b =: f
        P   15B: W STZ B.24B:S                        | 4A 45
        P   17B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P   32B: IF >< GO 4B                          | C6 04
        P   34B: W SET1 B.24B:S                       | 4D 45
        P   36B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
   8  a >< b =: f
        P   45B: W STZ B.24B:S                        | 4A 45
        P   47B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P   62B: IF =  GO 4B                          | C4 04
        P   64B: W SET1 B.24B:S                       | 4D 45
        P   66B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
   9  a > b =: f
        P   75B: W STZ B.24B:S                        | 4A 45
        P   77B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  112B: IF <= GO 4B                          | CE 04
        P  114B: W SET1 B.24B:S                       | 4D 45
        P  116B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  10  a < b =: f
        P  125B: W STZ B.24B:S                        | 4A 45
        P  127B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  142B: IF >= GO 4B                          | CC 04
        P  144B: W SET1 B.24B:S                       | 4D 45
        P  146B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  11  a >= b =: f
        P  155B: W STZ B.24B:S                        | 4A 45
        P  157B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  172B: IF <  GO 4B                          | CA 04
        P  174B: W SET1 B.24B:S                       | 4D 45
        P  176B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  12  a <= b =: f
        P  205B: W STZ B.24B:S                        | 4A 45
        P  207B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  222B: IF >  GO 4B                          | C8 04
        P  224B: W SET1 B.24B:S                       | 4D 45
        P  226B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  13  a = 0 =: f
        P  235B: W STZ B.24B:S                        | 4A 45
        P  237B: W TEST #DCLC+37777777744B            | 44 C4 <D:2264B>
        P  245B: IF >< GO 4B                          | C6 04
        P  247B: W SET1 B.24B:S                       | 4D 45
        P  251B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  14  a > 0 =: f
        P  260B: W STZ B.24B:S                        | 4A 45
        P  262B: W TEST #DCLC+37777777744B            | 44 C4 <D:2264B>
        P  270B: IF <= GO 4B                          | CE 04
        P  272B: W SET1 B.24B:S                       | 4D 45
        P  274B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  15  a < 5 =: f
        P  303B: W STZ B.24B:S                        | 4A 45
        P  305B: W COMP2 #DCLC+37777777744B,5B        | 2E C4 <D:2264B> 05
        P  314B: IF >= GO 4B                          | CC 04
        P  316B: W SET1 B.24B:S                       | 4D 45
        P  320B: W MOVE B.24B:S,#DCLC+37777777764B    | 1A 45 C4 <D:2304B>
  16  f AND g =: h
        P  327B: W1 := #DCLC+37777777764B             | 0C C4 <D:2304B>
        P  335B: W1 AND #DCLC+37777777770B            | E4 C4 <D:2310B>
        P  343B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2314B>
  17  f OR g =: h
        P  351B: W2 := #DCLC+37777777764B             | 0D C4 <D:2304B>
        P  357B: W2 OR #DCLC+37777777770B             | A1 C4 <D:2310B>
        P  365B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2314B>
  18  NOT f =: h
        P  373B: W1 := #DCLC+37777777764B             | 0C C4 <D:2304B>
        P  401B: BI1 INV                              | FE 10
        P  403B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2314B>
  19  f XOR g =: h
        P  411B: W2 := #DCLC+37777777764B             | 0D C4 <D:2304B>
        P  417B: W2 XOR #DCLC+37777777770B            | A5 C4 <D:2310B>
        P  425B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2314B>
  20  TRUE =: f
        P  433B: W SET1 #DCLC+37777777764B            | 4D C4 <D:2304B>
  21  FALSE =: f
        P  441B: W STZ #DCLC+37777777764B             | 4A C4 <D:2304B>
  22  f =: g
        P  447B: W STZ #DCLC+37777777770B             | 4A C4 <D:2310B>
  23  a < b AND c < d =: f
        P  455B: W STZ B.24B:S                        | 4A 45
        P  457B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  472B: IF >= GO 4B                          | CC 04
        P  474B: W SET1 B.24B:S                       | 4D 45
        P  476B: W STZ B.30B:S                        | 4A 46
        P  500B: W COMP2 #DCLC+37777777754B,#DCLC+37777777760B | 2E C4 <D:2274B> C4 <D:2300B>
        P  513B: IF >= GO 4B                          | CC 04
        P  515B: W SET1 B.30B:S                       | 4D 46
        P  517B: W1 := B.24B:S                        | 0C 45
        P  521B: W1 AND B.30B:S                       | E4 46
        P  523B: W1 =: #DCLC+37777777764B             | 20 C4 <D:2304B>
  24  a < b OR c < d =: f
        P  531B: W STZ B.24B:S                        | 4A 45
        P  533B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  546B: IF >= GO 4B                          | CC 04
        P  550B: W SET1 B.24B:S                       | 4D 45
        P  552B: W STZ B.30B:S                        | 4A 46
        P  554B: W COMP2 #DCLC+37777777754B,#DCLC+37777777760B | 2E C4 <D:2274B> C4 <D:2300B>
        P  567B: IF >= GO 4B                          | CC 04
        P  571B: W SET1 B.30B:S                       | 4D 46
        P  573B: W3 := B.24B:S                        | 0E 45
        P  575B: W3 OR B.30B:S                        | A2 46
        P  577B: W3 =: #DCLC+37777777764B             | 22 C4 <D:2304B>
  25  NOT (a < b) =: f
        P  605B: W STZ B.24B:S                        | 4A 45
        P  607B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  622B: IF >= GO 4B                          | CC 04
        P  624B: W SET1 B.24B:S                       | 4D 45
        P  626B: W1 := B.24B:S                        | 0C 45
        P  630B: BI1 INV                              | FE 10
        P  632B: W1 =: #DCLC+37777777764B             | 20 C4 <D:2304B>
  26  IF a < b AND c < d THEN 1 =: a ENDIF
        P  640B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  653B: IF >= GO 25B                         | CC 15
        P  655B: W COMP2 #DCLC+37777777754B,#DCLC+37777777760B | 2E C4 <D:2274B> C4 <D:2300B>
        P  670B: IF >= GO 10B                         | CC 08
        P  672B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  27  IF a < b OR c < d THEN 1 =: a ENDIF
        P  700B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P  713B: IF <  GO 17B                         | CA 0F
        P  715B: W COMP2 #DCLC+37777777754B,#DCLC+37777777760B | 2E C4 <D:2274B> C4 <D:2300B>
        P  730B: IF >= GO 10B                         | CC 08
        P  732B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  28  IF f THEN 1 =: a ENDIF
        P  740B: W TEST W1                            | 44 D0
        P  742B: IF =  GO 10B                         | C4 08
        P  744B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  29  IF NOT f THEN 1 =: a ENDIF
        P  752B: W TEST W1                            | 44 D0
        P  754B: IF >< GO 10B                         | C6 08
        P  756B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  30  IF f AND g THEN 1 =: a ENDIF
        P  764B: W TEST W1                            | 44 D0
        P  766B: IF =  GO 20B                         | C4 10
        P  770B: W TEST #DCLC+37777777770B            | 44 C4 <D:2310B>
        P  776B: IF =  GO 10B                         | C4 08
        P 1000B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  31  IF f OR g THEN 1 =: a ENDIF
        P 1006B: W TEST W1                            | 44 D0
        P 1010B: IF >< GO 12B                         | C6 0A
        P 1012B: W TEST #DCLC+37777777770B            | 44 C4 <D:2310B>
        P 1020B: IF =  GO 10B                         | C4 08
        P 1022B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  32  IF a = b THEN 1 =: a ENDIF
        P 1030B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P 1043B: IF >< GO 10B                         | C6 08
        P 1045B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  33  IF a >< b THEN 1 =: a ENDIF
        P 1053B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P 1066B: IF =  GO 10B                         | C4 08
        P 1070B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  34  IF a > b THEN 1 =: a ENDIF
        P 1076B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P 1111B: IF <= GO 10B                         | CE 08
        P 1113B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  35  IF a < b THEN 1 =: a ENDIF
        P 1121B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P 1134B: IF >= GO 10B                         | CC 08
        P 1136B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  36  IF a >= b THEN 1 =: a ENDIF
        P 1144B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P 1157B: IF <  GO 10B                         | CA 08
        P 1161B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  37  IF a <= b THEN 1 =: a ENDIF
        P 1167B: W COMP2 #DCLC+37777777744B,#DCLC+37777777750B | 2E C4 <D:2264B> C4 <D:2270B>
        P 1202B: IF >  GO 10B                         | C8 08
        P 1204B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  38  IF a = 0 THEN 1 =: a ENDIF
        P 1212B: W TEST #DCLC+37777777744B            | 44 C4 <D:2264B>
        P 1220B: IF >< GO 10B                         | C6 08
        P 1222B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  39  IF a > 5 THEN 1 =: a ENDIF
        P 1230B: W COMP2 #DCLC+37777777744B,5B        | 2E C4 <D:2264B> 05
        P 1237B: IF <= GO 10B                         | CE 08
        P 1241B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
  40  IF f = g THEN 1 =: a ENDIF
        P 1247B: W1 COMP #DCLC+37777777770B           | 34 C4 <D:2310B>
        P 1255B: IF >< GO 10B                         | C6 08
        P 1257B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2264B>
```

Pattern:

- A relation whose result is stored: a temporary word in the frame is set to 0 (`W STZ B.24B:S`),
  the operands are compared, a jump with the OPPOSITE condition skips `W SET1 temporary`, then the
  temporary is moved to the target. Compare is `W COMP2 a,b` (`2E`, both operands from memory or
  constant) or `W TEST a` (`44`) when the right side is 0.
- The jumps: `IF = GO` `C4`, `IF >< GO` `C6`, `IF > GO` `C8`, `IF < GO` `CA`, `IF >= GO` `CC`,
  `IF <= GO` `CE`, each followed by a one-byte distance.
- `AND`, `OR`, `XOR` on stored Booleans are the integer instructions on whole words
  (`W1 AND g`). `NOT` on a Boolean is `BI1 INV` (`FE 10`) - not the word `INV` used for integers.
- `TRUE =: f` is `W SET1 f`, `FALSE =: f` is `W STZ f`.
- `a < b AND c < d` stored into a variable is NOT short-circuit: both relations are made into
  temporaries and combined with `W1 AND` (line 23). The same holds for `OR` (line 24).
- Inside `IF` the same expression IS compiled as jumps: `AND` jumps out on the first false part
  (line 26), `OR` jumps into the body on the first true part (line 27). No temporary is used.
- `IF f THEN` is `W TEST f`, `IF = GO`; `IF NOT f` is `W TEST f`, `IF >< GO`.
- `IF f = g` is `W1 COMP g` (`34`) with f in W1: when one side is in a register the register
  compare is used in place of `COMP2`.
- Relations on enumerations use the UNSIGNED jumps: `IF e1 > red` is `W TEST e1`, `IF <<= GO`
  (`DA`) (GEN31, 7.6). The CASE range check uses `IF >> GO` (`D4`) (6.3).

## 6. Control flow

### 6.1 IF, ELSIF, ELSE

Probe `GEN15`.

```text
   6  IF a = 1 THEN
        P   15B: W COMP2 #DCLC+37777777764B,1B        | 2E C4 <D:2264B> 01
        P   24B: IF >< GO 11B                         | C6 09
   7  2 =: b
        P   26B: W MOVE 2B,#DCLC+37777777770B         | 1A 02 C4 <D:2270B>
   8  ENDIF
   9  IF a = 1 THEN
        P   35B: W COMP2 #DCLC+37777777764B,1B        | 2E C4 <D:2264B> 01
        P   44B: IF >< GO 13B                         | C6 0B
  10  2 =: b
        P   46B: W MOVE 2B,#DCLC+37777777770B         | 1A 02 C4 <D:2270B>
        P   55B: GO 11B                               | C0 09
  11  ELSE
  12  3 =: b
        P   57B: W MOVE 3B,#DCLC+37777777770B         | 1A 03 C4 <D:2270B>
  13  ENDIF
  14  IF a = 1 THEN
        P   66B: W COMP2 #DCLC+37777777764B,1B        | 2E C4 <D:2264B> 01
        P   75B: IF >< GO 13B                         | C6 0B
  15  2 =: b
        P   77B: W MOVE 2B,#DCLC+37777777770B         | 1A 02 C4 <D:2270B>
        P  106B: GO 55B                               | C0 2D
  16  ELSIF a = 2 THEN
        P  110B: W COMP2 #DCLC+37777777764B,2B        | 2E C4 <D:2264B> 02
        P  117B: IF >< GO 13B                         | C6 0B
  17  3 =: b
        P  121B: W MOVE 3B,#DCLC+37777777770B         | 1A 03 C4 <D:2270B>
        P  130B: GO 33B                               | C0 1B
  18  ELSIF a = 3 THEN
        P  132B: W COMP2 #DCLC+37777777764B,3B        | 2E C4 <D:2264B> 03
        P  141B: IF >< GO 13B                         | C6 0B
  19  4 =: b
        P  143B: W MOVE 4B,#DCLC+37777777770B         | 1A 04 C4 <D:2270B>
        P  152B: GO 11B                               | C0 09
  20  ELSE
  21  5 =: b
        P  154B: W MOVE 5B,#DCLC+37777777770B         | 1A 05 C4 <D:2270B>
  22  ENDIF
  23  IF a = 1 THEN
        P  163B: W COMP2 #DCLC+37777777764B,1B        | 2E C4 <D:2264B> 01
        P  172B: IF >< GO 33B                         | C6 1B
  24  IF b = 2 THEN
        P  174B: W COMP2 #DCLC+37777777770B,2B        | 2E C4 <D:2270B> 02
        P  203B: IF >< GO 13B                         | C6 0B
  25  3 =: c
        P  205B: W MOVE 3B,#DCLC+37777777774B         | 1A 03 C4 <D:2274B>
        P  214B: GO 11B                               | C0 09
  26  ELSE
  27  4 =: c
        P  216B: W MOVE 4B,#DCLC+37777777774B         | 1A 04 C4 <D:2274B>
  28  ENDIF
  29  ENDIF
  30  7 =: c
        P  225B: W MOVE 7B,#DCLC+37777777774B         | 1A 07 C4 <D:2274B>
```

Pattern:

- `IF cond THEN`: the compare, then a jump with the OPPOSITE condition to the next part (the
  `ELSIF`, the `ELSE`, or the end).
- The end of every group that is followed by `ELSIF` or `ELSE` is `GO end-of-the-whole-IF`
  (`C0` + distance).
- `ELSIF` is compiled exactly like a new `IF` at that place. `ENDIF` emits nothing.
- `IF a = 1` is `W COMP2 a,1B` - compare of memory with a constant, no register.

### 6.2 Short and long jumps

Probe `GEN27`: the same statements with 20 stores in each group, so the distances no longer fit
in one byte.

```text
   6  IF a = 1 THEN
        P    0B: INIT #DCLC+37'777775504B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
        P   15B: W COMP2 #DCLC+37777777770B,1B        | 2E C4 <D:2264B> 01
        P   24B: IF >< GO 1B                          | C7 00 92
   7  2 =: b
        P   27B: W MOVE 2B,#DCLC+37777777774B         | 1A 02 C4 <D:2270B>
```

```text
  26  21 =: b
        P  234B: W MOVE 25B,#DCLC+37777777774B        | 1A 15 C4 <D:2270B>
        P  243B: GO 1B                                | C1 00 A2
  27  ELSE
  28  31 =: b
        P  246B: W MOVE 37B,#DCLC+37777777774B        | 1A 1F C4 <D:2270B>
```

```text
  70  21 =: b
        P  720B: W MOVE 25B,#DCLC+37777777774B        | 1A 15 C4 <D:2270B>
  71  WHILE a < 9
        P  727B: W COMP2 #DCLC+37777777770B,11B       | 2E C4 <D:2264B> 09
        P  736B: IF >= GO 5B                          | CC 05
        P  740B: GO -233B                             | C1 FF 65
  72  ENDDO
  73  FOR a IN 1:10 DO
        P  743B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2264B>
  74  2 =: b
        P  751B: W MOVE 2B,#DCLC+37777777774B         | 1A 02 C4 <D:2270B>
```

```text
  93  21 =: b
        P 1156B: W MOVE 25B,#DCLC+37777777774B        | 1A 15 C4 <D:2270B>
  94  ENDFOR
        P 1165B: W LOOPI #DCLC+37777777770B,12B,-214B | E1 C4 <D:2264B> 0A FF 74
```

Pattern:

- Every jump has a form with a one-byte distance and a form with a two-byte distance; the opcode
  of the two-byte form is the one-byte opcode plus 1 (`IF >< GO`: `C6` / `C7`; `GO`: `C0` / `C1`)
  - except `W LOOPI`, where it is `BF` / `E1`.
- The compiler picks the short form by a rule of its own, measured with the probes JMP01 to
  JMP05: forward up to a distance of 126, backward down to -127, each jump decided while the
  jumps behind it are still long (`byte-differences.md` section 8 has the method and where it is
  in the real compiler). Seen long here: +146 (`C7 00 92`), +162 (`C1 00 A2`), -155
  (`C1 FF 65`), -140 (`E1 .. FF 74`).
- A forward jump has its final SIZE when it is written. Its distance is written as 1 and
  corrected by a patch group later (`FMO`, `ADI` with two bytes) when the jump is long.
- For the two-byte forms the listing text shows a wrong distance (`IF >< GO 1B`, `GO 1B`); the
  bytes are right.

### 6.3 CASE

Probe `GEN16`. `c` is an enumeration of four values, `r` is `INTEGER RANGE (0:7)`.

```text
   9  CASE c
        P   15B: W1 := #DCLC+37777777773B             | 0C C4 <D:2274B>
        P   23B: JUMPG #DCLC+37777775477B(W1)         | B4 E0 <D:2304B>
  10  INCASE red
  11  1 =: b
        P   31B: W SET1 #DCLC+37777777767B            | 4D C4 <D:2270B>
        P   37B: GO 22B                               | C0 12
  12  INCASE green, blue
  13  2 =: b
        P   41B: W MOVE 2B,#DCLC+37777777767B         | 1A 02 C4 <D:2270B>
        P   50B: GO 11B                               | C0 09
  14  ELSE
  15  3 =: b
        P   52B: W MOVE 3B,#DCLC+37777777767B         | 1A 03 C4 <D:2270B>
  16  ENDCASE
  17  CASE r
        P   61B: BY COMP2 #DCLC+37777777777B,#DCLC+37777775477B | 2D C4 <D:2300B> C4 <D:2324B>
        P   74B: IF >> GO 50B                         | D4 28
        P   76B: BY1 := #DCLC+37777777777B            | 04 C4 <D:2300B>
        P  104B: JUMPG #DCLC+37777775477B(W1)         | B4 E0 <D:2330B>
  18  INCASE 0
  19  1 =: b
        P  112B: W SET1 #DCLC+37777777767B            | 4D C4 <D:2270B>
        P  120B: GO 33B                               | C0 1B
  20  INCASE 2:4
  21  2 =: b
        P  122B: W MOVE 2B,#DCLC+37777777767B         | 1A 02 C4 <D:2270B>
        P  131B: GO 22B                               | C0 12
  22  INCASE 7
  23  3 =: b
        P  133B: W MOVE 3B,#DCLC+37777777767B         | 1A 03 C4 <D:2270B>
        P  142B: GO 11B                               | C0 09
  24  ELSE
  25  4 =: b
        P  144B: W MOVE 4B,#DCLC+37777777767B         | 1A 04 C4 <D:2270B>
  26  ENDCASE
  27  CASE c
        P  153B: W1 := #DCLC+37777777773B             | 0C C4 <D:2274B>
        P  161B: JUMPG #DCLC+37777775477B(W1)         | B4 E0 <D:2370B>
  28  INCASE red
  29  1 =: b
        P  167B: W SET1 #DCLC+37777777767B            | 4D C4 <D:2270B>
        P  175B: GO 35B                               | C0 1D
  30  INCASE green
  31  2 =: b
        P  177B: W MOVE 2B,#DCLC+37777777767B         | 1A 02 C4 <D:2270B>
        P  206B: GO 24B                               | C0 14
  32  INCASE blue
  33  3 =: b
        P  210B: W MOVE 3B,#DCLC+37777777767B         | 1A 03 C4 <D:2270B>
        P  217B: GO 13B                               | C0 0B
  34  INCASE pink
  35  4 =: b
        P  221B: W MOVE 4B,#DCLC+37777777767B         | 1A 04 C4 <D:2270B>
        P  230B: GO 2B                                | C0 02
  36  ENDCASE
  37  9 =: a
        P  232B: W MOVE 11B,#DCLC+37777777763B        | 1A 09 C4 <D:2264B>
  38  ENDROUTINE
        P  241B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
        D 2301B: DATA 0B                              | 00 00 00
        D 2304B: DATA #PCLC+37777777562B              | <P:31B>
        D 2310B: DATA #PCLC+37777777572B              | <P:41B>
        D 2314B: DATA #PCLC+37777777572B              | <P:41B>
        D 2320B: DATA #PCLC+37777777603B              | <P:52B>
        D 2324B: DATA 7B                              | 07
        D 2325B: DATA 0B                              | 00 00 00
        D 2330B: DATA #PCLC+37777777643B              | <P:112B>
        D 2334B: DATA #PCLC+37777777675B              | <P:144B>
        D 2340B: DATA #PCLC+37777777653B              | <P:122B>
        D 2344B: DATA #PCLC+37777777653B              | <P:122B>
        D 2350B: DATA #PCLC+37777777653B              | <P:122B>
        D 2354B: DATA #PCLC+37777777675B              | <P:144B>
        D 2360B: DATA #PCLC+37777777675B              | <P:144B>
        D 2364B: DATA #PCLC+37777777664B              | <P:133B>
        D 2370B: DATA #PCLC+37777777720B              | <P:167B>
        D 2374B: DATA #PCLC+37777777730B              | <P:177B>
        D 2400B: DATA #PCLC+37777777741B              | <P:210B>
        D 2404B: DATA #PCLC+37777777752B              | <P:221B>
```

Pattern:

- `CASE` on an enumeration: `W1 := value`, `JUMPG table(W1)` (`B4 E0` + table address): a jump
  through a table of code addresses, one word per possible value, indexed by the value. No range
  check is emitted.
- `CASE` on an integer range: first `BY COMP2 value,limit` and `IF >> GO else-part`, where the
  limit (7) is a byte the compiler puts in the data area in front of the table; then
  `BY1 := value`, `JUMPG table(W1)`.
- The table lies in the data area after the routine's code. Values not named by any `INCASE`
  point at the `ELSE` group.
- Every `INCASE` group ends with `GO end`, also the last one when no `ELSE` follows (`GO 2B`, a
  jump to the next instruction).

### 6.4 DO, WHILE, EXITWHILE, ENDDO

Probe `GEN17`.

```text
   6  DO
   7  ++ a
        P   15B: W INCR #DCLC+37777777770B            | 4F C4 <D:2264B>
   8  WHILE a < 10
        P   23B: W COMP2 #DCLC+37777777770B,12B       | 2E C4 <D:2264B> 0A
        P   32B: IF >= GO 12B                         | CC 0A
   9  ++ b
        P   34B: W INCR #DCLC+37777777774B            | 4F C4 <D:2270B>
        P   42B: GO -25B                              | C0 EB
  10  ENDDO
  11  DO
  12  WHILE a > 0
        P   44B: W TEST #DCLC+37777777770B            | 44 C4 <D:2264B>
        P   52B: IF <= GO 12B                         | CE 0A
  13  -- a
        P   54B: W DECR #DCLC+37777777770B            | 51 C4 <D:2264B>
        P   62B: GO -16B                              | C0 F2
  14  ENDDO
  15  DO
  16  ++ a
        P   64B: W INCR #DCLC+37777777770B            | 4F C4 <D:2264B>
  17  WHILE a < 5
        P   72B: W COMP2 #DCLC+37777777770B,5B        | 2E C4 <D:2264B> 05
        P  101B: IF >= GO 23B                         | CC 13
  18  ++ b
        P  103B: W INCR #DCLC+37777777774B            | 4F C4 <D:2270B>
  19  WHILE b < 7
        P  111B: W COMP2 #DCLC+37777777774B,7B        | 2E C4 <D:2270B> 07
        P  120B: IF >= GO 4B                          | CC 04
        P  122B: GO -36B                              | C0 E2
  20  EXITWHILE
  21  99 =: b
        P  124B: W MOVE 143B,#DCLC+37777777774B       | 1A CD 63 C4 <D:2270B>
  22  ENDDO
  23  DO
  24  ++ a
        P  134B: W INCR #DCLC+37777777770B            | 4F C4 <D:2264B>
  25  IF a > 3 THEN
        P  142B: W COMP2 #DCLC+37777777770B,3B        | 2E C4 <D:2264B> 03
        P  151B: IF <= GO 4B                          | CE 04
        P  153B: GO 4B                                | C0 04
  26  WHILE FALSE
  27  ENDIF
        P  155B: GO -21B                              | C0 EF
  28  ENDDO
  29  7 =: a
        P  157B: W MOVE 7B,#DCLC+37777777770B         | 1A 07 C4 <D:2264B>
```

Pattern:

- `DO` emits nothing. `ENDDO` is `GO` back to the first instruction of the body.
- `WHILE cond` is the compare and a jump with the opposite condition to the loop exit.
- With `EXITWHILE`: the back jump is emitted BEFORE the EXITWHILE group, and the WHILE exits
  jump to that group. A `WHILE` that is the last statement before `EXITWHILE` jumps over the back
  jump only (`IF >= GO 4B`, then `GO -36B`).
- `WHILE FALSE` is a plain `GO` to the exit (line 26). The `IF` around it is compiled as usual,
  so there is a jump over a jump.

### 6.5 FOR

Probe `GEN18`. `i`, `n`, `s` global INTEGER, `arr(1:5)`.

```text
   7  FOR i IN 1:10 DO
        P   15B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
   8  s + i =: s
        P   23B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
   9  ENDFOR
        P   36B: W LOOPI #DCLC+37777777740B,12B,-13B  | BF C4 <D:2264B> 0A F5
  10  FOR i IN 1:n DO
        P   46B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
        P   54B: W COMP2 #DCLC+37777777740B,#DCLC+37777777744B | 2E C4 <D:2264B> C4 <D:2270B>
        P   67B: IF >  GO 31B                         | C8 19
  11  s + i =: s
        P   71B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  12  ENDFOR
        P  104B: W LOOPI #DCLC+37777777740B,#DCLC+37777777744B,-13B | BF C4 <D:2264B> C4 <D:2270B> F5
  13  FOR i IN n:n+3 DO
        P  120B: W MOVE #DCLC+37777777744B,#DCLC+37777777740B | 1A C4 <D:2270B> C4 <D:2264B>
        P  133B: W1 := #DCLC+37777777744B             | 0C C4 <D:2270B>
        P  141B: W1 + 3B                              | 54 03
        P  143B: W1 =: B.24B:S                        | 20 45
        P  145B: W COMP2 #DCLC+37777777740B,W1        | 2E C4 <D:2264B> D0
        P  154B: IF >  GO 25B                         | C8 15
  14  s + i =: s
        P  156B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  15  ENDFOR
        P  171B: W LOOPI #DCLC+37777777740B,B.24B:S,-13B | BF C4 <D:2264B> 45 F5
  16  FOR i IN REVERSE 1:10 DO
        P  201B: BY WCONV 12B,#DCLC+37777777740B      | FD 4B 0A C4 <D:2264B>
  17  s + i =: s
        P  211B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  18  ENDFOR
        P  224B: W LOOPD #DCLC+37777777740B,1B,-13B   | FD 25 C4 <D:2264B> 01 F5
  19  FOR i IN REVERSE 1:n DO
        P  235B: W MOVE #DCLC+37777777744B,#DCLC+37777777740B | 1A C4 <D:2270B> C4 <D:2264B>
        P  250B: W COMP2 #DCLC+37777777740B,1B        | 2E C4 <D:2264B> 01
        P  257B: IF <  GO 26B                         | CA 16
  20  s + i =: s
        P  261B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  21  ENDFOR
        P  274B: W LOOPD #DCLC+37777777740B,1B,-13B   | FD 25 C4 <D:2264B> 01 F5
  22  FOR i IN 1,5,15 DO
        P  305B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
        P  313B: CALL #PCLC+37'777777464B,0B          | C3 <P:357B> 00
        P  321B: BY WCONV 5B,#DCLC+37777777740B       | FD 4B 05 C4 <D:2264B>
        P  331B: CALL #PCLC+37'777777446B,0B          | C3 <P:357B> 00
        P  337B: BY WCONV 17B,#DCLC+37777777740B      | FD 4B 0F C4 <D:2264B>
        P  347B: CALL #PCLC+37'777777430B,0B          | C3 <P:357B> 00
        P  355B: GO 23B                               | C0 13
        P  357B: ENTD                                 | 9C
        P  360B: L =: B.30B:S                         | FD C0 46
  23  s + i =: s
        P  363B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  24  ENDFOR
        P  376B: JUMPG B.30B:S                        | B4 46
  25  FOR i IN 1:3,7,n DO
        P  400B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
        P  406B: CALL #PCLC+37'777777371B,0B          | C3 <P:465B> 00
        P  414B: W LOOPI #DCLC+37777777740B,3B,-6B    | BF C4 <D:2264B> 03 FA
        P  424B: BY WCONV 7B,#DCLC+37777777740B       | FD 4B 07 C4 <D:2264B>
        P  434B: CALL #PCLC+37'777777343B,0B          | C3 <P:465B> 00
        P  442B: W MOVE #DCLC+37777777744B,#DCLC+37777777740B | 1A C4 <D:2270B> C4 <D:2264B>
        P  455B: CALL #PCLC+37'777777322B,0B          | C3 <P:465B> 00
        P  463B: GO 23B                               | C0 13
        P  465B: ENTD                                 | 9C
        P  466B: L =: B.34B:S                         | FD C0 47
  26  s + i =: s
        P  471B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  27  ENDFOR
        P  504B: JUMPG B.34B:S                        | B4 47
  28  FOR i IN arr DO
        P  506B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
  29  s + arr(i) =: s
        P  514B: W1 := #DCLC+37777777750B             | 0C C4 <D:2274B>
        P  522B: W2 := #DCLC+37777777740B             | 0D C4 <D:2264B>
        P  530B: W1 + #DCLC+37777777750B(W2)          | 54 E1 <D:2274B>
        P  536B: W1 =: #DCLC+37777777750B             | 20 C4 <D:2274B>
  30  ENDFOR
        P  544B: W LOOPI #DCLC+37777777740B,5B,-30B   | BF C4 <D:2264B> 05 E8
  31  FOR i IN 1:10 DO
        P  554B: W SET1 #DCLC+37777777740B            | 4D C4 <D:2264B>
  32  s + i =: s
        P  562B: W ADD2 #DCLC+37777777750B,#DCLC+37777777740B | 53 C4 <D:2274B> C4 <D:2264B>
  33  WHILE s < 20
        P  575B: W COMP2 #DCLC+37777777750B,24B       | 2E C4 <D:2274B> 14
        P  604B: IF >= GO 22B                         | CC 12
  34  EXITFOR
        P  606B: W LOOPI #DCLC+37777777740B,12B,-24B  | BF C4 <D:2264B> 0A EC
  35  1 =: n
        P  616B: W SET1 #DCLC+37777777744B            | 4D C4 <D:2270B>
        P  624B: GO 11B                               | C0 09
  36  EXITWHILE
  37  2 =: n
        P  626B: W MOVE 2B,#DCLC+37777777744B         | 1A 02 C4 <D:2270B>
  38  ENDFOR
  39  7 =: s
        P  635B: W MOVE 7B,#DCLC+37777777750B         | 1A 07 C4 <D:2274B>
```

Pattern:

- `FOR i IN 1:10`: start value stored into the control variable (`W SET1 i`), body,
  `W LOOPI i,limit,distance` (`BF`): one instruction that steps the variable and jumps back to
  the body. Constant bounds: no test before the loop.
- A bound that is a variable: the start is stored, then `W COMP2 i,n` and `IF > GO past the loop`
  before the body; `LOOPI` names the variable as its limit.
- A bound that is an expression is worked out once into a temporary (`W1 =: B.24B:S`) and the
  temporary is the limit of `LOOPI`.
- `REVERSE`: the variable starts at the upper bound, the test before the loop is `IF < GO`, and
  the loop instruction is `W LOOPD i,low,distance` (`FD 25`).
- A start constant other than 0 and 1 is stored with `BY WCONV c,i` (`FD 4B`), not with
  `W MOVE` (lines 16, 22, 25).
- A list of single values (`1,5,15`): the body is compiled ONCE as a local subroutine
  (`ENTD`, `L =: B.x`, body, `JUMPG B.x`). For each value the variable is set and the body is
  called (`CALL body,0B`, no `IF K RET`); after the last one `GO` jumps over the body.
  A range inside such a list is `set start`, `CALL body`, `W LOOPI i,limit,back-to-the-CALL`.
- `FOR i IN arr`: the bounds of the array are used as constants (`W SET1 i` ... `LOOPI i,5B`).
- `EXITFOR` group: emitted after the `LOOPI`, ends with `GO` over the `EXITWHILE` group.
  A `WHILE` in the body jumps to the `EXITWHILE` group.

Probe `GEN32`: an INTEGER2 control variable and local control variables.

```text
   5  ROUTINE VOID,VOID (INTEGER) : lp(n)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 24
   6  INTEGER : i, j, t
   7  FOR i IN 1:n DO
        P    6B: W SET1 B.30B:S                       | 4D 46
        P   10B: W COMP2 B.30B:S,B.24B:S              | 2E 46 45
        P   13B: IF >  GO 24B                         | C8 14
   8  FOR j IN 1:3 DO
        P   15B: W SET1 B.34B:S                       | 4D 47
   9  t + i * j =: t
        P   17B: W1 := B.30B:S                        | 0C 46
        P   21B: W1 * B.34B:S                         | 6C 47
        P   23B: W1 + B.40B:S                         | 54 48
        P   25B: W1 =: B.40B:S                        | 20 48
  10  ENDFOR
        P   27B: W LOOPI B.34B:S,3B,-10B              | BF 47 03 F8
  11  ENDFOR
        P   33B: W LOOPI B.30B:S,B.24B:S,-16B         | BF 46 45 F2
  12  t =: s
        P   37B: W MOVE B.40B:S,#DCLC+37777777772B    | 1A 48 C4 <D:2264B>
  13  ENDROUTINE
        P   46B: RET                                  | 80
  14  PROGRAM : main
        P   47B: INIT #DCLC+37'777775506B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
  15  INISTACK stack
  16  FOR h IN 1:10 DO
        P   64B: H SET1 #DCLC+37777777776B            | FC 88 C4 <D:2270B>
  17  s + h =: s
        P   73B: H WCONV #DCLC+37777777776B,W1        | FD 50 C4 <D:2270B> D0
        P  103B: W1 + #DCLC+37777777772B              | 54 C4 <D:2264B>
        P  111B: W1 =: #DCLC+37777777772B             | 20 C4 <D:2264B>
  18  ENDFOR
        P  117B: H LOOPI #DCLC+37777777776B,12B,-24B  | FC DF C4 <D:2270B> 0A EC
```

- The loop instruction has the size of the control variable: `H SET1`, `H LOOPI` (`FC DF`).
- Local control variables are frame slots: `W LOOPI B.34B:S,3B,-10B` is four bytes.

### 6.6 GO, labels, ASSERT

Probe `GEN19`.

```text
   6  INISTACK stack
   7  top : ++ a
        P   15B: W INCR #DCLC+37777777770B            | 4F C4 <D:2264B>
   8  IF a < 5 THEN GO top ENDIF
        P   23B: W COMP2 #DCLC+37777777770B,5B        | 2E C4 <D:2264B> 05
        P   32B: IF >= GO 4B                          | CC 04
        P   34B: GO -17B                              | C0 F1
   9  IF a > 9 THEN GO out ENDIF
        P   36B: W COMP2 #DCLC+37777777770B,11B       | 2E C4 <D:2264B> 09
        P   45B: IF <= GO 4B                          | CE 04
        P   47B: GO 11B                               | C0 09
  10  2 =: b
        P   51B: W MOVE 2B,#DCLC+37777777774B         | 1A 02 C4 <D:2270B>
  11  out : 3 =: b
        P   60B: W MOVE 3B,#DCLC+37777777774B         | 1A 03 C4 <D:2270B>
  12  ASSERT a < 100
        P   67B: W COMP2 #DCLC+37777777770B,144B      | 2E C4 <D:2264B> CD 64
        P   77B: IF <  GO 10B                         | CA 08
        P  101B: CALL #FATA,0B                        | C3 <REF #FATA> 00
  13  ASSERT a < 100 AND b > 0
        P  107B: W COMP2 #DCLC+37777777770B,144B      | 2E C4 <D:2264B> CD 64
        P  117B: IF >= GO 12B                         | CC 0A
        P  121B: W TEST #DCLC+37777777774B            | 44 C4 <D:2270B>
        P  127B: IF >  GO 10B                         | C8 08
        P  131B: CALL #FATA,0B                        | C3 <REF #FATA> 00
  14  4 =: b
        P  137B: W MOVE 4B,#DCLC+37777777774B         | 1A 04 C4 <D:2270B>
```

Pattern:

- A label emits nothing. `GO label` is `GO distance` (`C0`).
- `IF cond THEN GO label ENDIF` is not joined into one jump: `IF opposite GO 4B` over a `GO`.
- `ASSERT cond`: the condition is compiled as in an `IF`, jumping over `CALL #FATA,0B` when it
  holds. No `IF K RET` follows that call. With an `ON ASSERTFALSE` handler in the routine the
  call goes to the handler instead (6.7, line 26).

### 6.7 ON ... ENDON handlers

Probe `GEN20`. Program output: `1 7 3 9 5`.

```text
   4  ROUTINE VOID,VOID (INTEGER) : fail(p)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 18
   5  IF p = 0 THEN RETURN ENDIF
        P    6B: W TEST B.24B:S                       | 44 45
        P   10B: IF >< GO 3B                          | C6 03
        P   12B: RET                                  | 80
   6  p ERRETURN
        P   13B: W1 := B.24B:S                        | 0C 45
        P   15B: RETK                                 | 81
   7  ENDROUTINE
   8  ROUTINE VOID,VOID : mid
        P   16B: ENTS +0B                             | B8 CF 00 00 00 18
   9  ON ROUTINEERROR DO
        P   24B: GO 22B                               | C0 12
        P   26B: ENTD                                 | 9C
        P   27B: L =: B.24B:S                         | FD C0 45
        P   32B: W1 =: B.14B:S                        | 20 43
  10  ERRCODE =: b
        P   34B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2270B>
  11  ENDON
        P   42B: CLRK; JUMPG B.24B:S                  | FE 03 B4 45
  12  fail(0)
        P   46B: R := B.10B:S                         | 18 42
        P   50B: W STZ R.24B:S                        | 4A 85
        P   52B: CALL #PCLC+37'777777725B,0B          | C3 <P:0B> 00
        P   60B: IF -K GO 10B; CALL #PCLC+37'777777743B,0B | D2 08 C3 <P:26B> 00
  13  fail(7)
        P   70B: R := B.10B:S                         | 18 42
        P   72B: W MOVE 7B,R.24B:S                    | 1A 07 85
        P   75B: CALL #PCLC+37'777777702B,0B          | C3 <P:0B> 00
        P  103B: IF -K GO 10B; CALL #PCLC+37'777777720B,0B | D2 08 C3 <P:26B> 00
  14  1 =: a
        P  113B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2264B>
  15  ENDROUTINE
        P  121B: RET                                  | 80
  16  ROUTINE VOID,VOID : mid2
        P  122B: ENTS +0B                             | B8 CF 00 00 00 1C
  17  LABEL : out
  18  ON ROUTINEERROR DO
        P  130B: GO 24B                               | C0 14
        P  132B: ENTD                                 | 9C
        P  133B: L =: B.24B:S                         | FD C0 45
        P  136B: W1 =: B.14B:S                        | 20 43
  19  ERRCODE =: b
        P  140B: W1 =: #DCLC+37777777774B             | 20 C4 <D:2270B>
  20  GO out
        P  146B: GO 103B                              | C0 43
  21  ENDON
        P  150B: CLRK; JUMPG B.24B:S                  | FE 03 B4 45
        P  154B: GO 23B                               | C0 13
  22  ON ASSERTFALSE DO
        P  156B: ENTD                                 | 9C
        P  157B: L =: B.30B:S                         | FD C0 46
        P  162B: W1 =: B.14B:S                        | 20 43
  23  5 =: a
        P  164B: W MOVE 5B,#DCLC+37777777770B         | 1A 05 C4 <D:2264B>
  24  ENDON
        P  173B: CLRK; JUMPG B.30B:S                  | FE 03 B4 46
  25  fail(9)
        P  177B: R := B.10B:S                         | 18 42
        P  201B: W MOVE 11B,R.24B:S                   | 1A 09 85
        P  204B: CALL #PCLC+37'777777573B,0B          | C3 <P:0B> 00
        P  212B: IF -K GO 10B; CALL #PCLC+37'777777715B,0B | D2 08 C3 <P:132B> 00
  26  ASSERT a = 77
        P  222B: W COMP2 #DCLC+37777777770B,115B      | 2E C4 <D:2264B> CD 4D
        P  232B: IF =  GO 10B                         | C4 08
        P  234B: CALL #PCLC+37'777777721B,0B          | C3 <P:156B> 00
  27  2 =: a
        P  242B: W MOVE 2B,#DCLC+37777777770B         | 1A 02 C4 <D:2264B>
  28  out : 3 =: a
        P  251B: W MOVE 3B,#DCLC+37777777770B         | 1A 03 C4 <D:2264B>
  29  ENDROUTINE
        P  260B: RET                                  | 80
  30  ROUTINE VOID,VOID : mid3
        P  261B: ENTS +0B                             | B8 CF 00 00 00 18
  31  ON ROUTINEERROR DO
        P  267B: GO 17B                               | C0 0F
        P  271B: ENTD                                 | 9C
        P  272B: L =: B.24B:S                         | FD C0 45
        P  275B: W1 =: B.14B:S                        | 20 43
  32  ERRCODE + 1 ERRETURN
        P  277B: W1 + 1B                              | 54 01
        P  301B: RETK                                 | 81
  33  ENDON
        P  302B: CLRK; JUMPG B.24B:S                  | FE 03 B4 45
  34  fail(4)
        P  306B: R := B.10B:S                         | 18 42
        P  310B: W MOVE 4B,R.24B:S                    | 1A 04 85
        P  313B: CALL #PCLC+37'777777464B,0B          | C3 <P:0B> 00
        P  321B: IF -K GO 10B; CALL #PCLC+37'777777745B,0B | D2 08 C3 <P:271B> 00
  35  ENDROUTINE
        P  331B: RET                                  | 80
  36  PROGRAM : main
        P  332B: INIT #DCLC+37'777775504B,+0B,2264B   | DC <D:0B> CF 00 00 00 18 CE 04 B4
  37  INISTACK stack
  38  ON ROUTINEERROR DO
        P  347B: GO 22B                               | C0 12
        P  351B: ENTD                                 | 9C
        P  352B: L =: B.24B:S                         | FD C0 45
        P  355B: W1 =: B.14B:S                        | 20 43
  39  ERRCODE =: a
        P  357B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2264B>
  40  ENDON
        P  365B: CLRK; JUMPG B.24B:S                  | FE 03 B4 45
  41  mid
        P  371B: CALL #PCLC+37'777777424B,0B          | C3 <P:16B> 00
        P  377B: IF -K GO 10B; CALL #PCLC+37'777777747B,0B | D2 08 C3 <P:351B> 00
```

Pattern:

- A handler is compiled in line as a local subroutine: `GO` over it, then `ENTD`,
  `L =: B.x` (return address into a frame slot), `W1 =: B.14B:S` (the error value from W1 into
  the ERRCODE slot of this frame), the body, and for `ENDON`: `CLRK; JUMPG B.x`.
- While a `ROUTINEERROR` handler is in force, every call is followed by
  `IF -K GO 10B` and `CALL handler,0B` (`D2 08`, `C3` + address + `00`) in place of `IF K RET`.
  That goes for library calls too (the `OUTPUT` calls in the main program).
- `ERRCODE` read at the start of the handler is W1 itself (`W1 =: b`).
- `GO` out of a handler is a plain `GO`. `expr ERRETURN` inside a handler is the value into W1
  and `RETK`.
- `ON ASSERTFALSE`: the failing `ASSERT` calls the handler (`CALL handler,0B`) in place of
  `#FATA`.
- Each handler has its own slot for L after the locals (`mid2`: 24B and 30B, `ENTS +34B`).

`ON OVERFLOW` and the other trap conditions: `docs/measurements/nd500-traps-2026-10-11.md`.

## 7. Arrays, BYTES, records, pointers

### 7.1 Array elements

Probe `GEN21`. `ia(1:5)`, `iz(0:4)` INTEGER; `ha(0:4)` INTEGER2; `ba(0:4)` INTEGER1;
`m(0:2,0:3)`, `m1(1:3,1:4)` INTEGER; `s(0:9)`, `t(0:2)` BYTES.

```text
  14  ia(3) =: x
        P   15B: W1 := 3B                             | 0C 03
        P   17B: W MOVE #DCLC+37777777502B(W1),#DCLC+37777777502B | 1A E0 <D:2274B> C4 <D:2274B>
  15  ia(i) =: x
        P   32B: W2 := #DCLC+37777777472B             | 0D C4 <D:2264B>
        P   40B: W MOVE #DCLC+37777777502B(W2),#DCLC+37777777502B | 1A E1 <D:2274B> C4 <D:2274B>
  16  5 =: ia(i)
        P   53B: W MOVE 5B,#DCLC+37777777502B(W2)     | 1A 05 E1 <D:2274B>
  17  iz(2) =: x
        P   62B: W3 := 2B                             | 0E 02
        P   64B: W MOVE #DCLC+37777777556B(W3),#DCLC+37777777502B | 1A E2 <D:2350B> C4 <D:2274B>
  18  iz(i) =: x
        P   77B: W MOVE #DCLC+37777777556B(W2),#DCLC+37777777502B | 1A E1 <D:2350B> C4 <D:2274B>
  19  ha(i) =: x
        P  112B: H WCONV #DCLC+37777777602B(W2),W4    | FD 50 E1 <D:2374B> D3
        P  122B: W4 =: #DCLC+37777777502B             | 23 C4 <D:2274B>
  20  7 =: ha(i)
        P  130B: H MOVE 7B,#DCLC+37777777602B(W2)     | FC 14 07 E1 <D:2374B>
  21  ba(i) =: x
        P  140B: BY WCONV #DCLC+37777777614B(W2),W1   | FD 4B E1 <D:2406B> D0
        P  150B: W1 =: #DCLC+37777777502B             | 20 C4 <D:2274B>
  22  7 =: ba(i)
        P  156B: BY MOVE 7B,#DCLC+37777777614B(W2)    | 19 07 E1 <D:2406B>
  23  m(1,2) =: x
        P  165B: W1 := 6B                             | 0C 06
        P  167B: W MOVE #DCLC+37777777622B(W1),#DCLC+37777777502B | 1A E0 <D:2414B> C4 <D:2274B>
  24  m(i,j) =: x
        P  202B: W2 * 4B                              | 6D 04
        P  204B: W2 + #DCLC+37777777476B              | 55 C4 <D:2270B>
        P  212B: W MOVE #DCLC+37777777622B(W2),#DCLC+37777777502B | 1A E1 <D:2414B> C4 <D:2274B>
  25  5 =: m(i,j)
        P  225B: W4 := #DCLC+37777777472B             | 0F C4 <D:2264B>
        P  233B: W4 * 4B                              | 6F 04
        P  235B: W4 + #DCLC+37777777476B              | 57 C4 <D:2270B>
        P  243B: W MOVE 5B,#DCLC+37777777622B(W4)     | 1A 05 E3 <D:2414B>
  26  m1(i,j) =: x
        P  252B: W3 := #DCLC+37777777472B             | 0E C4 <D:2264B>
        P  260B: W3 * 4B                              | 6E 04
        P  262B: W3 + #DCLC+37777777476B              | 56 C4 <D:2270B>
        P  270B: W MOVE #DCLC+37777777656B(W3),#DCLC+37777777502B | 1A E2 <D:2450B> C4 <D:2274B>
  27  ia(i+1) =: x
        P  303B: W1 := #DCLC+37777777472B             | 0C C4 <D:2264B>
        P  311B: W1 + 1B                              | 54 01
        P  313B: W MOVE #DCLC+37777777502B(W1),#DCLC+37777777502B | 1A E0 <D:2274B> C4 <D:2274B>
  28  ia(ia(i)) =: x
        P  326B: W3 := #DCLC+37777777472B             | 0E C4 <D:2264B>
        P  334B: W4 := #DCLC+37777777502B(W3)         | 0F E2 <D:2274B>
        P  342B: W2 := #DCLC+37777777502B(W4)         | 0D E3 <D:2274B>
        P  350B: W2 =: #DCLC+37777777502B             | 21 C4 <D:2274B>
  29  s(3) =: ch
        P  356B: W1 := 3B                             | 0C 03
        P  360B: BY MOVE #DCLC+37777777762B(W1),#DCLC+37777777777B | 19 E0 <D:2554B> C4 <D:2571B>
  30  s(i) =: ch
        P  373B: BY MOVE #DCLC+37777777762B(W3),#DCLC+37777777777B | 19 E2 <D:2554B> C4 <D:2571B>
  31  ch =: s(i)
        P  406B: BY MOVE #DCLC+37777777777B,#DCLC+37777777762B(W3) | 19 C4 <D:2571B> E2 <D:2554B>
  32  #A =: s(0)
        P  421B: W4 := 0B                             | 0F 00
        P  423B: BY MOVE 101B,#DCLC+37777777762B(W4)  | 19 CD 41 E3 <D:2554B>
  33  ia(i) + iz(j) =: x
        P  433B: W2 := #DCLC+37777777502B(W3)         | 0D E2 <D:2274B>
        P  441B: W1 := #DCLC+37777777476B             | 0C C4 <D:2270B>
        P  447B: W2 + #DCLC+37777777556B(W1)          | 55 E0 <D:2350B>
        P  455B: W2 =: #DCLC+37777777502B             | 21 C4 <D:2274B>
  34  MININDEX(ia,1) =: x
        P  463B: W SET1 #DCLC+37777777502B            | 4D C4 <D:2274B>
  35  MAXINDEX(ia,1) =: x
        P  471B: W MOVE 5B,#DCLC+37777777502B         | 1A 05 C4 <D:2274B>
```

Pattern:

- An element of a global array is one operand: absolute, post-indexed (`E0`+register, then the
  address). The address is the one the array would have for index 0 (for `ia(1:5)` four bytes
  below its first element), so the index is used as it is. The machine scales the index by the
  size of the operand (ND5 3543, section 8.11: `ea = a + (Rn)*p`), so `H` and `BY` arrays need no multiply.
- The index is always in a register, also when it is a constant (`W1 := 3B`).
- Two dimensions: index = first * (length of the second dimension) + second
  (`W2 * 4B`, `W2 + j`), then the same operand. For `m1(1:3,1:4)` the address in the operand is
  the address for index (0,0). Two constant indexes are worked out by the compiler
  (`m(1,2)`: `W1 := 6B`).
- An index expression is worked out in the index register (`W1 + 1B`).
- `MININDEX` and `MAXINDEX` of a global array are constants (`W SET1 x`, `W MOVE 5B,x`).
- A BYTES element is the same with `BY` (`BY MOVE s(W1),ch`).

Whole arrays and sub-arrays:

```text
  36  ia =: ic
        P  500B: W ADD3 #DCLC++37777777502B,4B,B.30B:S | FC 69 CF <D:2274B> 04 46
        P  511B: W MOVE 5B,B.24B:S                    | 1A 05 45
        P  514B: W ADD3 #DCLC++37777777526B,4B,B.40B:S | FC 69 CF <D:2320B> 04 48
        P  525B: W MOVE 5B,B.34B:S                    | 1A 05 47
        P  530B: IF <  GO 10B                         | CA 08
        P  532B: W1 CLR; W2 CLR                       | 84 85
        P  534B: W SMOVE B.24B:S,B.34B:S              | FD 69 45 47
  37  s(2:4) =: t
        P  540B: W1 := 2B                             | 0C 02
        P  542B: BY2 LADDR #DCLC+37777777762B(W1)     | FE 25 E0 <D:2554B>
        P  551B: W2 =: B.50B:S                        | 21 4A
        P  553B: W3 := 4B                             | 0E 04
        P  555B: W3 + -1B                             | 56 3F
        P  557B: W3 =: B.44B:S                        | 22 49
        P  561B: W1 CLR; W2 CLR                       | 84 85
        P  563B: BY SMOVE B.44B:S,#DCLC+37777775206B  | FD 67 49 C4 <D:2574B>
  38  ia(2:3) =: ic(4:5)
        P  573B: W1 := 2B                             | 0C 02
        P  575B: W2 LADDR #DCLC+37777777502B(W1)      | FD 3D E0 <D:2274B>
        P  604B: W2 =: B.50B:S                        | 21 4A
        P  606B: W3 := 3B                             | 0E 03
        P  610B: W3 + -1B                             | 56 3F
        P  612B: W3 =: B.44B:S                        | 22 49
        P  614B: W4 := 4B                             | 0F 04
        P  616B: W1 LADDR #DCLC+37777777526B(W4)      | FD 3C E3 <D:2320B>
        P  625B: W1 =: B.64B:S                        | 20 4D
        P  627B: W2 := 5B                             | 0D 05
        P  631B: W2 + -3B                             | 55 3D
        P  633B: W2 =: B.60B:S                        | 21 4C
        P  635B: IF <  GO 10B                         | CA 08
        P  637B: W1 CLR; W2 CLR                       | 84 85
        P  641B: W SMOVE B.44B:S,B.60B:S              | FD 69 49 4C
  39  m(1) =: m(2)
        P  645B: W MOVE 3B,B.54B:S                    | 1A 03 4B
        P  650B: W STZ B.50B:S                        | 4A 4A
        P  652B: W2 := 4B                             | 0D 04
        P  654B: W1 LADDR #DCLC+37777777622B(W2)      | FD 3C E1 <D:2414B>
        P  663B: W1 =: B.44B:S                        | 20 49
        P  665B: W MOVE 3B,B.70B:S                    | 1A 03 4E
        P  670B: W STZ B.64B:S                        | 4A 4D
        P  672B: W4 := 10B                            | 0F 08
        P  674B: W3 LADDR #DCLC+37777777622B(W4)      | FD 3E E3 <D:2414B>
        P  703B: W3 =: B.60B:S                        | 22 4C
        P  705B: W SUB3 B.54B:S,B.50B:S,B.24B:S       | FC 6E 4B 4A 45
        P  712B: W1 := B.50B:S                        | 0C 4A
        P  714B: W1 MULAD 4B,B.44B:S                  | A8 04 49
        P  717B: W1 =: B.30B:S                        | 20 46
        P  721B: W INCR B.24B:S                       | 4F 45
        P  723B: W SUB3 B.70B:S,B.64B:S,B.34B:S       | FC 6E 4E 4D 47
        P  730B: W2 := B.64B:S                        | 0D 4D
        P  732B: W2 MULAD 4B,B.60B:S                  | A9 04 4C
        P  735B: W2 =: B.40B:S                        | 21 48
        P  737B: W INCR B.34B:S                       | 4F 47
        P  741B: IF <  GO 10B                         | CA 08
        P  743B: W1 CLR; W2 CLR                       | 84 85
        P  745B: W SMOVE B.24B:S,B.34B:S              | FD 69 45 47
```

- `ia =: ic`: two string descriptors (length, address) are built in temporaries - the address
  with `W ADD3 address-constant,4B,temp`, the length with `W MOVE 5B,temp` - then
  `W1 CLR; W2 CLR` and `W SMOVE source,target` (`FD 69`). An `IF < GO` over the move stands
  before it.
- Sub-arrays: the address of the first element with `Wn LADDR array(Wm)` (`FD 3C`+n-1; for BYTES
  `BY2 LADDR`, `FE 25`), the length as `high + -low + 1` worked out at run time even for
  constants (`W3 := 4B`, `W3 + -1B`), then the same `SMOVE`.
- A row of a two-dimension array (`m(1) =: m(2)`): full descriptors with bounds are built in
  temporaries and turned into string descriptors with `W SUB3` and `Wn MULAD 4B,address`.

Local arrays (probe `GEN35`, 3.4; `GEN06` line 35): the element operand is local, post-indexed
(`D4`+register, displacement): `W MOVE 5B,B.50B(W1)`.

### 7.2 Records and pointers

Probe `GEN22`. `rec` = `a` INTEGER at 0, `b` INTEGER1 at 4, `c` INTEGER2 at 6, `v(0:3)` at 8,
`nm(0:7)` at 24; 32 bytes.

```text
  17  5 =: r1.a
        P   15B: R := #DCLC++37777777460B             | 18 CF <D:2264B>
        P   23B: W MOVE 5B,R.0B:S                     | 1A 05 80
  18  r1.a =: x
        P   26B: W MOVE R.0B:S,#DCLC+37777777570B     | 1A 80 C4 <D:2374B>
  19  r1.b =: x
        P   35B: BY WCONV R.4B:S,W1                   | FD 4B 81 D0
        P   41B: W1 =: #DCLC+37777777570B             | 20 C4 <D:2374B>
  20  r1.c =: x
        P   47B: H WCONV R.6B,W2                      | FD 50 C9 06 D1
        P   54B: W2 =: #DCLC+37777777570B             | 21 C4 <D:2374B>
  21  r1.v(2) =: x
        P   62B: W1 LADDR R.10B:S                     | FD 3C 82
        P   65B: W1 =: B.24B:S                        | 20 45
        P   67B: W2 := 2B                             | 0D 02
        P   71B: W MOVE IND(B.24B)(W2),#DCLC+37777777570B | 1A E5 14 C4 <D:2374B>
  22  r1.v(i) =: x
        P  101B: W3 LADDR R.10B:S                     | FD 3E 82
        P  104B: W3 =: B.24B:S                        | 22 45
        P  106B: W4 := #DCLC+37777777574B             | 0F C4 <D:2400B>
        P  114B: W MOVE IND(B.24B)(W4),#DCLC+37777777570B | 1A E7 14 C4 <D:2374B>
  23  r1 =: r2
        P  124B: BY BMOVE #DCLC+37777777460B,#DCLC+37777777520B,40B | FD 20 C4 <D:2264B> C4 <D:2324B> CD 20
  24  ADDR r1 =: rp
        P  142B: W1 := #DCLC++37777777460B            | 0C CF <D:2264B>
        P  150B: W1 =: #DCLC+37777777560B             | 20 C4 <D:2364B>
  25  rp.a =: x
        P  156B: W MOVE W1.0B,#DCLC+37777777570B      | 1A F4 00 C4 <D:2374B>
  26  7 =: rp.c
        P  166B: H MOVE 7B,W1.6B                      | FC 14 07 F4 06
  27  rp.v(i) =: x
        P  173B: W2 LADDR W1.10B                      | FD 3D F4 08
        P  177B: W2 =: B.24B:S                        | 21 45
        P  201B: W MOVE IND(B.24B)(W4),#DCLC+37777777570B | 1A E7 14 C4 <D:2374B>
  28  ADDR x =: ip
        P  211B: W3 := #DCLC++37777777570B            | 0E CF <D:2374B>
        P  217B: W3 =: #DCLC+37777777564B             | 22 C4 <D:2370B>
  29  IND(ip) =: x
        P  225B: R := W3                              | 18 D2
        P  227B: W1 := R.0B:S                         | 0C 80
        P  231B: W1 =: #DCLC+37777777570B             | 20 C4 <D:2374B>
  30  9 =: IND(ip)
        P  237B: W2 := 11B                            | 0D 09
        P  241B: R := W3                              | 18 D2
        P  243B: W2 =: R.0B:S                         | 21 80
  31  ra(i).a =: x
        P  245B: W4 * 40B                             | 6F CD 20
        P  250B: BY RLADDR #DCLC+37777777600B(W4)     | FC 5A E3 <D:2404B>
        P  257B: W MOVE R.0B:S,#DCLC+37777777570B     | 1A 80 C4 <D:2374B>
  32  5 =: ra(2).c
        P  266B: H1 := 5B                             | 08 05
        P  270B: W3 := 100B                           | 0E CD 40
        P  273B: BY RLADDR #DCLC+37777777600B(W3)     | FC 5A E2 <D:2404B>
        P  302B: H1 =: R.6B                           | FC 10 C9 06
  33  NIL =: rp
        P  306B: W STZ #DCLC+37777777560B             | 4A C4 <D:2364B>
  34  IF rp = NIL THEN 1 =: x ENDIF
        P  314B: W TEST #DCLC+37777777560B            | 44 C4 <D:2364B>
        P  322B: IF >< GO 10B                         | C6 08
        P  324B: W SET1 #DCLC+37777777570B            | 4D C4 <D:2374B>
  35  IF rp >< NIL THEN 1 =: x ENDIF
        P  332B: W TEST #DCLC+37777777560B            | 44 C4 <D:2364B>
        P  340B: IF =  GO 10B                         | C4 08
        P  342B: W SET1 #DCLC+37777777570B            | 4D C4 <D:2374B>
  36  ADDR(ra(i)) =: rp
        P  350B: W2 := #DCLC+37777777574B             | 0D C4 <D:2400B>
        P  356B: W2 * 40B                             | 6D CD 20
        P  361B: BY4 LADDR #DCLC+37777777600B(W2)     | FE 27 E1 <D:2404B>
        P  370B: W4 =: #DCLC+37777777560B             | 23 C4 <D:2364B>
```

Pattern:

- A component of a global record: `R := address of the record` as a word constant
  (`18 CF` + address), then the component as `R.offset` (`80`+offset/4, or `C9` + offset).
  R is loaded once and used for the following accesses.
- An array inside a record: `Wn LADDR R.offset` puts its address into a temporary, and the
  element is `IND(temp)(Wm)`.
- Record copy: `BY BMOVE r1,r2,40B` (block move, 32 bytes).
- `ADDR r1` is the address as a word constant: `W1 := constant`, `W1 =: rp`.
- Through a record pointer: with the pointer in a register the component is pre-indexed,
  `W1.0B`, `W1.6B` (`F4`+register, displacement). With the pointer in memory: `R := rp`,
  `R.offset` (GEN23 below).
- `IND(ip)`: `R := pointer`, then `R.0B:S`.
- An element of an array of records: index * record size (`W4 * 40B`), then
  `BY RLADDR ra(W4)` (`FC 5A`: address into R), then `R.offset`. `ADDR(ra(i))` is the same with
  `BY4 LADDR` (`FE 27`: address into W4).
- `NIL =: rp` is `W STZ rp`. `rp = NIL` is `W TEST rp`.

### 7.3 BYTES as a whole

Probe `GEN28`.

```text
  13  s = t =: f
        P  175B: W STZ B.24B:S                        | 4A 45
        P  177B: W1 CLR; W2 CLR                       | 84 85
        P  201B: BY SCOPA #DCLC+37777775464B,#DCLC+37777775464B,0B | FD BE C4 <D:2444B> C4 <D:2454B> 00
        P  216B: IF >< GO 4B                          | C6 04
        P  220B: W SET1 B.24B:S                       | 4D 45
        P  222B: W MOVE B.24B:S,#DCLC+37777777770B    | 1A 45 C4 <D:2304B>
  14  IF s = 'hello' THEN 1 =: a ENDIF
        P  231B: W1 CLR; W2 CLR                       | 84 85
        P  233B: BY SCOPA #DCLC+37777775464B,#DCLC+37777775464B,0B | FD BE C4 <D:2474B> C4 <D:2504B> 00
        P  250B: IF >< GO 10B                         | C6 08
        P  252B: W SET1 #DCLC+37777777750B            | 4D C4 <D:2264B>
  15  s =: t
        P  260B: W1 CLR; W2 CLR                       | 84 85
        P  262B: BY SMOVE #DCLC+37777775464B,#DCLC+37777775464B | FD 67 C4 <D:2514B> C4 <D:2524B>
```

Pattern:

- Compare: `W1 CLR; W2 CLR`, `BY SCOPA descriptor1,descriptor2,0B` (`FD BE`; string compare with
  pad, ND5 8807), then the usual jump on the result.
- Store: `W1 CLR; W2 CLR`, `BY SMOVE source,target` (`FD 67`).
- The operands are 8-byte string descriptors (length, address) in the data area, a fresh pair for
  every statement.
- A local BYTES variable gets its descriptor built in temporaries (`W2 LADDR B.44B:S`, length
  `W MOVE 6B`), GEN35 line 20.

### 7.4 NEW and array pointers

Probe `GEN23`. `node` is 8 bytes; `ap` is `INTEGER ARRAY POINTER`.

```text
  15  NEW node =: np
        P   15B: W1 := 10B                            | 0C 08
        P   17B: CALL #DEMAND,0B                      | C3 <REF #DEMAND> 00
        P   25B: IF K  RET                            | 9D
        P   26B: W1 =: B.24B:S                        | 20 45
        P   30B: W MOVE B.24B:S,#DCLC+37777777120B    | 1A 45 C4 <D:2264B>
  16  5 =: np.val
        P   37B: R := #DCLC+37777777120B              | 18 C4 <D:2264B>
        P   45B: W MOVE 5B,R.0B:S                     | 1A 05 80
  17  NIL =: np.next
        P   50B: W STZ R.4B:S                         | 4A 81
  18  np.next.val =: x
        P   52B: R := #DCLC+37777777120B              | 18 C4 <D:2264B>
        P   60B: R := R.4B:S                          | 18 81
        P   62B: W MOVE R.0B:S,#DCLC+37777777774B     | 1A 80 C4 <D:3140B>
  19  NEW INTEGER =: ip
        P   71B: W1 := 4B                             | 0C 04
        P   73B: CALL #DEMAND,0B                      | C3 <REF #DEMAND> 00
        P  101B: IF K  RET                            | 9D
        P  102B: W1 =: B.24B:S                        | 20 45
        P  104B: W MOVE B.24B:S,#DCLC+37777777130B    | 1A 45 C4 <D:2274B>
  20  NEW node IN heap =: head
        P  113B: R := B.10B:S                         | 18 42
        P  115B: BY BMOVE #DCLC+37777774634B,R.24B:S,14B | FD 20 C4 <D:3144B> 85 0C
        P  126B: W1 := 10B                            | 0C 08
        P  130B: CALL #NEW,0B                         | C3 <REF #NEW> 00
        P  136B: IF K  RET                            | 9D
        P  137B: W1 =: B.24B:S                        | 20 45
        P  141B: W MOVE B.24B:S,#DCLC+37777777124B    | 1A 45 C4 <D:2270B>
  21  NEW iarr(1:5) =: ap
        P  150B: W MOVE 1B,B.34B:S                    | 1A 01 47
        P  153B: W MOVE 5B,B.40B:S                    | 1A 05 48
        P  156B: W1 := 5B                             | 0C 05
        P  160B: W1 * 4B                              | 6C 04
        P  162B: CALL #DEMAND,0B                      | C3 <REF #DEMAND> 00
        P  170B: IF K  RET                            | 9D
        P  171B: W1 =: B.24B:S                        | 20 45
        P  173B: W1 := B.34B:S                        | 0C 47
        P  175B: W1 * -4B                             | 6C 3C
        P  177B: W1 + B.24B:S                         | 54 45
        P  201B: W1 =: B.30B:S                        | 20 46
        P  203B: BY BMOVE B.30B:S,#DCLC+37777777134B,14B | FD 20 46 C4 <D:2300B> 0C
  22  IND(ap)(2) =: x
        P  214B: W MOVE #DCLC+37777777134B,B.24B:S    | 1A C4 <D:2300B> 45
        P  223B: W2 := 2B                             | 0D 02
        P  225B: W1 := IND(B.24B)(W2)                 | 0C E5 14
        P  230B: W1 =: #DCLC+37777777774B             | 20 C4 <D:3140B>
  23  7 =: IND(ap)(3)
        P  236B: W3 := 7B                             | 0E 07
        P  240B: W MOVE #DCLC+37777777134B,B.24B:S    | 1A C4 <D:2300B> 45
        P  247B: W4 := 3B                             | 0F 03
        P  251B: W3 =: IND(B.24B)(W4)                 | 22 E7 14
```

Pattern:

- `NEW type`: size in bytes into W1, `CALL #DEMAND,0B`, `IF K RET`; the pointer comes back in W1
  and goes through a temporary to the target.
- `NEW type IN array`: the descriptor of the array is block moved to `R.24B`, the size goes into
  W1, `CALL #NEW,0B`.
- `NEW arraytype(1:5)`: the bounds are stored in temporaries, the size is the element count
  times the element size (`W1 := 5B`, `W1 * 4B`), `CALL #DEMAND`; then the address for index 0
  is worked out (`low * -4 + block`) and the 12-byte descriptor is block moved into the pointer
  variable.
- An element through an array pointer (`IND(ap)(2)`): the first word of the pointer is copied to
  a temporary and the element is `IND(temp)(Wn)`.

### 7.5 Enumerations

Probe `GEN31`. `e1`, `e2` of `ENUMERATION (red, green, blue)`.

```text
  21  green =: e1
        P  161B: W SET1 #DCLC+37777777760B            | 4D C4 <D:2274B>
  22  e1 =: e2
        P  167B: W SET1 #DCLC+37777777764B            | 4D C4 <D:2300B>
  23  e1 = blue =: f
        P  175B: W STZ B.24B:S                        | 4A 45
        P  177B: W COMP2 #DCLC+37777777760B,2B        | 2E C4 <D:2274B> 02
        P  206B: IF >< GO 4B                          | C6 04
        P  210B: W SET1 B.24B:S                       | 4D 45
        P  212B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2310B>
  24  IF e1 > red THEN 1 =: w ENDIF
        P  221B: W TEST #DCLC+37777777760B            | 44 C4 <D:2274B>
        P  227B: IF <<= GO 10B                        | DA 08
        P  231B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2304B>
```

- An enumeration is handled as a word holding its position. Compare uses the unsigned jump
  (`IF <<= GO`, `DA`).

## 8. OUTPUT and INPUT

Probe `GEN24`. Program output:
`       5       6       7   6     123hellohelloabc90       55F    0.00  0.0000E+00       5`.

```text
  13  OUTPUT(1,'I8',a)
        P   53B: R := B.10B:S                         | 18 42
        P   55B: W SET1 R.24B:S                       | 4D 85
        P   57B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2320B> 86 0C
        P   70B: W MOVE #DCLC+37777777750B,R.44B:S    | 1A C4 <D:2264B> 89
        P   77B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  105B: IF K  RET                            | 9D
  14  OUTPUT(1,'I8',h)
        P  106B: R := B.10B:S                         | 18 42
        P  110B: W SET1 R.24B:S                       | 4D 85
        P  112B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2340B> 86 0C
        P  123B: H WCONV #DCLC+37777777754B,W2        | FD 50 C4 <D:2270B> D1
        P  133B: W2 =: R.44B:S                        | 21 89
        P  135B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  143B: IF K  RET                            | 9D
  15  OUTPUT(1,'I8',b)
        P  144B: R := B.10B:S                         | 18 42
        P  146B: W SET1 R.24B:S                       | 4D 85
        P  150B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2360B> 86 0C
        P  161B: BY WCONV #DCLC+37777777756B,W2       | FD 4B C4 <D:2272B> D1
        P  171B: W2 =: R.44B:S                        | 21 89
        P  173B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  201B: IF K  RET                            | 9D
  16  OUTPUT(1,'I4',a+1)
        P  202B: R := B.10B:S                         | 18 42
        P  204B: W SET1 R.24B:S                       | 4D 85
        P  206B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2400B> 86 0C
        P  217B: W2 := #DCLC+37777777750B             | 0D C4 <D:2264B>
        P  225B: W2 + 1B                              | 55 01
        P  227B: W2 =: R.44B:S                        | 21 89
        P  231B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  237B: IF K  RET                            | 9D
  17  OUTPUT(1,'I8',123)
        P  240B: R := B.10B:S                         | 18 42
        P  242B: W SET1 R.24B:S                       | 4D 85
        P  244B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2420B> 86 0C
        P  255B: W MOVE 173B,R.44B:S                  | 1A CD 7B 89
        P  261B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  267B: IF K  RET                            | 9D
  18  OUTPUT(1,'A5',s)
        P  270B: R := B.10B:S                         | 18 42
        P  272B: W SET1 R.24B:S                       | 4D 85
        P  274B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2440B> 86 0C
        P  305B: BY BMOVE #DCLC+37777775464B,R.44B:S,14B | FD 20 C4 <D:2454B> 89 0C
        P  316B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  324B: IF K  RET                            | 9D
  19  OUTPUT(1,'AL5',s)
        P  325B: R := B.10B:S                         | 18 42
        P  327B: W SET1 R.24B:S                       | 4D 85
        P  331B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2474B> 86 0C
        P  342B: BY BMOVE #DCLC+37777775464B,R.44B:S,14B | FD 20 C4 <D:2510B> 89 0C
        P  353B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  361B: IF K  RET                            | 9D
  20  OUTPUT(1,'A3','abc')
        P  362B: R := B.10B:S                         | 18 42
        P  364B: W SET1 R.24B:S                       | 4D 85
        P  366B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2534B> 86 0C
        P  377B: BY BMOVE #DCLC+37777775464B,R.44B:S,14B | FD 20 C4 <D:2550B> 89 0C
        P  410B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  416B: IF K  RET                            | 9D
  21  OUTPUT(1,'A1',ch)
        P  417B: R := B.10B:S                         | 18 42
        P  421B: W SET1 R.24B:S                       | 4D 85
        P  423B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2570B> 86 0C
        P  434B: BY2 := #DCLC+37777777757B            | 05 C4 <D:2273B>
        P  442B: W2 =: R.44B:S                        | 21 89
        P  444B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  452B: IF K  RET                            | 9D
  22  OUTPUT(1,'O8',a)
        P  453B: R := B.10B:S                         | 18 42
        P  455B: W SET1 R.24B:S                       | 4D 85
        P  457B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2610B> 86 0C
        P  470B: W MOVE #DCLC+37777777750B,R.44B:S    | 1A C4 <D:2264B> 89
        P  477B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  505B: IF K  RET                            | 9D
  23  OUTPUT(1,'H8',a)
        P  506B: R := B.10B:S                         | 18 42
        P  510B: W SET1 R.24B:S                       | 4D 85
        P  512B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2630B> 86 0C
        P  523B: W MOVE #DCLC+37777777750B,R.44B:S    | 1A C4 <D:2264B> 89
        P  532B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  540B: IF K  RET                            | 9D
  24  OUTPUT(1,'B8',f)
        P  541B: R := B.10B:S                         | 18 42
        P  543B: W SET1 R.24B:S                       | 4D 85
        P  545B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2650B> 86 0C
        P  556B: W MOVE #DCLC+37777777760B,R.44B:S    | 1A C4 <D:2274B> 89
        P  565B: CALL #UTBO,0B                        | C3 <REF #UTBO> 00
        P  573B: IF K  RET                            | 9D
  25  OUTPUT(1,'F8.2',r)
        P  574B: R := B.10B:S                         | 18 42
        P  576B: W SET1 R.24B:S                       | 4D 85
        P  600B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2670B> 86 0C
        P  611B: F MOVE #DCLC+37777777774B,R.44B:S    | 1B C4 <D:2310B> 89
        P  620B: CALL #UTRE,0B                        | C3 <REF #UTRE> 00
        P  626B: IF K  RET                            | 9D
  26  OUTPUT(1,'E12.4',r)
        P  627B: R := B.10B:S                         | 18 42
        P  631B: W SET1 R.24B:S                       | 4D 85
        P  633B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2714B> 86 0C
        P  644B: F MOVE #DCLC+37777777774B,R.44B:S    | 1B C4 <D:2310B> 89
        P  653B: CALL #UTRE,0B                        | C3 <REF #UTRE> 00
        P  661B: IF K  RET                            | 9D
  27  OUTPUT(a,'I8',a)
        P  662B: R := B.10B:S                         | 18 42
        P  664B: W MOVE #DCLC+37777777750B,R.24B:S    | 1A C4 <D:2264B> 85
        P  673B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2734B> 86 0C
        P  704B: W MOVE #DCLC+37777777750B,R.44B:S    | 1A C4 <D:2264B> 89
        P  713B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  721B: IF K  RET                            | 9D
```

The parameter block is built in the next frame, like parameters of any call:

| Where | What |
|---|---|
| `R.24B` | the file number, a word (`W SET1 R.24B:S` for 1; a variable is moved in) |
| `R.30B`..`R.43B` | the 12-byte array descriptor of the format text (`BY BMOVE descriptor,R.30B:S,14B`); the text and its descriptor are data after the routine |
| `R.44B` | the value: a word for integers and BOOLEAN (narrower integers are widened first), 4 bytes for REAL (`F MOVE`), a 12-byte array descriptor for BYTES |

Then `CALL #routine,0B` and `IF K RET` (or the handler form of 6.7).

| Value type | Formats tried | Library routine |
|---|---|---|
| INTEGER, INTEGER2, INTEGER1, integer expression, integer constant | `I8`, `I4`, `O8`, `H8` | `#UTI4` |
| BYTE | `A1` | `#UTI4` (the value was printed as the number 90) |
| BYTES variable or literal | `A5`, `AL5`, `A3` | `#UTBY` |
| BOOLEAN | `B8` | `#UTBO` |
| REAL | `F8.2`, `E12.4` | `#UTRE` |

The routine is picked by the type of the value. The format text is only passed on as data: `I8`,
`O8` and `H8` gave the same code apart from the text, and `A1` with a BYTE went to the integer
routine. What the library printed for each format is in `GEN24.out`.

Probe `GEN28` (needs input: run with `ORACLE_INPUT` set to two lines, `42` and `hello`):

```text
   9  INPUT(1,'I8',a)
        P   15B: R := B.10B:S                         | 18 42
        P   17B: W SET1 R.24B:S                       | 4D 85
        P   21B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2320B> 86 0C
        P   32B: CALL #INI4,0B                        | C3 <REF #INI4> 00
        P   40B: IF K  RET                            | 9D
        P   41B: R := B.10B:S                         | 18 42
        P   43B: W MOVE R.44B:S,#DCLC+37777777750B    | 1A 89 C4 <D:2264B>
  10  OUTPUT(1,'I8',a)
        P   52B: W SET1 R.24B:S                       | 4D 85
        P   54B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2340B> 86 0C
        P   65B: W MOVE #DCLC+37777777750B,R.44B:S    | 1A C4 <D:2264B> 89
        P   74B: CALL #UTI4,0B                        | C3 <REF #UTI4> 00
        P  102B: IF K  RET                            | 9D
  11  INPUT(1,'A5',s)
        P  103B: R := B.10B:S                         | 18 42
        P  105B: W SET1 R.24B:S                       | 4D 85
        P  107B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2360B> 86 0C
        P  120B: BY BMOVE #DCLC+37777775464B,R.44B:S,14B | FD 20 C4 <D:2374B> 89 0C
        P  131B: CALL #INBY,0B                        | C3 <REF #INBY> 00
        P  137B: IF K  RET                            | 9D
  12  OUTPUT(1,'A5',s)
        P  140B: R := B.10B:S                         | 18 42
        P  142B: W SET1 R.24B:S                       | 4D 85
        P  144B: BY BMOVE #DCLC+37777775464B,R.30B:S,14B | FD 20 C4 <D:2414B> 86 0C
        P  155B: BY BMOVE #DCLC+37777775464B,R.44B:S,14B | FD 20 C4 <D:2430B> 89 0C
        P  166B: CALL #UTBY,0B                        | C3 <REF #UTBY> 00
        P  174B: IF K  RET                            | 9D
```

- `INPUT` of an integer: the same block without a value, `CALL #INI4,0B`, `IF K RET`, then R is
  loaded again and the value is taken out of the block: `W MOVE R.44B:S,a`.
- `INPUT` of BYTES: the descriptor of the target is put at `R.44B`, `CALL #INBY,0B`.

## 9. REAL, CONVERT, sets

### 9.1 REAL and REAL8

Probe `GEN25`. `r`, `s`, `t` REAL; `d`, `e`, `g` REAL8; `i` INTEGER.

```text
   9  1.0 =: r
        P   15B: F STZ #DCLC+37777777724B             | 4B C4 <D:2264B>
  10  2.5 =: s
        P   23B: F MOVE 5B,#DCLC+37777777730B         | 1B 05 C4 <D:2270B>
  11  0.0 =: t
        P   32B: F STZ #DCLC+37777777734B             | 4B C4 <D:2274B>
  12  1.0 =: d
        P   40B: D STZ #DCLC+37777777740B             | 4C C4 <D:2300B>
  13  r + s =: t
        P   46B: F1 := #DCLC+37777777724B             | 10 C4 <D:2264B>
        P   54B: F1 + #DCLC+37777777730B              | 58 C4 <D:2270B>
        P   62B: F1 =: #DCLC+37777777734B             | 24 C4 <D:2274B>
  14  r - s =: t
        P   70B: F2 := #DCLC+37777777724B             | 11 C4 <D:2264B>
        P   76B: F2 - #DCLC+37777777730B              | 65 C4 <D:2270B>
        P  104B: F2 =: #DCLC+37777777734B             | 25 C4 <D:2274B>
  15  r * s =: t
        P  112B: F1 := #DCLC+37777777724B             | 10 C4 <D:2264B>
        P  120B: F1 * #DCLC+37777777730B              | 70 C4 <D:2270B>
        P  126B: F1 =: #DCLC+37777777734B             | 24 C4 <D:2274B>
  16  r / s =: t
        P  134B: F2 := #DCLC+37777777724B             | 11 C4 <D:2264B>
        P  142B: F2 / #DCLC+37777777730B              | 7D C4 <D:2270B>
        P  150B: F2 =: #DCLC+37777777734B             | 25 C4 <D:2274B>
  17  -r =: t
        P  156B: F1 := #DCLC+37777777724B             | 10 C4 <D:2264B>
        P  164B: F1 NEG                               | 94
        P  165B: F1 =: #DCLC+37777777734B             | 24 C4 <D:2274B>
  18  ABS r =: t
        P  173B: F2 := #DCLC+37777777724B             | 11 C4 <D:2264B>
        P  201B: F2 ABS                               | FF 0D
        P  203B: F2 =: #DCLC+37777777734B             | 25 C4 <D:2274B>
  19  d + e =: g
        P  211B: D1 := #DCLC+37777777740B             | 14 C4 <D:2300B>
        P  217B: D1 + #DCLC+37777777750B              | 5C C4 <D:2310B>
        P  225B: D1 =: #DCLC+37777777760B             | 28 C4 <D:2320B>
  20  d * e =: g
        P  233B: D3 := #DCLC+37777777740B             | 16 C4 <D:2300B>
        P  241B: D3 * #DCLC+37777777750B              | 76 C4 <D:2310B>
        P  247B: D3 =: #DCLC+37777777760B             | 2A C4 <D:2320B>
  21  r =: d
        P  255B: F DCONV #DCLC+37777777724B,#DCLC+37777777740B | FD 5C C4 <D:2264B> C4 <D:2300B>
  22  d =: r
        P  271B: D FCONR #DCLC+37777777740B,#DCLC+37777777724B | FE 84 C4 <D:2300B> C4 <D:2264B>
  23  i CONVERT REAL =: r
        P  305B: W FCONV #DCLC+37777777770B,F1        | FD 56 C4 <D:2330B> D0
        P  315B: F1 =: #DCLC+37777777724B             | 24 C4 <D:2264B>
  24  r CONVERT INTEGER =: i
        P  323B: F WCONV F1,W1                        | FD 5B D0 D0
        P  327B: W1 =: #DCLC+37777777770B             | 20 C4 <D:2330B>
  25  i CONVERT REAL8 =: d
        P  335B: W DCONV W1,D4                        | FD 57 D0 D3
        P  341B: D4 =: #DCLC+37777777740B             | 2B C4 <D:2300B>
  26  d CONVERT INTEGER =: i
        P  347B: D WCONV D4,W2                        | FD 60 D3 D1
        P  353B: W2 =: #DCLC+37777777770B             | 21 C4 <D:2330B>
  27  r < s =: f
        P  361B: W STZ B.24B:S                        | 4A 45
        P  363B: F1 COMP #DCLC+37777777730B           | 38 C4 <D:2270B>
        P  371B: IF >= GO 4B                          | CC 04
        P  373B: W SET1 B.24B:S                       | 4D 45
        P  375B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2334B>
  28  IF r < s THEN 1 =: i ENDIF
        P  404B: F1 COMP #DCLC+37777777730B           | 38 C4 <D:2270B>
        P  412B: IF >= GO 10B                         | CC 08
        P  414B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2330B>
  29  IF d = e THEN 1 =: i ENDIF
        P  422B: D4 COMP #DCLC+37777777750B           | 3F C4 <D:2310B>
        P  430B: IF >< GO 10B                         | C6 08
        P  432B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2330B>
  30  r ** 2 =: t
        P  440B: F2 AXI F1,2B                         | FC C1 D0 02
        P  444B: F2 =: #DCLC+37777777734B             | 25 C4 <D:2274B>
  31  r + 1.0 =: t
        P  452B: F1 =: #DCLC+37777777734B             | 24 C4 <D:2274B>
  32  OUTPUT(1,'F8.2',r)
        P  460B: R := B.10B:S                         | 18 42
        P  462B: W SET1 R.24B:S                       | 4D 85
        P  464B: BY BMOVE #DCLC+37777775440B,R.30B:S,14B | FD 20 C4 <D:2344B> 86 0C
        P  475B: F MOVE #DCLC+37777777724B,R.44B:S    | 1B C4 <D:2264B> 89
        P  504B: CALL #UTRE,0B                        | C3 <REF #UTRE> 00
        P  512B: IF K  RET                            | 9D
  33  OUTPUT(1,'F8.2',s)
        P  513B: R := B.10B:S                         | 18 42
        P  515B: W SET1 R.24B:S                       | 4D 85
        P  517B: BY BMOVE #DCLC+37777775440B,R.30B:S,14B | FD 20 C4 <D:2364B> 86 0C
        P  530B: F MOVE #DCLC+37777777730B,R.44B:S    | 1B C4 <D:2270B> 89
        P  537B: CALL #UTRE,0B                        | C3 <REF #UTRE> 00
        P  545B: IF K  RET                            | 9D
```

Pattern:

- REAL uses the float registers `F1..F4` with data type `F`, REAL8 `D1..D4` with data type `D`:
  load `F1 :=` `10`, store `F1 =:` `24`, `+` `58`, `*` `70`, `/` `7C`; F2 is one higher (`11`, `25`,
  `F2 -` `65`, `F2 /` `7D`); `D1 :=` `14`, `D1 =:` `28`, `D1 +` `5C`, `D3 *` `76`. `F1 NEG` `94`, `F2 ABS` `FF 0D`.
- REAL to REAL8: `F DCONV src,dst` (`FD 5C`). REAL8 to REAL: `D FCONR src,dst` (`FE 84`).
- `i CONVERT REAL`: `W FCONV i,F1` (`FD 56`). `r CONVERT INTEGER`: `F WCONV F1,W1` (`FD 5B`).
  `i CONVERT REAL8`: `W DCONV` (`FD 57`). `d CONVERT INTEGER`: `D WCONV` (`FD 60`).
- Compare: `F1 COMP s` (`38`), `D4 COMP e` (`3F`), then the same jumps as for integers.
- `r ** 2`: `F2 AXI F1,2B` (`FC C1`).
- Moving a REAL into a parameter block: `F MOVE r,R.44B:S` (`1B`).

**Finding - real literals come out wrong in this lane.** `1.0 =: r` was compiled as `F STZ r`
(zero). `2.5 =: s` as `F MOVE 5B,s`. `r + 1.0 =: t` as just the store (the add of 1.0 is gone).
`@ / 2.0` in GEN29 as `F1 / 0B`. The start values `1.5` and `2.5` in GEN01 both came out as
`40 D0 00 00`. The program printed `0.00` for both `r` and `s`. So with this compiler under this
emulator the whole part of a real literal is lost. Whether the fault is in the compiler or in an
instruction the emulator runs for it was not found out. Until it is, nothing about real constants
can be taken from this oracle; the instruction patterns above do not depend on it.

### 9.2 Sets

Probe `GEN26`. `week`, `wend`, `u` are sets over 7 days (4 bytes); `odds`, `evens`, `n3` sets over
`0:40` (8 bytes).

```text
  13  d IN week =: f
        P   15B: W STZ B.24B:S                        | 4A 45
        P   17B: W1 := #DCLC+37777777734B             | 0C C4 <D:2300B>
        P   25B: BI TEST #DCLC+37777777720B(W1)       | 41 E0 <D:2264B>
        P   33B: IF =  GO 4B                          | C4 04
        P   35B: W SET1 B.24B:S                       | 4D 45
        P   37B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2340B>
  14  tue IN week =: f
        P   46B: W STZ B.24B:S                        | 4A 45
        P   50B: W2 := 1B                             | 0D 01
        P   52B: BI TEST #DCLC+37777777720B(W2)       | 41 E1 <D:2264B>
        P   60B: IF =  GO 4B                          | C4 04
        P   62B: W SET1 B.24B:S                       | 4D 45
        P   64B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2340B>
  15  IF d IN wend THEN 1 =: i ENDIF
        P   73B: BI TEST #DCLC+37777777724B(W1)       | 41 E0 <D:2270B>
        P  101B: IF =  GO 10B                         | C4 08
        P  103B: W SET1 #DCLC+37777777770B            | 4D C4 <D:2334B>
  16  week OR wend =: u
        P  111B: W3 := #DCLC+37777777720B             | 0E C4 <D:2264B>
        P  117B: W3 OR #DCLC+37777777724B             | A2 C4 <D:2270B>
        P  125B: W3 =: #DCLC+37777777730B             | 22 C4 <D:2274B>
  17  week AND wend =: u
        P  133B: W4 := #DCLC+37777777720B             | 0F C4 <D:2264B>
        P  141B: W4 AND #DCLC+37777777724B            | E7 C4 <D:2270B>
        P  147B: W4 =: #DCLC+37777777730B             | 23 C4 <D:2274B>
  18  week XOR wend =: u
        P  155B: W3 := #DCLC+37777777720B             | 0E C4 <D:2264B>
        P  163B: W3 XOR #DCLC+37777777724B            | A6 C4 <D:2270B>
        P  171B: W3 =: #DCLC+37777777730B             | 22 C4 <D:2274B>
  19  NOT week =: u
        P  177B: W4 := #DCLC+37777777720B             | 0F C4 <D:2264B>
        P  205B: W4 INV                               | 9B
        P  206B: W4 AND +37600000000B                 | E7 CF FE 00 00 00
        P  214B: W4 =: #DCLC+37777777730B             | 23 C4 <D:2274B>
  20  week =: u
        P  222B: W MOVE #DCLC+37777777720B,#DCLC+37777777730B | 1A C4 <D:2264B> C4 <D:2274B>
  21  week = wend =: f
        P  235B: W STZ B.24B:S                        | 4A 45
        P  237B: W STZ B.30B:S                        | 4A 46
        P  241B: W2 := B.30B:S                        | 0D 46
        P  243B: BY1 := #DCLC+37777777720B(W2)        | 04 E1 <D:2264B>
        P  251B: BY3 := #DCLC+37777777724B(W2)        | 06 E1 <D:2270B>
        P  257B: BY1 COMP BY3                         | 30 D2
        P  261B: IF >< GO 10B                         | C6 08
        P  263B: W LOOPI B.30B:S,3B,-22B              | BF 46 03 EE
        P  267B: W SET1 B.24B:S                       | 4D 45
        P  271B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2340B>
  22  week <= u =: f
        P  300B: W STZ B.24B:S                        | 4A 45
        P  302B: W STZ B.30B:S                        | 4A 46
        P  304B: W2 := B.30B:S                        | 0D 46
        P  306B: BY1 := #DCLC+37777777720B(W2)        | 04 E1 <D:2264B>
        P  314B: BY3 := #DCLC+37777777730B(W2)        | 06 E1 <D:2274B>
        P  322B: BY3 AND BY1                          | FC 92 D0
        P  325B: BY1 COMP BY3                         | 30 D2
        P  327B: IF >< GO 10B                         | C6 08
        P  331B: W LOOPI B.30B:S,3B,-25B              | BF 46 03 EB
        P  335B: W SET1 B.24B:S                       | 4D 45
        P  337B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2340B>
  23  d INSERT u
        P  346B: W4 := #DCLC+37777777734B             | 0F C4 <D:2300B>
        P  354B: BI SET1 #DCLC+37777777730B(W4)       | FC 86 E3 <D:2274B>
  24  sat REMOVE u
        P  363B: W1 := 5B                             | 0C 05
        P  365B: BI STZ #DCLC+37777777730B(W1)        | FC 85 E0 <D:2274B>
  25  i IN odds =: f
        P  374B: W STZ B.24B:S                        | 4A 45
        P  376B: W2 := #DCLC+37777777770B             | 0D C4 <D:2334B>
        P  404B: BI TEST #DCLC+37777777740B(W2)       | 41 E1 <D:2304B>
        P  412B: IF =  GO 4B                          | C4 04
        P  414B: W SET1 B.24B:S                       | 4D 45
        P  416B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2340B>
  26  3 IN odds =: f
        P  425B: W STZ B.24B:S                        | 4A 45
        P  427B: BY3 := 3B                            | 06 03
        P  431B: BI TEST #DCLC+37777777740B(W3)       | 41 E2 <D:2304B>
        P  437B: IF =  GO 4B                          | C4 04
        P  441B: W SET1 B.24B:S                       | 4D 45
        P  443B: W MOVE B.24B:S,#DCLC+37777777774B    | 1A 45 C4 <D:2340B>
  27  odds OR evens =: n3
        P  452B: W STZ B.24B:S                        | 4A 45
        P  454B: W2 := B.24B:S                        | 0D 45
        P  456B: BY1 := #DCLC+37777777740B(W2)        | 04 E1 <D:2304B>
        P  464B: BY1 OR #DCLC+37777777750B(W2)        | FC 98 E1 <D:2314B>
        P  473B: BY1 =: B.34B(W2)                     | 1C D5 1C
        P  476B: W LOOPI B.24B:S,7B,-22B              | BF 45 07 EE
        P  502B: BY BMOVE B.34B:S,#DCLC+37777777760B,10B | FD 20 47 C4 <D:2324B> 08
  28  odds =: n3
        P  513B: BY BMOVE #DCLC+37777777740B,#DCLC+37777777760B,10B | FD 20 C4 <D:2304B> C4 <D:2324B> 08
  29  i INSERT n3
        P  530B: W3 := #DCLC+37777777770B             | 0E C4 <D:2334B>
        P  536B: BI SET1 #DCLC+37777777760B(W3)       | FC 86 E2 <D:2324B>
  30  dset (mon, wed) =: u
        P  545B: W MOVE #DCLC+37777775434B,#DCLC+37777777730B | 1A C4 <D:2344B> C4 <D:2274B>
```

Pattern:

- `value IN set`: the value into a register, `BI TEST set(Wn)` (`41`, data type `BI`, the set
  post-indexed by the member number), then `IF = GO` / store as for any relation.
- `INSERT`: `BI SET1 set(Wn)` (`FC 86`). `REMOVE`: `BI STZ set(Wn)` (`FC 85`).
- Sets of 4 bytes: `OR`, `AND`, `XOR` and the store are the word instructions on the whole set.
  `NOT` is `W4 INV` and then `W4 AND mask` with the mask of the valid members as a word constant
  (`FE 00 00 00` for 7 members).
- Sets of 8 bytes: `OR` is a loop over the bytes (`W STZ temp`, `BY1 := a(W2)`, `BY1 OR b(W2)`,
  `BY1 =: result-temp(W2)`, `W LOOPI temp,7B,back`) into an 8-byte temporary that is then block
  moved to the target. The store is `BY BMOVE a,b,10B`.
- Set compare (`=`, `<=`) is a byte loop too, also for the 4-byte sets (`LOOPI ... 3B`).
- A set constant in a statement (`dset (mon, wed)`) is a word in the data area after the code.

## 10. Can `nd500-as` write these?

Tested: every line below was assembled on its own with `nd500-as` (in a scratch directory outside
the repository, with a data part that defines `stack` (1204 bytes), `a`, `b`, `c` (one word each)
and code labels `L1` on the line and `L2` after it) and the bytes of the text were read from the
object file. The address bytes differ from the compiler's (other layout); everything else is to
be compared with the patterns above.

Stores, add, compare, jumps, entry, exit, call:

```text
w move $5,a                  => 1A 05 C4 00 00 04 B4
w move $3,a                  => 1A 03 C4 00 00 04 B4
w1 := a                      => 0C C4 00 00 04 B4
w1 + $4                      => 54 04
w1 =: b                      => 20 C4 00 00 04 B8
w1 + b                       => 54 C4 00 00 04 B8
w set1 a                     => 4D C4 00 00 04 B4
w stz a                      => 4A C4 00 00 04 B4
w incr a                     => 4F C4 00 00 04 B4
w decr a                     => 51 C4 00 00 04 B4
w add2 a,$5                  => 53 C4 00 00 04 B4 05
w add2 a,b                   => 53 C4 00 00 04 B4 C4 00 00 04 B8
w move $63,a                 => 1A CD 3F C4 00 00 04 B4
w move $-1,a                 => 1A 3F C4 00 00 04 B4
w move $128,a                => 1A CE 00 80 C4 00 00 04 B4
w move $100000,a             => 1A CF 00 01 86 A0 C4 00 00 04 B4
w move b.20,a                => 1A 45 C4 00 00 04 B4
w move $5,b.20               => 1A 05 45
w move b.20,b.28             => 1A 45 47
by move $3,b.36              => 19 03 49
by move $4,b.30              => 19 04 C1 1E
h move $3,b.28               => FC 14 03 47
ents $20                     => B8 14
ents $20:w                   => B8 CF 00 00 00 14
ret                          => 80
retk                         => 81
if k ret                     => 9D
call L2,$0                   => C3 00 00 00 06 00
call L2                      => FAILED - too few operands, should be at least 2
r := b.8                     => 18 42
w move $7,r.20               => 1A 07 85
w set1 r.20                  => 4D 85
w1 =: r.36                   => 20 89
w comp2 a,$1                 => 2E C4 00 00 04 B4 01
w comp2 a,b                  => 2E C4 00 00 04 B4 C4 00 00 04 B8
w test a                     => 44 C4 00 00 04 B4
if >< go L2                  => C7 00 03
if = go L2                   => C5 00 03
if > go L2                   => C9 00 03
if < go L2                   => CB 00 03
if >= go L2                  => CD 00 03
if <= go L2                  => CF 00 03
go L2                        => C2 00 00 00 05
if >< go L2:h                => C7 00 03
go L2:h                      => C1 00 03
w loopi a,$10,L1             => BF C4 00 00 04 B4 0A 00
w loopd a,$1,L1              => FD 25 C4 00 00 04 B4 01 00
init stack,$20,$1204         => DC 00 00 00 00 14 CE 04 B4
init stack,$20:w,$1204:h     => DC 00 00 00 00 CF 00 00 00 14 CE 04 B4
clrk                         => FE 03
jumpg b.32                   => B4 48
jumpg a(r1)                  => B4 E0 00 00 04 B4
entd                         => 9C
l =: b.32                    => FD C0 48
w move a(r1),c               => 1A E0 00 00 04 B4 C4 00 00 04 BC
w1 := ind(b.20)(r2)          => 0C E5 14
w move r1.4,c                => 1A F4 04 C4 00 00 04 BC
callg a,$0                   => B5 C4 00 00 04 B4 00
w stz b.20                   => 4A 45
w incr b.20                  => 4F 45
w1 := $2                     => 0C 02
w1 := $100000                => 0C CF 00 01 86 A0
w move a,b                   => 1A C4 00 00 04 B4 C4 00 00 04 B8
if >< go L2:b                => C6 02
if >< go L2:s                => FAILED - Operand 1 - invalid Data Part Length Specifier
go L2:b                      => C0 02
go L2:s                      => FAILED - Operand 1 - invalid Data Part Length Specifier
w loopi a,$10,L1:h           => E1 C4 00 00 04 B4 0A 00 00
w loopi a,$10,L1:b           => BF C4 00 00 04 B4 0A 00
h loopi a,$10,L1             => FC DF C4 00 00 04 B4 0A 00
call #UTI4,$0                => FAILED - too few operands, should be at least 2
call UTI4,$0                 => C3 00 00 00 00 00
call 0xf8000000,$0           => C3 F8 00 00 00 00
call $0xf8000000,$0          => FAILED - Operand 1 - invalid type
if -k go L2                  => D3 00 03
if -k go L2:b                => D2 02
if >> go L2                  => D5 00 03
if <<= go L2                 => DB 00 03
w move $5,b.40(r1)           => 1A 05 D4 28
r := $a                      => 18 CF 00 00 04 B4
w1 := $a                     => 0C CF 00 00 04 B4
r := r3                      => 18 D2
w1 := r.0                    => 0C 80
w move r.0,a                 => 1A 80 C4 00 00 04 B4
h move $7,r1.6               => FC 14 07 F4 06
w1 := a(r3)                  => 0C E2 00 00 04 B4
w1 + $-1                     => 54 3F
w loopi b.24,$3,L1           => BF 46 03 00
h move $300,a                => FC 14 CE 01 2C C4 00 00 04 B4
by move $65,a(r4)            => 19 CD 41 E3 00 00 04 B4
```

Everything else that was tried:

```text
by bmove stack,r.24,$12      => FD 20 C4 00 00 00 00 86 0C
h wconv a,r2                 => FD 50 C4 00 00 04 B4 D1
by wconv b.20,r1             => FD 4B 45 D0
w1 * $2                      => 6C 02
w2 - b                       => 61 C4 00 00 04 B8
w2 / b                       => 79 C4 00 00 04 B8
w1 neg                       => 90
w2 neg                       => 91
w1 inv                       => 98
w1 abs                       => FF 08
w1 and b                     => E4 C4 00 00 04 B8
w1 or b                      => A0 C4 00 00 04 B8
w1 xor b                     => A4 C4 00 00 04 B8
w swap b,r2                  => 52 C4 00 00 04 B8 D1
w sha r1,$3                  => FC AD D0 03
w1 ixi a,b                   => FC D0 C4 00 00 04 B4 C4 00 00 04 B8
w1 div4 a,b,r3               => FC 7C C4 00 00 04 B4 C4 00 00 04 B8 D2
w2 * r1                      => 6D D0
w1 clr                       => 84
f1 := a                      => 10 C4 00 00 04 B4
f1 + b                       => 58 C4 00 00 04 B8
f1 =: c                      => 24 C4 00 00 04 BC
d1 := a                      => 14 C4 00 00 04 B4
w fconv a,r1                 => FD 56 C4 00 00 04 B4 D0
bi test a(r1)                => 41 E0 00 00 04 B4
by smove a,b                 => FD 67 C4 00 00 04 B4 C4 00 00 04 B8
w2 laddr a(r1)               => FD 3D E0 00 00 04 B4
by rladdr a(r1)              => FC 5A E0 00 00 04 B4
w1 mulad $4,b.36             => A8 04 49
h1 := a                      => 08 C4 00 00 04 B4
h1 + b                       => FC 38 C4 00 00 04 B8
h1 =: c                      => FC 10 C4 00 00 04 BC
by1 := a                     => 04 C4 00 00 04 B4
by1 =: c                     => 1C C4 00 00 04 BC
bi1 inv                      => FE 10
bi inv r1                    => FAILED - missing register number
w1 clr; w2 clr               => 84 85
by scopa a,b,$0              => FD BE C4 00 00 04 B4 C4 00 00 04 B8 00
w smove b.20,b.28            => FD 69 45 47
w add3 $a,$4,b.24            => FC 69 CF 00 00 04 B4 04 46
w add3 a,$4,b.24             => FC 69 C4 00 00 04 B4 04 46
w sub3 b.44,b.40,b.20        => FC 6E 4B 4A 45
f dconv a,b                  => FD 5C C4 00 00 04 B4 C4 00 00 04 B8
d fconr a,b                  => FE 84 C4 00 00 04 B4 C4 00 00 04 B8
f wconv r1,r1                => FD 5B D0 D0
w dconv r1,r4                => FD 57 D0 D3
d wconv r4,r2                => FD 60 D3 D1
f2 axi r1,$2                 => FC C1 D0 02
h2 div4 a,b,r4               => FC 31 C4 00 00 04 B4 C4 00 00 04 B8 D3
by add2 a,b                  => FC 17 C4 00 00 04 B4 C4 00 00 04 B8
h set1 a                     => FC 88 C4 00 00 04 B4
by set1 b.20                 => FC 87 45
h stz a                      => 49 C4 00 00 04 B4
by stz a                     => 48 C4 00 00 04 B4
by decr a                    => FC 8C C4 00 00 04 B4
h incr a                     => 4E C4 00 00 04 B4
bi set1 a(r4)                => FC 86 E3 00 00 04 B4
bi stz a(r1)                 => FC 85 E0 00 00 04 B4
by1 =: b.28(r2)              => 1C D5 1C
w2 := $L2                    => 0D CF 00 00 00 06
by wconv r.4,r1              => FD 4B 81 D0
h wconv r.6,r2               => FD 50 C9 06 D1
h1 =: r.6                    => FC 10 C9 06
w1 laddr r.8                 => FD 3C 82
w3 laddr r1.8                => FD 3E F4 08
by4 laddr a(r2)              => FE 27 E1 00 00 04 B4
by bmove r.0,r2.0,$8         => FD 20 80 F5 00 08
by bmove a,b,$32             => FD 20 C4 00 00 04 B4 C4 00 00 04 B8 CD 20
w1 comp b                    => 34 C4 00 00 04 B8
f1 comp b                    => 38 C4 00 00 04 B8
d4 comp b                    => 3F C4 00 00 04 B8
by1 comp r3                  => 30 D2
by comp2 a,b                 => 2D C4 00 00 04 B4 C4 00 00 04 B8
f move a,r.36                => 1B C4 00 00 04 B4 89
f stz a                      => 4B C4 00 00 04 B4
d stz r.28                   => 4C 87
f move $5,a                  => 1B 05 C4 00 00 04 B4
f1 / $0                      => 7C 00
f1 neg                       => 94
f2 abs                       => FF 0D
d3 * b                       => 76 C4 00 00 04 B8
h sha r4,$2                  => FC AC D3 02
w sha r2,r4                  => FC AD D1 D3
w sha r2,by4                 => FAILED - syntax error
h1 neg                       => FE 0C
by3 abs                      => FF 02
h swap b,r1                  => FC BF C4 00 00 04 B8 D0
w3 := b.20                   => 0E 45
w4 =: b.20                   => 23 45
w1 * $-4                     => 6C 3C
w and r4,b                   => FAILED - missing register number
w4 and b                     => E7 C4 00 00 04 B8
w4 and $0xfe000000           => E7 CF FE 00 00 00
w4 inv                       => 9B
w1 or b.24                   => A0 46
by3 and r1                   => FC 92 D0
by1 or a(r2)                 => FC 98 E1 00 00 04 B4
w2 := 11                     => 0D C4 00 00 00 0B
by3 := $3                    => 06 03
```

A whole file. `tests/oracle/gen/GEN33.PLNC` is:

```text
   1  MODULE gen33
   2  INTEGER ARRAY : stack(0:300)
   3  INTEGER : g, h
   4  ROUTINE VOID,VOID (INTEGER) : r1(p)
        P    0B: ENTS +0B                             | B8 CF 00 00 00 18
   5  p =: g
        P    6B: W MOVE B.24B:S,#DCLC+37777777770B    | 1A 45 C4 <D:2264B>
   6  ENDROUTINE
        P   15B: RET                                  | 80
   7  PROGRAM : main
        P   16B: INIT #DCLC+37'777775504B,+0B,2264B   | DC <D:0B> CF 00 00 00 14 CE 04 B4
   8  INISTACK stack
   9  r1(7)
        P   33B: R := B.10B:S                         | 18 42
        P   35B: W MOVE 7B,R.24B:S                    | 1A 07 85
        P   40B: CALL #PCLC+37'777777737B,0B          | C3 <P:0B> 00
        P   46B: IF K  RET                            | 9D
  10  3 =: g
        P   47B: W MOVE 3B,#DCLC+37777777770B         | 1A 03 C4 <D:2264B>
  11  g + 4 =: h
        P   56B: W2 := #DCLC+37777777770B             | 0D C4 <D:2264B>
        P   64B: W2 + 4B                              | 55 04
        P   66B: W2 =: #DCLC+37777777774B             | 21 C4 <D:2270B>
  12  IF g = 1 THEN
        P   74B: W COMP2 #DCLC+37777777770B,1B        | 2E C4 <D:2264B> 01
        P  103B: IF >< GO 13B                         | C6 0B
  13  2 =: h
        P  105B: W MOVE 2B,#DCLC+37777777774B         | 1A 02 C4 <D:2270B>
        P  114B: GO 11B                               | C0 09
  14  ELSE
  15  3 =: h
        P  116B: W MOVE 3B,#DCLC+37777777774B         | 1A 03 C4 <D:2270B>
  16  ENDIF
  17  ENDROUTINE
        P  125B: CALL 37'0B,0B                        | C3 F8 00 00 00 00
  18  ENDMODULE
```

This assembly text, written by hand:

```text
# hand-written match for tests/oracle/gen/GEN33.PLNC
        .data
stack:  .space 1204
g:      .long 0
h:      .long 0
        .text
rone:   ents $24:w
        w move b.20,g
        ret
main:   init stack,$20:w,$1204:h
        r := b.8
        w move $7,r.20
        call rone,$0
        if k ret
        w move $3,g
        w2 := g
        w2 + $4
        w2 =: h
        w comp2 g,$1
        if >< go L1:b
        w move $2,h
        go L2:b
L1:     w move $3,h
L2:     call 0xf8000000,$0
```

assembles with `nd500-as` to these text bytes (addresses left as the assembler numbered them):

```text
b8 cf 00 00 00 18 1a 45 c4 00 00 04 b4 80 dc 00
00 00 00 cf 00 00 00 14 ce 04 b4 18 42 1a 07 85
c3 00 00 00 00 00 9d 1a 03 c4 00 00 04 b4 0d c4
00 00 04 b4 55 04 21 c4 00 00 04 b8 2e c4 00 00
04 b4 01 c6 0b 1a 02 c4 00 00 04 b8 c0 09 1a 03
c4 00 00 04 b8 c3 f8 00 00 00 00 00
```

That is byte for byte what the real compiler emitted (86 bytes; the last `00` is padding), with
the four address bytes of each `<D:...>` and `<P:...>` aside.

### What has to be written in a special way

| Real compiler | Plain `nd500-as` text gives | Text that gives the compiler's bytes |
|---|---|---|
| `ENTS` with a word constant, `B8 CF 00 00 00 18` | `ents $24` gives the short form `B8 18` | `ents $24:w` |
| `INIT addr,+24B,2264B` = `DC` addr `CF 00 00 00 14 CE 04 B4` | `init stack,$20,$1204` gives `14` and `CE 04 B4` | `init stack,$20:w,$1204:h` |
| jump with one-byte distance, `C6 0B`, `C0 09` | `if >< go L` gives the two-byte form `C7 ..`; `go L` gives the four-byte form `C2 ....` | `if >< go L:b`, `go L:b`; `:h` for the two-byte form. The back end has to work out itself which one fits. |
| `W LOOPI` with two-byte distance, `E1` | default is the one-byte form `BF` | `w loopi a,$10,L:h` |
| register operand `W1`, `BY4` | - | written `r1`..`r4` for every width (`w sha r2,r4` for `W SHA W2,BY4`) |
| address used as a value, `0D CF <addr>` | - | `w2 := $a` (data) and `w2 := $L` (code) |
| the program end `C3 F8 00 00 00 00` | - | `call 0xf8000000,$0` |
| a routine named like a register | `call r1,$0` is an error (`r1` is a register) | pick label names that are not `r1`..`r4`, `b`, `r`, `l` |

### What `nd500-as` could not express

| What the real compiler emits | What happens | Bytes |
|---|---|---|
| A call to a library routine whose name starts with `#`: `CALL #UTI4,0B` (NRF `REF "#UTI4"`) | `#` starts a comment in `nd500-as`, so `call #UTI4,$0` is read as `call` with no operands ("too few operands"). A name without `#` assembles. The object file therefore cannot carry the names `#UTI4`, `#UTBY`, `#FATA` ... as written; whatever turns the object into NRF has to map the names. | `C3` + 4 address bytes + `00` |
| Choosing the short or long jump by itself | not done: the size is fixed by the suffix (or the default) | `C6 dd` / `C7 dd dd` |

The other FAILED lines in the lists above are spellings the assembler does not take; a spelling
that works stands beside each (`call L2,$0`; `:b` in place of `:s`; `call 0xf8000000,$0`;
`bi1 inv`; `w sha r2,r4`; `w4 and b`). Not tried with `nd500-as`: the NRF side of things - `MSA`,
`DEF`/`DDF` for exported names, `REF`/`DRF`, and whether its object file keeps data and code
addresses apart the way `ADA`/`APA` groups do. That belongs to the converter, not the assembler.

## 11. Runtime library entry points seen

Every name the compiler referenced in the probes (NRF `REF` groups; found by dumping every
`GENnn.NRF`):

| Name | Construct | Probes |
|---|---|---|
| `#UTI4` | `OUTPUT` of an integer of any width, and of a BYTE | GEN07, GEN09, GEN20, GEN24, GEN28, GEN29, GEN32, GEN34, GEN35 |
| `#UTBY` | `OUTPUT` of BYTES (variable or literal) | GEN03, GEN24, GEN28, GEN35 |
| `#UTBO` | `OUTPUT` of a BOOLEAN | GEN24 |
| `#UTRE` | `OUTPUT` of a REAL | GEN24, GEN25 |
| `#INI4` | `INPUT` of an INTEGER | GEN28 |
| `#INBY` | `INPUT` of BYTES | GEN28 |
| `#FATA` | `ASSERT` that fails, when the routine has no `ON ASSERTFALSE` handler | GEN19 |
| `#DEMAND` | `NEW type` (space from the stack) | GEN23 |
| `#NEW` | `NEW type IN array` | GEN23 |
| (no name) `CALL 37'0B,0B` | `ENDROUTINE` of the main program | every probe |

Not library calls, though they might be expected to be: `**` (`IXI`, `AXI`), `MOD` (`DIV4`),
`SHIFT` (`SHA`), `ABS`, string move and compare (`SMOVE`, `SCOPA`), block move (`BMOVE`), set
operations, `CONVERT`, `INISTACK` (`INIT`, `ENTM`), routine entry and exit - all are single
instructions or in-line code.

## 12. Findings that matter for the back end

1. **The compiler remembers register and variable contents across statements** (4.6) and leaves
   out loads. It also picks its registers by a rule that depends on what they hold. Emitting the
   same bytes means copying both.
2. **Real literals are wrong in this lane** (9.1).
3. **Jump sizes are chosen by the compiler** (6.2); `nd500-as` does not choose.
4. **Calls with a handler in force look different** (`IF -K GO`, `CALL handler` after every
   call, 6.7), and handlers, list-`FOR` bodies and nested routines are all the same thing: an
   `ENTD` subroutine inside the frame of the routine around it.
5. **A stored relation is not short-circuit, the same relation in an `IF` is** (section 5).
6. **A record variable is not aligned** in the data area (1.2), and a set is 4 or 8 bytes where
   the User Guide's formula gives 1 and 6.
7. **`OUTPUT` picks its routine from the value's type**, never from the format (section 8).
8. **A constant array index is still loaded into a register** (7.1); `FOR` start constants are
   stored with `BY WCONV` (6.5); the last `INCASE` group still jumps to the next instruction
   (6.3). These are not needed for a correct program, only for the same bytes.
9. **String literals are never shared**: each use emits the text and its descriptor again (1.4).

## 13. Not yet measured

- The exact rule by which a register (W1..W4) is picked for a new value, and the full list of
  what makes the compiler forget a remembered value (seen: `IF`, a label; not tested: loops,
  `CASE`, calls for W2..W4, stores through pointers and array elements).
- Where the short negative constant form ends; jumps longer than 32767 bytes. (The distances at
  which a jump changes form are measured: 6.2.)
- Alignment of a record variable after other kinds of element, records inside records, arrays of
  records with odd sizes, `BITS`, PACKED arrays, sets of 9..32 and of more than 64 members.
- What `CALL 37'0B,0B` reaches, and what `IF K RET` does in the main program.
- Whether the value slot of a routine is ever written with the out-value (not seen).
- REAL8 as parameter, in-value and out-value in real use (`D1`); REAL literals of any kind (9.1).
- `INLINE`, `SPECIAL` and `REFERENCE` routines; routine families with `ALIAS`; `EXPORT (SYSTEM)`;
  `IMPORT (COMMON)`; nested modules; nested routines deeper than one level; a nested routine with
  an in-value; routine pointers to routines with out-values.
- `ON` with `OVERFLOW`, `RANGEERROR`, `POINTERERROR`, `STACKERROR` (see the traps measurement);
  a handler inside a nested routine; `ERRCODE` used outside a handler.
- `FOR` over a pointer range (`head:link`), over an array with a pointer control variable, over an
  enumeration range, `REVERSE` over a list; `FOR` with INTEGER1 control variable.
- `CASE` on an integer expression, on a range that does not start at 0, with more than 256 values.
- `USING`, `DISPOSE`, `INSERT`/`APPEND`/`REMOVE` on linked lists, `FORCE`, `SIZE`, `SUCC`/`PRED`,
  `MONITOR_CALL`, `OPEN`/`CLOSE`, the inline assembler, macros.
- Arrays of three or more dimensions; index sets that are enumerations; arrays of BYTES
  (`BYTES ARRAY`); array elements of REAL8 and of records inside records.
- `OUTPUT`/`INPUT` with INTEGER2/INTEGER1 targets for `INPUT`, REAL8 values, sets, enumerations,
  several values in one call, and formats other than `I`, `O`, `H`, `A`, `AL`, `B`, `F`, `E`.
- `$` compiler commands that change code generation (range checks, `BOOLEAN` size options,
  library mode, debug mode).
- With `nd500-as`: none of the NRF-level things (10), and no REAL constant operands.

## 14. The probes

`tests/oracle/gen/GEN01.PLNC` .. `GEN35.PLNC`, each with its `.diag` (all: 0 diagnostics) and
`.out`. Run any of them again with
`tools/oracle/run-probes.sh tests/oracle/gen/GENnn.PLNC`; `GEN28` reads two lines of input
(`ORACLE_INPUT`).

| Probe | Topic |
|---|---|
| GEN01 | global simple types: sizes, alignment, start values |
| GEN02 | global arrays, BYTES, records, PACKED record, sets, pointers |
| GEN03 | constants, READ data, string literals and their descriptors |
| GEN04 | the smallest program |
| GEN05 | routines: entry, exit, parameters, WRITE, in-value, RETURN, ERRETURN, calls |
| GEN06 | frame layout with mixed sizes; calls with mixed sizes |
| GEN07 | nested routines |
| GEN08 | arrays, BYTES and records as parameters and in-value |
| GEN09 | EXPORT and IMPORT, two modules |
| GEN10 | integer constants of every size; chains of stores; `:=:` |
| GEN11 | every integer operator |
| GEN12 | nested expressions, register use, temporaries, calls inside expressions |
| GEN13 | INTEGER2, INTEGER1 and mixed sizes |
| GEN14 | relations and Booleans, stored and in `IF` |
| GEN15 | IF / ELSIF / ELSE |
| GEN16 | CASE |
| GEN17 | DO / WHILE / EXITWHILE |
| GEN18 | FOR in all its forms |
| GEN19 | GO, labels, ASSERT |
| GEN20 | ON ROUTINEERROR, ON ASSERTFALSE |
| GEN21 | array and BYTES indexing, sub-arrays, array copy |
| GEN22 | records, record pointers, ADDR, IND |
| GEN23 | NEW, array pointers |
| GEN24 | OUTPUT with the common formats |
| GEN25 | REAL, REAL8, CONVERT |
| GEN26 | sets |
| GEN27 | long jumps |
| GEN28 | INPUT; BYTES compare and store |
| GEN29 | REAL and BOOLEAN out-values, recursion, routine pointer, record out-value |
| GEN30 | what the compiler remembers about registers |
| GEN31 | INTEGER RANGE variables, enumerations |
| GEN32 | FOR with INTEGER2 and local control variables |
| GEN33 | the program matched by hand-written `nd500-as` text |
| GEN34 | STANDARD routines; INISTACK in a routine (`ENTM`) |
| GEN35 | local arrays and BYTES; array bounds from a parameter |

## 15. Packing by bits: RECORD PACKED, BOOLEAN ARRAY PACKED, BITS

Measured 2026-10-12 and 13. The full tables, each row with its probe and the address of the
instruction in the real listing, are `docs/measurements/packed-2026-10-13.md`; this section is
the summary a back end needs. Probes: `tests/oracle/be/PKR06`, `PKR07`, `PKA01` to `PKA03`,
`PKU01` to `PKU11`, `tests/oracle/dcl/PKR01` to `PKR05`, `PKW01` to `PKW03`.

**State (2026-10-13):** the layout is built (`src/planc/fe/layout.inc`), and so is the code of 15.2
and 15.3: `src/planc/be-nd500/packed.inc` (hooked into the register memory, `regs.inc`), with the
same steps for the native program in `src/planc/be-c/packed.inc`. Seven probes are the real
object byte for byte (`PKR01`, `PKR03`, `PKR07`, `PKA03`, `PKW03`, `PKU06`, `PKU09`), three
more run with the real output (`PKR06`, `PKA02`, `PKU07`). What is still refused by name, and
the two places where ours follows the manual and not PLANC-500 G, are 15.4; the list with
its reasons is `BUGS.md` A2.

### 15.1 Layout

A packed record is filled one 32-bit word at a time from the top bit down. A component takes
the bits that hold the larger of its bounds (BOOLEAN 1, INTEGER1 and BYTE 8, INTEGER2 16,
INTEGER 32); one that does not fit starts a new word at the next byte; an array, BYTES or a
record inside starts at the next byte. A component of 8 or 16 bits on a byte of its word, and
one of 32 bits, is plain bytes: `BY2 =: R.0B:S`, `H3 =: R.1B`, `W MOVE 5B,R.1B`.

### 15.2 A component of some bits

The operands are the pack word, the number of the component's lowest bit counted from the
bottom of the word, and the width; a width of 1 takes the single-bit instructions.

```
n =: v.py            W1 := n;  R := address of v;  W1 PUTBF R.0B:S,34B,3B
5 =: lr.py           BY1 := 5B;  W1 PUTBF B.24B:S,34B,3B        (a record in the frame)
TRUE =: v.pz         W2 := 1B;  W2 PUTBI R.0B:S,37B
v.py =: n            W2 GETBF R.0B:S,34B,3B;  W2 =: n           (no widening instruction)
v.ps =: n            W3 GETBF R.0B:S,30B,4B;  W SHA W3,34B;  W SHA W3,-34B;
                     BY WCONV BY3,W2;  W2 =: n                  (a range with a negative bound)
v.pz =: f            W2 GETBI R.0B:S,37B;  W MOVE W2,f
IF v.pz THEN         BY2 := R.0B:S;  BY2 AND 200B;  IF = GO     (the byte and a mask)
IF NOT v.pq THEN     BY2 := R.2B;  BY2 AND 40B;  IF >< GO
NOT v.pz =: f        W2 GETBI R.0B:S,37B;  BI2 INV;  W2 =: f
2 =: pp.py           BY3 := 2B;  W3 PUTBF W2.0B,34B,3B          (the pointer in W2)
6 =: arr(i).py       W2 := i;  W2 * 3B;  BY3 := 6B;  BY RLADDR arr(W2);  W3 PUTBF R.0B:S,34B,3B
```

The value is loaded into a register in the size of the component's type (BY, H, W) and the
bit instruction names the W register of the same number. `nd500-as` knows `getbi`, `putbi`,
`getbf`, `putbf` (its `instrtab.h`); the text our emitter writes is
`w1 putbf r.0,$28,$3` - the bit number and the width as constants.

A range with a negative lowest value gets the digits of the size of that value, or one bit
more than the digits of its highest value when that has more digits ((-1:3) 3 bits,
(-100:128) 9): `pack_width` in `src/planc/fe/layout.inc`, probe `PKW03`. An enumeration component is
handled like a range from 0 (`W1 := 2B; W1 PUTBF R.0B:S,12B,3B`, probe `PKU07`). A start value
of a record sets the bits in the data area (probe `PKU09`).

### 15.3 An element of a row of bits

The operand is the address of the byte bit 0 would lie in, post-indexed by a W register that
holds the index; the data type is BI. The first three lines are the forms a set already has
(section 9.2).

```
TRUE =: pa(i)        W2 := i;  BI SET1 pa(W2)
FALSE =: pa(8)       W4 := 10B;  BI STZ pa(W4)
IF pa(i) THEN        W2 := i;  BI TEST pa(W2);  IF = GO
f =: pa(i)           W3 := i;  W BICONV f,pa(W3)                (measured with a word of the frame as f)
pa(i) =: f           W4 := i;  BI WCONV pa(W4),f
pa(3) AND pa(i)      W3 := 3B;  BI2 := pa(W3);  W4 := i;  BI2 AND pa(W4)
NOT pa(i)            BI2 := pa(W3);  BI2 INV
a(k), a parameter    W1 := k;  BI TEST IND(B.24B)(W1)
la(m), a local       W1 := m;  BI STZ B.24B(W1)
parm(pb), pb(1:16)   W2 := address of pb;  W2 =: R.24B:S;  W SET1 R.30B:S;  W MOVE 20B,R.34B:S
f OR pa(3)           the left side in a register;  BIn OR pa(Wm)   (XOR the same; probe PKU06)
```

### 15.4 Measured and not built, and where ours is not the real compiler's

The real code of each line is section 11 of `docs/measurements/packed-2026-10-13.md`.

```
++ v.py              W2 GETBF R.0B:S,34B,3B;  W2 + 1B;  W2 PUTBF R.0B:S,34B,3B        refused
++ v.ps              ... W3 PUTBF ..;  W SHA W3,34B;  W SHA W3,-34B  (after the store)  refused
n :=: v.py           W2 := n;  W3 GETBF ..;  W2 PUTBF ..                              refused
wr(v.py), WRITE      after the call: BY2 := R.24B:S;  R := v;  W2 PUTBF ..            refused
FOR v.py IN 1:4      GETBF; + 1B; PUTBF; GETBF; H3 COMP 4B; IF <= GO back             refused
ADDR(v.py)           BY2 LADDR R.1B - not the component's byte; no message            refused
v.i2(3), a row       W1 LADDR R.1B;  W1 =: B.24B:S;  W2 := 3B;
  inside a record    BI SET1 IND(B.24B)(W2)                                           refused
pm(n,k), two         W4 := n;  W4 * 12B;  W4 + k;  BI SET1 pm(W4)                     refused
  dimensions
m =: v.py =: n       W1 := m;  W1 PUTBF ..;  W1 =: n      (n gets 13, the component 5)
                     ours: W1 := m;  W1 PUTBF ..;  W1 AND 7B;  W1 =: n   (n gets 5)   differs
w1 = b1, 16 bits     H2 := R.37777777777B        (one byte in front: prints 1 for 258)
  over 8 bits        ours: H := R.0B                                                  differs
```

The two lines marked "differs" are written differences: PLANC-500 G's result is not what the
manual gives (RM 6148 and 6163; RM 4541) and ours follows the manual (`BUGS.md` A2, A18;
probes `PKU08` and `PKR05` on `tests/bytes/OPEN`, in no run-and-compare list).
