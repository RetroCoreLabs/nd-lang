# ndlink - what was measured, and where the design and reality differ

Written 2026-10-11, with the first working `ndlink`. Everything here was read out of real
files or printed by the real ND Linker B01 running in the nd500x emulator. Where a thing was
not measured, it says so. The comments in `src/ndlink/` cite the sections of this page.

Sources named below:

- **LM nnnn** - `ND-860289-2-EN ND Linker User Guide and Reference Manual.md`, line nnnn, in
  the NDInsight repository (`Reference-Manuals/`). Appendix D is NRF, appendix E is the domain
  format, appendix G the link information.
- **the oracle** - `tools/oracle/planc500-oracle.sh`; its output directory `oracle-out/NAME/`
  holds `NAME.NRF` (from PLANC-500 G), `NAME.DOM` (from ND Linker B01) and `link.log`.
- **a hand-made file** - an NRF file written byte by byte for one question, loaded with the
  real linker by typing `LINKER-B01`, `OPEN-DOMAIN "X"`, `LOAD ...`, `CLOSE YES,NO`, `EXIT` to
  `nd500x --monitor --user GUEST --sintran-root ~/ND500USERS`. `CLOSE YES,NO` prints the load
  map and does not run the auto job. The bytes of each such file are given here, so the run
  can be made again.

## 1. What `ndlink` does today

`ndlink -o X.DOM X.NRF -l PLANC-LIB.NRF` loads NRF files the way the manual describes
(appendix D), takes from the library the modules that are needed, and writes a `:DOM` in the
layout ND Linker B01 writes.

Checked against the real linker on every program in `oracle-out` whose last oracle run got
as far as linking (97 programs on 2026-10-11; two more directories held a domain from an
older run than their NRF and were left out):

- **97 of 97**: the file `ndlink` writes has the same length as the real domain and the same
  bytes everywhere except the link information (section 9) - that is the header but for the
  four bytes of the link information size, the program segment, and the data segment with
  the trap area.
- **97 of 97**: run under nd500x, the `ndlink` domain prints the same text and stops after
  the same number of instructions as the real one. (One program, GEN28, reads input; it was
  run by hand with the lines `42` and `hello`, which gives the 1210 instructions and the
  text of the oracle run.)

How to do the comparison again, from the top of the repository on the WSL side, for one
program (the two `awk` ranges are the link information area and its size field):

```
build/src/ndlink/ndlink -o ~/X.DOM oracle-out/TRAP2/TRAP2.NRF -l ~/ND500USERS/SYSTEM/PLANC-LIB.NRF
cmp -l ~/X.DOM oracle-out/TRAP2/TRAP2.DOM | awk '!($1>2105344 && $1<=4202496) && !($1>=213 && $1<=216)' | wc -l
cp --sparse=always ~/X.DOM ~/ND500USERS/GUEST/NDLRUN.DOM
printf 'NDLRUN\nEXIT\n' | timeout 60 ~/repos/nd500x/build/bin/nd500x --monitor --user GUEST --sintran-root ~/ND500USERS
```

The first prints the load lines, the second prints `0`, the last runs the program.

Which library the real link used: `link.log` shows the auto job line
`SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY` and the library's own message `PLANC-LIB-F00`.
`~/ND500USERS/SYSTEM/PLANC-LIB.NRF` and `PLANC-LIB-F00.NRF` are the same bytes (`cmp`).

What is not done is in `BUGS.md` under "ndlink", N1 to N15.

### Choices made, for the owner to confirm or change

- **Own NRF reader, not `libnrf`.** `src/ndlink/nrf.c` is 110 lines and has no path to
  another repository in the build. `libnrf`'s group iterator would have done the same job; its
  `nrf_reconstruct` could not be used because it does not carry out the orders.
- **Step 1 of the design order was not done as written.** The design starts with an a.out
  reader; the task for this step was "one NRF plus the real PLANC library gives a domain", so
  the NRF loader and the library passes (design step 2) were built and the a.out reader was
  not.
- **VERSION / REVISION in the header are `B`, 1**, the bytes B01 writes, not "ours" as the
  design says. `ndlink` writes B01's layout; a tool that looks at these bytes gets a true
  answer about the layout.
- **LINKLOCK is 0.** The manual calls it a random number (LM 8962). B01 under nd500x wrote 0
  in every domain measured. A fixed value makes the output the same for the same input.
