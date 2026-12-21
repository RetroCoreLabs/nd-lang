# TODO - the order of the work

**Next:** (2026-12-19) the cross compilers, led by `docs/plan-cross-compilers.md` (owner 2026-12-17: PLANC, NPL and MAC; ND-500 and ND-100 first).

The owner's goal: write PLANC (and NPL, MAC, assembly) in VS Code, see beside the source what it became, run it on the
ND-100, the ND-500 and the PC, and step it in a debugger.

This page is the one order of work (owner, 2026-12-12). The phases run A to F, and inside a phase the items run top to
bottom. Each item names its row in `docs/PLAN.md` (PLANC) or `docs/plan-npl-mac-editor.md` (NPL, MAC, the editor); the
detail lives in that row, not here. A finished item is deleted here.

The modern SINTRAN (sintranx), its XMSG/COSMOS work and the emulator side have their own plan, in phases, in the
sintranx repository: `src/docs/PLAN.md`. Since 2026-12-03 this repository does the languages only.

## State (each row dated)

Measured 2026-12-13 with `tools/run-gates.sh --nd100` in a fresh build folder: Debug build (the script's
`-DCMAKE_BUILD_TYPE=Debug`, no other flags), working tree at HEAD 707ed4ded with other sessions' uncommitted changes in it.
Rows with another date are not part of that run. The counts of each gate were in `docs/PLAN.md` "Where it stands" (taken out 2026-12-19, in its git history); the newest counts are in `docs/plan-cross-compilers.md` section 1 (2026-12-14).

