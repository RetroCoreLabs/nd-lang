# L07 assembled both the NAME and the -NAME blocks (B50, measured 2026-12-27)

What: in ND's MAC text a `"NAME` block is on when NAME is a library mark and a `"-NAME` block is off.
The real MAC (FMAC-1408D) does exactly that: probe tests/npl/probes/MKB01, run through the real NPL
and the real MAC on the ND-100 oracle lane. Our mac does the same.

L07 does not. Across the 45 ND listings, 121 conditional blocks can be measured by the label offsets
on both sides (L07 value minus listing address); all 121 are assembled in L07, none left out (19 more
cannot be measured). Both `X` and `-X` blocks are assembled in:

| Unit | Mark | Evidence |
|---|---|---|
| U30 PH-P2-OPPSTART | 8BACS | lines 1213-1286 (`*"-8BACS`, listing 047527-047771): PL021-PL020 is 210 in L07 and in the listing; the `"8BACS` block at line 1336 is in L07 too (PL023-PL022 is 132 in both) |
| CC-P2-COMMON | 8BACS | image 017332 `146157 057007` from the -8BACS block, the 16 words of the 8BACS block, then 017371 `146142` from the -8BACS block |
| RP-P2-MSYSU | 8DIMI | label offsets |
| MP-P2-1 | 8BACS | label offsets |
| MP-P2-TERM-DRIV | 8N500 | label offsets |
| U26 | 8N500 | WR500: first parting word 056136 `LDT I (5MBBANK` (displacement 37 ours, 41 L07); the `)KILL ,0031` lines sit in the `-8N500` region that is off for us, so our `JMP ,0031` takes the old label |

Forcing every block on (a scratch mac, not a fix), 29 of 45 units run: U20 4337/5193 -> 5999/6823,
U26 1301/2128 -> 4468/5890, U14 1631/1796 -> 1988/1995, U03 20/575 -> 61/1422; U28 356/366 -> 120/120
(why: not read). Not used as a fix: it copies L07's result without knowing how the build got there.

Open: how the L07 build came to assemble both blocks. Not known; a different MAC or a build step
that changes the marks are both GUESS, NOT VALIDATED. Next: the build files and the MAC version used.
