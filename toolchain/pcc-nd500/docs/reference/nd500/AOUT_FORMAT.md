# ND-500 a.out File Format

This is the a.out format written and read by this toolchain (nd500-as, nd500-ld,
nd500-dump, nd500-dis, nd500-splitseg, nd500-symorder, libaout). The definitions live in
`src/include/nd500/a.out.h`; the writers are `src/nd500-as/pass2.c` and `src/nd500-ld/ld.c`.

## Byte order

All metadata - the header, the symbol table, the relocation entries and the string table
size word - is stored **big-endian**, the byte order of the ND-500 and of the NDIX kernel's
exec. The tools run on little-endian hosts, so they never `read()`/`write()` these structs
directly; they go through the helpers in `src/include/nd500/a.out.h`:

| Helper | Purpose |
|--------|---------|
| `aout_be_get16`, `aout_be_get32`, `aout_be_put16`, `aout_be_put32` | Big-endian 16/32-bit load and store |
| `aout_pack_exec`, `aout_unpack_exec` | Header <-> 32 bytes |
| `aout_pack_nlist`, `aout_unpack_nlist` | `struct nlist_ondisk` <-> 12 bytes |
| `aout_pack_reloc`, `aout_unpack_reloc` | `struct relocation_info` <-> 8 bytes |

On-disk sizes: `AOUT_EXEC_DISK_SIZE` 32, `AOUT_NLIST_DISK_SIZE` 12, `AOUT_RELOC_DISK_SIZE` 8.

The text and data payload (machine code and initialized data) is emitted big-endian by
the assembler; the helpers only deal with the metadata.

## File layout

```
offset 0              header (32 bytes)
N_TXTOFF              text             a_text bytes
N_TXTOFF + a_text     data             a_data bytes
                      text relocation  a_trsize bytes
                      data relocation  a_drsize bytes
N_SYMOFF              symbol table     a_syms bytes (12 bytes per entry)
N_STROFF              string table     4-byte size word, then the strings
```

BSS is not stored in the file; only its size `a_bss` is in the header.

Offset macros (`src/include/nd500/a.out.h`):

```c
#define AOUT_PAGSIZ 2048
#define N_TXTOFF(x) ((x).a_magic == ZMAGIC ? AOUT_PAGSIZ : (uint32_t)sizeof(struct exec))
#define N_SYMOFF(x) (N_TXTOFF(x) + (x).a_text + (x).a_data + (x).a_trsize + (x).a_drsize)
#define N_STROFF(x) (N_SYMOFF(x) + (x).a_syms)
```

So text starts at file offset **2048** for ZMAGIC and at offset **32** (right after the
header) for every other magic. For ZMAGIC the linker fills bytes 32..2047 with zeros
(`src/nd500-ld/ld.c`, the padding loop after the header write). The reason, per the
comment in `a.out.h`: the NDIX kernel maps ZMAGIC text pages directly from file pages
starting at page 1 (2048-byte pages).

## Header (struct exec)

Eight 32-bit big-endian words, 32 bytes:

| Offset | Field | Meaning |
|--------|-------|---------|
| 0x00 | `a_magic` | Magic number (32-bit) |
| 0x04 | `a_text` | Text size in bytes |
| 0x08 | `a_data` | Initialized data size in bytes |
| 0x0C | `a_bss` | BSS size in bytes |
| 0x10 | `a_syms` | Symbol table size in bytes (entries x 12) |
| 0x14 | `a_entry` | Entry point |
| 0x18 | `a_trsize` | Text relocation size in bytes (entries x 8) |
| 0x1C | `a_drsize` | Data relocation size in bytes (entries x 8) |

### Why the magic is 32 bits

The header must match, byte for byte, the header the NDIX kernel reads on exec:
`struct Ux_A` in the kernel's `h/user.h` is eight 32-bit big-endian words, and
`kern_exec.c` does `switch (ux_mag) { case 0413: ... }` on the first word. A 16-bit magic
followed by 16 bits of padding would put the value in the wrong half of the word and the
kernel would see `0x010b0000` and fail with ENOEXEC. (Source: the comment at the top of
`struct exec` in `src/include/nd500/a.out.h`.) The first four bytes of a ZMAGIC
executable are therefore `00 00 01 0b`.

