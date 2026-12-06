# RT LOADER LOAD of CHATSER's five BRF files on lane 2: load addresses, symbols, the whole segment (2026-12-06, run RTL2)

Lane 2: SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of `ND5000.IMG`, logged in as
SYSTEM on the console (terminal 1). Run by Claude for the owner with `tools/image/lane2-commands.sh`
(ND_WORK_USER=SYSTEM), the lines in `tools/image/lane2-commands/RTL2.cmds`. No real ND hardware. This adds
to [rt-loading-lane2-2026-12-05.md](rt-loading-lane2-2026-12-05.md) (runs 1 to 3) and
[rt-loader-dialogue-2026-12-06.md](rt-loader-dialogue-2026-12-06.md) (run 4). Used by ndmonlib
`src/support/mon_rt_brf.c` (LOAD) and its tests `test/unit/test_rt_brf.c`, `test_rt_brf_real.c`,
`test_rt_loader.c`.

Files put on the pack as SYSTEM, the same as run 3: `CHATSV:BRF` (35303 bytes) and `CHATLIB:BRF` (2220)
from the install floppy NDInsight `SINTRAN/XMSG/dist/NDCHAT-INSTALL-2026-09-02.img`; `XMP-100-1-B02:BRF`
(8281) from NDInsight `Installation/Software/ND-10609/files/`; `MON-CALL-1B-A00:BRF` (6120) and
`PLANC-1BANK-I01:BRF` (28028) from the ND archive (`c3/2024/x/`).

## 1. The dialogue, raw console bytes

From the emulator's console log (`session.log`); `\r\n` written out. The echo of each typed line ends
with `\r\n`; what follows it is SINTRAN III's answer.

```
*NEW-SEGMENT 134,2,,,\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
L.ADR:      0  U.ADR:      0  C.LADR:      0\r\n
*LOAD CHATSV,134,\r\n
\r\n
NO PRIORITY IN:  CHATSER\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
L.ADR:      0  U.ADR:  44200  C.LADR:  44201\r\n
*LOAD CHATLIB,134,\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
L.ADR:      0  U.ADR:  45432  C.LADR:  45433\r\n
*LOAD XMP-100-1-B02,134,\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
L.ADR:      0  U.ADR:  50571  C.LADR:  50572\r\n
*LOAD MON-CALL-1B-A00,134,\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
L.ADR:      0  U.ADR:  54104  C.LADR:  54105\r\n
*LOAD PLANC-1BANK-I01,134,\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
L.ADR:      0  U.ADR:  60103  C.LADR:  60104\r\n
*WRITE-REFERENCES\r\n
OUTPUT FILE: TERMINAL\r\n
\r\n
\r\n
*WRITE-SYMBOLS\r\n
OUTPUT FILE: "RTSYM:TEXT"\r\n
*OCTAL-DUMP 134,,,"RTDUMP:TEXT"\r\n
*END-LOAD\r\n
*WRITE-LOAD-ADDRESS 134\r\n
\r\n
ILLEGAL SEGMENT NUMBER\r\n
*EXIT-LOADER\r\n
\r\n
@
```

## 2. What it shows

- A new segment's load addresses are 0 0 0. The first file goes to address 0; each next file starts at
  the address after the highest one loaded (C.LADR = U.ADR + 1 each time). L.ADR stays 0.
- `WRITE-LOAD-ADDRESS seg`: CR LF, `L.ADR:`, the number seven wide, two spaces, `U.ADR:`, seven wide,
  two spaces, `C.LADR:`, seven wide, CR LF. After END-LOAD the same segment gives CR LF
  `ILLEGAL SEGMENT NUMBER` CR LF.
- `LOAD` of CHATSV (MAIN CHATSER) prints CR LF `NO PRIORITY IN:  CHATSER` CR LF; the other four LOADs
  print nothing. END-LOAD after them prints nothing.
- `WRITE-REFERENCES` to TERMINAL with nothing undefined: CR LF CR LF.
- `WRITE-SYMBOLS` to a file: CR LF, then one line a symbol, ` %-8s %5o %5o` (name, value, segment 134),
  124 lines, the last symbol defined first (` 5MSG     60027   134` first, ` SENDFLA     17   134` last).
  RT program names (CHATSER) are not in it. The order is by when a symbol came into the table: one first
  met as a REF stands where the REF put it (checked by ndmonlib's loader giving the same order).
- `OCTAL-DUMP 134,,,file`: CR LF, then lines of `%7o:` and eight words `%7o`, CR LF; 3081 lines, the
  words 0 to 60103 (24644 words), no lines left out.
- A STAMP group (PLANC-1BANK-I01's unit 1 is only BEG, LONGF, STAMP "PLANC-1BANK-I01 ", END) puts no
  words on the segment: word 54105, where that unit was loaded, is 146547, the first code word of the next
  unit loaded.
- The relative words of a unit count its first word as 1 (as for the BRF-LINKER,
  `docs/be-nd100/brf-decoded.md`): CHATSV's `SRL 21` before `ENTR MEMBERM` gives MEMBERM = 20 in
  WRITE-SYMBOLS.

ndmonlib's LOAD (`mon_rt_brf.c`) loads the same five files to the same 24644 words and the same 124
symbols in the same order (test `rt_brf_real`, 2026-12-06). The dump and symbol files hold Norsk Data's
library code and are not kept in any repository; to re-run the comparison, run RTL2 again and take
`RTDUMP:TEXT` and `RTSYM:TEXT` off the pack (`OUT-DIR/back`).

## 3. Not measured by this run

LOAD with a link segment or with no load segment, a file that is not there, a second LOAD of the same RT
program (REPLACING?), undefined symbols at WRITE-REFERENCES and END-LOAD, an AFR onto a reference whose
symbol is not yet defined, a REF to an RT program name, the terminal form of WRITE-SYMBOLS and
OCTAL-DUMP. ndmonlib stops on each by name (its BUGS.md M73).
