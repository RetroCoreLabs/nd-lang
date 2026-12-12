# nd500-dis - ND-500/ND-5000 disassembler

`nd500-dis` disassembles ND-500 machine code from a.out files, SINTRAN III
DOM/SEG files, NRF relocatable files and raw binary segments (PSEG).

Source: `nd500-dis.c`, `nd500_color.c`, `nd500_color.h`, and the generated
instruction table `nd500_instructions.h`.

## Building

```bash
cd src/nd500-dis
make
```

`make` copies the binary to `bin/nd500-dis` at the repo root. It links
`libaout`, `libdom` and `libnrf` from `src/lib/`, plus the system library
`libcjson` (used for `-j`), so the cJSON development package must be installed.

The instruction table `nd500_instructions.h` is generated from the assembler
tables (`src/nd500-as/instrtab.h`, `src/nd500-as/oprndtab.h`) by

```bash
nd500-opcodes -f disasm -o nd500_instructions.h
```

The Makefile runs this automatically when the table is missing or older than
`bin/nd500-opcodes` or the assembler tables. `make regenerate` forces it. See
[../nd500-opcodes/README.md](../nd500-opcodes/README.md).

## Usage

```
nd500-dis [options] <input-file>
```

Running with no input file, or with an unknown option, prints the usage text
to stderr and exits with status 1. There is no `--help` option.

### Options

| Option | Argument | Effect |
|--------|----------|--------|
| `-a` | | Show address and instruction bytes on every line |
| `-x` | | Numbers in hexadecimal (default). Also turns on `-a` |
| `-o` | | Numbers in octal (addresses, bytes and operands). Also turns on `-a` |
| `-d` | | Operand values and offsets in decimal (signed values keep their minus sign). Also turns on `-a`. Addresses and instruction bytes are still printed in hex |
| `-j` | | JSON output (see below) |
| `-s` | `<offset>` | Start at this offset into the code, read as hex (`-s 100` = 0x100) |
| `-n` | `<count>` | Stop after `<count>` instructions |
| `-l` | `<bytes>` | Only the first `<bytes>` bytes. Decimal, or hex with `0x`. Applied to raw and NRF input only; ignored for a.out and DOM/SEG |
| `-b` | `<address>` | Base address added to every displayed address, read as hex. For DOM/SEG it replaces the address taken from the segment descriptor |
| `-S` | `<num>` | DOM only: disassemble only segment `<num>` |
| `-O` | `<file>` | Write the disassembly to `<file>` instead of stdout. Errors still go to stderr |
| `-ansi` | | Force ANSI colour on |
| `-noansi` | | Force ANSI colour off |

Sources: option string `"axodjs:n:l:b:O:S:"` and the `switch` that follows
it in `main()` in `nd500-dis.c`; `-ansi`/`-noansi` are removed from `argv`
by hand before `getopt` runs.

Exit status: 0 on success, 1 on any error (cannot open or read the file, bad
a.out magic, out of memory, bad arguments).

## Input file types

The type is chosen by `detect_file_type()` in `nd500-dis.c`, in this order:

1. **DOM or SEG** - `dom_detect_file_type()` in `src/lib/dom/dom_utils.c`
   checks byte 6 of the file. Bit 7 (IS_ND500) must be set. If bit 4
   (IS_DOMAIN_FILE) is also set the file is a DOM, otherwise a SEG. A SEG
   candidate is rejected (treated as raw) when its program descriptor at
   0x14/0x18 does not fit inside the file.
2. **a.out** - the 32-byte header is read big-endian and the magic must be
   OMAGIC (0407), NMAGIC (0410), IMAGIC (0411) or ZMAGIC (0413)
   (`N_BADMAG` in `src/include/nd500/a.out.h`).
3. **NRF** - NRF has no magic number, so a file that is neither DOM/SEG nor
   a.out is treated as NRF when its name ends in `.nrf` (any case).
4. **Raw binary** - everything else is disassembled as flat code starting at
   offset 0.

### a.out

Only the text segment is disassembled, from its start (the entry point is
reported in the header comment but code before it is not skipped). The text
starts at file offset 2048 for ZMAGIC and right after the 32-byte header for
the other magics (`N_TXTOFF` in `a.out.h`). Symbols from the symbol table are
printed as labels, relocations and branch targets are resolved to symbol
names, and undefined externals are listed in the header comment. The file is
reported as an object or an executable using `aout_detect_file_type()` from
`src/lib/aout/`.

### DOM and SEG

A DOM holds up to 32 segments (`DOM_MAX_SEGMENTS`, `src/include/nd500/dom.h`)
behind a 4096-byte header. `nd500-dis` lists every used segment, then
disassembles the program part of every segment that has one and is not a
linked (external) segment. `-S` limits this to one segment.

