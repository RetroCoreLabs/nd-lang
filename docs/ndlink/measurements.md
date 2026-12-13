# ndlink - what was measured, and where the design and reality differ

Written 2026-10-11, with the first working `ndlink`. Everything here was read out of real
files or printed by the real ND Linker B01 running in the nd500x emulator. Where a thing was
not measured, it says so. The comments in `src/ndtools/ndlink/` cite the sections of this page.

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
  the trap area. (Since 2026-10-12 the link information too: 386 of 386 whole files,
  `link-information-format.md` section 9.)
- **97 of 97**: run under nd500x, the `ndlink` domain prints the same text and stops after
  the same number of instructions as the real one. (One program, GEN28, reads input; it was
  run by hand with the lines `42` and `hello`, which gives the 1210 instructions and the
  text of the oracle run.)

How to do the comparison again, from the top of the repository on the WSL side, for one
program (the two `awk` ranges are the link information area and its size field):

```
build/src/ndtools/ndlink/ndlink -o ~/X.DOM oracle-out/TRAP2/TRAP2.NRF -l ~/ND500USERS/SYSTEM/PLANC-LIB.NRF
cmp -l ~/X.DOM oracle-out/TRAP2/TRAP2.DOM | awk '!($1>2105344 && $1<=4202496) && !($1>=213 && $1<=216)' | wc -l
cp --sparse=always ~/X.DOM ~/ND500USERS/GUEST/NDLRUN.DOM
printf 'NDLRUN\nEXIT\n' | timeout 60 ~/repos/nd500x/build/bin/nd500x --monitor --user GUEST --sintran-root ~/ND500USERS
```

The first prints the load lines, the second prints `0`, the last runs the program.

Which library the real link used: `link.log` shows the auto job line
`SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY` and the library's own message `PLANC-LIB-F00`.
`~/ND500USERS/SYSTEM/PLANC-LIB.NRF` and `PLANC-LIB-F00.NRF` are the same bytes (`cmp`).

What is not done is in `BUGS.md` under "ndlink", N1 to N17.

Since the second step `ndlink` also takes the object files of the nd500-as assembler, which
is how the programs of our own compiler get linked: section 12.

### Choices made, for the owner to confirm or change

- **Own NRF reader, not `libnrf`.** `src/ndtools/ndlink/nrf.c` is 110 lines and has no path to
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
- **The sparse layout by default; the compressed one with `--compress`.** CLOSE in ND Linker
  B01 writes the sparse layout; the compressed one is made afterwards by the service
  program's COMPRESS command, a separate step (LM 3906-3945). So `ndlink` writes the sparse
  file by default, as the real linker does, and the file COMPRESS leaves with `--compress`
  (section 15). On a file system without holes the sparse file takes 6.3 MB.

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

**This could not be repeated on 2026-10-12, and the paragraph above is wrong.** Three new
libraries written by hand (`tests/ndlink/order`: NUONE, NUTWO, NULAST - the bytes are in
that folder), each loaded with `SPECIAL-LOAD ... LIBRARY` and with `LOAD`: the module of an
entry with symbol length 0 IS loaded, in the first pass, and an entry behind it is read
and its module loaded too; both commands give the same domain file. That is what LM 8397
says and what the routine of the LBB group does (B01 2470F-24725: a name the table does
not hold, symbol length 0, and the cell 26184H still 0 - it is set at the end mark and
cleared when a file is opened for loading). An entry with a symbol of one NUL byte is to
that routine a name nobody refers to, and is passed over - that half of the old
measurement agrees. The library of the old measurement was not kept, so what was wrong
with it cannot be said. The same routine showed when another pass is made: at the end
mark (known by the number -1 alone), if any name of the whole table is undefined AND a
module was loaded in this pass. `ndlink` does all of it now (`load_by_vector`).

**Not settled by a measurement:** whether a symbol is tested when its entry is reached
(what `ndlink` does) or against a list made at the start of the pass. Both give the same
result for all 97 real links and for the two-pass library above.

## 9. The link information - the first measurements

**This section is the state of 2026-10-11 and is kept as it was written. The area is
understood and written since 2026-10-12: `link-information-format.md` is the page to read.**
Two things below turned out otherwise: inside one chain the order is ascending VALUE, not
the order of definition; and the "bit that differs" and the "left-over bytes" both come from
the blocks of the linker's table being used again and from its moving 274 bytes per entry.

On 2026-10-11 `ndlink` wrote an empty link information area (size 0 at 202000H). A real
domain with no symbols has exactly that (a domain from an oracle run of a program that needed
nothing from the library read `link lb 202000 sz 0`).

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

**Found on 2026-10-12.** The four bytes are the last group of the module counted twice.
Two traces of the real linker under nd500x were laid side by side - the load above, and the
same with one END byte added to a copy of the library - as lists of every instruction that
ran with the number of times it ran. No instruction ran only without END; the END routine
(B01 22CE7) ran once less, and two instructions once more: `W1 := 3; RETK` at 1D7D2, the
answer "end" of the routine that reads a control byte when the file position is at the
file's length (cells 27228H and 27224H; the file is read through a segment). The trace
behind that point: the handler of the vector entry (24757) takes the 3, puts the file
position back to where the vector stood (457H), and returns into the group executor,
which does what it does after every group - `W3 := load address of the mode in use; W3 +
table[control byte]; store` (1E0D4-1E0F8). The control byte cell (265BCH) read back 8CH,
the `LDI NL=4` that ends the module, and the data load address went from `08000014H` to
`08000018H`. The table (261B8H in the data segment of `LINKER-B01:DOM`, 256 words) read
out of the file: REF, LRF, DRF: NL, or 4 for NL 0; LDI, ADI: NL; APA, ADA: 4; all others 0.
With an END the cell holds the END's control byte and the table gives 0.

Checked with six libraries written by hand - a vector and one module `LIB ZZ, DEF ZZ, LDI
11` with the tail `LDI 31 32, END` / `LDN 21 22` / `LDI 31 32` / `REF ZZ` / `APA 0` /
`DMO, LDI 41 42 43`, the last five running to the end of the file - loaded behind `BEG, LDI
A1, REF ZZ, END`: program 14B, 14B, 16B, 22B, 22B, and 12B with data 12B. `ndlink` writes
the same six files and the one with the real library (`tests/ndlink/order`: NVEND, NVLDN,
NVLDI2, NVREF, NVAPA, NVLDI3, N8; `src/ndtools/ndlink/link.c`, "A MODULE THAT ENDS WITH THE FILE").
The two small files of the first measurement had no vector: there the end of the file is
met by the loop that reads the file itself, not by the handler of a vector entry
(`BUGS.md` N8, what is left).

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
| 5: "`ndlink` writes the compressed layout by default" | the real linker writes the sparse layout at CLOSE; the compressed one is the separate COMPRESS command. `ndlink` writes sparse by default, compressed with `--compress` (section 15) |
| 7: fixtures "small" | the NRF is small; the real `.DOM` is 6.3 MB long because of the holes (two are checked in under `tests/ndlink/`) |