- **The sparse layout, not the compressed one.** The design wanted the compressed layout
  (areas packed after the header). No compressed domain was measured, and the sparse layout
  is what makes a byte comparison with the real file possible. On a file system without
  holes the file takes 6.3 MB.

## 2. The load line: segment 1, start at byte 4

`link.log` of TRAP2:

```
NDL(ADV): LOAD TRAP2
Program:........676B P01   Data:..........2154B D01
...
NDL(ADV): SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY
PLANC-LIB-F00
Program:.......3527B P01   Data:..........2254B D01
```

`P01` / `D01` is logical segment 1. The numbers are the load addresses inside the segment,
in octal. Both start at 4 (LM 10962; the manual prints the address as `10000000004B`, one
zero too many - segment 1 byte 4 is `1000000004B` = `08000004H`, and that is the start
address in the real domains). `ndlink` prints the same two numbers after each file.

## 3. The header of a real domain

`xxd -a -l 4096 oracle-out/TRAP2/TRAP2.DOM`, every byte that is not zero:

```
00000000: 0000 0000 4201 f000 0000 0000 0000 0000   LINKLOCK 0, VERSION 'B', REVISION 1, FLAGS F0
00000010: 4000 ...                                  first privilege word 4000H
000000c0: 0000 0000 0000 0000 0000 2000 0000 0000   debug information at 2000H, size 0
000000d0: 0020 2000 0000 00d7 0800 0004 ffff ffff   link information at 202000H, size D7H;
                                                    start 08000004H; restart FFFFFFFFH
000000e0: 0800 04ac 0000 ...                        THA 080004ACH; MTE, OTE, CTE all 0
000000f0: 0000 0000 0000 0000 0000 0000 0000 001f   TEMM2 0000001FH
00000100: ffff fa00                                 TEMM1 FFFFFA00H
00000240: 0000 0000 0000 0000 2000 0002             language mask 20000000H + MSA language 2
00000280: .... .... .... .... .... .... 0040 2000   segment 1, program part at 28CH: LB 402000H
00000290: 0000 0757 1000 2000 ...                   SZ 757H, ATT 10002000H
000002a0: .... .... .... .... 0060 2000 0000 08ac   data part at 2A8H: LB 602000H, SZ 8ACH
000002b0: e100 2000                                 ATT E1002000H
```

Over the 74 domains that existed when this was first checked, the header was the same in
every byte except: the link information size, the start address (six programs start later
than byte 4), THA, the two segment sizes, and in one program (LEX46) the language mask, which
is `A0000000H` because the program pulled an assembly module out of the library.

Points that differ from what the design or the format digest says:

- **FLAGS is `F0H`, not `F8H`.** The "trap block is valid" bit is not set, although THA and
  TEMM are filled in. It fits the manual: only SET-TRAP-CONDITION "sets up a valid trap
  block" (LM 1530), the PLANC auto job has no SET-TRAP-CONDITION, and the area CLOSE
  allocates by itself (LM 7206) does not make the block valid.
- **LINKLOCK is 0**, not a random number (under nd500x; not measured on a real machine).
- **The segment used is number 1**, so its descriptor is the second in the table (28CH), and
  the first (254H) is all zero.
- **FLA, FUA, AFA, MINP, MAXP are all 0.** The design expected FLA/FUA to hold addresses.
- **TEMM** is one bit for every trap of the SET-TRAP-CONDITION list that is not fatal: 9 and
  11 to 36 (LM 7212-7260, 7266). `dom_trap_modification_mask()` works it out from that list
  and gets the measured value.
- **The first privilege word is 4000H.** The manual names two privileges (LM 9018-9019) but
  the drawing that says which bit is which is lost in the copy of the manual; the bit is
  written as measured and not given a name.
- **The trap area is all zero in the file but it counts**: the file is `602000H + data size`
  long and the last 2000B bytes are zero.
- **The data segment is 2000B longer than the data load address**, rounded up to four first
  (section 5).

## 4. The checksum of END

LM 8220-8227 says the checksum is the sum of the bytes "from BEG to END, trailing fields
included" and that the numeric value "contains the checksum in 2's complement form". Which
bytes exactly was measured on the modules of the real libraries that carry a two-byte
checksum (seven in PLANC-LIB-F00, seven in PLANC-LIB-B, one in DEBUGGER-B):

