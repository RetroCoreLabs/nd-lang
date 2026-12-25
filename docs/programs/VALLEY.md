# VALLEY - an adventure game

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** an adventure game. You make a character of one of five types and move it
about a map drawn on the screen, collecting treasure and fighting.

**Status in sintranx:** a new character can be made and the map shows. Not played further. Not
compared with real SINTRAN III.

## Where it is

`(GAMES)VALLEY:PROG` in the test root.

## Start it

Log in as `GAMES` (empty password), type `SET-TERMINAL-TYPE ,93`, then `(GAMES)VALLEY`. Answer
**one question at a time**: wait until each question is on the screen before you type.

1. `Do you wish to enter an old character?` - type `N` and RETURN.
2. `Character name?` - type a name and RETURN. A list of types follows: Wizard 1, Thinker 2,
   Barbarian 3, Warrior 4, Cleric 5, and `KEY 1-5`.
3. Type a digit, for example `1`, and RETURN.
4. `Do you wish to play the large version?` - type `N` and RETURN.

The map is drawn, with the lines `Treasure`, `Experience`, `Turns`, `Combat str`, `Psi power`
and `Stamina` under it, and the question `Safe on path ..... Which way?`.

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Nothing is known to be wrong, but moving about the map has not been tried.