The a.out.h comment maps the fields 1:1 to Ux_A: `a_syms`=Ux_ssize, `a_entry`=Ux_entloc,
`a_trsize`=Ux_unused, `a_drsize`=Ux_relflg.

### Magic numbers

| Octal | Hex | Name | Written by |
|-------|-----|------|------------|
| 0407 | 0x107 | OMAGIC | nothing in this toolchain |
| 0410 | 0x108 | NMAGIC | nothing in this toolchain |
| 0411 | 0x109 | IMAGIC | nd500-as, always (`src/nd500-as/pass2.c:315`); nd500-ld with `-i` |
| 0413 | 0x10B | ZMAGIC | nd500-ld, default (`src/nd500-ld/ld.c:1372`: `iflag ? IMAGIC : ZMAGIC`) |

`N_BADMAG(x)` is true for any value other than these four. nd500-splitseg accepts only
OMAGIC or IMAGIC input, so a kernel that is to be split must be linked with `ld -i`.

### Segment sizes

- nd500-as rounds `a_text`, `a_data` and `a_bss` up to an even number of bytes
  (`src/nd500-as/pass2.c:318-320`).
- nd500-ld rounds `a_text` up to 2048 unless `-i` is given, and rounds `a_data` up to
  2048 only with `-z` (`src/nd500-ld/ld.c:1373-1375`).

### a_entry

- nd500-as always writes `a_entry = 4` (`src/nd500-as/pass2.c:327`). The value has no
  meaning in an object file.
- nd500-ld sets `a_entry` to the value of the symbol named with `-e sym`, which must be an
  external text symbol (otherwise it reports "entry point not in text"); without `-e`,
  `a_entry` is 0 (`src/nd500-ld/ld.c:1383-1389`).

### Relocation sizes in linked files

nd500-ld writes `a_trsize = a_drsize = 0` and no relocation tables unless `-r` is given
(`src/nd500-ld/ld.c:1390-1391`).

## Text and data

Text and data are raw bytes as the assembler emitted them. Text and data live in separate
address spaces on the ND-500 (program memory and data memory). nd500-ld relocates text
from origin 0 and data from origin 0 unless `-T hex` or `-D hex` sets another origin
(`src/nd500-ld/ld.c:348,556-564,1263-1264`).

## Relocation entries

In-memory struct (`src/include/nd500/a.out.h`):

```c
struct relocation_info {
    int      r_address;     /* Offset in segment */
    unsigned r_symbolnum:24,/* Symbol index or segment */
             r_pcrel:1,     /* PC relative */
             r_length:2,    /* 0=byte, 1=word, 2=long */
             r_extern:1,    /* External symbol */
             r_pad:4;       /* Padding */
};
```

On disk, 8 bytes, two big-endian words (`aout_pack_reloc`):

| Bytes | Content |
|-------|---------|
| 0-3 | `r_address` |
| 4-7 | bits 31..8 `r_symbolnum`, bit 7 `r_pcrel`, bits 6..5 `r_length`, bit 4 `r_extern`, bits 3..0 `r_pad` |

- `r_length` is the size of the field being patched: 0 = 1 byte, 1 = 2 bytes, 2 = 4 bytes
  (nd500-as sets `r_length = n >> 1` with n the byte count, `src/nd500-as/utility.c:129`).
- `r_extern = 1`: `r_symbolnum` is the index of an entry in the symbol table.
- `r_extern = 0`: `r_symbolnum` holds a segment type. nd500-as writes the symbol's
  `n_type & (N_TYPE | N_EXT)` (`src/nd500-as/pass2.c:849-851`); nd500-ld masks it with
  `N_TYPE` and relocates by the new position of that segment (`src/nd500-ld/ld.c:1819-1825`).
- nd500-as sets `r_pcrel` only for external references; for local ones it is 0
  (`src/nd500-as/pass2.c:851,861`).

## Symbol table

The in-memory `struct nlist` in a.out.h has a pointer union and an extra `n_hash` field
used only by the linker. The file never contains that struct. On disk each entry is
`struct nlist_ondisk`, **12 bytes**, no `n_hash` (`NLIST_SIZE` = 12):

