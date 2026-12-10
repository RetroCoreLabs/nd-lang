# ndchat's chat programs, current sources

Copied, not edited, from the ndchat repository at commit
1f7d9ff35c290d02eeb7424edc49a13508558343 (its working tree had no changes):

- `CHAT.PLNC`, `CHATARR.PLNC`, `CHATLIB.PLNC`, `CHATUI.PLNC`, `KEYPROB.PLNC` - from `src/planc/`
- `include/XMP-B02.DEFS`, `include/XMP-B02.IMPT`, `include/SCREEN.SYMB`, `include/MON-CALL-NAMES.DATA` -
  from `src/include/` (byte for byte the same as the files in `tests/corpus/include`)
- `include/VTKEY.DEFS` - from `src/include/100/` (the ND-100 copy)

`tests/corpus/ndinsight` holds older copies of CHAT, CHATUI and the others; they are left as they are.

The real PLANC-100 F objects of these files are in `tests/nd100-golden/ndchat`, made with
`tools/oracle/planc100-oracle.sh --batch` (`ORACLE_INCLUDE` set to `include/` here, `ORACLE_NO_RUN=1`):
0 diagnostics for all five. The pack already held `XMP-B02:DEFS`, `XMP-B02:IMPT` and `SCREEN:SYMB` under
SYSTEM and the compiler used those; with the parity bits and CR taken away they are the same text as the
copies here. `VTKEY:DEFS` was put on the pack from `include/VTKEY.DEFS`.

The test `e2e_nd100` (list `ndchat_object`) compiles each file with our compiler and fails if the object
is not the real one (BUGS.md nd100 D52).

For the ND-500: `include/500/VTKEY.DEFS` is ndchat's `src/include/500/VTKEY.DEFS` at the same commit, copied
byte for byte. The real PLANC-500 G objects and listings of the five are in `tests/bytes/golden/ndchat`, made with
`tools/oracle/planc500-oracle.sh` (0 diagnostics for all five; the include files put in the user folder, the
ND-500 `VTKEY:DEFS` in place of the ND-100 one). The test `bytes_nd500` compiles each file with our compiler
(`-I include/500`, then `-I include`) and fails if the object is not the real one (BUGS.md nd100 D52).
