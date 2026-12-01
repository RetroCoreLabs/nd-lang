# Plan: a modern SINTRAN on a host OS

Next: finish steps 1 and 2 of `plan-sintran-state.md` (a record per running program, a record per user), then measure on lane 2 the login and terminal rules in section 5.

## 1. Goal

One app on Windows, Linux and macOS that behaves like one SINTRAN III system:
- several users and several programs at the same time;
- each running program on its own host thread;
- users log in over TCP as terminals, as the shells allow today;
- a new desktop UI in which every console window is one more terminal;
- a window that holds several terminals can open a new window or start a program as another user, after giving that user's name and password.

It is built on what exists: the nd100x and nd500x CPUs, ndmonlib for the MON calls, USERS.JSON for users, and .xat side files for file rights and parity.

## 2. What exists today (start point)

| Part | Today | Limit |
|---|---|---|
| nd100x `--shell` | one program in one 2 x 64K word area | one user, one program per process |
| nd500x `--shell` | one domain | the telnet server takes one client only |
| ndmonlib | MON calls, shared file layer, .xat rights and parity | state was kept in globals; being moved into per-program and per-user records (`plan-sintran-state.md` steps 1 and 2) |
| Users | USERS.JSON, kept apart from RetroIO's user list (owner decision) | no login over TCP with a password check per terminal |

## 3. Shape (owner decision 2026-12-01)

- **The SINTRAN part:** one owner of all shared state: the file system and open files, reservations, the user list, the program table, terminals and the clock. It handles MON calls one at a time, as SINTRAN does.
- **Program threads:** each running program is a host thread with its own CPU state (an ND-100 area, or an ND-500 domain). A MON call is handed to the SINTRAN part in a thread-safe way, and the thread waits for the answer.
- **Terminals = background programs:** every terminal is what SINTRAN calls a background program (BAKnn): a terminal number, its terminal record, login, and its own command processor. The kinds of terminal are:
  - a TCP login;
  - a console window in the app;
  - one terminal inside a window that holds several.
- **RT programs:** programs with no terminal are threads too. This is what XMSG would need later. XMSG stays on hold until the owner says otherwise.

## 4. Points to settle (pushback)

1. **Impersonation uses SINTRAN's own login.**
   - A new window or program as another user goes through the same login path as a TCP terminal: name and password, checked against the user list. One way in, one set of rules.
   - Starting a program as another user WITHOUT the password is a SYSTEM right on real SINTRAN. It is measured before anything is built.
2. **One command processor per terminal.** Each terminal keeps its own command state (user, mode, open files, current directory). Nothing is shared between terminals.
3. **ND-100 and ND-500 in one app.** Real SINTRAN runs ND-500 programs from an ND-100 terminal. Design for both kinds of CPU; build one first.
4. **Time comes from the SINTRAN part.** Time slices, waiting for terminal input and the reservation queues are decided by the SINTRAN part, never by the host's scheduler, or programs that depend on timing behave differently.
5. **The UI is a client.** A window talks to the SINTRAN part through the same terminal interface a TCP user gets. The app's MCP server runs inside the app on a fixed TCP port (owner rule) and drives the same live state.
6. **Language and place.** The CPUs and ndmonlib are C. RetroIO, RetroServer and the desktop apps are C#. Where the app lives, and in which language, is the owner's decision; it is not settled.

## 5. Measure on lane 2 first

Lane 2 is real SINTRAN III on nd100x.

| What | Why |
|---|---|
| Login sequence and failure codes | the one login path for TCP, windows and impersonation |
| How terminal numbers and background programs are given out | terminal records |
| What one user may start as another (SYSTEM, and other users) | impersonation rules |
| Command processor state per terminal | what each terminal keeps |
| Time slices and the waiting order for terminal input | fairness between threads |

## 6. Order of work

1. Records per program and per user (`plan-sintran-state.md` steps 1 and 2; in progress).
2. The measurements in section 5.
3. The SINTRAN part with the MON call hand-over. Its first test is two programs on two threads in one process.
4. Several users over TCP, with a login per connection, without a UI.
5. The UI: a console window as one more kind of terminal, then a window that holds several terminals, then opening a window as another user.

## Owner decisions, 2026-12-01

- The whole app is written in C: the SINTRAN part, the threads, the MON calls and the UI, with a C toolkit.
- It gets its own new repository, which uses nd100x, nd500x and ndmonlib as parts.

