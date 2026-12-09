# ND-100 calling forms, third batch: 152B, 250B, 254B on lane 2 (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), `tools/image/lane2-nd100.sh` with the real MAC
(FMAC-1408D) and BRF-LINKER-C01 of the pack, logged in as SYSTEM, on a fresh copy of the base pack. Probe
`tools/image/nd100-probes/MONWD.MAC`, run once on terminal 1 by the script, then on the same pack after a new
boot with the nd100x telnet server on (`[runtime] telnet = <port>` in machine.ini): the telnet menu offered
terminals 39, 48, 49 and 50; on terminal 39 ESCAPE first gave SYSTEM UNAVAILABLE, so SYSTEM logged in on
terminal 1 and typed SET-AVAILABLE, then SYSTEM logged in on terminal 39 and ran the probe there (WHO-IS-ON:
SYSTEM on 1 and on 39). Run by an AI session; no real ND hardware.

Why: in the sintranx sweep these calls stopped 14 ND-100 programs with "no ND-100 calling form": 254B
(DS-SERVICE-C02, ENNS0-LNK, XMSG-XROU-*/XMSG-XR-S-* :BPUN), 152B (DS-SERVICE-D03/D04, DS-SUPPORT-D03/D04),
250B (FILE-MANAGER, UE-RENAME-A00/A01, UEER-RENAME-D00). Batch 2 (`nd100-calling-forms-batch2-2026-12-09.md`)
had left them open: 254B only from terminal 1, 250B only for user index 0, 152B with no name seen.

## 1. The RT descriptions on the pack (lane2-commands.sh, LIST-RT-PROGRAMS as SYSTEM)

Part of the list (name, RT description): DUMMY 12071B, RWRT10 13575B, XTRACE 14437B, ERS3WD 14567B,
BAK01 23337B, BAK02 23365B. `ndtool -u` on the base pack: SYSTEM [000], FLOPPY-USER [001], UTILITY [002],
BPUN-FILES [003], SCRATCH [004], RT [005], DOMAIN-USER [006], RONNY [007], TEST [010].

## 2. The probe

The loop and row form of MONWA/MONWC. Each row: the letter, N (back at P+1) or S (skip), A D T X after the
call. A D T X loaded 11 22 33 44 unless the row says otherwise.

```
row  call  loaded
a    254B
b    30B
c    152B  A a list QL0, word 0 the address of a cell holding 0
d    152B  the cell holds 14567B (ERS3WD)
e    152B  13575B (RWRT10)
f    152B  12071B (DUMMY)
g    152B  14437B (XTRACE)
h    250B  X UTILITY'
i    250B  X RONNY'
j    250B  X TEST'
k    250B  X SYSTEM'
l    250B  X DOMAIN-USER'
```

A first version used labels PL0..PL4 for the lists; MAC said ALREADY DEFINED PL2 (the print routine has a PL2);
renamed QL0..QL4.

## 3. Rows

Terminal 1:

```
a N 000001 023337 000033 000044
b N 023337 000022 000033 000044
c N 001004 136061 000000 000044
d N 051117 032704 000001 000044
e N 113511 046160 000004 000044
f N 002124 151531 000000 000044
g N 012110 010305 000006 000044
h S 000002 000022 000000 000327
i S 000007 000022 000000 000334
j S 000010 000022 000000 000340
k S 000000 000022 000000 000344
l S 000006 000022 000000 000351
```

Terminal 39: the same rows except

```
b N 023365 000022 000033 000044     30B: BAK02
c N 001004 136062 000000 000044     152B own program
```

## 4. What the rows say

- **152B**: back at P+1 every time, X as loaded. The name is in T A D as one 48-bit number, T the high word:
  six bits a character (the low six bits of the ASCII code), the last character in the lowest bits, 0 in
  front, the 6-bit code of the BRF symbol names (`src/brf/brf.c` brf_pack_name). Decoded: c BAK01 (BAK02 on
  terminal 39), d ERS3WD, e RWRT10, f DUMMY, g XTRACE, each the name LIST-RT-PROGRAMS gave for that address.
  So the list form of the manual's MAC example is right (PAR holds the address of RTPRO, RTPRO the RT
  description address, 0 the caller). Batch 2's rows b and p were this same BAK01; "no name seen" there was
  wrong, the name was in A D. Not measured: a 7-character name, an address of no RT program.
