# Porting notes: host byte order and word size

The ND-500 is a 32-bit big-endian machine. The original assembler and linker ran on the
ND-500 itself (or on another 32-bit big-endian host), so their code assumed that host
and target store numbers the same way. This toolchain now runs on 64-bit little-endian
hosts (x86-64, ARM64). This page lists where that difference matters and how each place
handles it.

## What is written big-endian, and where

| Output | Where it is done | Host dependence |
|---|---|---|
| a.out header, symbol table, relocations, string-table size | pack/unpack helpers `aout_be_get16/32`, `aout_be_put32`, `aout_pack_exec` and friends in `src/include/nd500/a.out.h` (from line ~128); used by `nd500-as`, `nd500-ld`, `nd500-dump`, `nd500-dis`, `nd500-symorder` and `libaout`. `nd500-splitseg` decodes the header big-endian with its own code | none: byte shifts |
| Instruction opcodes | `src/nd500-as/instrs.c:156-167`: a 2-byte opcode is written as `opcode >> 8`, then `opcode & 0xFF` | none: byte shifts |
| Integer constants in instructions and data | `src/nd500-as/arithmetic.c:592-605` (`v_str_cvt()`, case `T_S_INT`) | **assumes a little-endian host**, see below |
| `.float` / `.double` constants | `src/nd500-as/arithmetic.c:607-634`, using `nd500_double_bits()` (line ~520) | needs IEEE-754 host doubles; byte order handled by shifts |
| NDIX file-system images | `src/nd500-mkfs/nd500-mkfs.c`, `src/nd500-mkproto/nd500-mkproto.c`: every on-disk field is written at an explicit offset, big-endian (header comments of both files) | none |

The a.out metadata sizes on disk are fixed: header 32 bytes, symbol entry 12 bytes,
relocation entry 8 bytes (`src/include/nd500/a.out.h`, comment before the helpers). Host
`struct`s are never written to disk directly.

## Integer constants (`v_str_cvt()`, `T_S_INT`)

`v_str_cvt()` returns the last `size` bytes of a value in target order. The code copies
the value into a static `struct { int pad; union uval val; } num` and then reads
`num.val.i` byte by byte:

```c
for (i = 0; i < size; i++) {
    result[size - 1 - i] = int_p[i];
}
```

`int_p[0]` is the least significant byte only on a little-endian host. On a big-endian
host this loop must read from the other end (or, better, be rewritten with shifts on the
integer value, as `instrs.c` does for opcodes). The original 1980s line was
`return (p + 8 - size)`, which depended on the big-endian host and on the struct having
no padding between `pad` and `val` (on a 64-bit host there are 4 padding bytes there,
because `union uval` contains a `double`).

Symptom when this is wrong: constants come out byte-swapped, for example `ents $20`
disassembles as a huge number instead of 20.

## Floating-point constants

The assembler converts `.float` and `.double` constants from the host's IEEE-754 format
to the ND-500 format (commit b8e27a2, `src/nd500-as/arithmetic.c:498-540`):

- ND-500 double: sign in bit 63, 9-bit exponent with bias 256 in bits 62-54 (0 means
  exactly zero), 54-bit mantissa with value 0.5 + F/2^55.
- Conversion: `E_nd = E_ieee - 766`, mantissa shifted left by 2. Out-of-range exponents
  saturate (too large: largest magnitude, too small: zero).
- A `.float` is the top 32 bits of the converted double.
- The comment records the check used: 10.0 becomes `0x4110000000000000` and 1.0 becomes
  `0x4040000000000000`, the values found in the 1988 library `genlib/atof.o`.

The 1988 note "Do not convert Bleasdale float to ND500 float as not Cross-ass." applied
to the native assembler, where a host double already was an ND-500 double. It does not
describe the current code.

## Checking a build

Assemble a two-instruction file and look at the text bytes:

```assembly
	.text
test:
	ents	$20
	ret
```

```bash
bin/nd500-as test.s -o test.o
bin/nd500-dump -x test.o     # hex dump of the text segment
bin/nd500-dis test.o         # should show ents $20 and ret
```

The opcode bytes are `B8` for `ents` and `80` for `ret` (`src/nd500-as/codetab.h:506`
and `:524`, octal 0270 and 0200). The operand byte for `$20` is expected to be `14`
(not verified here). A zero or very large operand means the integer path above is
wrong for this host.

## Known issues

### Forward references in short constant fields (not verified)

An older note said that a forward reference used as a short constant may fail:

```assembly
_start:
	ents	$LFU1
	...
	.set	LFU1, 20
```

This exact pattern is what the compiler emits for every function (see
`examples/04-c-math/math.s`: `ents $LFU1` at the top, `.set LFU1, 28` after the body),
so the common case is assembled all the time. Whether other forward references in
short constant fields fail has not been checked against the assembler source.

## References

- `src/include/nd500/a.out.h`: a.out layout and big-endian helpers
- [docs/reference/nd500/AOUT_FORMAT.md](docs/reference/nd500/AOUT_FORMAT.md): a.out format
- `src/nd500-as/codetab.h`, `src/nd500-as/instrtab.h`: assembler opcode tables
- docs/reference/nd500/instructions.md (ND-500 Reference Manual ND-05.009; the transcription is not kept in this repository): ND-500 instruction manual
- `src/nd500-dis/`: disassembler, useful for checking assembler output
