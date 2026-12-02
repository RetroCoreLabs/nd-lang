# 421B GetActiveSegment for an old-format :PSEG/:DSEG domain (2026-12-01)

Who and where: the nd-lang session, 2026-11-30/12-01, on lane 2 (SINTRAN III VSX/500 L on the nd100x emulator with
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

## 5. Segment files of another user (2026-12-02)

The nd-lang session, lane 2, a copy of the COBOL500 pack (the nd100x binary of 2026-12-01 23:16). Probe G421S:
G421 of section 2 printing bytes 0 to 703. Boot 1, as SYSTEM: `ND PLANC-500-G00`, COMPILE; in the
ND-500 monitor `LINKAGE-LOADER`, `SET-DOMAIN "G421S"`, `LOAD-SEGMENT G421S`, the two
LIBRARY-SEGMENT-LOADs, `END-DOMAIN`, `EXIT`, then `DEFINE-STANDARD-DOMAIN G421S,(SYSTEM)G421S`
(LIST-STANDARD-DOMAINS: segment 1 `(PACK-ONE:SYSTEM)SEGMENT-D003-S01:PSEG;1`). Boot 2 of that pack,
as LANE2: `ND G421S`. The way COBOL-85-K01 is installed and run.

```
R  0     0                                                    normal return
   0   0   0   0   0   0   0   0 377 377 377 377  10   0   7 310     entry 0; entry 1 at 0x080007C8
   0   0   0   0   0   0   0  41 ...                                 start 0, end 41B; entries 2-31 (0,0,-1)
 600: (PACK-ONE:SYSTEM)SEGMENT-D003-S01'  then 252 (not written)
```

The name holds SYSTEM, the user holding the segment files, not LANE2 who runs it.

(A first try ran an empty domain: the source had LF line ends, PLANC-500 said LINE IS TOO LONG, the
loader loaded 4 P / 4 D, and `ND G421S` gave `FATAL * 20B:14B ... ND-500(0) Monitor Internal / Fatal
internal system error` for SYSTEM and for LANE2. Not looked at further.)

## 6. A scratch segment and files connected as segments (2026-12-02)

Probe G421T, the same way as section 5 (nd100x rebuilt from db2b11b): 422B of 764000B bytes on segment 2; OPEN of G421T:PLNC (read)
and of "G421T-W":DATA (write); 412B of each with segment 0 and access 0 and 1; then 421B. 422B gave
segment 2, the 412Bs 3 and 4, all normal returns. 421B (offsets octal):

```
R  0     0
   0: entry 0 (0, 0, -1); entry 1 (0x080007C8, 0, 41B)
  30: entry 2 (0x080007EA, 0, 26B); entry 3 (0x08000802, 0, 25B); entry 4 (0x08000818, 0, 27B)
      entries 5-31 (0, 0, -1)
 600: (PACK-ONE:SYSTEM)SEGMENT-D003-S01'      byte 384, 34 characters
 642: (LANE2)SCRATCH-SEGMENT'                  byte 418, 23 characters
 671: 0                                        byte 441
 672: (PACK-ONE:LANE2)G421T'                   byte 442, 22 characters
 720: (PACK-ONE:LANE2)G421T-W'                 byte 464, 24 characters, then 252
```

- every used entry is the caller's address of its own name, start 0, end at the apostrophe;
- the scratch segment is `(USER)SCRATCH-SEGMENT'` with the RUNNING user and no directory;
- a file segment is `(PACK-ONE:OWNER)NAME'`, no type;
- the names follow in segment order; a name starts at an even byte, the odd byte 441 before the third
  name was written 0. (Read from this one case. Segment order and making order are the same here.)

Why it matters: COBOL-85-K01 calls 421B again after COMPILE and asks 422B for the segment after the
named ones. Under SINTRAN III that was segment 5 (nd100x MON log: `MON 422B args: 0x25800 0x5`);
nd500x named segment 1 only, so COBOL asked for segment 2, got 174B and printed ILLEGAL PARAMETER.
ndmonlib f561ef9.

