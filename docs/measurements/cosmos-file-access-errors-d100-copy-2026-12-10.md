# COSMOS file access: what SINTRAN prints for an unknown system, a wrong password and no access (2026-12-10)

Item 5 of `docs/cosmos-coverage.md` (RF2, RF22); sintranx PLAN G8.

## Where it was measured, and why not on lane 2

- The lane-2 pack (`~/repos/nd100x/ND5000.IMG`, SINTRAN III VSX/500 L) has the file-access segment 22
  (S3RFAC) empty on disk (4 non-zero bytes in its 50 pages). Every remote name there answers
  `FILE-ACCESS REENTRANT SEGMENTS NOT LOADED` (docs/measurements/cosmos-user-commands-lane2-2026-12-09.md).
- `SMD0.IMG` (nd100x repository, SINTRAN L, ID 102) has segment 22 filled on disk, and a private copy of it was
  booted on nd100x. It still answered `FILE-ACCESS REENTRANT SEGMENTS NOT LOADED`, also after running the pack's
  own `(COSMOS-BASIC)COS-FAU-VSX-E03:MODE` (ABORT RTRFA, SCHEDULE 503B, RT-LOADER READ-BINARY
  `COS-FAU-VSX-E:BPUN 22`, SEGMENT-WRITE-PROTECT 22; all steps went through without an error).
  What SINTRAN tests before it prints that text is not known (the resident FILUS entry, 020274B, was not read).
  On this pack XROUT was PASSIVE: XMSG and the COSMOS start-up were not run at boot.
- Measured instead on a **private copy of the D100 machine** (RetroCore, SINTRAN III VSX/500 **K**,
  `BIGDISK0-K-100.IMG`, port block 20300 per D100-QUEUE.md, Ethernet line commented out). Its boot starts XMSG and
  COSMOS, and its segment 22 holds the same bytes as SMD0.IMG's (same MD5 over 44 pages). So this is SINTRAN K,
  not lane 2's L; a difference between K and L for these texts is not measured.
- One machine only: the remote system named is D100 itself (system 100). Logged in as SYSTEM on the console
  terminal (TCP 20311). No real ND hardware. The copy was stopped by its PID and deleted.

## Bytes (console, exactly as received; the echo is the first part of each line)

| Typed | Case | Bytes after the echoed command | Text |
|---|---|---|---|
| `LIST-FILES NOSUCH(SYSTEM).,,` | unknown system | `0d 0a 0d 0a` `UNKNOWN REMOTE SYSTEM NAME` `0d 0a 40` | `UNKNOWN REMOTE SYSTEM NAME` |
| `LIST-FILES D100(SYSTEM(WRONGPW)).,,` | wrong password | `0d 0a 0d 0a` `WRONG PASSWORD` `0d 0a 40` | `WRONG PASSWORD` |
| `LIST-FILES D100(NOSUCHUSER).,,` | unknown user | `0d 0a 0d 0a` `NO SUCH USER NAME IN MAIN DIRECTORY` `0d 0a 40` | |
| `COPY-FILE "G8TEST:SYMB",D100(OLAV).(SYSTEM)SINTRAN:DATA` | no access (remote user OLAV reads a SYSTEM file) | `0d 0a 0d 0a 22` `(SYSTEM)SINTRAN:DATA` `22 0d 0a` `NOT READ ACCESS` `0d 0a 40` | the remote file name in quotes, then `NOT READ ACCESS` |
| `COPY-FILE "G8TEST:SYMB",D100(OLAV).(SYSTEM)MAILBOX:DATA` | no access | the same with `(SYSTEM)MAILBOX:DATA` | |
| `LIST-FILES D100(SYSTEM).,,` | empty name | `0d 0a 0d 0a 40` | nothing listed |
| `LIST-FILES D100(SECRET).,,` | user with a password, none given, empty name | `0d 0a 0d 0a 40` | nothing, no password asked |
| `LIST-FILES D100(OLAV).(SYSTEM)SINTRAN:DATA,,` | | `0d 0a 40` | nothing listed |
| `LIST-FILES D100(SYSTEM).SIN,,` | a listing that works | `0d 0a` `FILE 0 : D100.(PACK-ONE:SYSTEM)SINTRAN:DATA;1` `0d 0a 40` | |

Every text line is upper case, ends CR LF, and the `@` prompt follows with no further CR LF. The error texts
start after one empty line (CR LF CR LF after the echo); the listing line follows the echo directly.

Not measured: SECRET with a wrong password on a non-empty name; the same cases on SINTRAN L with the segments
working; what FILUS checks for `FILE-ACCESS REENTRANT SEGMENTS NOT LOADED`.
