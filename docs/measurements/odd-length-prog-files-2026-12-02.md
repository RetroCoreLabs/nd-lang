# Files whose recorded length cuts the last word in half (2026-12-02)

A SINTRAN file length counts bytes. An ND-100 program is 16-bit words. When the recorded length is
odd, the last word of the file has its high byte inside the file and its low byte outside it. A copy
taken off the disc by its length lacks that low byte. For FMAC that word is where the program starts.

Lane 2 is SINTRAN III VSX/500 L on nd100x. No real ND hardware was used. Sections 1 to 4 are
measured or read from the files; section 5 says what is inference; section 6 is open.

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

A zero in the missing byte makes it 125000B, `JMP I *0`: a jump through the word itself, so to
125000B, below the program's own bank. That follows from the encoding. That it is what happens in
the run below was not traced.

`nd100-compilers-shell-2026-11-30.md` section 3 calls the word `JMP I ,B -1`. By the bits above that
decoding is wrong, and so is its conclusion that B decides where FMAC starts.

## 3. What each version does

| File | Where | Result |
|---|---|---|
| FMAC-1408D from the pack | lane 2 | prints `- MACF -` |
| FMAC-1920C, 28,791 bytes put back | lane 2 | prints nothing |
| FMAC-1920C with 377B added | lane 2 | prints `- MACF -` |
| FMAC-1920C, 28,791 bytes | nd100x | refused; the message names the missing word |
| FMAC-1920C with 000 added, zeros to the page end | sintranx on nd100x fa871e5 | prints nothing, takes no keys |
| FMAC-1920C with 377B added, zeros to the page end | sintranx on nd100x fa871e5 | prints `- MACF -` and `IMAGE-FILE :`, takes keys |

The last two rows are the sintranx session's runs; the nd-lang session did not repeat them. They show
that bytes after the last word can be zero without stopping FMAC's start, and that the one byte
inside the last word cannot.

## 4. Why nobody saw it earlier

- SINTRAN reads disc pages, and the byte is there on the page. The fault shows only when a program is
  taken off the disc into a host file.
- The missing half word is the first instruction, so the failure is silent: no message, no prompt.
- FMAC-1408D was repaired on 2026-12-01 by reading its last page whole, and nd100x's loader was left
  refusing the cut file, because a byte that is not in the file would have to be invented.

## 5. Inference, not measured

- That SINTRAN loads whole pages. It rests on the runs in section 3 and on FMAC-1408D running from
  the pack with the same recorded length.
- What a program can see after its last word, and whether any program reads it.

## 6. Decisions and open work

- Owner, 2026-12-02: first whole pages with a zero-filled tail; withdrawn the same day, because zero
  stops FMAC-1920C.
- Owner, 2026-12-02: when the recorded length is odd, keep ONE byte, the disc's own next byte, so
  that the last word is whole. Nothing beyond the last word, no page tails in .xat, never a zero.
- Not built. Where the byte is kept (added to the host file with the true length in .xat, or the byte
  in .xat) is for the norskdata-ndfs / ndtool side, and then the nd100x loader.
- First to be measured, on lane 2: whether memory after the last word holds the page's later bytes
  after loading (:PROG, :BPUN, and ND-500 :DOM where it applies), and whether FMAC reads past its
  last word. If programs can see more than the last word, the decision goes back to the owner.
