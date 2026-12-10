# What real SINTRAN does when an initial command fails (lane 2, 2026-12-10)

For sintranx PLAN D3 (BUGS S41 item 1: sintranx goes on with the next initial command after one it
cannot carry out; that was its own choice, not a copy of SINTRAN). Measured by Claude for the owner on
lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of the nd100x
repository's `ND5000.IMG`; no real ND hardware. Driven with `tools/image/lane2-lib.sh` and
`nd-session.sh` (boot, SYSTEM log-in, START-SWAPPER, LOGOUT, SYSTEM log-in), two boots of the same pack
copy after changing its initial commands.

## How the list was changed

As SYSTEM at `@`: `INITIAL-COMMAND ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0` (replaces the whole list with
that one line, prints an empty line), then `NEXT-INITIAL-COMMAND` once per further line.
`NEXT-INITIAL-COMMAND` typed alone asks `COMMAND: ` and appends what is typed (the form used
here; the command on the same line as NEXT-INITIAL-COMMAND was not measured: the tries of it were
spoiled by the driving script's quoting). The list
written this way was still there after a reboot (LIST-INITIAL-COMMANDS after boot 1 printed it
unchanged).

## Results

- **SINTRAN goes on with the next initial command after every failure measured**: an unknown name, a
  known command with an illegal parameter, and an ENTER-DIRECTORY that fails. In both boots the lines
  after the failures ran: `BATCH` printed `BATCH NUMBER =      1` and WHO-IS-ON after the log-in listed
  `670  SYSTEM`; in boot 1 the `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1` job also ran
  (the XROUT line `XMSG version M00 (88.03.25) started` came; the 2026-12-09 page
  `batch-and-initial-commands-lane2-2026-12-09.md` shows that job runs START-XMSG) and GET-ERROR-DEVICE gave
  `ERROR DEVICE:      1`.
- Each failing command prints its ordinary error text and nothing more: no command number, no echo of the
  command line, no "initial command" heading. The texts come out at the very start of the console,
  before the date line and `SINTRAN III - VSX/500 L`.
- Compared with the same command typed at `@` (same session, before boot 2), the text at boot is the
  interactive text without the echo of the command and without its last CR LF where the interactive
  form has an empty line before `@`:

| Command | Typed at `@` (after the echo's CR LF) | At boot |
|---|---|---|
| `XYZZY-NONE` | `"XYZZY-NONE"` CR LF `NO SUCH FILE NAME` CR LF CR LF `@` | `"XYZZY-NONE"` CR LF `NO SUCH FILE NAME` CR LF |
| `RT XYZ` | CR LF `ILLEGAL PARAMETER` CR LF CR LF `@` | CR LF `ILLEGAL PARAMETER` CR LF |
| `ENTER-DIRECTORY NOPACK DISC-75MB-1 0` | CR LF `UNIT OCCUPIED` CR LF `@` | CR LF `UNIT OCCUPIED` CR LF |
| `SET-ERROR-DEVICE 1` (succeeds) | CR LF `@` (the 2026-12-09 page: "prints an empty line") | nothing |
| `BATCH` (succeeds) | CR LF `BATCH NUMBER =      1` CR LF `@` | CR LF `BATCH NUMBER =      1` CR LF |

  The unknown name is looked up as a file (`NO SUCH FILE NAME`), the same as at `@`.
- Not measured: the FIRST line failing (INITIAL-COMMAND's own line, an ENTER-DIRECTORY of the system pack
  that fails); a failing line that asks a question; a failing APPEND-BATCH.

## Boot 1, the list and the raw console bytes

List (LIST-INITIAL-COMMANDS, before and after the boot):

```
ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0
XYZZY-NONE
SET-ERROR-DEVICE 1
RT XYZ
BATCH
APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1
```

The first bytes of the console after the emulator started (Python repr of `session.log`):

```
b'"XYZZY-NONE"\r\nNO SUCH FILE NAME\r\n\r\nILLEGAL PARAMETER\r\n\r\nBATCH NUMBER =      1\r\n1988.12.16 09:34:03 \x07** XROUT: XMSG version M00 (88.03.25) started **\r\n\r\n 09.34.06     16 DECEMBER   1988\r\n SINTRAN III - VSX/500 L\r\n'
```

## Boot 2, the list and the raw console bytes

```
ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0
RT XYZ
XYZZY-NONE
ENTER-DIRECTORY NOPACK DISC-75MB-1 0
BATCH
```

```
b'\r\nILLEGAL PARAMETER\r\n"XYZZY-NONE"\r\nNO SUCH FILE NAME\r\n\r\nUNIT OCCUPIED\r\n\r\nBATCH NUMBER =      1\r\n 09.34.06     '
```

The same three failing commands typed at `@` in the session before boot 2:

```
b'ENTER-DIRECTORY NOPACK DISC-75MB-1 0\r\n\r\nUNIT OCCUPIED\r\n@RT XYZ\r\n\r\nILLEGAL PARAMETER\r\n\r\n@XYZZY-NONE\r\n"XYZZY-NONE"\r\nNO SUCH FILE NAME\r\n\r\n@'
```

After boot 2, WHO-IS-ON:

```
===>      1  SYSTEM
        670  SYSTEM
```
