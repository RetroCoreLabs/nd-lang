# ND-500 C header files - MADE BY HAND, NOT ORIGINAL ND FILES

These nine files are **not** Norsk Data files. They were made on 2026-12-01, on the owner's
order, to stand in until the real ND-500 header files are found. Each file says so in its first
line. Replace every one of them with the real file when it turns up, and delete this folder's
note in `docs/BUGS.md` (P11) at the same time.

How they were made: the seven ND-100 headers of the CC-100 compiler were taken from floppy
`10760A00-1` (norskdata-software-archive, image `6265fdd3cb938a3cd0a6eb3fcd5f852a/ND-disk-00272`,
user FLOPPY-USER, files `100-*:H`, taken off with `ndtool -x` without parity stripping). Every
line was kept as it is unless the manual ND-60.214.01 (CC-100 and CC-500 C-Compiler User Manual)
proves an ND-500 difference. A value the manual does not give stays as in the ND-100 file, with a
comment that says so. `500-MEMORY:H` and `500-STRING:H` have no ND-100 file (section 1.2: they
are for CC-500 only) and hold only the functions the manual documents.

The ND-100 originals are mixed: six are plain 7-bit text with CR LF line ends, `100-MATH:H` has
even parity and LF line ends. The masters here are plain text with LF; `ndparity COPY-IN` gives
the installed copy even parity, and the line ends are made CR LF first (below).

| File | Made from | What changed (manual section) |
|---|---|---|
| `500-CTYPE.H` | `100-CTYPE:H` | nothing; 7.3.4 gives no ND-500 difference |
| `500-ERRNO.H` | `100-ERRNO:H` | nothing; the numbers in 7.2 are the same; the others are not in the manual |
| `500-FCNTL.H` | `100-FCNTL:H` | nothing; 7.2.2 gives no flag values |
| `500-MATH.H` | `100-MATH:H` | nothing; `HUGE` is the ND-100 value, marked: 5.2 gives a 64-bit ND-500 double (48 on the ND-100) but no largest value |
| `500-SETJMP.H` | `100-SETJMP:H` | nothing; `jmp_buf` stays `int[10]`, marked: 7.3.15 gives no size; with 32-bit `int` (5.2) it is 40 bytes |
| `500-VARARGS.H` | `100-VARARGS:H` | nothing; Appendix A shows 4-byte arguments at rising addresses, which `sizeof` stepping fits for 32-bit types; char, short and double arguments are marked as not proven |
| `500-STDIO.H` | `100-STDIO:H` | the FILE layout (28 bytes), `_NFILE` 32, `BUFSIZ` 2048 and the flag bits read from NC-LIB-A06's code and data (`docs/measurements/stdio-fs-2026-12-01.md` section 3); each field says where it came from |
| `500-STRING.H` | none | new: declarations of the 13 functions of 7.3.6 |
| `500-MEMORY.H` | none | new: declarations of the 5 functions of 7.3.12 |

No line of an ND-100 file had to change: section 5.2 changes the sizes of `int` and pointers,
but none of these files writes a size down except `jmp_buf`, and the manual gives no ND-500
count for that.

## Installing them

As user `C-INCLUDE` (section 1.2 of the manual), with even parity, CR LF line ends:

```
for f in tools/image/nd500-c-include/500-*.H; do
    n=$(basename "$f" .H)
    sed 's/$/\r/' "$f" > /tmp/ndl-cinc/$n.crlf
    ndparity --root <SINTRAN root> COPY-IN /tmp/ndl-cinc/$n.crlf "(C-INCLUDE)$n:H"
done
```

## Using them with NC-A06

The ND-500 C compiler that exists is NC-A06 (Norsk Data C, 1989), not the CC-500 of the manual.
NC does not add `500-`: `#include <stdio.h>` looks for `STDIO:H` in the directory set with NC's
`DIRECTORY` command. With these names, write one of:

```
NC: DIRECTORY C-INCLUDE              then   #include <500-stdio.h>
                                     or     #include "(C-INCLUDE)500-STDIO:H"
```

Measured in nd500x: `docs/measurements/nd500-c-headers-2026-12-01.md`.
