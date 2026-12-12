# Debugger Symbols in PCC-ND500

How source-level debug information (DBX "stabs") goes from the C compiler through the
assembler into the a.out symbol table.

```mermaid
flowchart LR
    A["cc1 -Xg<br/>stab.c"] --> B["intermediate code<br/>ICSTABS / ICSTABD / ICSTABN"]
    B --> C["cc2 rdic.c<br/>.stabs / .stabd / .stabn"]
    C --> D["nd500-as<br/>stab.c"]
    D --> E["a.out symbol table<br/>+ string table"]

    style A fill:#E3F2FD,stroke:#0D47A1,color:#000
    style B fill:#E0F7FA,stroke:#00838F,color:#000
    style C fill:#E0F7FA,stroke:#00838F,color:#000
    style D fill:#E0F7FA,stroke:#00838F,color:#000
    style E fill:#E8F5E9,stroke:#2E7D32,color:#000
```

## Turning it on

- Driver: `cc -g` sets `gflag` (`src/compiler/driver/cc.c:316`) and passes `-Xg` to cc1
  (`cc.c:685`).
- cc1: `-Xg` increments `gdebug` (`src/compiler/cc1/code.c:813-814`). Every stab function
  in `src/compiler/cc1/stab.c` returns at once when `gdebug` is 0.

## cc1: generating stabs

All in `src/compiler/cc1/stab.c`. Each function builds a string in `sbuf` and writes it as
an intermediate-code record with `ictxtcode()` (`code.c:89`), which prints
`&<code>\t<string>` (`TIC` is `'&'`, `src/compiler/common/iccode.h:43`).

| Function | Line | Called from | Emits |
|----------|------|-------------|-------|
| `outstab(sym)` | 118 | `FIXDEF(p)` (`src/compiler/common/macdefs.h:105`) | ICSTABS `"name:class<type>",...` for variables and typedefs |
| `fixarg(p)` | 71 | `FIXARG(p)` (`macdefs.h:106`) | ICSTABS `"name:p<type>",0xa0,0,size,offset` |
| `outstruct(szindex, paramindex)` | 563 | `FIXSTRUCT(p,q)` (`macdefs.h:107`) | ICSTABS `"tag:T<struct>",...` |
| `pfstab(sname)` | 690 | `cgram.y:159` (function definition) | ICSTABS `"name:F<type>"` (or `f` for static) |
| `psline()` | 630 | `code.c:303,556`, `scan.c:1181` | N_SOL via `pstab` when the file changes; N_SLINE via `pstabdot` when the line changes inside a function |
| `plcstab(level)` / `prcstab(level)` | 672 / 681 | `cgram.y:189,198` / `cgram.y:481` | N_LBRAC / N_RBRAC via `pstabdot` |
| `pstab(name, type, labelno)` | 596 | `psline` | ICSTABS `"name",0<type>,0,0,LL<n>`, or ICSTABN if the name is empty |
| `pstabdot(type, value)` | 614 | `psline`, `plcstab`, `prcstab` | ICSTABD `0<type>,0,0<value>` |

Note the number formats: `geninfo()` and `fixarg()` print the stab type in hex (`0x%x`);
`pstab()` and `pstabdot()` print type and value in octal (`0%o`).

### Symbol class letters (`outstab`, `pfstab`)

| Letter | Meaning |
|--------|---------|
| (none) | AUTO local |
| `r` | REGISTER |
| `S` | STATIC at file level (`slevel <= 1`) |
| `V` | STATIC inside a function |
| `G` | EXTDEF / EXTERN (not functions) |
| `t` | TYPEDEF |
| `p` | parameter (`fixarg`) |
| `F` / `f` | function, external / static (`pfstab`) |
| `T` | struct/union tag (`outstruct`) |

### Stab type values (`geninfo`, `stab.c:509`)

| Case | n_type | desc | value |
|------|--------|------|-------|
| extern function | N_FUN | size | `_name` |
| extern variable | N_GSYM | size | 0 |
| static function | N_FUN | size | `_name` |
| static variable, file level | N_STSYM (N_LCSYM if `stabLCSYM`) | size | `_name` |
| static variable, in function | N_STSYM (N_LCSYM if `stabLCSYM`) | size | `L<offset>` |
| register | N_RSYM | size | register number |
| parameter | N_PSYM | size | argument offset in bytes |
| other (locals) | N_LSYM | size | offset in bytes |
| type definitions (`p == nil`) | N_LSYM | 0 | 0 |

