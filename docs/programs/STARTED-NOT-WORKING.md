# Programs that start but do no work yet

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

These programs were started in sintranx as SYSTEM, one at a time, each in a new window. None of them
did a real task. The list says what each prints when started and, where it is plain from that
text, what it needs first. None of them was compared with real SINTRAN III. A program that gets a
real task done gets its own page instead.

**Needs NOTIS or the User Environment running.** Neither runs in sintranx today.

| Program | What it prints when started |
|---|---|
| `(NOTIS)WP-MAIN-N09` | `You must log in via USER-ENVIRONMENT` |
| `(NOTIS)WP-PRINT-N09` | `SPRINT not started.` |
| `(NOTIS)ID-SERVICE-B03` | `NOTIS-ID Service Program. Version B03 JUNE 17, 1987`, then a note that the User Environment error messages do not work |
| `(NOTIS)DS-SERVICE-D04` | `Unknown name (of server or system)`, then `NOTIS-DS Service Program   Version D04` and the prompt `DS(ds) :` |
| `(NOTIS)NOTIS-ID-B06N` | a full-screen NOTIS-ID information page (in Norwegian) |
| `(USER-ENVIRONMENT)UE-LOGIN-C03` | `Security check ...`, then `User Environment is not running  -  Contact your System Supervisor.` and the user is logged out |

**Needs a file or user that the test root does not have.**

| Program | What it prints when started |
|---|---|
| `(GAMES)MAKE-DUNGEON` | `Klarte ikke } }pne TEKST-FIL:DUN` ("could not open TEKST-FIL:DUN") |
| `(OTS-CRS-SOURC-1)IDB-SIMULATOR` | `Error when opening PICASSO database`, `File = PICASSO-DABAS:DATA`, `NO SUCH FILE NAME`, then it ends |
| `(OTS-CRS-SOURC-1)CODPRO` | asks for a description source file (default `(OTS-CRS-SOURC-1)PD-COND-TAB:SYMB`) and a description data file (default `(OTS-CRS-SOURC-1)COMPO-DESC-DATA:DATA`) |
| `(NOTIS)IR-SPADOK-SW-G03` | `- L[SNING OCH LAGRING AV TEXTFIL SOM DOKUMENT I DATABASEN -` and the question `Textfil:` |

**Full-screen programs.** They draw a form for a screen terminal; they were not driven further.

| Program | What it prints when started |
|---|---|
| `(ND-OPERATIONS)OE-REGIST-A00` | an `OE-REGIS` banner and a list of the operations it can do |
| `(ND-OPERATIONS)OEF-FUNCT-A00` | a menu: `Velg den funksjonen du |nsker. Trykk SLUTT for } g} ut av programmet.` ("Choose the function you want. Press SLUTT to leave.") |

**Stops with an error.**

| Program | What it prints when started |
|---|---|
| `(USER-ENVIRONMENT)UE-ST-LAMU-C01` | `ERROR 00 AT     15; ILLEGAL MONITOR CALL` and `342`. The cause is not known yet. |

**Prints nothing, or ends at once.** These print nothing for 8 seconds, or go straight back to `@`.
ESCAPE gives `USER BREAK AT` with the address shown, where there is one.

| Program | What happens |
|---|---|
| `(NOTIS)WP-EDITOR-N09` | waits; `USER BREAK AT      54B` |
| `(NOTIS)WP-CMD-N09` | waits; `USER BREAK AT      22B` |
| `(NOTIS)DRAW2-B04` | waits; `USER BREAK AT      23B` |
| `(NOTIS)WP-IO-N09`, `(NOTIS)ID-UTIL-B04N`, `(NOTIS)DRAW1-B04`, `(NOTIS)DRAW3-B04`, `(NOTIS)BG-RAST-C04` | nothing |
| `(USER-ENVIRONMENT)UE-FUNC-NO-B01` | waits; `USER BREAK AT  113566B` |
| `(USER-ENVIRONMENT)UE-MCONV-NO-B00` | waits; `USER BREAK AT  111470B` |
| `(USER-ENVIRONMENT)FILE-MAN-PRI-B00`, `UE-MEUTIL-NO-B01`, `UE-LOGIN-NO-B00`, `UE-MEMAIN-NO-B01` | nothing |
| `(USER-ENVIRONMENT)UE-PMAN-NO-B00`, `UE-RUN-NO-B02` | back to `@` at once |
| `(ND-OPERATIONS)OEP-PERFO-A00` | `> Loading Control Store`, `> Loading Swapper`, then back to `@` |