`NRF-FILE-FORMAT.md` (NDInsight) says AJS may carry a symbol; the manual and the real
library show AJS without a symbolic field (`61 04` at 38DCH of PLANC-LIB-F00: control byte
`61` = number 14 octal, NL 1, numeric byte `04`; the next group, `A1 04`, follows directly -
an earlier version of this line said `60 04`, which was a typo). Checked again 2026-10-12 over
the 53 AJS groups of PLANC-LIB-F00, PLANC-LIB-B and COBOL-85-LIB (the stream read to the end
of each file with no symbolic field; read WITH one, illegal control numbers (34 to 37 octal)
and NUL groups appear in the stream). The ND Linker manual's own table (LM 8452) gives AJS
only a numeric field. Report of the check: section 17 below.

Run on the real linker 2026-10-12 (section 17.3 below, `tools/oracle/docfacts`): a
hand-made `BEG, LDI 11, AJS 4, LDI 22, END` links and puts 22 four bytes behind the 11; `AJS -2`
puts the next byte two back; an AJS written WITH a symbolic field is refused (`"4" in module AA is
illegal control byte`). LRF: `LRF BB` in one module and `DEF BB` in the next gives the same program
bytes as `REF BB`, so the zero the manual speaks of is only the state of a place that waits.
The END checksum is NOT checked by B01: the right sum, the two's complement, the sum plus one and
no checksum all link without a message, and a library module with one changed code byte and its old
checksum links too. What the stored bytes are stays a fact of the real files (section 4).

## 12. Object files from nd500-as, and how they are put into a domain

Our compiler writes assembly text; `nd500-as` (pcc-nd500 tool chain) turns it into an object
file in its own "a.out" format. `ndlink X.o -l PLANC-LIB.NRF` loads such an object like one
NRF module. Sources: `src/include/nd500/a.out.h`, `src/nd500-as/pass2.c` and
`src/nd500-ld/ld.c` in the pcc-nd500 repository, and the dumps below.

### What nd500-as writes

`LEX22.o` (from `tests/oracle/lex/LEX22.PLNC`), `xxd`:

```
00000000: 0000 0109 0000 0046 0000 034c 0000 0000   magic 0411, text 46H, data 34CH, bss 0
00000010: 0000 006c 0000 0004 0000 0038 0000 0008   symbols 6CH, entry 4, text relocations 38H,
                                                    data relocations 8
00000020: dc00 0000 00cf 0000 0014 ce03 240c 0320   text: INIT 0, 14H, 324H ...
...
000003b0: .... 0000 0001 0000 0640 0000 0011 0000   text relocations from 3B2H
...
000003e0: .... .... .... .... .... 0000 0340 0000   data relocation at 3EAH: 00000340 00000640
000003f0: 0640 0000 0004 0600 0000 0000 0328 ....   symbols from 3F2H: name 4, type 06, value 328H
```

- Every number is stored most significant byte first. The header is eight 32-bit numbers;
  the magic is 0411 octal (`IMAGIC`), so the file starts `00 00 01 09`.
- **`a_entry` is always 4** (`pass2.c`: `hdr.a_entry = 4`). It says nothing about where the
  program starts.
- Text and data sizes are rounded up to an even number with one zero byte: LEX22 has 69
  bytes of code and a text size of 70.
- **Data addresses count from the start of the object's data, not from the end of its
  text.** `d_A` is the symbol `type 06 value 328H` and lies 328H bytes into the data;
  `INIT d_STACK` has the field `00 00 00 00`. In the classic a.out format the same symbol
  would have the value text size + 328H. So the object already keeps two address spaces
  apart, as a domain does.
- A relocation is 8 bytes: the offset of the field in its own segment, then one word with
  the symbol number in the upper 24 bits, then "relative" (1 bit), length (2 bits: 2 means
  four bytes), "external" (1 bit) and four unused bits.
- **Not external** (`...0640`, `...0440`): the "symbol number" is the TYPE of the segment
  the field refers to, 4 text or 6 data (7 when the symbol is global), and the field holds
  the offset in that segment. nd500-as writes this for every symbol the object defines
  itself, global or not (`pass2.c`, proc_rel_file).
- **External** (`...0250` in LEX22: symbol 2, `ndlib_UTI4`): the number is an index into
  the symbol table, the symbol is undefined there (type 01), and the field holds what is to
  be added to its value (0, or 8 for `ext+8`).
- The string table starts with its own size, which counts those four bytes.

One hand-written file was assembled to see every kind at once (the object's bytes, with
each part named, are in `src/ndtools/ndlink/tests/test_aout.c`):

```
        .data
dat0:   .long 7
dat1:   .long lab1, dat0+2, ext+8, ext
        .globl gdat
gdat:   .long 1
        .text
        .globl planc_start
planc_start:
        w1 := dat1
lab1:   w1 := gdat
        call ext,$0
        call lab1,$0

text relocations:  at 2 type 6 (data)   at 8 type 7 (data, global)   at 13H type 4 (text)
                   at 0DH external, symbol 4 (ext)
data relocations:  at 8 type 6 (dat0+2: field 2)   at 4 type 4 (lab1: field 6)
                   at 0CH external ext (field 8)   at 10H external ext (field 0)
```

All relocations in all objects looked at (this one and the 35 objects the end-to-end
test assembles) are four bytes long and not relative. Relocations are not sorted by address.

### How each kind goes into the domain

The rule is nd500-ld's (`ld.c`, load2td): the number in the field, plus where the thing it
refers to was loaded. In a domain the program segment and the data segment are two address
spaces, both logical segment 1 (section 2):

| Relocation | The field becomes |
|---|---|
| not external, type text (4, 5) | field + the PROGRAM address where this object's text was loaded |
| not external, type data (6, 7) | field + the DATA address where this object's data was loaded |
| not external, absolute (2, 3) | unchanged |
| external | field + the value of the symbol - a program address or a data address, whichever the symbol is. If it is not defined yet the place waits, like an NRF `REF` |

It makes no difference whether the field itself sits in the text or in the data: a `.long
lab1` in the data gets a program address.

The object is placed like one NRF module: text at the program load address as it stands,
data at the data load address rounded up to four (section 5), both in one piece. For LEX22
alone that is text at `08000004H` and data at `08000004H`; `INIT d_STACK` becomes
`DC 08 00 00 04`, the same bytes the real compiler's object gives (section 3 of the TRAP2
dump: `dc08 0000 04cf ...`).

