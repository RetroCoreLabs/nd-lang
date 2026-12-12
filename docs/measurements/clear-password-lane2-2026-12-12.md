# How SYSTEM resets another user's password (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack.
`lane2-commands.sh` with `ND_WORK_USER=SYSTEM` (terminal 1) and `LANE2_TELNET_PORT=auto` (the telnet terminal 39),
commands file `tools/image/lane2-commands/PWD1.cmds`. The new user PWU1 was made for the run and deleted at its end.

Why: the sintranx desktop lane (PLAN J3) builds a "reset password" button in the Users window.

## Result

There is no command that sets another user's password. SYSTEM can only **clear** it, with `CLEAR-PASSWORD`; the user
then logs in with an empty password and sets a new one with `CHANGE-PASSWORD`. The old password is not asked by
`CLEAR-PASSWORD`. The manual (ND-60.128.5, CLEAR-PASSWORD and CHANGE-PASSWORD) says the same: CLEAR-PASSWORD is
permitted only for SYSTEM; CHANGE-PASSWORD changes only the logged-in user's own password.

### SYSTEM on terminal 1

```
@CLEAR-PASSWORD PWU1
@
@CLEAR-PASSWORD
USER NAME: PWU1
@
@CLEAR-PASSWORD NOSUCHUSER

NO SUCH USER NAME IN MAIN DIRECTORY
@
```

- With the name on the line: no output at all, straight back to `@`.
- With no name: the prompt `USER NAME: ` (bytes `55 53 45 52 20 4E 41 4D 45 3A 20`), then `@` after the answer.
- An unknown name: an empty line, `NO SUCH USER NAME IN MAIN DIRECTORY`, `@`.
- **The user logged in:** the first `CLEAR-PASSWORD PWU1` above was typed while PWU1 was logged in on terminal 39
  (WHO-IS-ON right after listed `39  PWU1`). It was accepted the same way, and PWU1's session went on; it was not
  logged out. After PWU1 logged out, a log-in with an empty password gave `OK`.

### The user himself (PWU1 on terminal 39)

```
@CLEAR-PASSWORD PWU1

YOU ARE NOT AUTHORIZED TO DO THIS
@
@CHANGE-PASSWORD
OLD PASSWORD: 
NEW PASSWORD: 
@
@CHANGE-PASSWORD ,NEW2
@
@CHANGE-PASSWORD WRONG,NEW3

WRONG PASSWORD
@
```

Bytes as sent by SINTRAN on the telnet line (term2.log):

| Text | Bytes |
|---|---|
| after `CHANGE-PASSWORD` RETURN | `0D 0A` `OLD PASSWORD: ` |
| after the old password RETURN | `0D 0A` `NEW PASSWORD: ` |
| after the new password RETURN | `0D 0A` `@` |
| not SYSTEM | `0D 0A 0D 0A` `YOU ARE NOT AUTHORIZED TO DO THIS` `0D 0A` `@` |
| wrong old password | `0D 0A 0D 0A` `WRONG PASSWORD` `0D 0A` `@` |

- The passwords typed at `OLD PASSWORD:` and `NEW PASSWORD:` were not echoed (no byte came back for them).
- An empty old password (a bare RETURN, and `,NEW2` on one line) is accepted when the user has no password.

### A wrong password at log-in

With PWU1's password set to SECRET, `PWU1` RETURN, empty password RETURN gave an empty line and `ENTER ` again, with
no message.

## Not measured

CLEAR-PASSWORD SYSTEM; CHANGE-PASSWORD by SYSTEM for another user's name; a password with control characters.
