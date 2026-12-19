# A file made in another user's area, lane 2 (2026-12-19)

The question (sintranx BUGS S111, the owner's answer 2026-12-19: "measure real SINTRAN first and copy it"): when
user A makes a file in user B's area, what does SINTRAN III keep of A in the file's object entry, and in whose
object block does the entry go?

## The run

Lane 2 (SINTRAN III VSX/500 L on nd100x, a private copy of the reference pack), `tools/image/lane2-commands.sh`,
work user SYSTEM. Typed, in order:

- as SYSTEM: `CREATE-USER LANEBA`, `CREATE-USER LANEBB`, `GIVE-USER-SPACE LANEBA,200`, `GIVE-USER-SPACE LANEBB,200`;
- logged in as LANEBB: `CREATE-FRIEND LANEBA`, `SET-FRIEND-ACCESS LANEBA,RWACD`;
- logged in as LANEBA: `CREATE-FILE (LANEBB)AFILE:DATA,0`, `CREATE-FILE (LANEBB)AFILE2:SYMB,1`,
  `LIST-FILES (LANEBB)A,,`, `FILE-STATISTICS (LANEBB)AFILE:DATA,,`.

An earlier try with `SET-FRIEND-ACCESS LANEBA,RWAC` (no D) gave `NOT DIRECTORY ACCESS` for both CREATE-FILEs and
made nothing. With RWACD both were made, printing nothing:

```
FILE 0 : (PACK-ONE:LANEBB)AFILE:DATA;1
FILE 1 : (PACK-ONE:LANEBB)AFILE2:SYMB;1

FILE 0 : (PACK-ONE:LANEBB)AFILE:DATA;1
           PUBLIC ACCESS : NONE
           FRIEND ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
           OWN ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
           OPENED 0 TIMES
           CREATED 09.35.44  DECEMBER 16, 1988
           0 PAGES , 0 BYTES IN FILE
```

## The pack afterwards

Read with ndtool (`--stat`, `--objblocks`, `-u`) and the 64 bytes of each object entry (norskdata-ndfs ndfs-py), in
octal words. User indexes: LANEBA 9, LANEBB 10.

```
AFILE:DATA   index 2560 (005000B)
  100000 040506 044514 042447 000000 000000 000000 000000 000000 042101 052101 005000 005000 001777 000000 000000
  000000 005000 000000 000000 115440 114354 000000 000000 000000 000000 000000 000000 177777 177777 000000 000000
AFILE2:SYMB  index 2561 (005001B)
  100000 040506 044514 042462 023400 000000 000000 000000 000000 051531 046502 005001 005001 001777 000020 000000
  000000 005001 000000 000000 115440 114356 000000 000000 000000 000000 000000 000001 177777 177777 000000 102027
```

- Both entries are in LANEBB's object block: index 005000B and 005001B are user 10, slots 0 and 1. LANEBB has
  "Files in use: 2", LANEBA "Files in use: 0".
- The words that hold an object index (11, 12, 17) hold the file's own index. LANEBA's index (9, or 004400B as an
  object block) is in no word of either entry.
- The pages are charged to LANEBB: `-u` gives LANEBB "Used: 2", LANEBA "Used: 0".

**So:** the file is LANEBB's in every way the entry shows; SINTRAN keeps nothing of the user who made it. The
creator is not on the disc.

Not measured: whether something outside the object entry (a log, the user entry's own words) notes the maker.
