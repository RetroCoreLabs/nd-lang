# new-planc - plan

**Next:** phase A (the host tutorial gate, then the host copies of the six real-compiler shapes), then phase B (REAL).

This file holds outstanding work only. A finished todo is deleted, never ticked; its facts go into `docs/`. Defects are
in `BUGS.md` by number. The first plan and the old design records are in `docs/plan-archive-2026-10-13.md`.

**HOLD (owner, 2026-10-12): no XMSG development** (`ndlibxmsg`, `ndxmsgd`, the XMP routines, Q19, Q20) until the owner
says he is involved. Runs of the chat on real SINTRAN are not development.

## Goal

A new PLANC compiler in C: one front end for compiler, linter and language server; back ends for the ND-500, the ND-100
and the host (C with `libplanc` on ndmonlib); the linker `ndlink`. The real compilers and linkers under nd500x and nd100x
are the oracles. Our `:DOM` and `:PROG` are the real chain's, byte for byte. End goal: the chat client and server
(NDInsight, `SINTRAN/XMSG/SINTRAN-CHAT`) compiled by ours run on the host, the emulated ND-5000 and a real ND-5000.

## Where it stands (measured 2026-10-14, Debug build with sanitizers, tree `c0c18c4`)

| Gate | Result |
|---|---|
| `planc_unit_tests` | 191 of 191 |
| `bytes_nd500` (ND-500 object = the real one) | 343 of 343 probes |
| `domains_nd500` (whole `:DOM` = the real one) | 352; 1 refused by name |
| `e2e_nd500` (runs on nd500x, prints what the real build prints) | 328 of 328 |
| `tutorial_nd500` | 130 of 131; open: `ch16/T1601` (REAL, B3) |
| `e2e_host` (runs natively) | 158 of 158 |
| `ndlink_oracle` | 170 links, the real file every byte |
| `e2e_nd100` (tree `a31d1f0`) | 186 of 186 probes, 222 of 222 designed probes; 3 written differences (D12, D25, D26) |
| Message texts word for word | 41 probes open (B1, B2, B5); tutorial: 28 match, 15 open (`tests/tutorial/TEXT-OPEN`) |

## Phases

Status words: **in progress**, **next**, **blocked on Qn**, **needs a machine**, **later**.

### Phase A - The host prints what the real ND-500 prints  - in progress

Exit gate: `tutorial_host` green; the six shapes of Q21 in `e2e_host`.

- [ ] A1. Finish the gate `tutorial_host` (built, not yet run to the end): run it, write every failing program into
      `tests/tutorial/HOST-OPEN` with its `BUGS.md` entry, commit.
- [ ] A2. INPUT on the host (T1): build it in `libplanc`, take T0407 and T0811 off `HOST-OPEN`.
- [ ] A3. Q21 design: how the C back end knows "the register still holds the old value" (BE08 prints 300). Write the
      design down before code; one rule set, not a second copy of `regs.inc`.
- [ ] A4. Q21 cards, one each, onto the `e2e_host` list: BE08, RM07, PT01, PL01, FL04, CS08 (CS08 falls into the next
      routine - the hardest one in C).
- [ ] A5. H5: the host gate once took 512 seconds instead of about 70. Find why.
- [ ] A6. A10 (`OUTPUT` to a device other than 1), A9 (text layout), H2 (`#FATA` prints `(HOST)`).
- [ ] A7. H1: seven monitor calls refused (22B, 24B, 122B, 162B, 214B, 313B, 327B). Settle each on real SINTRAN, then
      a test that makes each (A15).
- [ ] A8. List the monitor calls the corpus and tutorial use; fill missing handlers in that order.
- [ ] A9. Inline assembly on the host - **blocked on Q12**.

### Phase B - REAL numbers (B3) - next, needs a machine

Exit gate: `ch16/T1601` passes on the ND-500 and the host; REAL no longer refused.

- [ ] B1. Compile `LEX46` and `GEN01` with the real compiler on real SINTRAN (the image) and compare with the nd500x
      objects. Different: the fault is nd500x's, write it to its list. Same: the real compiler is at fault, document it
      in `docs/real-compiler-faults.md`.
- [ ] B2. Build REAL in the front end and the ND-500 back end; then the host, with the `F`, `E`, `D` formats.

### Phase C - Front-end messages = the real compiler's - in progress