Three things an NRF module says and an nd500-as object does not:

- **The main start address.** The global text symbol `planc_start` is taken as the MSA
  (`src/planc/be-nd500/emit.c`). It is not entered in the symbol table.
- **Names with `#`.** nd500-as takes `#` as the start of a comment, so the emitter writes
  `ndlib_UTI4` for the library routine `#UTI4`. `ndlink` turns a leading `ndlib_` into `#`,
  for undefined and for defined global symbols.
- **The language.** The domain header wants the language of every module and of the MSA.
  The object has none. `ndlink` counts it as PLANC unless `--language` says otherwise; with
  that the header of a domain made from our compiler's object has the same language word
  as a real PLANC domain (`20000002H`).

Not done, and stopped with a message: bss, common symbols, global absolute symbols
(BUGS.md ndlink N16); one- and two-byte and relative relocations (N17).

### Does it work

The end-to-end test (`e2e_nd500`, `src/ndtools/ndlink/tests/e2e_nd500.c`) compiles, assembles, links
and runs 36 probe programs and compares what each prints with the `.out` file from the real
tool chain. On 2026-10-11: 34 print the same. Two do not, and neither is the linker's doing:

- **LEX19** - a string literal that runs over a line end. The real compiler keeps the CR of
  the line end in the string: its object holds `61 62 63 0D 64 65 66` ("abc", CR, "def",
  seven bytes; `oracle-out/LEX19/LEX19.NRF` at 89H). Our compiler's text has
  `.byte 97, 98, 99, 100, 101, 102` and a descriptor with upper bound 5 (six bytes). With
  format `AL9` the real program prints seven characters and two blanks, ours six and three,
  so the line comes out one blank longer once the oracle harness has taken the CR out.
- **DCL10** - `INTEGER : later?` followed later by `INTEGER : later := 7`. The emitter
  writes the label `d_LATER:` twice, and nd500-as ends with a segmentation fault on that
  text.

## 13. Domains closed with undefined names, and domains without a main program (2026-10-12)

Measured on ND Linker B01 under nd500x in a private copy of the SINTRAN root: `LINKER-B01`,
`OPEN-DOMAIN "X"`, `LOAD ...`, `CLOSE`, `EXIT`. The objects and the packed domains are in
`tests/ndlink/order` (`LIST` there); `ndlink_oracle` links the same objects with `ndlink`
and compares the whole file.

**What B01 prints and does.** After the load of `LK02.NRF` alone and the auto job:

```
9 undefined entries on current domain.
Undefined entries: 9
MDBL.............../pppp......225B P01  MDBL.............../pppp......275B P01
MPUT.............../pppp.......55B P01  MPUT.............../pppp......310B P01
MSUM.............../pppp......151B P01
MARR.............../pppp......133B P01  MDAT.............../pppp.......65B P01
MDAT.............../pppp......335B P01  MTWO.............../pppp......217B P01
If you really want to close, try again.
```

and at EXIT `Previous domain will be closed. 9 undefined entries.` - the domain file is
written. The list: first the references to program symbols, then, from a new line, those to
data symbols; each group by name, then by address; two to a line. B01 is an interactive
program and gives no status. `ndlink` prints the first two lines and the list, writes the
domain and ends with status 2.

**The file.**

- One link information entry per waiting place (`link-information-format.md` section 6).
- **At a waiting place stands the number of the reference**: zero for a reference without
  one, and `FF FF FF FC` at program byte 5BH of `LK02.DOM`, where the object has `DRF MARR`
  with the number -4 (element 0 of an array that starts at 1).
- **Bit 16 of the attributes** ("Insuff loaded segment") is set per PART of the segment by
  the KIND of symbol that is waited for - not by where the waiting place lies (in all seven
  every place lies in the program part):

  | Domain | What waits | program part, 294H | data part, 2B0H |
  |---|---|---|---|
  | LK02 | 5 REF, 4 DRF | 10012000H | E1012000H |
  | LK03 | REF LBACK, DRF LHERE | 10012000H | E1012000H |
  | T1404 (oracle) | REF NOBODY, DRF NOWHERE | 10012000H | E1012000H |
  | T1311 (oracle) | one DRF with an empty name | 10002000H | E1012000H |
  | U1 (hand-made: `0A 00 02 18 8A 00 00 30 00 89 00 10`) | one REF with an empty name | 10012000H | E1002000H |
  | U2 (U1 with `30 02 58 58` before END) | that and REF XX | 10012000H | E1002000H |
  | U3 (U1, then a module `0A 00 02 30 02 59 59 10`) | that and REF YY | 10012000H | E1002000H |

  In B01 the routine at `B0008888H` copies one bit per part out of a bit map into bit 16
  (`W2 PUTBI R.8,16`, parts of 28 bytes); how the map is filled was not read to the end.

**No main start address.** `LK05.NRF` (a module that only exports) loaded alone: B01 runs
no auto job for the language (only `LINKER-AUTO:JOB`), says nothing, and writes the domain
with `FFFFFFFFH` in the start address (D8H) and `200000FFH` in the language word (248H):
the PLANC bit, and FFH for the language of the main start address. `LK03.DOM` (no main
program AND two undefined names) has the same two values.

**Not measured:** a waiting place in the data area in the printed list; a name of 19
letters or more there; what "pppp" stands for; what a later session (APPEND-DOMAIN, then a
load that defines the names) does with such a domain; a domain of more than one segment.

## 14. Hand-made files for the open points N1, N2, N5 to N8, N10 to N12 (2026-10-19)

Everything in this section was typed to the real ND Linker B01 under nd500x
(`OPEN-DOMAIN`, `LOAD`, `SPECIAL-LOAD ... LIBRARY`, `CLOSE YES,NO`, `EXIT`) with NRF files
written byte by byte by `tests/ndlink/order/make-f-cases.py`. The whole domain file of each link
is kept in `tests/ndlink/order` (`NAME.packed`, made by `tools/oracle/pack-order-case.sh NAME`) and
`ndlink` writes the same file for 420 of 420 links of that folder (`ndlink_oracle`). The `LIST`
file says which case shows what. "Same as with END" means: the same hand-made file with an END
group added at the end was linked too, and the two domain files were compared byte for byte (those
pairs are not kept, only the file without END).

### N8 - a module with no END, in a file with no fast load vector

