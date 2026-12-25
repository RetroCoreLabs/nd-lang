# IR-SERVICE-SW-G3 - NOTIS-IR service program, version G03 (Swedish)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-63.005.3, the NOTIS-IR user guide (Norwegian, January 1987), has a chapter on
`IR-SERVICE - <versjon> <versjonsdato>` and its functions. Whether it matches G03 is NOT VALIDATED.

**What it is for:** the service program for NOTIS-IR text databases: make a database, update,
reorganise, check, take a checkpoint after backup and recover. This list comes from the program's
own menu.

**Status in sintranx:** the start, the menu, a wrong answer and SLUT behave as on real SINTRAN III
logged in as NOTIS. No database work has been done.

## Where it is

`(NOTIS)IR-SERVICE-SW-G3:PROG` in the test root.

## Start it

Log in as NOTIS, then:

```
@IR-SERVICE-SW-G3
IR-SERVICE - Ver. G03 - 1987-11-01
F|ljande funktioner finns:
   FORMUL[R  = Skapa eller utvidga formul{rdatabasen
   TEXT      = Skapa ny textdatabas
   UPPDATERA = Uppdatera databas
   REORG     = Reorganisera databas
   CHECKP    = S{tt kontrollpunkt efter backup
   RECOV     = Reetablera databasen efter backup
   LOGG      = Omdefiniera logg-filen
   KONSIS    = Kontrollera konsistens i databas
   SPADOK    = L{s in dokument fr}n fil
   LIST      = Visa ord i ordboken
   SLUT
Ange funktion: HELP
Otill}ten funktion.
...the same menu again...
Funktion: SLUT
IR-SERVICE avslutas
@
```

The signs `| [ {` and `}` stand where the Swedish letters would be. Which letter each one is was
not known.

- An unknown word gives `Otill}ten funktion.` (function not allowed) and the menu again.
- `SLUT` ends the program.

## What does not work yet

- None of the database functions has been tried. They change NOTIS databases, so try them only in
  a copy of the root.
- `SLUT` was only run on sintranx; the run on real SINTRAN III ended with ESCAPE. Real SINTRAN III shows the same menu and
  the same `Otill}ten funktion.`
