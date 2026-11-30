# Plan: tests for every SINTRAN III monitor call, on four lanes

Outstanding work only. Next: T1 (the probe format and the result line), then T2 for the 22 calls
real programs use.

This plan is the test side of `docs/plan-monitor-calls.md` (its step M7). It says how each monitor
call is measured on SINTRAN III, how the answer is kept, and how the same probe is checked on the
other lanes. No probe, script or YAML is written by this plan itself.

## 1. The four lanes

| Lane | What runs the call | CPU form | State 2026-11-30 |
|---|---|---|---|
| 2 | SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, private copy of `ND5000.IMG` | ND-500 (PLANC-500 G + Linker B01, `tools/image/lane2-probes.sh`) and ND-100 (FMAC-1408D + BRF-LINKER C01, `tools/image/lane2-nd100.sh`) | both runners work; ND-100 probe MONP1 only |
| 3a | `nd500x --monitor` with ndmonlib | ND-500 | works; `planc500-oracle.sh` and the `e2e_nd500` group run programs this way |
| 3b | nd100x with ndmonlib, no SINTRAN | ND-100 | not built (plan step M6) |
| 4 | the PC: C back end, `runtime/planc_mon_ndmon.c` with ndmonlib | ND-500 form over a byte array | works; `host_unit_mon` tests it |

Lane 2 is the oracle. Lanes 3a, 3b and 4 are checked against it. Both are emulators; no real ND
hardware is used (lane 2 is the real system software on an emulated machine).

Lane 1 (the real compilers on nd500x) is not a monitor-call oracle: it runs on ndmonlib too.

## 2. Probe source and coverage

### 2.1 One probe per call per CPU

- **ND-500:** one PLANC-500 probe per call, `tests/moncall/nd500/M<octal>.PLNC`. PLANC first,
  because the same source then runs on lane 2, lane 3a (compiled by the real PLANC-500 G under
  nd500x) and lane 4 (compiled by our compiler to C). A call PLANC-500 cannot express (a form only
  `CALLG` gives, for example a different argument count) gets an ND-500 assembly probe beside it,
  `M<octal>A.S`, run on lanes 2 and 3a only.
- **ND-100:** one MAC probe per call, `tests/moncall/nd100/M<octal>.MAC`, in the shape of
  `tools/image/nd100-probes/MONP1.MAC`: after each `MON` a `JPL I (SVN` (return to P+1) and a
  `JPL I (SVS` (skip), both saving A, D, T, X.
- Calls marked `nd100: false` in the YAML get no ND-100 probe (58 calls); `nd500: false` gets no
  ND-500 probe (57 calls). Counted from `compatibility:` in ndmonlib `metadata/calls`, 265 files.

### 2.2 Written by hand, or generated from the YAML

The YAML `calling:` block says, per CPU, where each parameter goes and how the call returns. Today
only 2B, 22B and 162B have one. Proposal (question Q1): a small generator writes the call part of
each probe from `calling:` (the loads, the `MON`, the two return paths for the ND-100; the
`MONITOR_CALL` with its variables for the ND-500), and a hand-written list of cases per call gives
the inputs. A call without a `calling:` block gets a hand-written probe, and that probe's run is
what fills in the block.

### 2.3 What each probe covers

For every call, one test case per line of this list, each numbered so the result line can name it:

1. **Good input**, the plain case from the manual's example.
2. **Every error the manual lists** for the call. The YAML has no error list (one file in 265 has
   an `errors:` key); the errors come from the manual text of the call and Appendix A of the
   manual. A step of T2 writes them into the probe's case list, with the manual page.
3. **Edge values:** device 0, 1 (own terminal), a number with no device (777B), a file number not
   open (100B), a negative number, 0 and the largest count, an empty string, a string with no
   apostrophe, a buffer one byte too short where the manual gives a size.
4. **Function codes:** each function of a multi-function call (144B, 327B, 336B, 60B and the
   others with `function_codes:`) as its own case, also one number above the last one.
5. **ND-500 only:** the descriptor forms PLANC hands over (`BYTES`, `INTEGER`, arrays), and the
   argument counts the manual allows (162B with 2 and with 3 arguments).

A probe prints one result line per case, the same on every lane (section 4.1).

## 3. Measuring on SINTRAN III and keeping the answers

### 3.1 How a probe runs on lane 2

- ND-500: `tools/image/lane2-probes.sh OUT PROBES...` (compile with PLANC-500 G, link with
  MON-CALL-LIB-A00 and PLANC-LIB, run). ND-100: `tools/image/lane2-nd100.sh OUT PROBES...`.
- Each run copies `ND5000.IMG`, boots once, logs in once and then does every probe given. So
  **many calls per boot** is already how both runners work; the batch is the argument list.
