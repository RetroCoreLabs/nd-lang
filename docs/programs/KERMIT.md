# KERMIT - NTH Kermit for the ND-10/100, version 3.1e

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. A search of NDInsight and of the local sintran.com copy for "Kermit" found
no manual. The floppy catalogue lists a `KERMIT:DOC` file (see below); it was not read.

**What it is for:** sending and receiving files over a terminal line with the Kermit protocol.
This comes from the program's own command list (SEND, RECEIVE, STATISTICS), **not from a
manual**.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (section 21 of
the comparison page (`docs/measurements/nd100-instruction-diffs-2026-12-23.md`)). The commands below
ran on sintranx but have **not been compared with real SINTRAN yet**. No file was sent or received.

## Where it is

`(KERMIT)KERMIT:PROG` in the test root. That is the only Kermit file there.

**The missing help files.** On HELP, Kermit's monitor-call log shows it opening, in this order,
and each open failed: error 56B for the SYSTEM and own-user names, error 47B for the `(HELP)`
names:

| File it opens | Tried as |
|---|---|
| `KERMIT:HELP` | `(SYSTEM)KERMIT:HELP`, `(HELP)KERMIT:HELP`, then the user's own `KERMIT:HELP` |
| `KERMIT:HLIB` | `(SYSTEM)KERMIT:HLIB`, `(HELP)KERMIT:HLIB`, then the user's own `KERMIT:HLIB` |
| `PASCAL-ERR` | named in the message `CONTFILE: Failed to open PASCAL-ERR` |

Where they are in the floppy catalogue (`catalog/floppies.json` in the software archive), all
under FLOPPY-USER:

| File | Floppies (volume name, image md5) |
|---|---|
| `KERMIT:HELP` and `KERMIT:HLIB` | KOM (0f9be52d61f157cc32bf2c96fa55a39e); FLOPPY, the NTH-Kermit image (101f51540b0ab5eb162bf54f28e4ebfc); NORA-UIO (86791f282d6b8920f541cd0b9a4c762e) |
| `KERMIT:DOC` | FLOPPY (101f5154...) and NORA-UIO (86791f28...) |
| `PASCAL-ERR-...:SYMB` | ND-10076 I and J, ND-10133 J and DNF. Whether one of these is the file Kermit wants is not known: the catalogue names have a version after `PASCAL-ERR` |

Whether HELP works once `KERMIT:HELP` and `KERMIT:HLIB` are put under SYSTEM was not tried.

## Start it

```
@(KERMIT)KERMIT
NTH Kermit for ND-10/100 Version 3.1e
Kermit-ND>
```

## Commands that were run

| You type | You see |
|---|---|
| `?` (no RETURN needed) | `Use one of the following:` and EXIT, HELP, QUIT, RECEIVE, SEND, SET, STATISTICS |
| `STATISTICS` | `No transaction has been made yet.` and six lines of zero counts |
| `EXIT` | the `@` prompt |

## Things to know

- `HELP` stops the program, because its help file is not in the test root:
  `ERROR : Can't open help file.`, `ERROR : Can't open library file.`,
  `CONTFILE: Failed to open PASCAL-ERR`, `NO SUCH FILE NAME`, ` IN LINE 230`, ` AT ADDRESS 153641`
  and `@`. The help files are not in the test root. Whether real SINTRAN stops the same way without
  them is not known. Use `?` instead.
