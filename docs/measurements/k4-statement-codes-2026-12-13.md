# PLANC-500 G: the error codes of `retk`, and the reads through address 0 (2026-12-13)

Measured under nd500x with an instruction trace of the compile (`TRACEF`, `tools/oracle/planc500-oracle.sh`).
Each trace line shows the registers before the instruction runs, so `I1` on a `retk` line is the code it
returns with (W1). Not checked on a real ND-500. Probes are in `tests/oracle/dcl` (G) and
`tests/oracle100-fe` (F). The listing `nd500/planc-500-g00.asm` starts at the entry point `0800065C`: the
code from `08000000` to `0800065B` (the byte reader, the byte writer) is not in it, so the count of 41 `retk`
read from the listing earlier left out the one that makes code 3.

## Which `retk` carries which code

139 stored G probes were traced: every probe whose `.diag` has ENDMODULE or ENDRECORD in a message, every
12th probe with an ERROR, and K4P78. For each `retk` executed, the address, the code and the instruction
before it were counted. 12 sites were reached; the other sites of the listing were not reached by these
probes.

| site | instruction before | codes seen | what it is |
|---|---|---|---|
| `0800007A` | `w1 := 3` | 3 | the byte reader `08000013`: the read position `0800700C` equals the end `08007018`, the end of the input (`0800006B`-`08000078`) |
| `08000E33` | `w1 := b.0xC` | 3, 0 | a catcher (`entd` at `08000DF7` keeps W1 at b.0xC) passes the code it caught on |
| `08002237` | `w1 := b.0xC` | 3, 0 | the same, catcher `0800220B` |
| `08004632` | `w test W1`, `if = go` | 3 | the list's catcher `08004628`: code 0 returns normally, any other code goes up |
| `08006401` | `w1 := b.0xC` | 0 | catcher, passes 0 on |
| `0800E455` | `w1 := b.0xC` | 0 | the expression catcher `0800E41E`, passes 0 on |
| `080050C8` | `w1 := 0` | 0 | the end of the error routine `0800500A` |
| `080035D6`, `08007DAD`, `0801DAB5` | `w1 := 0` | 0 | |

So in these probes the only code other than 0 is 3, it is made in one place, at the end of the input, and
the catchers pass it up unchanged. No statement error carries a code other than 0. Every compile that
finished reached `0800007A`: after the last ENDMODULE the list reads on to the end of the file.

## ENDMODULE inside a record body gives no code

The code 3 of K4P78 (ENDMODULE inside a record body at the outer level of the module, then the end of the
file) is the code of the end of the input: in its trace `0800007A` gives 3, then `08000E33`, `08004632` and
`08002237` pass it on. The ENDMODULE routine `080053FF` itself returns with K not set (`080047E5`, `if-kgo`
not taken) and the statement list goes on (`08004863`, the next word). Two new probes show it:

- **K4P368** (`ENDMODULE` in the record body, then `MODULE k4p368b`, `INTEGER : z`, `1 + =: n`,
  `ENDMODULE`): the second module is read inside the record body with the record flag set: line 9 gives
  MISPLACED STATEMENT "" and ILLEGAL SYNTAX "=:", each with "- IN RECORD SPECIFICATION"; then the end of
  the input ends everything with no more messages. G and F give the same; both print `13 LINES COMPILED`
  for the 10-line file (not looked into). In both MANIFESTs.
- **K4P367** (`ENDMODULE` in the record body, then `ENDRECORD` and more statements of the module):
  G and F give the same 11 messages and no summary line; G's nd500x log has three
  `No data capability` traps (segment 0, addresses 18H, 9, 9). In no MANIFEST (the compiler did not
  finish). Ours gives other messages from line 7 on (MISPLACED STATEMENT for each line, with the record
  warning); not compared.

Built (`record_list`, `module_tail` in `src/planc/fe/parse.c`): an ENDMODULE in the record body runs the
module's end there and the record body's list goes on outside the module; the list ends at the end of the
input with no message.

## K4P90 line 11: the reads through address 0

The ENDROUTINE of line 11 runs the routine end `08007863` (from the list at `080047FA`; `080076A9` before it is the INISTACK check of the order check, k4-routine-levels-2026-12-13.md) with the routine pointer `08008E68` = 0. What happens on
each read through it:

- The read (`080076C8 w comp2 r.24B,...` with R = 0) traps. The library's trap routine `08021A4B` calls
  the compiler's own handler for this trap, `08003A46` (by `callg` at `08021EF3`; it checks the trap number
  0FA4H at `08003A5C`). That handler takes the word at +0CH of the save area, keeps its top five
  bits (`08003B10`, AND F8000000H), and writes it at +10H, the saved R (`08003B16`; R is 08000000 after `rett`): R becomes `08000000`.
  `rett` (`08021A5C`) runs the instruction again, now reading at `08000000` + the offset.
- Every pointer read that way is 0, so the next read through it traps again and is moved to `08000000`
  again: 25 traps in this ENDROUTINE.
- The bytes read: the word at +14H (the routine's type) is 0; the word at +18H is not equal to
  `08011464` (`080078B5`); the byte at +31H is 0, so bit 40H is clear (`080078EA`-`080078F1`): WARNING
  ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN (descriptor at `08009C8C`, `080050C9` called at `08007900`).
- **What is at 08000000.** nd500x loads segment 1 of `PLANC-500-G00.DOM` with its data at virtual 0 (file
  offset 27000H); the first 44H bytes there are zero in the file, and nd500x's memory at the first
  instruction holds the same zeros (`diag_dumpat` at `0800065C`). The stack starts above them (`init` sets B
  to `08000044`), and no instruction in the trace names an address from `08000000` to `08000043` directly.
  So the warning comes from the compiler's own zero data, which nd500x loads from the file. What a real
  ND-500 has at those addresses is not measured.
- The second warning, NOT PREVIOUSLY DECLARED "M2", does not read through address 0. The routine end walks
  the names of the scope `08008E0C` (`080079C8`-`080079ED`); a name of the current level (`08008E34`, here
  2) whose kind field (bits 0-6 of +4) is 4 and whose byte +9 has bit 8H clear gives the message, its name
  in b.30 (`08007A3E`-`08007A64`, descriptor `08009CAC`). M2 is such a name: it was entered at line 7 and its
  routine was never read.

Ours: K4P90, K4P255 and K4P256 stay refused by name at line 7. The warnings of line 11 follow from the
state that lines 7 to 10 leave (the refused routine stays entered, level 2, `08008E68` = 0), and ours does
not build that state; what is left is in `docs/PLAN.md` row K4.
