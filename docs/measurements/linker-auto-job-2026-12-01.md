# Which auto job the ND Linker runs for C and for FORTRAN (2026-12-01)

Who and where: the nd-lang session. Lane 1 = nd500x `--monitor` (nd500x 0ae1554, ndmonlib 7b4b4b1) in a private
root under `/tmp` (a copy of `~/ND500USERS/SYSTEM`, user GUEST, and HD00_imaged.img's DOMAIN-USER
files for FORTRAN-500-K02); `~/ND500USERS` itself was not changed. Lane 2 = SINTRAN III VSX/500 L on
nd100x 81ba989 with its emulated ND-5000, a private copy of ND5000.IMG (md5 7fa5fbba...,
`tools/image/lane2-commands.sh`). No real ND hardware.

## Result in short

- **Both ND compilers write the same language code.** The ND Linker names the auto job after the
  language of the module that holds the main start address (Linker manual ND-860289-2 section 4,
  "LINKER-AUTO- and an abbreviation of the MSA language name"; NRF BEG group, 2nd byte: FORTRAN 1,
  PLANC 2, C 8). Measured: NC-A06 (`A.NRF`, md5 a2a45273...) starts with `0A 00 01`, FORTRAN-500-K02
  (`FT.NRF` of a 4-line program, md5 6b239989...) starts with `0A 00 01`. Both say **1 = FORTRAN**;
  NC never writes 8. NC-LIB (95 modules) and CAT-LIB (442) say 1 as well; PLANC-500 G (`AD01.NRF`)
  says 2, so the decoding is right.
- So for a C program the linker opens `LINKER-AUTO-FORT:JOB` and never `LINKER-AUTO-C:JOB`. The
  linker cannot tell a C program from a FORTRAN program; one file name serves both.
- The shipped ND file `LINKER-AUTO-C:JOB` can never be reached from NC-A06 output.

## 1. The three versions

| File in `~/ND500USERS/SYSTEM` | Size | md5 | What it is |
|---|---|---|---|
| `LINKER-AUTO-FORT.JOB.ORIG-PRE-SITE-EDIT` | 2809 | 65b838ea... | **The ND original.** Byte for byte `(FLOPPY-USER)LINKER-AUTO-FORT:JOB` of the ND Linker B01 floppy `211224B01-XX-01D` (archive ND-disk-00029, md5 1097cc3b..., file dated 1989-02-02 08:59:56). The README called its origin unknown; this is it. |
| `LINKER-AUTO-FORT.JOB.PRE-C-WORKAROUND` | 2811 | 87b0208e... | The original with a `%` put in front of the two `SPECIAL-LOAD` lines (lines 107 and 109 of the text). Nothing else differs (cmp: the 2 extra bytes, everything after shifted). It sets the FORTRAN trap block and loads no library. A local edit; on no image. |
| `LINKER-AUTO-FORT.JOB` (now) | 1613 | c90b6898... | **The ND C job text** (`LINKER-AUTO-C:JOB - C auto job file`), byte for byte the floppy's `LINKER-AUTO-C:JOB` and the same as `LINKER-AUTO-C.JOB` beside it, and the same as `(SYSTEM)LINKER-AUTO-FORT:JOB` on ND5000.IMG. |

Original FORTRAN text against the C text (bit 7 stripped, empty lines left out):

- Header comments: "FORTRAN" becomes "C" (title, "defined by", the advice line names
  `(SYSTEM)LINKER-AUTO-C:JOB`, "User Manual for C"). The C text drops the three lines that say the
  trap part follows the FORTRAN runtime library standard.
- **Trap part only in FORTRAN:** `SET-ADVANCED-MODE`, `MESSAGE 'FORTRAN Auto Job - Trap definition
  part.'`, 15 `SET-TRAP-CONDITION OWN, ENAB, #xxx, <condition>` lines (#INVALOP ... #PVIOLAT, the
  handlers are in EXCEPT-LIB), `REFER-ENTRY #MAINGRA, #THA, D, D`.
