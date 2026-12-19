# A security layer for norskdata-ndfs - analysis (2026-12-19)

Design only. Nothing here is built. Ronny asked for this analysis before any caller, access or open check goes
into ndfs: his idea is to keep security, the caller and the access checks in a layer of their own inside ndfs,
checked before any disc I/O, so the file code stays apart from it.

## 1. Why the question comes up now

The S3FS carve (gap page `docs/measurements/s3fs-vs-ndfs-c-2026-12-19.md`) has a growing list of SINTRAN rules
that depend on WHO is asking, or on what else is going on, rather than on the bytes of the pack:

| Rows | Rule | Needs |
|---|---|---|
| 65, 75 | delete and rename need directory (D) access on each version, else 70B | a caller |
| 67 | open picks a version by the caller's access; none fits: 106B or 110B-114B | a caller |
| 74 | adding pages needs append access, else 120B | a caller |
| 76 | the access a user has to a file (GFIAC 057771B) | a caller and the owner's friend slots |
| 52, 68, 70 | open and close raise and lower open counts; a clashing open is refused (105B/155B, 116B/156B) | the opens in progress |
| 57 | delete of an open file is refused, 105B (built: ndfs-c 4132988, reads the count on the disc) | the opens in progress |
| 45 | a write past the reserved pages is refused, 75B (built as a switch: ndfs-c bff2600) | a choice per caller |