Exit gate: message texts with no open probe that lacks a real BUGS entry.

- [ ] C1. B1: what the real compiler drops after a malformed token (11 probes). Read the scanner in
      `nd500/planc-500-g00.asm`.
- [ ] C2. B2: follow-on messages after an error (28 probes), one rule per case.
- [ ] C3. B5: the second `OUT OF RANGE` warning (sets over 256 members, a CASE selector that is a range operation).
- [ ] C4. B8 and B7: what the real compiler refuses and ours takes. Probe each, give the same message.
- [ ] C5. The 15 tutorial message differences (`tests/tutorial/TEXT-OPEN`).
- [ ] C6. B4 rest, A3, A6, A14 (special cases built by likeness): one probe each, then build or refuse by name.
- [ ] C7. Lexer leftovers (`docs/measurements/lexer-2026-10-11.md`, end) and the `docs/ir.md` section 10 checks.
- [ ] C8. The 197 "doubtful point" rows in `docs/spec/`: probe and settle each.
- [ ] C9. `$DATE` on the ND-100.
- [ ] C10. The include-name mapping (`(user)` dropped today); test on the 12 chat sources.

### Phase D - ND-500 back end leftovers - in progress

Exit gate: nothing refused by name that a probe can reach.

- [ ] D1. Parts still refused from the tutorial cards: INPUT into a parameter or component, a row of BYTES as a
      parameter, FOR over a set IN REVERSE, the other inline assembly forms (`OPERATION NOT RECOGNIZED`, `ASM4`),
      records compared as a whole (T8).
- [ ] D2. Packed uses still refused (A2, A18): in a local record, behind a pointer, in an element; a signed FOR
      variable; `++` on one bit; rows of bits in a record (`PKU10`, `PKU11`, `PKA01` - measure first).
- [ ] D3. Measure then build or refuse: a bit component in `MONITOR_CALL`; an array to a STANDARD routine; addresses
      `addr_known` does not name; the 4 "not verified" items of `docs/be-nd500/byte-differences.md` 16.6; a jump over
      32767 bytes (C7); C11; the `abort()` limits in `packed.inc` (C14).
- [ ] D4. Read the real routine that writes a local subroutine entry and fix the comment in `regs.inc` (`val_sub`).
- [ ] D5. Re-check every open A, B and C entry of `BUGS.md` against today's tree; close what is proven.
- [ ] D6. Re-measure the 4 corpus programs once held to places (`CHAT`, `CHATMON`, `CHATUI`, `TESTUI`) after Q1.
- [ ] D7. `nd500-as` C3, C5, C6, C7 - in the pcc-nd500 repository (owner may fix it himself).

### Phase E - ND-100 back end - in progress

Exit gate: `e2e_nd100` green with every measured construct built.

- [ ] E1. D15: arrays of records (`src/be-nd100/emit100_rec.inc`).
- [ ] E2. D15: arrays and BYTES inside a record.
- [ ] E3. D20: NOT, shifts, ABS, `**` on 32-bit values.
- [ ] E4. D20: a 32-bit FOR variable; a WRITE parameter that is an element.
- [ ] E5. D33 to D35.
- [ ] E6. D13 rest: arrays of 32-bit elements and records in a routine.
- [ ] E7. D31: ON OVERFLOW per operator (`docs/be-nd100/handler-patterns.md` 1.8).
- [ ] E8. D2: STANDARD routines (`NS1` to `NS3`), a pointer call through a local or a parameter.
- [ ] E9. D41 rest, D17, D18, D19, D38 edge, D9, D3, D44.
- [ ] E10. Inline assembly (`ILL. REFERENCE(S)`, `CH17`), two-bank code.
- [ ] E11. Chat on the ND-100 beyond one client (needs a second terminal on nd100x).
- [ ] E12. Packing A20, A21 - **blocked on Q3, Q4**. Assembler D5, D6 - **blocked on Q7**.

### Phase F - ndlink - in progress

- [ ] F1. N8, then N1, N2, N5, N6, N7, N10, N11, N12 with hand-made files on the real linker.
- [ ] F2. N18 and A11 leftovers.
- [ ] F3. The `a.out` to NRF converter (so the real linker can link our objects).
- [ ] F4. Build `ndlink` and its tests on Windows and macOS.
- [ ] F5. N14 default - **blocked on Q5**. N19 - **blocked on Q6**.
- [ ] F6. Later: common blocks, debug info, routine vectors, and the ND-100 BRF side.

