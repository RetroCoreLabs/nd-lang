# Our own real programs through both compilers (2026-12-14)

The yardstick is our own real programs: the chat client and server (ndchat repository, `src/planc`,
commit e71aed6, its includes from `src/include`), and the 212 programs of the tutorial MANIFEST
(`tests/tutorial`). Each was compiled by our `planc` (fresh Debug build of the working tree) for the
ND-500 and the ND-100, and the chat sources also by the real PLANC-500 G (`tools/oracle/planc500-oracle.sh`,
includes put in the user folder with `ORACLE_PUT`) and the real PLANC-100 F (`tools/oracle/planc100-oracle.sh
--batch`, `ORACLE_INCLUDE`, `ORACLE_NO_RUN=1`). Only the compile is judged: each chat source is one module of a
program of several, so a link of one alone has undefined names on both real tool chains.

"Equal" for the ND-500 is the method of `tests/bytes/bytes_nd500.c` (program bytes, data bytes, start address
and exported names, address fields by what they point at), run on the 12 current sources with the new real
objects as goldens. The ND-100 objects were compared afterwards the same day, by the rule of the BRF level of `e2e_nd100`: the unit as a loaded image, every word with its kind (plain, relative, address of a named symbol) and every entry with its address (`tools/oracle/nd100-diff/imgcmp.py`, `brfdump` of a fresh Debug build). Real objects: PLANC-100 F through `tools/oracle/planc100-oracle.sh --batch`, `ORACLE_NO_RUN=1`, `ORACLE_INCLUDE` a folder with ndchat's `src/include` files and the ND-100 `src/include/100/VTKEY.DEFS`, ndchat commit e71aed6; 11 of the 12 went from the shell lane to SINTRAN because the pack's SYSTEM holds files of those names. 0 diagnostics on all 12. Ours: `planc --target 100` with the same include folder, `nd100-as -u`, `aout2brf`. All 12 are the same image. The load of each alone failed on undefined names on the real side, as expected for one module of several.

## Before this round the real runs on these sources were wrong

`planc500-oracle.sh` and `planc100-oracle.sh` deleted every byte with bit 7 set from a source or an include
file before putting it on the machine (`tr -d '\200-\377'`), where the bit should have been cleared. ndchat's
`XMP-B02:DEFS` carries the parity bit on most characters, so the real compilers saw a gutted include: the first
run gave 492 messages on CHAT, 341 on CHATSV, 109 on CHATMON, all from lines of the include. Fixed in all six
places (planc500-oracle.sh source, `ORACLE_PUT`, `ORACLE_FIRST`; planc100-oracle.sh source, `ORACLE_PUT`,
`$INCLUDE` files): the bit is cleared, as `plain()` in planc100-oracle.sh already did. **Any real-compiler run
made before this fix on a file that had bytes with bit 7 set was made on gutted input.** Six saved probes with
pure 7-bit text were run again after the fix (be/BE02, lex/LEX17, be/IN05, dcl/FB03, pre/ASZ02, exp/QF13): the
messages are the saved `.diag`, line for line.

## The table

| Program | Lines | PLANC-500 G | PLANC-100 F | Ours, ND-500 | Ours, ND-100 | ND-500 code equal? | ND-100 code equal? |
|---|---|---|---|---|---|---|---|
| Chat client (CHAT) | 7015 | 0 messages | 0 messages | 0 messages | 0 messages | equal | equal |
| Chat server (CHATSV) | 7871 | 0 | 0 | 0 | 0 | equal | equal |
| Chat monitor (CHATMON) | 1315 | 0 | 0 | 0 | 0 | equal | equal |
| Chat screen part (CHATUI) | 1152 | 0 | 0 | 0 | 0 | equal | equal |
| Chat arrivals (CHATARR) | 1073 | 0 | 0 | 0 | 0 | equal | equal |
| Chat test program (CHATTST) | 869 | 0 | 0 | 0 | 0 | equal | equal |
| Chat message kinds (CHATLIB) | 776 | 0 | 0 | 0 | 0 | equal | equal |
| Chat VT test (CHATVT) | 340 | 0 | 0 | 0 | 0 | equal | equal |
| Chat key test (CHATKT) | 287 | 0 | 0 | 0 | 0 | equal | equal |
| Chat XMSG layer (CHATXMS) | 212 | 0 | 0 | 0 | 0 | equal (differed at line 66 before the B30 fix, below) | equal |
| Keyboard probe (KEYPROB) | 193 | 0 | 0 | 0 | 0 | equal | equal |
| Chat client test (CHATCTST) | 192 | 0 | 0 | 0 | 0 | equal | equal |
| **Chat, all 12** | **21,295** | 12 clean | 12 clean | 12 clean | 12 clean | **12 of 12 equal** | **12 of 12 equal** |
| Tutorial, real G clean | 3541 in 174 programs | clean | - | 174 compile | 111 compile, **63 refused** (1372 lines) | not measured | not measured |
| Tutorial, real G has an error | 491 in 38 programs | error | - | 37 refused, 1 accepted (T1604: the names file was given to ours, the real run had none) | - | - | - |

PLANC-100 F printed `(PARITY ERRORS)` on the summary line of CHAT, CHATUI and KEYPROB (0 diagnostics); the
cause was not looked at. The tutorial programs were written for PLANC-500 G; PLANC-100 F results exist only for
the 15 programs of `tests/tutorial/ND100`, so the 63 ND-100 refusals are held against G's result, not F's. Some
of them are not ND-100 programs at all (8 are ND-500 inline assembly, 2 use `USING`). The largest groups of
the 63: "this kind of start value" (12), ND-500 inline assembly (8), more than one module in a source (5).

