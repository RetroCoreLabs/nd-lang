# Files whose recorded length cuts the last word in half (2026-12-02)

A SINTRAN file length counts bytes. An ND-100 program is 16-bit words. When the recorded length is
odd, the last word of the file has its high byte inside the file and its low byte outside it. A copy
taken off the disc by its length lacks that low byte. For FMAC that word is where the program starts.

Lane 2 is SINTRAN III VSX/500 L on nd100x. No real ND hardware was used. Sections 1 to 4 are
measured or read from the files, and so is section 5; inference is marked where it stands; section 6 is open.

## 1. The case: FMAC-1920C:PROG and FMAC-1408D:PROG

| Fact | Value | From |
|---|---|---|
| Header words 0 to 3 | start 177777B, restart 177775B, bank 1 144304B..177777B | the :PROG header |
| Bytes the header needs | 28,792 | 1 block of 512 words + 14,140 words |
| Recorded length | 28,791 | SI1.img: object entry last byte 28790 (7076H); FMAC-1408D on ND5000.IMG: the same length |
| The missing byte | 377B | the next byte on the same disc page |
| Last word, 177777B | 125377B (252B in the file, 377B after its end) | the disc |

Both programs are like this, so it is not one damaged file. BRF-EDITOR-1858F, GPM-2365B and
QED-1644L have exactly the length their headers need. `ndtool -x` copies the recorded length and is
right to: the length is SINTRAN's own.

## 2. What the last word is

125377B decodes as `JMP I *-1` (JMP 124000B, indirect 001000B, displacement 377B = -1; the ,B bit
000400B is clear), the same form as 125001B `JMP I *+1` in the :BPUN bootstrap. It is the start word:
the program starts at 177777B and jumps through the word at 177776B.

nd100-dis gives `JMP I -1` for 125377B and `JMP I 0` for 125000B. The word at 177776B is 167400B in
both files, and 167400B holds code (`LDX 7` 054007B, 146173B, `LDA ,B 12` 044412B, 135421B). The
restart word 177775B is the same 125377B and jumps through 177774B (167417B).

A zero in the missing byte makes the word 125000B: a jump through the word itself, so to 125000B,
below the program's own bank (first word 144304B). Traced on nd100x shell mode (`-t`, the existing
binary): with 377B, 177777 -> 167400 -> 167401, and `- MACF -`; with 0, 177777 -> 125000 -> 125001
and on through words of 0 (STZ), never printing.

`nd100-compilers-shell-2026-11-30.md` sections 3 and 16 called the word `JMP I ,B -1`; its section
17 had already corrected that, and sections 3 and 16 now say so.

The word is executed once, at the start. It is not a checksum and was not seen to be read as data:
on lane 2 a breakpoint at P 177777B was hit at each start of FMAC-1920C (with 377B), and a
read/write watch on 177776B and 177777B, set while FMAC waited at IMAGE-FILE, was not hit while it
made its image file, assembled MONQL:MAC (000000 DIAGNOSTICS) and left with )9TSS. The watch was
hit when SINTRAN loaded the program (P 001432B), so it works for stores; it did not report the
indirect read of 177776B by the start jump itself, so it says nothing about indirect reads.

## 3. What each version does

| File | Where | Result |
|---|---|---|
| FMAC-1408D from the pack | lane 2 | prints `- MACF -` |
| FMAC-1920C, 28,791 bytes put back (`ndtool --put`; the page tail on the pack read 000) | lane 2 | prints nothing, ESCAPE: USER BREAK AT 72604B |
| FMAC-1920C, 28,792 bytes, last byte 000 | lane 2 | prints nothing, ESCAPE: USER BREAK AT 137461B |
| FMAC-1920C with 377B added | lane 2 | prints `- MACF -` and `IMAGE-FILE :`, assembles MONQL:MAC, 000000 DIAGNOSTICS |
| FMAC-1408D, 28,791 bytes put back (page tail 000) | lane 2, run after the row above | ERROR 24 AT 144365, ILLEGAL INSTRUCTION |
| FMAC-1408D, 28,792 bytes, last byte 000 | lane 2, run after that | ERROR 00 AT 132216, ILLEGAL MONITOR CALL 103 |
| FMAC-1408D with 377B added | lane 2 | prints `- MACF -`, assembles MONQL:MAC, 000000 DIAGNOSTICS |
| FMAC-1920C, 28,791 bytes | nd100x | refused; the message names the missing word |
| FMAC-1920C with 000 added, zeros to the page end | sintranx on nd100x fa871e5 | prints nothing, takes no keys |
| FMAC-1920C with 377B added, zeros to the page end | sintranx on nd100x fa871e5 | prints `- MACF -` and `IMAGE-FILE :`, takes keys |

