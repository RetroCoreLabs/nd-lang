# The operation code of an operator entry in PLANC-500 G: the 73 read sites

Read 2026-12-13 from `nd500/planc-500-g00.asm` and the data part of `nd500/planc-500-g00.dom`
(data address `08000000+x` is file offset `27000H+x`). The operation code is bits 20-25 of the word
at +24H of an operator (symbol) entry, read with `getbf r.0x24,$0x14,$0x6`. Strength is bits 26-29
of the same word (PLAN K4 item 4).

## Codes, from every predeclared entry

Scan of the whole data part for entries (name at entry+0AH, followed by the word `0801xxxx`; code word
at entry+24H). Entries with the code:

| Code | Entries | Code | Entries |
|---|---|---|---|
| 00 | TRUE, FALSE, NIL, ERRCODE, FORCE, CONVERT, type words, `*EL..` internals | 1B | **RETURN** (entry `08013E1E`, word `05B00000H`) |
| 01 | =: | 1C | ERRETURN (`08013E4E`, word `05C00000H`) |
| 02 | :=: | 1D | INSERT |
| 03 | + (5 entries), ++ | 1E | APPEND |
| 04 | - (5), -- | 1F | REMOVE |
| 05 | * | 20 | MININDEX |
| 06 | / | 21 | MAXINDEX |
| 07 | - (a second set of 5, form not read) | 22 | DIMCONST |
| 08 | MOD | 23 | NEW |
| 09 | ABS | 25 | SIZE, BIT_SIZE, BIT_POSITION |
| 0A | SHIFT | 27 | OUTPUT, INPUT, OPEN, CLOSE, BLOCKSIZE, FILESIZE, MARKSTACK, MONITOR_CALL |
| 0B | XOR | 28 | ASSERTFALSE |
| 0C | AND | 29 | IND |
| 0D | OR | 2B | (no predeclared entry; written by `080074F0`, see below) |
| 0E | NOT | 2C | ERRETURN, a second entry (`08013E7E`, word `06C00000H`) |
| 0F-14 | > < = >= <= >< | 2D | ARRAY |
| 15 | BIT | 2E | "," |
| 16 | NBIT | 2F | ":" |
| 17 | IN | 30 | BIT, a second pair of entries |
| 18 | NIN, NIP | 31 | SUCC |
| 19 | ADDR | 32 | PRED |
| 1A | "." | 33 | DISPOSE |
| | | 34 | ** |

**1BH is settled: it is RETURN.** The code at `08007483`-`080074F0`, which runs at a routine
declaration, copies the entry that the pointer at `08011470` names (`08013E1E`, RETURN) to a new
entry (`0800B5AB`, result in `08008E7C`). When the routine depth `08008E38` is above 1, it writes
code 2BH into that copy. So 1B is RETURN in a routine at the outer level, and 2B is the RETURN copy
made for a routine inside a routine. 1C/2C are the two ERRETURN entries. Which ERRETURN form gets 2C
is not read.

## The 73 read sites

"Routine" is the nearest `ents` above the site.