The N_* values come from the host's `<stab.h>` (`stab.c:15`; there is no `stab.h` in the
repository). On a glibc host (`/usr/include/bits/stab.def`) they are: N_GSYM 0x20,
N_FUN 0x24, N_STSYM 0x26, N_LCSYM 0x28, N_RSYM 0x40, N_SLINE 0x44, N_LSYM 0x80,
N_SOL 0x84, N_PSYM 0xa0, N_LBRAC 0xc0, N_RBRAC 0xe0.

### Type numbers

Type numbers are handed out in order by `entertype()` (`stab.c:272`, counter `tcount`
starting at 1). `inittypes()` (`stab.c:328`), run on the first `outstab()` call, defines
the built-in types first, so they get:

| Number | Type |
|--------|------|
| 1 | int |
| 2 | char |
| 3 | long |
| 4 | short |
| 5 | unsigned char |
| 6 | unsigned short |
| 7 | unsigned long |
| 8 | unsigned int |
| 9 | float |
| 10 | double |
| 11 | void |
| 12 | `???` (function argument placeholder, equal to int) |

Each is emitted as a range type, `"name:tN=rM;lower;upper;"`
(`maketype()`, `stab.c:360`). Later types (pointers, arrays, structs) get the next numbers.

## Intermediate code and cc2

IC opcodes (`src/compiler/common/iccode.h:111-113`):

| Code | Name | Assembly directive |
|------|------|--------------------|
| 56 | ICSTABS | `.stabs` |
| 57 | ICSTABD | `.stabd` |
| 58 | ICSTABN | `.stabn` |

cc2 copies the string unchanged into the directive (`src/compiler/cc2/rdic.c:365-376`,
formats `TSTABS`/`TSTABD`/`TSTABN` in `src/compiler/common/assdefs.h:68-70`:
`"\t.stabs\t%s\n"` etc.). Both are compiled only with `DBX` defined, which the compiler
Makefile sets (`src/compiler/Makefile:17`, `-DDBX`).

## nd500-as: stabs into the symbol table

Lexer tokens: `.stabs`, `.stabn`, `.stabd` (`src/nd500-as/lex.l:563-576`).
Grammar (`src/nd500-as/parse.y:495-521`):

```
.stabs "string", type, other, desc, value
.stabn type, other, desc, value
.stabd type, other, desc
```

`.stabd` is refused in the bss segment ("\".stabd\" not allowed in bss segment").

Pass 1 (`src/nd500-as/stab.c`, `stabs()`, `stabn()`, `stabd()`) writes each directive to
the stab intermediate file: an entry type letter (`S`, `N` or `D`), then `n_type` (1 byte),
`n_other` (1 byte), `n_desc` (2 bytes) and `n_value` (4 bytes). For `.stabd` the value is
the current location counter of the current segment (`SEG_SIZE(C_SEG)`). `.stabs` strings
are kept in a list (`save_stabstr`). Every directive adds one to
`seg_info.sym_tab_entries`, so stabs are counted in `a_syms` (`src/nd500-as/pass2.c:321`).

Pass 2 (`mk_stab_table()`, `stab.c:245`) runs after the normal symbols are written
(`pass2.c:213-217`) and writes one 12-byte entry per directive:

- `.stabs`: `n_strx` = offset of its string; the strings are appended to the string table
  after the normal symbol names (`mk_string_table`, `pass2.c:1000-1002`).
- `.stabn`, `.stabd`: `n_strx` = 0.
- `n_type`, `n_other`, `n_desc`, `n_value` as given (or the location counter for `.stabd`).
  A value expression must be defined by pass 2, otherwise "stab argument must be defined".

Note: `mk_stab_table()` writes each entry with `fwrite(&disk_stab, NLIST_SIZE, 1, obj_fptr)`
(`stab.c:297`), not through `aout_pack_nlist()` as the normal symbols are
(`pass2.c:941-953`). `n_strx` is therefore written in host byte order, and the `.stabd`
location counter is stored in pass 1 with `lit_add(STABFILE, sizeof(int), &(SEG_SIZE(C_SEG)))` (`stab.c:154`),
also host byte order. The rest of the a.out metadata is big-endian
(see [../../reference/nd500/AOUT_FORMAT.md](../../reference/nd500/AOUT_FORMAT.md)).

`src/include/nd500/a.out.h:116` defines `N_STAB` (0xe0) as the mask for debugging
entries; every stab type listed above has a bit set in that mask.
