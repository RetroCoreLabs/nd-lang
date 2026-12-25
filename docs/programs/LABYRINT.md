# LABYRINT - a maze game (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known. The game's own instructions are shown below.

**What it is for:** you move the `*` through a hidden maze from the start (`S`) to the goal (`+`).
Walls show up as you walk into them, and the score counts the collisions against the length walked.

**Status in sintranx:** starts, shows its instructions, and moves with the ND terminal's arrow
codes typed as control keys. **Fault:** the arrow key names of sintranx's own control link do not
move it; see "Things to know". Only a few moves were tried. Not compared with real SINTRAN III.

## Where it is

In the test root as `(NO-GA)LABYRINT:PROG`.

## Play

Type `(NO-GA)LABYRINT`. It asks `Vil du ha instruksjoner (J/N)?`. `J` shows:

```
Kommandoer som kan brukes under spillet.
----------------------------------------
S     : Slutt, dersom du gir opp.
?     : Hjelp, denne teksten blir skrevet ut.
L     : Lyset p}, lyset blir sl}tt p}, men du f}r 10 prikker.
O     : Ordne skjerm, dersom du har f}tt grums p} skjermen.
<ESC> : Break, n}r alt annet skj{rer seg.
Bruk pilene til } navigere med.
"S" = start,  "+" = m}l  og du er "*"
\verste tall   = antall ganger du har g}tt p} en vegg.
Midterste tall = lengde fra utgangspunktet.
Nederste tall  = Poengsum (=kollisjoner*100/lengde).
Trykk et tegn...
```

In short: move with the arrow keys; `S` gives up (and shows the whole maze), `L` turns the light on
for 10 points, `O` redraws the screen. The three numbers at the side are wall hits, length walked and
score.

Three presses of CTRL-X (byte 030, the ND terminal's right arrow) moved the `*` right until it hit a
wall, which was then drawn:

```
! S   * !                                                                 + !
```

## Things to know

- **Fault:** sending the key name `RIGHT` through sintranx's control link (MCP `terminal_send`) did
  not move the `*`; the byte 030 typed as CTRL-X did. The cause is not known yet.
- The `}`, `{` and `\` stand for the Norwegian letters å, æ and Ø.