### Phase G - Tutorial and documents - in progress

- [ ] G1. The 43 tutorial programs without real output: our messages against their `.diag` (part of C5).
- [ ] G2. Thin tutorial chapters: REAL, files, monitor calls, inline assembly, ND-100 differences, uncovered features.
- [ ] G3. Redraw `docs/how-it-builds.md`; refresh `docs/algorithms.md` numbers; comment audit texts
      (`docs/comment-audit-2026-10-12.md` 7 and 8).
- [ ] G4. Publish the tutorial on GitHub Pages - **blocked on Q16**.

### Phase H - Editor and tools - next after A to C

- [ ] H1. Run `planc-lsp` in VS Code; the extension tested, `.vsix`, install steps.
- [ ] H2. Grow the AST (Q17 answered): trivia, ranges, error nodes, round trip test.
- [ ] H3. Parser recovery for the editor, use lists, `planc_root` API.
- [ ] H4. Editor features (references, rename, completion ...), lint rules left, user docs.
- [ ] H5. Debugging - **blocked on Q18**. WebAssembly build.

### Phase I - Chat on three machines - blocked on the XMSG hold

- [ ] I1. Emulated ND-5000 on real SINTRAN: the rest of the client's commands, two clients, runs.
- [ ] I2. XMSG under nd500x (513B, 512B) and the stub monitor calls - **XMSG hold**.
- [ ] I3. A real ND-5000 - **needs a machine**.

### Phase J - Image, harness, repository hygiene - later

- [ ] J1. One command that runs every gate and says NOT RUN by name.
- [ ] J2. A script that makes the private SINTRAN root; move the chat scripts into `tools/`.
- [ ] J3. One set-up page for a new machine.
- [ ] J4. Q9, Q10, Q11 (image); Q16 (which ND files stay).

## Decisions waiting for the owner

| Q | Question | Blocks |
|---|---|---|
| Q3 | Packed ranges the real compiler lays out too narrow (A19): copy the real width, or the width the values need | D2, E12 |
| Q4 | `INTEGER1 ARRAY PACKED` on the ND-100 reads without sign (A20): copy or follow the manual | E12 |
| Q5 | `ndlink` default segment numbers: 2 and 3 (nd500x) or 0 and 1 (real SINTRAN) | F5 |
| Q6 | REF/DRF/LRF with a 1-3 byte field (N19): manual or ND Linker B01 | F5 |
| Q7 | Review, commit, install the fixed `nd100-as` | E12 |
| Q8 | The word of `banc` (table says = `band`, manual 177000B) | - |
| Q9-Q11 | The image: START-SWAPPER, `PLANC-100-B-I01:PROG`, where the domains sit | J4 |
| Q12 | Inline assembly on the host: refuse for good, or a small ND-500 interpreter | A9 |
| Q13 | `docs/frontend-design.md` promises a full tree and `planc_root`: change the page or build | H3 |
| Q14 | Host value of `$TARGET-MACHINE`; option name for checked arithmetic | A |
| Q15 | `ndlink`'s own choices (own NRF reader, VERSION B / REVISION 1, LINKLOCK 0, sparse layout) | F |
| Q16 | Which Norsk Data files may stay in the repository | G4, J4 |
| Q18 | How debugging reaches the machines (emulator DAP directly or an adapter of ours) | H5 |
| Q19, Q20 | Host monitor-call handlers; who starts `ndxmsgd` | XMSG hold |

Answered (kept for reference): Q1 and Q2 - copy the real compiler (2026-10-13); Q17 - grow the AST; Q-NPL - NPL in this
repository, MAC text first; Q21 - the host prints 300 too (2026-10-14); C16 - closed, the owner may fix `nd500-as`.

## Rules for this repository

- No machine-specific paths in any file. Sibling repositories are named, not located.
- A failing test names a real defect or goes into `BUGS.md`. No tolerated-failure counts.
- COPY THE REAL COMPILER (owner, 2026-10-13): proved by a probe on it; the difference with the manual written down; a
  unit case for ours and the probe's real object and output for the oracle. Not sure: refused by name with a `BUGS.md`
  entry. Every oddity of the real compiler goes into `docs/real-compiler-faults.md`.
- One card at a time (rules in `docs/task-queue.md`).