The BRF files of MONQL:MAC from FMAC-1408D of the pack, FMAC-1920C with 377B and FMAC-1408D with 377B
are equal (1240 bytes, md5 14d066966b9196cdfaee304b45d6bfc6). So the first lane 2 run of the short
copy was the zero case: a put file gets a page tail of 000, and SINTRAN gave the program that byte.
On the disc the tail of the page is `377 250 051 010 ...` (FMAC-1920C, SI1.img) and
`377 252 031 011 ...` (FMAC-1408D, ND5000.IMG), in octal: 377B both times, then different bytes.
That the two runs which stop with an error stop there because of what earlier programs left in
memory around 125000B (section 5 shows that it is left) is inference, not traced.

The last two rows are the sintranx session's runs; the nd-lang session did not repeat them. They show
that bytes after the last word can be zero without stopping FMAC's start, and that the one byte
inside the last word cannot.

## 4. Why nobody saw it earlier

- SINTRAN reads the header's words from the disc page, and the byte is there on the page. The fault shows only when a program is
  taken off the disc into a host file.
- The missing half word is the first instruction, so the failure is silent: no message, no prompt.
- FMAC-1408D was repaired on 2026-12-01 by reading its last page whole, and nd100x's loader was left
  refusing the cut file, because a byte that is not in the file would have to be invented.

## 5. What a program sees after the end of its file (lane 2)

A private pack copy; each probe is one file of whole pages with a known pattern, whose recorded length
was then set shorter in its object entry. The probe prints its memory in octal.

ND-100 :PROG. Bank 1 starts at 0, the page ends at memory word 1377B; the words after word 177B carry
a pattern of their own per file. Each ran in this order in one log-in:

| File | Header's last word | Recorded length | Words 200B..1377B when it ran |
|---|---|---|---|
| TAILW | 177B | 2048 | 0, its pattern was not loaded |
| TAILE | 177B | 768 (even, just after word 177B) | 0, not loaded |
| TAILO | 177B | 767 (odd, cuts word 177B) | 0, not loaded; word 177B itself is whole (070177B) |
| TAILL | 1377B | 768 | its own pattern: the words after the recorded end were loaded from the disc page |
| TAILW, TAILE again | 177B | as above | TAILL's pattern, left in memory from the run before |

So :PROG is not loaded in whole pages. SINTRAN loads the words the header names, no more, and it
takes them from the disc page also when they lie after the recorded length. What is in memory after
the header's last word is zero or what an earlier program of the same terminal left. This is also
how the code reads: the routine behind RECOVER computes last - first + 1 words (002074B `RSUB SA DD`,
`RADD AD1 0 DD` in SINTRAN-DATA_commoncode.bin; called with header words 2 and 3 from 013667B), and
checks no file length there. Only a range that ends inside the last page was tried.

:BPUN (LOAD-BINARY, bootstrap preamble of a real file, block 0..177B, 695 bytes recorded, pattern to the
page end): the program ran, word 177B right, words 200B on 0 in a new log-in, and TAILL's pattern after
TAILL had run. The bytes after the block were not loaded.

ND-500 :DOM (PLANC-500 and the linker of the pack; a program that prints the bytes after its last
data; 6,302,480 bytes, the recorded end 784 bytes into the last page). As linked, the page tail is zeros
and the program reads zeros. With the 1,264 tail bytes of that page set to a pattern on the disc
and nothing else changed, the program read the pattern, from its first byte, and after the page
`ADDRESS OUTSIDE DATA SEGMENT` at logical address 1'10000B. So an ND-500 program can see all of the last page of
its file, after the recorded end, for the data segment. The program segment was not tried.

FMAC cannot look past its last word: 177777B is the last address of the bank. The low byte of that word
is all it needs.

What follows for the decision in section 6: for :PROG one byte is enough when the recorded length
cuts the last header word in half; a header that reaches further than that byte (none is known)
would need more of the page. For :DOM the rest of the last page is part of what the program sees, which
the decision (nothing beyond the last word) does not keep. Whether any real program reads it is not known.

## 6. Decisions and open work

- Owner, 2026-12-02: first whole pages with a zero-filled tail; withdrawn the same day, because zero
  stops FMAC-1920C.
- Owner, 2026-12-02: when the recorded length is odd, keep ONE byte, the disc's own next byte, so
  that the last word is whole. Nothing beyond the last word, no page tails in .xat, never a zero.
- Not built. Where the byte is kept (added to the host file with the true length in .xat, or the byte
  in .xat) is for the norskdata-ndfs / ndtool side, and then the nd100x loader.
- Measured since (section 5): an ND-500 :DOM program sees the rest of the last page; a :PROG or :BPUN
  program does not, beyond the words its header or block names.
- Owner, 2026-12-02, for :DOM: leave it as decided. A :DOM taken off a disc does not carry the rest of
  its last page; a known difference, changed only if a real program is found that reads it.
