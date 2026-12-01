# The oracle: the real ND-500 tool chain, scripted

`planc500-oracle.sh` runs one PLANC source through the **real** PLANC-500 G compiler, the **real**
ND Linker B01 and the **real** `PLANC-LIB`, all inside the nd500x emulator, and collects what came
out. The new compiler is checked against this - same source in, compare:

| what | file in the output directory | compared with |
|---|---|---|
| diagnostics | `diagnostics.txt` | our front end's messages |
| generated code | `NAME.LIST` (every source line followed by the NRF groups and the disassembled instructions the compiler emitted for it) | our ND-500 back end's assembly |
| object | `NAME.NRF` | what `ndlink`'s NRF converter writes |
| linked domain | `NAME.DOM` | what `ndlink` writes |
| program output | `output.txt` | the same program built by us, on the ND-500 or on the host |

The real tools are the oracle for *agreement*, not the specification. When the manual and the
oracle disagree, that is a finding to write down, not a reason to copy the oracle.

## Running it

It runs on the WSL side, where nd500x and the SINTRAN root live:

```
wsl -e bash -lc "/mnt/<drive>/.../tools/oracle/planc500-oracle.sh tests/oracle/traps/TRAP2.PLNC"
```

Defaults: nd500x at `~/repos/nd500x/build/bin/nd500x`, SINTRAN root `~/ND500USERS`, user `GUEST`,
output under `./oracle-out/<NAME>/`. Override with `ND500X`, `SINTRAN_ROOT`, `SINTRAN_USER`,
`ORACLE_TIMEOUT`, `ORACLE_INPUT` (text to feed the program) and the second argument (output dir).

The source goes into the user folder with even parity in bit 7, as SINTRAN stores text, through
ndmonlib's `ndparity COPY-IN` (default `~/repos/ndmonlib/build/bin/ndparity`, override with
`NDPARITY`; build it with `cmake --build <ndmonlib build> --target ndparity`). The output folder's
`NAME.PLNC` keeps the plain 7-bit text. See `tools/image/README.md` and ndmonlib `docs/parity.md`.

Requirements in the SINTRAN root: `SYSTEM/PLANC-500-G00.DOM`, `SYSTEM/LINKER-B01.DOM`,
`SYSTEM/PLANC-LIB.NRF`, `SYSTEM/LINKER-AUTO-PLNC.JOB`. The script checks the first two and stops
with a message if they are missing.

**Every run gets a private root.** The script makes `$ORACLE_WORK/npc-oracle-run.XXXXXX`
(`ORACLE_WORK` defaults to `$HOME`) with `SYSTEM` a link to the real `SYSTEM` and new empty user
folders, runs the compile, the link and the program there, and removes it when it ends (it only
removes a directory under `ORACLE_WORK` whose name starts with `npc-oracle-run.`). So a file a
probe writes is gone for the next probe and the next run (BUGS.md H22). `SINTRAN_ROOT` is only
read: its `SYSTEM` folder. `ORACLE_PERSISTENT_ROOT=1` gives the old behaviour (everything in
`SINTRAN_ROOT/GUEST`); no stored probe needs it.

Exit status 0 means: 0 diagnostics, a DOM was produced, and the program ran to `MON 0B`. Anything
else is 1, and `summary.txt` says which stage failed. Partial results are kept.

## Things that look like emulator bugs and are not

- **A listing name without a type overwrites your source.** `COMPILE X,X,X` sends the listing to
  `X:SYMB`, which is the source file. The script always writes `X:LIST` and `X:NRF`.
- **`OBLIST ON` is "INVALID COMMAND"** in version G. The working form is `OPTION OBLIST ON`
  (interactive) or `$OPTION OBLIST ON` in the source.
- **The summary line appears twice** ("N LINES COMPILED. D DIAGNOSTICS." after COMPILE and again
  at EXIT). The script keeps the first.
- **Source files need CR LF line ends.** LF-only is read as one line. 7-bit is fine; the parity
  bit is not required.
- **The listing interleaves oddly** - the compiler buffers a few source lines ahead of the code it
  prints for them, so a code block for line 12 can appear after the text of line 27. The line
  number in the second column of each code line says which source line it belongs to; sort on
  that, not on file order.

## The other lane: real SINTRAN on nd100x

The standalone nd500x shell answers monitor calls itself and has no monitor to report traps to.
For questions about what the *real* ND-500 monitor does, boot real SINTRAN III on nd100x with its
ND-5000 configuration (`nd100x --config ND5000.ini`, SMD pack `ND5000.IMG`, telnet on port 9000),
copy the source onto the pack with `ndtool`, log in over telnet, `@ND-500` / `DEFINE-SWAP-FILE` /
`PLACE-DOMAIN` / `RUN` the compiler and linker on the machine, and copy the results back out.
Not scripted yet; see the `nd500-apps` and `sintran-install` notes for the exact bring-up order
and the things that look like faults and are not.

## Measured with it

- `docs/measurements/nd500-traps-2026-10-11.md` - what divide by zero and integer overflow do in a
  default-linked PLANC program (nothing: no traps are enabled).