- **Load part:** FORTRAN: `SPECIAL-LOAD (SYSTEM)FORTRAN-LIB LIBRARY`, `SPECIAL-LOAD (SYSTEM)EXCEPT-LIB
  LIBRARY`, `SET-IO-BUFFERS`. C: `SET-ADVANCED-MODE`, `LOAD (SYSTEM)NC-LIB`, `LOAD (SYSTEM)CAT-LIB`,
  `DEFINE-ENTRY stack-space,400000,d`, `DEFINE-ENTRY heap-space,400000,d`, `REFER stack-space,
  rts_stack_size,d,d`, `REFER heap-space,rts_heap_size,d,d`. C sets no trap block.
- The manual's sample (section 4.3) is the FORTRAN text, with `FORTRAN-LIB-K` where the floppy has
  `FORTRAN-LIB`.

The other ten job files in `~/ND500USERS/SYSTEM` (`LINKER-AUTO`, `-5ASM`, `-ADA`, `-BASC`, `-C`,
`-COB`, `-COR`, `-PASC`, `-PLNC`, `-SIMU`) have the md5 of the floppy's files. `LINKER-AUTO:JOB` is
comment lines only.

## 2. The real system (ND5000.IMG)

`ndtool -t`: user SYSTEM holds `LINKER-AUTO:JOB`, `LINKER-AUTO-C:JOB`, `LINKER-AUTO-FORT:JOB` (the
C text) and `LINKER-AUTO-PLNC:JOB`, with NC-A06, CAT-CAT5-B06, NC-LIB, CAT-LIB, PLANC-500-G00 and
PLANC-LIB. **There is no FORTRAN compiler, no FORTRAN-LIB and no EXCEPT-LIB on any user of the pack**
(only LED-FORTRAN-A01, an editor). So FORTRAN cannot be compiled or linked on that installation with
its own files; it is a C and PLANC system, and whoever set it up put the C text under the FORTRAN
name, the only name the linker uses for NC programs. That is a site edit, not an ND delivery: ND
delivered the FORTRAN text under that name (floppy B01).

Lane-2 run with `FT:NRF` and `A:NRF` put on the private pack copy: see section 5.

## 3. What the linker opens (lane 1, MON 50B trace, ND500X_MONLOG=1)

C program, `OPEN-DOMAIN "CX"`, `LOAD A`, `CLOSE`:

```
OPEN 'LINKER-AUTO-FORT:JOB'  -> GUEST/LINKER-AUTO-FORT.JOB (not there) -> SYSTEM/LINKER-AUTO-FORT.JOB
OPEN '(SYSTEM)NC-LIB:NRF', '(SYSTEM)CAT-LIB:NRF'          (from the job)
OPEN 'LINKER-AUTO:JOB'       -> GUEST, then SYSTEM
```

No other job name is asked for: no `LINKER-AUTO-C`, no per-language mode file, no library file
other than those the job names. The FORTRAN link opens the same names (console shows
`NDL(ADV): LINKER-AUTO-FORT:JOB` in every case below). Own user first, then SYSTEM, as the manual says.

## 4. Link cases (lane 1), each program run afterwards

| # | SYSTEM `LINKER-AUTO-FORT` | GUEST own `LINKER-AUTO-FORT` | Object | Result |
|---|---|---|---|---|
| 1 | C text (as ND5000.IMG) | none | FORTRAN `FT` | 3 undefined (#CLS, #EXCEPT, #FIO), plus "No symbol RTS_STACK_SIZE / RTS_HEAP_SIZE"; program prints nothing |
| 2 | floppy FORTRAN text | none | FORTRAN `FT` | links (FORTRAN-LIB-203101-K02, EXCEPT-LIB-204157-D02); prints `HELLO` |
| 3 | floppy FORTRAN text | none | C `A` | 8 undefined (C!EXIT, C!INIT, V!ARGV, V!ENV, RERAISE!EXC!, ...); program does nothing |
| 4 | floppy FORTRAN text | **C text** | C `A` | links (NC-LIB, CAT-LIB); prints `program A terminated` |
| 5 | C text | none | C `A` | links; prints `program A terminated` |

Case 4 is the manual's own mechanism (section 4, the note on copying the job file to your own user
area): the user's file is taken instead of SYSTEM's.

