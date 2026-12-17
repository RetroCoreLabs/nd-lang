# LOAD-BINARY, PLACE-BINARY and GOTO-USER on lane 2 (2026-12-10)

Question: what do the three commands print and do, for every form, so that they can be built in
ndmonlib and sintranx from the measurement and from S3CP's own code?

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`, a
private copy of the pack, no telnet port), terminal 1. Command files
`tools/image/lane2-commands/LBP1.cmds` (LANE2, then LANE2 again after LOGOUT, then SYSTEM) and `LBP2.cmds`
(LANE2, then LANE2 again after LOGOUT). Every step that may start a program is followed by ESCAPE, which
shows where the CPU was (`USER BREAK AT`). Done by an AI session; no real ND hardware.

The code read: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/003-S3CP.dis` (the L07 carve),
command table rows 2, 4 and 5 (`command-processor/cmdtable-L07.generated.md`): GOTO-USER 070541B,
LOAD-BINARY 071001B, PLACE-BINARY 071003B.

## 1. The probe files

Each is a :BPUN put as LANE2's `<name>:BPUN`. Its block holds five words: `SAA <letter>`, `SAT 1`,
`MON 2` (OUTBT), `MON 0`, `MON 0`, so a start at the block's first word prints one letter and ends.
The file: the preamble text, `!`, the block's address and word count, the words, the checksum (the
16-bit sum of the words) and an action word 0, every word high byte first. Made by this Python:

```python
def bpun(name, pre, addr, words, cks=None):
    s = sum(words) & 0xFFFF if cks is None else cks
    b = pre.encode() + b"!"
    for w in [addr, len(words)] + words + [s, 0]:
        b += bytes([w >> 8, w & 255])
    open(name, "wb").write(b)

def prog(ch):
    return [0o170400 | ch, 0o171001, 0o153002, 0o153000, 0o153000]

def pre(start):
    return "\r\n001000/\r\n000000\r\n125001\r\n%06o\r\n001000" % start
```

| file | block | preamble | letter |
|---|---|---|---|
| LBA | 100B | `pre(100B)` | A |
| LBB | 200B | `pre(200B)` | B |
| LBC | 100B | `pre(100B)`, checksum word 1 (wrong) | C |
| LBN | 100B | no 125001B | N |
| LBS | 100B | `pre(300B)`: the start lies outside the block | S |
| LBP | 300B | `pre(300B)` | P |
| LBE | - | preamble only (125001B, 100B), no `!` | - |

LBP1 used the same files with four-digit preamble numbers (`1000/`, `100`); see section 2.

## 2. LOAD-BINARY and PLACE-BINARY

Texts, as typed on lane 2 (CR LF shown as a new line):

| typed | printed | then |
|---|---|---|
| `LOAD-BINARY` | `FILE NAME: ` | |
| empty answer | an empty line, `AMBIGUOUS FILE NAME`, an empty line, `@` | |
| `LOAD-BINARY NOSUCH`, `LOAD-BINARY LBA:SYMB` | an empty line, `NO SUCH FILE NAME`, an empty line, `@` | |
| `LOAD-BINARY LBA`, `LBA:BPUN`, `LBA X`, or `LBA` at FILE NAME: | `A`, `@` | the program ran from 100B |
| `LOAD-BINARY LBP` | `P` | ran from 300B |
| `LOAD-BINARY LBS` (start 300B, block at 100B) | `P` | ran from 300B: LBP's words were still there |
| `LOAD-BINARY LBC` | `CHECKSUM ERROR`, `@` (no empty line before) | not started; `GOTO-USER ,` then printed `C`: the words were placed |
| `LOAD-BINARY LBN`, `LOAD-BINARY LBE` | an empty line, `END OF FILE`, an empty line, `@` | |
| `LOAD-BINARY LBA` with four-digit preamble numbers (LBP1) | `END OF FILE` | |
| `PLACE-BINARY` | `FILE NAME: `; an empty answer gave AMBIGUOUS FILE NAME as above | |
| `PLACE-BINARY LBB`, `LBP,X` | an empty line, `@` | not started |
| `PLACE-BINARY LBN` (no 125001B) | an empty line, `@` | placed: `GOTO-USER 100` printed `N` |
| `PLACE-BINARY LBC` | `CHECKSUM ERROR`, `@` | placed: `GOTO-USER 100` printed `C` |
| `PLACE-BINARY LBE` | `END OF FILE` | |
| `LOAD-BINARY (LANE2)LBA` as SYSTEM (four-digit numbers) | `END OF FILE`: the file was found and read | |