- What is kept per probe: what the program printed, the register lines (ND-100) or the `W1` /
  `ErrCode` lines (ND-500), and every file the probe made, taken off the pack with `ndtool`.

### 3.2 Cost

Measured: a boot and login take 19 s; a batch of 120 PLANC-100 compile-link-run probes took
739 to 757 s, about 6 s a probe (`docs/measurements/moncalls-lane2-2026-11-30.md` section 7).
Not measured: the same for a PLANC-500 probe (it starts the ND-500 swapper first) and for a MAC
probe (FMAC, then BRF-LINKER). **Assumption** until measured in T1: 10 s a probe, so one batch of
50 probes is about 9 minutes. T1 measures it and writes the number here.

Batching rules:

- one batch per CPU and per state class (section 5): calls that change nothing share a boot;
  calls that change system state get a boot of their own or a batch that ends with them;
- probes that read the terminal are kept out of a batch, as `lane2-probes.sh` does for IN01-IN05,
  until the runner can type ahead for them;
- at most three batches side by side on the machine (three ran side by side without a stall).

### 3.3 Goldens

- Kept in `tests/moncall/golden/<cpu>/M<octal>.out`, made only by a script from a lane-2 run,
  never edited by hand (the rule of `tests/oracle`). Beside it `M<octal>.files/` for the files the
  probe made, and `M<octal>.src` naming the lane-2 run (date, pack MD5, runner commit).
- A golden is made again only by running the script; a change in a golden goes in its own commit
  with the measurement note that explains it.
- Every new finding goes into the YAML `calling: ... measured:` list with the golden as evidence
  (the form 22B already uses), and anything odd SINTRAN III does into a measurement note.

## 4. Comparing the lanes

### 4.1 The result line

Each case prints one line, the same format on every lane:

    <case> <R|N|S> <values>

- `<case>`: the case number of section 2.3.
- ND-100: `N` = came back to P+1, `S` = skipped; then A, D, T, X in octal as SINTRAN gave them back,
  then any words the call wrote to memory (a buffer printed in octal).
- ND-500: `R` = took the error return (K set, caught with `ON ROUTINEERROR`), `N` = normal; then
  `ErrCode` / W1 in octal, then every output parameter.
- What the call printed on the terminal comes before its line, as it did.

### 4.2 What counts as equal

- **Equal:** the whole output, byte for byte, after the probe's own start banner and before its
  end, and every file the probe made, byte for byte.
- **Allowed to differ, by name only:** the clock (11B, 12B, 262B time fields) and anything a
  case marks as machine-dependent. Such a field is printed as `T` (taken) by the probe itself, not
  masked by the compare script. No tolerance, no ignore list (house rule: a failure stays red with a
  BUGS.md entry).
- Lane 2 against itself: each new probe is run twice on two boots; a field that differs between the
  two is machine-dependent and gets a case note before it is kept.

### 4.3 How each lane runs the same probe

| Probe | Lane 2 | Lane 3a | Lane 3b | Lane 4 |
|---|---|---|---|---|
| `M<n>.PLNC` | `lane2-probes.sh` | `planc500-oracle.sh` (real PLANC-500 G on nd500x, then run under `--monitor`) | - | `planc` to C, run on the PC |
| `M<n>A.S` | `lane2-probes.sh` path for assembly (to add) | nd500-as, run under `--monitor` | - | - |
| `M<n>.MAC` | `lane2-nd100.sh` | - | nd100x console mode with ndmonlib (M6), from our MAC (`src/mac`) BRF | - |

Files the probe makes: on lane 2 taken off the pack; on 3a/3b/4 read from the private root folder
ndmonlib works in.

## 5. Calls that cannot run in a probe as it is

