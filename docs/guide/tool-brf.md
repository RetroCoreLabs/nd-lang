# aout2brf and brfdump - ND-100 objects

BRF is the object format of the ND-100 under SINTRAN III: what the real MAC and PLANC-100 write and what the
BRF-LINKER loads. `nd100-as` writes a.out objects instead, so `aout2brf` converts them. Design and the reasons:
[be-nd100/design.md](../be-nd100/design.md) section 5.

## aout2brf

```text
aout2brf OBJECT.o -o NAME.BRF [-S NAME.srcmap [-b BASE]]
```

| Option | What it does |
|---|---|
| `-o NAME.BRF` | the BRF file to write; not left behind on failure |
| `-S NAME.srcmap` | also the source map for the nd100x debugger, from the `planc -g` line entries: `FILE:LINE -> ADDRESS` and `FUNC:NAME -> ADDRESS` |
| `-b BASE` | octal; added to every address of the map: where the linker loads the unit (default 0) |

Run 2026-12-12:

```bash
planc --target 100 hello.PLNC -o hello.100.s
nd100-as -u -o hello.100.o hello.100.s
aout2brf hello.100.o -o HELLO.BRF -S HELLO.srcmap
```

Exit status 0 written, 1 not (standard error says why).

## brfdump

```text
brfdump FILE.BRF [ENTRY]
```

Prints every group of a BRF file: its place in the file, the load address, the control number, the group name and its
words in octal; a checksum is marked `ok` or `BAD`. With `ENTRY` only the units that have a MAIN, LIBR or ENTR group of
that name (a library has many units). Exit status 0 when the whole file was read.

```text
--- unit 1
000000      0  17 BEG
000001      0  32 LONG
000002      0  24 LNF   465: 000000 000000 ...
00026F    465  14 MAIN  MAIN
...
0002A7    512  20 REF   5INIT
```

On a `mac -B` object it printed one summary line, `140 bytes, 1 units; groups: LF(1) x 4 BEG(17) x 1`, in place of
the groups. Decoded examples of real files: [be-nd100/brf-decoded.md](../be-nd100/brf-decoded.md).

`brfdump --help` is read as a file name (`brfdump: cannot read --help`).
