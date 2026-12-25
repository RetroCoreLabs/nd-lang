# PED-ENG-J - the ND Program Editor (full screen)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** PED User's Guide, ND-60.121.4 (Norwegian edition: ND-60.148.01).

**What it is for (from the manual):** PED is Norsk Data's full-screen text editor for program and
data files. You type commands on the `PED:` line at the top of the screen (the HOME position) and
edit the text below it.

**Status in sintranx:** the start screen of `LOAD-BINARY PED-ENG-J` is the same as on real
SINTRAN III (lane 2, section 25 of
[the comparison page](../measurements/nd100-instruction-diffs-2026-12-23.md)). Typing text,
writing and reading a file ran on sintranx but have **not been compared with real SINTRAN yet**.

## Where it is

`(SYSTEM)PED-ENG-J:PROG`, `PED-ENG-J:BPUN` and the help file `PED-ENG-J:HELP` in the test root.
The floppy ND-10080J (version J) holds the :BPUN and the :HELP file.

## Start it

Either of these:

```
@PED-ENG-J
@LOAD-BINARY PED-ENG-J
```

You see a three-line head and an empty text area:

```
PED: - ND Program Editor - Version J - 1983-06-30
Line: 1-21  Column: 1-80  Region: MAIN
(..T:.T..T..T.:T..T2.T..T..T.3T..T:.T..T..T.:T..T5.T..T..T.6T..T:.T..T..T.:T..T8
```

The cursor is on the `PED:` line, after the colon.

## Write a small file

1. Press RETURN. The cursor goes down into the text area.
2. Type `FIRST LINE`, RETURN, `SECOND LINE`.
3. Press the Home key. The cursor goes back to the `PED:` line. PED needs the TDV 2200 HOME
   code (octal 035). The terminal's key table gives that code to the PC Home key; in the checks
   behind this page the code was sent straight to the terminal, so the PC key itself is
   **NOT VALIDATED**.
4. Type `W "DOC-PED-2"` and RETURN. The quotes make a new file. PED answers
   `2 lines written (25 bytes)`.
5. Type `E`. PED answers `EXIT ND Program Editor` at once, without RETURN, and you are back at `@`.

## Read the file back

1. Start PED again.
2. On the `PED:` line type `R DOC-PED-2` and RETURN.
3. PED answers `2 lines read (25 bytes)` and the two lines show in the text area.
4. `E` leaves PED.

## Things to know

- `E` acts at once. If you type `EXIT` and RETURN, PED leaves after the `E`, and the rest
  (`XIT` and RETURN) goes to the `@` prompt, which answers `"XIT"` and `NO SUCH FILE NAME`.
  Whether real SINTRAN does the same is **NOT VALIDATED**.
- `W "name"` on a name that already exists answers `- File already exists`. Use `W name` to
  write over an old file.
