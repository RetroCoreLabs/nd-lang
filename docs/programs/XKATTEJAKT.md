# XKATTEJAKT - the treasure hunt adventure, with opening hours (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** an adventure game in Norwegian. It has the same start text as
[SKATTEJAKT](SKATTEJAKT.md), but it first checks the "opening hours" of the cave and lets you in
as a guest when the cave is closed.

**Status in sintranx:** you can get in as a guest, walk and look around. Only a few moves were
played. Not compared with real SINTRAN III.

## Where it is

`(GAMES)XKATTEJAKT:PROG` in the test root.

## Use

```
@(GAMES)XKATTEJAKT
Jeg er skrekkelig lei meg, men hulen er stengt n}.  ]pningstidene er:
    MAN - FRE:     Stengt
    L\R - S\N:     Stengt
    HELLIDAG :  ]pen hele dagen
Bare trollmenn f}r tre inn i hulen n}.
Er du en trollmann?
JA
Bevis det!  Si noe magisk!
11111
Bl{h, du er bare en l|gner og bedrager.
Vi tillater gjester } utf|re korte ekspedisjoner utenfor }pningstidene.
Har du lyst til } gj|re det.
JA
```

In English: the cave is closed (Monday to Friday closed, Saturday and Sunday closed, holidays open
all day) and only wizards may go in. Are you a wizard? Prove it, say something magic. The answer
`11111` is not magic, so the program calls you a liar, but offers a short trip as a guest. `JA`
(yes) accepts it. The magic word itself is not known.

The game then shows the same start text as SKATTEJAKT and asks whether you want the rules:

```
Velkommen til Skattejakt!!  \nsker du } se reglene?
NEI
Du st}r ved enden av en vei foran et lite hus bygget i r|d mursten.
Rundt deg er det skog. En liten bekk renner ut av huset og ned en kl|ft.
NORD
Du er i en }pen skog med en dyp dal p} ene siden.
SE
Beklager, men jeg har ikke lov til } gi deg flere detaljer.  Jeg kan
gjenta den lange beskrivelsen av der du er.
Du er i en }pen skog med en dyp dal p} ene siden.
```

`NEI` (no) skips the rules. You stand at the end of a road by a small red brick house; `NORD`
(north) takes you into an open forest; `SE` (look) repeats where you are.

ESCAPE leaves the game (`USER BREAK AT   53031B`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `kl|ft` for kløft). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
