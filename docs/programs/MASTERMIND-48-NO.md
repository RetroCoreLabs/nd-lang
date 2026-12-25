# MASTERMIND-48-NO - Mastermind in Norwegian

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program says "(C : Borthne/Vignes,1983)".

**What it is for:** the code-guessing game Mastermind. One player sets a code of four colours
from six (LILLA, ORANSJE, RØD, GRØNN, BLÅ, FIOLETT), the other guesses. A black peg (key S) means
a right colour in the right place, a white peg (key H) a right colour in the wrong place. The texts
are in Norwegian.

**Status in sintranx:** the rules page and the first question show. Not played further. Not
compared with real SINTRAN III.

## Where it is

`(GAMES)MASTERMIND-48-NO:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)MASTERMIND-48-NO`. It shows
`Velkommen til    M A S T E R M I N D`, the rules, and ends the page with
`LYKKE TIL !!     Lest ferdig ? Trykk CR-tasten` ("Done reading? Press RETURN").

Press RETURN. It draws a line and asks
`Hvem skal sette en kode, maskinen eller du selv ? Skriv M eller S` ("Who sets the code, the
machine or you? Type M or S").

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- The Norwegian letters show as `}`, `\`, `]` and `{` (for example `R\D` for RØD and `BL]` for
  BLÅ). In the Norwegian 7-bit character set these codes are meant to be Ø, Å, æ and å (NOT
  VALIDATED against a character table); the terminal window shows the US characters for them.
  What a real TDV 2200 shows is NOT VALIDATED.
- A game has not been played.