> checksum = sum of every byte from the BEG control byte up to **and including** the END
> control byte, **without** the checksum bytes, cut to NL bytes.

Example, PLANC-LIB-F00: the END group at 3A07H is `12 80 7F`; the bytes from the module's BEG
to that `12` add up to a number that ends in 807FH. `ndlink` checks it and stops on a
mismatch. LEX46 loads two such modules.

## 5. The data address is rounded up to four

Hand-made files (bytes in hex):

```
NDLXA.NRF  0A 00 02  70  89 11  68  18  8B A1 A2 A3  10
           0A 00 02  70  40 02 44 32  89 22  68  28 02 50 32  89 B1  10
NDLXB.NRF  0A 00 02  70  40 02 44 33  89 33  68  28 02 50 33  89 C1  10
```

That is: module 1 loads one data byte (11) and three program bytes; module 2 defines `D2`
in data and loads 22, defines `P2` in the program and loads B1; the second file does the same
with `D3`, 33, `P3`, C1. The real linker:

```
NDL(ADV): LOAD NDLXA
Program:.........10B P01   Data:............11B D01
NDL(ADV): LOAD NDLXB
Program:.........11B P01   Data:............15B D01
P2....7B P01   P3....10B P01   D2....10B D01   D3....14B D01
program segment:  00 00 00 00 A1 A2 A3 B1 C1
data segment:     00 00 00 00 11 00 00 00 22 00 00 00 33 00 00 00
THA 08000010H, data segment size 410H
```

So: the data load address is moved up to a multiple of four **before a module is loaded**
(5 becomes 8 for `D2`, 9 becomes 12 for `D3`), it is **not** moved after the last module
(the linker prints 11B and 15B), and it is moved once more **at CLOSE** before the trap area
(13 becomes 16). The program address is never moved.

The ND Linker manual does not say this. The older ND-500 Loader Monitor manual
(`ND-60.136.04A`, line 6744) has "Before an NRF module is loaded, the load address is
adjusted upwards to a multiple of the address length" for both pointers, with the length
from the third byte of BEG, default 1. B01 does it for data only, by four, with a BEG that
has no third byte. The unit test "measured: data alignment" holds these numbers.

## 6. What the real linker does with undefined entries

`LOAD TRAP2`, `CLOSE YES,NO` (no auto job, so `#UTBY` and `#UTI4` stay undefined):

```
11 undefined entries on current domain.
Undefined entries: 11
#UTBY............../pppp.......60B P01  #UTBY............../pppp......121B P01
...
```

- One entry **per reference**, with the address of the reference.
- The domain is still written. Its program part has ATT `10012000H`: bit 16, "insufficiently
  loaded segment" (LM 9075), is set.
- `ndlink` does not write such a domain; it stops and names the first undefined reference
  the same way (`'#UTBY' at 60B P01`).

## 7. References across modules

Hand-made file, two modules: the first refers to `BA`, `AB`, `AB` (REF) and `DC` (DRF)
before any of them is defined; the second defines `DC` (data), `AB`, `BA`, `CD` (program) and
`ZZ` (data).

```
NDLXC.NRF  0A 00 02  68  18  89 A1  30 02 42 41  30 02 41 42  30 02 41 42  48 02 44 43  10
           0A 00 02  70  40 02 44 43  8C 22 22 22 22  68  28 02 41 42  89 B1
           28 02 42 41  89 B2  28 02 43 44  89 B3  70  40 02 5A 5A  89 33  10
```

The real linker: `AB` 25B, `BA` 26B, `CD` 27B (program), `DC` 4B, `ZZ` 10B (data),

```
program segment:  00 00 00 00 A1 08 00 00 16 08 00 00 15 08 00 00 15 08 00 00 04 B1 B2 B3
data segment:     00 00 00 00 22 22 22 22 33
```

`ndlink` makes the same bytes (unit test "measured: references across modules").

## 8. The fast load vector

**PLANC-LIB-F00** starts with `MSG "PLANC-LIB-F00$"`, then a vector of 95 entries between
the two marks, then 87 modules. Every module has its LIB groups in **data mode** with no
numeric field (`BEG, DMO, LIB ...`), a case the table at LM 8251-8259 calls "not used"; the
real linker treats them as plain conditional symbols.

