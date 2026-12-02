# Monitor calls under SINTRAN III (lane 2), the standard ND-5000 pack, and the A3 tries (2026-11-30)

Run by the nd-lang session. "SINTRAN III" here is SINTRAN III VSX/500 L (the real system software) on the nd100x
emulator with its emulated ND-5000: lane 2. Both are emulators; no real ND hardware was used.
Follows `power-and-moncalls-2026-11-29.md` section 4 (probe MC22).

## 1. How the runs were made

A private copy of the standard pack `ND5000.IMG` of the nd100x repository (section 3: it now holds
`MON-CALL-LIB-A00:NRF`), a copy of nd100x `config/ND5000.ini` with floppy, SCSI and telnet switched
off, and the probe put on the copy as `(SYSTEM)NAME:PLNC` with `ndtool --put`, with CR LF line ends
(LF only gives `LINE IS TOO LONG` on every line). Everything on the console, through nd100x's
`tools/nd100x_expect.py`: ESC, `SYSTEM` with a blank password, `SET-AVAIL`, `ND` (repeated until it
answers `ND-5000: `; right after boot it answers `ND-500(0) reserved for special use`),
`START-SWAPPER`, `EXIT`; then `ND PLANC-500-G00`, `COMPILE NAME,TERMINAL,"NAME:NRF"` (the quotes
make the new file; without them `NO SUCH FILE NAME`), `EXIT`; `ND LINKER-B01`, terminal type `6`,
`OPEN-DOMAIN "NAME"`, `LOAD NAME`, `LOAD (SYSTEM)MON-CALL-LIB-A00`, `CLOSE`, `EXIT`; `ND NAME`.
On the console `@ND-500` answers nothing at all and gives `@` again: the swapper has to be started
first, as `tools/image/lane2-probes.sh` does.

## 2. Probe MC23

Declarations, in this order: `BYTES : s3(0:2)`, `fnm(0:3)`, `fty(0:3)`, `nm(0:31)`, `rs(0:63)`,
`fn(0:63)`; every number an `INTEGER` variable. The calls, as typed, and what SINTRAN III printed
(the program was started with `ND MC23` followed at once by `QW`, typed ahead without a carriage
return):

| Call | Printed |
|---|---|
| `'XYZ' =: s3`; `MONITOR_CALL(22B, dev, s3)` (dev 1) | `XYZ` |
| `MONITOR_CALL(24B, dev, s3)` | `XYZ` |
| `-5 =: n1; -6 =: n2`; `MONITOR_CALL(313B, dev, n1, n2)` | `n1=2 n2=1` |
| `MONITOR_CALL(122B, 5, 1, 1, st)` (line printer, output part, return at once), twice | `st=-1` both times |
| `'MC23' =: fnm; 'PLNC' =: fty; 0 =: fno; 0 =: acc`; `MONITOR_CALL(50B, fno, acc, fnm, fty)` | `fno=65` |
| `MONITOR_CALL(327B, 3, fno, fn)` (`fn` filled with blanks first) | `(PACK-ONE:SYSTEM)MC23:PLNC;1'` then the blanks |
| `MONITOR_CALL(214B, nm, 0, 0, rf, rs)` (`rf` -1, `nm` and `rs` blanks) | nothing written, `rf` still -1 |

MC23 has no `ON ROUTINEERROR`, so it does not show whether a call took the error return.

## 3. Probe MC24

`BYTES : s4(0:3)`, `pad(0:7)`, `big(0:11)`, `nm(0:31)`, `rs(0:63)`, filled `'WXYZ'`, `'PQRSTUVW'`,
`'ABCDEFGHIJKL'`. The 122B and 214B calls are each in a routine with
`ON ROUTINEERROR DO TRUE =: failed ENDON`, so "raised" below means the call took the error return.

| Call | Printed |
|---|---|
| `MONITOR_CALL(22B, dev, s4)` | `WXYZ` |
| `MONITOR_CALL(24B, dev, s4)` | `WXYZ` |
| `MONITOR_CALL(22B, dev, big)` | `ABCDEFGH` |
| `MONITOR_CALL(24B, dev, big)` | `ABCDEFGH` |
| 122B (dev, io, wait 1, st): own terminal (1), output part | `st=0`, not raised |
| own terminal (1), input part | `st=0`, not raised |
| line printer (5), output part | `st=-1`, not raised |
| 511 (no device with that number), output part | `st=-1`, not raised |
| 214B (nm, di, ui, rf, rs) for (di, ui) = (0,0), (-1,-1), (0,1), (1,0) | nothing written, `rf` -1, raised every time |

Not proven: that `pad` lies right behind `s4` in memory (assumed from the declaration order), and
that 24B wrote no 0 bytes after `WXYZ` (a 0 does not show on the terminal). The error code of the
214B calls was not read.

## 4. What this settles, and what ndmonlib now does

