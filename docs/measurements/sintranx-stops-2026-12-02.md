# Programs sintranx could not run: causes and lane 2 results (2026-12-02)

Lane 1 is the program in the nd500x or nd100x shell with ndmonlib. Lane 2 is SINTRAN III VSX/500 L
on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`, `lane2-probes.sh`). No real
ND hardware was used. Each run below was one boot.

## 1. CONVERT-DOM-A03 and LED-NEW without the DDBTABLES :VTM files

With the four DDBTABLES :VTM files deleted, both programs fault under SINTRAN too:

| program | lane 2 |
|---|---|
| CONVERT-DOM-A03 | PROTECT VIOLATION, At program address: 1 226350B, Logical address: 0 150B, DATA Read request |
| LED-NEW | 'DDBTABLES-D/E   :VTM' FILE DOES NOT EXIST, then PROTECT VIOLATION, At program address: 1 15052B, Logical address: 0 24B, DATA Write request; console report ERROR * 76B:44B; the program ends |

With the files there, both run on lane 2 (terminal type menu). The sintranx root has no such files.

Open difference: on lane 1 the free-running nd500x gives the trap to LED-NEW's own trap handler
(THA 0x0801D598), although the enable word OTE is 0 in its header; with OTE 0 SINTRAN reports it to
the ND-100. The gate on OTE is applied only with a trap sink (`cpu.c`, kept so on purpose for
a free-running machine). So on lane 1 LED-NEW prints `TRAP. Trap no: 44B`, asks 334B for 7644B, and
from there its handler faults again (43B, 44B, 43B ...) without an end; on lane 2 the program ends.
Correction: the 0 is the header's value. LED-NEW enables 43B and 44B itself before the first trap (lane 1,
`fault-loops-2026-12-02.md` section 1), so OTE 0 does not explain lane 2; that is open.

CPU-STAT ran alone and stopped at its first instruction after CONVERT-DOM-A03 in the same process:
nd500x kept the trap of the program before. Fixed in nd500x 220047b, which also gives a fault a
text (trap, program address, data address).

## 2. BM-FILERE-B02: free segment

Lane 2 refuses to start it, with and without the :VTM files: `"BM-FILERE-XX-B02:SEG"` and
`FREE SEGMENT NOT FOUND`. The header links that file: in the segment table (0x254, 56 bytes a
segment) a linked part has ATT bit 14, and its LB holds two 16-bit indexes, of the first and last
byte (the apostrophe) of the name in the pool after the 32 descriptors (0x954). TEST-REAL links
(SYSTEM)FORTRAN-LIB-K02:SEG the same way. nd500x ran on without the segment and stopped at 65B;
since 220047b it refuses the domain (own user folder, then SYSTEM: the order is an inference).

## 3. 65B from an ND-500 program, 334B above 400B

Probes `tools/image/nd500-probes/G65A` to `G65F`, `G33D`, `G33E`.

65B: the text as 64B prints it, then the program ends and a report `ERROR * 15B:35B` on the console.

| ErrNumber | printed |
|---|---|
| 56B | NO SUCH FILE NAME |
| 0, 177777B | an empty line |
| 1 | `"      1" ERROR CODE OUTSIDE RANGE` |
| 7644B | `ND-500(0) trap:       Protect violation` (seven spaces) |
| -1 | nothing; error return 174B, the program goes on |

334B, the bytes before the apostrophe (G33E printed them as octal numbers):

| number | text |
|---|---|
| 401B, 4000B, 10000B | ERROR CODE OUTSIDE RANGE |
| 1000B | `ND-500(0) error:  ND-500(0) open file table is full` |
| 1001B | `ND-500(0) error:  File is neither contiguous nor magnetic tape` |
| 7643B | `ND-500(0) trap:   Instruction sequence error` |
| 7644B | `ND-500(0) trap:   Protect violation` |
| 7645B | `ND-500(0) trap:   Trap handler missing` |

Built in ndmonlib 6fc9187.

## 4. FMAC-1920C:PROG

Bank 1 is 144304B..177777B, 28,792 bytes; the file has 28,791. The start word, 177777B, lies half
after the end of the file, on the same disc page (byte 377B in the pack). All measurements of the
odd length (the zero byte, what a program sees after its end): odd-length-prog-files-2026-12-02.md.
Lane 2: FMAC-1408D of the pack prints `- MACF -`; FMAC-1920C put back from the 28,791 bytes prints
nothing; the same plus the byte 377B prints `- MACF -`. The object entry on SI1.img records the
last byte as 28790 (hex 7076), so 28,791 is the recorded length and ndtool -x is right; the last word is
125377B (bytes 252B in the file, 377B after its end). BRF-EDITOR-1858F, GPM-2365B and QED-1644L have
exactly the length their header needs. So a file taken off a disc by its length
has lost the byte. nd100x refuses the file and says which words it lacks.

## 5. :BPUN start address, MAC-1415C:BPUN

The preamble's bootstrap (164316B) ends with 125001B (JMP I *+1) and the program's start address.
Lane 2:

| command | result |
|---|---|
| LOAD-BINARY of a file with bootstrap 164316B, address 100B, programs at 0 and 100B | the one at 100B ran |
| LOAD-BINARY of a file with address 177770B | ran from 177770B |
| LOAD-BINARY MAC-1415C (address 0, block 145000B..177777B), empty memory | nothing printed, USER BREAK AT 2173B |
| LOAD-BINARY MAC-1415C after the file above | the program left at 0 ran |
| PLACE-BINARY MAC-1415C, GOTO-USER 164316 | ERROR 24 AT 164352; PRIVILEGED INSTRUCTION |
| the same, GOTO-USER 177777 | `- MAC -` |
| LOAD-BINARY FMAC-1408D (address 177777B) | `- MACF -` |
| LOAD-BINARY QED-1644L (address 0) | `QED 4.3` |
| LOAD-BINARY MACM-1718K (address 137777B) | ERROR * 15B:44B, Privileged instruction, BAK01.132316B |

So MAC-1415C:BPUN, started by SINTRAN, prints nothing on lane 2 either: its start address is 0, below
its own block. nd100x started every :BPUN at the bootstrap; it now starts at the address, and it
stops at a privileged instruction by name (MACM-1718K: the instruction at 132315B).