| Gate | Result |
|---|---|
| `tools/run-gates.sh` (without `--nd100`) | not run alone on 2026-12-13; the `--nd100` run below holds every group of it |
| `tools/run-gates.sh --nd100` | 2026-12-13 (HEAD 707ed4ded, other sessions' uncommitted changes in the tree; nd500x 9a93aeb, nd100x 7fc5ea0; 37 minutes, of it 32 minutes of tests): 73 of 76 groups passed, 0 failed, 3 NOT RUN (`snx_tutorial`, `snx_tutorial_ieee`, `snx_counts`: `WASI_SDK` does not name a wasi-sdk folder with `bin/clang`); script exit 2 because of the NOT RUN groups. A first run started 13:09 was lost when another session's cleanup emptied WSL `/tmp` at about 13:31; none of its numbers are used |
| `planc_unit_tests` | 254 of 254 (2026-12-13) |
| NPL and MAC ctest groups (`npl_unit`, `npl_grammar`, `mac_grammar`, `npl_tutorial`, `npl_lsp_unit`, `mac_unit`, `mac_brf`) | 7 of 7 (2026-12-13, Debug build in a fresh folder of the working tree near 14:15 (HEAD 73e589451 or 83f25c386, not recorded), `ctest -R 'npl|mac'`; `run-gates.sh` leaves the NPL and MAC groups out) |
| debugger tests (`planc_dap_*`, ND-100 and ND-500) | all 25 passed (2026-12-13) |
| nd100x ctest / nd500x ctest | NOT RUN on 2026-12-13: ctest writes its `Testing/` logs into the emulator's build folder, and nd100x `build`, `build_release` and nd500x `build` are older than their sources (a build would be needed); not done in those repositories. Last: 107 of 107 / 61 of 61 (2026-11-24) |
| `vscode-npl` `tests/run-tests.js` | 1205 checks, 0 failed, Linux node 20.20.2, `NPL`, `MAC`, `PLANC` set to the tools of the same fresh build (2026-12-13; the ND-500, ND-100, WebAssembly, dump and nd100x debug parts not run: no emulator paths given) |
| RetroCore ND-500 suite, both corpora in it | NOT RUN on 2026-12-13: a C# suite in another repository, outside this measurement. Last: 2538 passed, 0 failed, 15 skipped (2026-11-24) |
| the same corpora through nd500x | NOT RUN on 2026-12-13 (comes with the RetroCore suite). Last: 42,787 cases, 0 differ (2026-11-24) |
| VS Code suite (`tests/vscode`) | NOT RUN on 2026-12-13: not headless, it opens a VS Code window on the Windows desktop, and WSL has no Linux VS Code. Last: 90 of 90 (2026-11-22, before the radix work) |
| GitHub Actions | 2026-12-13 about 14:30, `gh run list -L 10`: docs site success on every push; build success for aa0172dd6 and bb04a3a25; build for 4582225b4 and 73e589451 cancelled (a newer push), fa26d1486 in progress, 83f25c386 pending. The repository is public since 2026-11-28 (owner) |

What works now: errors as you type; run on the PC, the ND-500, the ND-100 and all three; the views beside the source with
the highlighted lines; F5 debugging on the ND-100 and the ND-500 (breakpoints, steps, the call chain, Locals and Globals
with arrays, records, descriptors, BYTES, pointers and REALs, logpoints); numbers in octal by default with decimal and hex
selectable (setting `ndlang.debug.radix`, a command, the DAP request `setRadix`, the MCP tool `debug_set_radix`).

## A - Trust and tidiness

- [ ] A2 Every status table (`docs/PLAN.md`, this page, `README.md`) measured and dated; stale "Next" lines fixed.
      2026-12-13: the gate rows, the NPL/MAC groups, `vscode-npl` tests and GitHub Actions are measured that day.
      Still NOT RUN (reason in each row): nd100x/nd500x ctest (needs a build there), the RetroCore ND-500 suite and
      nd500x corpora, the VS Code suite (not headless). The `.snx` tests ran 2026-12-13 with wasi-sdk 25, all passed (`docs/PLAN.md` "Where it stands").
- [ ] A4 README rewrite (done 2026-12-12; the owner reads it).

## B - Front end exact

- [ ] B1 K4 - dispatch on the real statement table and symbol kinds ([PLAN.md](PLAN.md) row K4). Parked by the owner 2026-12-14 (PLAN.md "Next").
- [ ] B3 C7 - the last type-word case, FIB23 on PLANC-100 F (PLAN.md row C7).
- [ ] B4 K5 - PLANC-100 F against G for the ND-100 target (PLAN.md row K5).
- [ ] B5 C17 part 2 - the real scanners (PLAN.md row C17).

## C - Back ends complete

- [ ] C1-C3 ND-100 REAL and REAL8 (PLAN.md B3, B6), the ND-100 forms still refused (PLAN.md E10), the inline assembly forms still refused (PLAN.md D4): in `docs/plan-cross-compilers.md` step 3.
- [ ] C4 PLAN.md row B4 - REAL on the host, what is left (`r ** n` where the result needs rounding).
- [ ] C5 PLAN.md row B5 - the real compiler's trap on DCL06.

## D - End goal: the chat compiled by ours

- [ ] D1 The chat client and server compiled by ours run on the host, the emulated ND-5000 and a real ND-5000. Waits
      for the owner to lift the XMSG hold (PLAN.md row I2).

## E - The editor, and the owner trying it

- [ ] E1 H1 - the owner installs the `.vsix` and opens a `.PLNC` file with an error (PLAN.md row H1).
- [ ] E2 H7 - the owner runs PC debugging (gdb) in VS Code on Windows and Linux (PLAN.md row H7).
- [ ] E3 H8 - the owner runs F5 on the ND-100 and the ND-500 in VS Code (PLAN.md row H8).
- [ ] E4 H9 - the owner runs "run on all three" on `tests/tutorial/ch02/T0201.PLNC` (PLAN.md row H9).
- [ ] E5 H2 - the tree for the editor, step one (PLAN.md row H2).
- [ ] E6 H5 - the `planc --lint` rules not yet built (PLAN.md row H5).
- [ ] E7 H6 - user documentation (PLAN.md row H6).

## F - Later

- [ ] F1 Q15 - `ndlink`'s own choices (PLAN.md row Q15).
- [ ] F2 Q14 - option name for checked arithmetic (PLAN.md row Q14).
- [ ] F3 D19 - `nd500-as` C3, C5, C6, C7 in pcc-nd500 (PLAN.md row D19).
- [ ] F4 E17 - commit the fixed nd100-as in its repository (PLAN.md row E17).
- [ ] F5 F7 - the ND-100 BRF reader and `:PROG` writer and the rest of ndlink: in `docs/plan-cross-compilers.md` step 5.
- [ ] F6 Machine code back to PLANC, for programs the real PLANC compilers made (owner 2026-12-12: the very last item,
  after everything else). Builds on the NPL work started 2026-12-12 (`docs/measurements/npl-decompile-feasibility-2026-12-12.md`,
  `docs/measurements/npl-to-mac-patterns-2026-12-12.md`) and on the measured code shapes of PLANC-500 G and PLANC-100 F.
- [ ] F7 The toolchain in `toolchain/` (nd100-as, nd100-tools, nd100-pcc, pcc-nd500) on Windows and as WebAssembly that runs in a
  browser (owner 2026-12-13: later; for now it builds and works on Linux/WSL and macOS). Today CMake names each tool it does
  not build on Windows (they need a Unix shell, make and fork/wait).

## How it scales out

Work runs in lanes split by the files they touch, so two agents never edit the same file:

| Lane | Files |
|---|---|
| parser | `src/planc/fe/parse.c`, `src/planc/fe/stmt.c` |
| language rules | `docs/spec/`, the probes in `tests/oracle*` |
| ND-100 back end | `src/planc/fe/lower.c`, `src/planc/be-nd100/`; one user of the ND-100 emulator at a time |
| ND-500 back end | `src/planc/be-nd500/emit.c`, `src/planc/fe/asm500*.inc` |
| host | `src/planc/runtime/` |
| docs | `docs/` |

## Not placed in A-F yet (old TODO items, kept for the owner to place)

These were in this page before 2026-12-12 and are not covered by an item above. They are kept as they were written.

- Debugger: nd100x BUGS.md D5 (console text sometimes never reaches SINTRAN; the trace `ND100X_INPUT_TRACE` shows the
  next one). Views still without contents (`docs/debug-types.md` "no text yet", BUGS.md P5 "Still missing"). nd500x
  monitor in the radix, the rest (`bp cond`, the `0x` printers in `commands.c`, `memmap` page count, NDIX init files).
- Host: the programs in `tests/tutorial/HOST-OPEN`; the missing monitor call handlers (A17); inline assembly refused on
  the host (BUGS.md A1); T1406 (A22); T1014 on the PC runs past its storage (H23).
- ND-100: the INPUT forms still refused (BUGS.md D46), rows of bits (D8).
- Editor: the same editor features in every ND language (`docs/editor-features.md`); the ND-100 listing with addresses
  beside the source (`vscode-npl/src/asmlisting.ts`, needs the fixed nd100-as installed); the kept ND-100 SINTRAN
  (`planc-run --keep-machine`) date/time, BRF-only and `--terminal` gaps; assembly hover gaps (13 nd500-as instructions
  without a manual section, `halt` 140200, CM2 in nd100-definitions); recovery (H3; Q13), the message table for the
  language server (C16); a gate that compares our `--target 100` messages for the tutorial with the `*F.diag` files (`tutorial_nd100` compares only
  the output of the 11 programs that have a `*F.out`; T2014F, T2015F, T2105F, T2106F were checked by hand on 2026-11-22); npl, mac and planc built as WebAssembly in a CI job.
- Fidelity: FLEX90 to FLEX92; B11 and the `$*` line outside a routine (A1); K2, K3, UNK05; LEX77 (K2-1); T1212
  (BUGS.md T17).
- Linker and tools: B2a (EOF01 into the gates); nd500x's `test/nd500-conformance.json` is a fresh export of RetroCore's
  generator since 2026-12-12 (nd500x 4b4cf49); left: retire the two Python case scripts when the owner says so; `.snx`
  runtime for `wasm32` (`docs/snx-format.md`).
- Release: the rename of the repository and of `vscode-npl`, the `.vsix` files on the release, Linux and macOS packages
  (`docs/plan-npl-mac-editor.md` phases 4, 8; the rename and the WebAssembly work in `docs/plan-nd-dev-extension.md` section 4 steps 2, 12, 13); TSS takes nd-lang as a submodule; NPL training chapters; the manual
  text out of the repository (G6); repository sweep (J6; a stray folder `C:` in the root, look before deleting).
- After everything else (owner 2026-11-22): npl, mac and planc inside the extension as WebAssembly, one toolchain per
  machine, a web page that edits any ND language; step back in the debugger.
- SIMULA (owner 2026-11-20): get the real TPH SIMULA compiler (ND 10058) running under nd100x from floppy ND-10058O;
  what it writes; probes and an oracle script; whether an ND-500 SIMULA exists. NDInsight
  `Developer/Languages/Application/SIMULA/`.
- Parked: owner questions Q9 and Q11 (the image), J3 (which chat scripts to keep); the XMSG hold: I1, I2, E16; a real
  ND-5000: I3; only if needed: reverse NPL, FMAC, MODULE/IMPORT/EXPORT, a closed `###` text, D9b.
- R7 (owner 2026-11-24), waits on a working ND-500/ND-5000 microcode CPU - check there every ND-500 point decided without
  hardware (record of each fix: RetroCore `Emulated.Tests.ND500/docs/CORPUS-FAILURES.md`): the Table 13 exception (a byte
  instruction takes the low byte of a 2-byte constant in both emulators, nd500x d5f94b2, because the real PLANC-500 G
  writes `BY := 128` as `06 CE 00 80`, BE22, T1307); INCR carry (Appendix I says always cleared, 10.19 says set when -1 is
  incremented; both emulators follow 10.19); math functions rounded once by 7.2.7 and that rule for INTR, WCONR, BYCONR,
  HCONR; the points the manual leaves open (C/O after a float divide by zero, ENTT as a CALL target, SCHPAR with an
  illegal mode, HCONV overflow, SCOPA/SCOPT outside a string, POLY overflow at a middle step).
- Last of all, DO NOT START without the owner: a grammar table for the NPL parser. Counted 2026-10-31 in `src/npl/compiler`:
  `stmt.inc` and `expr.inc` are 5545 of the compiler's 9716 lines; 601 `if`/`else if` branches; every branch must give
  byte-equal output again (1475 probes, 45 units). Count again before starting, and ask the owner.
- ndchat PLANC sources on a real TDV 2200 (asked 2026-12-21, not high priority, must be fixed): the terminal uses the
  Norwegian 7-bit set, so `|` (124) shows as a Norwegian letter, and `[ \ ] { }` become Norwegian letters the same way.
  Seen in LED on an ND-5000 (SINTRAN L, terminal type 93): a comment `"LOBBY|B31-0731"` in CHAT.PLNC line 1032.
  `|` is in CHAT (6 lines), CHATARR (1), CHATLIB (4), CHATMON (1), CHATSV (8) and CHATTST (2); the other four characters
  are not counted yet. Rewrite those characters in comments, and check string literals, where it matters more. Also:
  the ndchat `.PLNC` files have bare LF line ends, SINTRAN text needs CR LF (LED showed every line one character short;
  the compiler answers LINE IS TOO LONG on LF). Store them CR LF, or make the deploy convert them.
