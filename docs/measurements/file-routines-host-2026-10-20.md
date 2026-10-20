# The file standard routines on the host back end

Built 2026-10-20: `runtime/planc_filelib.c` has `planc_p_OPFI`, `planc_p_CLFI`, `planc_p_FILO`, `planc_p_BLACK`,
`planc_p_UTFI` and `planc_p_INFI`, the host form of the six routines of PLANC-LIB that the compiled OPEN, CLOSE,
FILESIZE, BLOCKSIZE and the random OUTPUT and INPUT call (`src/fe/lower.c`, `lower_file_call`). The refusal in
`src/driver/planc.c` is gone. The C back end needed no change: the routines are ordinary external routines of
the unit and `emit_c.c` names them `planc_p_NAME` like every other library routine.

The oracle for the host is the ND-500 program on nd500x: the host program must print what the ND-500 program
prints (the monitor behind both is ndmonlib).

## Where the steps come from

The code of the real routines was read with `nd500-dis -a -x -noansi` from the domains the real ND Linker B01
made for `tests/oracle/file/FI01` (`#OPFI`, `#CLFI`), `FI03` (`#FILO`), `FI04` (`#BLACK`) and `FI05` (`#UTFI`,
`#INFI`), and from the data of the domain (the access table at data 4ECH, the name set at 53CH, the texts
`SYMB`, `READ`, `WRITE` at 55CH, 560H, 564H). `runtime/planc_filelib.c` takes the same steps in the same
two levels. Addresses in this text are the program offsets of the FI01 domain.

The monitor calls are made with `planc_mon_direct` (`runtime/planc_mon_ndmon.c`): the number and the operand
addresses the real inner routine passes with `CALL 37'0B+n`, no `#MON_P` in between, into ndmonlib. Nothing is
added to ndmonlib: 43B, 50B, 62B, 76B, 117B and 120B were all there.

## The steps

| Routine | Outer level | Inner level (the monitor call) |
|---|---|---|
| `#CLFI` | the file number to the inner frame | 43B CloseFile, 1 operand |
| `#FILO` | the file number to the inner frame | 62B GetBytesInFile, operands file number and a cell; `W1 := cell` |
| `#BLACK` | in-value in W1; `W SHA R1,-1` | `W1` stored; `W SHA R1,1`; 76B SetBlockSize, operands file number and the cell |
| `#UTFI` / `#INFI` | see below | 120B WriteToFile / 117B ReadFromFile, 5 operands |
| `#OPFI` | see below | 50B OpenFile, 4 operands |

### `#UTFI` and `#INFI`