For TRAP2 the real linker took, in this order, the modules that define `#UTBY`, `#UTI4`,
`#SPASI`/`#ERROR`/`#GETNO`, `#OUTBYT`/`#INBYT`, `MON1`, `MON2` - the order of the vector -
in one pass (it printed the library's message once).

**Two passes**, hand-made library and program (the bytes are in the unit test "measured:
fast load vector"): the vector is A, B, N; the program refers to B; module B refers to A.

```
NDL(ADV): SPECIAL-LOAD NDLXV LIBRARY
LIB-1
LIB-1
Program:.........17B P01
B....11B P01   A....16B P01
program segment:  00 00 00 00 A1 08 00 00 09 BB 08 00 00 0E AA
```

- A is loaded after B: when A's entry was reached in the first pass nobody wanted it.
- The message in front of the vector is printed **once per pass**. TRAP2 printed it once,
  this link twice, so no extra pass is made when no symbol of the vector is wanted any more.

**An entry without a symbol is not loaded.** LM 8397 says: "If an entry in the fast load
vector has N≠0 and no symbol, the module at address N in the NRF file is loaded
unconditionally during the first pass." The same library with a fourth entry that has no
symbol (tried with symbol length 0, and with a symbol of one NUL byte) and points at a
module loading 55: the real linker, with `SPECIAL-LOAD ... LIBRARY`, did **not** load that
module (the program segment was the same as above). Not measured: what plain `LOAD` does
with such an entry, and whether entries after it are still looked at. `ndlink` stops at such
an entry (BUGS.md ndlink N15).

**Not settled by a measurement:** whether a symbol is tested when its entry is reached
(what `ndlink` does) or against a list made at the start of the pass. Both give the same
result for all 97 real links and for the two-pass library above.

## 9. The link information - measured, not written yet

`ndlink` writes an empty link information area (size 0 at 202000H). A real domain with no
symbols has exactly that (a domain from an oracle run of a program that needed nothing from
the library read `link lb 202000 sz 0`). For any program that uses the library the real area
holds the symbols, and `ndlink` differs there: BUGS.md ndlink N14, and three tests that fail
by design.

What the real area looks like (TRAP2, D7H bytes):

```
00202000: 1820 2019 0712 0200 0800 06f5 0000 0000   ELINK 18202019H, SL 7, 12H, 02H, 00H,
00202010: 0000 234f 5554 4259 54                     VAL 080006F5H, SIZ 0, 00 00, "#OUTBYT"
00202019: 1820 2030 0512 0200 0800 01be ...  "#UTBY"
...
002020d3: 0000 0000                                  ELINK 0: the end
002020d7: 0412 0200 0800 072e 0000 0000 0000 4d4f 4e31   left over, see below
```

Per entry, as in appendix G (LM 9255-9325): ELINK (4), SL (1), a byte with NLE/OPER/SAVE,
IDENT = language (1), a flag byte (1), VAL (4), SIZ (4), two reserved bytes, the name.

- **ELINK is an address in the linker's own address space**: `18000000H` + the file offset
  of the next entry. The linker has the domain file mapped as its segment 3. The list ends
  with an ELINK of 0 that stands alone; the size in the header includes those four bytes.
- **Which symbols**: the defined ones (LM 834). Also `#` names. Undefined references are
  written one entry per reference, flag byte 01H, VAL = address of the reference (section 6).
- **The order is by a hash of the name: the exclusive-or of all its bytes, ascending.**
  TRAP2: `#OUTBYT` 22H, `#UTBY` 39H, `#UTI4` 5FH, `#INBYT` 6BH, `#GETNO` 74H, `#SPASI` 7BH,
  `#ERROR` 7BH, `MON1` 7DH, `MON2` 7EH. The four hand-made symbols of section 5 came out
  `P2` 62H, `P3` 63H, `D2` 76H, `D3` 77H; those of section 7 `ZZ` 00H, `AB` 03H, `BA` 03H,
  `DC` 07H, `CD` 07H. All in ascending order, in every run looked at.
- **Names with the same hash come in the order they were defined**: `AB` before `BA`
  although `BA` was referenced first; `#SPASI` before `#ERROR`; `DC` (defined first) before
  `CD`.
- **The flag byte**: 00H program symbol, 06H data symbol (DSYM + DREF of LM 9316-9317),
  01H undefined reference.
- **The byte after SL**: 02H for a program symbol nobody referenced, 06H for such a data
  symbol, 12H / 16H for symbols that were referenced. But `#INBYT`, which nobody references,
  has 12H in TRAP2 and 02H in EXP01, and `CD` above has 12H. The 10H part looks like it is
  left in the memory the entry was put in, from an entry that was there before. Not proved.
- **Left-over bytes after the end of the list.** Each of the eight real domains looked at
  for this has between 16 and 56 bytes after the last ELINK that are not counted in the
  size: one to three whole entries without their first four bytes. They are copies of
  entries of the list (TRAP2: `MON1`; EXP01: `#INBYT` and `MON1`; the run of section 7: `AB`,
  `DC`, `ZZ`), and in the run of section 7 one of them carries an ELINK of `10000018H`, an
  address in another segment of the linker. What leaves them there is not known.

To write this area the same as the real linker, the last two points need the linker's own
table handling, which has to be read out of `LINKER-B01.DOM`. The order, the layout and the
flag byte are known from the above.

## 10. The last module of PLANC-LIB-F00 has no END

`~/ND500USERS/SYSTEM/PLANC-LIB.NRF` is 16350 bytes. Its last module (LIB `FREE_P`, at 3FA9H)
runs to the last byte of the file; there is no END and no EOF group. PLANC-LIB-B is the same
(79 BEG, 78 END).

What the real linker makes of it (a hand-made program with `DRF FREE_P`, then
`SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY`):

- it loads the module without complaint;
- afterwards the data address is **4 higher** than the groups in the file account for
  (`Data: 34B`; the groups end at 30B);
- with one `10H` byte (an END group) added to a copy of the library, the same load gives
  `Data: 30B`.

Two small hand-made files that stop inside a module (after an LDI, and after an LDN) were
loaded as if an END stood there, with nothing extra. So the four extra bytes belong to this
file, read this way, and where they come from is not known. `ndlink` stops when a file ends
inside a module (BUGS.md ndlink N8); a PLANC program that uses `FREE_P` cannot be linked by
it yet. None of the 97 oracle programs does.

Whether the copy of the library in `~/ND500USERS/SYSTEM` is cut short compared with the file
on the original ND disk is not known either.

## 11. Where `docs/ndlink-design.md` turned out wrong

| Design says | Measured |
|---|---|
| 5: FLAGS = `0xF8`, "with a valid trap block" | `F0H`; the trap block is not valid without SET-TRAP-CONDITION (section 3) |
| 5: one used descriptor "at `0x254`" | the descriptor of segment 1 is at `28CH`; `254H` is segment 0, unused |
| 5: the descriptor holds "FLA/FUA" | FLA, FUA, AFA are 0 |
| 4: "program at `0x08000000`", segments start "at virtual 0" | both segments are logical segment 1, addresses `08000000H` + offset; loading starts at offset 4 in both |
| 4: "program and data are each laid out contiguously in load order" | yes, but the data address is rounded up to four before every module and at close (section 5) |
| 5: LINKLOCK random | 0 under nd500x |
| 5: THA / trap area "at the data load address" | at the data load address rounded up to four |
| 2: a link model of modules, sections and fixups, built before any byte is placed | the NRF orders depend on what is already loaded (ADA stores an absolute address, a later FMO + ADI adds to it), so the loader has to place bytes as it reads; only references to undefined symbols wait (`link.h`) |
| 4: `LBB` passes "until a pass defines nothing new" | a further pass only while a vector symbol is still wanted; and the entry without a symbol is not loaded (section 8) |
| 3: NRF `REF` "becomes symbol + numeric" | yes; with NL not 0 it takes NL bytes, not four (LM 8280-8285) |
| 5: "`ndlink` writes the compressed layout by default" | not done: no compressed domain was measured (section 1) |
| 7: fixtures "small" | the NRF is small; the real `.DOM` is 6.3 MB long because of the holes (two are checked in under `tests/ndlink/`) |

`NRF-FILE-FORMAT.md` (NDInsight) says AJS may carry a symbol; the manual and the real
library show AJS without a symbolic field (`60 04` at 38DCH of PLANC-LIB-F00, the next group
follows directly).
