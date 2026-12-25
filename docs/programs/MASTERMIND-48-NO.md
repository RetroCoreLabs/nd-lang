# MASTERMIND-48-NO - Mastermind in Norwegian

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program says "(C : Borthne/Vignes,1983)".

**What it is for:** the code-guessing game Mastermind. One player sets a code of four colours
from six (LILLA, ORANSJE, RØD, GRØNN, BLÅ, FIOLETT), the other guesses. A black peg (key S) means
a right colour in the right place, a white peg (key H) a right colour in the wrong place. The texts
are in Norwegian.

**Status in sintranx:** with MASTERMIND-48-NO the rules page and the first question show. With
MASTERMIND-32-NO one guess against the machine's code was played, scored and the code shown (see
below). Not compared with real SINTRAN III.

## Where it is

`(GAMES)MASTERMIND-48-NO:PROG` in the test root. `(GAMES)MASTERMIND-32-NO:PROG` shows the same rules
page. The copy in NO-GA did not start in an earlier run; use the one in GAMES.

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
  BLÅ). The program sends 7-bit codes. On a TDV 2200 the national character set is chosen in the
  terminal's set-up, or by the program with `CSI n U` (TDV 2200/9 User's Guide, section 11.2,
  "Set national character generator"). In the Norwegian set the codes `[ \ ]` and `{ | }` are
  drawn as Æ Ø Å and æ ø å (the character table of the terminal code that draws the sintranx
  window). The sintranx terminal window draws the US characters instead, so a Norwegian program
  shows `R\D` where a Norwegian TDV 2200 shows RØD.
- A game has not been played.

## Play one guess (MASTERMIND-32-NO)

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)MASTERMIND-32-NO`, and RETURN after the
rules page. At `Skriv M eller S` press `M` (no RETURN): the machine sets the code. It says
`Jeg har satt en kode som du skal l|se.` ("I have set a code for you to solve") and
`Skriv forbokstaven : LILLA, ORANSJE, R\D, GR\NN, BL], FIOLETT` ("type the first letter").

Press `L`, `O`, `R`, `G` and RETURN. The board shows the guess and its pegs under `SVARTE`
(black) and `HVITE` (white):

```
            1.  LILLA    ORANSJE  R\D      GR\NN            1     0
```

Press `?` (the screen says `? r|per koden`, "? shows the code"). The code shows on the `Kode:`
line, here `LILLA    LILLA    LILLA    LILLA`, and the game asks
`Vil du spille mer ? (J betyr Ja, N betyr Nei)` ("Play again?"). One black peg for the one LILLA
in the right place is the right score for that code. ESCAPE leaves the game (`USER BREAK AT ...`).

