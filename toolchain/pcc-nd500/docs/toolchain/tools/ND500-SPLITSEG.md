# nd500-splitseg - PSEG/DSEG Segment Splitter

**Source:** `src/nd500-splitseg/nd500-splitseg.c`
**Binary:** `bin/nd500-splitseg`
**Origin:** NDIX-C `splitseg` ("Release 3, @(#) splitseg.c 3.1 87/12/15", source header line 4)

`nd500-splitseg` copies the text segment of a linked ND-500 a.out file into a
`.pseg` file (program segment) and the data segment plus bss into a `.dseg`
file (data segment). The ND-500 keeps instructions and data in separate
address spaces, and the NDIX kernel build loads the two parts separately.

## Usage

```bash
bin/nd500-splitseg <a.out-file>
```

Exactly one argument; otherwise the usage text is printed and the exit status is
1 (`nd500-splitseg.c:99-102`).

## Input requirements

- A 32-byte a.out header, read big-endian (`nd500-splitseg.c:73-87`).
- Magic OMAGIC (0407) or IMAGIC (0411); anything else is rejected
  (`nd500-splitseg.c:47`, `nd500-splitseg.c:120-128`).

`nd500-ld` writes ZMAGIC (0413) by default and IMAGIC with `-i`; it never
writes OMAGIC (`src/nd500-ld/ld.c:1372`). So link with `-i`:

```bash
bin/nd500-ld -i -e _start -x -o kernel kernel.o    # IMAGIC (0411)
bin/nd500-splitseg kernel                          # kernel.pseg, kernel.dseg
```

A default (ZMAGIC) link is rejected with:

```
nd500-splitseg: bad magic number (0x10b)
Expected OMAGIC (0407) or IMAGIC (0411)
Link with: ld -i -o output ...
```

The tool does not check relocation or symbol-table sizes; they are simply not
copied.

## Output files

The names are the input name with `.pseg` / `.dseg` appended; nothing is
stripped (`nd500-splitseg.c:137-142`). The input name is cut to 246 characters
first.

| Input | PSEG | DSEG |
|---|---|---|
| `kernel` | `kernel.pseg` | `kernel.dseg` |
| `program.out` | `program.out.pseg` | `program.out.dseg` |

Both files are created with mode 0666 (minus the umask) and are truncated if
they exist (`nd500-splitseg.c:147`, `nd500-splitseg.c:178`).

### PSEG

- `a_text` bytes copied from file offset 32 (`nd500-splitseg.c:158-167`).
- No header, no symbols, no relocations.
- Padded to the next multiple of 2048 bytes (`nd500-splitseg.c:170`).

### DSEG

- `a_data` bytes copied from file offset `32 + a_text`
  (`nd500-splitseg.c:192-201`).
- Then `a_bss` bytes of zeros, made by seeking forward and writing one zero
  byte, so the bss is a hole in a sparse file (`nd500-splitseg.c:204-218`).
- Padded to the next multiple of 2048 bytes (`nd500-splitseg.c:220-223`).

The text offset is fixed at 32 (`nd500-splitseg.c:50`). That matches the
OMAGIC and IMAGIC layout in `src/include/nd500/a.out.h` (`N_TXTOFF`: 2048 only
for ZMAGIC, otherwise the 32-byte header size).

### Padding

`pad()` (`nd500-splitseg.c:245-263`): if the size is not a multiple of 2048,
seek to the last byte of the next 2048-byte boundary and write one zero byte.
A size that is already a multiple of 2048 (including 0) gets no padding, so an
empty data+bss gives an empty `.dseg`.

| Size | Output file size |
|---|---|
| 736 | 2048 |
| 2100 | 4096 |
| 5000 | 6144 |

Because holes are used, `ls -l` shows the full logical size while `du` can show
much less for a large bss.

## Load addresses

`nd500-splitseg` writes no addresses anywhere: the output files are raw bytes
and the tool never reads `a_entry` or any symbol. Where the two files are
placed in memory is decided by whatever loads them. In the example kernel,
`examples/05-c-kernel/locore.s:25-26` defines the symbols
`_Textbase = 0x08000000` and `_Physbase = 0x10000000`; those are symbols of
that example, not something this tool uses.

## Console output

On success the tool prints the input format, the text size, the data and bss
sizes and the output names, for example:

```
Input format: IMAGIC (0411 octal = 0x109 - ND-500 specific)
Creating PSEG (text segment): kernel.pseg
  Text size: 736 bytes
  PSEG created successfully

Creating DSEG (data segment): kernel.dseg
  Data size: 72 bytes
  BSS size:  0 bytes
  Total:     72 bytes (0x48)
  DSEG created successfully

Split complete!
  PSEG: kernel.pseg (instruction segment)
  DSEG: kernel.dseg (data segment)
```

(format strings at `nd500-splitseg.c:131-135`, `155-156`, `173`, `186-190`,
`229-232`; the sizes are only an illustration).

## Error messages

| Message | Cause |
|---|---|
| `cannot open file '<name>'` | Input missing or unreadable (`:105-110`) |
| `cannot read a.out header` | Fewer than 32 bytes could be read (`:113-118`) |
| `bad magic number (0x...)` | Not OMAGIC or IMAGIC (`:121-128`) |
| `cannot create '<name>.pseg'` / `'.dseg'` | Output cannot be created (`:147-153`, `:178-184`) |
| `unexpected EOF after N bytes` | The file is shorter than the header sizes say (`:282-289`) |

The usage text still says "Input file must be OMAGIC format (0407)"
(`nd500-splitseg.c:320`); IMAGIC is accepted too.

## Inspecting the output

```bash
bin/nd500-dis -a -b 8000000 kernel.pseg   # -b: hex base address for the listing
hexdump -C kernel.dseg | head
```

`nd500-dis` options are parsed at `src/nd500-dis/nd500-dis.c:2070-2082`
(`-b` and `-s` are read as hex).

## See also

- [ND500-LD.md](ND500-LD.md) - linker, output formats
- [AOUT_FORMAT.md](../../reference/nd500/AOUT_FORMAT.md) - a.out layout
- [examples/05-c-kernel/README.md](../../../examples/05-c-kernel/README.md) - kernel build example
