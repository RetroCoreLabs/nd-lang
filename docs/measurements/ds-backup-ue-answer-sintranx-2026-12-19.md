# DS-BACKUP gets the play pack's answer from the User Environment in sintranx (2026-12-19)

Why: `xmsg-200b-plan-2026-12-18.md` section 20 recorded what DS-BACKUP gets on the play pack, where the User
Environment (UE) runs: its 82-byte letter to `*UEXPM` (UE function 18) is answered
`00 00 00 0C 01 02 1C 06 F6 00 F5 00 F4 00 F3 00`, status 16006B, and it prints
`016006B: Protected function, not allowed for this user` and `Type one character to continue:`. That page says this
is the answer sintranx should reach. Until today the UE start-up in sintranx stopped before `*UEXPM` could answer.

## Where

- sintranx 9bfe130 (Release build `build-20261219-r43`); its ndmonlib copy was at 9a5ffd4, which contains 8c310b2 (a
  message to a port a background program armed with XFRCV + XFWAK ends its HOLD).
- A copy of sintranx's test root with the play pack's USER-ENVIRONMENT files, the pack's file rights and friends,
  and user RT (the same test copy as the UE runs of rt-hold-letter, rt-answer-letter and bg-hold-answer).
- As SYSTEM: `MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,`, `RT UEXPS`, `UE-FUNC-C START`, terminal type 6, a key at
  `Press any key to continue`, then `LOAD-REENTRANT-SEGMENT BA-SEG1-D04 BA1D`,
  `DUMP-PROGRAM-REENTRANT DS-BACKUP DS-BACKUP-NO-D04 BAMAIN`, `DS-BACKUP`.
- The two DS-BACKUP files were read from the ND software archive (norskdata-software-archive): `DS-BACKUP-NO-D04:PROG`
  from diskette 210691D04-NO-01D and `BA-SEG1-D04:PROG` from 210691D04-XX-02D. The play-pack run used
  `DS-BACKUP-SW-D04:PROG`, the Swedish build of the same version. That the language changes nothing in the letter
  to `*UEXPM` is NOT VALIDATED; the answer below came out the same.

## What happened

- UE-FUNC-C: `UE is started if no ERROR messages have yet appeared on this terminal.` and
  `Press any key to continue`.
- DS-BACKUP printed:

```
           016006B: Protected function, not allowed for this user

Type one character to continue:
```

- In UEXPS's MON log, the answer it writes (XFWRI, 16 bytes) before sending it back with XFSND to -1:

```
#950 MON 200B XMSGFunction   T=7 (XFWRI)  A=035670B D=000020B
  read 035670B..035677B: 000000B 000014B 000402B 016006B 173000B 172400B 172000B 171400B
#951 MON 200B XMSGFunction   T=14B (XFSND) A=-1 D=-1 X=1    -> A=1, P+1
```

  As bytes: `00 00 00 0C 01 02 1C 06 F6 00 F5 00 F4 00 F3 00`, the play pack's answer byte for byte, with the
  status word 016006B.

## Read

DS-BACKUP on sintranx with the User Environment running gets the same answer and prints the same text as on the play
pack. Nothing to build for it.

Not compared: DS-BACKUP's own 82-byte letter word by word against the play pack's (only the answer was compared),
and what DS-BACKUP does after a character is typed.
