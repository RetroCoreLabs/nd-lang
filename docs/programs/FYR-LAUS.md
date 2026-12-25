# FYR-LAUS - a shooting game (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known. The game's own instructions are shown below.

**What it is for:** a game in Norwegian. Enemies (`K`) are spread over the screen. You set the angle
(`Vinkel`) and speed (`Fart`) of a shot and fire it; a hit enemy becomes `*`.

**Status in sintranx:** starts, shows its instructions, and fires a shot that hits. Only one shot
was tried. Not compared with real SINTRAN III.

## Where it is

In the test root as `(NO-GA)FYR-LAUS:PROG`.

## Play

Type `(NO-GA)FYR-LAUS`. It asks `Vil du ha instruksjoner (J/N)?` (do you want instructions).
`J` shows:

```
Kommandoer som kan brukes under spillet.
----------------------------------------
S     : Slutt, dersom du gir opp.
?     : Hjelp, denne teksten blir skrevet ut.
O     : Ordne skjerm, dersom du har f}tt grums p} skjermen.
<ESC> : Break, n}r alt annet skj{rer seg.
9 (7) eller ^W (^L) : \k (senk) gjeldende parameter med  10.
6 (4) eller ^X (^H) : \k (senk) gjeldende parameter med   1.
3 (1) eller ^I (^U) : \k (senk) gjeldende parameter med 0.1.
8 eller ^\          : Flytt til fart.
2 eller ^K          : Flytt til vinkel.
5 eller ^]          : Flytt til den andre parameteren.
<CR> eller <SPACE>  : Avfyr prosjektilet.
"K" = fiende, "*" = nedskutt fiende, "@" = prosjektil
Trykk et tegn...
```

The `}`, `{` and `\` stand for the Norwegian letters å, æ and Ø, as on an ND terminal. In short:
`S` gives up, `?` shows help, the number keys raise (9, 6, 3) or lower (7, 4, 1) the chosen value by
10, 1 or 0.1, `8` and `2` choose speed or angle, and RETURN or SPACE fires.

Then it asks `Antall punkter (1-100):` (number of targets). With `50` the screen fills with `K`s and
the top line shows the start values `Vinkel:45.0, Fart:28.0`. RETURN fires; in the run here the shot
hit an enemy, which turned into `*`, and the line `Prosjektilet avfyres.` (the shot is fired)
was shown.

ESCAPE leaves the game.
