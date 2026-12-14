# MON 60B N500M functions 15B, 16B and 0B from an ND-100 program; the 104B and 44B stops of round 11 (2026-12-14)

Question: round 11 of `test-system-layout-2026-12-13.md` stopped 12 PICDISP programs at 104B, six programs at
"MON 60B from an ND-100 program is not built", and UTILITY's 44B at missing enter counts in USERS.JSON. Which
values do those programs pass, and what does SINTRAN III do with them?

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of the base
pack ND5000.IMG for each run, `tools/image/lane2-nd100.sh`, `LANE2_TELNET_PORT=auto`; no real ND hardware),
logged in as SYSTEM on terminal 1. One boot and one log-in per run. The program values were read in the
sintranx monitor-call logs of round 11 and in the dumps (`nddump -m`) of the same programs run again on a copy
of that root.

## 1. 104B in the PICDISP programs: count 0, unit 0

All twelve monitor-call logs of round 11 (`PICDISP-01` to `-09`, `-11`, `-12`, `-22`) show the same 104B: A the
address of a list whose two entries both point at one word holding 0, so a count of 0 with unit type 0. It comes
right after the program's own "Open error of TAG-NAMES-nn:TAGN / NO SUCH FILE NAME". That is case MQXA of
`moncall-104b-67b-monb1-2026-12-14.md` (back at once at P+1, A D T X as loaded), built in ndmonlib 3bbd72f. The
round-11 build (sintranx 34c01e9) was older than 3bbd72f; the negative-count case (MQXC, MQXE) is not used by
these programs.

## 2. 60B: the function codes the six programs pass

A points at a list of addresses; the first entry is the address of the function code (manual ND-60.136.04A,
chapter 10; NDInsight carve `mon-analysis/60B-N500M/README.md`: "params[0] = subfunction code").

| program | list at A | function | the other entries |
|---|---|---|---|
| NFS-PLACE-FS-A00, NFS-PLACE-PM-A00 | 417B: 433B, 122B, 151B | 15B RESRV | escape address 000057B 000164B, version 8 zero bytes |
| NFS-PLACE-PC-A00 | 4417B: 4433B, ... | 15B RESRV | as above, 4000B higher |
| ND-500-MON-J (2-bank) | 272B: 306B, 11B, 112B | 15B RESRV | escape address 000021B 010626B, version words 000000 000003 033056 020066 023400 042530 000000 042526 |
| SYSTEM-CONFIG | 34553B: 35713B, 35726B, 36124B | 15B RESRV | escape address 0 0, version zeros |
| OEP-PERFO-A00 (2-bank) | 56062B: 56056B, 56057B, 56060B | 0B RRREG | register 5 |

The 2-bank programs' lists were read behind the alternative page table (page table 2, PCR 1400B), where the
loader puts bank 2.

## 3. Probes on lane 2

`tools/image/nd100-probes/MRVA.MAC` to `MRVG.MAC`: one 60B per case, D T X loaded 2 3 4; each line prints the case,
`N` (P+1) or `S` (skip), then A D T X after the call. Bytes are from the raw console log (`session.log`).

| run | probes, in order | what came back |
|---|---|---|
| 1 | MRVA (15B with zeros, then 16B), MRVB (0B register 5) | MRVA: `1` CR LF ` S 000000 000000 000003 000004`, `2 S 000000 000000 000003 000004`. MRVB: `1 N 002007 002007 000003 000004`, the value words not written |
| 2 | MRVC (CR LF, 15B; 15B again; 16B; 16B again) | `1` CR LF CR LF ` S 0 0 3 4`, then 2, 3 and 4 `S 0 0 3 4` with no line end of their own |
| 3 | MRVD (15B with the ND-500-MON-J parameters, 16B, 15B with the NFS-PLACE parameters, 16B) | case 1 `1` CR LF ` S 0 0 3 4`; cases 2 to 4 `S 0 0 3 4` |
| 4 | MRVA, MRVE (MRVA again), MRVF (15B, then the end without a 16B), MRVG (MRVA again) | only MRVA's first 15B wrote CR LF; all calls `S 0 0 3 4` |
| 5 | MRVB alone | `1` CR LF CR LF `> Loading Control Store` CR LF `> Loading Swapper` ` N 002324 002324 000003 000004` |

What this shows:

- 15B and 16B came back at the skip return with A 0 and D 0, T and X as loaded, every time: with zeros and with
  the two real programs' parameters, a second 15B while reserved, a 16B with nothing reserved, and a 15B after a
  program ended still holding a reservation.
- The line end at the first 15B is not 15B's: run 5 shows that the first ND-500 use after the boot starts the
  ND-500 (control store and swapper loaded, with those lines on the terminal). At a 15B only CR LF showed.
- 0B register 5 came back at P+1 with A and D 002324B when it was the first ND-500 use after the boot, and with A
  and D 002007B after a 15B and 16B in the same log-in. Neither code was looked up.

## 4. Not built, and why

Not built in this round. Each answer above depends on whether SINTRAN has started its ND-500 since the boot, and
sintranx has no such start (it runs each ND-500 program on a machine of its own). Copying the CR LF, or 002324B
against 002007B, without that state would copy output and not the mechanism. How to model this is a question
for the owner (plan page, "Questions for Ronny"). 60B from an ND-100 program still stops by name.

## 5. 44B for UTILITY: the enter count

The lane-2 pack (ND5000.IMG, read only) has 9 users: SYSTEM, FLOPPY-USER, UTILITY, BPUN-FILES, SCRATCH, RT,
DOMAIN-USER, RONNY, TEST. Of the 25 users of the test root, 8 are on it; the other 17 (GUEST, GAMES,
COSMOS-BASIC, ND-OPERATIONS, TCP-IP, X25-NETWORK, TPE-USER, NOTIS, NOTIS-DS, BACKUP-MANAGER, USER-ENVIRONMENT,
EMULATOR, BPUN, NO-GA, ADV-ENG, KERMIT, MAG-TAPE) are not. UTILITY on the pack: enter count 0, date created
3251425930, pages reserved 1002, used 184, default access 1271. ndmonlib already has the fill tool
(`tools/users_json_from_pack.py PACK USERS.JSON --write --ndfs-py <norskdata-ndfs>/ndfs-py/src`); run on a copy
of the round-11 root it wrote 32 keys for FLOPPY-USER, UTILITY, BPUN-FILES, SCRATCH, RT and DOMAIN-USER. The
owner's root was not changed.
