# CC-BRF-100 - list and change BRF object files

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program says "CC-BRF-100 V1.20 (c) Copyright IAR Systems 1984".

**What it is for:** a tool for BRF object files (the files the compilers and assemblers make). Its
usage text names six flags: `-B` make library units, `-T` delete library marks, `-1` convert to
one-bank, `-H` print checksums, `-S` silent operation, `-C` compress BRF code.

**Status in sintranx:** it opens a BRF file and lists its modules. Only `-H` and `-C` were tried,
on one file. Both print the same on real SINTRAN III as in sintranx.

## Where it is

In the test root as `(SYSTEM)CC-BRF-100:PROG`.

## Run it

With no flags and no files it prints its usage text and goes back to `@`. Flags and file names go on
the same line as the program name. The example uses a copy of `CC-1TRAILER-A:BRF` (667 bytes) named
`ZZT:BRF`:

```
@CC-BRF-100 -H ZZT:BRF
CC-BRF-100 V1.20 (c) Copyright IAR Systems 1984
FILE = ZZT:BRF
MODULE = 1
MODULE = 2
@
```

No checksums were printed with `-H`; why is not known.

With `-C` the program prints `ARR/AFR` 19 times under `MODULE = 1`, then `MODULE = 2`. The file was
byte for byte the same afterwards. What `ARR/AFR` means, and whether `-C` should have changed the
file, is not known. Real SINTRAN III prints the same, and there too the file stays
667 bytes and `-H` prints no checksums; its bytes after `-C` were not compared there.

A file name that does not exist gives `Cannot open <name>`.