| Site | Routine | Test | What follows |
|---|---|---|---|
| 08005EA2 | 08005D6C | kind 4 symbol, code 0D (OR) | call 0800BF1A; not read further |
| 08006861 | 080063D4 (declaration) | kind 4, code 08 (MOD) | 0800D669, then ILLEGAL SYNTAX (descriptor 08009AD4) when 08008E44 = 0; not probed |
| 0800926F | 080091EB | class B symbol, code 04 ("-") | copies 08008FA8 to 08008FA4; not read |
| 0800A33B, 0800A3BF, 0800A422, 0800A7E4, 0800A814, 0800A867 | 0800A1BA (version selection) | 17/2E/2F; 6/8 (/ MOD); 11/14 (= ><); 0A (SHIFT); 3..6, 8 (+ - * / MOD); 4 ("-") | picks the operator version by operand types |
| 0800AA48, 0800AAFD, 0800ABAD | 0800AA14 | 17 (IN), 2E (","), 2F (":") | ":" with operand types 4/7 not equal: ILLEGAL DATA TYPE (0800A138); not probed |
| 0800D151, 0800D186 | 0800D12E | 2E, 2F | ":" pair walked with 0800D0EB; otherwise ILLEGAL SYNTAX (0800A3F4); not probed |
| 0800D496 | 0800D33C (expression statement) | 01, 02, 1B, 1C, 2B, 2C, 27, 1D-1F, 33, 30 | these store a value; any other code: WARNING EXPRESSION DOES NOT STORE A VALUE (0800A430). Reached only for a class 1 node with bits 16-18 of +4 of the entry 0 (0800D478-0800D48F) |
| 0800D874 | 0800D69F | 2E on the entry in 08008F44 | sets a flag b.54 |
| 0800DB87, 0800DC95 | 0800DB70 | 2E, 2F | an array with more than one dimension: MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE (0800A4B4); built in the IN routine |
| 0800F262, 0800F401, 0800F60E, 0800F64F, 0800FB62 | 0800E416 (expression reader) | 2F; 17; 2E/2F; 01; 2F | ":" -> class 0DH and 080105EF; IN -> 080111E7; a store with a "," or ":" left operand: ILLEGAL SYNTAX (0800A704, built, K4P237); =: ; class 1 not ":" -> ILLEGAL DATA TYPE (0800A740) |
| 080100F6 | 08010075 (index reader) | 01 | sets b.60 |
| 08010629 | 080105EF | 2F | both ends through 0800FEC8; otherwise ILLEGAL SYNTAX (0800A9BC); not probed |
| 08010778 | 0801076E | 17, 2E, 2F | branches by code |
| 080109A1, 08010A33, 08010B4C, 08010BB7, 08010CAD | 0801097A (operator routine) | 0; 20 (MININDEX); 0; 2E/17/2F; 15/16/30 (BIT NBIT BIT) | code 0 = no operation; MININDEX reader; BIT forms |
| 08010D05, 08010D68 | 08010CFD | 0; equal to a table word | not read |
| 08011263, 08011305 | 08011249 (IN) | 2E, 2F | walks "," and ":" lists (built, K4P161-K4P166) |
| 0801160C, 08011620 | 0801157F | 3-5, 6 | not read |
| 08011826, 0801188B, 08011995, 080119CF, 08011AA8, 08011C0A | 080116EF (tree walker) | 0F-18; 1B/2B; 23; 23; 3-5; 23 | comparisons marked; RETURN with a value (+0E not 0) goes to 080114DE / 08012A16; NEW |
| 08011C7B, 08011CD7, 08011CFA, 08011E66, 08011E9A | 08011C37 | 1/2/0B; jump table (08011CDE); 0F-14; 23; 23 | not read |
| 080127FC, 08012812 | 080123E4 | 01; 1A/2D ("." ARRAY) | not read |
| 0801474D, 080148EB | 08014733, 080148E0 | jump table 0800BF18; value kept | code generator |
| 080181AA to 08018819 (13 sites) | 08018193 (generator) | code-0F; 15/16; 16; 17/18; 17; 17/18; 18; 11-13 (3 sites); 11; 12/0F; 13/10 | code generator, comparisons and IN/BIT |
| 0801936D, 08019380 | 08019362 | 20, 21 | MININDEX / MAXINDEX |
| 0801944B, 08019462, 08019479, 0801953E | 08019440 | 1D, 1E, 1F, 1D | INSERT / APPEND / REMOVE library entry |
| 08019A4F | 08019A44 | 31 (SUCC) | 1, else 3F |
| 0801BBF0 | 0801BBDB | value kept | code generator |

Total 73 sites (every site of `getbf r.0x24,$0x14,$0x6` in the listing).

## Probes for site 0800D496

Statements that are only ADDR(q), SUCC(q), PRED(q), IND(ip) (codes 19, 31, 32, 29: not in the list
at 0800D496): dcl/K4P257-K4P260. The results are in the PLAN K4 row.

## Why ADDR and IND do not reach the list (instruction traces, 2026-12-13)

Traced on PLANC-500 G under nd500x (`TRACEF`), the statement of each probe through `0800D402`-`0800D4E9`.
The result node is in `08008F44` (a node of kind 4 is unwrapped to its +0EH); node kind is bits 24-27 of
node+4, the entry is at node+6, the entry class is bits 28-31 of entry+4.

| Probe | Statement | Node kind | Entry, class | Path | G and F |
|---|---|---|---|---|---|
| K4P257 | `ADDR(q)` | 6 | ADDR, 0BH | `0800D458` to `0800D478`, kind not 1 at `0800D481`: end | nothing |
| K4P260 | `IND(ip)` | 7 | ip (`08016AF4`), 8 | class not 0BH: warning at `0800D45C` (`0800A424`) | WARNING |
| K4P262 | `IND(ADDR(q))` | 7 | ADDR, 0BH | as K4P257 | nothing |
| K4P263 | `SIZE(q)` | 0 | class 4 (a constant) | as K4P260 | WARNING |

Not traced, only measured (G and F the same): K4P261 `ip` WARNING; K4P264 `IND(rp)` (a record pointer) WARNING;
K4P265 `IND(rp).a` WARNING; K4P266 `MININDEX(stack)` EXPECTS "," ILLEGAL SYNTAX ")" and ILLEGAL SYNTAX ")";
K4P267 `BIT_SIZE(q)` WARNING; K4P268 `ADDR(stack)` nothing. The descriptors `0800A424` and `0800A430` both
point at the text `08009083`, so the two warning sites print the same line.