Display base address of each segment, in order of preference:
`-b` if given, else the program address from the segment descriptor if it is
non-zero, else segment number shifted left by 27 (segment 1 = 0x08000000).
For a SEG file the last fallback uses the program's logical segment number.

If the entry point from the header lies inside a segment, disassembly of that
segment starts at the entry point instead of at offset 0. `-s` overrides this.

Data parts are listed but not disassembled.

### NRF

The NRF load stream is replayed by `nrf_reconstruct()` in libnrf
(`src/include/nrf_utils.h`) to rebuild the program segment, which is then
disassembled like a raw binary. Module names and languages are listed in the
header comment (first 20; `nd500-dump -N` lists them all).

Limitation: the reconstructor does not resolve symbol references (REF, DRF,
LRF) or MIS symbol arithmetic. Those bytes are left as zero, so instructions
at those spots can decode wrongly. The header prints a CAUTION line with the
number of affected groups when there are any.

### Raw binary (PSEG)

A file with no recognised header is disassembled from offset 0. Addresses are
file offsets unless `-b` is given. `nd500-splitseg` produces such files
(`.pseg` for code, `.dseg` for data). A `.dseg` file is data, so its
disassembly is meaningless.

## Examples

```bash
nd500-dis program.o                     # plain listing
nd500-dis -a program.o                  # with addresses and bytes
nd500-dis -o program.o                  # octal
nd500-dis -s 100 -n 10 program.o        # 10 instructions from offset 0x100
nd500-dis -a -noansi -O out.txt prog.o  # to a file, no colour codes
nd500-dis -j program.o > program.json   # JSON

nd500-dis -a -b 0x08000000 kernel.pseg  # kernel text at its load address
nd500-dis -l 0x1000 kernel.pseg         # first 4 KB only

nd500-dis -a program.dom                # all program segments of a DOM
nd500-dis -a -S 1 program.dom           # segment 1 only
nd500-dis -a module.nrf                 # NRF object
```

0x08000000 is the NDIX kernel text base (`_Textbase` in
`examples/05-c-kernel/locore.s`).

## Output

### Text

A header of `;` comment lines (file name, file type, sizes, segments,
unresolved externals), then one instruction per line. An opcode that is not in
the table prints as `???` with its value. With `-a` (or `-x`/`-o`/`-d`) each
line starts with the address and the instruction bytes.

### JSON (`-j`)

One object `{ "instructions": [...], "count": N }`. Each instruction has:

| Field | Meaning |
|-------|---------|
| `address` | Offset of the instruction in the code |
| `opcode` | Opcode value (1- or 2-byte) |
| `mnemonic` | Base mnemonic from the table |
| `full_mnemonic` | Mnemonic with data-type and register prefix |
| `opcode_length` | 1 or 2 |
| `operand_count` | Operand count from the table |
| `operands` | Array of `{ address_code, text, bytes }` |
| `total_length` | Instruction length in bytes |
| `hex_bytes` | Instruction bytes in hex (first 16 at most) |
| `assembly` | Full instruction text |

In JSON mode an unknown opcode is skipped, not reported.

### Colour

Colour is on when stdout is a terminal and `TERM` contains one of `xterm`,
`ansi`, `vt100`, `rxvt`, `screen`, `tmux`, `linux` or `color`
(`nd500_color.c`). `-ansi` and `-noansi` override this.

## Decoding notes

- Code is big-endian. A first byte of 0xFC or higher starts a 2-byte opcode
  read high byte first; any other byte is a 1-byte opcode
  (`disassemble_instruction()` in `nd500-dis.c`).
- Opcodes are looked up in `nd500_instructions.h`. That table has 1078
  entries (`ND500_INSTRUCTION_COUNT`): one per opcode value per register or
  data-type variant, 1048 distinct opcode values, 241 distinct mnemonic
  strings. 22 opcode values appear more than once, always with the same
  mnemonic but different data-type variants (for example W and F of
  `laddr`); `lookup_instruction()` picks the entry with the lowest variant
  number, so `laddr` decodes as the W form. See the nd500-opcodes
  README.
- Operands marked as direct in the table are read as raw bytes without an
  address code; the others start with an address code.

## See also

- [../nd500-opcodes/README.md](../nd500-opcodes/README.md) - the tool that generates the instruction table
- [../../docs/toolchain/tools/ND500-DUMP.md](../../docs/toolchain/tools/ND500-DUMP.md) - headers, symbols, relocations
- [../../docs/toolchain/tools/ND500-SPLITSEG.md](../../docs/toolchain/tools/ND500-SPLITSEG.md) - produces PSEG/DSEG files
- ../../docs/reference/nd500/instructions.md (ND-500 Reference Manual ND-05.009; the transcription is not kept in this repository) - instruction reference
- [../../docs/architecture/ND500_INSTRUCTION_DECODE.md](../../docs/architecture/ND500_INSTRUCTION_DECODE.md) - instruction encoding
