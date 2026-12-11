# nd100-as: four changes for the ND-100 back end (2026-10-12)

The assembler `nd100-as` lives in its own repository (`norsk_data`, folder `nd100-as`). Four
things that `design.md` section 4 lists as "it cannot" are now done there. The changes are in
that repository's working tree, not committed and not installed: until the owner commits and
installs them, the `nd100-as` on the path is the old one and takes none of the new forms.

Nothing in this repository was changed. What the back end and `aout2brf` can drop is in
section 6; that work is still to do.

## 1. What is source and what is made from it

In the assembler's repository the instruction table is `nd100-instr.awk`. That one file is the
awk script and the table at once. `instr.h` is made from it by the Makefile:

```
cat nd100-instr.awk | awk -v flavor=AS -f nd100-instr.awk > instr.h
```

`instr.h` is checked in, so it shows up in the diff, but it was made again by `make` and not
edited by hand. The scanner `aslex.l` is turned into C by `lex` during the build.

## 2. `SAD SHR 20` is now 154760

**The manual** (ND-100 Reference Manual ND-06.014.02):

- Page 147, shift instructions: the word is `shift` bits 15-11, type bits 10-9, register
  bits 8-7, number bits 5-0. "Note that bit 6 in the instruction is ignored."
- Page 148: the number is "5 bits plus sign"; bit 5 = 1 is a right shift.
- Page 240 and page 247 (mnemonic tables): `SHR 000200 Shift right; gives negative shift
  counter.`

So SHR has the value 000200, and ND's assemblers take the count off it:
`SAD SHR 20` (octal) = 154600 + (000200 - 000020) = 154760. Bits 5-0 hold -16, and bit 6 comes
out set. The CPU does not look at bit 6, so 154660 and 154760 shift the same; they are two
words for one instruction. nd100-as had SHR as 000000 and wrote the six-bit count alone, hence
154660.

The same rule shows in real SINTRAN code (words in the carved SINTRAN listings of the
NDInsight repository): `154377 SHD SHR 1`, `154565 SHA SHR 13`, `156766 SAD ZIN SHR 12`,
`156171 SHT ZIN SHR 7` (counts in octal). Every one has bit 6 set.

**The fix:** `shr` is 0000200 in `nd100-instr.awk`; `shftarg()` in `nd100.c` takes the count
off the table value. Not keyed on one instruction: it holds for SHT, SHD, SHA and SAD with
and without ROT, ZIN, LIN.

**Not changed:** a left shift, and a right shift written as a negative number (`sha -3` is
still 154475). `shr 0` is still a zero count without bit 6.

Counts are decimal in nd100-as unless they start with `0`, so the back end keeps writing
`sad shr 16`.

| Source (nd100-as) | ND notation       | Manual says | Before | After  |
|-------------------|-------------------|-------------|--------|--------|
| `sad shr 16`      | SAD SHR 20        | 154760      | 154660 | 154760 |
| `sha shr 3`       | SHA SHR 3         | 154575      | 154475 | 154575 |
| `shd zin shr 2`   | SHD ZIN SHR 2     | 156376      | 156276 | 156376 |
| `sht shr 1`       | SHT SHR 1         | 154177      | 154077 | 154177 |
| `shd shr 1`       | SHD SHR 1         | 154377      | 154277 | 154377 |
| `sha shr 1`       | SHA SHR 1         | 154577      | 154477 | 154577 |
| `sad shr 1`       | SAD SHR 1         | 154777      | 154677 | 154777 |
| `sht shr 31`      | SHT SHR 37        | 154141      | 154041 | 154141 |
| `shd shr 31`      | SHD SHR 37        | 154341      | 154241 | 154341 |
| `sha shr 31`      | SHA SHR 37        | 154541      | 154441 | 154541 |
| `sad shr 31`      | SAD SHR 37        | 154741      | 154641 | 154741 |
| `sha shr 15`      | SHA SHR 17        | 154561      | 154461 | 154561 |
| `sha shr 17`      | SHA SHR 21        | 154557      | 154457 | 154557 |
| `sht rot shr 4`   | SHT ROT SHR 4     | 155174      | 155074 | 155174 |
| `sha rot shr 31`  | SHA ROT SHR 37    | 155541      | 155441 | 155541 |
| `sht zin shr 7`   | SHT ZIN SHR 7     | 156171      | 156071 | 156171 |
| `sha zin shr 8`   | SHA ZIN SHR 10    | 156570      | 156470 | 156570 |
| `sad zin shr 10`  | SAD ZIN SHR 12    | 156766      | 156666 | 156766 |
| `sht lin shr 1`   | SHT LIN SHR 1     | 157177      | 157077 | 157177 |
| `sad lin shr 1`   | SAD LIN SHR 1     | 157777      | 157677 | 157777 |
| `sha shr 0`       | SHA SHR 0         | 154400      | 154400 | 154400 |
| `sha -1`          | (plain number)    | 154477      | 154477 | 154477 |
| `sha -31`         | (plain number)    | 154441      | 154441 | 154441 |
| `sad zin -31`     | (plain number)    | 156641      | 156641 | 156641 |
| `sha 31`          | SHA 37            | 154437      | 154437 | 154437 |
| `sad rot 16`      | SAD ROT 20        | 155620      | 155620 | 155620 |
| `sha lin 31`      | SHA LIN 37        | 157437      | 157437 | 157437 |

