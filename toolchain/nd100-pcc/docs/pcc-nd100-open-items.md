# Open items recorded in this repository (as of 2026-09-18)

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


None of these has a tracker entry; each is quoted from the document that
recorded it. "Last evidence" is the newest commit or document that mentions
the item. Nothing here was re-run for this list.

| # | Item | Recorded in | Last evidence | Status |
|---|------|-------------|---------------|--------|
| 1 | Char-aligned struct copy whose source sits at a non-zero byte offset (by-value parameter, pointer member, function return, local member at odd offset) miscompiles; local char-aligned structs are laid out at word-aligned slots while `&`-based access uses true byte offsets | `old/pcc-bug-charstruct-copy-byte-offset-src-regression.md` | 2026-06-26 (`97f7479`); no later commit touches it | OPEN |
| 2 | Signed `char` dereference template emits an invalid instruction (`bskp zro 070 <reg>`); unreachable under `-xuchar` | `old/pcc-bug-121-char-truncate.md` lines 74-77 | 2026-06-12 | OPEN |
| 3 | Struct array element copy with a computed index (`d[j+1] = d[j]`) | `git:pcc-bug-120-loop-index-hoist-message.md` section 3 | 2026-06-12 | OPEN (reported "logged") |
| 4 | Taking the address of an odd-offset nested char struct and using it as a word pointer is unrepresentable | `git:pcc-bug-126-nested-char-struct-odd-offset-message.md` | 2026-06-26 | limitation |
| 5 | `unsigned long %` is rewritten to a call of `ulmod` (`arch/nd100/local.c:945-957`); no `ulmod` exists in `lib/nd100/`; `unsigned long /` uses the signed `__ldiv` | source | 2026-09-18 inspection | unknown who provides it |
| 6 | `long long` has no templates (`SZLONGLONG 64` defined, `TLONGLONG` absent from `table.c`) | source | -- | limitation |
| 7 | Constant-index store into a local `char` array expands to a run of `rdcr dt; rinc dx` pairs (16 pairs in `tests/nd100/85_char_ptr_arg.expected`) | `.expected` file | -- | code quality |
| 8 | Kernel qsort crash of 2026-06-06 answered "not a PCC regression"; the requested `qsort.c` never arrived in this repository | `old/pcc-bug-115-register-char-spill-message.md` | 2026-06-06 | unresolved on the compiler side |
| 9 | cc2 improvement plan (std/ldd forwarding, copy chains, non-adjacent forwarding) | `old/pcc-optimize-plan.md` | not started | plan |
| 10 | Whether direct self-recursion with NNN > 127 is covered by a test after the static spill (which refused it) was replaced by the re-entrant mechanism | `06043b5`, `0d538ab` | -- | unverified |
| 11 | Port-side open reports as of `$BSD211_DIR/tools/PCC-BUG-STATUS.md` (audited 2026-05-13): COLORMAP in `tbl/t5.c`, `getdiskbyname()` "op U*", nested-scope slot reuse, register struct pointer loop | external | 2026-05-13 | unknown |

## Verification matrix for item 1 (from the June 2026 handoff)

Build a tiny `.c` per row; all should exit 0 when the item is fixed.
Rows marked FAIL failed on 2026-06-26 at commit `97f7479`.

| Case | Shape | 2026-06-26 |
|------|-------|------------|
| direct member access `G.ch.e = 7; return G.ch.e` | -- | PASS |
| global to global copy `G.ch = GD` (dst offset 7, src offset 0) | NAME source at offset 0 | PASS |
| copy through pointer from global `tp->t_chars = ttydefaults` | kernel shape | PASS |
| local nested struct copy `m.ch = GD; m.ch.e` | local destination | PASS |
| by-value parameter `sum4(x) { y = x; }` | source at non-zero byte offset | FAIL (46, want 179) |
| pointer-member source `y = p->ch` | source at non-zero byte offset | FAIL |
| function-return source `y = mk()` | source at non-zero byte offset | FAIL |
| local member written then read via pointer `L.ch = GD; getp(&L)` | layout mismatch | FAIL |

What was tried and reverted: extending the #127 byte loop to local
destinations (the loop counter's temporary was allocated over the
destination slot: hangs and corruption); giving char-aligned AUTO/PARAM
structs a word-offset address in the NAME handler of `clocal()` (did not fix
by-value, risked member access). Recommended directions: lay out char-aligned
struct locals at true byte offsets with byte addressing, or byte-copy local
destinations while pinning the destination's stack slot. Source:
`old/HANDOFF-charstruct-copy.md` sections 2 and 5.
