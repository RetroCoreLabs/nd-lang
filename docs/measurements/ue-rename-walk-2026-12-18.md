# UE-RENAME-A01 and UEER-RENAME-D00: no wait, a silent 215B walk (2026-12-18)

Test-system round 28 (sintranx fe524fb, ndmonlib c866050) has both as "prints nothing", ended by the runner's
USER BREAK (44575B and 42763B). Their MON logs (`~/ts28-work/mon-logs/g5897-07`, `g5898-07`):

- 34B, 143B, 214B GetUserName (SYSTEM), 250B GetDefaultDir, then only 215B GetObjectEntry, T 0 (SYSTEM), X 0, 1, 2, ...
  (2235 calls for UE-RENAME-A01, 2076 for UEER-RENAME-D00) in about 5 seconds;
- every index past SYSTEM's files answers 247B (a free entry in a given block) or 305B (past SYSTEM's 4 object
  blocks, X 2000B and up); the program goes on to the next index after each of them;
- the last call in each log is 215B of X 4272B (4033B) answered 305B. No call waits; nothing is printed.

The runner takes 2.5 seconds without output as the end of a program and then types ESC, so it broke both off in
the middle of the walk. They do not wait anywhere.

Lane 2 (`tools/image/lane2-commands/RNM1.cmds`, both programs put on the pack from the test-system root, run as
SYSTEM): each printed nothing and came back to `@` by itself within the wait. So "prints nothing" is the right
answer for both. How many indexes the walk covers on lane 2, and whether the sintranx walk ends by itself (and how
long it takes), is NOT VALIDATED: lane 2 keeps no MON log, and the runner breaks the sintranx run first.
