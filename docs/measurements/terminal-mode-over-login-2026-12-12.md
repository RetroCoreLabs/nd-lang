# The terminal mode over a log-out and a new log-in (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack, user SYSTEM on
the telnet terminal 39 (logical device 47B), `lane2-commands.sh` with `LANE2_TELNET_PORT=auto` and
`tools/image/lane2-commands/TML.cmds`. The probe is GTMOB (`tools/image/nd100-probes/GTMOB.MAC`, built by a
`lane2-nd100.sh` run on the same pack; see `get-terminal-mode-other-terminal-2026-12-12.md` for its output form:
T, N or S, A after the call, T after the call, all octal).

Why: ndmonlib BUGS M122 and sintranx PLAN C9. `mon_login.c` cleared mode bits 0-3 at every log-in, following
the manual (@TERMINAL-MODE, ND-60.128.5 page 299: "all parameters are set to NO"), while GTM2 showed 10B right
after a log-in.

## Result (terminal 39, the T 1 line of each PGTMOB run)

| Step | Mode |
|---|---|
| first log-in after the boot | 10B |
| after `TERMINAL-MODE,Y,Y,Y,Y` | 17B |
| LOGOUT, new log-in | **13B** |
| after `TERMINAL-MODE,N,N,N,N` | 10B |
| LOGOUT, new log-in | 10B |

T 47B gave the same as T 1 in every run; T 50B and 0 gave 33B at P+1.

- The mode stays with the terminal over a log-out and a new log-in, except bit 2 (4B, stop on a full page),
  which the log-in clears. The manual's "all parameters are set to NO" does not hold on this system.
- Bit 3 (10B) stayed set after `TERMINAL-MODE,N,N,N,N`. Which parameter of TERMINAL-MODE, if any, clears it is
  not measured.

## Not yet explained

- The carve has no folder for 52B (worker MTERM 046535B) or 306B (worker GTMOD 046716B) (NDInsight
  `tools/sintran-segment-carver/versions/L-VSX-500/re/MON-CALL-INDEX.md`), and the log-in code that clears bit
  2 has not been found in the carve. ndmonlib follows this measurement until it is carved (ndmonlib BUGS M124).