- **250B**: skip; the user index in A (UTILITY 2, RONNY 7, TEST 10B, DOMAIN-USER 6, SYSTEM 0, the indexes
  ndtool lists), T 0 (the directory index, all in directory 0), D and X as loaded. The manual's MAC example
  stores the user index from X (STX USRIX); on lane 2 X came back as loaded. Batch 2: a name that is no user
  047B, RT 073B, at P+1 (RT is a user, index 5, on the pack). Not measured: a user in another directory, a
  name with a directory or remote system.
- **254B**: A 1 and D 023337B (BAK01, terminal 1's background program) from terminal 1 and from terminal 39,
  whose own RT description was 023365B (BAK02); T X as loaded; P+1. So D is not the caller's own program.
  Measured only with SYSTEM logged in on terminal 1 and the error device never set.

## 5. Built (ndmonlib edf41ac, BUGS M104; NDInsight b27697f9 for the YAML master copies)

`calling.nd100` blocks for 152B, 250B and 254B, work parts `mon_work_152B_GetRTName`,
`mon_work_250B_GetDefaultDir`, `mon_work_254B_GetErrorDevice`. Stop by name: 152B an address of no program
or a name of 7 characters; 250B a user in a directory other than 0, a name with a directory or colon;
254B another error device or no user on terminal 1. The ND-500 entries of the three calls returned -1 with
no stop; they now stop by name. Test `test_mon_handlers` `test_nd100_254B_152B_250B`: 10 checks failed
before, 0 after; ctest 44 of 44 (2 skipped as before). CI green on ndmonlib 6b7059f.

## 6. Not done in this batch

- **60B N500M** (8 programs: ND-500-MONITOR, ND-500-MON-J, ND-500-MON-J04, NFS-PLACE-FS/PC/PM-A00,
  SYSTEM-CONFIG, OEP-PERFO-A00). The ND-500 control interface: A the address of a list whose first word is
  one of about 67 function codes (YAML 60B_N500M.yaml, 60B_N500M_Functions.md). The registers at the stop
  (A 000272B for ND-500-MONITOR, 000417B for NFS-PLACE-FS-A00, 034553B for SYSTEM-CONFIG) are list
  addresses; which function each program asks for was not read. Not measured, no form.
- **347B NucleusFunction** (ECHOUD, ECHOPL, ECHOMA, FINGER, TCCOM): the manual gives the name only, the NPL
  sources and the carve have no body; no contract to measure against. Not measured, no form.
- 274B, 134B, 140B, 237B, 315B: not started.

## 7. The blocked programs before and after (sintranx headless)

sintranx master `ce1d110` built with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...` (the ndmonlib working
tree, with other sessions' changes in it), on a copy of `~/sintranx-test/root`, SDL dummy video, MCP port
5891, user SYSTEM, a new terminal for each program, the MCP `run` tool with 20 s.

Before: each stopped at "MON 254B / 152B / 250B: no ND-100 calling form" (the sweep). After, every one gets
past the call:

| Program | Before | After |
|---|---|---|
| DS-SERVICE-C02 | 254B | 200B XMSGFunction: XROUT: XSGIN SINTRANX, not a remote system's name: not measured |
| ENNS0-LNK | 254B | ForceReserve (124B) from a program that is not an RT program: not measured |
| XMSG-XROU-CX-J00, XMSG-XR-S-CX-J00, XMSG-XROU-NX-J00, XMSG-XR-S-NX-J00 (:BPUN) | 254B | MON 142B: no ND-100 calling form |
| DS-SERVICE-D03, DS-SERVICE-D04, DS-SUPPORT-D03, DS-SUPPORT-D04 | 152B | 200B XMSGFunction: XROUT still holds a letter it could not answer |
| FILE-MANAGER | 250B | MON 244B: no ND-100 calling form |
| UE-RENAME-A00, UE-RENAME-A01, UEER-RENAME-D00 | 250B | MON 215B: no ND-100 calling form |
