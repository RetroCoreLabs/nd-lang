# nd100-dis

A disassembler for the Norsk Data ND-100 and ND-110 minicomputers.
Decodes 16-bit machine code back to assembly mnemonics with symbol labels,
branch target resolution, relocation annotations, and MON call identification.

Supports three input formats:

- **a.out16** - Object files and executables produced by the ND-100 assembler and linker
- **BPUN** - Bootstrap punch files (standard and FloMon floppy boot sectors)
- **Raw binary** - Plain 16-bit little-endian word files

## Building

```bash
make
```

No dependencies beyond a standard C compiler. The tool is fully standalone.

## Usage

```
nd100-dis [options] file
```

### Options

| Flag | Description | Default |
|------|-------------|---------|
| `-a` | Show address and raw word prefix | off |
| `-o` | Octal number format | **default** |
| `-x` | Hexadecimal number format | off |
| `-d` | Decimal number format | off |
| `-s <off>` | Start at word offset | 0 |
| `-n <cnt>` | Disassemble N instructions only | all |
| `-b <addr>` | Override base address | 0 / from file |
| `-O <file>` | Output to file | stdout |
| `-r` | Show relocation comments | auto for .o |
| `-S` | Show symbol labels | auto for a.out16 |
| `-110` | ND-110 instruction set mode | ND-100 |

### Examples

**Disassemble a linked executable with addresses:**
```
$ nd100-dis -a program.out

; nd100-dis: program.out (a.out16 executable)
; entry: 000000
; text: 6 words, data: 0 words, bss: 0 words

_start:
000000  044000  	LDA 0
000001  004405  	STA ,B 5
000002  060024  	ADD 24
000003  066003  	SUB ,X 3
000004  124000  	JMP 0		; -> 000004
000005  130376  	JAP -2		; -> 000003
```

**Disassemble a BPUN floppy boot sector:**
```
$ nd100-dis -a FLOPPY.IMG

; nd100-dis: FLOPPY.IMG (BPUN FloMon)
; start: 000000
; boot: 000002
; load address: 000000
; words: 64

000000  001640  	STZ I ,B -140
000001  003533  	STZ I ,B ,X 133
000002  165562  	IOX 1562	; FLP1 Read Status 1 (Read) [b1=IntEna; b2=Active; b3=Ready; b4=ErrOR; b5=DelRec; b7=HardErr; b15=DualDensity]
000003  130434  	JAN 34		; -> 000037
000004  170420  	SAA 20
000005  165563  	IOX 1563	; FLP1 Load Control (Write) [b1=IntEna; b2=Autoload; b3=Test; b4=Clear; b5=Streamer; b8=ExecCmd]
```

**Disassemble an object file with relocations:**
```
$ nd100-dis -a -r module.o

; nd100-dis: module.o (a.out16 object (relocatable))
; entry: 000000
; text: 3 words, data: 0 words, bss: 0 words

_start:
000000  044402  	LDA ,B 2	; reloc: TEXT
000001  004403  	STA ,B 3
000002  124000  	JMP 0		; reloc: UNDEXT (_start)
```

**Disassemble raw binary in hexadecimal:**
```
$ nd100-dis -a -x firmware.bin

; nd100-dis: firmware.bin (raw binary, 128 words)

0000  4800  	LDA 0
0001  0805  	STA ,B 5
```

**Extract a range of instructions:**
```
$ nd100-dis -a -s 10 -n 5 program.out
```

**Use ND-110 instruction set mode:**
```
$ nd100-dis -110 nd110_code.bin
```

## File Format Detection

nd100-dis automatically detects the input format:

1. **a.out16** - First two bytes match magic number 0407 (octal)
2. **BPUN** - ASCII preamble containing octal digits and `/` delimiter, terminated by `!`.
   Handles both standard BPUN files and FloMon floppy boot sectors (where each byte
   is padded with a leading 0x00 byte)
3. **Raw binary** - Fallback for anything else; treats file as a stream of
   little-endian 16-bit words

## Output Features

- **Symbol labels** - Automatically displayed for a.out16 files with symbol tables
- **Branch targets** - Conditional and unconditional branches show the target address,
  resolved to a symbol name when available
- **MON call names** - All 231 SINTRAN III monitor calls are annotated from a built-in
  lookup table, showing descriptive name, short mnemonic, and octal number
  (e.g. `; EnableEscape / EESCF (72B)`)
- **IOX device annotations** - IOX instructions are annotated with device name, register name,
  direction (Read/Write), and bit field descriptions from a built-in 180-entry device table
  covering RTC, ND500, LP, CON, PTR, SMD, and FLP controllers
- **Relocation comments** - Object file relocation types shown for each relocated word
- **Data segment** - Displayed as `.word` directives with ASCII characters in comments

## ND-100 vs ND-110

The `-110` flag enables ND-110-specific instruction decoding. Three opcode ranges
differ between the two processors:

| Opcode | ND-100 | ND-110 |
|--------|--------|--------|
| 0140133 | (undefined) | VERSN |
| 0140500-0140517 | USER1 | WGLOB, RGLOB, INSPL, REMPL, ... |
| 0140700-0140707 | USER2 | LASB, SASB, LACB, SACB, ... |

## Testing

```bash
make test
```

Runs 25 tests covering memory reference instructions, branch targets, symbol labels,
raw binary mode, address display, number formats, range limiting, relocation display,
file output, and ND-110 mode.

## Related Tools

- [nd100-ld](../nd100-ld/) - Linker for a.out16 object files
- [nd100-dump](../nd100-dump/) - a.out16 object file inspector
- [nd100-libc](../nd100-libc/) - Minimal C standard library for bare-metal ND-100

## License

BSD 3-Clause. See [LICENSE](../LICENSE).