Counts from ndmonlib `metadata/mon_function_groups.json` (the manual's chapter 2 sections) and the
`compatibility.manual_box` of the 265 YAML files. A call can be in more than one group.

| Category | Which calls (source) | What to do |
|---|---|---|
| Stops or leaves the program | 0B, and calls that abort or restart (from the 2.8 error-handling and 2.10 RT groups) | last case of a probe; the result is the text SINTRAN prints and the next prompt |
| Needs hardware not on the lane-2 machine | 2.7 printer (4), 2.11 device handling (56), 2.13 data communication (11): tape, floppy, line printer, HDLC | measure only the error answers ("no such device", "not reserved") and the reserve/release of devices the machine has; the rest stays NOT RUN with the reason in the coverage report |
| Changes system state | 2.9 file system operations (32): users, directories, passwords, SET-AVAIL-like; 2.12 segment administration (27) | own batch, on its own pack copy (already private per run); the probe undoes what it did when it can; compare the files and directory listing afterwards |
| Privileged | manual box "User RT and user SYSTEM" (43) and "User SYSTEM" (4) | run as SYSTEM in a batch of its own; one case as the work user (LANE2) to measure the refusal |
| RT programs only | manual box "RT programs" (35), 2.10 RT program execution (30) | needs an RT program on the pack (RT-LOADER); question Q4 |
| Background programs only | manual box "Background programs" (21) | the probes are background programs already |
| Internal use | 2.14 (3) | not probed; listed as such |
| No box read | manual box empty in 75 YAML files (OCR) | read the manual page first, then put in a category |
| 400B and above on the ND-100 | the 8-bit field of MON cannot hold them (design doc 1.1) | ND-500 probe only, unless the manual shows an ND-100 form |

The exact list per call is made by T3 from the YAML and kept in the coverage report, not here.

## 6. The order

| Step | Calls | Count | Lane-2 probes (both CPUs) | Rough time |
|---|---|---|---|---|
| T1 | format, result line, compare script, one call end to end on all lanes that exist (2B) | 1 | 2 | half a day |
| T2 | the 22 calls real programs use (`docs/measurements/ndmonlib-status-2026-11-30.md` section 3) | 22 | about 40 | 2 to 3 days |
| T3 | the calls measured in part already: 11B 13B 21B 22B 24B 67B 100B 122B 143B 144B 162B 214B 262B 313B 320B 327B and the others of the moncalls notes | about 16 | about 30 | 2 days |
| T4 | the rest of 2.3 to 2.6 (common, files, input/output, terminal) | about 90 | about 150 | 1 to 2 weeks |
| T5 | 2.8 to 2.12 (errors, file system, RT, devices, segments), with section 5 | about 110 | about 150 | 2 weeks |

Lane-2 boot time is a small part; most of the time goes in reading the manual per call, writing
the cases, and finding out why a lane differs. Each step ends with ndmonlib fixed or the
difference in ndmonlib `docs/BUGS.md`, never with a lane left different and unnamed.

## 7. Gates

- **ctest, always run (no emulator):** `moncall_host` - every PLANC probe on lane 4 against its
  golden. Uses only the repo; it fails, never skips.
- **ctest, needs nd500x (`ND500X`, `SINTRAN_ROOT`):** `moncall_nd500` - lane 3a against the
  goldens. Missing tools: `NOT RUN`, never pass, as the other oracle gates.
- **ctest, needs nd100x with M6 (`ND100X`):** `moncall_nd100` - lane 3b. NOT RUN until M6 exists.
- **Not in ctest:** lane 2 itself. It takes minutes per batch and makes the goldens; it is run by
  hand or by `tools/run-gates.sh --lane2` (new switch, like `--nd100`), which reports NOT RUN when
  `ND_BASE_IMAGE` or `ND100X` is missing.
- **Coverage report:** `tools/moncall-coverage.sh` writes `docs/measurements/moncall-coverage.md`
  from the goldens and the last gate run: one row per call, columns: category, ND-100 probe,
  ND-500 probe, cases, measured on lane 2 (date), passes on 3a / 3b / 4, BUGS.md entry. Made by the
  script, never edited by hand.
- A call with no golden is "not measured" in the report, never "passes".

## 8. Questions for the owner

Q1. **Probes written by hand or made from the YAML?**
- A (recommended): the call part generated from the `calling:` block, the cases by hand. One
  place for the calling form, the probes cannot drift from ndmonlib's generated code. Cost: a
  generator, and every call needs a `calling:` block first.
- B: all by hand. Faster to start; the calling form is then written twice (probe and YAML).

Q2. **Where do the goldens live?**
- A (recommended): in nd-lang `tests/moncall/`, beside the other oracle goldens; ndmonlib's own
  unit tests copy the cases they need. Cost: ndmonlib cannot run the full set without nd-lang.
- B: in ndmonlib. The library carries its own proof; nd-lang reads them from the submodule.
  Cost: lane 2's runners live in nd-lang, so a golden is made in one repo and kept in another.

Q3. **Lane 4 runs ND-500 probes only, or also the ND-100 form?**
- A (recommended): ND-500 form only. The PC binding is an ND-500 call form today; adding an ND-100
  form to it tests nothing new for programs.
- B: also ND-100. Covers ndmonlib's ND-100 fetch without nd100x. Cost: a second PC binding.

Q4. **RT-only calls (35) and calls that need hardware the lane-2 machine does not have**
- A (recommended): measure the refusal and the error answers only, list the rest as NOT RUN with
  the reason. Honest and cheap.
- B: build an RT program and add devices (tape, printer) to the lane-2 machine first. Full cover,
  but weeks of work on nd100x devices.

Q5. **Is the edge-case list in section 2.3 enough, or should every parameter also get a sweep of
values (0, 1, -1, the largest, every bit alone)?**
- A (recommended): the list in 2.3; sweeps only where a case shows a value matters.
- B: full sweeps. About four times the lane-2 runs.
