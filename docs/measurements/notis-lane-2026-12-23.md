# NOTIS lane (lane 6), 2026-12-23

The NOTIS programs of user NOTIS, run one at a time on lane 2 and on sintranx with the same input, up to their
first difference.

**How it was run.**
- Lane 2: `tools/image/lane2-commands.sh` on a copy of `~/nd-planc-image/ND-PLANC.IMG`, with the program put on the
  work user and `ND100X_GUEST_MON_TRACE=1`. The trace shows the registers going in only.
- sintranx: a copy of the `~/m2-sxpin/sintranx` binary built 2026-12-23 10:29, on a private copy of
  `~/sintranx-test/root`, headless, `--mon-log 5`, MCP port 5941, run as `(NOTIS)NAME`.
- Both sides: `SET-TERMINAL-TYPE ,93` first. Then the program, then `53`, `HELP`, ESCAPE, unless the row says otherwise.
- The runs are in WSL `~/notis-lane/`: lane 2 in `l2/<run>`, the sintranx MON logs and screen in `logs-<run>`, and
  both screens in `<run>.res`.
- "SAME" means the visible text is the same line for line (ESC codes taken out), and the program's calls match in
  order where they were compared.

Programs the application lane already did are not repeated here: NOTIS-CALC, BG-UI0, NOTIS-ID-B06N, NOTIS-BG-SW-B02,
IR-SPADOK-SW-G03, IR-UPDATE-SW-G03, WP-MAIN-N09 and TF-LIB-COMPRESS.

| Program | Run | Result | Sent to |
|---|---|---|---|
| DS-SUBSTITUTE | n1 | SAME. The calls are 34B, 143B, 1B, then it waits for input. ESCAPE: `USER BREAK AT 24562B` on both. 143B's T output differs only by the terminal number (44B on sintranx, 1 on lane 2) | - |
| ID-SERVICE-B03 | n2, n2b, n2c | SAME once the set-up matches (n2c: run as NOTIS, with `(NOTIS)NOTIS-ID-B:INIT` and `(SYSTEM)UE-ERMSG-SW-C09:ERR` put on lane 2). Before that, the set-up was the first difference: n2 failed at 220B DirectOpen of `(NOTIS)NOTIS-ID-B:INIT`, because the lane-2 pack has no user NOTIS; n2b failed at 50B OpenFile of the short name `UE-ERMSG-SW-C:ERR`, which sintranx opens as UE-ERMSG-SW-C09 in SYSTEM (call #246) | set-up |
| ID-SETLNG-1-B03 | n3 | SAME (`Binary file (:D100):`, `:PROG file name`, then NO SUCH FILE NAME for HELP) | - |
| ID-TSSERVER-B03 | n4 | SAME: `NO ROUTINEERROR HANDLER, ERRETURN=000123B`. After the program has ended, the ESCAPE at the HELP command's `COMMAND:` prompt prints one more `@` on lane 2. That is not NOTIS and was not looked into | - |
| ID-USSERVER-B03 | n5 | SAME as ID-TSSERVER (the same extra `@` after the end) | - |
| BG-RAST-C04 | n6 | SAME: back at `@` at once | - |
| DS-SERVICE-D04 | n7 | Parts from lane 2 at MON 200B, a receive with T=040015B, call #25. sintranx answers at once (out A=020372B D=161610B T=000002B X=000142B); lane 2 waits while other programs make XMSG calls. Earlier in-words from 200B outputs also differ (#22 A 161610/161616, #24 X 1/11); lane 2's outputs are NOT VALIDATED. On screen, lane 2 prints `Missing mandatory parameter` and sintranx does not. The same place as BG-UI0 (round 52), behind the XMSG hold | coordinator (XMSG hold; MON lane high said XMSG 200B is not theirs) |
| DS-SUPPORT-D04 | n8 | SAME, including `EXIT  NOTIS-DS Support` at ESCAPE | - |
| IR-SERO-SW-G03, IR-EDIT-SW-G03, WP-SPOL-N09 | n9, n10, n14 | SAME: silent on both, the 34B/33B/27B/323B loop from P=13B, with the same in-registers. Already known (M129) | - |
| DS-SEG1-D04, DS-SEG2-D04 | n15, n16 | The same loop with the same in-registers, silent on both. Only the ESCAPE break address differs: DS-SEG1 `USER BREAK AT 23B` on lane 2, `21B` on sintranx; DS-SEG2 `304B` on lane 2, `23B` on sintranx. That is the open item M129 (ESCAPE answers in this loop) | M129, already with MON lane low / high |
| IR-SERVICE-SW-G3 | n11 | SAME: the Swedish function menu and its answers | - |
| BG-PR0-EN-C04, DRAW0-B04 | n12, n13 | Not compared. Lane 2 answers NO SUCH SEGMENT NAME, because its pack does not have the NOTIS segments loaded; sintranx starts them (BG-PR0 sends TDV codes and goes back to `@`; DRAW0 draws its menu). A fair run needs the segments loaded on lane 2 (recipe 21) | set-up |

**Open:**
- NOTIS-BG-SW-B02 must be run again for MON lane low's 50B fix (ndmonlib c5fb68e, committed 11:07). The
  `~/m2-sxpin` binary used here is from 10:29 and does not have it. The rerun waits for a new build there.
  The input is `APPBG`, an empty line, ESC, ESC, `LIST-FILES APPBG,TERMINAL`; the expected result is ILLEGAL
  CHARACTER IN PARAMETER (not yet run).
- NOTIS-DS-SW-D04 and the other programs that need the UE login are out of scope until the UE install runs on sintranx.