The outer routine takes the array (address for index 0, lowest index lo, highest index hi). It works out
`words = (hi - lo + 2) SHA -1`, `lo / 4` and `hi / 4` (signed division). The inner frame gets the file number, a
word 0 (the WaitFlag or ReturnFlag, read from a constant of the library's data), the descriptor
(address, lo/4, hi/4), the record number and `words`. The inner routine makes the buffer address
`address + 4 * (lo / 4)` (`W2 LADDR @b.1C+` with W1 = lo/4; the index of a word array scales by 4) and the byte
count `words * 2`, and calls the monitor with the file number, the flag, the buffer address, the record number
and the byte count. The outer routine returns `hi - lo + 1` in W1 after `IF K RET`: the monitor's own count is
not read.

### `#OPFI`

1. The type: a type whose highest index is -1 (an empty text) is `SYMB`. Otherwise the characters lo to hi
   are copied into a buffer of the outer frame, as far as the name set allows and at most 4; the copy ends at the
   first character that is not in the set, and the byte 27B is put behind the last character.
2. The name: the same copy, at most 149 characters (`0x95`).
3. The name set is eight words (data 53CH). The character c is in the set when bit `c AND 0FH` (counted from the
   lowest bit) of word `c SHR 4` is 1: word 2 (20H to 2FH) `6B04H` is the quote, `(`, `)`, `+`, `-`, `.`; word 3
   `0FFFH` is `0` to `9`, `:` and `;`; words 4 to 7 are the letters (`@` and `[` to `_` and the back quote are
   not in it). A lower case letter (`AND 60H = 60H`) is stored minus 20H, so it is upper-cased. Space,
   underscore and a slash are not in the set and end the copy.
4. The access text: the first two characters that are not blanks, lower case turned to capitals (the same
   `AND 60H` rule), into a two-byte buffer that starts with two blanks. Those two bytes are looked up in the ten
   entries of the table at 4ECH (W, R, WX, RX, RW, WA, WC, RC, D, DC with the codes 0 to 9). No entry: the code is
   -1, and then the WHOLE text, with its blanks and its case, is compared with `READ` and with `WRITE`, the
   shorter side filled with 0 bytes (SCOPA): `READ` gives 11 and `WRITE` gives 10.
5. The inner routine copies bytes 0 to 149 of the name buffer and 0 to 4 of the type buffer (the bytes behind the
   27B too), puts a 27B behind each copy, and calls 50B with the file number cell (0), the access code and the two
   texts as (length, address) pairs (length is the copy size + 1). The file number the monitor returns goes to the
   WRITE parameter.

## What was checked

Nine programs, run on nd500x (real PLANC-500 G, real ND Linker B01, real PLANC-LIB) and on the host, print the
same text byte for byte: `tests/oracle/filelib/H01` to `H09` (the `.out` are nd500x's). On the host each program deletes its file first, so a second run prints the same text (checked: two runs).

| Probe | What it covers |
|---|---|
| H01, H02 | the access texts of `M01` and `M02`: 0 to 9, `READ`, `WRITE`, -1 cases, blanks in front and inside (`R  X`), lower case; error 68 for 10, 11 and -1 |
| H03 | `M03`: OUTPUT and INPUT of records, FILESIZE, error 18, 85, 90, 124, BLOCKSIZE 100 and 0 |
| H04 | `M04`: array lengths 20, 19, 1 and an array with lowest index 3 |
| H05 | `M05`: FILESIZE with block size 1000 |
| H06 | the name rules: lower case, trailing blank, underscore ends the name, dot and minus stay (error 46), a type of 7 characters, an empty type (opens `SYMB`), a blank in front of the name (error 47), a blank inside the type, a colon in the name |
| H07 | an array with lowest index 4 and 8 for OUTPUT and INPUT (the address is `address + 4 * (lo / 4)`) |
| H08, H09 | the sources of tutorial T1905 and T1907, with nd500x's output (2048; handler code 90) |

All nine are in `e2e_host` (`tests/host/e2e_host.c`); `H08` and `H09` are in `e2e_nd500` too. `H01` to `H07` are not in `e2e_nd500`: they start with `MONITOR_CALL('DeleteFile', 'GUEST/NAME:DATA')`, which finds the file only on the host. ndmonlib's 54B turns the name into a host path against the current directory, not against the SINTRAN root and user, so on nd500x it answers 46 and the next run says code 62 at CreateFile. The `.out` of `H01` to `H07` are nd500x's first run on a clean user directory. The tutorial programs `ch19/T1901` to `T1904` print natively what the real program
prints and left `tests/tutorial/HOST-OPEN`.

## Differences that are not the library

* **The first file number.** nd500x gives 65 for the first file a program opens; ndmonlib on its own gives 64.
  `M01` and `M02` print the number, so the host prints 64 where nd500x prints 65 (nine lines in each). `H01` and
  `H02` do not print it. Not verified why nd500x starts at 65 (a guess: its shell holds file 64 for the domain).
  Not changed: the number belongs to the monitor, not to the library routines.
* **T1905 and T1907** print on the host what nd500x prints, and the tutorial `.out` holds SINTRAN III's text
  (BUGS.md B10 part 2). Both stay on `HOST-OPEN` with that cause.
* **FI08** (`OPEN(fa(2), ...)`, an array element as the file number) is refused by the host back end with the
  general message `the host back end does not compile a WRITE parameter that is not a plain data-element yet`.
  That refusal is not about files.

## Stops by name (not measured)

`planc_filelib.c` stops the program with a message that names the case when:
* a name, a type or an access text holds a character above 7FH (the real routine shifts the byte right and reads
  a word of its table or of the texts behind it; what that gives was not run);
* OUTPUT or INPUT gets an array whose lowest index is negative and not a multiple of 4 (the sign of `lo / 4` was
  not run).

Not run on nd500x or the host: a name longer than 149 characters, a lowest index that is positive and not a
multiple of 4 (the host copies the library: the buffer then starts before the lowest element, but where the
bytes lie in memory differs between the two machines, so the text cannot be compared), the routine of 73B SMAX.
