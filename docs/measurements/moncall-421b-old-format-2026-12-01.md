# 421B GetActiveSegment for an old-format :PSEG/:DSEG domain (2026-12-01)

Who and where: Claude, 2026-11-30/12-01, on lane 2 (SINTRAN III VSX/500 L on the nd100x emulator with
its emulated ND-5000, a private copy of ND5000.IMG, user LANE2, `tools/image/lane2-commands.sh`). No
real ND hardware. Follows `moncall-421b-2026-11-30.md`, which measured a :DOM.

## 1. Why

COBOL-85-K01 is an old-format domain (:PSEG/:DSEG/:LINK with an entry in DESCRIPTION-FILE:DESC) and
calls 421B first thing. ndmonlib stopped there by name: what SINTRAN III names the segment of such a
domain was not measured.

## 2. The run

The probe is G421 of `moncall-421b-2026-11-30.md` (2048-byte buffer filled with 252B, one 421B,
the buffer printed in octal). On LANE2: LINKAGE-LOAD-H02:PSEG/DSEG/LINK from the root's DOMAIN-USER
and that user's DESCRIPTION-FILE:DESC, every string `(210319H02:FLOPPY-USER)NAME'` in it rewritten
to `(PACK-ONE:LANE2)NAME'` (the rest of the field zero-filled). Typed (prompts `*`, `Nll:`, `@`):

```
ND PLANC-500-G00
COMPILE G421:PLNC,"G421:LIST","G421:NRF"
EXIT
ND LINKAGE-LOAD-H02
SET-DOMAIN "G421O"
LOAD-SEGMENT G421
LIBRARY-SEGMENT-LOAD (SYSTEM)MON-CALL-LIB-A00
LIBRARY-SEGMENT-LOAD (SYSTEM)PLANC-LIB
LIST-DOMAIN
END-DOMAIN
EXIT
ND G421O
```

NLL loaded G421 (`Program: 627 P01 Data: 7360 D01`), the two libraries (PLANC-LIB-F00), made the
segment files SEGMENT-D002-S01:PSEG/DSEG/LINK and wrote into the DESC `G421O'` and
`(PACK-ONE:LANE2)SEGMENT-D002-S01'` (the name NLL gives a segment opened without OPEN-SEGMENT).

## 3. What 421B gave

```
  0       0                                        normal return, ERRCODE 0
     0   0   0   0   0   0   0   0   0 377 377 377 377  10   0   7 310
    20   0   0   0   0   0   0   0  40   0   0   0   0   0   0   0   0
   ... the same 12-byte pattern to byte 577 ...
   600  50 120 101 103 113  55 117 116 105  72 114 101 116 105  62  51
   620 123 105 107 115 105 116 124  55 104  60  60  62  55 123  60  61
   640  47 252 252 ...
```

- the same layout as for a :DOM: entry 0 and entries 2 to 31 (0, 0, -1); entry 1 (segment 1) the
  address of buffer byte 384 (0x080007C8), start 0, end 40B;
- at byte 384 `(PACK-ONE:LANE2)SEGMENT-D002-S01'`, 33 characters, the end offset at the apostrophe:
  the SEGMENT's name, not the domain's (G421O).

A second run, with the DESC's segment string edited to `(LANE2)SEGMENT-D002-S01'` (the files
SEGMENT-D002-S01:PSEG/DSEG/LINK and the DESC put back from the first run), gave exactly the same
bytes, `(PACK-ONE:LANE2)...` included. So SINTRAN III builds the name from the directory, the user
that holds the segment files and the segment name; it does not copy the DESC string.

## 4. What changed

ndmonlib: 421B for an old-format domain gives `(PACK-ONE:OWNER)SEGMENT'` with the segment name and
the user whose folder holds the segment files, both from the front end (`MonDomainInfo`
segment_name, segment_owner). Still stopped by name: segment files of another user, more than one
segment. nd500x: the old-format loader keeps the segment's name (without its `(directory:user)`
part) and the folder of its :PSEG, and the shell hands them over.

Not measured: a segment file of another user (FORTRAN-500-K02 runs from DOMAIN-USER for other
users in the nd500x root), more than one segment.