The ndmonlib repository, commit 51a3e6e (not pushed; nd-lang's submodule pointer is not moved):

- **22B, 24B**: the parameter is the address of a [count][address] descriptor, as `#MON_P` hands a
  BYTES parameter over; min(count, 8) bytes are written, 22B still stopping at a 0 byte. ndmonlib
  read the 8 bytes of the descriptor itself.
- **162B**: W1 is 0 on success, so the status `#MON_P` stores is 0 (MC22). ndmonlib left W1 alone.
- **122B**: the status is in W1. With WaitFlag 1: 0 when reserved, -1 when it cannot be, and no
  error return in either case. ndmonlib left W1 alone and took the error return. Still different:
  ndmonlib has no list of the devices that exist, so it reserves 511 (ndmonlib `docs/BUGS.md` M2).
  WaitFlag 0 was not measured.
- **313B**: the two-argument form is (device, NoUntilBreak), with NoInBuffer in W1 - the manual's
  ASSEMBLY-500 example says the same. ndmonlib wrote NoInBuffer into the second argument. Still
  different: SINTRAN III's break count is 1 for `QW`, ndmonlib's is 0 (no carriage return);
  ndmonlib `docs/BUGS.md` M1.
- **327B function 3**: the full name, ended by an apostrophe, is written where the descriptor
  points. ndmonlib wrote `NAME:TYPE` and a 0 byte over the descriptor.
- **214B**: not settled. The one-parameter form stops with a protect violation (MC22); the
  five-parameter form takes the error return for every index pair tried. ndmonlib is not changed
  (ndmonlib `docs/BUGS.md` M3).

Also measured: 162B accepts device 1, the program's own terminal, although the manual says "You
cannot use 1 for your own terminal" (MC22).

The call YAML files (NDInsight `Developer/MON/calls`, and ndmonlib's copy in `metadata/calls`) say
the same since NDInsight commit 9fc65877 and ndmonlib 51a3e6e.

## 5. `MON-CALL-LIB-A00:NRF` on the standard ND-5000 pack

The standard pack of the real SINTRAN III ND-5000 lane is `ND5000.IMG` in the root of the nd100x
repository (not tracked by git there): the default `ND_BASE_IMAGE` of `tools/image/lane2-probes.sh`
and the pack of `tools/oracle/README.md`'s ND-5000 configuration. (`tools/run-gates.sh` names one
more pack, `ND100_IMAGE`, the ND-100 SINTRAN pack of the PLANC-100 lane; an ND-500 library has no
use there.)

- Backup made first, beside it: `ND5000-before-mon-call-lib-2026-11-30.IMG` (MD5
  8d81f2603b15e48a79f094962bb5853f, the pack as it was).
- Added with `ndtool --put`: the file `SYSTEM/MON-CALL-LIB-A00.NRF` of the oracle root
  (`~/npc-oracle-root`), MD5 4ce5407fe3c0486f3e5e42582c961361, as `(SYSTEM)MON-CALL-LIB-A00:NRF;1`,
  7923 bytes, 4 pages.
- Checked: `ndtool -t` lists it; taken out again with `ndtool -x` it has the same MD5. The pack's
  MD5 after: 7fa5fbba0c905ca2b828267d0d7e5fd8. Probes MC23 and MC24 ran on copies of the pack
  made after the change and linked with it.
- `lane2-probes.sh` still puts the file on its copy; `ndtool --put` of a name that is already there
  answers `skipped (exists)` with exit 0, so the script works on the new pack unchanged.
  `MON-CALL-NAMES-A:DATA` was not added.

## 6. A3: the nd100x console stall, not repeated

nd100x BUGS.md D5 (nd-lang `docs/TODO.md` A3). Tried, with nd100x 6c4934c (its working tree has
`nd100x.ini` changed by another session), while SINTRAN III lane-2 runs and the nd-lang gates ran
on the same machine:

- `ctest -R "dap.*100" -j4` (16 tests: the ND-100 debugger tests), 8 rounds one after the other:
  128 runs, 128 passed, no stall.
- `planc100-oracle.sh --batch`, three batches side by side, each one boot over 120 probes of
  `tests/oracle100` (360 compiles, links and runs): see section 7.

No input trace was taken, because nothing stalled.

## 7. Result of the oracle batches

All three boots logged in in 19 s; the sessions took 739, 757 and 749 s. Of the 360 probes: 287
compiled without a diagnostic and 73 with the diagnostics they are made to give; 283 loaded and ran
(`run: ok`); 4 loads failed with an error the linker printed (two "the linker reported an error",
two undefined entries), which is the probe, not the console. Not one step waited in vain for a
prompt: no stall. The script exits 1 because some probes have diagnostics, and so it kept
`emulator.err` and `input-trace.txt` of the first probe of each batch (not read, as nothing
stalled).

So A3 was not made to happen in 128 debugger runs and 360 oracle probes in three sessions side by
side. The item is stopped here; nd100x BUGS.md D5 stays open, and the next stall's input trace (kept
by `planc100-oracle.sh`) is still the way to find it.