"Manual says" for the SHR rows is the register word plus the type plus (000200 - count). For
the plain-number rows it is the six-bit count, which the manual (page 149) also allows.
"Before" and "After" were read from objects made by the old and the new assembler.

## 3. `COPY CM2 SA DA` is now 146755

**The manual:** page 152, the register operation word: RAD bit 10, C bit 9, I bit 8, CM1
bit 7, CLD bit 6, source bits 5-3, destination bits 2-0. With RAD = 1, "C = 1, I = 0" is ADC
(001000) and "C = 0, I = 1" is AD1 (000400). Page 154: `CM2 | CM1 AD1 | Two's complement`.
Page 246 (mnemonic table): `CM2 000600`. Page 156, example 2: `COPY CM2 SA DA`.

**What was wrong:** the table had `cm2` as 0001200. That is CM1 + ADC, "complement and add the
old carry", not CM1 + AD1.

**The fix:** `cm2` is 0000600 in `nd100-instr.awk`.

| Source               | Manual says | Before | After  |
|----------------------|-------------|--------|--------|
| `copy cm2 sa da`     | 146755      | 147355 | 146755 |
| `copy cm2 sd dd`     | 146711      | 147311 | 146711 |
| `copy cm2 sx dt`     | 146776      | 147376 | 146776 |
| `radd cm2 st db`     | 146663      | 147263 | 146663 |
| `radd cm2 cld sa dx` | 146757      | 147357 | 146757 |
| `copy cm1 ad1 sa da` | 146755      | 146755 | 146755 |
| `rsub st db`         | 146663      | 146663 | 146663 |
| `copy cm1 sa da`     | 146355      | 146355 | 146355 |
| `copy cm1 adc sa da` | 147355      | 147355 | 147355 |
| `radd ad1 sa dx`     | 146457      | 146457 | 146457 |
| `radd adc sa da`     | 147055      | 147055 | 147055 |
| `swap cld sa dd`     | 144151      | 144151 | 144151 |

The other register operation names (RADD, RSUB, COPY, SWAP, RAND, REXO, RORA, AD1, ADC, CLD,
CM1, the source and destination registers, EXIT, RCLR, RINC, RDCR, RMPY, RDIV, EXR) were
compared with the manual and are right.

## 4. A name that starts with a digit: write it in double quotes

```
	.globl	"5ENTR"
"5ENTR":
	jpl i	Lp0
	exit
Lp0:	.word	"5INIT"
```

- A quoted name works as a label (`"5ENTR":`), in an expression (`.word "5INIT"`,
  `jmp "7END"`), and where a directive takes a name (`.globl`, `.local`, `.comm`, `.lcomm`,
  `.set`, `.entry`).
- The name goes into the object file without the quotes: the symbol is `5INIT`.
  `"MAIN"` and `MAIN` are the same symbol.
- A quoted name is always a symbol, never an instruction or a directive.
- An empty name and a name with a backslash are errors.
- A bare `5INIT` is still the number 5 followed by a name, and an error, as before. Numbers
  are read the way they were.
- Where the assembler asks for a string (`.ascii`, `.asciz`, `.stabs`, `.file`,
  `.include`), a quoted text is still a string.

It is the form GNU as has for names that are not plain identifiers. It fits this scanner
because the string token was already there; a quoted text simply had no meaning in an
expression before.

## 5. The start address: `.entry name`

```
	.globl	MAIN
	.entry	MAIN
MAIN:
```

The symbol must get its value in the same file (before or after the line). One `.entry` in a
file. It does not make the symbol global.

Where it lands in the object file:

1. **The header word `a_entry`**: the sixth word of the header, bytes 10 and 11 of the file,
   low byte first. It holds the address of the symbol in words, counted like every symbol
   value in the file (text starts at 0). It was always 0 before.
2. **One symbol table entry of type 2AH (`N_MAIN`)** with the name of the symbol and the same
   address as its value. It stands in the symbol table where the `.entry` line stood.

Why two places: the header word cannot tell "starts at address 0" from "no start address
given", and it has no name. BRF's MAIN group needs the name.

Without `.entry` an object file is byte for byte what it was.

**For `aout2brf` this means:** it works as it is. It already looks for a symbol table entry
of type 2AH by name, and `.entry MAIN` writes that entry. Two details differ from the entry
the hand-written stab line gave: the value is the address (it was 0), and the header's entry
word is no longer always 0 (the comment in `aout2brf.h` says "entry (always 0)").

## 6. What the back end and `aout2brf` can drop

Checked on the five assembly files of `e2e_nd100` (HELLO, N100A to N100D): each was rewritten
by hand with the new forms and assembled with the new assembler. Text words and relocation
words came out the same as from the present text; only the names (no underscore), the value
of the 2AH entry and the header's entry word differ.

| Today                                                   | With the new assembler |
|---------------------------------------------------------|------------------------|
| `.word 0154760` (`WORD_SAD_SHR_16` in `emit100.c`)      | `sad shr 16`           |
| `copy cm1 ad1 sa da` (unary minus)                      | `copy cm2 sa da`       |
| `.word _5INIT` - an underscore in front of every external name | `.word "5INIT"` |
| `aout2brf`: one leading `_` taken off every name (`brf_name`) | no rule needed   |
| `.stabs "MAIN",0x2a,0,0,0`                              | `.entry MAIN`          |

`BUGS.md` nd100 D5 and D6 can be closed when the back end writes the instructions again.
`design.md` 4.1 to 4.4 and section 9 describe the old state.

The order matters: the new assembler must be installed before the back end writes the new
forms, because the old one refuses a quoted name and `.entry`, and gives the old words for
`shr` and `cm2`.

## 7. Tests and the before/after comparison

In the assembler's repository (`tests/run_tests.sh`):

- Before: 36 of 39 pass. The three that fail (`test_extern_addend`, `test_instr_delay`,
  `test_literal_distance`) were failing already; that repository's `ASSEMBLER-FIXES.md` names
  them as known. Their expected files are older than a change to the symbol table.
- After: 43 of 46 pass. The same three fail, with the same object bytes as before.
- Seven new tests: `test_instr_shr`, `test_instr_cm2`, `test_quoted_sym`, `test_entry`,
  `test_entry_data`, and two guards, `test_guard_shift` and `test_guard_rop`, whose expected
  files were made with the assembler from before the change.

Every `.s` and `.asm` file found in the assembler's repository, in this repository (source
and build tree) and in three more that use the assembler (nd100-tools, nd-bsd, nd100-pcc) was
assembled with the old and the new assembler, one right after the other: 494 files. 197 give
the same object bytes. 288 fail the same way with both (most are ND-500 assembly in this
repository's build tree, which is not for this assembler). 9 differ:

- 5 new tests of the assembler that use the new forms.
- 4 hand-written files outside the assembler's repository, all of them only in words with
  `SHR`, and only in bit 6: `stage1/smduboot.s` and `stage1/wduboot.s` in nd-bsd (2 words
  each), `lib/nd100/__ldiv.s` in nd100-pcc (2 words), `nd100-libc/src/crt/crt0_splitid.s` in
  nd100-tools (5 words).

No file in this repository gives different bytes: the back end does not write `shr` or `cm2`
today.

## 8. Not verified, and found on the way

- That a real ND-100 treats 154660 and 154760 alike was not measured on a machine. The
  manual says so (page 147), and the emulator nd100x looks only at bits 5-0.
- The `e2e_nd100` run of this repository (SINTRAN, the real linker) was not repeated with the
  rewritten files; only the object words were compared.
- **`banc` was wrong in the assembler's table (0177200, the word of `band`).** Fixed 2026-12-11
  after the real MAC was measured: BANC is 177000, as the manual says (pages 240 and 246;
  `docs/measurements/banc-real-mac-2026-12-11.md`). The back end does not write `banc`.
- The assembler limits a shift count to 31 both ways; the manual allows 32 right shifts. Not
  changed.
- `nd100-dump` (nd100-tools) prints the type of the 2AH entry as `?0a|EXT`; it has no name
  for it. `nd100-ld` passes over the entry as it does for other stabs entries.
