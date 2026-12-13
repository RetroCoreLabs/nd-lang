# TAD output while a program writes in a loop (lane 2, 2026-12-13, run tl4)

Question (ndmonlib XMSG/COSMOS lane, round 11): what does SINTRAN III send to the other system over the
TAD's XMSG port while a program on that TAD writes without stopping, and at the ESCAPE that stops it?
Also: does real SINTRAN load the block-form BPUN that sintranx's TAD test uses?

## Set-up

`tools/image/lane2-two-tadadm.sh` (run from a copy) with `LOOP=20`: two lane-2 SINTRANs (SINTRAN III
VSX/500 L on nd100x, A = system 100 LANEA, B = system 200 LANEB), linked over HDLC through the relay, which
logs every TCP read with the host time. A runs COS-CONN-TO-E02, `CONNECT-TO LANEB`, logs in as SYSTEM on
B's TAD (768). Added for this run, on B before START-TADADM:

- `TXLOOP:MAC` on user SYSTEM (put as `lane2-nd100.sh` puts a probe), assembled with the real MAC
  (`FMAC-1408D`, `)9ASSM TXLOOP:MAC,,"TXLOOP:BRF"`: `000000 DIAGNOSTICS`) and linked with the real
  `BRF-LINKER-C01` (`PROGRAM-FILE "PTXLOOP"`, `LOAD TXLOOP`: `FREE: P 000012-177777`; at `EXIT` the
  linker printed `Brl message: No main entry`). The source:

  ```
  START,  SAA     130
          SAT     1
          MON     2
          SAA     15
          SAT     1
          MON     2
          SAA     12
          SAT     1
          MON     2
          JMP     START
  ```

- the block-form `TXLOOP:BPUN` the script has always written (the form of sintranx
  `src/tests/test_tad.c` `write_bpun`).

In the TAD session, after WHO-IS-ON: `LOAD-BINARY TXLOOP:BPUN`, then `PTXLOOP`, ESCAPE 20 s later.
Times below are seconds from typing `PTXLOOP`. Run by Claude for the owner; no real ND hardware.

## 1. The block-form BPUN

```
-2.601 B>A  ... 01 08 00 00 | 00 26 | 01 02 0D 0A | 13 02 00 0C | 01 11 0D 0A "END OF FILE" ...
```

`LOAD-BINARY TXLOOP:BPUN` printed `END OF FILE` and came back to `R@`: real SINTRAN does not load that
form. (The script's comment says run tl2 gave the same; that run's files were not found and not read.)

## 2. The program's output

The console showed one line of X and no line breaks: the program wrote only X. Why the CR and LF of the
source did not come out (the return of MON 2, or the start address after "No main entry") was NOT
read. The frames below are what SINTRAN sent for a program that writes X without stopping.

Every data letter B sent (TAD body: head `00 00 <length>`, then messages `type, count, bytes`, a lone
00 being fill):

| Time | Length after head | Messages |
|---|---|---|
| 1.708 | 0104h (260), letter 264 bytes | `01 02 0D 0A`, `00`, `04 03 00 00 00` (7BMMX 00 0000), `00`, `03 01 00` (7ECKM 00), `01 F4` + 244 X |
| 3.412 | 0101h (257), letter 261 bytes | `01 FF` + 255 X |
| 5.216 ... 19.751 | 0101h each | `01 FF` + 255 X, nine more letters (5.216, 7.121, 8.725, 10.530, 12.033, 13.737, 15.942, 17.947, 19.751) |

- The first letter is filled to exactly 264 bytes, 7FBSI of the 7CORS; its 7BDAT is F4h long.
- Every later letter ends when its 7BDAT is full at FFh: 261 bytes, 3 bytes short of 264.
- The letters came 1.6-1.9 s apart. After each one A sent the XMSG acknowledgement and then a letter
  `00 00 00 02 18 00` (7DUMM), within 0.1 s. Whether B waits for A's 7DUMM before the next letter cannot
  be told from this run (A always answered at once): NOT MEASURED.

## 3. The ESCAPE

```
20.153 A>B  00 00 00 02 | 08 00                                   7ESCA
20.253 B>A  (ACK), then 00 00 00 02 | 20 00                        7ESRS
            then 00 00 00 4E | 01 4A + 74 X | 16 00                the X not sent yet, then 7RESE, one letter
20.353 A>B  (ACK, ACK), 00 00 00 02 | 17 00                        7RECO
20.454 B>A  00 00 00 30 | 01 1A 0D 0A "USER BREAK AT  150204B" 0D 0A | 13 02 00 0A | 01 02 "R@" | 00 |
            04 03 01 00 00 | 00 | 03 01 01 | 02 00                 the break text, 7SYCN 000Ah, R@,
                                                                   7BMMX 01 0000, 7ECKM 01, 7RFI
```

At the ESCAPE the text that had not gone yet (74 X) went in one letter with 7RESE at its end, after the
7ESRS letter. 7RESE was at an even place (offset 80).

## Built from this

ndmonlib `src/tadadm/mon_tad_driver.c`: a letter goes when it is full at 264 bytes or when its 7BDAT is
full at FFh; at an ESCAPE in a program the waiting text goes with 7RESE at its end. Test `tad_driver`,
the `tl4` checks.

## Still open

- Whether SINTRAN waits for the partner's 7DUMM between output letters.
- 7RESE after text that ends at an odd place.
- Why TXLOOP printed no CR LF (see section 2).
