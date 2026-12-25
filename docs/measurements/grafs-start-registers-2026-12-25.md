# GRAFS: which start registers it reads (2026-12-25)

GRAFS.BPUN (user BPUN-FILES), read from the file. One block loads from address 0; the words follow '!'
and a two-word address and count. Disassembled with NDInsight `nd100_disasm.py`.

- **167136, the entry** (167135 is JMP I to it). STA I to 167134 keeps the start A. COPY SL DA, then
  STA I to 167006, keeps the start L. It then builds a frame through the pointers at 167273-167313. All
  of them are 0 in the file, so they are set while the program runs.
- **167241-167246.** LDA from the word that 167305 points to, LDT from the word that 167312 points to
  (both pointers are 0 in the file), then SKP DA UEQ ST.
  - Not equal: at 167244, L := the saved start L, then JMP I -125,B. That jump goes through the frame
    of the start B register.
  - Equal: it goes on at 167250.
- **167266-167272.** MON 167, then L := the saved start L, LDF from 167003 (T, A, D), then EXIT. So
  GRAFS returns to the L it was started with.

What this means:

- GRAFS uses the start registers L and B directly: L as its final return address, and B on the path
  through 167244.
- With lane 2's L 1027 and B 201 it returns into the command processor's code. With sintranx's 0 it
  would return to address 0, and the jump through B would read a frame at B 0.
- The start A is saved and not read again in the lines read. X, T and D are not used on entry.

Not validated:

- **064300** (SKP DL MLST SX, then JMP I -124,B) is in a frame and stack set-up routine that starts at
  064250. Which value L holds there, and whether it comes from a start register, was not traced.
- What the two words compared at 167241 hold at run time, and so which path lane 2 takes there.
- The STACK OVERFLOW at L=057327 on sintranx was not tied to these lines.

Three runs are ready for when D14 is fixed (question 95). Each sets breakpoints at 167136, 064300,
167244 and 167267, and reads L at 167267 and the target of the jump at 167246:

- A: every register 0.
- B: X 24, T 1, A 0, D 124, L 1027, B 201 (lane 2 after a log-in as LANE2).
- C: only L 1027 and B 201.

This page belongs with ndmonlib BUGS M99.