```c
struct nlist_ondisk {
    int32_t       n_strx;   /* String table index */
    unsigned char n_type;   /* Type flag */
    char          n_other;  /* Auxiliary type info */
    int16_t       n_desc;   /* Description (used by stabs) */
    uint32_t      n_value;  /* Value/address */
} __attribute__((packed));
```

| Bytes | Field | Notes |
|-------|-------|-------|
| 0-3 | `n_strx` | Byte offset into the string table (big-endian). 0 = no name. |
| 4 | `n_type` | Type bits, see below |
| 5 | `n_other` | nd500-as writes 0 for normal symbols (`pass2.c:913`) |
| 6-7 | `n_desc` | Big-endian 16-bit; nd500-as writes 0 for normal symbols (`pass2.c:916`), stabs carry their descriptor here |
| 8-11 | `n_value` | Big-endian value/address |

Number of entries = `a_syms / 12`.

`n_type` values (a.out.h):

| Name | Value | Meaning |
|------|-------|---------|
| `N_UNDF` | 0x00 | Undefined |
| `N_ABS` | 0x02 | Absolute |
| `N_TEXT` | 0x04 | Text |
| `N_DATA` | 0x06 | Data |
| `N_BSS` | 0x08 | BSS |
| `N_COMM` | 0x12 | Common (allocated by the linker) |
| `N_EXT` | 0x01 | External bit, ORed with the above |
| `N_TYPE` | 0x1e | Mask for the type bits |
| `N_STAB` | 0xe0 | Mask: any of these bits set means a debugger (stab) entry |

`N_UNDF | N_EXT` with `n_value != 0` is a common symbol: `n_value` is its size, and the
linker turns it into `N_EXT | N_COMM` and allocates it (`src/nd500-ld/ld.c:1237-1250`).

Order written by nd500-as: all normal symbols first (`mk_symbol_table`, `pass2.c:904`), then
the stab entries (`mk_stab_table`, `src/nd500-as/stab.c:245`). For BSS symbols nd500-as
stores `value + a_data` in `n_value` (`pass2.c:931-932`).

## String table

```
N_STROFF + 0    size (32-bit big-endian), counts itself
N_STROFF + 4    first string, NUL-terminated
                next string ...
```

- The size word includes its own 4 bytes, so an empty string table has size 4.
  nd500-ld calls this `STRTAB_HDR_SIZE` = 4 (`src/nd500-ld/ld.c:49`).
- The first string is at offset 4; `n_strx` values are offsets from `N_STROFF`.
  nd500-as starts at 4 (`pass2.c:910`) and nd500-ld starts at 4 (`ld.c:395`).
- nd500-as writes the normal symbol names first, then the stab strings
  (`mk_string_table`, `pass2.c:977-1005`).

## Object file or executable?

The magic number does not tell: nd500-as writes IMAGIC, and `ld -i` also writes IMAGIC.
`aout_detect_file_type()` in `src/lib/aout/aout_utils.c:18-55` decides in this order:

1. `a_trsize > 0` or `a_drsize > 0` -> object file.
2. Any symbol with `(n_type & N_TYPE) == N_UNDF` and `N_EXT` set (true undefined
   references and common symbols alike) -> object file.
3. `a_syms == 0` -> stripped executable.
4. Otherwise -> executable.

nd500-dump and nd500-dis use this function through libaout (see
[src/lib/aout/README.md](../../../src/lib/aout/README.md)).

## Inspecting files

`bin/nd500-dump` options (`src/nd500-dump/nd500-dump.c:1175-1190`):

| Option | Shows |
|--------|-------|
| `-h` | Header |
| `-s` | Symbol table |
| `-u` | Undefined symbols only |
| `-r` | Relocations |
| `-t` | String table |
| `-d` | Detailed/debug information |
| `-x` | Hex dump of text and data |
| `-N` | Treat the input as NRF (ND Relocatable Format) instead of a.out |
| `-a` | Same as `-h -s -r -t` |

## Sources

- `src/include/nd500/a.out.h` - structures, magic numbers, offset macros, pack/unpack helpers
- `src/nd500-as/pass2.c` - object file writer
- `src/nd500-ld/ld.c` - linker reader and executable writer
- `src/lib/aout/aout_utils.c` - shared reader and file-type detection
