# What ndmonlib does today, call by call (2026-11-30)

Counted by the nd-lang session in the ndmonlib repository (commit 51a3e6e) for plan step M1 of
`src/docs/plan-monitor-calls.md` in the sintranx repository. Two sources, read side by side:

- the status word each call is registered with in `src/core/mon_registry.c` (what the library acts
  on: the dispatcher never calls a handler registered `NOT_IMPLEMENTED`);
- the body of every handler in `src/handlers/`, read one by one, so that a call registered as working
  but holding only a stub is counted as a stub.

`metadata/mon_status.json` was not used for the numbers: it was generated on 2026-09-30. Its counts
are the same as the registry's today.

## 1. The registry

| status in the registry | calls |
|---|---|
| `VALIDATED` | 45 |
| `IN_PROGRESS` | 17 |
| `NOT_IMPLEMENTED` | 172 |
| all | 234 |

Every one of the 172 `NOT_IMPLEMENTED` handlers is a stub: the file carries the "AUTO-GENERATED
STUB" mark or a body that only sets error -1. No call registered `NOT_IMPLEMENTED` has real code.

`VALIDATED` in the registry is the library's own word. It does not mean the call was measured on
SINTRAN III: so far only 22B, 24B, 122B, 162B, 313B and 327B function 3 have been
(`moncalls-lane2-2026-11-30.md`, `power-and-moncalls-2026-11-29.md` section 4).

## 2. What the 62 working handlers really do

Read by hand. Most do what the manual says for the host. These do not:

| call | registered | what the body does |
|---|---|---|
| 13B ClearInBuffer | validated | nothing: checks for one parameter and reports success; the input buffer is not emptied. A stub |
| 320B UELogin | validated | nothing but a log line and success. A stub |
| 144B DeviceFunction | in progress | function "read record" only; every other function number reports success and does nothing |
| 327B FileSystemFunction | validated | functions 2, 3 and 4; function 1 and every unknown function number report success and do nothing |
| 11B GetBasicTime | validated | the time is the CPU's instruction count divided by 40000, not a clock |
| 262B GetSystemInfo | validated | fixed bytes written into the buffer, the same on every machine |
| 67B OutBufferSpace | in progress | a fixed buffer size |
| 143B ExecutionInfo | validated | fixed values (mode, devices, user index) from the library's defaults |
| 214B GetUserName | in progress | writes the current user name whatever the index; not what SINTRAN III does (ndmonlib BUGS.md M3) |
| 21B InUpTo8Bytes | not implemented | a stub (ndmonlib BUGS.md M4 said it reads at the parameter address; it does not read at all) |

So, counted by what the code does: 58 handlers with real work in them, 2 stubs registered as
validated (13B, 320B), and 2 that answer success for function numbers they do not have (144B, 327B).

## 3. The calls real ND programs use

From `docs/host/monitor-calls-used.md` (the corpus and the tutorial, 2026-10-14), most used first.
"Measured" means checked against SINTRAN III under nd100x (lane 2).

| call | name | uses | registry | by the code | measured |
|---|---|---|---|---|---|
| 2B | OutByte | 14 | validated | done | devices above 2 only (H19) |
| 1B | InByte | 13 | validated | done | no |
| 50B | OpenFile | 10 | validated | done | file number only (MC23) |
| 66B | InBufferSpace | 10 | not implemented | stub | no |
| 3B | SetEcho | 8 | validated | done | no |
| 72B | EnableEscape | 7 | in progress | state only | no |
| 267B | TimeOut | 6 | not implemented | stub | no |
| 43B | CloseFile | 5 | validated | done | no |
| 16B | GetTerminalType | 5 | validated | done | no |
| 221B | CreateFile | 5 | validated | done | no |
| 71B | DisableEscape | 4 | in progress | state only | no |
| 36B | NoWaitSwitch | 2 | not implemented | stub | no |
| 214B | GetUserName | 2 | in progress | wrong (M3) | partly (MC22, MC24, MC25) |
| 307B | TerminalNoWait | 2 | not implemented | stub | no |
| 0B | ExitFromProgram | 1 | validated | done | no |
| 32B | OutMessage | 1 | validated | done | no |
| 143B | ExecutionInfo | 1 | validated | fixed values | no |
| 44B | GetUserEntry | 1 | not implemented | stub | no |
| 70B | CallCommand | 1 | not implemented | stub | no |
| 100B | StartRTProgram | 1 | not implemented | stub | no |
| 151B | GetRTAddress | 1 | not implemented | stub | no |
| 330B | TerminalStatus | 1 | not implemented | stub | no |

Of the 22 calls the programs use: 11 registered validated, 3 in progress, 8 not implemented (all
stubs). None of the 22 is fully measured on SINTRAN III yet.

Later the same day (`moncalls-lane2-break-2026-11-30.md`, ndmonlib 32d1f2a and b623bfd): 13B,
21B, 66B, 36B and 307B were measured and done for the own terminal; 313B counts break characters
as SINTRAN III does; 1B gives error 3 with No Wait on; 71B and 267B were measured but not changed.
The tables above are as counted at 51a3e6e.

## 4. How it was counted

A short Python script read every `mon_register` / `mon_register_ex` entry of `mon_registry.c` (number,
name, handler, status) and, for each handler file, the body with comments and log lines taken out;
it marked the stub mark, the stub body, and handlers with few lines or little parameter access.
Then every handler registered as working was read by hand; section 2 is that reading.
