# Byte 1 of the real domain file: 00 in the kept files, 01 to 03 in new oracle runs (2026-12-19)

Who ran it: the nd-lang session, on the emulators only (nd500x 98a309a, ndmonlib 80b8b90, both
2026-12-19). No real ND hardware.

## 1. Which file, which byte

- The new real objects in `tests/bytes/golden/*.NRF` are not the problem: they start `0A 00 02 70 ...`
  like the old ones, and the commits say they equal ours byte for byte.
- A probe on `tests/bytes/MATCH` must also have its real DOMAIN in `tests/ndlink/whole/NAME.packed`
  (`tests/bytes/domains_nd500.c`, `compare_exact_header`: every header byte is compared). The domain
  files that `tools/oracle/planc500-oracle.sh` made on 2026-12-17 had byte 1 = 03H or 01H; every kept
  `.packed` has 00H (`docs/measurements/cross-compiler-gaps-2026-12-17.md`, the paragraph after row 10).
- Byte 1 is part of bytes 0 to 3 of the domain file, the LINKLOCK ("a random number", ND Linker manual
  LM 8962; `docs/ndlink/link-information-format.md` section 7). ndlink writes `DOM_LINKLOCK` = 0
  (`src/ndtools/ndlink/dom.h`).

## 2. What sets it

ND Linker B01 takes the LINKLOCK from MON 11B (GetBasicTime: 20 ms units since SINTRAN started).
That 11B is the source was inferred on 2026-12-01 (`docs/measurements/realnrf-segments-2026-12-01.md`
section 2: the lock moved when the 11B answer moved, and is 0 with the clock pinned); it was not read
in the linker's code. Measured again today, below.

ndmonlib (`src/support/mon_clock.c`, `mon_clock_system_basic_units`): 11B counts from `mon_init`
(the emulator start), and answers 0 when the clock is pinned (`ND500X_PIN_CLOCK` set,
`src/core/mon_dispatch.c`, `mon_init`). So without the pin, the lock is the number of 20 ms units
between the start of nd500x and the linker's 11B: small, and different on each run.

## 3. Why the old and new files differ

They were made two different ways - no fault in nd500x or ndmonlib.

| | how it was made | clock | byte 1 |
|---|---|---|---|
| every kept `tests/ndlink/whole/*.packed` | `tools/oracle/link-nrf.sh` on `tests/bytes/golden/NAME.NRF` (2026-12-01 remake, MD01-MD05, AQ01-AQ08 ...; written in the header of `tests/ndlink/whole/LIST`) | pinned, `ND500X_PIN_CLOCK=1` | 00 |
| the 2026-12-17/18 oracle runs | `tools/oracle/planc500-oracle.sh` (compile + link in one go) | not pinned (the script sets no `ND500X_PIN_CLOCK`) | 01 to 03 |

`tests/ndlink/whole/LIST` already says: "without the pinned clock byte 1 (the LINKLOCK) is not 0".

## 4. Proof: one probe linked both ways

`tools/oracle/link-nrf.sh` on `tests/bytes/golden/MD06.NRF`, three runs, nothing else changed:

| run | `ND500X_PIN_CLOCK` | first bytes of MD06.DOM |
|---|---|---|
| 1 | 1 | `00 00 00 00 42 01 F0 00` |
| 2 | unset | `00 12 00 00 42 01 F0 00` |
| 3 | unset | `00 14 00 00 42 01 F0 00` |

`cmp -l` of the three 6,301,960-byte files: the ONLY byte that differs is byte 1 (00H / 12H / 14H).
(Here the lock is 12H-14H, not 01H-03H, because link-nrf.sh starts nd500x and does more before the
link; the oracle script's link comes sooner after the start. Not measured further.)

## 5. Which value is right

- Under real SINTRAN III (lane 2) the lock is the basic time since the boot: a new number on every
  link (`0A360000H`, `0E180000H`, ... in the 2026-12-01 page). No fixed value is "right".
- With the clock pinned, 11B gives 0 and B01 writes 0. That is the linker's own output for that clock,
  not a masked byte. The kept files (00) are therefore right for the pinned clock, and our ndlink's 0
  matches them.
- The new oracle DOM files (01-03) are also the linker's honest output, but for a clock that runs, so
  they can never be compared as a fixed golden.

## 6. What this means for the 31 probes

To put them on MATCH with no byte skipped, make each `tests/ndlink/whole/NAME.packed` the way the
kept ones were made: `ND500X_PIN_CLOCK=1 tools/oracle/link-nrf.sh NAME.DOM tests/bytes/golden/NAME.NRF`,
then `tools/oracle/pack-domain.py`, and a line in `tests/ndlink/whole/LIST` - not from the DOM of
`planc500-oracle.sh`. (Not done here: this page changes nothing else.) Whether domains_nd500 then
passes for all 31 was not run.

Open, not verified: where in LINKER-B01 the 11B answer is stored into the header (read in the code).