Total to reach: 21,295 chat lines equal on the ND-500 (reached after the B30 fix), the same
on the ND-100 (reached: 12 of 12 equal), and 1372 tutorial lines on the ND-100.

## The one ND-500 difference: CHATXMS line 66

```
xmpfwri(0, 0, xrAddrOf(buf) FORCE XMUSERADDRESS, 0, length, wLen) =: st
```

Real PLANC-500 G (`CHATXMS.LIST`, line 726 of the listing): the two zero parameters are stored first
(`W STZ R.24B`, `W STZ R.30B`), then FREES is moved up over them (`W ADD2 B.10B,34B`; `R := B.10B`), the
descriptor of `buf` is moved (`BY BMOVE B.34B,R.24B,14B`), `CALL XRADDROF`, `IF K RET`, FREES moved back
(`W ADD2 B.10B,-34B`), and the result stored in its slot (`W1 =: R.34B`). Ours makes the inner call first, in
front of the whole parameter block (`BY BMOVE`, `CALL`, `IF K RET`, then `W STZ R.14`...). The same form is
on lines 116, 119 and 171 of the file.

FIXED the same day (BUGS.md B30): the cause was not `wrap_expr` but `call_start` in
`src/planc/be-nd500/regs.inc`, which sent the value out in front of the block whenever the call had a WRITE
parameter anywhere (`xmpfwri`'s last parameter is `INTEGER WRITE`). Probe `tests/oracle/be/FW01` holds the form.
After the fix the 12 sources were compiled again by real PLANC-500 G and all 12 ND-500 objects are equal.

## The ND-100 group "this kind of start value" (12 tutorial programs)

Our `planc --target 100` (fresh Debug build) refused these 12 at their start value. Each was then compiled,
loaded and run by the real PLANC-100 F (`tools/oracle/planc100-oracle.sh --batch`, shell lane, 0 to SINTRAN):

| Program | The refused line | PLANC-100 F | Ours, ND-100, after this round |
|---|---|---|---|
| ch08/T0802 | 4: `INTEGER ARRAY ARRAY : k(1:2,1:3) := ((1,2,3),(4,5,6))` | 0 diagnostics, runs | compiles, object equal to F's |
| ch08/T0810 | 3: `BYTES ARRAY : town(1:3,1:6) := ('Oslo  ','Bergen','Tromso')` | 0 diagnostics, runs | start value built; refused at line 8, `town(i)` as a text (a row of a BYTES array, not this group) |
| ch09/T0902 | 12: `book : b1 := ('PLANC manual', (1986, 5, 17), 310)` | 0 diagnostics, runs | still refused: the record layout differs (below) |
| ch09/T0909 | 6: `pair ARRAY : pt(1:2) := ((1, 2), (3, 4))` | 0 diagnostics, runs | compiles, object equal to F's |
| ch13/T1301 | 5: `days : work := (mon:fri), free := (sat, sun), mine` | 0 diagnostics, runs | still refused: sets |
| ch13/T1302 | 5: `days : early := (mon, tue, wed), middle := (wed, thu), week := (mon:sun), mine` | 0 diagnostics, runs | still refused: sets |
| ch13/T1306 | 5: `days : free := (wed, sat, sun)` | 0 diagnostics, runs | still refused: sets |
| ch13/T1307 | 7: `days : free := (sat, sun)` | 0 diagnostics, runs | still refused: sets |
| ch13/T1308 | 5: `days : free := (sat, sun)` | 0 diagnostics, runs | still refused: sets |
| ch13/T1309 | 5: `days : free := (sat, sun)` | 0 diagnostics, runs | still refused: sets |
| ch13/T1310 | 5: `days : early := (mon, tue, wed), middle := (wed, thu), either` | 0 diagnostics, runs | still refused: sets |
| ch13/T1311 | 5: `days : early := (mon, tue, wed), middle := (wed, thu)` | 0 diagnostics, runs | still refused: sets |

F accepts all 12, so all 12 are gaps of ours.

**Built** (`init_nested` in `src/planc/fe/lower.c`, now also for the ND-100 layout): an array of arrays, an
array of records of whole-word components, and rows of BYTES behind the unused byte in front of a BYTES with an
odd lowest index. New probes in `tests/oracle100`, their objects, programs, `.diag` and `.out` from F: SVA (the
T0802 form), SVB (T0909), SVD (T0810's start value: F's data words are 000117B 071554B 067440B 020102B 062562B
063545B 067124B 071157B 066563B 067400B - one unused byte, then the 18 characters with no gap). All three are
in the `must` list of `e2e_nd100`; unit case `be_nd100.start_values_nested`.

**Sets (8 programs).** The ND-100 size of a set is one word for 7 members (`layout.inc`, measured; F's data
word for T1306's `(wed, sat, sun)` is 023000B, member n is bit 15-n), but `set_shape` in `lower.c` gives the
ND-500 size (4 bytes), so the start value is refused; and `layout.inc` says every set operation is still
refused on the ND-100. Building the start value alone would only move the refusal to the next line of each
program; ND-100 sets as a whole are the work, not done in this round.

**The record of T0902 (probe SVC).** F's data words for `b1` are 000120B ... 066000B 003702B 000005B 000021B
000466B: the unused byte in front of the title, the INTEGER2 1986 at byte 14, each INTEGER1 in a word of its
own, 310 at byte 20. Our ND-100 record layout puts the INTEGER2 at byte 13. That is a fault of the record
layout, not of the start value: a record component that is not a whole word at a word, or that is an array,
stays refused on the ND-100 (BUGS.md T5).
