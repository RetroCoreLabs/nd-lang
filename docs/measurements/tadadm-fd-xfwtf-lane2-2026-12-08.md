# TADADM's FD send with XFWTF returns when the other system's acknowledgement arrives (2026-12-08)

For ndmonlib BUGS M79 and sintranx BUGS S63. `tadadm-fd-step-lane2-2026-12-08.md` found the FD round to a TAD
partner on another system is 19 HOLDs of 3 s plus the walk (57.1-57.2 s), the walk's time mostly in the FD's
XFSND 121014B (XFWTF + XFSEC + XFHIP), whose return was not in that trace. This run measures what that send
waits for. Measured by Claude for the owner on lane 2; no real ND hardware.

## Setup

`tools/image/lane2-two-tadadm.sh WORKDIR COS-CONN-TO-E02.PROG 130`, unchanged: A = system 100 LANEA, B = system
200 LANEB, linked through the logging TCP relay; host-timed guest MON trace on both; CONNECT-TO from A into B,
log in as SYSTEM, WHO-IS-ON, 130 s idle, LOGOUT, 120 s. The same pack and program as the earlier runs
(`COS-CONN-TO-E02:PROG` md5 `e97354d9...`). A sintranx build ran on the same host during part of the run.

## 1. Every FD send, its return and the wire (B's trace, relay log; host seconds)

| XFSND 121014B called | FD on the wire B>A | acknowledgement A>B | XFSND returns | next XFRCV + HOLD |
|---|---|---|---|---|
| 759.745 | 759.836 (seq 0Ch) | 759.937 (`21 13 00 03 .. 00 0c 00 01`) | 759.938, A=1 T=1 | 759.938 |
| 816.926 | 817.023 (seq 0Dh) | 817.124 (`.. 00 0d 00 01`) | 817.125, A=1 T=1 | 817.125 |
| 874.125 | 874.212 (seq 12h) | 874.312 (`.. 00 12 00 01`) | 874.313, A=1 T=1 | 874.313 |

(Times are the last three digits of the seconds and the fraction; the full stamps are 1796749xxx.xxx.)

- In all three the send returned 1 ms after A's acknowledgement datagram for the FD's sequence number came off
  the wire, 0.19-0.20 s after the call. The FD itself crossed 0.09 s after the call, the acknowledgement 0.10 s
  after that. The HDLC-level frame B>A 0.10 s later (`7e 09 21 00 c8 ..`) comes after the return.
- The next XFSND came 56.988 s (816.926 - 759.938) and 57.000 s (874.125 - 817.125) after the previous send's
  return: 19 HOLDs of 3 s counted from the return. So the round is 19 x 3 s + the time to the acknowledgement.
- FD gaps on the wire: 57.187 s, 57.189 s, as in the earlier runs.

## 2. The walk's list, read in the carve

Segment 036 S3TAD (NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/036-S3TAD/036-S3TAD.asm`).
Read, not run, except where a trace line is named.

- 115005B (the rebuild) clears two 137B-word tables (111005B and the list at 110645B), then for each TAD
  index X 0..136B: the table word at 110425B+X must be non-zero, the routine at 110006B (called with the
  inline word 177775B after the call) must give non-zero, then 110160B and 110073B (inline 177776B) are called
  and XMSG function 26B (XFM2P) is made through the wrapper 113356B (the trace's `L=115045` on the 26B call
  confirms this call site). On a normal return (T >= 0; the wrapper at 113357B-113363B returns to L+1 then)
  D, the partner's system number from XFM2P, is stored in 111005B+X. On T = 177755B (XEIMA, a closed port)
  110263B is called with D = 110420B (not read further).
- The list at 110645B is then filled in groups of equal 111005B values (the same system together); its length
  is the limit 111145B.
- The walk (114735B) takes the list in order, one FD per step call, checking again the table word and the
  110006B value, and calls 115144B (the FD). No test of the system number is in the list build or the walk.
- So by the carve, a TAD whose partner is on THIS system is in the list too, as long as its XFM2P returns with
  T >= 0 (G513K measured a local open port as T 1). NOT MEASURED on lane 2: no local CONNECT-TO was run.
  What 110006B, 110160B and 110073B read (the inline words look like datafield offsets) was not decoded.

## 3. Seen in passing: WHO-IS-ON on B lists 670 SYSTEM

The WHO-IS-ON typed through CONNECT-TO on B (relay 718.470 B>A) lists `1 SYSTEM`, `768 SYSTEM` (the
CONNECT-TO session, marked ===>) and `670 SYSTEM`. Terminal 1 on B is SYSTEM logged in again by
`lane2_boot_login` (this script's work user is SYSTEM).

## Still open

- A poll FD to a TAD partner on the same system (section 2): lane 2 with a local CONNECT-TO.
- What SINTRAN does when no acknowledgement comes (the send was not seen to time out).