The end of the file ends the module as an END group would, with these differences and no others:
the names that start with 1EH stay in the table (a later module's `REF 1EH,"QQ"` finds the
definition; with END it stays undefined: `F1B2`), and no checksum is looked at. The last group
does not count twice (that is the vector case of section 10): the last group LDI, REF, DRF, APA,
REP, or a DMO in front of it gave the same domain as with END (`F1A` to `F1L`). In
`SPECIAL-LOAD LIBRARY` a module that is left out (its LIB names are not wanted) is left out the
same way with and without END (`F1N`, `F1P`, `F1P2`); a LIB that no DEF follows gives no message
and the name stays undefined (`F1O`; LM 8249 says it must be defined). Not measured: a last group
MIS; a checksum.

### A BEG inside a module, and groups behind an END

`BEG` inside a module (LM 8216: "may not be nested") is accepted without a message. It changes
the language of the module (the symbols defined behind it are listed with that language, `ffff`
for language 1 where `pppp` stands for language 2) and sets the bit of that language in the
domain header (byte 248H) in addition to the first one; no pointer, mode or name changes (`F1Q` to
`F1T`). A group behind an END (before the next BEG) is carried out as if the module went on: a
second END changes nothing (`F1V`), an `LDI` loads at the next place (`F1W`), a `DEF` defines
(`F1X`), a `BEG` starts the next module (`F1Y`). A module that ended in data mode, an END, and an
`LDI` behind it (probe `G1`): the byte is loaded into the PROGRAM segment at the offset of the
data load address, and the data load address moves. No domain of it is kept, it is not understood,
and `ndlink` refuses it by name.

### N2 - REP with count 0

`REP` with the count 0 loads the next group, or the next compound group, zero times. The load goes
on behind it (`N2A`, `N2B`). `REP` with NL 0 is the same (`N2E`). The count is an unsigned number:
`REP` with the one byte FFH repeats 255 times (`N2D`: program 404B = 4 + 255 + 1).

### N7 - a symbol defined twice

The first definition stays. The second gives `*** WARNING - Redefinition of AA = 1000000005B
ignored.` (the number is the value the ignored definition would have had, octal, with the letter B)
and nothing else changes (`N7A` in one module, `N7B` in two, `N7E` with a `REF AA` between). A name
defined by `DEF` and again by `DDF` is two symbols and no warning (`N7C`, `N7D`; "Defined entries"
lists `AA ... P01` and `AA ... D01`).

### N6 - REF to a data symbol, DRF to a program symbol

The program symbols (DEF, REF) and the data symbols (DDF, DRF) are two tables. A `REF` is
satisfied only by a `DEF`; against a name that only `DDF` defines it stays undefined, and a later
`DEF` of the name fills it in. The same for `DRF` and `DEF` (`N6A`, `N6B`, `L61` to `L66`).

### N5 - groups over the place of a reference that waits

All of them are carried out like on any other bytes: `ADI` (`N5A`, `N5E`), `LDI` (`N5C`, `N5D`,
`N5G`), `APA` (`N5F`), a second `REF AA` over the same place (`N5J`: two entries), a `REF BB` or a
`DRF BB` over it (`N5B`, `N5K`, `N5H` over half of it: an entry of its own each). In a domain
closed with the name undefined the place keeps the changed bytes. **When the name is defined later,
the symbol value is ADDED to the bytes the place holds then** (`D5A` to `D5Q`): `ADI 5` and `LDI
77` over a place gave `05 77 00 00`, AA = 08000005H made it `0D 77 00 09`. The numeric value of the
reference that ndlink stored is the same thing when nothing was loaded over the place. In `D5O` the
next module overwrote the first byte of the place (EEH) and the file holds `F6 66 00 09`.

### N12 - bytes above the load address, and a program segment never loaded upon

Bytes that groups loaded above the place where the load address ends (free mode, `SLA` or `AJS`
set back) are in the domain file all the same; the size in the header stays the load address
(`N12A` to `N12E`, `N5B`: `Program: 10B`, byte 77H at offset 8). In the data segment the trap area
(400H bytes from the data load address as it stood, before it is rounded up to four) is written as
zero over such bytes (`N12D`). If the program load address never left its first value (4) the
header holds size 0 and the attributes `10000000H` (not "used") and the linker says `Program
segment 1 not loaded upon, segment not allocated.` (`N12G`, `N12K`); a `PMO` of 8 and nothing else
gives size 12 (`N12F`), a `REF` 8 (`N12H`), one byte 5 (`N12I`).

### N10 - the numeric bytes of BEG

The 4th byte is written to the MACHINE byte of the domain header (07H), the 5th to the OSID byte
(08H); with several modules the first non-zero value of each stays: 5 then 9 gives 5, 0 then 9
gives 9, 9 then 0 gives 9 (`N10A`, `N10H`, `N10I`, `N10J`, `N10L`). The 3rd byte (address length 5
tried), the 1st (priority 7 tried) and every byte from the 6th on change nothing and give no
message (`N10B`, `N10D`, `N10F`, `N10G`). Machine values 1, 2, 3, 5, 9, 10, 16, 24, 28, 30, 31 and
64, 100, 127, 128, 255 change only that byte (`V10`, `V31`, `V64`). **32 to 63 (32, 33, 43 to 48, 56
and 63 tried) change the whole layout**: FLAGS 70H instead of F0H, THA 0, data size 0 and the data
part not "used" (`N10V44.NRF`; not built, `ndlink` refuses it by name). Not measured: the BEG of a
module that is left out of a library, and a BEG inside a module with these bytes.

### N11 - SPECIAL-LOAD LIBRARY of a module without a LIB group

The module is carried out group by group until its first `DEF` or `DDF`. If that name is wanted
(referenced, undefined) the module is loaded to its END, whatever its later definitions are. If
not, the load of the module stops there: what came before stays (`LN3`: `LDI 11` is loaded, the
`22` behind the definition is not), and the next module is looked at. A module with no definition
at all is loaded whole (`LN2`, the third module of `LN1`, `LN8`). `LN4` (DEF AA, DEF BB) loads
both, `LN5` (DEF BB, DEF AA) none; a `DDF` counts (`LN6`). `LOAD` of the same file loads all
modules. Not measured: the language bit in the header for a module that stopped at its first
definition.

### N1 - MIS ADD, SUB, MUL, DIV

