# MON 241B NewUser with a project password, on lane 2 (2026-12-09)

Who and where: the nd-lang session (an AI session) in WSL. Lane 2 = SINTRAN III VSX/500 L on nd100x with its
emulated ND-5000; no real ND hardware. `tools/image/lane2-nd100.sh` on a private copy of `ND5000.IMG`, logged in
as SYSTEM on the console (terminal 1). Probe `tools/image/nd100-probes/MONNP.MAC`, assembled with the real
FMAC-1408D (0 diagnostics) and loaded with BRF-LINKER-C01. Each case once.

## 1. Why: how the programs call it

The programs sweep of sintranx (nd-lang `src/docs/not-implemented-stops.md` in the sintranx repository) stopped 17 installation programs at
ndmonlib's "NewUser (241B) with a project password was not measured". A headless sintranx run with `--mon-log`
(test root copy, user SYSTEM) showed the same call in all 17: A 0, X and T the same address, the text there
`SYSTEM'`. So the programs switch SYSTEM to SYSTEM, and the project password is the user name's own text.

| Program | Call | Registers in |
|---|---|---|
| ADA-INST-DD-A00, INSTALL-ADA-A00 | #18 | A 0, T X 000460B |
| NEW | #4 | A 0, T X 000027B |
| the other 14 | #14 or #15 | A 0, T X 000263B |

## 2. Project passwords are the accounting system's

SINTRAN III System Supervisor (ND-30.003.7) chapter 9: background projects and their project passwords are in
`PROJNAM:DATA`, made by INIT-ACCOUNTING and the ACCOUNTING program's CREATE-BACKGROUND-PROJECT; one project may
have an empty password. The SINTRAN III Reference Manual (ND-60.128.5), ENTER: "A background accounting project
defined in the file PROJNAM:DATA". A project password does not belong to a user, so there is no case "a user
with a project password" to measure.

The pack: `ndtool -t ND5000.IMG` lists no `PROJNAM`, `ACCOUNTS` or `ACCRT` file; background accounting was
never initialised on it.

## 3. Results (SYSTEM logged in, no background accounting)

X the name, A the password word, T the project password. RONNY has password word 0 on the pack.
`S` = skip return (P+2), `N` = P+1; the number is A after the call, octal. Typed in this order:
A U O B O C U O D E F G O H O U N.

| Case | Name, word | Project password (T) | Answer |
|---|---|---|---|
| A | SYSTEM, 0 | T = X (`SYSTEM'`) | S 2 |
| B | SYSTEM, 0 | `XYZ'` | S 2 |
| C | RONNY, 0 | `XYZ'` | S 0 |
| D | RONNY, 1 (wrong) | `XYZ'` | N 60 |
| E | NOSUCH, 0 | `XYZ'` | N 47 |
| F | RT, 0 | `XYZ'` | S 1 |
| G | RONNY, 0, called right after F (the user is RT) | 40 letters and `'` | S 0 |
| H | RONNY, 0 | `'` (empty) | S 0 |
| O | 242B OldUser, each time | - | S 0 |
| U | 214B with T 0, A 0 | - | N 250 (not its form, as on 2026-12-02) |

So with no background accounting the project password changes nothing: every answer is the one measured on
2026-12-02 with an empty project password (`sessions-2026-12-02.md` section 4). The wrong user password gives
060B whatever the project password.

Case G: after a NewUser from SYSTEM to RT, a NewUser by the program (now user RT) to RONNY was taken (S 0). On
2026-12-02 a NewUser by SYSTEM after a NewUser to LANE3 gave 025B.

## 4. Not measured

- 241B with background accounting initialised and started (`PROJNAM:DATA` with projects): a right and a wrong
  project password, and the error code. The error list has 321B "Wrong project password"; not measured for this
  call. Needs the ACCOUNTING product (ND-10315) installed on a lane-2 pack.
- A caller logged in as RT (not reached by NewUser); a caller that is RT by NewUser asking for SYSTEM.
- 241B from an ND-500 program.

## 5. What was built

ndmonlib `src/handlers/mon_241B_NewUser.c`: the project password is read and not checked (ndmonlib has no
background accounting); RT reached by a NewUser from SYSTEM may call NewUser again, to SYSTEM it stops by
name. Tests in ndmonlib `test/unit/test_sessions.c`, failing first. ndmonlib `docs/BUGS.md` M105 holds what is
open. The YAML `241B_NewUser.yaml` (ndmonlib `metadata/calls`, NDInsight `Developer/MON/calls`) names this file.

## 6. The 17 programs before and after

Headless sintranx (`--mon-log`, user SYSTEM, one terminal, a fresh copy of the test root each time), the 17
programs typed one after another.

| | ndmonlib | Result |
|---|---|---|
| Before | working tree at da95443 | all 17 stop at "NewUser (241B) with a project password was not measured" |
| After | 1f579b3 (working tree at f6f1693) | 241B gives skip, A 2 in all 17; NEW ends; the other 16 stop at 70B CallCommand `SET-FILE-ACCESS` ("not one ndmonlib carries out here") |
