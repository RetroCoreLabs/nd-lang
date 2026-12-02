# ND-500 C header files - ND's own, from the NC-A06 floppy

The fourteen `NAME.H` files here are Norsk Data's own header files for NC (Norsk Data C) on the
ND-500. They replace the nine hand-made `500-*.H` files of 2026-12-01 (`docs/BUGS.md` P11); only
`500-VARARGS.H` is still made by hand, because the floppy has no varargs header.

## Where they come from

Floppy image `cat-nc-500.img` (1,261,568 bytes, md5 1ab0752a407b3858537e594c3bdffeea, volume
name `FLOPPY`), the owner's copy in his ND vendor folder `500/FraTor/nc`. One user, CAT-NC-500.
Read with ndtool 0.0.9 `-x` (no `-p`), from a copy of the image.

| File on the floppy | Created | Bytes | md5 on the floppy | Here |
|---|---|---|---|---|
| `CTYPE-A06:H` | 1989-06-05 10:59:56 | 1078 | 00c9137f0b2e0543d15d06ce75614d77 | `CTYPE.H` |
| `ERRNO-A06:H` | 1989-06-05 11:00:01 | 1906 | 86c94c22c77f32efb7d656885983e136 | `ERRNO.H` |
| `FCNTL-A06:H` | 1989-06-05 11:00:07 | 1128 | c46b2da3d45cddf070df2ee5bbd6630a | `FCNTL.H` |
| `FILE-A06:H` | 1989-06-05 11:00:13 | 1111 | b9897f44de9bc0f27687a89a4cf3b450 | `FILE.H` |
| `MATH-A06:H` | 1989-06-05 11:00:16 | 1974 | 0f7490fade39e50ddab010c8643c730f | `MATH.H` |
| `MEMORY-A06:H` | 1989-06-05 11:00:20 | 164 | 2d042c2f59bdba7f2498463d0d2f8674 | `MEMORY.H` |
| `SETJMP-A06:H` | 1989-06-05 11:00:29 | 334 | 28d195743298161a61c2bdbea180ada5 | `SETJMP.H` |
| `STAT-A06:H` | 1989-06-05 11:00:35 | 1674 | 5676101cdc8908d54b148a1b17711a69 | `STAT.H` |
| `STDIO-A06:H` | 1989-06-05 11:00:40 | 2560 | 2784ed557ac25169fcb56319ed828018 | `STDIO.H` |
| `STRING-A06:H` | 1989-06-05 11:00:45 | 391 | da25a3f0508fb017022596faed928cd6 | `STRING.H` |
| `TIME-A06:H` | 1989-06-05 11:00:48 | 1051 | 7f29666a7c1c41cd89ac8fe612353c60 | `TIME.H` |
| `TIMEB-A06:H` | 1989-06-05 11:00:51 | 551 | cfb10fdffb07577c930882b778a885ab | `TIMEB.H` |
| `TIMES-A06:H` | 1989-06-05 11:00:56 | 427 | c707663fc9efe7aa65f8cfbe245a560d | `TIMES.H` |
| `TYPES-A06:H` | 1989-06-05 11:01:02 | 570 | 20c63c996598d44e4feba681a65b7ede | `TYPES.H` |

The rest of the floppy: `EXAMPLE:C` (227 bytes, 07bc0886390790c004c7f5d0acaa355b) and
`EXAMPLE:MODE` (322, 922eaaba815bcb419ec16946f26de99d), 1989-06-05; `NC-LIB-A06-10274:NRF`
(104,068, 9b366bc10a6a4e8f4567259d3d608c8c, 1989-11-22, the default C library, `NC-LIB`, since 2026-12-02, see
`docs/measurements/stdio-fs-2026-12-01.md` sections 5 and 6); `NC-A06:DOM` (333,041,
fef972e52da476cc3ebfc7904056ee2e, 1990-11-21, the same bytes as the compiler in use).

On the floppy every file has even parity and CR LF line ends (the CR is 215B with parity, 8D hex;
STDIO:H has 85 CR and 85 LF, read from the raw image bytes and from the extracted file, 2026-12-02).
The files here are those lines with bit 7 cleared; git keeps them with LF, so a checkout may have LF
or CR LF. Put on a SINTRAN pack, either copy the floppy file byte for byte or give these files CR LF
and even parity again.

## Using them with NC-A06

NC looks for `#include <stdio.h>` as `STDIO:H` in the user named with NC's `DIRECTORY` command, and
nowhere else (NDInsight `Developer/ND500/NC-C-COMPILER-GUIDE.md` section 8; measured again with
these files on both lanes, `docs/measurements/stdio-fs-2026-12-01.md` section 4). So install them
as `NAME:H` (without `-A06`) and type `DIRECTORY <that user>` first:

```
NC: DIRECTORY LANE2
NC: COMPILE FS,"FS","FS"
```

The floppy's own `EXAMPLE:MODE` gives no `DIRECTORY` command; under it `#include <stdio.h>` is
not found (measured on both lanes), so the MODE file only works where an include directory is set.

NC predefines `ND500` (probe `tools/image/nd500-probes/NCD.C` prints `ND500`), so STDIO.H's
`getc` and `putc` macros are used.

## 500-VARARGS.H - still MADE BY HAND

The floppy has no varargs header. `500-VARARGS.H` is the ND-100 header `100-VARARGS:H` of floppy
`10760A00-1` (norskdata-software-archive `6265fdd3cb938a3cd0a6eb3fcd5f852a/ND-disk-00272`, user
FLOPPY-USER) with no line changed, marked so in its first line. Char, short and double arguments
are not proven for the ND-500. It stays open in `docs/BUGS.md` P11.