A `MIS` with the subcontrol 2, 3, 4 or 5 sets an operation that waits for the next `REF`, `LRF` or
`DRF`, whatever comes between (`N1Z`: a `LDI`), and a later `MIS` replaces an earlier one (`N1Q`).
That reference, if its symbol is defined, replaces the four bytes at BP by (those four bytes) op
(the symbol value), as signed 32-bit numbers, and moves BP by four as a `REF` does: `00000010H`
and AA = 08000005H give 08000015H, F800000BH, 80000050H and 0 (`N1A`, `N1S`, `N1M`, `N1D`); -16 / 3
is -5 and -16 * 3 is -48 (`N1H`, `N1I`). It works outside free mode (`N1F`) and is used up by one
reference (`N1Y`). If the symbol is not defined the operation is dropped: the place gets the
numeric value of the reference and waits, with the operation 0 to 3 (add, subtract, multiply,
divide) in the field OPER of the table entry instead of 4 (`N1U`, `N1T`, `N1W`, `N1X`, `N1R`; byte
05B of the entry: 02H, 06H, 0AH, 0EH). A `MIS` followed by no reference changes nothing (`N1E`).
**Division by a symbol whose value is 0 stops the linker** with `*** ND LINKER abortion ***`
(`N1J.NRF`; no domain kept; `ndlink` stops by name). A reference with NL 1 to 3 after a MIS
operation (`N1N.NRF`: `REF NL=1 N=3 AA`, result 08000010H) is not explained (see N19), and refused.
A `LRF` after a MIS ADD (`N1G.NRF`) works like a REF. Every LRF group makes the linker print
`Please report to ND. PUT_NRF: LRF NRF contol group used .` (the message 40CH of BUGS.md N4: it
was missed in the first run of N4; `N4A` shows it twice, one line per LRF; `ndlink` prints it
since 2026-10-19). `N1P` (a PMO between the MIS and the REF) gave the same bytes as
without the PMO and is no evidence either way.

### The printed list of undefined entries, long names (A11)

The name field of an entry of the list is 19 characters wide up to a name of 17 letters (name,
then dots, at least two) and two entries stand on one line. For a name of 18 to 58 letters the
field is 59 wide (name, then dots, at least one), which makes the entry as long as two ordinary
ones: it stands alone on its line, the entry before it is ended and the entry after it begins a
new line. A name of 59 letters or more is cut to its first 57 letters, `+`, one dot. The tried
names had 16, 17, 18, 19, 20, 24, 30, 40, 55, 58, 59, 60 and 70 letters; the text of 8 of them is
kept in `tests/ndlink/order/LONGn.list` and checked by the test `ndlink_long_names`
(`tests/ndlink/long-names.cmake`). The domain files are the same as `ndlink`'s for all 13 names, as
reference and as definition. What "pppp" stands for: not measured.

### What stays open from this round

`LDN` with a two-byte count (`DA 00 02`, then two bytes) loaded NOTHING in the real linker and
`ndlink` loads the two bytes (a hand-made `BEG, DEF AA, LDI 11 22, LDN 2 bytes, END`; with NL=1,
section 10, it works). Not built, not understood; BUGS.md N19b. A `MIS` followed by a reference
with NL 1 to 3. The groups behind an END in data mode (G1). A BEG machine byte of 32 to 63.
APPEND-DOMAIN: BUGS.md A11.

## 15. The compressed layout: what COMPRESS does (2026-12-02)

**What was run.** Lane 2: SINTRAN III VSX/500 L with the ND-500/5000 monitor J04 on the nd100x
emulator with its emulated ND-5000, booted from a private copy of
`~/lane2-packs/cobol500/COBOL500.IMG` by `tools/image/lane2-commands.sh` (no real ND hardware).
The work user LANE2 had `tests/bytes/golden/NAME.NRF` and GUEST's `LINKER-AUTO-PLNC:JOB`. Typed:
`ND LINKER-B01`, `OPEN-DOMAIN "NAME"`, `LOAD NAME`, `CLOSE`, `EXIT`,
`COPY-FILE "NAMEC:DOM",NAME:DOM`, then `ND LINKER-B01`, `LINKER-SERVICE-PROGRAM`,
`COMPRESS NAMEC:DOM` (the defaults: debug information Yes, link information Yes, contiguous
file No; LM 7711). TRAP2 in one boot, BE29 and PKR01 in another; both files of each taken
off the pack with `ndtool -x`. TRAP2 was also compressed with `COMPRESS TRAP2N:DOM,NO,NO`
(debug and link information left out). The real linker printed:

```
Copying link part   -  1 pages.
Copying program segment 1  -  1 pages.
Copying data segment 1  -  2 pages.
TRAP2C:DOM compressed into 6 pages. All pages allocated.
```

and for BE29 "1 / 3 / 2 pages ... 8 pages", PKR01 "1 / 2 / 2 ... 7 pages", TRAP2N (no link
part) "1 / 2 ... 5 pages".

**The files.** Kept in `tests/ndlink/compress/`: NAME.packed (the file CLOSE wrote) and
NAMEC.DOM (the file after COMPRESS, as it is); its LIST says the rest.

| | sparse length | compressed length | LINK_SZ | program SZ | data SZ |
|---|---|---|---|---|---|
| TRAP2 | 6301868 | 12288 (6 pages) | D7H | 757H | 8ACH |
| BE29 | 6302984 | 16384 (8 pages) | 109H | 1020H | D08H |
| PKR01 | 6303160 | 14336 (7 pages) | EEH | F02H | DB8H |

A page here is 2048 bytes.

**Header, byte by byte, sparse against compressed (BE29; TRAP2 and PKR01 the same way).** Only
these fields change; LINKLOCK, sizes, attributes, the language word and the unused segment
entries stay as they were:

| offset | field | sparse | compressed |
|---|---|---|---|
| C8H | DEBUG_LB | 00002000H | 00001000H |
| CCH | DEBUG_SZ | 0 | 0 |
| D0H | LINK_LB | 00202000H | 00001000H |
| 28CH | LB of segment 1, program part | 00402000H | 00001800H |
| 2A8H | LB of segment 1, data part | 00602000H | 00003000H |

**The areas.** Header 2 pages (0 to FFFH). The debug information has size 0 and gets
LB 1000H, the first byte after the header, and no page. The link information follows at
1000H: LINK_SZ bytes, then zeros to the next page. Then each used segment part, program
before data: SZ bytes from the sparse file, then zeros to the next page. The file ends at
the end of the last page, so its length is (2 + pages of each area) x 2048, the number the
linker prints. With link information left out (TRAP2N) LINK_LB is 1000H, LINK_SZ is 0, and
the program part starts at 1000H: an area of size 0 takes no page.

**The link information.** Two changes, and only these:

1. Every ELINK (the first four bytes of an entry, the address of the next entry) is rebased.
   In the sparse file it is an address in the real linker's address space,
   `(file segment << 27) + 202000H + offset` - `08202019H` for the entry at 19H, file segment
   1. After COMPRESS it is the plain file address `new LINK_LB + offset` - `00001019H`. The
   last entry's ELINK, which points one past the list (`08202109H` in BE29), becomes
   `00001109H`. 43 bytes differ in BE29's area, 40 in PKR01's: all in ELINKs, or behind the
   list.
