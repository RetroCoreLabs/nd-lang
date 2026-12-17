### Checks of the work list rows by MON lane 1 (2026-12-17)

Written by hand in `tools/mon-usage/checks.md`; `mon_usage.py` puts it in here. Read in round 16's logs (`~/ts16-work/mon-logs` in WSL) by an AI session.

- **43B CLOSE (16 rows): all 16 ended by themselves.** In every log (BG-RAST-C04, DATABASE-GENERAT, IDB-SIMULATOR,
  MAKEDRL-F02, MELD-LINKER, NORA-FRANZ-LINK, NORA-LINKER, PICDISP-01, -02, -03, -05, -06, -11, -12, -22, Z) the last two
  calls are 43B CloseFile and then 0B ExitFromProgram (`the program ends: Program exit (MON 0B LEAVE)`), the log says
  `ended by itself`, and it has no `[STOP]` line. The 43B answer is not why these rows stop. The ones that "stop on a file"
  print their own open error first (PICDISP: `Open error of TAG-NAMES-nn:TAGN`), so the cause is an earlier file call.
- **2B device 1 (8 rows):** seven of them (BG-PR0-EN-C04, BG-UI0-EN-C04, DRAW0-B04, DS-BACKUP-SW-D04, NOTIS-DS-SW-D04,
  WP-MAIN-N09, WP-PRINT-N09) print `NO SUCH SEGMENT NAME` themselves, through 2B, after 322B GetSegmentNo came back
  P+1 with A 177777B for a segment name (DRAW0-B04 `NDR3B`, WP-MAIN-N09 `WPCMDN`, BG-PR0-EN-C04 `PREN1C`, DS-BACKUP-SW-D04
  `BA1D`). Then they make 0B. 322B for a name no segment has is measured on lane 2 (ndmonlib YAML 322B, probes MONSG).
  So the cause is that the test root has none of those NOTIS segments, not 2B. SPILL-48 ends with its own text and
  0B. (In DRAW0-B04 each letter of the text comes after a 0 byte: the program writes both bytes of each word.)
- **2B device 2 (4 rows):** NFS-FSTAD-A00, XBU0001R and XMSG-FIDO-L03 end by themselves with 0B; TCCOM was ended by
  the runner (USER BREAK) while still writing. Device 2 goes to the console, not the user's terminal. That is
  measured on lane 2 (`monb8-2026-12-14.md` line 51, `lane-c-round13-2026-12-14.md`), so "prints nothing" on the
  user's terminal is right.
- **1B device 1 (5 rows):** CC-COM-100, PICASSO-LINKER and DS-SUBSTITUTE wait in 1B for the terminal until the
  runner's ESCAPE (User break); TELEFIX-A-RECE-C and -TRAN-C wait too. The programs ask for input, so waiting is the
  expected answer. DMAC-1915E read its input and then ended with `ERROR 24 AT 126311; ILLEGAL INSTRUCTION`. That
  error is not a 1B answer, and its cause is NOT VALIDATED.
- **65B 10066B:** measured again on lane 2 (`65b-lane2-2026-12-17.md`); it was already built in ndmonlib 5e789e6
  (probe MB6C). Round 16's "prints nothing" was CR LF, an empty text, CR LF.