None of the four ndfs libraries (C, Python, TypeScript, C#) has a caller today. Every call acts with full rights,
like an operator. Ronny's answer on open counts (2026-12-19): count opens in memory only, and respect the counts
SINTRAN left on the disc.

## 2. What already exists (read in the code, 2026-12-19)

- **The access rule, as SINTRAN works it out** - GFIAC, S3FS 057771B-060146B, NDInsight
  `tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/057771-GFIAC/README.md`. The access
  word (object entry byte 26) has three 5-bit groups: own (bits 0-4), friend (5-9), public (10-14); the bits are
  read, write, append, common, directory. The owner gets the own group. Otherwise, if one of the owner's eight friend
  slots is in use and names the asking user, the answer is the friend group ANDed with that slot's own five bits.
  Otherwise the public group. When bit 3 of the GNFLA answer is clear, everything is cut to read and common.
  NOT VALIDATED in the carve: what GNFLA answers, and exactly how the owner is recognised.
- **The same rule, measured on lane 2, for sintranx's host-folder files** - ndmonlib
  `src/support/mon_file_rights.c`: `mon_rights_for_user` (owner gets the own group and nothing else; a friend gets
  friend AND the friend's letters, which replaces the public group even when smaller; everyone else public), and
  `mon_rights_open_error`, which turns an open access code and the user's group into SINTRAN's open errors (111B,
  106B, 110B, 113B, 112B/114B), each case with its lane-2 run. Friends come from USERS.JSON `ndfs.friends`, not from
  a pack. This is the only measured access code in the family.
- **An unused access helper in three of the ndfs libraries**, from the first commit (22a8451, 2026-05-24):
  TypeScript `ndfs-ts/src/access-control.ts` (`checkAccess`), Python `ndfs-py/src/ndfs/access_control.py`
  (`check_access`), C# RetroIO `RetroIO.Storage.Ndfs/src/Security/AccessControl.cs` (`CheckAccess`). No file
  operation calls them. Their friend rule differs from GFIAC and from ndmonlib: a friend slot REPLACES the file's
  friend group instead of being ANDed with it. ndfs-c has no such helper; it has the friend-slot calls
  (`ndfs_add_friend` and the others) only.
- **A caller already reaches RetroIO's storage** - every `IFileSystemBackend` call (RetroIO.Server.Core) takes an
  `ISecurityContext caller` (RetroIO.Storage.Core): user id, groups, administrator flag, a property bag whose own
  comment names `ndfs.owner` and `ndfs.friends`. `RetroIO.Storage.Ndfs` does not use it (0 uses).
- **Who uses ndfs** (read in the build files): ndtool (the ndfs-c command line); sintranx `src/host/sx_discs.c`
  (disc drives: open, pread/pwrite, set size, delete, rename, update_object); nd100x `template-glass` carries the
  library; RetroCommander.Core references `RetroIO.Storage.Ndfs`; RetroIO serves NDFS packs through its file
  servers (TNFS, COSMOS, management).

## 3. What the layer would hold

1. **The caller** - who is asking: a user name or index on the pack, or "operator" (today's full rights, no
   checks). Optional per caller: SINTRAN-strict quota (row 45), and later anything else a caller may ask to be
   strict about.
2. **The access rule** - GFIAC as above, one function: (caller, file) -> five bits. Pure: reads the access word and
   the owner's friend slots, writes nothing. Includes the GNFLA cut once the carve settles what GNFLA is.
3. **The operation checks** - per operation, which bits it needs and which SINTRAN error it gives: open by access
   code (rows 66, 67, 69; ndmonlib already has the measured table), delete and rename (D, 70B), add pages (A, 120B),
   create (row 72-73 rules on the caller's own directory).
4. **The opens in progress** - per mounted pack, in memory: which caller has which file open in which mode; the
   clash rules of row 68 (105B/155B, 116B/156B); open and close keep the counts (rows 52, 70) in memory. Counts
   SINTRAN left on the disc are respected (a file with a count on the disc is open; row 57 already does this) but
   never raised or lowered by the library.
5. **The quota choice** - row 45's strict mode (today `ndfs_set_strict_quota` on the whole pack) moves to the
   caller: an operator copying files gets the reservation raised, a SINTRAN caller gets 75B.

The layer sits in front of the file code: it answers yes or a SINTRAN error before any page is read for writing or
written; the file code below keeps no notion of who asked.

## 4. Options

### Option A - a caller argument on the checked calls, the layer inside each library (recommended)

A caller object, made once per session (`ndfs_caller_t` in C; a class in Python, TypeScript and C#), and checked
versions of the calls that SINTRAN checks: open, delete, rename, add pages, create, set access. Each runs the layer,
then the existing file code. The existing calls stay as they are and mean "operator".

- C: new `ndfs-c/src/security.c` + `include/ndfs/security.h` (caller, access rule, operation table, open table);
  `filesystem.c` unchanged apart from being called by it. Python, TypeScript: a `security` module each, replacing
  the unused `access_control` helpers. C#: `RetroIO.Storage.Ndfs/src/Security/`, replacing `AccessControl`; the
  RetroIO backend turns its `ISecurityContext` into a caller.
- ndtool: unchanged by default (operator); a `--as USER` option could run a command through the layer.
- RetroIO: one caller per connected session from `ISecurityContext`; several sessions on one pack share the pack's
  open table, so a COSMOS client and a TNFS client see each other's opens.
- RetroCommander: operator by default (a file manager for the person at the PC); a "as user" view could come later.
- sintranx: its disc drives (`sx_discs.c`) make a caller for the logged-in SINTRAN user and get SINTRAN's answers,
  strict quota included. Its host-folder root keeps ndmonlib's own rules; the two should give the same answers, so
  the C layer and ndmonlib can share one test table (the lane-2 cases already in ndmonlib).
- Cost: the largest piece of work - four languages, a test table per operation; about one new source file per
  language plus tests. Nothing existing breaks, because every existing call keeps operator rights.

### Option B - a rules module only; each program does its own checks

ndfs gets only the pure parts (the GFIAC rule and the operation table), and each program calls them before calling
ndfs. No caller object, no open table in ndfs.

- Cost: small in ndfs. But every program (RetroIO, sintranx, later others) writes its own open table and its own
  order of checks, so the rules for opens (rows 52, 68, 70) live in several places and can drift - the same
  problem the three unused helpers already show (written once, each port differs from SINTRAN). Ronny's aim, one
  layer that keeps security apart from the file code inside ndfs, is only half met.

### Option C - one caller per mounted pack

`ndfs_set_caller(fs, user)` beside `ndfs_set_strict_quota`, and every call on that handle is checked as that user.

- Cost: the smallest API change. But a pack handle serves one user at a time: RetroIO, which serves several
  sessions on one pack, would have to open the pack once per session (several writers on one image, each with its
  own copy of the free-page map) or switch the caller around every call. Fits ndtool and sintranx, not RetroIO.

## 5. Recommendation

Option A. It is what Ronny described (security in a layer of its own inside ndfs, checked before any disc I/O), it
is the only option that serves RetroIO's many sessions on one pack, and it changes nothing for the programs that
want operator rights. Build it C first, test-first, with the measured cases from ndmonlib and the carve rows as the
test table, then Python, TypeScript and C#; RetroIO's backend then maps `ISecurityContext` to a caller. The three
unused access helpers are replaced by the layer, not kept beside it (their friend rule is not SINTRAN's) - that
removal is part of this decision and is listed here so it is not done without it.

## 6. Decision (Ronny, 2026-12-19)

- Option A: a caller object, and checked calls that run before any disc I/O, in a file of their own in each
  language. Today's calls stay as they are, with full operator rights.
- A replaces the three unused access helpers (TypeScript `checkAccess`, Python `check_access`, C#
  `AccessControl.CheckAccess`); their removal is approved as part of A.
- Order: after block placement in ndfs-c; test-first, C first, then Python, TypeScript and C#.
- GNFLA bit 3 and the owner match stay stopped by name (a test that fails and says so, never a guessed rule) until
  the carving lane settles them.
- `ndfs_set_strict_quota`, the whole-pack switch, stays for now.
- Wiring RetroIO's `ISecurityContext` to the caller is a later step, for RetroIO's own session.

Open before building:
- GNFLA bit 3 and the owner match (carve, NOT VALIDATED);
- whether `ndfs_set_strict_quota` stays as a whole-pack switch beside the caller's choice, or goes (it is used by
  nothing yet);
- the names of the open modes (row 66, NOT VALIDATED).