2. What the sparse file has behind the list (BE29: 109H to 11AH, a copy of an entry, the
   leftovers of linkinfo.h) is NOT copied: zeros there.

Measured with file segment 1 only (SINTRAN III). That COMPRESS drops the segment number
whatever it is (nd500x gives 3) is **inferred, not measured**.

**The segments.** Copied as they are, SZ bytes each (equal byte for byte, checked on all three).
Whether bytes above SZ in the sparse file would be copied up to the page end was not seen:
none of the three has any.

**What `ndlink` does with it** (`src/ndtools/ndlink/dom.h`, "THE COMPRESSED LAYOUT"; `dom_compress`).
The default stays the sparse file CLOSE writes. `ndlink --compress` builds that file in memory
and puts it through `dom_compress`, which does the steps above. It refuses what was not
measured: debug information that is not empty, a used segment part of size 0, an ELINK that
points outside the list.

**Checked.**
- `src/ndtools/ndlink/tests/test_dom.c`: `dom_compress` on each NAME.packed gives NAMEC.DOM, every
  byte and the length, the LINKLOCK included (the same file before and after); and the rules
  on a domain made in the test.
- `src/ndtools/ndlink/tests/test_oracle.c` (`compress_links`): the object linked by `ndlink` against
  the real libraries, then compressed, gives NAMEC.DOM but for the four bytes of the LINKLOCK
  (random on SINTRAN III, 0 from `ndlink`; the same exception as the links of `tests/ndlink/sintran`). The
  test asks that the real one is not 0 and ours is.
- `ndlink --compress` TRAP2 (12288 bytes) run under `nd500x --monitor` and the real
  TRAP2C.DOM run the same way: both print `tests/oracle/traps/TRAP2.out` exactly (the console
  ends lines with CR LF; the text is the same).
- The same `ndlink --compress` TRAP2C:DOM put on a private copy of the lane 2 pack and run
  with `ND TRAP2C` under SINTRAN III: it printed `START AFTER   2147483647`,
  `ADD4 -2147483648`, `ADD2       -32768`, the three lines of TRAP2.out.

## 16. REF, DRF and LRF with a numeric field of 1 to 3 bytes (2026-12-11, BUGS.md N19)