What the code says, and the runs agree with:

- 071001B sets T := 1 (LOAD), 071003B T := 0 (PLACE); the flag is kept in B-200.
- The file is opened with MON 50B, access 1 (071013B-071016B); the default type is :BPUN.
- LOAD only: numbers are read (070761B) until one is 125001B (JMP I *+1), and the next number is the
  start address (071026B-071033B), stored in 144330B (071035B-071036B). The number reader takes six
  octal digits and passes over every other byte (bit 7 taken off; a byte that is no digit 0-7 is skipped;
  the loop counts six digits). So four-digit numbers run together: `1000/`, `000000`, `125001` read as
  `100000`, `000012`, `500110` ... and 125001B is never seen: END OF FILE (LBP1). PLACE reads no preamble.
- Both: bytes until `!` (071050B-071056B), the address (070750B, high byte first), the count, the words
  (LODX 002406B), then the checksum word; a wrong sum clears the start flag and prints the text at
  031353B, `CHECKSUM ERROR`. The action word is not read.
- Not read: what CHKAD (015435B, on the start, the first and the last address) refuses; no probe used an
  address outside 100B-300B. What happens when the file ends inside the block (LODX) was not measured.

## 3. GOTO-USER

| typed | printed / ran |
|---|---|
| `GOTO-USER` | `NUMBER (OCT): ` |
| empty answer, or `GOTO-USER ,` | ran from the last address written to 144330B (below) |
| `GOTO-USER 100`, `200`, `103` | ran from there |
| `GOTO-USER 300,5` | ran from 300B (the rest ignored) |
| `GOTO-USER 200000` | ran from 0 (16 bits; empty memory from 0 runs on to the program at 100B: `A`) |
| `GOTO-USER -1` | ran from 177777B (then 0 onwards: `A`) |
| `GOTO-USER X` | an empty line, `ILLEGAL PARAMETER`, an empty line, `@` |
| `GOTO-USER 8` | an empty line, `NOT OCTAL NUMBER`, an empty line, `@` |

The default: after `LOAD-BINARY LBA` the empty answer ran A (100B, the start LOAD read); after
`LOAD-BINARY LBP` (start 300B) and then `GOTO-USER 100`, the empty answer ran from 100B, not 300B. So
GOTO-USER's own number is written to 144330B too. Code: 070543B-070547B call AGPAR (035705B) with the
descriptor at 033422B, `IO` + `NUMBER (OCT):`, an octal integer; its empty return takes 144330B, its value
return the number; 070555B jumps to 014220B, where every program start writes 144330B (S3CP 014217B,
command-processor/REENTRANT-START/README.md).

The refusal at 070552B (bit 0 of 145602B set: the text at 031315B, `COMMAND ILLEGAL WHEN CU...`) was never
printed: LOAD-BINARY, PLACE-BINARY and every program start clear that bit (071042B-071047B, 070217B), and
the terminal had always run a program before (ND at boot as SYSTEM). What sets the bit again was not found.

## 4. The memory

- It is kept between commands: after LOAD-BINARY LBP, GOTO-USER 100 still ran LBA's A; LOAD-BINARY LBS
  (start 300B outside its block) ran LBP's P.
- After LOGOUT and a new log-in it is not what the user left: GOTO-USER 100 and 300 ran something that
  printed nothing (ESCAPE: `USER BREAK AT 51015B`, `4774B`, `4055B`); a first GOTO-USER with an empty
  answer on the terminal ran from 107712B. What that memory holds was not looked at.

## 5. Built

- ndmonlib bdd2cb9: `src/support/mon_binary.c` ports the reader and GOTO-USER's number (through the
  ported GPAR, `mon_s3cp.c`); the new result `MON_COMMAND_BINARY` and `mon_command_binary()` give the host
  the words, the address and whether to start. Stopped by name: GOTO-USER's default when nothing of the
  session wrote it, a file that ends inside its block or before its checksum.
- sintranx: the shell stops `MON_COMMAND_BINARY` by name, after ndmonlib's texts: sintranx gives each run
  a fresh ND-100 CPU and memory, so the terminal's memory kept between commands (section 4) is not there
  to place words in or to start from. That is the work left (`docs/not-implemented-stops.md` row C9).
