# realnrf_nd500 after nd500x 57f6143: the domains of tests/ndlink/whole made again, 2026-12-01

Who ran it: the nd-lang session, on the emulators only (no real ND hardware). Lane 1 is ND Linker B01 on
nd500x; lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of
`ND5000.IMG` (`tools/image/lane2-probes.sh`).

## 1. What failed

`realnrf_nd500` (`tools/oracle/realnrf-check.sh`: our NRF, linked by the real ND Linker B01
under nd500x, compared whole with `tests/ndlink/whole/NAME.packed`) failed on all 203 probes of
`tests/ndlink/REALNRF` with nd500x 137005f. Nothing was moved: the files have the same length,
and every byte that differs is one of

- bytes 0 and 1, the LINKLOCK: 0001H or 0002H (197 and 6 probes), 0 in the packed domains;
- the top byte of an ELINK word of the link information (202000H on): 08H where the packed
  domain has 18H, and 00H where it has 10H (segment 1 for 3, segment 0 for 2).

No byte of any of the 203 differed in any other way (each byte compared).

## 2. First bad commit

`git bisect` in the nd500x repository between 3f1e131 (good) and 137005f (bad), each step built
with its own ndmonlib pointer and checked with GEN33 and DCL02: **57f6143** is the first bad
commit. 3f1e131 passes both. 57f6143 changes two things:

- 422B and 412B with logical segment 0 pick the lowest free segment as SINTRAN III does
  (probes G42A to G42C on lane 2). The linker maps the new domain with 412B and gets segment 1
  where it got 3, so its ELINK pointers are 08xxxxxxH where they were 18xxxxxxH;
- ndmonlib to d8e2242: 11B GetBasicTime counts from the emulator start. The linker's LINKLOCK
  went from 0 to a small number. That the linker takes it from 11B is inference (11B is the only
  time call in the link, and the lock moved when the 11B answer did); with the clock pinned
  (`ND500X_PIN_CLOCK=1`, 11B gives 0) the lock is 0 again (GEN33, DCL02).

## 3. Which side is right: lane 2

The packed domains were made by B01 under nd500x before 57f6143 (LINKLOCK 0, segments 2 and 3;
`tests/ndlink/whole/LIST`, `docs/ndlink/link-information-format.md` section 7). Ten probes were
compiled, linked and run on lane 2 (GEN33, DCL02, TRAP1, TRAP3, RM01, RM02, KW01, LEX13, BE43,
EXP06; all ten: messages, NRF and output the same as lane 1). Each lane-2 domain was compared
byte for byte with the domain B01 makes under nd500x 137005f with the clock pinned:

| probe | lane-2 LINKLOCK | lane 2 against nd500x 137005f | lane 2 against the old packed domain |
|---|---|---|---|
| GEN33 | 0A360000H | bytes 0, 1 | bytes 0, 1 (no ELINK in its list) |
| DCL02 | 0E180000H | bytes 0, 1 | 10 bytes: 0, 1, ELINK bytes from 202000H |
| TRAP1 | 11F60000H | bytes 0, 1 | 11 bytes |
| TRAP3 | 16420000H | bytes 0, 1 | 11 bytes |
| RM01 | 1A6B0000H | bytes 0, 1 | 10 bytes |
| RM02 | 1E4F0000H | bytes 0, 1 | 10 bytes |
| KW01 | 21FB0000H | bytes 0, 1 | 10 bytes |
| LEX13 | 25B00000H | bytes 0, 1 | 10 bytes |
| BE43 | 299A0000H | bytes 0, 1 | 13 bytes |
| EXP06 | 2D4A0000H | bytes 0, 1 | 10 bytes |

So nd500x since 57f6143 makes SINTRAN III's domain but for the LINKLOCK. The lane-2 locks of
one boot grow from probe to probe, about 1000 (20 seconds at 50 units a second) per probe, as a
count of basic time units since the system start would; that the lock is that count is
inference.

## 4. What was changed

- `tests/ndlink/whole/*.packed`: made again by B01 under nd500x 137005f from
  `tests/bytes/golden/NAME.NRF` (the object of the original link) with `ND500X_PIN_CLOCK=1`,
  `tools/oracle/link-nrf.sh` for the "planc" lines and the lane-1 root's linker job (MON-CALL-LIB-A00,
  PLANC-LIB) for BE29. 197 of 216 changed; the 19 others have no ELINK pointer.
- `tools/oracle/realnrf-check.sh` links with the clock pinned, so the lock is 0 in every run.
  It is not masked: every byte is compared, and the lock is the one B01 writes when 11B gives 0.
- `src/ndlink/tests/test_oracle.c`: the probes of `tests/ndlink/whole` link with ndlink's
  default segments (SINTRAN III's 0 and 1); TRAP2.DOM and LEX46.DOM, made before 57f6143, keep
  2 and 3. 216 of 216 whole files are equal.

Result: `realnrf_nd500` 203 of 203.