**What was run.** ND Linker B01 under nd500x in shell mode (`nd500x --monitor --user GUEST`),
a private SINTRAN root per link whose `SYSTEM` is the vendor folder and whose `USERS.JSON` is
`tools/sintran-users.json`; typed `LINKER-B01`, `OPEN-DOMAIN "NAME"`, `LOAD` of each object,
`CLOSE YES,NO`, `EXIT` (the steps of `tools/oracle/pack-order-case.sh`). The objects are
written byte by byte by `tests/ndlink/order/make-f-cases.py` (`N19A` to `N19OF`, and `N4B`
from section 14's round). A hand-made file is a fair test here: the linker reads only the
groups, and these give it every case - NL 1, 2, 3, signs, a symbol defined before, after, in
the next module, never, and bytes already in the place. No real object or library looked at
has a reference with NL 1 to 3 (BUGS.md N19), so there is no compiler output to take them
from. An SLA to 08010203H in front of the definition gives a symbol value with four different
bytes. The whole domain of each link is `tests/ndlink/order/NAME.packed`, and `ndlink` writes
the same file for all eleven (`ndlink_oracle`; the files are named in
`tests/ndlink/order/NEWER-ND500X`, see below).

**The rule.** Let N be the numeric field read as a signed number of NL bytes and sign-extended
to 32 bits, and V the symbol value.

- The place is **four bytes**, as with NL 0, and the load address moves by four. The table
  entry of a waiting place and the console text are those of an NL 0 reference; an LRF
  prints its message 40CH as always (section 14).
- **Symbol defined at the time:** the first NL bytes of the place get the top NL bytes of
  `(V << 8 * (4 - NL)) + N` (mod 2^32); the other 4 - NL bytes are not touched. So the low NL
  bytes of V are written, and only the part of N above its low 4 - NL bytes is added in.
- **Symbol not defined:** the first NL bytes get the top NL bytes of N (sign-extended to 32
  bits); the other bytes are not touched. When the symbol is defined, V is added to all four
  bytes of the place (section 14, N5: the definition adds to what the place holds).
- The manual (LM 8280-8285: NL bytes hold number + value, the load address moves by NL) is
  right only for NL 4.

**Evidence, word by word** (AA = 08010203H; the bytes of the place in the program segment):

| link | reference | place | |
|---|---|---|---|
| N19A | REF NL=1 N=22H, AA first | `03 00 00 00` | low byte of V, the 22H gone |
| N19A | REF NL=2 N=4455H | `02 03 00 00` | |
| N19A | REF NL=3 N=778899H | `01 79 8B 00` | 010203H + 7788H in the low two |
| N19A | REF NL=0 | `08 01 02 03` | |
| N19B | NL=1 N=FEH, 81H, 80H / 7FH, 01H | `02 ..` / `03 ..` | the sign only |
| N19B | NL=2 N=8000H, FF00H, 8001H / 7FFFH, 00FFH, 0100H | `02 02 ..` / `02 03 ..` | |
| N19B | NL=3 N=000100H, 010000H, 800000H | `01 02 04`, `01 03 03`, `00 82 03` | |
| N19O | NL=1, 2, 3 over bytes EEH | `03 EE EE EE`, `02 03 EE EE`, `01 79 8B EE` | only NL bytes written |
| N19OU | ZZ never defined, over EEH: NL=1 22H, NL=2 4455H, NL=3 778899H, NL=1 81H | `00 EE EE EE`, `00 00 EE EE`, `00 77 88 EE`, `FF EE EE EE` | top NL bytes of N |
| N19OF | as N19OU, AA = 08020000H defined after | `08 F0 EE EE`, `08 02 EE EE`, `08 79 88 EE`, `07 F0 EE EE` | V added to all four |
| N19M | as N19A to BB, BB = 08010203H defined in the next module | NL=1 22H: `08 01 02 03`; NL=3 778899H: `08 78 8A 03` | top bytes of N, then + V |
| N19F | the 20 numbers of N19B, AA defined later in the module | top NL bytes of N, + V on four bytes | |
| N19D | DRF to a DDF symbol 0801FFFFH, in the data segment | as REF | |
| N19U | DRF to a DEF symbol (never defined, BUGS.md N6) | as N19OU | |
| N19L | LRF | as N19A | |
| N4B | AA at 4B: LRF NL=2 N=5, LRF NL=1 N=7 | `00 04 00 00`, `04 00 00 00` | as BUGS.md N19 had it |

All 20 numbers of N19B, N19F, N19U and N19D (NL 1: 7FH, 80H, 81H, FEH, 01H; NL 2: 0001H, 00FFH,
0100H, 7FFFH, 8000H, FF00H, 01FFH, 8001H; NL 3: 000001H, 0000FFH, 000100H, 010000H, 800000H,
7FFFFFH, 123456H) were first predicted from the rule worked out of N19A, N19OU and N19F and
then compared: 80 of 80 places equal. No message, warning or overflow text was printed for
any of them.

**Not measured:** NL 5 to 7 (`ndlink` does what the manual says), and a MIS operation in front
of such a reference (section 14, N1N; refused by name).

**Today's nd500x writes two things differently from the older files of the folder.** The
link information of these domains names the linker's table as segment 0 and the domain file
as segment 1 (the first entry begins `08 20 20 14`, the older files `18 20 20 14`), and byte 1
of the file (the LINKLOCK) was 01, 02 or 03 - not 0 - in runs of the same link. The
domains named in `tests/ndlink/order/NEWER-ND500X` are linked by `ndlink_oracle` with its
default segments 0 and 1 and their LINKLOCK is left out of the comparison, as for the
domains made on real SINTRAN (`src/ndtools/ndlink/tests/test_oracle.c`). Why the LINKLOCK is no longer
0 under nd500x was not looked into.

## 17. The NDInsight file-format documents checked against real files and real tools (2026-10-12)

The NDInsight repository (a sibling repository) has digests of the ND file formats under
`SINTRAN/File-Formats/`. On 2026-10-12 they were read and every claim that could be tested was
tested on real bytes (`tests/nd100-golden`, `tests/bytes/golden`, the packed real domains of
`tests/ndlink`, the libraries and domains of the oracle SINTRAN root, and the real BRF, `:PROG`,
BPUN and `:LINK` files in NDInsight), then on the real tools (BRF-LINKER C01 on SINTRAN under
`nd100x`, ND Linker B01 under `nd500x` and on SINTRAN). The tool runs are in
`tools/oracle/docfacts` and are repeated by `run-all.sh` (one PASS line per fact; the last run had
21 PASS and no FAIL). Code comments cite this section as "doc bug N" (17.3) and "fact N" (17.2).
The corrected text went into five NDInsight documents (BRF-FILE-FORMAT, BRF-GHIDRA-LOADER-HANDOFF,
NRF-FILE-FORMAT, prog-fileformat, DOM-FILE-FORMAT); committing them there is the owner's.

### 17.1 The documents, and where each format is described

| Format | In this repository | NDInsight document and verdict |
|---|---|---|
| NRF | `docs/ndlink-design.md`, sections 4 and 11 above, `docs/ndlink/aout-object-order.md` | `NRF-FILE-FORMAT.md`: the control-byte layout reads 246 objects and 12 libraries to the last byte; END, AJS, LRF rows wrong (doc bugs 3, 4, 5). |
| a.out of nd500-as, a.out16 of nd100-as | section 12 above, `docs/ndlink/aout-object-order.md`, `docs/be-nd100/design.md` section 3 | **None**: NDInsight has no document for a.out or a.out16, nor for symbol files or listings (the only search hit for "a.out" is a PLANC manual). The source is `a.out.h` and `pass2.c` of pcc-nd500; `aout16.c`, `nd100-defs.h`, `ofile.c` of nd100-as. |
| `:DOM` | sections 3 and 13 above | `DOM-FILE-FORMAT.md`: checked on 15 real domains (header offsets, segment table at 254H + 56 * N, attribute bits 13 and 28, the linked-segment descriptor, FLAGS bits): no bug; LINKLOCK and FLAGS too loose (a, b below). |
| Link information | `docs/ndlink/link-information-format.md` | `LINK-FILE-FORMAT.md`: 10 of 10 samples conform; no bug. |
| BRF | `docs/be-nd100/brf-decoded.md`, `docs/be-nd100/design.md` | `BRF-FILE-FORMAT.md` (1313 units parse with its table) and `BRF-GHIDRA-LOADER-HANDOFF.md`: doc bugs 1 and 2. |
| `:PROG` | `docs/be-nd100/design.md` section 6, `docs/be-nd100/byte-rules.md` section 4 | `prog-fileformat.md` (the older `PROG-FILE-FORMAT.md` is superseded by it): doc bugs 6 and 7; "no second header at 20000H" right (19 two-bank files). |
| BPUN | none in code | BPUN section of `Installation/Communication/Ethernet/x/stripped/README.md`: right for 25 of 32 files (fact 6). |

### 17.2 Facts taken from the check (each counted on real files)

1. **`:PROG` header is eight words.** Word 0 start, 1 restart, 2 bank-1 first, 3 bank-1 last, 4 bank-2 first (`177777` when
   there is none, then word 5 is 0), 5 bank-2 last, 6 not understood (0 in 53 of 54 files; `177777` in `COS-XFTRA-E02`),
   7 data-bank-copy last word (0 when none). Big-endian. Bytes 16 to 511 are zero in all 373 of our golden `:PROG` files.
   The image starts at byte 200H; bank 2 at byte 20000H (no second header, 19 two-bank files); the data-bank-copy at
   40000H, `word7 + 1` words long (12 of 12 files that have one).
2. **Length of a `:PROG` made by BRF-LINKER:** `512 + 2 * (bank-1 last - first + 1)` bytes rounded up to a multiple of 2048
   in 373 of 373 files; the two-bank `BRF-LINKER-C01:PROG` (155648) and `PLANC-100-F00:PROG` (169984) are multiples of 2048
   too. Other producers do not follow it. Zero pages between regions are file-system holes.
3. **BRF checksum = two's complement of the 16-bit sum** (BEG byte to END byte, S-groups as words): 1313 of 1313 units
   (doc bug 1).
4. **A relative address in BRF counts the unit's first word as 1** (`LR W1` loads `L + W1 - 1`): 6133 `LR` words in 370
   programs (doc bug 2). Not verified for a MAC-made unit.
5. **Domain header bytes in 15 real domains:** VERSION (04H) and REVISION (05H) hold a letter and a number (42H 01H = B01
   in `TRAP2`, `LEX46`, `TEST-REAL`; 42H FBH in four; 61H with 2 or 3 in six, with FBH in two). FLAGS F0H in 5, F8H in 10
   (bit 3, trap block valid, the only difference). MACHINE (07H) and OS_ID (08H) are 0 in all 15. LINKLOCK: `FFFF0000H`
   in 9 of 13 vendor domains, a 16-bit number in the upper half in 4; lower 16 bits 0 in every one. Segment attribute bit
   15 (ROUTINE_VECTOR) set in 4 vendor domains (`1000A000H`).
6. **BPUN container:** a leader of 63 zero bytes (more with a text part), `!` (21H), load address word, word count (0 means
   65536), the data words, a checksum word = 16-bit sum of the data words, an action word, then zeros. Right for 12 bank
   files (`ENCOS-SER-B0..B3`, `TCP-SER-B0..B3`, B05 and D02) and 13 files with a text part (`!` at byte 430, 507 or 920).
   Seven files (`COS-COSP`, `COS-FAU`, `COS-FSART`, three more COSMOS ones, `BACKUP-SYSTEM-B`) do not fit: not understood.
7. **The old linker's `:LINK` entry is our link-information entry in a fixed 32-byte cell**, same flag bits (UDEF 01H,
   DSYM 04H, DMPF 10H; `1EH` common block; `11H` undefined), so the CW bits of `NRF-FILE-FORMAT.md` section 4 are right
   for B01 too. A common block entry has its size in the size field (`LOADSTACK` 8000H, `SSTACK` 68000H in
   `FORTRAN-500-K02.LINK`). See `docs/ndlink/link-information-format.md` section 12.
