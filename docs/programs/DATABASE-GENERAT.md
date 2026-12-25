# DATABASE-GENERAT - the PICASSO standard database service program

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. It belongs with the PICASSO programs (see
[PICASSO-COMPILER](PICASSO-COMPILER.md)).

**What it is for:** it opens the PICASSO database file `PICASSO-DABAS:DATA`, sets it up if it is
new, and shows how full it is. It then takes commands at the `=>` prompt. Which commands is not
known.

**Status in sintranx:** it sets up an empty database file and gives its prompt. The three counts
print blank. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)DATABASE-GENERAT:PROG` in the test root.

## Use

As SYSTEM, make an empty database file first, then start the program:

```
@CREATE-FILE PICASSO-DABAS:DATA,0
@DATABASE-GENERAT

               -------------------------------------------
                PICASSO standard database service program
               -------------------------------------------
Database file not previously initialized
--Initializing--
               Database file successfully opened
               Number of records in file............
               Number of defined process variables..
               Symbol table usage...................  %
=>HELP
COMMAND: ?
No matching commands for ?
=>EXIT
@
```

- `HELP` asks `COMMAND:` (help on one command). `?` is not a command name.
- `EXIT` leaves the program.

## What does not work yet

- **The three counts print blank** (records, process variables, symbol table use). Why is not
  known: it may be what the program prints for a new, empty database, or a value sintranx does not
  give it. NOT VALIDATED against real SINTRAN III.
- No command apart from `HELP` and `EXIT` is known, so nothing has been put in the database.
