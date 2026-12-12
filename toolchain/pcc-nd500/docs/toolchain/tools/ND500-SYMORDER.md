# nd500-symorder - Symbol Table Reordering Tool

**Source:** `src/nd500-symorder/nd500-symorder.c`
**Binary:** `bin/nd500-symorder`
**Origin:** NDIX Release 3 `symorder` ("nd500-symorder.c 3.1 87/12/15 (ported)";
earlier versions Logica 1.2, UCB 4.4; sort fix by jeb 26-02-85 - source lines 1-31)

`nd500-symorder` moves named symbols to the front of the symbol table of an
ND-500 a.out file, in the order given by a list file. The file is changed in
place. BSD and NDIX kernel builds used it so that often-used symbols come first
for debuggers and profilers.

## Usage

```bash
bin/nd500-symorder <orderlist> <file>
bin/nd500-symorder -h | --help
```

| Argument | Meaning |
|---|---|
| `orderlist` | Text file, one symbol name per line |
| `file` | ND-500 a.out file; modified in place |

`-h` or `--help` as the first argument prints the help text and exits 0. Any
other argument count prints the usage line and exits 1 (`nd500-symorder.c:71-80`).

Make a copy first if the original is needed:

```bash
cp kernel kernel.bak
bin/nd500-symorder symbols.sort kernel
bin/nd500-dump -s kernel
```

## Order list

- Each line is one name, used exactly as written: only the trailing newline is
  removed (`nd500-symorder.c:89-99`). Spaces, a carriage return, or a blank line
  become part of (or all of) a name. Write the name as it is in the symbol
  table, for example `_main`, not `main`.
- The list is stored in a fixed array of 100 entries (`SPACE`,
  `nd500-symorder.c:44,51`). The loop that reads the list does not check this
  limit, so a list longer than 100 lines writes past the end of the array. Keep
  the list at 100 lines or fewer.

## Input file

- The 32-byte header is read big-endian (`aout_unpack_exec`,
  `nd500-symorder.c:120-128`).
- The magic is checked with `N_BADMAG` from `src/include/nd500/a.out.h`, which
  accepts OMAGIC (0407), NMAGIC (0410), IMAGIC (0411) and ZMAGIC (0413);
  anything else gives `bad format` (`nd500-symorder.c:129-132`).
- `a_syms == 0` gives `is stripped` (`nd500-symorder.c:134-137`).
- A file shorter than the string table offset plus `sizeof(off_t)` gives
  `is in old format or truncated` (`nd500-symorder.c:139-143`).
- The symbol table offset is `N_SYMOFF` from `a.out.h`
  (`nd500-symorder.c:146`): `N_TXTOFF + a_text + a_data + a_trsize + a_drsize`,
  where `N_TXTOFF` is 2048 for ZMAGIC (the default `nd500-ld` output) and 32
  for the other magics. The string table follows the symbol table.
- Each symbol entry is the 12-byte on-disk record `struct nlist_ondisk`
  (`n_strx` 4, `n_type` 1, `n_other` 1, `n_desc` 2, `n_value` 4, big-endian,
  no `n_hash`), read and written with `aout_unpack_nlist` / `aout_pack_nlist`
  (`nd500-symorder.c:155-165`, `a.out.h` `NLIST_SIZE 12`).

The tool does not touch relocation records. Relocation records refer to symbols
by their index in the symbol table, so reordering a file that has relocations
(an object file, or `nd500-ld -r` output) makes those references point at the
wrong symbols. Use it only on files with `a_trsize` and `a_drsize` equal to 0,
which is what `nd500-ld` writes without `-r` when no symbols are left undefined.

## What it does

`nd500-symorder.c:153-255`:

1. Scan the symbol table from the start, one 12-byte entry at a time.
2. Skip entries with `n_strx == 0` (no name) or any `N_STAB` bit set (0xe0,
   debugging symbols).
3. Read the name from the string table and compare it with every name in the
   order list. A list entry matches only once.
4. On a match with list entry number `j` (counting from 0), swap the symbol
   with the one at table index `j`. Both files are closed and reopened, and the
   scan continues from the entry that was swapped in.
5. Stop when every list entry has been found or the table is exhausted.

So list line 1 ends up at index 0, line 2 at index 1, and so on. If a list
entry is not found, the symbol at that index is not moved there by this tool.
Only symbol entries are moved; the string table and all other parts of the file
are not changed and the file size stays the same.

Every swap closes and reopens the file, and each symbol name is compared with
every list entry, so the tool is slow on large tables; it is meant for build
scripts.

## Output and exit status

Names that were not found are listed on stderr; this is not an error
(`nd500-symorder.c:258-264`):

```
nd500-symorder: 2 symbol(s) not found:
  _missing_function
  _also_missing
```

| Exit status | Meaning |
|---|---|
| 0 | Done (also when some names were not found) |
| 1 | Error: usage, cannot open a file, `bad format`, `is stripped`, `is in old format or truncated`, `short file`, `read error on 2nd symbol`, write error, `ran out of memory (savestr)` |

## Example

```bash
cat > symbols.sort << EOF
_start
_main
_init
EOF

bin/nd500-ld -i -e _start -x -o kernel kernel.o   # no -r: no relocation records
bin/nd500-symorder symbols.sort kernel
bin/nd500-splitseg kernel
```

## See also

- [ND500-DUMP.md](ND500-DUMP.md) - view the symbol table before and after
- [ND500-LD.md](ND500-LD.md) - linker
- [ND500-SPLITSEG.md](ND500-SPLITSEG.md) - PSEG/DSEG splitter
- [AOUT_FORMAT.md](../../reference/nd500/AOUT_FORMAT.md) - a.out file format