## 5. Lane 2

Private copy of ND5000.IMG, user LANE2 with `FT:NRF` (FORTRAN-500-K02 output) and `A:NRF` (NC-A06
output) put on it, `ND LINKER-B01`, `OPEN-DOMAIN`, `LOAD`, `CLOSE`, `EXIT`, then `ND <domain>`:

- FORTRAN `FT`: the pack's job runs (`C Auto Job - Link/load part.`, NC-LIB and CAT-LIB loaded,
  `No symbol RTS_STACK_SIZE / RTS_HEAP_SIZE`), then `3 undefined entries` `#CLS`, `#EXCEPT`, `#FIO`,
  `Previous domain will be closed. 3 undefined entries.` Running it: `WARNING: INSUFFICIENTLY LOADED
  SEGMENT`, `PROTECT VIOLATION`. The same result as lane-1 case 1. **FORTRAN does not link on the real
  system with its own job file**, and it has no FORTRAN library to link with anyway.
- C `A`: same job, links, `ND XA` prints `program A terminated`, as lane-1 case 5.

Lane 2 shows the job's text, not the file name it opened. Both C texts on the pack are the same
bytes, so lane 2 alone cannot tell `-FORT` from `-C`; the name comes from lane 1's MON trace and
from the BEG code 1 in the object.

## 6. Did real sites merge the two jobs?

No evidence that any did. Searched: every NDFS image under the owner's ND image folder (440 files)
and every image in `norskdata-software-archive` (1140 `.img.gz`) for any `LINKER-AUTO*` file. Only
the B01 floppy (both copies, md5 1097cc3b...) has any; with ND5000.IMG that makes two real
installations: ND's delivery (separate FORTRAN and C files) and one site (C text under the FORTRAN
name, no FORTRAN at all). Neither holds a merged job. HD00_imaged.img, SI1.img and scsi-125.img
have FORTRAN but no auto job at all (their FORTRAN programs were linked with explicit commands or
to the FORTRAN-LIB segment). A merge is therefore not a copy of anything real, and it also could not
choose between the two sets of traps and libraries, because it cannot know which language the
program was in.

## Recommendation

Use only real files, and the manual's own-user-first rule:

1. `~/ND500USERS/SYSTEM/LINKER-AUTO-FORT.JOB` stays the C text (c90b6898...). It is what the only real
   ND-500 installation we have holds, and C is what that system links (case 5).
2. A user that links FORTRAN gets its own `LINKER-AUTO-FORT.JOB` = the floppy's FORTRAN text
   (65b838ea..., the file now kept as `.ORIG-PRE-SITE-EDIT`), together with `FORTRAN-LIB` and
   `EXCEPT-LIB` reachable under SYSTEM (already there as `-K02` and `-D02`). That user then links as
   case 2; every other user links C as case 5. (The other way round, FORTRAN text in SYSTEM and the
   C text per C user, is case 2 + case 4 and also works; it matches ND's delivery but not the pack.)
3. One user cannot link both C and FORTRAN by auto job: the linker sees language 1 for both. Such a
   user links one of them with explicit `LOAD`/`SPECIAL-LOAD` commands or `CLOSE ,NO`.
4. `LINKER-AUTO-FORT.JOB.PRE-C-WORKAROUND` is a local edit found on no image; it is not a real file.
   Not removed here.

Which user is the FORTRAN user is the owner's choice.