8. **NRF reader facts:** of 1786 END groups in the 12 real libraries only 22 have a checksum (NL = 2); the rest and all
   250 PLANC-500 G objects have NL = 0. BEG has 2 numeric bytes (priority, language: 0 and 2 for PLANC) or 3 (address
   length). AJS has no symbolic field. LRF is carried out like REF. LDN: the numeric bytes are a count and that many raw
   bytes follow.

### 17.3 Doc bugs (real bytes, then the real tool)

| # | Document | What it says | What is true | Tool run |
|---|---|---|---|---|
| 1 | `BRF-FILE-FORMAT.md` 5 and 9 fact 2; loader handoff rule 2, 4b | sum + checksum = 177777 (one's complement) | sum + checksum = 0: 1313 of 1313 units; `HELLO.BRF` END at 7FH `11 B9 FD`, sum 043003 | BRF-LINKER C01: stored 134775 loads silently; 134774 and 134777 give `Brl message: Chechsum error  MAIN.......473` and still load (a warning) |
| 2 | `BRF-FILE-FORMAT.md` 3; loader handoff 4a (`self.pb = self.clc`) | a relative address is added to the load address of the first word | base is L - 1: `HELLO.BRF` `LR 1` loads 0000 at its first word; 6133 LR words agree | C01 on hand-made units (`brfmake.py`), with and without LONGF: L = 0 `LR 1,2,3,0` give `0000 0001 0002 FFFF`; L = 8 give `0008 0009 000A 0007`; AFR, ARF, SRL the same base. Not run: ARR, INL, LC, LRP, LRD, a MAC-made unit |
| 3 | `NRF-FILE-FORMAT.md` 3, END | checksum = two's complement of the byte sum | the stored bytes are the plain sum: 22 of 22 END groups with NL = 2 (`PLANC-LIB-F00` END at 3A07H `12 80 7F`, sum 807FH) | not decided: B01 links the plain sum, its complement, sum + 1, NL = 0 and a module with a changed byte, all without a message; it never checks |
| 4 | `NRF-FILE-FORMAT.md` 3, AJS | AJS may carry a symbol value | no symbolic field (53 AJS groups read clean; LM 8452 gives N only) | B01: `AJS 4` leaves 4 bytes; `AJS -2` steps back; AJS with a symbolic field gives `"4" in module AA is illegal control byte` |
| 5 | `NRF-FILE-FORMAT.md` 3, LRF | like REF if defined, else stores zero | B01 treats LRF as REF: message 40CH `PUT_NRF: LRF NRF contol group used`; an undefined name leaves an undefined entry (`tests/ndlink/order/N4A`) | B01: the LRF place holds the same bytes as with REF |
| 6 | `prog-fileformat.md` 2, 2.1, 3.3, 4, 5 | 7-word header; word 6 (byte 0CH) = data-bank-copy last | the value is word 7 (byte 0EH): `XMSG-FIDO-L03.PROG` bytes 0-15 `8D0D 8D0D 0000 9A52 FFFF 0000 0000 346C` | C01 `PROGRAM-INFORMATION` prints words 2,3 `Program`, 4,5 `Data`, 6,7 `Debug`; moving `346C` to 0CH swaps the debug range. Whether it is NRL's `*DATA-BANK-COPY` is not confirmed (NRL not on the pack) |
| 7 | `prog-fileformat.md` 4.4 | the tail is zero padding | non-zero bytes follow the stated end in all 12 files (by 512 to 2474 bytes) | `COPY-PROGFILE` copies them; SINTRAN starts a one-bank program with the part zeroed, cut or its words changed. What the bytes are: not known |
| a | `DOM-FILE-FORMAT.md` 2, LINKLOCK | random lock value | lower 16 bits always 0; upper `FFFF` or a number | B01 on SINTRAN: a new value every link (`09BA0000H`, `0A230000H`, `0ACF0000H`, ...); nd500x writes 0 |
| b | `DOM-FILE-FORMAT.md` 10, FLAGS | F8H "exactly matching" | F0H without SET-TRAP-CONDITION, F8H with `SET-TRAP-CONDITION OWN,DISABLE,ALL` | B01 under nd500x |

LINKLOCK on real SINTRAN needs the ND-500 swapper: user SYSTEM types `ND`, `START-SWAPPER`, then the work user runs
`ND LINKER` (terminal type 2). A wrong parameter list to `SET-TRAP-CONDITION` makes the linker read the following lines as
answers; the list that works is the one of `LINKER-B01:HELP`.

**A trap in the NDInsight files:** the copies of `XMSG-IN-L03.PROG` and `XMSG-FIDO-L03.PROG` under
`SINTRAN/XMSG/DOC/COSMOS-RE/ENNS0-Startup-RE-2026-07-23/xmsg-L-binaries/` have the right length and header but zero where
the data should be (a tool that dropped non-zero pages of a sparse file). Use the copies in `SINTRAN/XMSG/`.

### 17.4 Not verified

Whether a MAC-made unit counts from 1 (bug 2); whether LRF is REF in every case (one hand-made run); header word 6 and the
bytes behind the data-bank-copy, and whether the ND-100 monitor reads word 7; the seven BPUN files that do not fit;
`DESCRIPTION-FILE-FORMAT.md`; `DOM-FILE-FORMAT.md` sections 3, 8, 9 (no domain with children, no `:SEG` file); header byte
90H of an object entry (on 50 of 112 entries, no mark of segment files or holes); MIS and REP numeric meanings (no real
file holds a MIS group, REP only with counts of 1 and up).
