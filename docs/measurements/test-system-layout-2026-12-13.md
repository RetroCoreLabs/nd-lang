# Test sintranx install plan, 2026-12-13

The owner's test sintranx (`~/sintranx-test/root`) held 829 files in SYSTEM on 2026-12-13: every program copied off the ND disc images on 2026-12-09, many in several versions. This page is the plan to rebuild it as a real SINTRAN disc is laid out, with ONE version of each program, installed and tested phase by phase. The Norsk Data files stay outside every repository; this page only names them.

**Next (25 Dec, night):** m12 nearly built (nd500x, nd100x pinned and green; sintranx waits on one failing test). Batch 9 / m13 queued: ndmonlib 961232d (COBOL 144B, empty "()" = own user), the "continue" debugger fix, MCP arrow keys, the S125 domain fall-back. Real SINTRAN boots 15-17 done (S125 measured: the domain starts with no :DOM); boot 18 running, then 19, 20, a second FORTRAN500 boot. Found: four program files damaged by the 2026-12-09 root copy (Q93). Questions Q61-Q93 open. **Earlier (late evening):** batch 8 handed to a fresh core lane (ndmonlib 9c910fa with 77B, all 4 CI green; nd100x shell debugger fix found, D14 "continue does not start a held program" for batch 9). Working end to end on m11: FTN-2090I, FORTRAN-100-F02, PLANC-100-A-I01, CC-100-A, MAC-1628C/MAC-1415C, ASSEMBLER-500 (on a root with description files). Real SINTRAN: boots 12 and 12b done (144B cases, M50F); boot 14 running, then 15, FORTRAN500, M2MT, KALENDER (SMD0-L), F02, GRAFS. 144B built test first, in its gate. New stops: COBOL-500 413B (probe M2G4X queued), KALENDER missing page (Q90). Root gaps, not faults: NORTX-SEM, AD-SETUP, five RT segments. Questions Q61-Q90 open.

**Earlier Next (25 Dec, 05:10):** every round-60 row is now sorted against lane 2: 0 new differences; known ones are
P2-2 (ESCAPE in 5 loop rows), F32-MAC/DMAC (start registers, M99 open: values are S3CP's leftovers, carve
running), the rest setup, missing installs (Q76) or parked with XMSG. Phase 3 stops being probed in boot 8a/8b:
317B DEFINE-ESCAPE-CHARACTER (blocks 7 installers), 317B LIST-FILE (UE C03), 221B pages (NOTIS-IR), short
user names at @. Batch 5 (ndmonlib 87544ef): nd500x and nd100x green, sintranx checking. Lane-2 queue:
instruction lane (running, boot 7 of 11), ND-500 lane, then MON lane low (assemble 10 probes, boots 5b-8b).

**Earlier Next (25 Dec, 04:00):** round 60 kinds: 102 start, 57 print nothing, 29 subsystem parts (real SINTRAN loops on them too; their 11 main programs all start or give real SINTRAN's answer by name), 24 stop on a file, 22 SINTRAN error, 17 END OF FILE at load (at least 3 are damaged copies in the root, Q78), 2 parts not built. Compilers that compile, link and run on m8: PLANC-100 C/F00/I01, BASIC-H00, FTN-2090H, COBOL A, FORTRAN-100-A, E-FORTRAN-100, PLANC-500, ASSEMBLER-500, CC-100-A (how-to pages in docs/programs). Open: SIMULA (222B, probe M222A in boot 8a); NOTIS blocked on disc pages (Q79) and the UE session; missing installs (Q76). Pin batch 4 done (sintranx 9ea0ad4); m9 being checked; batch 5 next on ndmonlib a84a84f. Lane-2 queue: ND-500 lane, instruction lane (18 NOTIS rows, 4 no-MON rows, WERRA dump), then MON lane low boots 5b, 6, 7, 8a, 8b.

**Earlier Next (round 25):** Phase 2 from the "Phase 2 work list" (round 25) in [mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md): MON lane 1 (below 200B) starts with 60B N500M (5 rows), 65B (4 rows), 142B (3), 44B (2). PICDISP-07/08/09 now get past 122B and 201B and stop on their own HDLC messages: run them on lane 2 to compare, and measure 201B with their sizes (USize 6). INSTALL-UNIQ stops on the disc's device name (BUGS M153, questions 21/22). Rounds 23 and 24 changed no row; round 25 moved NFS-PLACE-FS/PC/PM-A00 to "starts" (they now end at NO SUCH USER NAME IN MAIN DIRECTORY), and the SYSTEM log-in now stops at N500M function 23B. Question 27 is done: with ndmonlib f923689 (r24) DSDS and DSBS from DS-LOAD-SW-D04 are there after a sintranx restart (round 24 section). NOTIS rows now reach the UE server and SPRINT (WP-MAIN-N09, NOTIS-DS-SW-D04, WP-PRINT-N09, SSY-SERVER-A05): the next NOTIS step is the User Environment install (question on UE-RUN below). The 50 rows in the 27B/323B loop: open point is ESCAPE timing (question 24). Counts: round 25 below.

**Status, night of 2026-12-24** (what each lane reported; only the items marked "checked" were checked by the core lane):
- MON lane low's lane-2 boot 3: a reopen gives 101B; 133B from an ND-100 program of SYSTEM gives ILLEGAL MONITOR CALL
  / 133, built in ndmonlib de3b177 (checked: the commit is there; its CI is NOT green yet, "Documentation site" and
  "YAML copies equal" failed, so it is not pinned); RG texts 69 and 72 measured; what 251B answers with A = 3 is
  still unknown.
- The Ada installer's COPY-FILE onto ADA-COMMON's file works on lane 2 (checked: WSL `~/app-keep/l2cf/transcript.txt`,
  `COPY-FILE (ADA-COMMON)ADA-INST-DD-A00:PROG (SYSTEM)ADASRC:PROG` gives `@` with no error, and FILE-STATISTICS then
  shows the file opened for write). So ndmonlib M221's open case has its lane-2 answer.
- Instruction lane, round 2: 14 the same as lane 2, 13 differ, 23 not run; round 3 is running.
- Pins: ndmonlib 0398972 is pinned through nd500x 440695d and nd100x 9e7922f (CI green, checked); sintranx is being
  pushed; test build `~/m7-sxpin` is being built from it.

## Living plan (from 2026-12-17; this page is the plan)


### Checked 2026-12-17 (facts this plan is built on)
- **ndmonlib CI on 48cbf92**:
  - "YAML copies equal" fails: one call file differs between NDInsight and ndmonlib `metadata/calls`.
  - "MON book" and "Documentation site" both fail because `metadata/mon_catalogue.json` is not what `tools/generate_mon_catalogue.py` makes.
- **ndmonlib working tree** has 5 files modified, left by the stopped lanes:
  - `mon_323B_SegmentOverlay.c`
  - `347B_NucleusFunction.yaml`
  - `mon_status.json`
  - `mon-implementation-status.md`
  - `test_command_line.c`
- **libxmsg's XMSG layer calls LAPB directly**: `xmsg_node.c` uses 16 `lapb_*` functions (connect, tx_reserve/commit, rx_frame, tick, ...). There is no link interface between them today.
- **nd100x already has host Ethernet backends in C**, in `src/devices/ethernet/net/` (`eth_net.c`, `eth_pcap.c`):
  - none, UDP multicast, TCP listen/connect (port 3094), Linux TAP;
  - pcap through Npcap, **Windows only** (the file says so);
  - "gateway" for the browser build, through tools/nd100-gateway.
  These move frames only; nd100x's emulated Ethernet card runs the ND link itself.
- **RetroIO C#** has the ND link layer (NdLinkLayer, 1,518 lines; NdLinkHeader, 613) with capture tests, and a RETH TCP backend: a 5-byte greeting, then frames each with a 2-byte length.
- **Two different TCP framings**, RETH (RetroIO) and nd100x's port 3094. NOT VALIDATED whether they are the same on the wire; this is read before step 4.3.
- **No tool that counts MON calls by program** was found in nd-lang `tools/` or NDInsight. Only probe tools and an ENNS0 census script exist.

### Phase 0: finish what was half done at the stop
1. ndmonlib CI:
   - bring the one older YAML copy up to date by hand;
   - regenerate mon_catalogue.json;
   - push, and check that all three runs go green.
2. The 5 uncommitted ndmonlib files: diff each one, then finish and commit it, or ask Ronny. Nothing is thrown away unasked.
3. Lane B, "a MODE job runs after the program ends" (`~/sintranx-mode-job-unfinished.patch`): finish it, test it, commit it. Then APPEND-SPOOLING-FILE.
4. Move ndmonlib's 45074c9..48cbf92 into nd500x, nd100x and sintranx.
5. Run all 253 rows on the new build, then point start.sh at it. Round 16 is the baseline. Starts:
   - SYSTEM 26/51
   - compilers 7/16
   - NOTIS 13/44
   - games 4/4
   - the rest 44/138
6. Open stops carried over (into Phase 2, ranked there):
   - WP-PRINT protect violation;
   - WP-MAIN-N09 empty segment name;
   - DS-LOAD-SW-D04 SET-PAGE-TABLE 2;
   - MON 60B (five programs);
   - ID-TSSERVER-B03 2B error 123B;
   - the MPEB probe;
   - SSY-SERVER-A05 267B and XFGST;
   - the XFWAK letter;
   - IDB-XREF;
   - the 22 ESCAPE rows (323B);
   - F32-MAC-1628C and DMAC-1915E;
   - COS-COSP 142;
   - NFS-FSTAD-A00;
   - VISI-SERVER XSCRS.
7. Ask the 6 queued questions on the plan page in one go.

### Phase 1: which MON calls the programs really use (a new tool)
1. Write a script (nd-lang tools) that, for every :PROG, :BPUN and :DOM in ~/sintranx-test:
   - finds ND-100 `MON n` instructions with nd100x's disassembler;
   - finds ND-500 `CALLG` to segment 31 with nd500x's.
   Which command-line form each disassembler offers is not yet checked; that is step 1.1.
2. Add the run-time count from sintranx's MON log (`--mon-log`) over the 253-row run. This covers calls a static scan misses, and the sub-forms (device numbers, 70B functions, argument shapes).
3. The result is one ranked list for each call and form:
   - programs using it;
   - built, partly built or stops;
   - lane 2 measured yes or no.
   It is regenerated by the script and put on the plan page.

**Phase 1 tool, first result (2026-12-17):** `tools/mon-usage/mon_usage.py` wrote
[mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md) from the 498 :PROG/:BPUN/:DOM files of
`~/sintranx-test/root` (nd100-dis, nd500-dis) and round 16's 236 monitor-call logs (`~/ts16-work/mon-logs`, written
2026-12-14 11:10 to 11:51). The ranking is by run time; static sites are a sweep that cannot tell code from data, so
they are an upper bound. Not counted yet: rows of round 16 that left no log (236 logs for 253 rows), forms other than 1B, 2B, 70B and 200B,
and segments a domain takes from other files (BM-FILERE-B02, TEST-REAL). The run on a newer build replaces the logs.

### Phase 2: OS base, worked down the ranked list
- Groups by expected use: files, terminal and device I/O, segments and the RT loader, memory and time, errors and ESCAPE. The order inside comes from Phase 1, not from this guess.
- For each call:
  - a lane-2 probe;
  - a test that fails first;
  - the handler;
  - the YAML in both copies;
  - the programs it unblocks run again.
- SYSTEM tools all green before Phase 3.

- **Measure (NOTIS lane, next lane-2 run; result to MON lane low): is an entered floppy a default directory?**
  The NOTIS DS install runs CLEAR-DEFAULT-DIRECTORY on each floppy before releasing it; sintranx marks only the
  main pack default (`sx_discs.c` d_enter_dir), so DS goes on today. The carve (L07 006-S3FS, CDDIR 141403B)
  clears bit 14 of the directory entry's word 0; whether ENTER-DIRECTORY sets it for a floppy is NOT VALIDATED.
  On lane 2: enter a floppy, then find and make a file by a name without a directory, before and after
  CLEAR-DEFAULT-DIRECTORY. It becomes a question for Ronny only if the answer needs a new ndmonlib-sintranx call
  or a second default mark kept in ndmonlib.

### Phase 3: applications, one at a time, to full support
- Next application = the one lacking the fewest high-ranked calls: compilers, then NOTIS, then the rest.
- An application is done when it matches lane 2 on a written list of uses. Its rare calls are built only then.

### Phase 4: XMSG, HDLC and Ethernet in one C library (libxmsg)
1. G3 on HDLC first:
   - wait when the send window is full;
   - the directory walk (M90);
   - re-measure against a private D100 copy.
2. Structure change, a question for Ronny first (rule 0d): put a link interface between XMSG and LAPB so XMSG can run over LAPB or the ND Ethernet link.
3. Port the ND Ethernet link layer from RetroIO into libxmsg, with its capture tests made into C tests that fail first.
4. Frame transports in libxmsg:
   1. Move nd100x's `eth_net` / `eth_pcap` into libxmsg, so nd100x and sintranx share one copy. This is also a question for Ronny.
   2. TCP to a gateway / RetroServer first, for quick progress and checking against RetroServer's captures.
   3. Read RETH against port 3094 and make one TCP framing or support both, from what the bytes show.
   4. Later, pcap on Linux and Mac (libpcap) next to the existing Windows Npcap code. Steps 2 and 3 already keep room for it: raw frames, own MAC, drop own frames.
5. Move the pins: libxmsg, ndmonlib, nd500x, nd100x, sintranx.
6. sintranx: an `ethernet` entry in XMSG.json.
7. Measure on a private D100 copy on a private hub, never the real D100 or hub 5010:
   - CONNECT-TO both ways;
   - COPY-FILE;
   - LIST-FILES.
8. Update `remote-d100-state.md`, then close L3.

### Scaling out
- Lanes, never two in the same handler file:
  - test system (runs, Phase 1 tool);
  - core (sintranx, segments, RT loader);
  - two MON lanes split by number range on the ranked list;
  - later, one network lane.
- 150-minute rounds; the counts on the plan page are updated each round.

### Questions for Ronny
- Budget, and so how many lanes from the start?
- Should nd100x's Ethernet backends move into libxmsg (4.1), and should the link interface go between XMSG and LAPB (4.2)?
- Phase 4.1 (HDLC G3) alongside Phase 2, or after it?
- **Two UE-RUN versions in the test root (round 17).** SYSTEM has both UE-RUN-C03:PROG and UE-RUN-NO-B02:PROG.
  UE-MENU-C00 starts `UE-RUN` through 70B and gets `"UE-RUN"` AMBIGUOUS FILE NAME. Real SINTRAN gives the same with
  these two files (lane 2, `r17-33b-34b-and-ue-run-2026-12-17.md`), so the cause is the root's content, not the code.
  - **Blocked:** UE-MENU-C00, and with option (c) also the UE-*-NO rows that need UE-LOAD-NO's segments
    (UE-MEMAIN-NO-B01, UE-MEUTIL-NO-B01 and the rest; `test-content-lane2-2026-12-17.md`).
  - **Options:**
    - (a) (recommended) Keep UE-RUN-C03 only. UE-RUN-NO-B02 moves to ARCHIVE, the name is no longer ambiguous at
      once, and it is the same version as the root's UE-PSERVER-C03. Cost: UE-RUN-NO-B02 (the NO set's UE-RUN) is gone from the test root.
    - (b) Keep UE-RUN-NO-B02 only. The Norwegian set (UE-*-NO) stays complete. Cost: English UE programs such as
      UE-MENU-C00 (no NO in the name) would then call the NO version.
    - (c) Install User Environment through `(SYSTEM)UE-LOAD-NO:MODE`, as a real disc does. That file is on archive
      floppy S12, not in the root. It makes reentrant programs and the segment UESEG.
      - SET-PAGE-TABLE 2, `@unfix`, segment names in small letters and READ-PROGFILE onto a named segment are now
        built in ndmonlib (MON lane 2, 2026-12-17). On a copy of the root, with the B files below put in
        USER-ENVIRONMENT, it now runs through `read-progfile (user-environment)ue-pserver-b,ueseg,,` (it took
        UE-PSERVER-B00, a one-bank :PROG, 0 to 174551B) and END-LOAD.
      - What still stops it: the next line, `write-segment ueseg,,,`. WRITE-SEGMENT prints the segment's page in
        SINTRAN's segment file (MASS ADDR.), which sintranx does not keep (BUGS M158; on lane 2 the first new segment
        got 17763B and each next one the page after the one before). The lines after it (DECLARE-PROGRAM,
        CHANGE-RT-DESCRIPTION, @hold, DUMP-PROGRAM-REENTRANT of ten UE programs) were not reached.
      - The files it names: `~/sintranx-test/ARCHIVE/SYSTEM-2026-12-09` holds UE-PSERVER-B00, UE-MENU-B00,
        UE-RUN-NO-B02, UE-LOGIN-NO-B00, UE-PMAN-NO-B00, UE-FUNC-NO-B01, UE-MEMAIN-NO-B01, UE-MEUTIL-NO-B01 and
        FILE-MAN-NO-B00; FILE-MAN-PRI-B00 is in the root. They are the only files there with these names, so
        SINTRAN's short names (`ue-pserver-b` and the rest) would find them; that they are the exact versions the
        floppy set shipped with is NOT VALIDATED. (c) also needs them moved from ARCHIVE into USER-ENVIRONMENT.

- **Where USER-STATISTICS reads the user entries of a second entered directory (round 40).** The UE installer may ask
  for a user on the UE floppy (`USER-STATISTICS,<dir>:<user>,...`). In sintranx a second directory is an NDFS image
  mounted in a drive unit and read in place through norskdata-ndfs C (sintranx `src/host/sx_discs.c`); the
  64-byte user entries are in the image (lane 2 printed them, `UST2.cmds`). ndmonlib cannot reach them: the host
  table it uses (`MonDirectoryHost`) gives files, folders and the directory list, but no user entry, and ndmonlib
  itself does not link norskdata-ndfs. Today such a call stops by name.
  - **Options:**
    - (a) (recommended) Add one function to the host table: "give the 64-byte user entry of user U in directory D".
      sintranx answers it from the image with `ndfs_get_users`; the built-in answers from USERS.JSON as now. One
      copy of the data, the one on the disc. Cost: a new member in the host table that every host must fill
      (ndmonlib and sintranx change together).
    - (b) Let ndmonlib link norskdata-ndfs and open the image itself. Cost: the image is then opened twice (sintranx
      already holds it open to read and write), and ndmonlib takes a dependency it does not have.
    - (c) Leave it stopped by name until the installer is seen to need it. Cost: the UE installer stays blocked if it
      does.

- **Where the list of files held open by RT programs should live (ndmonlib BUGS M179, 2026-12-21).**
  - **Ronny's answer (2026-12-22, through the coordinator):** (question 31) track each file open in ndmonlib (or sintranx) and flag the owner type, RT or not, when the file is opened; LIST-RTOPEN-FILES then lists the RT ones. MON lane high builds it.
  - **What it is.** SINTRAN keeps one list of the files that RT programs hold open. RT programs are the
    background programs that run on their own, with no terminal, such as PROMAN. The command
    LIST-RTOPEN-FILES prints that list, and RTCLOSE-FILE <number> closes one file on it.
  - **Why it matters.** The UE installer uses both commands before it replaces programs (its RTCLOSE_DB step,
    UE-INSTAL-EN-C02:COM line 1497 on). It lists the open files, then closes each one, so that the files it
    is about to replace are not held open.
  - **What lane 2 showed.** With one file held open, the list printed
    `FILE NUMBER 000100 : (PACK-ONE:SYSTEM)PMA-ERS-BUFFER:DATA;1`. That file is PROMAN's event log, and it
    was closed about a minute after log-in. With no file held open, it printed two empty lines.
  - **How ndmonlib differs.** ndmonlib has no such list. A file an RT program opens is kept in that program's
    own file list, the same as a terminal user's. So today both commands stop by name.
  - **Options:**
    - (a) (recommended) Add one list to ndmonlib's machine-wide state, as SINTRAN has it (the carve: LIRTO,
      006-S3FS 124002B, walks it in resident memory).
      - Every open made by an RT program goes on it.
      - LIST-RTOPEN-FILES prints it, and RTCLOSE-FILE closes from it.
      - sintranx's RT programs fill it with no change of their own, because their opens already go through
        ndmonlib.
      - Cost: a new piece in ndmonlib's machine state. It must be carved first: which opens SINTRAN puts on
        the list (every RT open, or only some), and the line format for each kind of file.
    - (b) Leave both commands stopped by name. Cost: the UE installer stops at its RTCLOSE_DB step.
  - **What it blocks:** the UE installer's RTCLOSE_DB step, and nothing else measured so far.

- **How LOOK-AT ALT-MEMORY should read its lines (ndmonlib BUGS M180, 2026-12-21).**
  - **What it is.** The UE installer patches four programs. Each time it runs, in a mode job:
    - PLACE-PROGRAM <file>: load the program, do not start it;
    - LOOK-AT ALT-MEMORY, then lines such as `1/2` (put 2 at address 1 of the program's data bank) and `.` to end;
    - DUMP <file> 0 0: write the program back with start address 0 and restart address 0.
  - **What real SINTRAN does.** LOOK-AT reads one character at a time. As soon as `1/` is typed it prints the old
    word (` 000000 `), then it reads the new value. After RETURN it prints the word at the next address (lane 2,
    nd-lang `ue-installer-commands-lane2-2026-12-21.md` section 5.13).
  - **What the front ends can do today.** sintranx and nd100x ask for a whole line and hand it to ndmonlib after
    RETURN (ndmonlib's ask-and-answer loop). They cannot hand over part of a line.
  - **Options:**
    - (a) (recommended) Use today's whole-line loop. LOOK-AT gets each line after RETURN and prints the old word
      and the echo itself. In a mode job (the installer's case) the bytes come out exactly as on lane 2.
      - Cost: typed by hand at a terminal, the old word appears only after RETURN, not after the `/`.
      - No change in sintranx or nd100x.
    - (b) Give ndmonlib a way to read character by character from the front ends, so it works as SINTRAN does
      when typed too.
      - Cost: new structure in sintranx and nd100x (other sessions' repositories), and more work before the
        installer gets past this step.
    - (c) Leave it stopped by name. Cost: the UE installer stops at PATCH_SERVER.
  - **Either way, still needed:** a model of the placed program, with its two banks and its start and restart
    words, and the carves of LOOK-AT (S3CP 112134B) and PLACE-PROGRAM.

- **Question 36: the test builds do not run the recorded nd100x (core lane, 2026-12-22).**
  - **Ronny's answer (2026-12-22, through the coordinator):** own nd100x copy (the words as relayed; what the copy is used for is in the question above).
  - **What it is.** sintranx carries nd100x (the ND-100 emulator) as a part inside it, and records which nd100x
    commit it uses. In the shared sintranx checkout on this machine (`~/repos/sintranx`), that nd100x part is
    checked out at an older commit, 2b37564 ("ndmonlib to 32e70aa, nd500x to 790cec7"), not the recorded one
    (f192d4a on 2026-12-22). The older commit does not hold the newer one. Someone else left it like that, so
    no lane has touched it.
  - **Checked by reading:** the sintranx build compiles nd100x from that folder (`src/CMakeLists.txt` line 99,
    `SX_ND100X_DIR`; the test build's `CMakeCache.txt` and its 277 nd100x entries in `compile_commands.json`),
    and the ND-500 part from the folder inside it, at 790cec7. So every test build (`~/m2-sxpin`) runs the old
    nd100x and the old ND-500 code, with the new ndmonlib.
  - **What it blocks:** every nd100x and nd500x fix in the test rounds. Examples: the fix for the crash when a
    debugger client goes away (no SIGPIPE, nd500x 4aafcc8, in the recorded commit) and, once it is recorded too,
    the corrected MON answer trace (nd100x BUGS G1, e4e4fde). Tests pass and rounds run, but on code older than what is recorded.
  - **Options:**
    - (a) (recommended) Ronny lets the core lane check out the recorded nd100x commit in that folder. It can be
      undone, and it changes no file in the repository.
    - (b) Leave it as it is, because Ronny or another session needs that state. Cost: test rounds keep
      running the old nd100x and ND-500 code.

- **Question 37: should sintranx's folder discs grow a user's quota on their own? (core lane, 2026-12-22)**
  - **Ronny's answer (2026-12-22, through the coordinator):** leave folder discs as SINTRAN does; nothing to build.
  - **What it is.** Ronny decided earlier that the disc-image libraries grow a user's quota on their own when a
    write needs more pages (norskdata-ndfs: ndfs-c `filesystem.c` grow_reservation_for_host_write, the same in
    ndfs-py; docs/NDFS-ALLOCATION-RULES.md section 7a). sintranx's folder discs (ndmonlib) do not do that: a
    create past the quota gets SINTRAN's "no space" answer, as real SINTRAN gives. A user with no pages at all
    gets 073B NO SPACE IN DEFAULT DIRECTORIES, measured on lane 2 (ndmonlib BUGS M170).
  - **Options:**
    - (a) (recommended) Leave folder discs as real SINTRAN, and give users enough pages in the test root. This
      matches the reference machine, and the root fix covers the installer (USER-ENVIRONMENT, below).
    - (b) Grow the quota in ndmonlib too, as the image libraries do. Cost: folder discs then answer differently
      from real SINTRAN when a quota is too small.
  - **What it blocks:** nothing today.

- **Question 38: should nd100x and sintranx tell ndmonlib when a program switches page tables? (MON lane high, 2026-12-22)**
  - **Ronny's answer (2026-12-22, through the coordinator):** tell ndmonlib on the page-table switch; the core lane builds it.
  - **What it is.** A program can switch to a second page table with MON 33B. ndmonlib can't tell that this has
    happened: nd100x keeps the page tables, and ndmonlib's own 33B and 34B are empty. Real SINTRAN refuses some
    calls after the switch. Measured on lane 2: 120B (write to a file) gives 174B ILLEGAL PARAMETER after 33B, and
    the same program without 33B writes the data (nd-lang probes M2SGY and M2SGZ; ndmonlib BUGS M183). ndmonlib
    carries the call out instead.
  - **Options:**
    - (a) (recommended) Add the signal: nd100x and sintranx tell ndmonlib when a program switches, so calls that
      lane 2 refuses after the switch can stop by name until each is measured. This is needed to match lane 2
      without guessing. Cost: one new field or call between the hosts and ndmonlib.
    - (b) Leave it open: such a 120B goes ahead in ndmonlib, while real SINTRAN refuses it.
  - **What it blocks:** only 120B after MON 33B.

- **Question 39: should ndmonlib get an error-report service, so that programs that report errors to ERS see what they see on real SINTRAN? (MON lane high, 2026-12-22)**
  - **What it is.** ERS (the Error Reporting System) is a watchdog program that runs inside real SINTRAN. Programs hand it
    error reports through MON 331B function 17B. It looks each report up in its own tables and prints a warning such as
    `WARNING * 1170B:1B ... SEC number has been reported for which no SSI is defined`. ER-S3WD-MANA-D01 does this on
    lane 2. ndmonlib now gives the call the same answer as lane 2 (ndmonlib 1495fd0), but passes the report nowhere
    and prints nothing. The warning texts are in the watchdog's own data segment, not in SINTRAN (ndmonlib BUGS M113).
  - **Options:**
    - (a) (recommended) Leave it open: the call is answered as on lane 2, and the warning is not printed. Nothing
      measured so far reads the warning.
    - (b) Build an error-report service in ndmonlib: it keeps the watchdog's tables and texts, and prints its warnings.
      This is a new part of ndmonlib. Cost: the watchdog program (segments 114B-117B of the L carve) must be carved
      first, and where the warning is printed (console or the caller's terminal) must be measured.
  - **What it blocks:** only the warning line in ER-S3WD-MANA-D01's output.

- **Question 40: should nd100x and sintranx give ndmonlib a way to write into the other page table's memory? (core lane, 2026-12-22)**
  - **Ronny's answer (2026-12-22, through the coordinator):** add the hook.
  - **What it is.** After a program switches page tables (MON 33B), real SINTRAN writes some call results into the
    other page table's memory. Measured on lane 2: the results of 57B, 262B, 25B, 330B, 7B and 256B go there only
    (nd-lang probes M2SGU, M2IC, M2WB, M2TS). ndmonlib can read from there through a hook the hosts give it, but
    has no hook to write there. ndmonlib ac6becf has the write side ready; it does nothing until a host gives the hook.
  - **Options:**
    - (a) (recommended) Add a matching write hook in nd100x and sintranx, the same shape as the read hook. This is
      needed to match lane 2. Cost: one new hook between the hosts and ndmonlib.
    - (b) Leave those writes open: after 33B the results go to the program's first page table, while real SINTRAN
      puts them in the other one.
  - **What it blocks:** only the writes back in ndmonlib BUGS M183.

- **Question 41: where should sintranx show what SINTRAN writes to the error device (the console)? (application lane, 2026-12-22)**
  - **Ronny's answer (2026-12-22, through the coordinator):** a console window; the core lane builds it.
  - **What it is.** When a program fails in some ways, SINTRAN writes a short report block ("ERROR * ... *
    BAK01.<address>B", "SINTRAN III Runtime System", the reason) to the error device. On a real machine that is
    terminal 1, the console, and not the user's own terminal. The user's terminal shows only the program's own
    error line. sintranx's desktop window is not terminal 1 (it is terminal 36 today), and sintranx throws the
    block away for any session that is not terminal 1 (src/run/run.c, sx_session_take_mon_report: "printed
    nowhere (BUGS S75)"). So the block is never seen. It shows in two programs so far: CPU-TYPE (65B after
    "NOT OPEN FOR SEQUENTIAL WRITE") and UE-PSERVER-C03 (105B ILLEGAL MONITOR CALL).
  - **What real SINTRAN does, and where each measurement comes from** (lane 2, not rerun for this question):
    - a program on terminal 1: the block on terminal 1 after the next `@` (error-device-report-terminal1-lane2-2026-12-11.md;
      CPU-TYPE and ACC-S in p2-3-to-p2-7-lane2-2026-12-20.md; UE-PSERVER-C03 in this page's lane-2 runs of 2026-12-22);
    - 65B from a program on terminal 39: terminal 39 shows only the text, the console gets the block with BAK02.10B
      (probe QERB, `tools/image/lane2-commands/Q65T.cmds`, this page "Round 26's stops 3, 5 and 6");
    - ERROR 24 from a program on terminal 39: no block on terminal 39 and none on the console (sintranx BUGS S75,
      measured 2026-12-11);
    - a 2B to device 2 (the error device) from a program on terminal 39 came out on terminal 1 (NFS-PLACE-PC-A00's
      `Error 39D`, p2-3-to-p2-7-lane2-2026-12-20.md).
  - **Options:**
    - (a) (recommended) A console window in sintranx that shows terminal 1's output. It keeps SINTRAN's split: the
      user's terminal shows the text, the console shows the block. Nobody has to read a host log. Cost: a new window
      (or panel) and the code that sends the console's output there.
    - (b) Write the block to the host log only. Cheap, but nobody sees it unless they read the log.
    - (c) Show the block in the user's own window. Easy to see, but SINTRAN never puts it there.
  - **What it blocks:** nothing. The programs behave the same either way; only the block is not visible.
  - **ZSB0001 and TCCOM belong here too (MON lane low, 2026-12-22).** Their 2B to device 2 (ZSB0001's
    ` ZSB0001> Error in read`) is not an ndmonlib difference. ndmonlib sends device 2 from a session on a terminal
    above 1 to terminal 1 (ndmonlib src/support/mon_terminal_state.c, mon_terminal_put_other:
    `error_device = device_no == 2u && mon_session()->terminal_no > 1u`, then `no = 1u`), through the host's
    terminal-output hook, and answers ok. Lane 2 puts it on terminal 1 too (NFS-PLACE-PC-A00 above). A sintranx run
    with no terminal-1 window shows nothing, so the application table should not count these two as ndmonlib
    differences.
- **Question 42: should `ND name` start an ND-500 program in sintranx the way SINTRAN does? (MON lane low, 2026-12-22)**
  - **Ronny's answer (2026-12-22, through the coordinator):** make `ND name` work as SINTRAN does.
  - **What it is.** On SINTRAN, typing `ND name` starts an ND-500 program through the program ND-500-MON. That
    program asks the ND-500's own operating system (the "ND-500 monitor", a separate program on the ND-500 CPU)
    to place and start the program, using monitor call 60B. sintranx does not run the ND-500 monitor. When a
    program is typed by its bare name (`TEST-REAL` instead of `ND TEST-REAL`), sintranx places and starts it
    itself, and that already works.
  - **Why it stops today.** Under `ND name`, ND-500-MON's 60B calls stop by name in ndmonlib: function 55B for
    TEST-REAL, 142B for BM-FILERE-B02, and 130B for `ND NC-A06` (application lane, sintranx ae252fb). On lane 2 all
    three go on and print what the program prints (for TEST-REAL: FREE SEGMENT NOT FOUND).
  - **What the source shows** (NDInsight SINTRAN/NPL-SOURCE/NPL/5P-P2-MON60.NPL, the ND-100 half of 60B). 55B is
    START-PLACE (line 1402) and 130B is START STANDARD DOMAIN (line 1362, it copies the file name). 142B copies
    nothing (5NOPAR in the table at lines 1319-1335). All three hand the request on to the ND-500 monitor
    (5NOPAR, line 1889). The ND-100 half only carries the parameters in and the answers back; the placing and
    starting is done on the ND-500 side.
  - **Options:**
    - (a) (recommended) Claude reads (carves) what the ND-500 monitor does for these functions, and ndmonlib
      answers them by using the placing sintranx already has for bare names. `ND name` then works as on lane 2.
      Cost: a carve of the ND-500 monitor first, then a new path from ndmonlib's 60B to sintranx's domain start.
    - (b) Leave `ND name` stopping with a message naming the function. Bare names keep working. Cost: programs and
      command files that use `ND name` stop.
  - **Recommendation:** (a), built only once Ronny says yes. Nothing is built for it now.
  - **What it blocks:** TEST-REAL, BM-FILERE-B02 and `ND NC-A06` when started with `ND`.
  - **Built so far (MON lane low, ndmonlib e293d95):** 130B, 142B and 55B answer as lane 2 did. With 15B and 16B,
    that is every 60B call TEST-REAL and BM-FILERE-B02 make. Lane B's table of ND-500-MON-J's calls on lane 2 is
    the source (WSL ~/laneB-keep/nd60dbg2, nd60dbg3, q676).
  - **Design for `ND NC-A06`, the program that really runs (MON lane low, 2026-12-22; the coordinator: Ronny's
    answer covers the new host call).** On lane 2, after 55B, ND-500-MON-J calls 160B twice (place a segment),
    56B (end the place), 10B (read the register block), 1B (write a register), 142B, then 12B RUNN; the
    program runs until it stops, RUNN comes back, and 10B reads the stopped program's registers.
    - **What the new call carries.** ndmonlib asks the host: "start the domain NAME for this ND-100 program's
      session", and later "has it stopped, and with what registers". NAME is the name 130B was given (the
      domain file, as sintranx finds it for a bare name). The answer to the second question is: still running,
      or stopped, with P, the other registers and how it ended.
    - **Which side does what.** ndmonlib (MON lane low) keeps, per session, what ND-500-MON-J has asked for
      (the name, the place steps, the register writes) and answers each 60B call as lane 2 did. sintranx (the
      core lane) does the placing and the running, with the path it already uses for a bare name
      (`nd500_run_program`, src/subsys/nd500/nd500.c): no second placing is added. The place steps 160B and
      56B do not place anything themselves; the whole domain is placed when RUNN asks for the start.
    - **How the ND-100 program waits.** RUNN asks the host to start the domain, then waits the way a 1B waits
      for a key: the call is not finished, the ND-100 program is held, and the call is made again when the
      host wakes it (`mon_wait_wake`). When the host says the domain has stopped, RUNN takes the skip return,
      A 0, and the next 10B gives the stopped program's registers.
    - **Not yet known, measured or carved before it is built:** the layout of the 10B register block (which
      word is P, which are the other registers), what the 1B register write does to the start, and what the
      160B words mean. Until then those calls stop by name. ESCAPE while the domain runs is the same path as
      for a bare name.
    - **Split:** MON lane low builds the ndmonlib side (the host call and a test with a pretend host); the
      sintranx side goes to the core lane as a written request.
- **Question 43: how should nd100x and sintranx keep emulated time for SINTRAN's timing? (MON lane high, 2026-12-22, from Ronny's answer to question 24)**
  - **What it is.** Ronny asked for emulated time: SINTRAN's timing (a HOLD, the 323B window where ESCAPE is off)
    should follow the time the emulated machine spends, not the time the host PC spends.
  - **Read in the code (the carve of 2026-12-18, `323b-carve-2026-12-18.md`, and Q24 above):** SINTRAN does not time
    ESCAPE at all. It decides when the key is typed: if the terminal's escape-off bit is set, the ESCAPE becomes the
    byte 33B. 323B sets that bit, writes the program to the swap disc (WSEGX) and clears it. On lane 2 that disc
    write is about 13.7 ms a call; in sintranx it is a host copy that takes almost no time. 323B has no timeout of
    its own. The time SINTRAN does count is the 20 ms tick that steps the time queue (HOLD, SET, INTV).
  - **Built in ndmonlib (cf0fd6d):** `mon_clock_set_emulated`. A host gives its emulated clock, and the calls that
    wait for time step the time queue from it instead of the PC's clock. Tested; nothing uses it yet.
  - **What only nd100x and sintranx can give (not built, the core lane's side):**
    1. the clock itself: instructions run divided by the CPU's rate (nd100x already reports both to ndmonlib), and
       time that passes while every program waits (an idle machine still runs its clock);
    2. sintranx's 20 ms tick from that clock instead of the PC's clock (today `slicer_clock` in run.c, every 20 ms of
       PC time);
    3. the time a host-done device job takes, above all the 323B swap write, with the program held for that time
       while the escape-off bit is set. Only that makes an ESCAPE typed during a 323B loop be kept as on lane 2.
       How long a swap write takes on real hardware is NOT MEASURED; the 13.7 ms is lane 2's own emulated disc.
    4. keeping emulated time in step with PC time (nd100x's CPU speed limit, `cpu_throttle_set_mhz`), or typed keys
       land at the wrong emulated moment.
  - **Measured on lane 2's nd100x (MON lane high, 2026-12-22, probe M2T4, 267B (1,4)):** one hour of the machine's
    own clock took between 82 and 90 minutes of wall-clock time. The program started at 22:07:32 (wall clock) and
    called 267B (1,4) at once; at 23:30:28 it had not come back; the run ended at 23:38:36 with the call back at P+1
    after 180000 basic units (2:137440B by MON 11B, 20 ms each, 3600 s). So lane 2's clock ran at about 0.67 to 0.73
    of wall-clock speed over that hour. The 5 s and 20 s waits (LBTU) showed no such gap. The exact minute of the
    return is not known (the run's wait did not see the line), and why the clock runs slow is NOT MEASURED.
  - **Options:** (a) (recommended) the core lane builds points 1, 2 and 4 in nd100x and sintranx, and point 3 waits
    for a measurement of the real disc time; (b) all four, with lane 2's 13.7 ms as the disc time until measured
    (copies lane 2's emulator, not the hardware); (c) keep the PC's clock: only the ndmonlib hook exists.
  - **Sub-point: the ND-500 CPU time a program asks for (MON 114B, GetTimeUsed, from an ND-500 program). Core lane,
    2026-12-23.**
    - **What it is.** In sintranx an ND-500 program that asks for its own CPU time gets 0. Once the count goes to
      the program's own session (the core lane's next batch), 114B needs a rate to turn instructions into time.
      sintranx gives none, so 114B then stops by name.
    - **What lane 2 does (the ND-500 lane, section 23 of `nd500-registers-2026-12-23.md`, commit d455d4488; not
      re-run by the core lane):** lane 2 has no instructions-per-second rate. It counts ND-500 CPU time in 20 ms
      ticks of the emulated ND-100 clock, adding 1 while the ND-500 runs that process. So the time it shows depends
      on how fast the emulated ND-5000 runs against that clock, not on real hardware. A FORTRAN loop measured about
      15.5 s per million turns; instructions per turn are NOT VALIDATED, so no rate follows from it.
    - **Options:** (a) (recommended, it fits the answer to question 24, "count emulated time") count ticks of the
      emulated ND-100 clock while the ND-500 program runs, as lane 2 does; (b) count real host time while it runs;
      (c) leave 114B from an ND-500 program stopping by name.
    - **Blocks:** every ND-500 program that asks for its own CPU time (114B).
    - **Now (2026-12-24, core lane, checked):** nd500x 30bd09b counts ND-500 CPU time for the program's own
      session, and is in the pins (nd500x 440695d). So 114B from an ND-500 program now stops by name: round 60's
      NC-A06:DOM (`GetTimeUsed (114B): the host gives no instructions-a-second of this machine's CPU`), and the
      first COMPILE of FORTRAN-500-K02 and COBOL-85-K01. The ND-100 side has a figure (0.5275 million instructions a
      second, nd100x's speed setting; sintranx BUGS S28).
    - **How "lane 2 counts ND-100 ticks" is known (checked by the core lane, 2026-12-24):** read in code, not
      measured, and not from SINTRAN itself. The source is nd100x `src/machine/mfbus_bridge.c:72-77` and `:879-881`,
      whose comments cite SINTRAN L07 MP-P2-N500.NPL routine 500H2 (every 20 ms of the ND-100 clock, add 1 to
      500TU of the process holding the ND-5000); the NPL was not read (`nd500-registers-2026-12-23.md` section 23).
      The lane-2 machine's set-up (`~/n500-lane/rt1/machine.ini`) has no instructions-a-second key.
      **Since read in SINTRAN's NPL (ND-500 lane, `nd500-registers-2026-12-23.md` section 31i, new-planc 02fe7197b;
      the core lane read the two places below in NDInsight `SINTRAN/NPL-SOURCE/NPL/MP-P2-N500.NPL`; the addresses
      are the NPL listing's, not L07's):** 500HIST (132623B) is the "level 2 routine called each basic time unit",
      called from ICLCK; 500H2 (133021B-133056B) goes through every ND-500 CPU and, when it is alive, running and has an active process, adds 1 to the double
      word 500TU of that process ("Increment nd-500 cpu time used"). So SINTRAN counts one tick for whichever process
      is current at each tick, which is what (a) copies.
      **Checked since in the L07 carve (ND-500 lane, section 31j, new-planc 82c0ebe30; carve NDInsight
      `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/017-S3SMPIT/017-S3SMPIT.asm`; not re-read by
      the core lane):** (1) 2TUSED is 114B: at L07 137242B-137255B the MON number is compared with SAT 114, and the
      next test (137302B) is SAT 113, 2CLOCK. (2) TIME-USED gives 500TU back unchanged: L07 137256B-137266B load
      500TU into AD and restart the process with nothing in between; the 500H2 increment in L07 is at
      133251B-133255B. (3) One basic time unit is 1/50 s, 20 ms: the time-out code's unit table 8CLCN (004115B) holds
      1, 50, 3000 and 180000 (unit, second, minute, hour; carve 053-S3SDPIT.asm lines 133-145), the M-version release
      notes say "Basic time units (20 ms)", and CH5MXTIME multiplies minutes by 5670B = 3000. NOT VALIDATED: that the
      S3SDPIT copy is the page mapped at 004115B when that code runs, and that the real clock ticks every 20 ms (the
      code only says 50 units make a second).
    - **Alternatives to (a) that need an instructions-a-second figure, not ranked between them:**
      - Ronny gives a figure for a real ND-5000 model.
      - Measure it on lane 2: a program with a known instruction count, then TIME-USED. But lane 2's ND-500 is
        nd500x too, and nd500x has no default figure (it reads `cpu-instructions-per-second` from its set-up, sintranx
        BUGS S28), and the lane-2 reading above says lane 2 counts 20 ms ticks of the ND-100 clock instead. So it is
        not known whether lane 2 has a real figure to measure; what it gave would be lane 2's emulated speed, not a
        real ND-5000's.
      - SINTRAN itself counts ticks (500H2), so these two do not copy SINTRAN; they are listed only as
        alternatives. (a) stays the recommendation; Ronny decides.
      - The length of one basic time unit: 20 ms by the L07 code's own unit table (point (3) above); that the clock
        really ticks at that rate is NOT VALIDATED.
- **Question 44: which DDB093 terminal file should STAR-TREK get in GAMES? (core lane, 2026-12-22)**
  - **What it is.** With terminal type 93 (DEVICES.JSON), STAR-TREK opens `DDB093:VTM` (50B), gets 56B "NO SUCH FILE
    NAME", falls back to DDB999 and shows the plain terminal list. The owner's root has no DDB093 file anywhere.
  - **Read on disk and in the floppy catalogue:** GAMES holds DDB999-G02 (from floppy 210455G02-XX-01D) but also
    DDBTABLES-G04, -C09, -D09, -E09 (from 210455G04-XX-01D), so the root is a mix of two versions. G02 has two DDB093
    files, DDB093-7B-G02 and DDB093-7S-G02; G03, G04 and G06 have DDB093-7B, -7S, -N and -O. Those floppies install
    with a program (INST-TABLES-G02:PROG, INSTALL-TABLES:PROG), not a readable install file, and no file in the root
    names DDB093. So nothing decides which one, nor under which name it should go in. Not added.
  - **Lane B ran both installers on lane 2 (2026-12-22; Lane B's measurement, not re-run by the core lane;
    transcripts in WSL `~/laneB-keep/qddb`):** INSTALL-TABLES (G04) and INST-TABLES-G02 ask nothing and copy only
    DDBTABLES-<version>:VTM onto SYSTEM. Neither writes a DDB093 or DDB999 file under any name. On lane 2, STAR-TREK
    with terminal type 93 opens `DDB093:VTM`, then `DDB999:VTM`; both gave 56B, the same as in sintranx.
    GUESS, NOT VALIDATED: a site copied one DDB093-<variant> file to `DDB093:VTM` by hand.
  - **Options:** (a) Ronny picks the floppy and the variant (7B, 7S, N or O), and the core lane copies it in byte for
    byte as `DDB093:VTM` in GAMES; (b) leave it out: STAR-TREK keeps the plain list.
- **Question 45: should sintranx get a way to record the last instructions of an ND-100 program it runs? (core lane, 2026-12-23, for the application lane's F32-MAC-1628C)**
  - **What it is.** The application lane needs an instruction trace, or the list of the last instructions run,
    for one ND-100 program run in sintranx.
  - **Read in the code (nd100x 2deb10f):** the run-one-program library's header (`src/ndmon/nd100_run.h`) gives a
    host no trace and no such list; it only writes a SINTRAN dump file when a program stops. The nd100x CPU has
    a ring of the last instructions (`cpu_ring_set_tracing`, `cpu_ring_snapshot`, `cpu_ring_dump` in
    `src/cpu/cpu_protos.h`; nd100x's own `--ring-dump` uses it), and that code is linked into sintranx, but
    sintranx has no option that switches it on or writes it out.
  - **Options:** (a) (recommended) a sintranx start option, for example `--ring-dump`, that switches the ring on
    and writes it when a program stops or ends, through a new call in `nd100_run.h` (a new host interface in
    nd100x, test-first); (b) the same, but sintranx calls the CPU's ring functions directly, without
    `nd100_run.h`; (c) none: run the program on nd100x itself for traces.
- **Question 46: how many pages should user NOTIS have reserved in the owner's root, and the other users that hold
  files with no pages? (core lane, 2026-12-23)**
  - **What it is.** `USERS.JSON` in `~/sintranx-test/root` gave NOTIS 0 pages reserved and 0 pages used, while
    `NOTIS/` holds 101 files (202 with their side files). A real machine cannot be in that state. NCALC-S1-SW-D03 run
    as NOTIS answered 56B where lane 2 answered 73B because of it (MON lane low).
  - **Done (2026-12-23):** NOTIS's pages used set to 7236, the pages of its files counted the way ndmonlib counts
    them (`ndfs.pages_in_file` from the side file, else the file size in 2048-byte pages). pgrep: no sintranx
    running; backup `~/core-root-backup-20261223a`; `USERS.JSON` md5 1564024cd5851dbc641a3b403aa9a996 before,
    dc0a7b07c847cf88684eb33faa6ca895 after, one line changed. NOTIS's pages reserved stays 0: no source found.
  - **Evidence, application lane (2026-12-23):** the UE-INSTALL-C01 run with the User Environment removed stops at
    GIVE-USER-SPACE with `NOT SO MUCH SPACE UNRESERVED IN DIRECTORY` on a private copy of the test root. With the
    copy's PACK size raised to 50000 pages it gets past that step, to the 70B MODE stop. The test root reserves
    more pages than its pack holds. The test root itself was not changed.
    The lane-2 run's 6000 pages for NOTIS was chosen by the application lane, not taken from a real pack. The
    install files in the root, the floppy catalogue and the local sintran.com mirror do not say it.
  - **The same counted against `USERS.JSON` for every user (pages counted from the files / used / reserved):**
    - files but 0 used and 0 reserved: FLOPPY-USER 82, RT 57, ND-OPERATIONS 2853, TCP-IP 1680, X25-NETWORK 542,
      NOTIS-DS 4801, EMULATOR 4, BPUN 4, NO-GA 274, ADV-ENG 406, KERMIT 23, MAG-TAPE 22;
    - files but 0 used, some reserved: BPUN-FILES 1288 / 0 / 1000;
    - used not equal to the files, and more files than reserved: GAMES 1222 / 855 / 955, UTILITY 3221 / 184 /
      1002, BACKUP-MANAGER 948 / 440 / 440;
    - used not equal to the files, within reserved: SYSTEM 21470 / 11587 / 24750, RONNY 71 / 76 / 500,
      COSMOS-BASIC 100 / 539 / 1500, SCRATCH 8 / 58 / 2500, DOMAIN-USER 175 / 168 / 2000.
    Those were not changed. NOTIS now has 7236 used and 0 reserved, which a real machine cannot have either.
  - **The pack is over-reserved too (read 2026-12-23):** the users in `USERS.JSON` reserve 40270 pages in all,
    and `SINTRANX/settings/PACK.json` gives the pack 36945 pages. `USERS.JSON` stores no unreserved count, so
    ndmonlib works it out as the pack size less what is reserved (`run_give_user_space`, `main_dir_size`,
    `dir_counts` in `mon_command_line.c`), which comes out below 0 and is taken as 0. So GIVE-USER-SPACE of any
    number answers NOT SO MUCH SPACE UNRESERVED IN DIRECTORY. The application lane hit it with INSTALL-ADA-A00
    ("There are only 0 pages instead of 70"); on lane 2 the same commands give the pages (`~/app-l2/ada3`).
    Lowering a reservation, or raising the pack size above lane 2's 36945, is part of this question, not done.
  - **Options:** (a) (recommended) the core lane sets every user's pages used from its files, and Ronny gives the
    reserved pages, or a rule for them, for the users where the files do not fit; (b) the same, with reserved
    set to the used pages plus a fixed margin (a number Claude would choose: not a real reservation); (c) leave
    `USERS.JSON` as it is, except the NOTIS line above.
  - **Answered by Ronny, done (2026-12-23):** the pack size is 100000 pages. `SINTRANX/settings/PACK.json`
    `size_pages` 36945 -> 100000, and its comment says 100000 is Ronny's choice for the folder root, where lane 2's
    pack is 36945. pgrep: no sintranx running; backup `~/core-root-backup-20261223c` (1219 files); md5
    58ed49a7002b1a1f2b08dda36ed932d0 before, 2cac5a3e520e670088e638ed03e86715 after. From round 57 on, rows that
    print DIRECTORY-STATISTICS differ from lane 2 on that number; that is expected.
- **Question 47: what registers should the first program after a sintranx start get? (MON lane high, 2026-12-23)**
  - **What it is.** When SINTRAN starts a program, the program's registers X T A D L B are taken from a saved block
    (ESCBL, 144330B). The program before it on that terminal left its registers in that block when it ended:
    at MON 0, at an ESCAPE. That part is measured on lane 2 and built in ndmonlib: a second program gets the
    first one's end registers. The first program after a boot has nobody before it, so it gets what the disc
    pack holds in that block. On the lane-2 pack that is X 24, T 1, A 0, D 124, L 1027, B 201: the leftovers of
    whatever ran before the pack was saved (MON lane high read them on the pack, page 2942 word 330B, 2026-12-23;
    XCL001FD's first instruction has exactly these registers). sintranx has no pack, so its first program gets 0
    in every register.
  - **Options:** (a) (recommended) leave it at 0: the values are leftovers, no program should depend on them, and
    none has been found that does; (b) read the block from a pack image when sintranx starts, so the first
    program gets the same leftovers as on that pack.
- **Question 48: what registers should a program get after an ESCAPE typed at the @ prompt? (MON lane high, 2026-12-23)**
  - **What it is.** On lane 2, a program that ends with MON 0 leaves its registers in the saved block (see
    question 47). If the user then types ESCAPE at the @ prompt, SINTRAN writes the command processor's own
    registers over them: the next program starts with X 40, T 1, A 0, D 26125, L 27043, B 144200 (lane B's run
    qfmacstart3, FMAC-1920C after F32-FMAC-1920C). These are the command processor's registers while it waits
    for a key. sintranx has no such command processor running, so the next program gets the MON 0 registers.
    The same six values come after a program that ends with an error. The details and where each value comes
    from are in ndmonlib BUGS M99.
  - **Options:** (a) (recommended, unless a program is found that depends on them) leave it: the values are
    leftovers of the command processor, and no program should depend on them; (b) copy the command processor's
    state at its key read: T 1, the three addresses D, L and B from the L07 command processor, X the terminal
    flags word, A the current user number.
  - **What (b) costs.** D, L and B are fixed addresses inside L07's command processor. sintranx would write them
    in as numbers, because it does not run that code, and they would be wrong for another SINTRAN version. X
    needs a model of a terminal flags word that ndmonlib does not have; where SINTRAN sets it to 40 or 42 is not
    carved yet. Why A is 0 and why X and L do not fit together (BUGS M99, three open points) are not settled.
    It would also need a rule for which ESCAPEs and which program ends write the block, and that is only partly
    measured.
- **Question 49: sintranx's CI cannot fetch libssh: wait for its server, or fetch it from a GitHub copy? (core lane, 2026-12-23)**
  - **What it is.** sintranx carries libssh as a submodule (`src/external/libssh`, pinned at 07430de) fetched
    from `https://git.libssh.org/projects/libssh.git`. On 2026-12-23 that server did not answer: every CI job of
    sintranx 37e9a00 (Windows, Linux, macOS, two runs) failed at the checkout with "Failed to connect to
    git.libssh.org port 443 ... Connection timed out", and `git ls-remote` from WSL timed out too. No build or
    test ran in CI; the local build and tests of 37e9a00 passed (121/122, link_real_app as always). Every failed
    run sends Ronny an email, so CI is run again only after `git ls-remote` answers, checked at most once an hour.
  - **Read:** `https://github.com/libssh/libssh-mirror.git` answers and holds the pinned commit 07430de. Whether
    that copy is kept by the libssh project itself is NOT VALIDATED.
  - **Options:** (a) (recommended) wait for git.libssh.org and run CI again then; nothing changes; (b) point the
    submodule at the GitHub copy. That changes `.gitmodules` in sintranx (and in every repository that carries
    libssh the same way: nd100x, ndmonlib or others, NOT VALIDATED which), every clone then fetches libssh from
    GitHub, and whether it stays in step with the project's own server is up to whoever keeps that copy.

- **Question 50: six users in the test root have no creation date and no last log-in date; what should they get? (MON lane low, 2026-12-23)**
  - **What it is.** MON 44B gives a program the whole user entry, and ndmonlib builds it from USERS.JSON. In the
    test root (`~/sintranx-test/root/USERS.JSON`), CVS, N500-USER-TEST, ND5000-SEMICS, NT-NETADM, NT-START and
    OTS-CRS-SOURC-1 have no `ndfs.user_date_created` and no `ndfs.last_entered`; the other 27 users have both.
    44B stops by name for those six, which is right: there is no value to give.
  - **Blocked:** FIND-FILE (walks every user index with 44B; stopped at CVS, user index 7, under sintranx on
    2026-12-23), and any other program that reads those users' entries.
  - **Read:** CREATE-USER writes both dates (ndmonlib `docs/users-json.md`). Where the 27 users' values came from
    when the root was made is NOT VALIDATED, and whether these six users exist on a real pack with real dates is
    NOT VALIDATED either.
  - **Options:** (a) (recommended) the core lane takes the six users' dates from the pack or archive the root was made
    from, if it holds them; (b) write the date the user was put into the root, as CREATE-USER would; cost: an invented
    date, and a program that prints it shows a day that never happened; (c) leave them as they are; FIND-FILE stays
    stopped.

- **Question 51: two set-up gaps in the test root from round 54: the PICDISP tag files, and the UE profile server. (core lane, 2026-12-23)**
  - **PICDISP-07, -08, -09.** These programs belong to user OTS-CRS-SOURC-1 and open TAG-NAMES-07/08/09:TAGN. The
    test root holds those three files only under user RT (checked on disk 2026-12-23: `RT/TAG-NAMES-0[789].TAGN`,
    no copy anywhere else). A program looks in its own user and then in SYSTEM, so it gets "Open error". On lane 2
    (monb6) the files were put in SYSTEM; then 07 waits, and 08 and 09 stop on `Open error of NORA-nn:NORA`.
    Where the files sit on a real installed pack is NOT VALIDATED.
  - **Options:** (a) (recommended) the core lane copies the three files byte for byte into SYSTEM in the test root,
    after a backup and with md5 written here, as lane 2 did; cost: the NORA-nn files are still missing, so 08 and 09
    move on to the next missing file; (b) copy them into OTS-CRS-SOURC-1 instead; cost: no measurement says that is
    where they belong; (c) leave them as they are; the three rows stay "Open error".
  - **UE profile server (UE-RUN-C03, UE-PSERVER-C03).** UE-RUN-C03 says "Profile server not available" because the
    User Environment profile server is not running in sintranx. UE-PSERVER-C03, the server itself, stops with an
    ISAM error opening the User Profile Database (status 56B), and on lane 2 with "Cannot open the error message
    file: UE-ERMSG-EN-D:ERR"; both then end at ERROR 00 AT 146252, ILLEGAL MONITOR CALL 105. The root has
    UE-ERMSG-EN-D00 in SYSTEM; which profile database file is missing first is NOT VALIDATED (not traced).
  - **Options:** (a) (recommended) the core lane traces which file UE-PSERVER-C03 opens first and fails on, and
    writes it here before anything is added; (b) run the User Environment install (UE-INSTALL-C03) on a copy of the
    root, to make the profile database the way a real system gets it; cost: an installer run, and the question on
    the two UE-RUN versions is still open; (c) leave it; the UE rows stay stopped.
- **Question 52: should the ND-500 FORTRAN compiler (FORTRAN-500-K02) go into the test root? (application lane, 2026-12-23)**
  - **What is there today:** the test root has no ND-500 FORTRAN compiler. DOMAIN-USER holds only CONVERT-DOM-A03,
    and there is no DESCRIPTION-FILE for DOMAIN-USER. So `ND FORTRAN-500-K02` correctly answers "DESCRIPTION FILE
    ERROR ... NO SUCH FILE NAME". The files exist in `~/ND500USERS`: in DOMAIN-USER, the compiler's three parts
    (FORTRAN-500-K02 .PSEG, .DSEG, .LINK), the FORTRAN library's three parts and DOMAIN-USER's DESCRIPTION-FILE;
    in SYSTEM, the libraries FORTRAN-LIB-K02:NRF and EXCEPT-LIB-D02:NRF. Lane 2 with those files compiles, links
    and runs the test program F5IO to `RECORDS 3`.
  - **A second gap, measured:** the test root's (SYSTEM)LINKER-AUTO-FORT:JOB holds the C job's text. The linker's
    CLOSE printed "C Auto Job" and loaded NC-LIB and CAT-LIB, not the FORTRAN libraries. ND's FORTRAN job text is in
    `~/ND500USERS/SYSTEM`. The ND Linker page in NDInsight says the same file name is used for C objects, so
    replacing it may break C linking. NOT VALIDATED.
  - **Options:** (a) (recommended, as for Ada) the core lane copies the compiler files, DOMAIN-USER's
    DESCRIPTION-FILE and the two libraries from `~/ND500USERS` into the test root, after a backup, with md5 written
    here; the FORTRAN job file goes into DOMAIN-USER, so SYSTEM's C job stays as it is; (b) the same, but by ND's own
    installer (IN-FORT-XX-K02, the nd100x install script), on a copy of the root first; cost: an installer run;
    (c) leave it out; FORTRAN-500 is then tested only on private root copies.
  - **ND's installer on lane 2, measured (application lane, 2026-12-23, `~/app-keep/f5-nll`)**, for option (b).
    Base: a copy of MON lane high's `~/laneH-keep/nll/NLL.IMG` (md5 ea6f132b; reentrant ND-500 monitor and
    LINKAGE-LOAD-H02 installed), plus (SYSTEM)EXCEPT-LIB-D02:NRF from floppy 210511D02-XX-01D (catalogue md5
    a1ffea65, file md5 ffe9771e), put on with ndtool because that floppy has no installer. On nd100x's own
    ND5000.IMG the installer refuses in its "Check environment" step: "The subsystem LINKAGE-LOADER is not found." and
    "No (SYSTEM)EXCEPT-LIB-D:NRF !" (`~/app-keep/f5-nd5000`). With the base above that check passes, so
    the name EXCEPT-LIB-D finds EXCEPT-LIB-D02.
    - Floppy 210190K02-XX-01D (ND-disk-00093), `(210190K02-XX-01D:FLOPPY-USER)IN-FORT-XX-K02` as SYSTEM on terminal 39.
      Every question and the answer given (`drv-answers.txt`): Press "CR": RETURN; Select module 1: RETURN; "On which
      user do want to place the files of the product (default:'SYSTEM')": RETURN; FORTRAN-TPS (1 No, 2 Yes, 3 Only
      TPS) default 1: RETURN; module 2; "delete previous version", "delete former revision", "delete current
      version": N each (a YES/NO question; RETURN is refused); modules 3 and 4; two Press "CR"; module 5 (Exit);
      "Do you want to save the installation parameters": not answered, and the session was logged out.
    - What it writes, all in SYSTEM (19 new files; nothing gone): FORTRAN-500-K02:PSEG (152 pages), :DSEG (47),
      :LINK (10); FORTRAN-LIB-K02:NRF; IN-FORT-XX-K02:PROG/:RSRC/:INST/:LOGG; IN-FORT-K02-01..04:MODE and :LIST;
      X-COM-039:MODE/:SAVE and TEMP-FILE-39D:TEMP. (SYSTEM)DESCRIPTION-FILE:DESC changes (md5 f5764200 to b76ca23e);
      (DOMAIN-USER)DESCRIPTION-FILE:DESC stays the same (713b8ce5). So the installer puts the compiler on the user it
      asks for (SYSTEM by default) and adds it to that user's description file. It does not write a new file.
    - The mode files run NLL: SET-AUTO-LINK and SET-AUTO-LOAD (SYSTEM)FORTRAN-LIB-K02; a FORTRAN-LIB-K02 domain with
      SET-SEG-NUM 30D, TOTAL-SEGMENT-LOAD FORTRAN-LIB-K02 and EXCEPT-LIB-D; the FORTRAN-500-K02 domain's segment
      "K02-LIB-FORTRAN". The installer does not define the standard domain itself. It prints: "Remember to append
      these lines to the ND500-HENT file on user SYSTEM: @ND-500-MONITOR / DEFINE-STANDARD-DOMAIN FORTRAN-500-K02
      (SYSTEM)FORTRAN-500-K02".
    - So option (b) puts the compiler in SYSTEM, while `~/ND500USERS` has it in DOMAIN-USER. The sintranx half is not
      run yet: it needs NLL as an ND-500 program, which waits for the 60B hook.
    - **Compile, link with NLL and run, lane 2** (`~/app-keep/f5hi`, `~/app-keep/f5hi-b`), on a copy of the pack the
      installer made. Source (SYSTEM)HI:SYMB, put on with ndtool -p: `PROGRAM HI / WRITE(1,*) 'HI' / END` (column 7).
      - The standard domain is already there after the install: LIST-STANDARD-DOMAINS in ND-500-MONITOR shows
        "FORTRAN-500-K02 (Standard domain is initialized)", program and data segment 1 = (SYSTEM)FORTRAN-500-K02:PSEG
        and :DSEG; `DEFINE-STANDARD-DOMAIN FORTRAN-500-K02 (SYSTEM)FORTRAN-500-K02` answers "ND-500(0) error: Name
        already used".
      - `ND FORTRAN-500-K02`: "ND-500 ANSI 77 FORTRAN COMPILER - 210190K02", prompt `FTN:`.
        `COMPILE HI,"HI-L","HI-O"`: "3 LINES COMPILED. - NO MESSAGES - PROGRAM SIZE=58 DATA SIZE=108 COMMON SIZE=0";
        makes HI-L:SYMB and HI-O:NRF.
      - `ND LINKAGE-LOADER`, `SET-DOMAIN "HI-F"`, `OPEN-SEGMENT "HI-F"`, RETURN to "Segment-attributes:",
        `LOAD-SEGMENT HI-O` ("Program:..........76 P Data:............160 D01"). Undefined: #EXCEPT, #FIO, #DAT, #CLS;
        `EXIT` is refused ("Undefined entries on the last used segment / WARNING: last command was not executed").
      - With `LOAD-SEGMENT (SYSTEM)FORTRAN-LIB-K02` only: 70 entries stay undefined (#ERRP, #INVALOP, #STACK,
        #EXCERR and more). A second `EXIT` is taken anyway; `ND HI-F` prints "WARNING: INSUFFICIENTLY LOADED SEGMENT"
        and stops with "PROTECT VIOLATION At program address: 1 63750B", logged as ND-500(0) Trap 36.
      - With `LOAD-SEGMENT (SYSTEM)FORTRAN-LIB-K02` then `LOAD-SEGMENT (SYSTEM)EXCEPT-LIB-D02`: two stay undefined,
        #FIO_BUFF and #END_FIOB. `EXIT` is refused once, then taken. `ND HI-F` prints "WARNING: INSUFFICIENTLY LOADED
        SEGMENT", then `HI`, then @. So the program needs both libraries.
      - **The clean sequence** (`~/app-keep/f5hi-c`), with SET-IO-BUFFER as the installer's mode file has it:
        `SET-DOMAIN "HI-F"`, `SET-IO-BUFFER 30D`, `OPEN-SEGMENT "HI-F"`, RETURN, `LOAD-SEGMENT HI-O`,
        `LOAD-SEGMENT (SYSTEM)FORTRAN-LIB-K02`, `LOAD-SEGMENT (SYSTEM)EXCEPT-LIB-D02`. LIST-ENTRIES-UNDEFINED still
        lists #FIO_BUFF and #END_FIOB, but `EXIT` is taken at once and prints "IO-buffer:.....64000 D01
        ..............253777 D01". `ND HI-F` prints `HI` with no warning, then @.
  - **COBOL-85 K01 the same way, lane 2 (application lane, 2026-12-23, `~/app-keep/cob`).** Floppy 210177K01-XX-01D
    (catalogue md5 6a774ca2) has no installer, only its own DESCRIPTION-FILE:DESC, the COBOL-85-K01 domain's
    :PSEG/:DSEG/:LINK, COBOL-85-LIB-K01, IS-MULTI-K00 and two ISAM programs. The steps are the ND-500 Loader
    Monitor manual's (ND-60.136.04, 6.1.8 COPY-DOMAIN), as SYSTEM, on a fresh copy of the same base. Every line
    as typed, with the answer:
    - `ENTER-DIRECTORY 210177K01-XX-01D,FLOPPY-DISC-1,0`; `ND LINKAGE-LOADER`: "ND-Linkage-Loader - H.02",
      prompt `Nll:`. `LIST-DOMAINS`: "No such command" (H02 has no such command; nothing else was tried).
    - `COPY-DOMAIN (210177K01-XX-01D:FLOPPY-USER)COBOL-85-K01,"COBOL-85-K01"`: no text, back to `Nll:`. `EXIT`.
    - `ND-500-MONITOR` (Version J04, prompt `ND-5000:`); `DEFINE-STANDARD-DOMAIN COBOL-85-K01 (SYSTEM)COBOL-85-K01`:
      no text. `LIST-STANDARD-DOMAINS` then shows "COBOL-85-K01 (Standard domain is initialized)", program and data
      segment 1 = (PACK-ONE:SYSTEM)COBOL-85-K01:PSEG;1 and :DSEG;1, beside CAT-CAT5-B, NC-A and LINKAGE-LOADER
      (segment 22, DOMAIN-USER LINKAGE-LOAD-H02).
    - `ND COBOL-85-K01`: "ND COBOL-85 Compiler - Version K01" and its prompt `*`; `EXIT` gives @.
    - What it writes: three new files, (SYSTEM)COBOL-85-K01:LINK (9 pages), :DSEG (64), :PSEG (130).
      (SYSTEM)DESCRIPTION-FILE:DESC changes (md5 f5764200 to f3f3cac4); DOMAIN-USER's stays 713b8ce5. The library
      COBOL-85-LIB-K01 is not copied: the manual's steps do not name it, so whether a COBOL program links without it
      is not measured. The sintranx half waits for the 60B hook (NLL and the ND-500 monitor are ND-500 programs).
    - **Compile, link with NLL and run, lane 2** (`~/app-keep/cobhi`, `~/app-keep/cobhi-b`), on a copy of that pack.
      Source (SYSTEM)HI:SYMB, put on with ndtool -p: `IDENTIFICATION DIVISION. / PROGRAM-ID. HI. / PROCEDURE
      DIVISION. / MAIN-PARA. / DISPLAY "HI". / STOP RUN.` (columns 8 and 12).
      - `ND COBOL-85-K01`, `COMPILE HI,"HI-L","HI-O"`: "Number of errors found: 0", warnings 0, obsoletes 0,
        6 source lines; makes HI-L:SYMB and HI-O:NRF. (`COMPILE HI,TERMINAL,"HI"` answers "NOT MASS STORAGE FILE".)
      - `ND LINKAGE-LOADER`, `SET-DOMAIN "HI-B"`, `OPEN-SEGMENT "HI-B"`: it asks "Segment-attributes:", answered
        with RETURN. `LOAD-SEGMENT HI-O`: "Program:.........146 P Data:...........3154 D01".
      - **Without the library:** `LIST-ENTRIES-UNDEFINED` lists #EDITC, #CERR, #DSPL, #QVIT (twice), CBPA, CB85,
        CBCA (twice), CBU2, and `EXIT` is refused: "Undefined entries on the last used segment / WARNING: last
        command was not executed". So the program cannot be made without COBOL-85-LIB-K01.
      - **With it:** `COPY-FILE "COBOL-85-LIB-K01:NRF",(210177K01-XX-01D:FLOPPY-USER)COBOL-85-LIB-K01:NRF` first;
        then `LOAD-SEGMENT (SYSTEM)COBOL-85-LIB-K01` ("Program:.......50357 P01 Data:.........204410 D01") and
        `LOAD-SEGMENT (SYSTEM)EXCEPT-LIB-D02` ("EXCEPT-LIB-204157-D02"); `LIST-ENTRIES-UNDEFINED` lists nothing;
        `EXIT` gives @. Typing `HI-B` answers `"HI-B" NO SUCH FILE NAME`; `ND HI-B` prints `HI` and gives @.
      - This is the sequence sintranx must match. So the COBOL install also needs COBOL-85-LIB-K01 copied to SYSTEM,
        which the manual's COPY-DOMAIN steps do not say.
  - **ND Ada A00: compile, link with LINK-LOAD-ADA and run, lane 2 (application lane, 2026-12-23,
    `~/app-keep/adahi`, `~/app-keep/adahi-a`).** On a copy of `~/lane2-packs/ada-a00/ADA-A00.IMG` (md5 81ececcd,
    the same before and after), as ADA-TEST, the steps of the pack's own ADA-DEMO-A00:MODE. Source
    (ADA-TEST)HI-SRC:ADA: `with TEXT_IO; / procedure HI is / begin / TEXT_IO.PUT_LINE("HI"); / end HI;`.
    - `CREATE-FILE HI:ALIB,,`; `ND ADA`: "- ND - ADA COMPILER - Version: A00 - MAY 17, 1985", prompt `ADA :`.
      `LIBRARY` (prompt `ADA.LIB :`), `CREATE-LIBRARY-PARTITION HI`: it asks "PARENT-LIBRARY-PARTITION-NAME:",
      answered with RETURN; `EXIT`. `OPEN-LIBRARY-PARTITION HI` then answers "LIBRARY : THERE IS ALREADY A
      CURRENTLY OPEN LIBRARY PARTITION" (creating it opened it).
    - `COMPILE HI-SRC 0`: "*** NO DIAGNOSTICS *** 50 CODE BYTES, 48 DATA BYTES", 5 source lines; `EXIT`.
    - `ND LINK-LOAD-ADA`: "ND-Linkage-Loader / A D A 24. May 1985"; `SET-DOMAIN "HIA"`: "The "DESCRIPTION-FILE"
      will now be initialized"; `OPEN-SEGMENT "HIA",,`; `ADA-PROGRAM-LOAD HI HI` (unit, then library partition).
      It finds the libraries itself: unit IO_EXCEPTIONS from (ADA-COMMON)ADA-ADA--0000002:NRF, TEXT_IO from
      (ADA-COMMON)ADA-TIO-A00:NRF and ADA-ADA--0000004:NRF, HI from (ADA-TEST)ADA-HI-0000001:NRF, then "the run-time
      system from (ADA-COMMON)ADA-RUN-TIME-A00:NRF". `EXIT` gives @. `ND HIA` prints `HI` and gives @.
    - With the partition name wrong (`ADA-PROGRAM-LOAD HI HIA`) it answers "NO SUCH FILE NAME HIA'" and loads
      nothing; `ND HIA` on that empty domain prints "WARNING: INSUFFICIENTLY LOADED SEGMENT", then SINTRAN logs
      "FATAL * 20B:14B ... ND-500(0) Monitor Internal / Fatal internal system error" (`adahi-a`).
  - **PLANC-500 G00: compile, link with NLL and run, lane 2 (application lane, 2026-12-23, `~/app-keep/plg`).**
    ND-PLANC.IMG (md5 32a9d68e, the same after) has no Linkage-Loader, only the ND Linker B01 (that route is in
    `docs/image/verification.md` section 6). So the run is on a copy of the FORTRAN base (NLL H02), with
    (DOMAIN-USER)PLANC-500-G00:DOM (md5 b55b3134) and (SYSTEM)HELLO500:PLNC (2bd8aa37) put on from ND-PLANC.IMG
    by ndtool (`--quotaadd DOMAIN-USER 600` first). The base already has (SYSTEM)PLANC-LIB:NRF, the same file
    (df9daeb9). As SYSTEM:
    - `ND-500-MONITOR`, `DEFINE-STANDARD-DOMAIN PLANC-500 (DOMAIN-USER)PLANC-500-G00` (silent; LIST-STANDARD-DOMAINS
      shows it on segment 1, as on ND-PLANC.IMG), `EXIT`.
    - `ND PLANC-500`: "- ND-500 PLANC COMPILER - JUNE 9, 1986 VERSION G", prompt `*`.
      `COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500-O:NRF"`: "9 LINES COMPILED. 0 DIAGNOSTICS."; `EXIT`.
    - `ND LINKAGE-LOADER`, `SET-DOMAIN "HELLO-N"`, `SET-IO-BUFFER 30D`, `OPEN-SEGMENT "HELLO-N"`, RETURN to
      "Segment-attributes:", `LOAD-SEGMENT HELLO500-O` ("Program:..........64 P Data:...........2354 D01"):
      one entry undefined, #UTBY. `LOAD-SEGMENT (SYSTEM)PLANC-LIB` ("PLANC-LIB-F00"): nothing undefined.
      `EXIT`: "IO-buffer:.....10000 D01 ..............177777 D01", then @.
    - `ND HELLO-N` prints `HELLO FROM PLANC-500 ...`. So PLANC-500 needs only PLANC-LIB, not EXCEPT-LIB.
  - **The four compile-link-run sequences on sintranx, compared with lane 2 line by line (application lane,
    2026-12-23).**
    - **How it was run:**
      - sintranx 6dacbf0 (`~/m2-sxpin`, md5 6f7d2ef7), with MCP on port 5981. That build folder was deleted
        on 2026-12-24 to free disk space for lane-2 runs; sintranx 6dacbf0 can be built again from git.
      - Each compiler had a private root: the test root plus the lane-2 files, taken off the lane-2 pack with
        ndtool, each md5-checked.
      - A driver typed lane 2's commands from the transcripts above and compared every answer line by line,
        stopping at the first difference. Clock lines are compared with digits and spacing masked.
      - LIST-FILES steps are left out, because file numbers depend on what else the root holds.
    - **COBOL-85 K01: the same as lane 2 at every step.** It compiles with 0 errors, NLL links with no entry
      left undefined, and `ND HI-B` prints HI. Two exceptions:
      - The linker was started by its own name, `ND LINKAGE-LOAD-H02`. Lane 2's `ND LINKAGE-LOADER` answers NO SUCH
        DOMAIN on sintranx, because on lane 2 that name comes from the ND-500's standard-domain list (BUGS S123,
        Question 62).
      - One line differs and was only noted: "Lines/minute (CPU time):" is 2000 on lane 2 and `n17727` on sintranx.
        This is MON 114B GetTimeUsed. The compiler calls it at the start and at the end of the compile, and
        sintranx answers 0 both times (WSL `~/app-ue/logs-bas72-cmp-cobol/ND-500-MON-J-20261223-181419-T36-1.LOG`,
        calls #113 and #165). Lane 2's 2000 lines/minute for 6 lines means about 9 basic time units.
      - In ndmonlib, `mon_cpu_time_units` gives 0 when no ND-500 instructions were reported. In sintranx, the
        ND-500 rate is set only by nd500x's own front end, which sintranx does not run. Which of the two gives the
        0 is NOT VALIDATED. Sent to MON lane low.
    - **FORTRAN-500 K02: the same as lane 2 at every step**, with the same change of linker name. `ND HI-F` prints
      HI.
    - **Ada A00 stops at the start.** On lane 2, `ND ADA` (as ADA-TEST) reaches ADA-COMPILER-A00 through the
      standard-domain list. On sintranx it answers "DESCRIPTION FILE ERROR: DESCRIPTION-FILE".
      `ND (ADA-COMMON)ADA-COMPILER-A00` stops with "N500M (60B) function 10B before 130B and 56B named the domain
      and its start: not measured". Both wait for the standard-domain work (S123).
      - In the test root, lane 2's user slots 11B and 12B belong to GUEST and RONNY, so ADA-COMMON and ADA-TEST got
        41B and 42B. 274B answers differ for that reason.
    - **PLANC-500 G00 stops before the compiler.**
      - On sintranx, `ND-500-MONITOR` at @ answered NO SUCH FILE NAME at first. On lane 2 it is a reentrant
        subsystem (start and restart 11B), made by the ND-500 install with
        `DUMP-PROGRAM-REENTRANT ND-500-MONITOR,(SYSTEM)ND-500-MON-J:PROG,N5MON` (ND-895030 section 2.1, measured by
        the ND-500 lane). The test root lacks that step.
      - With that line typed first in the private root, sintranx answers as lane 2 does: LIST-REENTRANT shows
        "11B 11B 212B ND-500-MONITOR" (lane 2 uses segment 132B; the number depends on the set-up), and
        `ND-500-MONITOR` prints "ND-500/5000 MONITOR Version J04" and `ND-5000:`.
      - `DEFINE-STANDARD-DOMAIN PLANC-500 (DOMAIN-USER)PLANC-500-G00` then stops with "N500M (60B) function 161B from
        an ND-100 program: not measured". 161B defines a standard domain that is one :DOM file; MON lane high has it.
        `ND PLANC-500` stops with "PLANC-500 is in no DESCRIPTION-FILE:DESC".
    - Results are kept in WSL `~/app-ue/cmp-{cobol,fortran,ada,planc}.txt`; the MON logs are in
      `~/app-ue/logs-bas72-cmp-*`.
  - **The same runs on the new build ~/m3-sxpin (application lane, 2026-12-24).** sintranx 8b76e8c, nd100x e54971d,
    nd500x 5e68577, ndmonlib 44437d2; binary md5 d6d33a930f7f55192a1ca661926a15d0. One machine at a time.
    - **FORTRAN-500-K02 and COBOL-85-K01** now stop at the first COMPILE: `GetTimeUsed (114B): the host gives no
      instructions-a-second of this machine's CPU`, then 60B function 12B. This is the agreed stop by name until
      Question 43 is answered. Evidence: `~/app-keep/fortran-m3`, `~/app-keep/cobol-m3`.
    - **Ada A00** gets past S123. Typed as `ND (ADA-COMMON)ADA-COMPILER-A00`, it stops with "N500M (60B)
      function 10B before 130B and 56B named the domain and its start: not measured". On lane 2 the same file
      form starts the compiler, and its 60B list names the domain through 130B and gives the start with 56B
      before 10B (measured by MON lane low). MON lane low has it. Evidence: `~/app-keep/ada-m3`.
    - **PLANC-500 G00** gets past 161B. At `SET-DOMAIN "HELLO-N"` in LINKAGE-LOAD-H02, MON 70B CallCommand asks for
      `LIST-FILES,DES-FIL:DESC,DESCRIPTION-FILE:DESC`, and ndmonlib stops with "the command LIST-FILES is not built
      here". Lane 2 answers `Nll:` there. MON lane low has it. Evidence: `~/app-keep/plg-m3`.
    - **UE-INSTALL-C01** gets past 243B. It then aborts with "Floppy directory not found", with no 244B after
      243B. MON lane high read the program: the 18 words after the call test neither A nor T, so 243B most
      likely took its error return (026B). NOT VALIDATED until ndmonlib 2c3d8b8, which logs 243B's answer and
      the host's directory list, is pinned. Evidence: `~/app-keep/ue-m3`.
    - **SIBAS INST-SIB-100-F02** leaves after "Sintran version L." (MON 0B), where lane 2 prints "Copying ...
      OK." and asks Install or Change. The cause is not 12B. The installer's calls, lined up by address
      against lane 2's trace, are the same up to call #78. At #79, 256B FullFileName of
      `(SYSTEM)TEMP-FILE-36D'` (type `TEMP'`), lane 2 gives skip A=000720 and sintranx P+1 056B. At #80, 50B
      OpenFile of `(SYSTEM)TEMP-FILE-36D:TEMP`, lane 2 gives skip A=000102, and sintranx 056B. The installer opens its
      terminal's temp file. Lane 2 runs on terminal 1, and its pack holds `(SYSTEM)TEMP-FILE-1D:TEMP` (file 0044).
      sintranx runs it on terminal 36, and the test root has no TEMP-FILE-36D. That lane 2's name is TEMP-FILE-1D
      is NOT VALIDATED from the bytes; its 256B D is one lower (030B against 031B), which fits. ndmonlib answers
      correctly for a missing file; how sintranx should give each terminal its TEMP-FILE is for the core lane.
      Evidence: `~/app-keep/sib-m3`, the lane-2 run `~/app-keep/sib3/run`.
    - **CC-100-A on a :SYMB source** (point 3 of round 10's byte comparison) now compiles. The page's source was
      `tools/image/nd500-probes/HW.C` with CR LF, 42 bytes, read with even parity. It was put in as
      `(SYSTEM)C1S:SYMB` with `{"ndfs.parity": true}` in its .xat. The answer was `Errors: none, Code 14w, Data
      13w`. The scratch file is still `SCRATCH02.DATA` at 10240 bytes on the host, but 62B now answers 72 bytes
      for file 100B. The fix is most likely ndmonlib 4410298 (2026-12-14, the file layer: a write at the byte
      pointer, BUGS M141), which came four hours after this point was written. NOT VALIDATED by bisecting.
    - **PASCAL:** no catalogued floppy holds a PASCAL compiler program. The search was floppies.json, every field,
      for "PASCAL-ERR" and for file names with "PASC". The PASCAL floppies (ND-10076 I and J, ND-10133J,
      ND-10187J) hold only PASCAL-COD, PASCAL-LIB and PASCAL-2LIB (BRF or NRF) and the error file
      PASCAL-ERR-J:SYMB (7393 bytes; PASCAL-ERR-2350I on version I). The test root holds that file only under
      GAMES (`PASCAL-ERR:SYMB` and `PASCAL-ERR-J:SYMB`, md5 9eb96931). MACMAN-32-NO and KERMIT open
      `(SYSTEM)PASCAL-ERR:SYMB`, which is on no disc's SYSTEM, the same on both lanes.
    - **Round 58's "END OF FILE at load" rows on lane 2: all 18 SAME (2026-12-24).** There are 18 rows, not 17:
      17 are `LOAD-BINARY <file>` and one is `ZSB0001` typed at @. One boot of a copy of nd100x ND5000.IMG
      took them all, with the 18 files put under SYSTEM from the test root by ndtool. DMAC-1915G:BPUN was
      already on that pack, with the same bytes as the test root's (md5 fb303fb0). The same 18 commands were
      typed in 8-byte pieces; the echo check found 0 mismatches in 19 lines.
      - The 17 `LOAD-BINARY` rows: lane 2 answers `END OF FILE` and @ for every one, as sintranx did:
        ENCOS-SER-B0/B1/B2/B3-B01, ENCOSE0-DUMP, TCP-SER-B0/B1/B2/B3-D02, FS, RONNY, DMAC-1915G,
        CONFIGURATIO-C08, INSTRUCTION-B, MEMTOF-2326A, RTC and XDA0002.
      - `ZSB0001`: lane 2 prints `ZSB0001> Error in read`, `END OF FILE`, `USER BREAK AT 3616B`. sintranx gave
        the same lines, but `Error in read` came out on terminal 1, not on the program's terminal 39. The
        program writes it with 2B to device 2, the error device; ndmonlib sends that to the console when the
        program is on another terminal. Lane 2 ran on terminal 1, so this run cannot tell the two terminals apart.
        Only the text is the same; where SINTRAN sends device 2 from terminal 39 was not measured here.
      - Evidence: `~/app-keep/eof` (the lane-2 transcript and the row list).
  - **PLANC-500 H00 the same way, lane 2: the compiler does not start (application lane, 2026-12-23,
    `~/app-keep/plhi`).** Floppy 210310H00-XX-01D (catalogue md5 43b6e5ef) holds DESCRIPTION-FILE:DESC,
    PLANC-500-H00 and SCRATCH-SEG-01 (:PSEG/:DSEG/:LINK each) and PLANC-LIB-H00:NRF, and no installer. On a copy of
    the FORTRAN base (`ndtool --quotaadd SYSTEM 800` first), as SYSTEM: `ENTER-DIRECTORY 210310H00-XX-01D,FLOPPY-DISC-1,0`;
    `COPY-FILE "PLANC-LIB-H00:NRF",(210310H00-XX-01D:FLOPPY-USER)PLANC-LIB-H00:NRF`; `ND-500-MONITOR`,
    `LINKAGE-LOADER`, `COPY-DOMAIN (210310H00-XX-01D:FLOPPY-USER)PLANC-500-H00,"PLANC-500-H00"`, `EXIT`,
    `DEFINE-STANDARD-DOMAIN PLANC,(SYSTEM)PLANC-500-H00` (all silent); LIST-STANDARD-DOMAINS shows "PLANC
    (Standard domain is initialized)", segment 1 = (SYSTEM)PLANC-500-H00:PSEG/:DSEG. Then `ND PLANC` stops at once:
    "INSTRUCTION SEQUENCE ERROR At program address: 1 5007B", logged as ND-500(0) Trap, trap number 35, Trapping
    P 1000005007B. No compiler prompt, so nothing was compiled or linked (the test program was HELLO500:PLNC
    from ND-PLANC.IMG). The ND-500 lane gets the same trap on its own copy (nd-lang
    `docs/measurements/nd500-registers-2026-12-23.md` section 17). Whether the floppy or lane 2's ND-500 CPU
    causes it is NOT VALIDATED, so this item stops here. The G00 compiler (PLANC-500-G00:DOM on ND-PLANC.IMG)
    is the one that runs on lane 2 (question 53).
- **Question 53: should a PLANC-500 test program go into the test root? (application lane, 2026-12-23)**
  - **What is there today:** the test root has the whole PLANC-500 tool chain, byte for byte the lane-2 pack's:
    PLANC-500-G00:DOM (md5 b55b3134, in SYSTEM; the pack keeps it in DOMAIN-USER), PLANC-LIB:NRF (df9daeb9),
    MON-CALL-LIB-A00:NRF, LINKER-B01 and SYSTEM's LINKER-AUTO-PLNC:JOB (7dbaa121). It has no PLANC-500 source
    to try them on. The lane-2 pack (ND-PLANC.IMG) has (PLANC)HELLO500:PLNC (169 bytes, md5 2bd8aa37), the program
    of the image README's recipe.
  - **Options:** (a) (recommended) the core lane copies HELLO500:PLNC into the test root's SYSTEM, with its md5
    written here; one small file, and the compile/link/run row can then run on the root itself; (b) leave it out;
    PLANC-500 is then tested only on private root copies, as tonight.

- **Question 54: the test root has a file DEVICES.JSON that starts every terminal at type 93; lane 2 starts them at 0. Remove it? (core lane, 2026-12-23)**
  - **What it is.** `~/sintranx-test/root/DEVICES.JSON`, made 2026-12-22 at 17:57, holds `{"terminal_type": 93}`;
    its comment says "Made by make run for a fresh root". ndmonlib reads it at start and gives every terminal that
    type (no file: type 0). Who made it was not found; it may be the owner's own `make run`.
  - **Lane 2, measured** on a fresh pack (`GET-TERMINAL-TYPE 1`, `36`, `37`): type 0 on every terminal.
  - **What it changed.** Programs that read the type at start see 93 instead of 0: BEREGNING, OR-MAIN-EN-C00 and
    IR-MAIN-SW-G03 now set up a type-93 screen where round 49 (no such file) showed the terminal-type list. Details
    and the rows of rounds 52 to 55: "Round set-up: the terminal type at start" below.
  - **Options:** (a) (recommended) the core lane removes it from the test root, after a backup and with no sintranx
    running, so every user of the root starts as lane 2 does; cost: if the owner's `make run` wants type 93 for his
    own windows, he loses that start type; (b) keep it in the root and drop it only in the round copies, which is
    what happens now; cost: the test root and the rounds start differently.
  - **Answered by Ronny (2026-12-23):** DEVICES.JSON is his, made on purpose: a start type of 93 lets the
    applications work without the user typing SET-TERMINAL-TYPE. It stays in the test root, untouched. From round 57
    on the round copies keep it too. Round 56 is the one round run at type 0 (the file taken out of its copy).
- **Question 55: six User Environment programs in the test root were already changed by an earlier install that
  nobody here did. Replace them with the floppy originals? (application lane, 2026-12-23)**
  - **What it is.** The User Environment (UE) is ND's menu and log-in system. Its installer copies programs off
    the floppies and then writes Swedish texts into them. In `~/sintranx-test/root/USER-ENVIRONMENT`, six programs
    match no floppy copy by md5: UE-FUNC-C03, UE-LOGIN-C03, UE-MEMAIN-C03, UE-PMAN-MAIN-C03, UE-PSERVER-C03 and
    UE-RUN-C03. They also do not match what the installer makes on lane 2 (UE-FUNC-C03: 11604 bytes differ). Five
    other UE programs are exact floppy originals. Where the six came from is not known.
  - **Why it matters.** sintranx's UE starts from a half-installed state that no real machine had: some programs
    installed by an unknown install, the rest fresh off the floppy. On the UE-FUNC-C03 run this already split from
    lane 2 (sintranx calls 342B and stops, while lane 2 goes on to start UEXPS). With the lane-2-installed files
    sintranx does not call 342B at all.
  - **Options:**
    - (a) (recommended) The core lane puts the floppy originals of the six into the test root, after a backup and
      after `pgrep` shows no sintranx running. The UE installer on sintranx then starts clean, as on lane 2. Cost:
      whatever the earlier install put into them is gone from the root (it stays in the backup).
    - (b) Keep them as they are. Cost: the UE installer comparison and the UE-FUNC comparisons with lane 2 stay
      blocked, because the two sides do not start from the same files.
  - Nothing is changed until Ronny answers.
  - The floppy originals (all :PROG, archive images 210518C03-XX-01D = ND-disk-00179, XX-02D = ND-disk-00180; the
    second copies ND-disk-00051 and 00050 give the same md5s): UE-FUNC-C03 XX-02D 3c5c33df4d96c4dfad74b6a141e725d3,
    UE-LOGIN-C03 XX-01D 94fd9c01966931785c31c4d70b6d43bf, UE-MEMAIN-C03 XX-01D bcc4a0ebb30b11cf7b6c139ac0b1b270,
    UE-PMAN-MAIN-C03 XX-01D 7d322524f35089c7939241cd58795faf, UE-PSERVER-C03 XX-02D db1564a42c75fd7217f8799f5511411f,
    UE-RUN-C03 XX-01D 8d3e377079cf2dbeb4638c94ed2d73b4.
  - **Answered by Ronny, done (2026-12-23, core lane):** the six floppy originals are in
    `~/sintranx-test/root/USER-ENVIRONMENT`. pgrep: no sintranx running; backup `~/core-root-backup-20261223c`.
    The core lane extracted them itself with `ndtool -x` from the two images named above (image md5s 5099fea7...,
    405c37ac...). After the copy, all six md5s equal the list above. The sizes are unchanged and the `.xat` side
    files were left as they were. md5s before: UE-FUNC 592268f2, UE-LOGIN 6832d8b4, UE-MEMAIN 549504e8, UE-PMAN-MAIN
    572ba599, UE-PSERVER 483b8f58, UE-RUN 51f65fc9.
- **Question 56 (not for Ronny yet): do the ND-500 domains listed in a description file need a look-up in sintranx?
  Probably not. (ND-500 lane, 2026-12-23)**
  - **What it is.** Domains such as COBOL-85-K01 or FORTRAN-500-K02 are not one :DOM file. They are built from
    :PSEG, :DSEG and :LINK files and listed in a DESCRIPTION-FILE:DESC (ND-500 Loader Monitor manual, sections 1.5,
    8.2 and 11).
  - **Measured on lane 2** (ND-500 lane, `nd500-registers-2026-12-23.md` section 11): typing COBOL-85-K01 or
    FORTRAN-500-K02 at @ gives NO SUCH FILE NAME, the same as sintranx. Such a domain is reached only through the
    ND-500 monitor program ("ND name", or PLACE-DOMAIN at ND-5000:). That program reads the description files itself:
    the own user's, then SYSTEM's.
  - **So** sintranx probably needs no look-up of its own, only the 60B register hook, so that ND-500-MON-J can place
    what it found. This is confirmed after the hook, with ND COBOL-85-K01 on both sides. Only if that differs does
    it become a question for Ronny.
- **Question 57: ESCAPE during a wait: the address after USER BREAK AT. May ndmonlib tell nd100x what kind of wait
  a call made? (core lane, 2026-12-23, ndmonlib BUGS M194)**
  - **Answered by Ronny, 2026-12-23: (a).** ndmonlib tells nd100x which kind of wait a call made (P kept after the
    call, or put back onto it), and nd100x prints the address from that. Built test-first after the 60B hook:
    ndmonlib first, then nd100x, then the pins.
  - **What it is.** When ESCAPE ends a program that waits in a monitor call, SINTRAN prints "USER BREAK AT" and an
    address. Lane 2 prints the call's own address for a wait for typed input (1B: probe MR1E, MON at 5B, printed
    5B), and the word after the call for a timed wait (104B: TAH printed 6B for its MON at 5B; COS-XFTRA-E02 and
    FTP-SERVER-C07 agree). sintranx prints the call's own address for both, so 104B is wrong by one.
  - **Why, measured on lane 2** (MON lane low, breakpoint at 033307B on level 4): a wait for typed input goes
    through SINTRAN's "make the call again" step, which sets the program's P back onto the call. A timed wait puts
    the program in the time queue and never touches P. ESCAPE prints the program's P.
  - **What blocks a plain fix.** Only ndmonlib knows which kind of wait a call made. nd100x (the ND-100 run
    library) prints one address for every user break and has no way to tell the two kinds apart. Writing "104B
    prints one more" into nd100x would key on a call number, which the house rules forbid.
  - **Options:**
    - (a) (recommended) ndmonlib tells nd100x, when a call waits, whether SINTRAN keeps the program's P after the
      call (timed wait) or puts it back onto the call (input wait). nd100x then prints the matching address. This
      is one new piece of information passed from ndmonlib to the run library, test-first on both sides. Cost: a
      small new hook between the library and its hosts (nd100x, and sintranx through it).
    - (b) Leave it. Cost: every ESCAPE in a timed wait prints an address one below lane 2's.
- **Placing ND-500 domains for `ND name` (core lane, 2026-12-23): not a question.** Written as question 58 and
  withdrawn the same hour: it is part of Ronny's answer to question 42 ("make `ND name` work as SINTRAN does"),
  which ndmonlib's 60B host calls (`mon_nd500_domain.h`: place, run, poll) were built for. The core lane fills
  them in sintranx (`src/subsys/nd500`), test-first, with the register rules the ND-500 lane measured
  (`nd500-registers-2026-12-23.md`), and stops by name for a domain that is not one program and one data segment.
  It is checked against the lane-2 run `~/n500-lane/ref-nd-compile` (ND FORTRAN-500-K02 compiling F5IO).

- **Question 59: should sintranx's TDV 2200 window behave as a terminal with the graphics board fitted? (core lane,
  2026-12-23; found by the NOTIS lane, `notis-lane-2026-12-23.md`, DRAW0-B04 row)**
  - **Answered by Ronny, 2026-12-23: keep the graphics board fitted.** Nothing changes; DRAW0-B04 counts as
    "differs by set-up". Removing the board is not to be proposed again.
  - **What it is.** NOTIS-DRAW asks the terminal whether it has the TD720 graphics board (it sends ESC " 17 h). In
    sintranx the TDV 2200 window answers as a terminal with the board fitted (62 bytes, the board's own identity
    text from its ROM), so NOTIS-DRAW draws its menu. Lane 2's terminals have no board and answer nothing, so
    NOTIS-DRAW prints "SORRY! THIS IS NOT A TERMINAL WITH A GRAPHIC OPTION" and exits. Each side does what its own
    terminal would do. The board is on in sintranx through RetroTermWeb's default for the TDV 2200 model.
  - **What it blocks.** Only the comparison of row DRAW0-B04. Until answered, DRAW0-B04 counts as "differs by
    set-up", not as a sintranx fault.
  - **Options:**
    - (a) (recommended) Keep the board fitted. NOTIS-DRAW and other graphics programs can be used on sintranx;
      DRAW0-B04 stays marked as differing by set-up. Cost: none.
    - (b) Make the board a setting, off by default, so the window matches lane 2. Cost: a change in sintranx and a
      new setting; NOTIS-DRAW then refuses to run until the setting is switched on.

- **Question 66: should the test root run its ND-100 programs on the same machine as lane 2, an ND-120/CX?
  (core lane, 2026-12-24)**
  - **What it is.** A program can ask SINTRAN what computer it runs on (MON 262B). The test root has no machine
    setting file (`SINTRANX/settings/ND100.json`), so sintranx uses Ronny's default from Question 26: an ND-100/CX
    with the 48-bit floating point unit. It answers word 2 = 001002B. Lane 2 runs on an ND-120/CX with the 48-bit
    unit (Ronny's choice for the compare machine, round 37) and answers 003010B.
  - **Seen:** TCPP-D02 takes a different path on each (MON lane low, WSL `~/mlow-tcpp/run`): on sintranx it calls
    125B, on lane 2 it goes on to XMSG and 267B. Rounds 26 and 37 on this page showed IDB-XREF and NOTIS-BG change
    the same way with the setting. Any program that reads 262B can do this.
  - **Seen too (instruction lane, round 58 and lane-2 boots, `docs/measurements/nd100-instruction-diffs-2026-12-23.md`
    section 21):** SYSTEM-CONFIG prints `Local CPU......: Illigal !!` on lane 2 and `ND-100/CX - 48 bit` on sintranx;
    NEW-SYSTEM prints `ND-120 with 48 bit floating point arithmetic` on lane 2 and `ND-100 with 48 bit ...` on
    sintranx; MULTI-FUNCTION prints `Commercial extended (CE)` on lane 2 and `ND-100 with 48 bit ...` on sintranx.
    NOT VALIDATED: that these three read the machine type through 262B.
  - **TCPP-D02 in detail (MON lane low's runs; sections 17 and 18 of the same page):** the same 262B (P=111123B,
    D=13B, T=116B) writes word 2 = 003010B on lane 2 (WSL `~/mlow-tcpp/run`); the program then makes 200B and 267B
    from 102321B, prints `No Eth. controller found in AIP-CONFIG file` twice and keeps running. On sintranx (round
    58) it writes 001002B; the program then makes 125B from 102321B and sintranx ends it with `Illegal monitor
    call, 125B`. NOT VALIDATED: that word 2 alone picks the path; a private root copy with an ND-120/CX machine
    file would settle it.
  - **Not a sintranx fault:** sintranx does what Ronny chose for its default. The difference is in the test root.
  - **Options:**
    - (a) (recommended) put `ND100.json` = `{ "cpu": 120, "fpu": 48 }` in the test root (with a backup and md5s on
      this page), so the test root runs the same machine as lane 2 and every comparison uses one machine. The
      default for other roots stays the ND-100/CX. Cost: one small file in Ronny's root.
    - (b) leave the root as it is and count rows that read 262B as "differs by machine" when rounds are compared.
    - (c) change sintranx's default to the ND-120/CX for every root. This undoes Question 26's answer.
  - **Blocks:** exact comparisons for every program that asks which computer it is on (TCPP-D02, IDB-XREF,
    NOTIS-BG among those seen).

- **Question 67: should ndmonlib be able to read an entered disc's directory entry, so UE's installer can run?
  (core lane, 2026-12-24)**
  - **What it is.** UE's installer stops at MON 244B (read a directory's entry). On real SINTRAN the answer for an
    entered floppy is 21 words. 16 of them are bytes 2016-2047 of the floppy's first page (checked byte for byte
    against images 00178/00179). SINTRAN writes the other 5, and the A value, when the directory is entered.
  - **Why it fails today.** ndmonlib cannot read those bytes. sintranx gives it the list of entered directories,
    but no way to read a disc's directory entry. Since ndmonlib 45896fe, 244B stops with its own name in that case
    and no longer answers "nothing entered".
  - **Options:**
    - (a) (recommended) add one host call (or field) that returns an entered disc's raw directory-entry bytes, and
      the device flags behind A, so that ndmonlib builds the real answer. Cost: a new part of the interface between
      sintranx and ndmonlib.
    - (b) keep 244B stopping by name (ndmonlib BUGS M207). UE stays blocked.
  - **Blocks:** the UE installer, and everything installed through UE.
  - **Evidence:** ndmonlib BUGS M207 and commit 45896fe; new-planc `docs/measurements/nd500-registers-2026-12-23.md`
    section 27.

- **Question 68: should the test files' USER-ENVIRONMENT folder be made the way a real UE install leaves it?
  (core lane, 2026-12-24)**
  - **What it is.** The test files' USER-ENVIRONMENT folder holds both UE C03 and the old Norwegian UE-*-NO-B0x
    programs. It lacks UE's MODE and DATA files (UE-LOAD:MODE, the profiles). A real UE install leaves neither.
  - **Why it fails.** With both versions there, UE's short names are ambiguous, so UE-LOAD fails. Real SINTRAN
    answers AMBIGUOUS FILE NAME in that case.
  - **Options:**
    - (a) (recommended) let the UE installer make the test files right once Question 67 is answered: run
      UE-INSTALL-C on sintranx and keep what it writes, moving the NO-B programs to a backup folder.
    - (b) copy the 8 files from the Swedish lane-2 install and move the NO-B programs out now.
    - (c) leave it as it is.
  - **Blocks:** User Environment, NOTIS-WP and everything logged in through UE, on the test files.
  - **Evidence:** new-planc `docs/measurements/notis-lane-2026-12-23.md` (runs swp4 and swp5).


- **Question 70: what should RT-LOADER's DUMP-SEGFILE-BITMAP print on sintranx? (MON lane low, 2026-12-24)**
  - **What it is.** DUMP-SEGFILE-BITMAP prints which pages of each segment file are in use: the files SINTRAN keeps
    its programs' segments in. On lane 2 it prints files 0, 1 and 2 (10000, 500 and 1000 pages; file 0 nearly all
    in use by SINTRAN's own segments), then `SEGMENT FILE NO.   3 NOT DEFINED`. The NOTIS DS install's batch job
    types it, and on sintranx the job ends there today because the command is not built (ndmonlib BUGS M220,
    sintranx S126).
  - **Why it needs a decision.** The output format is known (lane 2 screens, and the instruction lane's carve of the
    loader). The numbers are not in sintranx: it keeps only its own count of the pages the RT loader has given out
    in file 0. It has no segment-file sizes, no files 1 and 2, and no record of SINTRAN's own segments.
  - **Options:**
    - (a) give the test files a record of the segment files as lane 2 has them: the three sizes, and the pages
      SINTRAN's own segments take, copied once from lane 2's dump. The command then prints what lane 2 prints,
      plus the pages sintranx's RT loader gives out. Cost: new data in the test files that only this command uses,
      and the RT loader's page count (today from page 0, as Ronny decided) would have to start after SINTRAN's
      pages to stay true, which changes the MASS ADDR. numbers sintranx prints elsewhere.
    - (b) (recommended) print sintranx's own state: file 0 with the pages its RT loader has given out, sized to
      them, and files 1 to 3 NOT DEFINED, in lane 2's format. Cost: the numbers differ from lane 2's, because
      sintranx really has no SINTRAN segments in a segment file; nothing new is added to the test files.
    - (c) leave it as it is: the command stops by name and the NOTIS DS batch job ends there.
    - **What lane 2 prints for the DS job's own form, `DUMP-SEGFILE-BITMAP,,,,`** (NOTIS lane, WSL
      `~/notis-lane/l2/nrg3/transcript.txt` lines 65-160): per segment file `SEGMENT FILE NO:  n`, the in-use rows
      (one bit a page, 1 = in use: an octal page number and 8 octal words), then three totals in octal (decimal in
      brackets):

      | File | Pages | Free | Longest free run |
      |---|---|---|---|
      | 0 | 23420 (10000) | 74 (60) | 35 (29) |
      | 1 | 764 (500) | 177 (127) | 177 |
      | 2 | 1750 (1000) | 1750 (1000) | 1750 |

      then `SEGMENT FILE NO.   3 NOT DEFINED`. The loader takes the numbers from its own memory and makes no monitor
      call for it: sizes from each segment file's entry at the loader's start, in-use pages from SINTRAN's segment
      table (the carve, `nd100-instruction-diffs-2026-12-23.md` section 22).
    - **What comes after it (NOTIS lane):** the DS install printed "This system requires 1114 pages on the segment
      files.", and on lane 2 went on to "Segment files OK!". The job writes the dump into
      (SYSTEM)TEMP-FILE-1D:TEMP. That the DS program reads the free-page lines from that file and compares them with
      1114 is NOT VALIDATED (not traced). If it does: (a) prints lane 2's numbers, so DS should say OK; (b) prints
      file 0 with almost nothing free and files 1-3 NOT DEFINED, so DS would most likely say there is not enough
      space and the install would stop there; (c) stops by name, as today. **So option (b) may not unblock DS (NOT
      VALIDATED).** A watch on the reads of TEMP-FILE-1D in the NOTIS lane's lane-2 boot 5 settles it.
  - **Blocks:** the NOTIS DS install's batch job on sintranx, and the NOTIS ID install as well (the NOTIS lane:
    ID's RT-LOADER job types `DUMP-SEGFIL-BITMAP,,,`, lane 2 run nida5, emulator.err line 64694; not re-read by the
    core lane). So the answer has to cover the `,,,` form too, and the printout ID writes to
    (SYSTEM)TEMP-FILE-1D:TEMP. It also blocks NOTIS RG, whose RT-LOADER job types `DUMP-SEG-BIT,,,` (NOTIS lane,
    lane 2 run nrg3, emulator.err line 106880; not re-read by the core lane): three installs in all, DS, ID and RG.
  - **ID's second RT-LOADER job (MON lane low and the NOTIS lane):** `LIST-FREE-SEGMENTS,,` (lane 2
    `~/notis-lane/l2/nida5/emulator.err` line 81930, through its MODE job). ndmonlib does not build it; it stops
    at "RT-LOADER: the command LIST-FREE-SEGMENTS is not built". Its lane-2 output is measured
    (`reentrant-segments-2026-12-04.md` section 2): the free segment numbers in octal, 8 a line. The core lane read
    that section: it lists free entries of the segment table (`32 33 34 132 133 ...`, and 132B-134B are gone once
    segments are loaded there), not free pages of a segment file. sintranx has a segment table (SEGMENTS.JSON), so
    whether this command needs Q70's answer at all is NOT VALIDATED; it may be buildable without it.
  - **Evidence:** lane 2 screens WSL `~/notis-lane/l2/nrg3-rtl-screen.txt` (md5 ac4ff00933ef8707a5780ad87c814d77,
    the NOTIS lane's run l2/nrg3); the carve, new-planc `docs/measurements/nd100-instruction-diffs-2026-12-23.md`
    section 22; ndmonlib `src/support/mon_rt_loader.c` (mon_rt_segfile_first_fit).

- **Question 71: when sintranx stops a program because a part is not built, should it close the program's files?
  (core lane, 2026-12-24)**
  - **What it is.** When a program asks for something sintranx cannot do yet, sintranx stops it and prints
    `[STOP]` with the name of the missing part. Real SINTRAN never ends a program this way, so lane 2 cannot say
    what should happen to the files the program had open. Today they stay open until CLOSE-FILE -1, log-out, or the
    next program on the terminal ending normally (its end closes every file of that level, by the code; not run). On
    every real ending (the program's own end, an ERROR line, ESCAPE in a monitor call) sintranx closes them at once,
    as SINTRAN does.
  - **What it costs today.** A file's last half-filled word is written when the file is closed (the application
    lane's reading; the close code was not read for this). DMAC stops at
    monitor call 133B, so its BRF file is one byte short, 1642 against lane 2's 1643 (the application lane's
    reading) when the next program (here BRF-LINKER) reads it. What a second open of the still-open file does
    was not checked.
  - **Options:**
    - (a) (recommended) close the files at a stop, as at a real ending; the scratch file stays open, as it does then.
      The file then holds everything the program wrote up to the stop. Cost: the output of a stopped program
      looks complete on disc, although the program never finished; the `[STOP]` line is still printed.
    - (b) leave it as it is. Cost: the last byte is missing for any program that reads the file before it is
      closed, and the file is open in the session meanwhile.
  - **Blocks:** nothing urgent. Building 133B makes DMAC run to its own end and fixes its file either way.
  - **Evidence:** sintranx BUGS S127 (the code read: nd100x `nd100_run.c` run_finish, ndmonlib `mon_file_table.c`
    mon_end_program and release_session).

- **Question 72: should a monitor call be able to send an ND-100 program back two words after the call?
  (MON lane high, 2026-12-24)**
  - **What it is.** After a monitor call, SINTRAN can send a program back to different places to tell it how the
    call went. For MON 251B (copy pages of a file), MON lane high read three in SINTRAN's own code (COPAG in
    006-S3FS, L07 carve): right after the call means an error on the target file; one word further on means an
    error on the source file or the end of the file; two words further on means the copy went well (MON lane
    high's reading; not checked by the core lane).
  - **Why it needs a decision.** The connection between ndmonlib (the monitor calls) and nd100x (the ND-100
    machine) can say only "right after the call" or "one word further on" (nd100x `src/ndmon/nd100x_ndmon.c`,
    `if (c.skip == 1) gPC++`, checked). So the "went well" answer cannot be given, and 251B stops by name
    (ndmonlib BUGS M219). Changing what that connection can carry is a change to the shared interface.
  - **Options:**
    - (a) (recommended) let the call say how many words to skip: 0, 1 or 2. A small change in ndmonlib's calling
      header and its generator, and one line in nd100x. sintranx has no copy of that step of its own (checked:
      its only use is `run/mon175.c`, which sets 0). Every call that skips today keeps 1, so nothing else changes.
      Cost: a pin move through nd500x, nd100x and sintranx, with tests in each.
    - (b) keep the connection as it is, and leave 251B stopped by name. Cost: every program that copies file
      pages stops there; the NOTIS ID install calls 251B 19 times (MON lane high's count).
  - **Blocks:** 251B from ND-100 programs, and with it the NOTIS ID install past its page copies on sintranx.
  - **Evidence:** ndmonlib BUGS M219.

- **Question 73: should sintranx be able to tell ndmonlib "the swapping resources are busy"? (MON lane high,
  2026-12-24)**
  - **What it is.** On lane 2, ESCAPE does nothing in PG-BATCH-2-K66 and the other P2-2 programs; on sintranx it
    breaks their loop. MON lane high's reading of SINTRAN's code (ndmonlib BUGS M129, commit 7d63a9d): when MON
    323B (segment set-up) cannot get the swapping resources, the program waits and the same call runs again; the
    second try records ESCAPE as "already off", so it stays off until log-out. The silent lane's write log fits
    this: 201 times the ESCAPE-off bit is set and only 45 times cleared. Not checked by the core lane.
  - **Why it needs a decision.** sintranx has no second program holding those resources, and no way to tell
    ndmonlib they are busy. Giving it one changes the interface between the two.
  - **Options:**
    - (a) (recommended) leave it as it is; P2-2 stays a named difference. Cost: ESCAPE stops these programs on
      sintranx but not on lane 2. Copying the effect would need a second holder of the resources, and what held
      them on lane 2 has not been measured.
    - (b) add a call from sintranx to ndmonlib saying "resources busy" for a 323B call; ndmonlib then waits, runs
      the call again and keeps ESCAPE off. Cost: a change to the interface, and a rule for when sintranx says
      "busy" that nobody has measured yet.
  - **Found 25 Dec (MON lane high, checked against RP-P2-SEGADM.NPL):** the 323B call waits when SINTRAN's
    swapping semaphore CLFIE (042373B) or a swap disc is held by another program's swap transfer (in the lane-2
    case the NUCLEUS name server NKNAME). So option (b) would mean modelling SINTRAN swapping, which sintranx does
    not have; nothing in sintranx would ever raise the "busy" signal otherwise.
  - **Blocks:** nothing but matching lane 2 on the P2-2 rows.
  - **Not part of this question:** that ESCAPE is off for the length of each 323B call (median 58,020
    instructions) belongs to the emulated-time question. MON lane high calls it Question 24; on this page that
    is Question 43 (Question 24 is the answered one about ESCAPE in a 323B loop).
  - **Evidence:** ndmonlib BUGS M129; plan row P2-2.

- **Question 74: the NOTIS DS install's XMSG step (NOTIS lane, 2026-12-25)**
  - **What it is.** Near its end the NOTIS DS install runs `XMSG-COMMAND DEFINE-REMOTE-NAME,,*DSSYSTEM,100`. That
    gives the DS server a name other machines on the network can reach it by (NOTIS lane: lane 2 run ndsv9,
    emulator.err line 88498; not re-read by the core lane).
  - **Options:**
    - (a) (recommended by the NOTIS lane) sintranx stops on that command by name, and the DS install is measured
      up to it. Cost: the install does not finish on sintranx until XMSG has the command.
    - (b) start XMSG work for this one command now. Cost: XMSG work out of its planned order.
  - **To weigh:** Ronny's answer to Question 25 was that XMSG is "super important to get finished early with high
    quality to unblock all systems needing missing functionality"; MON lane 2 is planning and building it.
    Whether DEFINE-REMOTE-NAME is in that plan already was not checked.
  - **Blocks:** the end of the NOTIS DS install.

- **Question 75: should sintranx keep a full segment table, like the real pack's? (MON lane low, 2026-12-25)**
  - **Also blocks (25 Dec):** the NOTIS ID install on m11. Real SINTRAN says "Subsystem BACKUP-SYSTEM exist.", sintranx says it is not found: the test root has no BACKUP-SYSTEM-I entry and no segment 130B. The fix is to copy segment 130B and its entry from the real pack, which is what this question decides.
  - **What it is.** RT-LOADER's LIST-FREE-SEGMENTS prints which segment numbers are free. On lane 2 it printed
    `32 33 34 132 133 134 ...` up to 3261B, the free slots of the real table (MON lane low's lane-2 run, not
    re-run by the core lane). sintranx's SEGMENTS.JSON keeps only the segments a user named, plus one "first
    free" number, not SINTRAN's own segments (for example 32B, S3RTACC), so it cannot print the same list.
  - **Options:**
    - (a) (recommended) read the table once from a real pack image (lane 2's, or Ronny's master pack) into
      SEGMENTS.JSON when the SINTRAN root is made, and keep it up to date as segments are loaded and deleted.
      Then LIST-FREE-SEGMENTS, LOAD-REENTRANT-SEGMENT's choice of number (M64) and DUMP-SEGFILE-BITMAP
      (Question 70) all have real data. Cost: new structure in ndmonlib that sintranx fills, plus a one-off
      reader for the pack's segment table.
    - (b) keep only the named segments. LIST-FREE-SEGMENTS stays stopped by name, and so do the installs below.
    - (c) sintranx makes the numbers up by its own rules. Cheap, but those numbers are not SINTRAN's: unless
      they are measured, this breaks the no-faked-answers rule, and the installs could choose other numbers
      than on lane 2.
  - **Blocks:** the NOTIS ID and RG installs, which run LIST-FREE-SEGMENTS.

- **Question 65: should the test root's users get the same user numbers as on lane 2's pack? (core lane,
  2026-12-23)**
  - **What it is.** Every SINTRAN user has a number (its index in the user list). Some answers give that number,
    so a program run in sintranx answers differently from lane 2 only because the test root numbers its users
    another way.
  - **Seen:**
    - MON 143B gives the user's number in X (CURUS 144111B; the ND-500 lane's live step on lane 2, not re-run by the
      core lane).
    - USER-ENVIRONMENT is number 9 on lane 2 (the lanes' reading, not re-run by the core lane) and 18 (22B) in the
      test root's USERS.JSON (read by the core lane: `user_index` 18; GUEST is 9 there, RONNY 10).
    - The application lane saw GUEST and RONNY in lane 2's slots 11B and 12B, so the users it added there,
      ADA-COMMON and ADA-TEST, got 41B and 42B (its reading, not re-run by the core lane).
  - **Options:**
    - (a) (recommended) give the test root's users lane 2's numbers wherever lane 2 has that user, and move GUEST and
      RONNY to free numbers. Cost: every file owner and USERS.JSON entry of a moved user changes; a backup first,
      md5s before and after on this page.
    - (b) leave the numbers as they are and count those rows as "differs only by user number" when rounds are
      compared.
    - (c) give sintranx a way, per root, to say a user's number.
  - **Blocks:** exact 143B and 274B answers for those users.
- **Question 64: should sintranx have an RT common area, so the RT LOADER's WRITE-SEGMENT 0 can answer? (MON lane
  low, 2026-12-23)**
  - **What it is.** RT common is a block of memory that SINTRAN sets aside when the system is generated, so that
    real-time programs can share data. In the RT LOADER, segment number 0 means this block. sintranx has no such block
    at all: the call that reads and writes it (MON 406B AccessRTCommon) is not built, and loading into segment 0 stops.
  - **What lane 2 does.** `WRITE-SEGMENT 0,,` in the RT LOADER prints three lines (nd-lang command file MWS0,
    2026-12-23): `RTCOMMON LOGICAL ADDRESS AREA ON PIT.1:  164000 177777`, `FIRST PHYSICAL PAGE IN RTCOMMON:  14072`
    and `NUMBER OF PAGES IN RTCOMMON:  6`. The address range and the page count were set when the pack's system was
    generated. The physical page is where that SINTRAN put the block in its own memory, which sintranx does not have.
  - **What it blocks.** The SIBAS install: its batch job runs `RT-LOADER` and then `WRITE-SEGMENT 0,,`, and sintranx
    stops there by name. It also blocks every program that uses MON 406B.
  - **Options.**
    - (a) (recommended) ndmonlib keeps an RT common block the size of the lane-2 generation (6 pages, addresses
      164000B to 177777B on page table 1). WRITE-SEGMENT 0 prints that range and size, and as the physical page a
      number of sintranx's own (the same way the segment file's MASS ADDR. is sintranx's own, question 11). MON 406B
      can then be built on the same block. Cost: a new piece in ndmonlib, and the physical page will not match lane 2.
    - (b) Print the three lane-2 lines word for word, with no block behind them. Cost: the physical page would be an
      answer copied from another machine, and anything that then uses RT common still finds nothing.
    - (c) Leave WRITE-SEGMENT 0 stopped by name. Cost: the SIBAS install stays blocked at that line.

- **Question 62: where should sintranx keep the table of ND-500 standard domains? (MON lane high, 2026-12-23)**
  - **What it is.** DEFINE-STANDARD-DOMAIN in the ND-500 monitor (MON 60B function 127B) puts a name such as ADA
    in a system-wide table, with the domain's file, start address and trap handler address. `ND ADA` (60B 130B)
    then starts the domain from that table.
  - **Where real SINTRAN keeps it (measured).** On disc, inside its segment file (SYSTEM)SEGFIL0:DATA. On the
    lane-2 pack `~/lane2-packs/ada-a00/ADA-A00.IMG` (WSL) the entries for ADA and LINK-LOAD-ADA are at byte
    0x4660F0 (disc page 2252; SEGFIL0 runs from disc page 128 for 10000 pages). The ND-500 lane saw the table
    last over a reboot. Which segment holds it, and what three words in each entry mean, are NOT VALIDATED.
  - **What ndmonlib does now (9b6d685).** sintranx has no SEGFIL0, because it runs no SINTRAN segments. So
    ndmonlib keeps the table in the root, in SINTRANX/STANDARD-DOMAINS.json. Only 127B writes that file, from
    the record the program gives; no root has one yet.
  - **What it blocks.** Nothing today.
  - **Options:**
    - (a) (recommended) Keep the JSON file. Cost: none. A table defined on a real pack is not seen by sintranx
      until DEFINE-STANDARD-DOMAIN runs there, as the Ada installer does.
    - (b) Carve that segment's layout and keep the table the SINTRAN way, inside a segment image. Cost: a carve
      of SINTRAN's segment and its entry words, and a SEGFIL0-like file that sintranx does not have today.

- **Question 61: how should a host file keep the end of its last disc page, which SINTRAN loads past the file's
  byte count? (core lane, 2026-12-23)**
  - **What it is.** SIMDEBUG-O:PROG (SYSTEM, floppy ND-10058O, archive md5 9835fd230b057293aa95307064e70ce3) is
    58378 bytes by its directory entry, but its header asks for Bank 1 words 000000B to 070405B, which is 58380
    bytes: one word more. On the floppy that word is on the file's last page, right after the byte count:
    004401B (read from its 29 pages through index block 50; the pages equal the copied file up to byte 58378).
    The copy in the root was made by the byte count, so the word is lost, and nd100x refuses the program by name.
  - **Measured on lane 2 (lane B, `~/laneB-keep/qlbp`, `qlbpF`, `qlbpE`):** SINTRAN III L loads a :PROG by whole
    pages and does not look at the byte count. A 1-page probe that needs 916 bytes ran the same with the byte
    count set to 900, 700 and 600; with the page zeroed from byte 700 it ran into zeros. Only 1-page files were
    tried there. The ND-500 lane then ran SIMDEBUG-O itself on lane 2 (a fresh copy of the floppy on
    FLOPPY-DISC-1, `(ND-10058O:SYSTEM)SIMDEBUG-O`; `~/n500-lane/sim0`, dump `~/n500-lane/sim-dump-p.bin`): it starts
    and answers its empty command line, and at its first MON 34 words 070400B to 070405B hold 014476 000261 055046
    046015 131005 004401, so the word past the byte count was loaded from the last page of a 29-page file. Whether
    SINTRAN reads only as far as the header asks or every page is NOT VALIDATED (the words after 070405B are 0).
  - **Why it is not plain.** A host file in the root ends at the byte count; its side file (`.xat`) keeps only
    that count. So the page tail past the count has nowhere to live, and the loader must not make the word up.
  - **What it blocks.** SIMDEBUG-O and any other file copied off a disc whose program reaches past its byte count
    (FMAC-1920C:PROG lacks 1 byte the same way, nd100x 756fc91).
  - **Options:**
    - (a) (recommended) The host file holds whole pages (as on the disc) and the `.xat` keeps the byte count.
      Programs then load as on SINTRAN; reads by bytes stop at the count. Cost: a change in ndmonlib's file layer
      (every read and the end of file use the `.xat` count, not the host file length), and the root's copied
      files are made again from their discs.
    - (b) Keep host files as they are and add the missing words only to the files that need them, from the disc.
      Cost: those files then are longer than their byte count with nothing saying so, and every byte read past
      the count sees words SINTRAN would not show.
    - (c) Leave it: such programs stay refused by name. Cost: SIMDEBUG-O and FMAC-1920C do not run.

- **Question 60: how should sintranx answer the ND-500 calls that load the control store (60B 37B) and start the
  swapper (60B 54B)? (core lane, 2026-12-23; the ND-500 lane's `nd500-registers-2026-12-23.md` section 14)**
  - **Answered by Ronny, 2026-12-23: high-level emulation, option (a).** 37B and 54B behave as if the microcode
    had been loaded and the swapper started. MON lane low builds it in ndmonlib; its commit goes into the next pin
    batch, and the 60B hook is then run end to end against the lane-2 FORTRAN-500 reference.
  - **What it is.** ND FORTRAN-500-K02 stops at its third 60B call on sintranx. On SINTRAN III, 37B loads the
    ND-500's control store (its microcode): SINTRAN's routine CSLOA reads a named file into it. 54B starts the
    swapper (routine RUNSW), the ND-500 process that places domains in memory. SINTRAN remembers "control store
    loaded" and "swapper placed", and later calls check them (they give errors 2032B and 2066B without).
  - **Why it is not plain.** nd500x keeps a control-store buffer but runs no microcode: it carries out ND-500
    instructions directly. sintranx runs no swapper: by ndmonlib's design the host program places domains itself
    (the place, run and poll steps of the 60B hook).
  - **What it blocks.** Every ND-500 compiler that starts through `ND name`: FORTRAN-500, COBOL-85, PLANC-500 and
    Ada. 
  - **Options:**
    - (a) (recommended) 37B reads the named file into nd500x's control-store buffer and sets SINTRAN's "loaded"
      state. 54B sets the "swapper placed" state, and the host's own placing does the swapper's job. Both answer
      as lane 2 measured. With the 60B hook this lets every ND-500 compiler run. Cost: no real swapper runs, so
      anything that depends on the swapper's own work beyond placing is not there.
    - (b) Run the real swapper (SWAPPER-K01) as ND-500 code in sintranx. The real mechanism. Cost: a large new
      piece of structure in sintranx.
    - (c) Leave both stopping by name. Cost: the ND-500 compilers stay unusable on sintranx.

- **Comparison rule: the ESCAPE break address inside a computing loop is timing (core lane, 2026-12-23).** When
  ESCAPE stops a program that is computing in a loop and makes no monitor call, the "USER BREAK AT" address can be
  any word of the loop, on lane 2 and on sintranx alike. Such a difference counts as timing, not as a difference
  between the two sides. Evidence: the NOTIS lane's probe ELP3 (`~/notis-lane/probe/ELP3.MAC`, a three-word loop at
  2B-4B). On lane 2 it broke at 3B, 3B, 4B and 2B after 10, 5, 7 and 13 s (`~/notis-lane/elp`, `elp5`, `elp7`,
  `elp13`; checked by the core lane). On sintranx 64fc3cf it broke at 4B, 4B, 4B and 3B after 2, 5, 7 and 13 s
  (`~/notis-lane/elp-sx`, checked by the core lane; an earlier sintranx run kept no transcript and is not counted).
  So sintranx too stops at different words of the loop from run to run. This settles DS-SEG1's 21B against 23B (two words
  of one loop). It does NOT settle ndmonlib BUGS M129, which is about loops of 323B calls, where SINTRAN keeps
  ESCAPE off during each call; that entry stays open.

- **Comparison rule: compare a row on the same kind of terminal on both sides (core lane, 2026-12-23).** Some
  programs take a different path on the console (SINTRAN terminal 1) than on any other terminal. The instruction
  lane showed it on lane 2: UE-FUNC-NO-B01 run from terminal 39 makes 263B after 143B, as sintranx does, and run
  from terminal 1 does not. The rounds run each row on an ordinary terminal (45B or 61B), so a lane-2 reference
  taken on the console is a set-up mismatch. So: lane-2 reference runs for a row are taken from a terminal other
  than 1, or the sintranx row is run on its Console window. UE-FUNC-NO-B01 is **the same on matching terminals**:
  run on sintranx's Console (terminal 1, logged in) it gives `USER BREAK AT 2176B` as lane 2 does on terminal 1
  (instruction lane, `nd100-instruction-diffs-2026-12-23.md`, the end of section 5; that run is the lane's, not
  repeated by the core lane). UE-FUNC-C03 is **the same on matching terminal and user**: run on sintranx's
  Console as SYSTEM, as lane 2 was, it makes no 263B, goes through the same 25-round wait loop, prints the same
  "User Environment has NOT started" and makes the same calls from the same addresses to the end (instruction
  lane, `nd100-instruction-diffs-2026-12-23.md` section 7; that run is the lane's). The "4 calls to 104B per round
  against 2" is how sintranx's MON log writes a wait (each HOLD is logged when it starts to wait and again when it is
  entered after it): both make two HOLDs per round, (1,1) and (5,2). These wait the same by each machine's clock: 1
  and 250 basic units on both (MON lane high, probe M2HW, 2026-12-23). So the slower rounds on sintranx are not
  HOLD. GUESS, NOT VALIDATED: they come from the round's nine XMSG 200B calls; parked with XMSG.
- **The sintranx Console at start shows `BATCH NUMBER =      1` and takes no typing.** That is not a fault. The test
  root's `SINTRANX/initial-commands.txt` holds `BATCH` and `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC
  SYSTEM-OUTPUT-1` (checked); sintranx runs them as SYSTEM at start and their text goes to the console, and BATCH
  prints that line (ndmonlib `mon_command_line.c` line 4370, checked). The window takes typing only after "Log in
  on console" (client call `console_log_in`; instruction lane).

### Round set-up: the terminal type at start (core lane, 2026-12-23)

- **What changed.** BEREGNING, OR-MAIN-EN-C00 and IR-MAIN-SW-G03 got the type-93 screen set-up at start in the
  application lane's round 56, where round 49 showed the terminal-type list. Not the pins and not the start
  script: the test root got a file `DEVICES.JSON` on 2026-12-22 at 17:57 (`{"terminal_type": 93}`, its comment
  says "Made by make run for a fresh root"). ndmonlib gives every terminal that start type (ndmonlib 4c67588,
  `mon_device_records.c`; no file: 0). The root copies of rounds 49 and 50 have no `DEVICES.JSON`; rounds 52 to 55
  have it. Who ran `make run` on the test root was not found.
- **Lane 2, measured** (fresh pack, SYSTEM on terminal 1, WSL `~/core-tt-l2/transcript.txt`):
  `GET-TERMINAL-TYPE 1`, `36` and `37` all give `TERMINAL TYPE: 0`.
- **From round 56 on**, the core lane's round script takes `DEVICES.JSON` out of the round's copy of the root, so
  every terminal starts at type 0, as on lane 2. The test root itself keeps the file until question 54 is answered.
- **Rounds 52 to 55 ran every row with type 93.** The rows it can matter for are those that read or set the type.
  In round 54's MON logs these call 16B (GetTerminalType) or 17B (SetTerminalType): BACKUP-H06, BACKUP-SYS-I05,
  BM-FILERE-B02, CONVERT-DOM-A03, DRAW-PDRIVER-B04, DS-SERVICE-D04, DS-SUPPORT-D04, ERFAR-S, FILE-MAN-NO-C00,
  IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02, IR-MAIN-SW-G03, LOAD-BINARY, NCALC-S1-SW-D03, NOTIS-BG-SW-B02,
  OEA-AREAS-A00, OEB-BCKUP-A00, OEC-MAIN-A00, OES-MAIN-A00, OEV-VERIF-A00, P-BACKUP-25I, SNA-3270-SW-C032,
  STAR-TREK, STOP-OSEBERG, TPE-MON-100-B00, UE-FUNC-NO-B01, UE-LOGIN-C03, UE-LOGIN-NO-B00, UE-MEMAIN-C03,
  UE-PMAN-NO-B00, UE-RUN-C03, UE-RUN-NO-B02, UTBILDNING, XIN0001U-A00 (35 rows). Rounds 52, 53 and 55 were not
  searched; that they are the same rows is NOT VALIDATED. OR-MAIN-EN-C00's round-54 log has no 16B or 17B, and
  BEREGNING has no round-54 log; how those two read the type was not found.

## Files and segments a real disc has and the test root lacks (MON lane 2, 2026-12-17)

Details, and what each row did on a copy of the root: `test-content-lane2-2026-12-17.md`.

| Item | Source | How installed | Rows it unblocks | On the copy |
|---|---|---|---|---|
| NDR0B-NDR3B | `(NOTIS)DUMP-DRAW-B-100:MODE`, in the root | MODE it as SYSTEM (RT-LOADER, DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT) | DRAW0-B04 | made; the row starts |
| PREN0C-3C, BGEN0C-2C | `(NOTIS)BG-100-DUMP-C:MODE`, in the root | the same | BG-UI0-EN-C04, BG-PR0-EN-C04 | made; both start |
| WPCMDN and the WP segments | `(NOTIS)WP-100-DUMP-N:MODE`, in the root | the same | WP-PRINT-N09, WP-MAIN-N09 | made; WP-PRINT starts, WP-MAIN then wants USER-ENVIRONMENT |
| BA1D and the DS segments | `(NOTIS)DS-LOAD-SW-D04:MODE`, in the root | the same | DS-BACKUP-SW-D04, NOTIS-DS-SW-D04 | runs to its end with ndmonlib 6437d8a (SET-PAGE-TABLE 2 built); DS-BACKUP then prints `041102B: Unknown name (of server or system)`: the DS servers DSDS and DSBS are not started (RT of a program with a segment two is not built, and the RT loader's state is not kept between starts; M158) |
| IRDBSWG and the IR segments | `(NOTIS)IR-100-DUMP-G:MODE`, in the root | the same | IR-MAIN-SW-G03 | made; the row starts |
| NC2SWD | `(NOTIS)NCALC-DMP-SW-D03:MODE`, in the root | the same | NCALC-S1-SW-D03 | made; the row starts |
| OREDITO and the OR segments | the installer `(SYSTEM)210636C00-IN-EN:PROG` (archive floppy 210636C00-EN-1D) writes `OR-DUMP-EN-C00:MODE` and runs it; the OR programs are in the root | the installer needs ENTER-DIRECTORY of a floppy (not in sintranx); its load file was written from the installer's own lines and run as SYSTEM | OR-MAIN-EN-C00 | made; the row starts |
| UEMUNO and the UE segments | `(SYSTEM)UE-LOAD-NO:MODE` on archive floppy S12 | MODE it as SYSTEM | UE-MEMAIN-NO-B01 | still stops: `@unfix` is not built and `new-segment ueseg` (a segment name in small letters) behaves oddly on lane 2 (M158). Not installed |
| `(SYSTEM)SINTRAN:DATA` | the lane-2 pack, contiguous, 63 pages (L version) | copied page for page, `.xat` contiguous 63 | MULTI-FUNCTION | runs and ends; two printed lines differ from lane 2. The MON answers are the same; lane 2's machine has the 32-bit floating point unit and sintranx's the 48-bit one; that this is the cause is not validated (ndmonlib BUGS M159) |
| user ND-OPERATIONS | already in the root | - | none in sintranx | - |

**Installed into the owner's root `~/sintranx-test/root` (2026-12-17).** No sintranx ran from `~/sintranx-test`
(the two running took their roots from `~/ts17-work`). Backup first: `~/sintranx-test/root-backup-20261217.tar`
(1128 entries, the same as the root). `SINTRANX/settings/XMSG.json` has no link. Put in:

- `SYSTEM/OR-DUMP-EN-C00.MODE` (the installer's lines, even parity, CR line ends, 1135 bytes) and
  `SYSTEM/SINTRAN.DATA` with its `.xat` (the lane-2 pack's 63 pages, 129024 bytes).
- Run as SYSTEM, in one sintranx start (sintranx e70f287 built against ndmonlib 6437d8a): `MODE (NOTIS)` with
  DUMP-DRAW-B-100, BG-100-DUMP-C, DS-LOAD-SW-D04, WP-100-DUMP-N, IR-100-DUMP-G and NCALC-DMP-SW-D03, then
  `MODE OR-DUMP-EN-C00:MODE`. None aborted. LIST-REENTRANT then has NOTIS-DRAW-B, NOTIS-BG, BG-PROD-EN-C,
  BG-RAST-C, NOTIS-DS, DS-BACKUP, WP-PRINT, NOTIS-WP, NOTIS-TF, NOTIS-IR-SW-G, IR-SERVICE-SW-G, IR-UPDATE-SW-G,
  IR-SPADOK-SW-G, NOTIS-CALC-SW-D03, AD-PRODUCTION and ORDER.
- Not put in: UE-LOAD-NO (still stops, M158). The RT programs DSDS and DSBS that DS-LOAD-SW-D04 declares are
  gone in the next sintranx start (M158).

## State when the overnight run was stopped (2026-12-14, owner's order)

All lanes were stopped mid-round on the owner's order to save cost. What is where:

| Repository | Pushed head | CI | Left uncommitted in the working tree |
|---|---|---|---|
| ndmonlib | 48cbf92 | **red**: YAML copies, MON book and Documentation site failed on 48cbf92 (cause not read) | 323B handler, 347B YAML, status files, test_command_line.c (stopped lanes' half-done work) |
| nd500x | 37ef91f (ndmonlib e6b0743) | green | docs/CURRENT-PLAN.md (not ours) |
| nd100x | 4a0d1a4 (nd500x 37ef91f, ndmonlib e6b0743) | green | nd100x.ini, nd500x submodule work tree |
| sintranx | a41523f (ndmonlib e6b0743, nd100x 4a0d1a4) | docs green, build still running when stopped | shell.c and test_run.c: lane B's half-built "MODE job runs after the program ends"; about 140 old untracked files |

- **The owner's test build is unchanged:** `~/sintranx-test/start.sh` runs `build-20261214-r15b` (sintranx 5f24513).
  It was not moved to a41523f: that build is not tested against the 253 rows yet.
- **Pushed in ndmonlib after e6b0743, not yet in sintranx:** 45074c9 (232B looks up another user's file for
  every user), 29ee931 and 01be6b6 (DELETE-USERS-FILES by type), b0d1b42 (an XROUT answer wakes a port armed with
  XFWAK), 48cbf92 (TERMINAL-STATUS through 70B, own row).
- **Round 16's full run** finished (counts below). Its stop lists did not all reach the current lanes.

What each stopped lane was doing, for the next start:

| Lane | Open at the stop |
|---|---|
| Test system | send round 16's stop lists; run the 253 rows on sintranx a41523f, then repoint start.sh |
| Core | WP-PRINT protect violation at P=164000B (sintranx 35d3e6d on); WP-MAIN-N09's empty segment name; DS-LOAD-SW-D04 `SET-PAGE-TABLE 2`; MON 60B for five programs (later) |
| MON lane 1 (below 200B) | probe MPEB run was killed; ID-TSSERVER-B03's MON 2B error 123B |
| MON lane 2 (200B up) | SSY-SERVER-A05's 267B wait; the routed letter that wakes no XFWAK port; IDB-XREF |
| Lane B (70B) | commit the sintranx shell side of MODE (uncommitted above); APPEND-SPOOLING-FILE |
| Lane C | the 22 rows where lane 2 holds ESCAPE (323B loop check); F32-MAC-1628C and DMAC-1915E |
| XMSG | COS-COSP-VSX-E02 ILLEGAL MONITOR CALL 142 and NFS-FSTAD-A00 against lane 2; VISI-SERVER-A05's XSCRS form |

Also for the owner: three files written by mistake under a Windows folder named `wsl.localhost` on drive C (core round 36);
an uncommitted 4933-line deletion in `docs/plan-sintran-commands.md` from another session.

## Phase 2 sweep, lane B (2026-12-19)

Every program in SYSTEM of a private copy of the owner's test root (166 :PROG, :BPUN and :DOM), XMSG link removed,
sintranx's own `src/tests/test_console_sweep.py` (programs part, 6 jobs, each run on its own port), build
`~/m2-sxpin/sintranx` (sintranx 6e21846: nd100x 3550f42, ndmonlib 805f7c1). Each program is typed at `@` and left
with ESCAPE, EXIT, ctrl-C or QUIT when it waits. Not the 253-row runner of the rounds below, so the counts do not
compare row for row.

| Result | Programs |
|---|---|
| ended by itself, no error text | 24 |
| waits for input (left by the sweep; not a stop) | 81 |
| ended with an error text of its own or of SINTRAN | 21 |
| no output in 20 s | 24 |
| stopped | 15 (6 of them SINTRAN's own ERROR 24, measured on lane 2) |
| loader text instead of a start | 1 (RONNY:BPUN, END OF FILE) |

**Stops, ranked** (most hit first; ERROR 24 left out as SINTRAN's own answer):

| # | Call | Case | Programs |
|---|---|---|---|
| 1 | 70B | CallCommand of a command not built here: RELEASE-DIRECTORY without one directory name (not measured); TERMINAL-STATUS with another terminal or batch process in the list | UE-INST-C07, INSTALL-FH-C01 |
| 2 | 245B | GetNameEntry name index 23B not measured | INST-BASY-I05 |
| 3 | 321B | UEAdministrator function 7 after a program that ended neither by 0B, 65B nor a user break (2026-12-22: a 317B chain now keeps the last error, measured by M2BK; ndmonlib 56be30e; rerun to see which end is left) | ADA-INST-DD-A00 |
| 4 | loader | "Cannot open the program file: the file is empty, or the host gave no size" | INSTALL-DS-D |
| 5 | loader | AIM:PROG: Bank1 needs words to 025260B, the file ends at 011400B (6065 words short) | AIM |
| 6 | - | DEBUGGER: ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS (not compared with lane 2) | DEBUGGER |
| 7 | - | TEST-REAL:DOM needs `(SYSTEM)FORTRAN-LIB-K02:SEG` | TEST-REAL:DOM |

Taken off 2026-12-24 (core lane, checked in ndmonlib's history): SERVER-ADM's 122B, built in ndmonlib e09aebf
(SERVER-ADM's part and wait flag as lane 2 gave them); it is in every pin since. The sweep's count of 15 stopped
programs above is the measurement of that day and is left as it was; not run again since.

**Ended with an error text** (each still to be compared with lane 2 before it counts as right or wrong): `DIRECTORY
NOT ENTERED` from a callfile of `(211229:f)`, `(211224:f)`, `(210319:f)` (IN-CONV-XX-A03, IN-LINK-XX-B01,
IN-NLL-XX-H02); `NO SUCH USER NAME IN MAIN DIRECTORY` after `BAK02:` (NFS-PLACE-FS/PC/PM-A00); `NO SUCH SEGMENT
NAME` (PG-MAIN-NO-K66, PG-BATCH-1-K66, SIMPLE-MAIN, TLX-RP0-B00); `NO SUCH FILE NAME` (ACC-S-32-203900A,
ACC-S-48-203899B, MELD-LINKER, NORA-LINKER, DATABASE-GENERAT); `NO ROUTINEERROR HANDLER, ERRETURN=000056B`
(AD-PROD-C00, OR-MAIN-C00, FILE-PATCHER); `NOT OPEN FOR SEQUENTIAL WRITE` (CPU-TYPE); DBSERV input port (IDB-XREF);
`Illegal execution mode` (P-BACKUP-SERV-I).

**No output in 20 s** (24): GREP, OR-JULIE-C00, PG-EDITOR-K66, TELEFIX-A-RECE-C, CC-COM-100, FMAC-1920C,
OR-ADUTILITY-C00, PG-JULIE-K66, TELEFIX-A-TRAN-C, FONTLOAD, OR-COMMAND-C00, PLANC-100-B-I01, INST-BG-500-C02,
INSTALL-TLX-B01, OR-DISPLAY-C00, OR-UTILITY-C00, PG-PAGINATE-K66, OR-EDITOR-C00, PG-BATCH-2-K66, PG-UTILITY-K66,
OR-INVEDIT-C00, PG-BATCH-3-K66, TCCOM, TLX-RP1-B00.

### The 45 on lane 2 (2026-12-20)

The 21 error-text rows and the 24 silent rows run on lane 2 (real SINTRAN III on nd100x, a private copy of the
lane-2 pack, SYSTEM, each :PROG put from the test root; only the program file, so a data or segment file the test
root has and the pack lacks counts against lane 2 and the other way round): typed at `@`, 25 s, then ESCAPE
(`tools/image/lane2-commands/LANEB-P2-45.cmds`). After OR-JULIE-C00 took no ESCAPE the rest of that run typed into it, so
the 23 silent rows from OR-JULIE-C00 on were run again each on its own boot (the same two lines). sintranx side: the
sweep again on build 9bfe130 (a private copy of `~/m2-sxpin/sintranx`), and seven rows run alone with the
monitor-call log on. The sweep leaves a program with ESCAPE first, then EXIT, ctrl-C, QUIT, then closes the terminal
(`src/tests/test_console_sweep.py:171`), so "closed" means ESCAPE got no answer.

**Same as SINTRAN (25):** AD-PROD-C00, OR-MAIN-C00 (NO ROUTINEERROR HANDLER, ERRETURN=000056B); MELD-LINKER,
NORA-LINKER, DATABASE-GENERAT (PICASSO-DABAS:DATA, NO SUCH FILE NAME); PG-MAIN-NO-K66, PG-BATCH-1-K66, SIMPLE-MAIN,
TLX-RP0-B00 (NO SUCH SEGMENT NAME); IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02 (callfile `(2112xx:f)`, DIRECTORY
NOT ENTERED); P-BACKUP-SERV-I (DMA-SERVER Illegal execution mode); silent in both, ESCAPE answered with USER BREAK
in both: INST-BG-500-C02, INSTALL-TLX-B01; silent in both, ESCAPE not answered in both: OR-ADUTILITY-C00,
OR-COMMAND-C00, OR-DISPLAY-C00, OR-EDITOR-C00, OR-JULIE-C00, OR-UTILITY-C00, PG-PAGINATE-K66, PLANC-100-B-I01,
TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C (these two print three ACK bytes, 006, in both: 2B OutByte A=6 in the log; 71B
DisableEscape).

**Differs (20), ranked as new Phase 2 items.** Rechecked 2026-12-24 by the silent lane on `~/m2-sxpin` (sintranx
fd2d585), `docs/measurements/silent-rows-2026-12-23.md` commit 99106cd5f; raw bytes in WSL `~/silent-lane/p2/`.
Of the 16 programs: 4 are now the same as SINTRAN (P2-4's ACC-S-32-203900A, ACC-S-48-203899B and CPU-TYPE; P2-6
TCCOM), so those rows are gone; 7 changed but still differ; P2-2's 5 still depend on timing. TLX-RP1-B00's ESCAPE
echo is now the same. P2-5 (IDB-XREF) and P2-7 (FILE-PATCHER) were measured again on lane 2 after the WSL
restart (commit 1ecea4a6d) and now match sintranx: IDB-XREF writes no number on lane 2 either; FILE-PATCHER asked
the terminal type only because lane 2's terminal had none (with type 93, as DEVICES.JSON gives, it does not ask).
Those rows are gone. P2-1 (GREP and FONTLOAD, one CR LF too many after USER BREAK in a line read) is fixed in
ndmonlib as BUGS M211 ("fixed 2026-12-24", checked in ndmonlib's BUGS.md), pinned from ndmonlib 9e1b385 on; its row
stays, marked, until a round shows the fix, and is then taken off. Differs now open: P2-2 and P2-3 (8 programs).

| # | Programs | sintranx | lane 2 | Points at |
|---|---|---|---|---|
| P2-1 (fixed, M211) | GREP, FONTLOAD (2) | ESCAPE in a line read: `\r\nUSER BREAK AT    2176B\r\n\r\n@` | `\r\nUSER BREAK AT    2176B\r\n@` (raw session.log, WSL `~/silent-lane/pg1/run`) | one extra CR LF. sintranx adds its program-end CR LF unless ndmonlib marks the end text as written (`end_tail_written`); ndmonlib's USER BREAK path does not mark it. With MON lane low. CC-COM-100's break (1B) has no extra line |
| P2-2 | OR-INVEDIT-C00, PG-BATCH-2-K66, PG-BATCH-3-K66, PG-JULIE-K66, PG-UTILITY-K66 (5) | the programs run a loop of 34B, 33B, 27B, 323B; ESCAPE during it breaks the loop in 9 of 15 runs | the same loop; ESCAPE reaches SINTRAN but is taken as a plain byte, because the terminal's escape-off bit (5IESC) is set | measured on lane 2 (silent lane, physical write watch, WSL `~/silent-lane/p22l2/r.PG-BATCH-2-K66.pt2/dap.txt`): SINTRAN's 323B code sets the bit (P=071077B, level 1) and common code clears it (P=004532B, called from 071055B). sintranx keeps escape off only for the instant of the call. With MON lane high as ndmonlib BUGS M129 (how long 323B holds escape off). NOT measured: how long it stays off per call |
| P2-3 | NFS-PLACE-PC-A00, -PM-A00, -FS-A00 (3) | one extra empty line | as measured in p2-3-to-p2-7-lane2-2026-12-20.md | with MON lane low. Read 2026-12-24 (MON lane low, sintranx call log WSL `~/silent-lane/p2/NFS-PLACE-PC-A00-20261224-155320-T1-1.LOG`): the `BAK02:` line is gone (27B U18 written, M43); the program's own 2B bytes to terminal 1 are `\r\n\r\nNO SUCH USER NAME IN MAIN DIRECTORY\r\n`, the same as lane 2. The extra CR LF comes before them, from ndmonlib's 60B function 15B (call #2), which prints CR LF at the first 15B since the start (mon_60B_N500M.c, measured with MRVA, MRVC, MRVD). On lane 2's run (WSL `~/insn-lane/pn/S3/session.log`, a fresh boot, NFS-PLACE-PC-A00 the first program typed) no such CR LF came. Why not is NOT VALIDATED: the boot's batch job may have started the ND-500 first, or that CR LF has another cause. FRES5 (5P-P2-MON60.NPL 035152B) prints nothing itself, so the line comes from the ND-500 monitor. Needs a lane-2 run: MON lane low's boot list |

## Round 37 (core lane): all 253 rows on `~/m2-sxpin` after the user entries (2026-12-21)

Build `~/m2-sxpin`, sintranx 8e09fb9 (ndmonlib 32e70aa, nd100x 2b37564, nd500x 790cec7; checked out in the
sintranx checkout's submodules at those commits), Release, built 12:12. Same 253 rows, runner and counting rule
as round 26 (its scripts copied to `~/ts37-work/scripts`, `sum37.py` = `sum26.py` with the folder and file
names changed). Ports 5897 and 5898 (checked free; `pgrep -x sintranx` showed none). Root: a copy of the owner's
root taken 12:11:59 (1161 files, 110 570 694 bytes), after item 9 filled all 31 users. Run 12:12 to 12:51
Results: `~/ts37-work/res-r37-1.json` and `res-r37-2.json`. Round 26's result files still exist
(`~/ts26-work`), so this time the rows were compared one by one. Running `sum26.py` again on round 26's files gives
its table exactly.

| Phase | rows | starts (round 26 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 24 / 26 | 1 / 1 | 10 / 10 | 2 / 0 | 14 / 14 |
| 2 compilers | 16 | 9 / 9 | 0 / 0 | 3 / 3 | 0 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 58 / 61 | 20 / 22 | 49 / 51 | 9 / 2 | 2 / 2 |
| all | 253 | 115 / 120 | 21 / 23 | 84 / 86 | 11 / 2 | 22 / 22 |

The 11 rows that changed (round 26 -> round 37, read from the two result sets):

| Row | Phase | Was | Now | Read from the new text |
|---|---|---|---|---|
| ERFAR-S, TO-B06 | 5 | part not built (44B, UTILITY's entry) | starts | the UTILITY entry of round 27 |
| FTPRT-D02, PO-PWRFAIL-D02 | 1 | part not built (65B) | starts | |
| INST-BASY-I05 | 5 | part not built (245B) | starts | |
| UE-INST-C07 | 5 | part not built (70B RELEASE-DIRECTORY) | starts | |
| ACC-S-32-203900A, ACC-S-48-203899B | 5 | part not built (65B on terminal n) | stops on a file | `NO SUCH FILE NAME`, `@`: the first line lane 2 prints too (P2-4) |
| UE-FUNC-NO-B01, UE-PMAN-NO-B00 | 5 | part not built (65B on terminal n) | prints nothing | |
| SSY-SERVER-A05 | 5 | starts | part not built | `SPRINT server error: 73 (octal)` twice, then `[STOP] RenameFile (232B) '(ND-OPERATIONS)SSY-SYSF-A04:DATA' to 'SSY-SYSF-A05:DATA': the answer 73B (the rename) was not measured for 232B`. In round 26 it printed `SPRINT server error: 56 (octal)` and went on |

NOT VALIDATED: that SSY-SERVER-A05 now gets further because ND-OPERATIONS has a user entry (item 9). Nothing
was run to show it. The 232B answer 73B still has to be measured on lane 2.

Stops left, ranked (round 37): `NO SUCH FILE NAME` 13 (PICDISP-01/02/03/05/06/07/08/09/11/12/22, ACC-S-32, ACC-S-48);
`ERROR 24` / `PRIVILEGED INSTRUCTION` 12 (the same 12 as round 26); `ERROR 00` / `ILLEGAL MONITOR CALL` 5 (the same 5);
`SINTRAN file-error when calling file!` 3; `Error when opening the data base file` 3; `FREE SEGMENT NOT FOUND` 2;
`ERROR 14` 2; one each: DATABASE-GENERAT, DMAC-1915E, IDB-SIMULATOR, PED-ENG-J, PICASSO-LINKER, INSTALL-FH-C01
(70B TERMINAL-STATUS with another terminal in the list), SSY-SERVER-A05 (232B, above).

## Round 43 (MON lane 2): round 41's stops ranked (2026-12-22)

Every `return stopped:` in round 41's call logs (`~/ts41-work/mon-logs/*/*-20261221-*.LOG`, 236 logs; the 341 older
logs in the same folders were left out), XMSG 200B left out, counted by call and reason:

| # | count | call | stop | programs | what it needs |
|---|---|---|---|---|---|
| - | 32 | 1B, 104B, 503B | User break (ESCAPE) | ACCOUNTS-2183A, BACKGAMMON, FINGER and others | nothing: the runner's own ESCAPE |
| 1 | 1 | 327B | function 1B on 73B is not built | SSY-SERVER-A05 | a lane-2 run (below) |
| 2 | 1 | 70B | TERMINAL-STATUS with another terminal running a program | INSTALL-FH-C01 | a lane-2 run (below); stays stopped by name: telling a running program from one in another wait is question 30 for Ronny (MON lane low, round 47b, 2026-12-22) |

So round 41 has two ndmonlib stops, one program each. Neither can be built from the lane-2 data there is:

- **327B.** The 73B is not a file number. User ND-OPERATIONS has no pages in the test root (`ndfs.pages_reserved` 0),
  so 237B, 50B, 274B and 220B all give 073B, as SINTRAN does for such a user (round 40, GDEFD). The program keeps
  the 073B in its file-number word and hands it to 327B. Lane B ran the program on lane 2 with ND-OPERATIONS given
  3000 pages (ue-installer-commands-lane2-2026-12-21.md): there the open gave file 101B, and 327B function 1 took the
  skip return with A unchanged, which ndmonlib already does. MFFSC (S3FS 111563B) runs functions 1, 2 and 3 through
  the same code first (LOGPH 010376B). Reading the BSKP at 111652B as a test of bit 14 of the datafield's word 3 was
  wrong: lane 2 had that bit set and still took the skip. Needed: 327B function 1 with A = 73B on lane 2, and the
  whole program with ND-OPERATIONS at 0 pages, as the test root has it.
- **TERMINAL-STATUS.** ndmonlib d19e92b built the row for another terminal whose program waits for its terminal's
  input (USER). TERMS picks the mode from the RT description's words 13B and 0 and the terminal's word 22B (S3CP
  115100B-115117B). A program in any other state was not measured.

The rest of round 41's ends are not stops in ndmonlib. 12 PRIVILEGED INSTRUCTION ends, mostly BPUN files started as
background programs; 5 ILLEGAL MONITOR CALL ends after 142B, 125B or 105B from a background program, each measured on lane 2 (probes MONWG/MONOU, MFRA, RTSA, MSR1)
; 2 OUTSIDE SEGMENT BOUNDS (DEBUGGER, after 205B); and the programs' own messages (22 "What is
your terminal type?", 16 END OF FILE, 14 NO SUCH FILE NAME).

### Round 43 (MON lane 2): the other endings checked against lane 2

Each row's ending in round 41, against lane-2 results already on these pages.

**"What is your terminal type?" (22 rows): one cause, the same as lane 2.** The test root has no `DEVICES.JSON`, so
16B GetTerminalType answers 0 on every terminal (21 ND-100 logs, and CONVERT-DOM-A03's ND-500 log, all read: 263B
then 16B, A 0). STAR-TREK sets its own type with 17B first. Lane 2's console is type 0 too, and there the same
programs print the same list and question: NOTIS-IR-SW-G byte for byte (lane-c-round9-2026-12-14.md section 2),
PED-ENG-J (lane-c-round8 section 1), UE-RUN-C03 (monb6-2026-12-14.md, MB63), OEB-FIRE1 as FILE-RESTORE-A
(reentrant-subsystem-start-2026-12-09.md). With `DEVICES.JSON` type 93 they go on (lane-c round 8). Not measured:
the type of a lane-2 terminal other than the console (the rows run on terminals 37 to 53); asked of lane B.

**END OF FILE (16 rows).** 14 are the same as lane 2: TCP-SER-B0..B3-D02, ENCOSE0-DUMP, ENCOS-SER-B0..B3-B01 (S98:
their preambles have no start), DMAC-1915G, and CONFIGURATIO-C08, INSTRUCTION-B, MEMTOF-2326A, RONNY
(bpun-short-block-2026-12-14.md). FS:BPUN and XDA0002:BPUN were never run on lane 2: asked of lane B.

**NO SUCH FILE NAME (14 rows).** Each is a 50B open that gives 56B. PICDISP-07 is the same on lane 2 (round 31);
ACC-S-32-203900A the same (P2-4); the TAG-NAMES files of the other PICDISPs are on no disc image or only in user
RT's folder (round 27, stop 2), so 56B is right for the test root. Not on lane 2: ACC-S-48-203899B and
DATABASE-GENERAT (PICASSO-DABAS:DATA): asked of lane B.

**PRIVILEGED INSTRUCTION (12 rows).** 10 are the same on lane 2 at the same address: ACCOUN-SERV-PROG
(214b-205b-lane2-2026-12-17.md), FILE-MAN-EN-C00, F32-MAC-1628C, COS-TADADM, FLOPP-TO-WIN-E00, FLOPPY-MON-H01,
WINCH-TO-FLO-E00, FLOPPY-FU-1986F, MCOPY-HP-1650G (bpun-standalone-b3-2026-12-10.md), and COP-VERIFY-H00, where two
notes disagree (blocker B2 says lane 2 printed CHECKSUM ERROR; the lane-B table says the same error): asked of lane
B again. DS-BDSEG-D04 and DS-DDSEG-D04 were never run on lane 2: asked of lane B.

**Run on lane 2 for the rows above that had no lane-2 run** (`tools/image/lane2-commands/M2END.cmds`, a private copy of
ND5000.IMG, all six files put on SYSTEM from the sintranx test root, typed as SYSTEM, 2026-12-22):

| Typed | Lane 2 | sintranx round 41 |
|---|---|---|
| `GET-TERMINAL-TYPE` 1, 37, 38, 39, 42 to 53 | `TERMINAL TYPE:       0` each | 0 (no DEVICES.JSON) |
| `GET-TERMINAL-TYPE` 40, 41 | `ILLEGAL PARAMETER` | - |
| `LOAD-BINARY FS` | `END OF FILE` | the same |
| `LOAD-BINARY XDA0002` | `END OF FILE` | the same |
| `ACC-S-48-203899B` | `NO SUCH FILE NAME`; error device `BAK01.66164B`, File-system error, No such file name | `NO SUCH FILE NAME` |
| `DATABASE-GENERAT` | the PICASSO banner, `***** Error when opening the data-base file *****`, `PICASSO-DABAS:DATA`, `File system error is:`, `NO SUCH FILE NAME` | the same lines |
| `LOAD-BINARY DS-BDSEG-D04` | `ERROR 24 AT  17505; PRIVILEGED INSTRUCTION` | the same address |
| `LOAD-BINARY DS-DDSEG-D04` | `ERROR 24 AT  72235; PRIVILEGED INSTRUCTION` | the same address |

So every terminal of lane 2's pack the rows could use has type 0, as the test root gives without a DEVICES.JSON:
the 22 terminal-type rows ask on a real machine too, and the test root needs no DEVICES.JSON to match lane 2. The six
rows end as on lane 2. Left: COP-VERIFY-H00 (lane B). In sintranx FS, XDA0002 and the DS files ran as their own users
(RONNY, UTILITY, NOTIS), on lane 2 as SYSTEM; the endings do not name the user.

### Round 43 (MON lane 2): PLACE-PROGRAM, LOOK-AT and DUMP carved; the placed program (M180)

Nothing built: see "The model" below.

**The carve (L07 S3CP and the resident code, NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re`).**
- PLACE-PROGRAM (070124B) and RECOVER (070134B) are one routine: each stores a state in B-174 (PLACE-PROGRAM 2,
  RECOVER 1) and goes on at 070137B. The program-file path (070374B on) opens `<name>:PROG` with 50B access 3,
  refuses a file that is not on a disc (133B), calls resident LAMDI (021140B), reads the file with 117B (list
  at 145774B) and sets three flag words. Then the two part: state 2 calls resident **2BREC 013641B**, state 1
  calls **2BSRE 013637B**, both with T = the file and X = 144063B (BSTAR); then the file is closed.
- Resident 013631B to 013644B are four entries of one routine that stores a mode word and goes on at 013642B:
  2BDUM (013631B) mode 3, 2BDBR (013635B) mode 2, 2BSRE (013637B) mode 0, 2BREC (013641B) mode 1. DUMP calls
  013631B (round 41, M180: "state 3"); RECOVER's NPL source calls 2BDBRECOVER (NDInsight
  SINTRAN/File-Formats/prog-fileformat.md section 2). So the four commands share one loader and dumper, and
  PLACE-PROGRAM is RECOVER that does not start. The body (013644B to 014115B: 117B and 120B per block, the bank
  bounds) was not read word by word.
- LOOK-AT (112134B) reads its first parameter and looks it up in the table at 111522B (4-word records: name,
  0, action, kind). The names and what they set in B-122: CORE, the empty name and MEMORY -> B-117; ALT-MEMORY ->
  B-117 with bit 15 set; SEGMENT and ALT-SEGMENT (kind 1, a segment number); COMMON-CODE (kind 2); PHYSICAL-MEMORY
  -> -2; REGISTERS -> -1; RTCOMMON -> 1. Reading a word switches the PTM status bit (`BSET ZRO/ONE SSPTM`,
  112176B-112204B). So MEMORY and ALT-MEMORY are the same thing seen through the normal and the alternate page
  table. What B-117 holds, and the dialogue after READY:, were not read.

**Measured on lane 2** (`tools/image/lane2-commands/M2PLDU.cmds`, SYSTEM, the test root's UE-PSERVER-C03:PROG put
as UE-PSERVER-C:PROG; header: start 0, restart 0, bank 1 0..153430B, bank 2 0..076762B; 196608 bytes):

| Typed | Printed | File made |
|---|---|---|
| `DUMP "QQE0:PROG" 0 0`, nothing placed since log-in | `@` | 181422 bytes; header 0 0, bank 1 0..177777B, bank 2 0..060526B: the terminal's own memory |
| `PLACE-PROGRAM UE-PSERVER-C:PROG` | `@` | - |
| `DUMP "QQE1:PROG" 0 0` | `@` | 196070 bytes; header as the original |
| `DUMP "QQE2:PROG" 1234 5670` | `@` | 196070 bytes; header words 0 and 1 001234 005670 (typed octal) |
| `DUMP UE-PSERVER-C:PROG 0 0` | `@` | the file unchanged, byte for byte, 196608 bytes |

- The byte count of a new file is the end of the last bank: 0x20200 + (bank 2 last + 1) x 2 = 196070 (QQE1),
  181422 (QQE0). Dumped over an existing longer file, the file keeps its length.
- Every word inside the header's bounds is the original's. The words that differ are outside them: in the
  header block from word 10B (junk where the original has 0), and in bank 1 after its last address (153431B to
  153600B in QQE1; 153431B on and 177400B-177777B in QQE2). They differ between QQE1 and QQE2, typed seconds
  apart, so DUMP writes whole pages of the terminal's memory with what was left in them.
- DUMP with nothing placed wrote the terminal's existing memory with bounds of its own. So the placed program is
  not a copy kept by the command: it is the terminal's background-program memory and the bounds in its header.

**The model (design; not built, it needs the owners).**
- What is placed: the terminal's background program: two banks of up to 64K words each (bank 1 through the
  normal page table, bank 2 through the alternate one), and the 8 header words (start, restart, bank 1 first and
  last, bank 2 first and last, debug first and last).
- PLACE-PROGRAM fills that memory from the :PROG (header block, bank 1 at byte 0x200, bank 2 at byte 0x20200) and
  does not start it. RECOVER does the same and starts it. GOTO-USER starts what is placed.
- LOOK-AT MEMORY / ALT-MEMORY read and change words of bank 1 / bank 2 of that memory.
- DUMP f s r writes the header (s, r, the bounds) and the banks of that memory; a new file ends at the last bank's
  last word.
- In sintranx the background program's memory is nd100x's, not ndmonlib's: nd100x loads and runs the program
  (run-one-program). So ndmonlib cannot keep this memory itself without a second copy of program memory
  next to the one the CPU runs. The model therefore needs a host door: "load this :PROG into the terminal's
  memory without starting", "read/write word n of bank 1/2", "the bounds", "start at P". That is new structure
  in nd100x and sintranx, the owners' decision, and it is the same door whatever Ronny answers on M180 (the
  line-by-line input is separate).
- Words outside the bounds (the junk in the header block and in the pages after the last word) cannot be
  matched byte for byte unless the host keeps whole pages; the installer only uses the words inside.

## Application lane (2026-12-22)

One application at a time, driven to its next stop; each stop named and sent to the lane that fixes it.
Order: the UE installer, then the compiler with the smallest gap, then NOTIS.

### The compiler rows of round 44, ranked (read from `~/ts44-work/res-r44-*.json` and their call logs)

What round 44 measured for these rows: the program is started with no input, then HELP, then ESCAPE. No row
was given a source file to compile, so "how far it gets" is only "does it reach its own prompt". Which of them
compiles a program on sintranx is NOT VALIDATED; that is this lane's next run after the UE installer.

| Rank | Row | How it ends in round 44 | The last call in its log | Lane 2 pages that name it |
|---|---|---|---|---|
| 1 | PLANC-100-C:PROG (SYSTEM) | its banner and `*` prompt; ESCAPE gives @ | #579 1B InByte, waiting; the program ends at ESCAPE | lane-c-round4, lane-c-round5 |
| 1 | NC-A06:DOM (SYSTEM) | `NC:` prompt; ESCAPE gives `N500 USER BREAK WHEN EXECUTING MONITOR CALL` | an ND-500 1B input wait, stopped by the user break | lane-c-round10, lane-c-round12, mon34-lane2 |
| 1 | DMAC-1915E:PROG (SYSTEM) | `* DMAC-1915E *` prompt; ESCAPE gives @ | #28 1B InByte | dmac-f32-error24-lane2, lane-b-round6/7, lane-c-round9-11 |
| 1 | FMAC-1920C:PROG (SYSTEM) | started, prints nothing; ESCAPE gives `USER BREAK AT 140446B` | the log holds no call (14 lines) | escape-user-break-lane2, lane-b-round6, lane-c-round13 |
| 1 | CC-COM-100:PROG (SYSTEM) | waits for input; ESCAPE gives `USER BREAK AT 154020B` | #24 1B InByte | escape-user-break-lane2, file-last-page-lane2, lane-b-round6, lane-c-round10/13 |
| 1 | GPM-2365B (:PROG and :BPUN) | asks `CR/LF TO BE IGNORED ON INPUT?`, then ends (what it did with the HELP line was not read) | #62 0B ExitFromProgram | lane-c-round10 |
| 1 | ND-500-MON-J:PROG (SYSTEM) | `ND-5000:` prompt | #89 1B InByte; the program ends at ESCAPE | several (60b-lane2, lane-b-round6/12, ...) |
| 1 | CONVERT-DOM-A03:DOM (DOMAIN-USER) | asks for a terminal type; ESCAPE gives the N500 user break | an ND-500 1B input wait | lane-b-round8, lane-c-round10/12, short-names-lane2 |
| 2 | INSTALL-ADA-A00, ADA-INST-DD-A00 (SYSTEM) | text, then ends; ADA-INST-DD stops at `a program name with a user that is not there (not measured)` | 0B ExitFromProgram | lane-b-round7/10/11, lane-c-round4/5 |
| 3 | PLANC-100-B-I01:PROG (SYSTEM) | second segment of PLANC-100-I01, not run by name (its word 2, the main program address, is 0; its 323B asks for segment 0); prints only its name; 39915 calls, the last ones 27B GetRTDescr | #39915 27B | lane-b-round6, lane-c-round13 |
| 3 | DEBUGGER-F01:BPUN, DEBUGGER:PROG | `ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS`, PAGE NO. 100 | the log ends at the error | 214b-205b-lane2, lane-b-round6 |
| 3 | F32-MAC-1628C:BPUN | `ERROR 24 AT 145316; PRIVILEGED INSTRUCTION` | the log ends at the error | dmac-f32-error24-lane2 and others |
| 3 | DMAC-1915G:BPUN | `END OF FILE` | no log file was made | mon36-lane2 |

"Lane 2 pages that name it" is from a file-name search of `docs/measurements` for the program name; whether
each page measured the compile itself was not read.

### Stops found by this lane (build `~/m2-sxpin`: ndmonlib aed5e22, sintranx 9ba2336, nd100x f0dc7f2, nd500x 993b5e8)

Each run used a private copy of the owner's root (`~/app-ue/root`, "link" not in XMSG.json), SYSTEM, port 5921,
`--mon-log`. The call logs are kept in `~/app-ue/logs-1` to `logs-4`.

**UE installer.** Floppy 210518C02-EN-01D (md5 c339bde88a55217fd71d5cf62e744eb5) put in FLOPPY-DISC-1 unit 0 with
the MCP tool disc_mount, `ENTER-DIRECTORY ,FLOPPY-DISC-1,0`, then `(210518C02-EN-01D:FLOPPY-USER)UE-INSTALL-C01`.
Answers: 53, then RETURN at every question except N at "stop and do the reconfiguration".

| Where | Stop | Sent to |
|---|---|---|
| after "Type RETURN when the UE system can be stopped" (it now gets past `UE-AUTO-LOGIN Y 0`) | call #81 MON 317B ExecuteCommand: `LIST-RTOPEN-FILES (SYSTEM)TEMP-FILE-36D:TEMP` is not built (the stop text says CallCommand (70B), but the call is 317B). This is the command file's RTCLOSE_DB | MON lane high. It answered that this stays red: ndmonlib cannot see the files that RT programs hold open (BUGS M179, question 31 for Ronny). **The installer is blocked on question 31** |
| the other branch: RETURN (Yes) at "stop and do the reconfiguration" | call #885 MON 317B: `DISABLE-TERMINATION-HANDLING,B,,,` not built | MON lane high, which asked lane B to measure it |

**Compilers.**

| Program | What was done | Result | Sent to |
|---|---|---|---|
| NC-A06:DOM | `compile APPC2:C,"APPC2:LIST","APPC2:NRF"` (a six-line C program) | all four steps `ok`, a 1028-byte NRF. **The compile works** | - |
| NC-A06:DOM | `link APPC2:C,"APPC2:PROG"` | CAT-CAT5-B06, call #34 MON 317B: `MODE,SCRATCH-00036:MODE,,` is not built through 317B. The mode file holds `@LINKAGE-LOADER`, SET-DOMAIN, OPEN-SEGMENT, LOCAL-TRAP-DISABLE, three LOAD-SEGMENT lines, EXIT | MON lane high; lane B asked for the lane-2 run |
| LINKAGE-LOAD-H02:DOM | started at @ | banner and `Nll:`, then call #45 ND-500 MON 70B `SET-FI-ACC,DESCRIPTION-FILE:DESC,R,R,RWACD`: no command runner for ND-500 70B in sintranx | MON lane low (read in the code: sintranx registers no ND-500 70B runner, which goes to the core lane; SET-FILE-ACCESS from ND-500 is not measured, lane B asked) |
| LINKAGE-LOADER typed at @ | | `NO SUCH FILE NAME` (the file is LINKAGE-LOAD-H02:DOM). Real SINTRAN NOT VALIDATED | lane B asked |
| PLANC-100-C:PROG | `COMPILE APPA5:PLNC,"APPA5:LIST","APPA5"` (six lines, even parity) | `4/MAIN *** ERROR - ILLEGAL SYNTAX ""` and `INISTACK INVOCATION MISSING`; EXIT answers `ILLEGAL MODULE TERMINATION` and the compiler stays. Whether this is version E's language or a defect is NOT VALIDATED | lane B asked for the same compile on lane 2 |

So NC-A06 is the compiler with the smallest gap: it compiles, and its link needs 317B MODE and an ND-500 70B runner.

**NOTIS** (each install file with `@MODE (NOTIS)<file>:MODE,,,`, then the subsystem by its reentrant name):

| Subsystem | Result | Sent to |
|---|---|---|
| NOTIS-CALC-SW-D03 | asks for the terminal type; after 53 it prints `-ERRORMESSAGES not available - Contact System Su...` and ends. 50B OpenFile `UE-ERMSG-SW-B:ERR` answers 056B. The root has only UE-ERMSG-SW-C09 and -D00, and the floppy catalogue has no UE-ERMSG-SW-B. Where the file comes from on a real machine is NOT VALIDATED | lane B asked |
| NOTIS-WP | `You must log in via USER-ENVIRONMENT` | needs the UE install (blocked, question 31) |
| NOTIS-DS | `Error occured when trying to communicate with UE server: 16962` | needs the UE install |
| NOTIS-IR-SW-G | starts and waits in 310B. Its screen has ESC [ codes, which the TDV 2200 window shows as text. ESCAPE did not end it | core lane (the window); lane B asked for the lane-2 bytes |
| NOTIS-BG | asks for the terminal type; after 53 it prints ESC " 17 h and ESC [ codes (162B, call #180), shown as text. BG-PRINTERS:SYMB answers 056B and it goes on | core lane |
| NOTIS-DRAW-B | after `DUMP-DRAW-B-100` and the answer 53: 336B Terminal (D 10B) answers 356B twice (#48, #67); 257B OpenFileInfo of a `UE-...C:ERR` file answers 056B (#83); it prints `Exit from NOTIS-DRAW` and ends (0B). Round 3, MON lane high: 356B is what lane 2 gives (probe MONIF). #83 asks 257B for the short name UE-ERMSG-EN-C:ERR; the root has UE-ERMSG-EN-C09:ERR, and ndmonlib's 257B matches exact names only, so it answers 056B. 50B opens the same short name right after. The answer for a short name is being measured (probe M2QAB) | MON lane high |

**Second round of compilers** (same build; logs `~/app-ue/logs-5`, `logs-6`). Sources were put on SYSTEM with even parity.

| Program | What was done | Result | Sent to |
|---|---|---|---|
| FORTRAN-100-F02 | `COMPILE APPF1:SYMB,TERMINAL,"APPF1:BRF"` (five lines), EXIT; BRF-LINKER-C01: `PROGRAM-FILE "PAPPF3"`, `LOAD APPF1`, `LOAD FORT32-2BANK-G02`, EXIT; then `PAPPF3` | listing, `NO MESSAGES`; the link loads; **the program prints `3`. Compile, link and run all work.** (With FORT32-1BANK-G02 the linker says `Mixed one/two bank routines`, and the program does not end until ESCAPE; FTNLIBR-2091F is on CVS, not SYSTEM) | - |
| FORTRAN-100-F02 | round 3: a 21-line program with a SUBROUTINE, OPEN/WRITE/CLOSE of a new file and FORMAT with I and F; linked with FORT32-2BANK-G02 | compiles with NO MESSAGES, links, runs; the file APPFO:DATA (155 bytes) holds the five lines. The integers are right, but `HALF=` prints .50 .52 .53 .54 .54 for 1/2 to 25/2. **Lane 2 at fpp 48 prints exactly the same** (lane B), and the linker names the library `FORTRAN-2BANK-G02 32-BIT FLOATING`: a 32-bit-float library on a 48-bit-float machine. Not a sintranx defect. Whether a 48-bit library exists was not searched | - |
| FTN-2090I | `COMPILE APPF1:SYMB,0,"APPF5:BRF"`, EXIT; BRF-LINKER-C01: `PROGRAM-FILE "PAPPF5"`, `LOAD APPF5`, `LOAD (CVS)FTNLIBR-2091F`, EXIT; then `PAPPF5` | **compile, link and run work: it prints `3`** (round 3). It is the ND-100 FORTRAN IV-style compiler; the FORTRAN 77 program APPF2 is not its language | - |
| DMAC-1915E | `)9ASSM APPM1:MAC,,"APPM1:BRF"` (a one-instruction file), then `)9TSS` | `**** 000000 DIAGNOSTICS ****` and a BRF. Then `)9TSS` stops: call #493 **MON 164B SaveSegment from an ND-100 program is not built**. The BRF stays open, so BRF-LINKER's `LOAD APPM1` answers `FILE ALREADY OPENED FOR WRITE BY YOU` | MON lane low |
| FMAC-1920C | started on a fresh sintranx | prints nothing and makes no monitor call; ESCAPE gives `USER BREAK AT 16370B`. Lane 2 does the same (escape-user-break-lane2 section 3, lane-b-round6), so this is not a stop | - |
| FMAC-1920C | started after BRF-LINKER-C01 had run on the same terminal | prints ` - STACK OVERFLOW AT 000002B` before any monitor call, and ends. Round 3: 2 of 2 times after DMAC's stop plus the linker; NOT after DMAC's stop alone; also after the linker alone (the same 30 OutByte calls). So the trigger is BRF-LINKER-C01 running first. Lane 2 after the linker: asked of lane B | core lane (a test is being made) |
| CC-100-A (driver; runs CC-COM-100) | `CC-100-A APPC2:C` (a C file with printf); BRF-LINKER-C01: `PROGRAM-FILE "PAPPC2"`, `LOAD CC-2HEADER-A`, `LOAD APPC2`, `LOAD CC-2BANK-A`, `LOAD CC-2TRAILER-A`, EXIT; then `PAPPC2` | `ND-100 C-Compiler Version A`, `Errors: none`, APPC2:BRF (131 bytes); **the program prints `h=3`. Compile, link and run work** (round 3). CC-COM-100 alone is the compiler pass and writes no BRF | - |
| CC-100-A + NRL-1935L (2026-12-24, `~/m7-sxpin`, md5 51259a3e; application lane) | `CC-100-A APPC2:C`; NRL-1935L: `PROG-FILE "APPC2"`, `LOAD CC-2HEADER-A,APPC2,CC-2BANK-A,CC-2TRAILER-A`, EXIT; then `APPC2` with the line ABC | `NAME?`, then `A=  12 B=  34 S=   46 C=   415 Q=  138.3333` and `N=[ABC]`; APPC2:PROG and APPC2D:DATA made. **Compile, link with NRL and run work**, the numbers right. NOT compared with lane 2. With the 1-bank library (CC-1HEADER-A, CC-1BANK-A, CC-1TRAILER-A) NRL says `-WARNING- MIXED ONE/TWO-BANK ROUTINES` and the program makes no MON call after its second 50B and does not end: the wrong library for a 2-bank program, as in the FORTRAN 1-bank row. Evidence: WSL `~/app-keep/ccn2-m7`, `~/app-keep/ccn-m7` | - |
| E-FORTRAN-100 (FORTRAN-100-E00) (2026-12-24, `~/m7-sxpin`, a private root copy with (SYSTEM)FORTRAN-100-E00:PROG added; application lane) | `E-FORTRAN-100`, `COMPILE APPF2:SYMB,1,"APPF2F:BRF"` twice, EXIT; BRF-LINKER-C01: `PROGRAM-FILE "PAPPF2G"`, `LOAD APPF2F`, `LOAD FORT32-1BANK-G02`, EXIT; then `PAPPF2G` with RONNY HELLO | the second COMPILE: `26 LINES COMPILED`, `NO MESSAGES`; the program prints `NAME?`, `I=  12 J=  34 S=   46 K=   415 X=     .5667`, `L=[RONNY HELLO         ]`, `STOP 0` and makes APPF2D:DATA, the output lane 2 gave for FORTRAN-100-F02's APPF2. **Compile, link and run work**; the same with FORT32-1BANK-E0 from the compiler's own floppy (ND-10191 E00). Without FORTRAN-100-E00:PROG in the root COMPILE ends with NO SUCH FILE NAME (the file is added in the queued root change). The first COMPILE compiles straight away (26 LINES, NO MESSAGES) and a second gives `FILE ALREADY EXISTS "APPF2F:BRF"` (ef6-m7; an earlier "usage line only" note was the answer to HELP's `COMMAND:` question, so it is withdrawn). NOT compared with lane 2 for this compiler: the link's `Brl message: Chechsum error  5MCLS....22643` (queued for a lane-2 run). With FORT32-2BANK-G02: `Mixed one/two bank routines` and a stop at 327B function 3B on 12B: the wrong library. Evidence: WSL `~/app-keep/ef6-m7`, `ef5-m7`, `ef-m7` | application lane (lane 2) |
| PLANC-500-G00 + LINKER-B01 (ND-500) (2026-12-25, `~/m7-sxpin`, md5 51259a3e, a private root copy; application lane) | `DUMP-PROGRAM-REENTRANT ND-500-MONITOR,(SYSTEM)ND-500-MON-J:PROG,N5MON`; ND-500-MONITOR: `DEFINE-STANDARD-DOMAIN PLANC-500 (DOMAIN-USER)PLANC-500-G00`, EXIT; `ND PLANC-500`: `COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500-O:NRF"`, EXIT; `ND LINKER-B01`: `OPEN-DOMAIN "HELLO-L"`, `LOAD HELLO500-O`, `LOAD (SYSTEM)PLANC-LIB`, `LIST-ENTRIES` Undefined, EXIT; then `ND HELLO-L` | the linker prints `Undefined entries: None`; EXIT runs LINKER-AUTO-PLNC:JOB and HELLO-L:DOM is made; `ND HELLO-L` prints `HELLO FROM PLANC-500 ...`. **Compile, link and run work** on the ND-500. The LINKAGE-LOADER path still stops at SET-PER-OP 101B (the reopen). NOT compared with lane 2. Evidence: WSL `~/app-keep/lkb3-m7` | - |
| PICASSO-COMPILER (SYSTEM) (2026-12-24, `~/m7-sxpin`; application lane) | started at @, HELP, ESCAPE | `** PICASSO picture compiler V.2 **` and the `=>` prompt; HELP answers `COMMAND:`; ESCAPE gives `USER BREAK AT 125534B`. No stop; no source compiled yet. NOT compared with lane 2. Evidence: WSL `~/app-keep/t3-m7` | - |
| GPM-2365B:PROG | `N` to `CR/LF TO BE IGNORED ON INPUT?`, output `"APPGO"`, input `APPG1` | APPGO:SYMB written (4 bytes); it asks for the next input file. Works. (A typed-ahead `N` CR gives the CR to OUTPUT FILE NAME, an empty name, and 057B) | - |
| PLANC-100-C | lane B ran APPA5 on lane 2 | **the same three lines as sintranx** (ILLEGAL SYNTAX "", INISTACK INVOCATION MISSING, ILLEGAL MODULE TERMINATION), so it is the language of version E, not a defect | - |

No COBOL is in the root. Ranking (round 3): FORTRAN-100-F02, FTN-2090I and CC-100-A (compile, link, run) > GPM-2365B, NC-A06 (compile; NC's link stops at 317B MODE) > DMAC-1915E (assembles; stops leaving MAC at 164B, BUGS M181, lane B measuring).

**NC-A06's link on lane 2 (lane B).** The 317B MODE file's lines are read as input. `@LINKAGE-LOADER` answers `""`
AMBIGUOUS FILE NAME; each later line goes to NC's own `NC:` prompt (`no such command`); the file's EXIT ends NC.
No APPC2:PROG is made. On that pack the loader is `(UTILITY)LINKAGE-LOAD-H02:UTIL`. With the test root's
LINKAGE-LOAD-H02:DOM put on SYSTEM, lane 2 starts it with `ND LINKAGE-LOAD-H02`, which prints nothing between its
banner and `Nll:`, and the MODE line still gives AMBIGUOUS FILE NAME.

**Does a real TDV 2200/9 S understand the codes NOTIS-IR and NOTIS-BG send?** Read in RetroTerm's
`docs/spec/TDV1200/ROM/TDV2200-9S-FIRMWARE-FINDINGS.md` (the main firmware U93, read in Ghidra, December 2026).
Nothing was run on a terminal.
- `ESC [` is CSI (handler 284B), on the terminal's own list:
  - `CSI n J` and `CSI n K` erase the display / the line (3735, 372F). The case n = 2 was read; 0 and 1 are
    taken from the branch layout.
  - `CSI p;... m` is SGR (3B3A), and 2 and 7 (low intensity, inverse) are among its numbers. But SGR acts **only in
    SGR mode**, set-up choice 62 "graphic rendition", which `CSI 62 h` moves on.
- All of this needs **Extended Control on**. With it off, the ROM shows the bytes after ESC as text, except
  `ESC Q`, which turns it on (26D2). So on a real terminal the right picture depends on the set-up, and on
  whether NOTIS sends ESC Q or CSI 66 h first. Which state NOTIS expects was not read.
- `ESC " 17 h` is not in the findings document's ESC table (dispatch at 2718). Whether the main ROM ignores it,
  shows it, or hands it to the graphics board (U61) was not read. A claim from another session that the graphics ROM
  runs 04F3 for it was never checked against the jump table (global rule 1), so it is NOT VALIDATED.
- **CORRECTION (lane B, 2026-12-22): the next point is wrong.** Lane B's transcript tool (`nd-session.sh`, its
  `clean()`) deletes `ESC [` sequences and CR from every lane-2 screen. MON lane high's MON trace shows lane 2 sending
  `ESC Q ESC [ 3 0 ; 7` for NOTIS-IR, the same as sintranx. So lane 2 also sends `ESC [`, and "lane 2 draws with TDV
  codes only" was an artefact of the tool. Every lane-2 screen quoted on this page has its `ESC [` and CR removed.
- (Wrong, kept for the record) **Round 3: the program chooses, not the window.** On lane 2, NOTIS-IR-SW-G draws its screen with TDV 2200 codes
  (`ESC Q`, 16h, `10h xx`; lane B, the first 300 bytes) and no `ESC [` at all. 16B gives 166065B on both, and the
  table file is byte-equal (lane 2's DDBTABLES-E11:VTM has the md5 of the test root's DDBTABLES-E.VTM). So on
  sintranx NOTIS itself picks the ANSI codes. Two answers differ from lane 2, and which one NOTIS uses is NOT VALIDATED:
  - 262B A=0 words 1 and 2: lane 2 003010 100014, sintranx 001002 000000;
  - 263B A=1 on the program's own terminal: lane 2 terminal 1 gives D=45B, sintranx terminal 44B gives D=5.
  Sent to MON lane high. The note for RetroTermWeb below stays true for real terminals, but these NOTIS screens
  do not need it.
- **For RetroTermWeb's owner (no edit made here):** sintranx's TDV 2200 window shows `ESC [ 2 J`, `ESC [ 2;7m`,
  `ESC [ 0K` and `ESC " 17 h` as text. A real 2200/9 S with Extended Control on would carry out the J and K codes,
  and the m codes in SGR mode. Logs: `~/app-ue/logs-3/NOTIS-IR-SW-G-20261222-033941-T36-15.LOG`,
  `~/app-ue/logs-4/NOTIS-BG-20261222-034330-T36-1.LOG`.

### Round 4 (sintranx aed5e22, 2026-12-22)

- **The float guess is measured on both sides.** FORTRAN-100-F02 APPF2 linked with FORT48-2BANK-F02 (from
  floppy 210191F02, the library line reads "FORTRAN-2BANK-F02 48-BIT FLOATING") prints HALF= .50 2.00 4.50 8.00
  12.50 on sintranx, the same as lane 2 (lane B, recipe 7). With the 32-bit library both give wrong numbers. So the
  wrong values earlier were the wrong library for an fpu-48 machine, not a sintranx defect.
- **NOTIS-BG with "cpu": 120 in ND100.json:** 262B now answers 000144 003010 100014 (lane 2's words 1 and 2),
  and NOTIS-BG still draws `ESC [` codes (`ESC [ 2;7m` on screen). So 262B is not what makes NOTIS pick ANSI. The
  263B answer (D=5 against lane 2's D=45B) is still open with MON lane high.
- **Lane B's correction for NC-A06:** NC reads the mode file lines itself with 1B and passes the
  `@LINKAGE-LOADER` line to 317B; on lane 2 this also makes no PROG. **FMAC-1920C** stack overflow after
  BRF-LINKER is the same on lane 2 (real behaviour). **DMAC-1915E** 164B: Ronny's question 32 (MON lane low).

| Program | How far it gets | Stop | Routed to |
|---|---|---|---|
| QED-1644L | reads APPT1:SYMB (12 words), writes "APPT2:SYMB" (12 words, the same two lines), EX | none found (my `P1,$` and `1,$P` were wrong QED syntax, "?") | - |
| BACKUP-SYS-I05 (UTILITY) | banner "ver I05 881107", Ba-sy: prompt, HELP, EXIT | none found | - |
| BACKUP-H06 (UTILITY) | banner "H06 87.01.17", Ba-sy:, EXIT | none found | - |
| COPY-FILE | `COPY-FILE "APPT3:SYMB",APPT1:SYMB` makes the 25-byte copy; without quotes NO SUCH FILE NAME (SINTRAN's rule for a new file) | none | - |
| PED-ENG-J | starts with "'DDBTABLES-C :VTM' FILE DOES NOT EXIST" and "MAIN - No such file name", then reads 2 lines and LIST works | the DDBTABLES-C open: the root has DDBTABLES-C09:VTM, so it may be the short-name rule; NOT VALIDATED, not compared with lane 2 | MON lane low (50B) |
| LED-NEW:DOM (ND-500) | terminal type 53, draws its screen and waits in 503B; LED:INIT' gives 56B before that | none found; whether lane 2 also has no LED:INIT was not checked | - |
| SINTRAN-SERVICE-PROGRAM | the shell says "not in sintranx yet" | sintranx command missing | core lane |

**PED-ENG-J against lane 2, 2026-12-23 (application lane): SAME.** Lane 2: ND-PLANC.IMG copy with PED-ENG-J:PROG, PED-ENG-J:HELP, DDBTABLES-C11:VTM and UE-ERRORS-ENG-A:ERR from the test root put on (`~/app-l2/ped2`; without UE-ERRORS-ENG-A lane 2 says `UE-ERRORS-ENG-A:ERR missing, PED terminated`, `ped1`). sintranx 1b2a0e9, private root copy (`~/app-ue/logs-bas72-ped2`). Typed `PED-ENG-J`, `HELP`, ESCAPE: both draw the same start screen (`Line: 1-21  Column: 1-80  Region: MAIN` and the ruler), the same `PED HELP MENU - Page 1`, then both leave to @ with `"LP"` NO SUCH FILE NAME (the rest of the typed line goes to the command processor), and ESCAPE gives @.

**SIBAS II F02 (ND-210166F02) install, lane 2 reference, 2026-12-23 (application lane).** Lane 2: a copy of ND-PLANC.IMG,
SYSTEM, floppies 210166F02-XX-01D (archive ND-disk-00156) and -02D (ND-disk-00155). Kept in WSL `~/app-keep/sib3/`
(transcript, guest MON trace, the commands file). Typed, in order: `CREATE-USER DIALOG-SYS`, `GIVE-USER-SPACE DIALOG-SYS
1200`, `ENTER-DIRECTORY 210166F02-XX-01D,FLOPPY-DISC-1,0`, `(210166F02-XX-01D:FLOPPY-USER)INST-SIB-100-F02`. The
installer prints its banner and five checks, "Sintran version L", copies itself to SYSTEM, "RTCOMMON size is OK", and asks:
- "Install or Change ( type I or C )": `I`; "How many SIBAS processes ( 1 to 12 )": `1`; "Which process ... first ( 0 to 11 )":
  RETURN; "On which seg-file ... (default = 0)": RETURN; "Directory name ("CR" = Main directory)": RETURN.
- It copies the eight XX-01D files to DIALOG-SYS, releases the directory and asks to remove XX-01D and insert XX-02D
  (RETURN each; it enters the directory itself, and says "Wrong floppy inserted !!!" while the old one is in). It copies the
  seven XX-02D files.
- "Do you want to copy SIBAS library-files to user SYSTEM ?": RETURN is not an answer (asked again); `Y` copies
  SIBLIB-1BANK-F02 and -2BANK-F02 to SYSTEM.
- Then for SIBINTER-F, SIBAS-SERV-F, SIB2-DBM-100-F and SIB2-DRL-100-F: "dump ... reentrant (default is YES)" and "copy ... to
  user System (default is YES)", RETURN each; it types `@DELETE-REENTRANT` (NO SUCH NAME, which it says to ignore) and
  `@DUMP-PROGRAM-REENTRANT name,(DIALOG-SYS)file`. For SIB2-LOOKLOG-F and SIB2-DBCONV-F the defaults are NO, RETURN.
- It does not ask whether to run the mode files: "Editing SIB2-DATA-F02:MODE", "Running the mode files", output
  (DIALOG-SYS)MODE-OUTPUT:LOG, "Tiding up", the HENT-MODE and DUMP-REENTRANT reminders, "Job completed", @.
Two lines typed after that went to the running job, not to @, so the file and RT lists were not taken. Not compared with
sintranx yet: `~/m2-sxpin` was being rebuilt.

**SIBAS II F02 install on sintranx 64fc3cf, 2026-12-23 (application lane).** The same answers as the lane-2
reference above, on a copy of the test root. The installer prints `--> Sintran version L.` and then stops at its
first 317B: `LIST-TERMINATION-HANDLING BACKGROUND (SYSTEM)TEMP-FILE-36D:TEMP`, answered `[STOP] ... not built
here: LIST-TERMINATION-HANDLING through 70B with no comma after the name: not measured` at P=076076. Routed to
MON lane high. Log `~/app-ue/logs-bas72-sib/INST-SIB-100-F02-20261223-122843-T36-1.LOG`, lines 4882 to 4886.
Nothing was installed, so there is nothing to compare yet.

**UE-FUNC-C03 START on sintranx 64fc3cf, 2026-12-23 (application lane).** A private copy of the test root, which
now holds the floppy original (md5 3c5c33df, read in the run). `SET-TERMINAL-TYPE ,93`, then
`(USER-ENVIRONMENT)UE-FUNC-C03 START`. The screen shows `QPL10\PL20\PL30\PL40\` and `ILLEGAL PARAMETER`; where
that text comes from is not read. The program runs three 317B commands: `TERMINAL-MODE ,,,N,,'CC <Ue-functions> CC '`,
`SET-ERROR-DEVICE 36'` and `RT UEXPS'`. The earlier stop at 342B (ILLEGAL MONITOR CALL) does not come any more.
Then 30B, nine 200B XMSG calls, all P+1 ok, and the program waits in 104B SuspendProgram. No [STOP] line. The
lane-2 run `ufc` used the installer-made copy (md5 4642ffdd), so the two are not yet compared past the second
317B. Log `~/app-ue/logs-bas72-uf2/UE-FUNC-C03-20261223-123218-T36-1.LOG`.
  - **The same file on lane 2 (`~/app-l2/ufl`, 2026-12-23).** A copy of nd100x's ND5000.IMG with the floppy original
    UE-FUNC-C03:PROG (md5 3c5c33df) put in as (SYSTEM)UE-FUNC-C03:PROG. LIST-RT-PROGRAMS shows no UEXPS on either side
    (sintranx: DSDS, DSBS, IDMS, IDTS and 99 BAK; lane 2 also BCH programs). Lane 2 prints the same
    `QPL10\PL20\PL30\PL40\` and `ILLEGAL PARAMETER`. In ndmonlib `mon_command_line.c` `rt_from_program`, RT through
    70B of a name that is no RT program answers ILLEGAL PARAMETER, so on sintranx the text comes from `RT UEXPS'`.
    Calls matched by kind and return address (lane 2's trace holds every program, so only UE-FUNC's addresses are
    kept): 15 the same; then sintranx makes one 263B GetDeviceType (return 160731B) that lane 2 does not; then 70
    the same; then sintranx makes one 312B and 317B pair more than lane 2 (lane 2 has two 317B at 060153B, sintranx
    three). After that both sides go round the same loop, 262B 143B 321B 30B and 200B calls, then 104B. Lane 2
    goes round it more often in the same time. Which of the three commands lane 2 does not run is not read.
    After the key `93` lane 2 prints `User Environment has NOT started. Press any key to continue`; sintranx
    prints nothing. So the two differ first at the 263B, before the commands.
  - **Lane 2 from terminal 39 (`~/app-l2/ufm`, same pack and file).** The first 90 calls are the same on both sides,
    by kind and return address, the 263B and all three 317B included. So the 263B and the extra 317B above came
    from the terminal: lane 2's first run was on terminal 1, and sintranx's on terminal 36. After the 90 calls,
    both go round the 262B/143B/321B/30B/200B loop with 104B waits; lane 2 goes round it more often. One
    difference is left: after a key, lane 2 prints `User Environment has NOT started. Press any key to continue`,
    and sintranx (key `93` and CR) prints nothing. Which call reads the key on lane 2 is not read yet.

**PRMAN-100-5-C00 (ND-210943, floppy PRMAN-SOURCE, md5 47846f1c), 2026-12-23 (application lane).** Put in as
(SYSTEM)PRMAN-100-5-C00:PROG on a copy of nd100x's ND5000.IMG (lane 2, `~/app-l2/pm`) and on a private test root
copy (sintranx 64fc3cf, `~/app-ue/logs-bas72-pm`). Both print `PRMAN-INFO-xxx:DATA ERRCODE 18` and `STOP 0`, then
`@`. All 76 calls are the same by kind and return address. SAME.

**FILE-MAN-EN-B00 (ND-10518B, floppy volume ND, md5 2d5f5a5e), 2026-12-23 (application lane).** Lane 2 on terminal 39
(a copy of nd100x's ND5000.IMG) and a private test root copy on sintranx 64fc3cf, both as SYSTEM, both with
(SYSTEM)UE-ERMSG-EN-B00:ERR from the test root (md5 f688f0a9). Without that file lane 2 prints `The error message
file: UE-ERMSG-EN-B is not available.` and ends, a set-up difference. With it both sides show `File Manager.
ND-10518B Press the HELP key!`, and all 136 calls up to ESCAPE are the same by kind and return address. SAME.

**SCREEN-DEF-KTOBE (ND-10013K patch floppy, md5 25e90904), 2026-12-23 (application lane).** The same set-up as FILE-MAN-EN-B00
(lane 2 on terminal 39, sintranx test root copy, SYSTEM). Both print the NORD SCREEN PICTURE banner and
`ILLEGAL TERMINAL TYPE FROM SINTRAN` with the terminal-type menu, take RETURN, print `ND-NR: 10013K, 01-01-83` and
`READY`, and ESCAPE gives `USER BREAK AT 100070B` on both. The first 844 calls are the same by kind and return
address; sintranx's one call more is the 1B read that was waiting when ESCAPE came. SAME.

**SIMDEBUG-O (ND-10058O floppy, md5 dc059873, 58378 bytes), 2026-12-23 (application lane).** Same set-up as
FILE-MAN-EN-B00. Lane 2 loads and runs it: `Illegal file name`, `LINE 0`, the prompt `*`, and on ESCAPE `Exit Simula
debugger` and `@`. sintranx 64fc3cf does not start it: `Could not load the :PROG file - not running. Bank1 needs words
000000B to 070405B; the file ends at word 070405B, 1 words short.` No MON call is made, so there is nothing to
compare call by call. The refusal is in the program loader, not in a MON call: routed to the core lane. How the
loader counts the file's words against its 58378 bytes is not read. Log `~/app-ue/logs-bas72-ca/SIMDEBUG-O-*.LOG`.

**S-LOAD-O (ND-10058O floppy, md5 58dd7cc4), 2026-12-23 (application lane).** Same set-up as FILE-MAN-EN-B00.
Both print `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK` and `PLEASE GIVE THE :PROG FILE NAME:`
twice, and ESCAPE gives `USER BREAK AT 2176B` on both. The calls are the same by kind and return address, except
that sintranx lists two 1B calls (#37 and #73) that lane 2 does not. Those are sintranx's log entries for a 1B that
waited for input (`return waits, the call is made again after the wait`), each followed by the same call made again.
Lane 2's trace shows only one entry for each such read. SAME.

**FORTRAN-100-E00 (ND-10191, floppy Fortran.img, md5 5fa3ac4c), 2026-12-23 (application lane).** Same set-up as
FILE-MAN-EN-B00. Both print `ND-100/NORD-10 ANSI 77 FORTRAN COMPILER - 203053E` and `FTN:` twice, and ESCAPE gives
`USER BREAK AT 2176B`. The calls are the same by kind and return address apart from two 1B entries on sintranx,
the same waited-read log entries as in S-LOAD-O. SAME as far as the prompt; no source was compiled.

**NOTIS-CALC (floppy ND-disk-00425, md5 4d4bf1b1), 2026-12-23 (application lane), NOT compared yet.** Same set-up
as FILE-MAN-EN-B00, with the program file alone. Lane 2 prints `F]R IKKE ]PNET NOTIS-CALC:HELP - NOTIS-CALC
AVSLUTTER` (its HELP file is not on the pack) and ends. sintranx prints `UE-ERRORMESSAGES not available - Contact
System Supervisor ERRCODE = 56B` and ends. Not one return address of sintranx's 112 calls is in lane 2's trace,
which is not explained yet. Both are set-up gaps; a fair run needs the floppy's other files on both sides.

Not run this round: PED-ENG-J:BPUN, LED-FORTRAN-A01, BACKUP-SYSTEM-B:BPUN. NOTIS-DRAW-B is to be rerun when the
build with ndmonlib af4c373 (257B short names) is in. Logs: `~/app-ue/logs-9` to `logs-11`.

### Round 5 (sintranx 45bf843, ndmonlib 31b1902, 2026-12-22)

- **PED's 'DDBTABLES-C :VTM' FILE DOES NOT EXIST is real behaviour.** Lane B, lane 2: with the
  DDBTABLES-C11:VTM file deleted, PED prints the same two lines, then "2 lines read" and PED:. With the file
  present, PED asks for the terminal type instead. The test root keeps DDBTABLES-C09 only under GAMES, and SYSTEM
  has no DDBTABLES-C* file (MON lane low read the root). So this is a test-root layout item, not a 50B defect.
  FILE-PATCHER prints the same line.
- **263B (MON lane high):** lane 2 also gives D=5 for terminal 44B, so the call is right. What remains open is
  why sintranx runs programs on a line of that type.

| Program | How far it gets | Stop | Routed to |
|---|---|---|---|
| PED-ENG-J:BPUN | the same as the :PROG version, up to PED: | none (the DDBTABLES line, as above) | - |
| LED-FORTRAN-A01 (ND-500) | terminal type 53, draws its screen, LED: prompt | none found | - |
| BACKUP-SYSTEM-B:BPUN | no output and not one MON call; ESC gives USER BREAK AT 1101B | NOT VALIDATED how lane 2 runs a :BPUN typed as a command | lane B (recipe 9) |
| FIND-FILE, LOOK-FILE-2244E, SORT-MERGE, BRF-EDITOR, INDX, DITAP | banner and first prompt (Filename:, >>, *, COMMAND:, DESTINATION FILE:) | none found up to the first prompt | - |
| CPU-TYPE | 262B, then 2B OutByte T=107B gives error 123B: "NOT OPEN FOR SEQUENTIAL WRITE" | 2B | MON lane low, lane B |
| GREP | waits in 1B for input | none found | - |
| FIND-FILE with a name | given "GREP" at Filename:, it makes a 70B "LIST-FILE ()GREP,," call | LIST-FILES from an ND-100 program with no output file is not built; built since in ndmonlib e09aebf (probe M70LF, with a unit test; checked 2026-12-24), not run again here | MON lane low |
| FILE-MAN-EN-C00 | "ERROR 24 AT 1404; PRIVILEGED INSTRUCTION", no MON call before it | not compared with lane 2 | lane B |
| DEBUGGER | one 205B Debug call, then "ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS" | not compared with lane 2 | lane B |
| FINGER | "SLinit not ready, retrying in 10 s, status 20229", the same as lane 2; ESC breaks it (corrected in round 8) | no network service (network is parked) | - |
| CLEAR-DEVICE | asks for the logical unit number | my answer was not a unit; sintranx said that form is not built | core lane, rerun needed |

Not run: NEW-USER-F05 and the other SYSTEM :PROG files (148 in all). Logs: `~/app-ue/logs-12` to `logs-14`.

**Lane B, recipe 9 (lane 2):** CPU-TYPE ("NOT OPEN FOR SEQUENTIAL WRITE"), FILE-MAN-EN-C00 (ERROR 24 at 1404) and
DEBUGGER (ERROR 14 at 7, PAGE NO. 100) print the same on real SINTRAN, so they are real behaviour. GREP alone
prints nothing on lane 2 either. BACKUP-SYSTEM-B:BPUN gave "RT-DEBUGGER ALREADY IN USE" there, but it ran right
after DEBUGGER; a run on its own is pending.

### Round 6: more SYSTEM :PROG files (same build, 2026-12-22)

One fresh root copy per batch, each program started at @ and left with ESC. "Prompt" means it printed its first
question and waits in 1B.

| Program | How far it gets | Stop | Routed to |
|---|---|---|---|
| NEW-USER-F05 | banner, "New-User :" prompt | none | - |
| NEW | "You are now entered as user SYSTEM", ends with 0B | none | - |
| INSTALL-ADA-A00, INSTALL-UNIQ, INST-BASY-I05 | their install text and first question | none | - |
| INSTALL-GAMES-NO, UE-INSTALL-C | copy from the floppy user: "DIRECTORY NOT ENTERED", then end | no floppy mounted (expected) | - |
| UE-INST-C07 | "Undefined variable referenced ^@RELEASE-DIRECTORY <cpu>", then "DIRECTORY NAME:" in 317B | NOT VALIDATED whether `<cpu>` is set on lane 2 | - |
| INSTALL-DS-D | floppy copy fails (no floppy) and leaves an empty DS-XCOM-A06:PROG, then starts it: "Cannot open the program file: the file is empty" | follows from the missing floppy | - |
| NMN-INSTALL | "Klarte ikke } }pne DINDX:DAT" (as shown; 7-bit Norwegian), ends | the file is not in the root (NOT VALIDATED on lane 2) | - |
| INSTALL-FH-C01 | 10 calls, then 321B UEAdministrator function 7 | "after a program that ended neither by 0B, 65B nor a user break: not measured" | MON lane high |
| INSTALL-TLX-B01 | 34B, 312B, 33B in a loop (835 534 calls in 2 min); prints nothing, the same as lane 2; ESC breaks it (corrected in round 8) | none: real behaviour | - |
| INST-BG-500-C02 | 33B in a loop (49 305 calls), ESC stops it (USER BREAK AT 5401B) | none: lane 2 also prints nothing and breaks on ESC | - |
| FM-SIN-EN-C01 | "PROGRAM STARTS AS 1-BANK", then 34B, 33B, 27B, 323B SegmentOverlay ok, and back to the start, forever | 323B does not change what runs | MON lane high |
| INST-ENCRYPT-A01, K2, SNPCAL | "WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK", then no MON call (K2: one 33B); ESC gives USER BREAK (K2 at 303B, SNPCAL at 134204B) | the same shape as BACKUP-SYSTEM-B:BPUN; NOT VALIDATED on lane 2 | lane B, core lane |
| SERVER-ADM | 5 calls, then 122B ReserveResource | "this device, part or wait flag was not measured"; built since in ndmonlib e09aebf (checked 2026-12-24), not run again here | MON lane low |
| S3-CONFIG-E01 | terminal type question | none | - |
| MULTI-FUNCTION | prints the machine ("Sintran-III VSX-500 L-version, generated 88.12.16"), ends | none | - |
| FILE-HANDLER-C00 | its form screen, waits | none | - |
| ECHOMA | "ESINI (SLINIT) FAILED, -STATUS -20229", ends | the same socket start-up as FINGER | core lane (with FINGER) |
| IDB-XREF | "Error when connecting to DBSERV input port" | needs the SCOPS database server (XMSG), not run here | - |
| DESCRIBE-PG-K03, REGISTER-PG-K01 | "Missing text 2177D in NORTX-SEM", end | NOT VALIDATED: root file or real | - |
| AIM | not loaded: "Bank1 needs words 0 to 25260B; the file ends at word 11400B" | the root's AIM:PROG is short (copied by length) | root item |
| TCCOM | XMSG calls (200B), then 2B OutByte to file 2 in a loop (52 875 calls) | an XMSG program; not followed | - |
| ACCOUN-SERV.PROG | "ILLEGAL CHARACTER IN PARAMETER" (the name has a dot, my input) | none | - |
| CVS, BASIC, CONO, DCON, MERO, MTXT, FIL-EXTR-2232B, FILE-TEST-32, LOOK-AT-IDB, MATCH-IDB, PC-LINK, XCOM-L02, JEC-B00, Z, MAKEDRL-F02 | banner and prompt, or run to the end with 0B | none found | - |
| FLOTE | prints graphics bytes and ends with 0B | not checked | - |

Not run yet: about 80 of the 148 SYSTEM :PROG files (the OR-, PG-, TLX-, TELEFIX-, NFS-, IN- and compiler rows
already ranked above). Logs: `~/app-ue/logs-16` to `logs-22` (the loop logs are cut to their first lines).

**Lane 2 answers for round 6 (lane B, recipes 10 and 11):**
- INST-ENCRYPT-A01, K2, SNPCAL and BACKUP-SYSTEM-B:BPUN (run alone) print the same 1-BANK warning, or nothing,
  and wait silently, as on sintranx. ESC gives a USER BREAK; the address differs, which only shows where each was
  when stopped. So this is real behaviour.
- FM-SIN-EN-C01: the same warning, then nothing, and ESC brings neither a USER BREAK nor @ on lane 2 either.
- DESCRIBE-PG-K03, REGISTER-PG-K01 ("Missing text 2177D in NORTX-SEM") and PG-MAIN-NO-K66 ("NO SUCH SEGMENT NAME")
  are the same on lane 2. The pack has no NORTX* file.
- **Corrected (round 8): INSTALL-TLX-B01 and FINGER do break on sintranx.** My earlier "ESC never stops it" came
  from waiting only about 2 s after ESC. With a 20 s wait, ESC gives USER BREAK within 1 s on sintranx too
  (INSTALL-TLX-B01 at 2025B, FINGER at 72606B, INST-BG-500-C02 at 104057B), as on lane 2. The core lane found the
  same with its own runner. The addresses differ from run to run.
- FINGER's and ECHOMA's SLinit -20229 is the same on lane 2 (no network service on the bare pack).

### Round 7: OR-, PG-, TLX-, TELEFIX- and IN- programs (same build, 2026-12-22)

| Program | How far it gets | Stop | Routed to |
|---|---|---|---|
| OR-MAIN-EN-C00 | terminal type question | none | - |
| OR-MAIN-C00 | 50B AD-SETUP:DATA gives 56B, "NO ROUTINEERROR HANDLER, ERRETURN=000056B" | the file is not in the test root | root item |
| OR-ADUTILITY, -COMMAND, -DISPLAY, -EDITOR, -INVEDIT, -JULIE (-C00) | 34B, 33B, 27B, 323B in a loop, the same shape as FM-SIN-EN-C01 | parts of OR-MAIN; they hang on lane 2 too. ADUTILITY and JULIE do not break in 20 s on either side; the other four break on sintranx | - |
| PG-MAIN-NO-K66, PG-BATCH-1-K66 | 322B asks for segment PGPAGIN, gets "not found": "NO SUCH SEGMENT NAME" | the same on lane 2 | - |
| TLX-SERVICE-B01 | "TELEX INITFILE DOES NOT EXIST, CREATING INITFILE", asks for the line device number | none | - |
| TELEX-EN-LOC-B01 | terminal type question | none | - |
| TLX-RP0-B00 | NOTIS-RP banner, "NO SUCH SEGMENT NAME" | the same segment kind as PG (NOT VALIDATED on lane 2) | - |
| TELEFIX-A-RECE-C | prints "--EXIT--" and waits in 1B | none found | - |

Not run this round: the PG- part programs, OR-UTILITY, TLX-RP1, TELEFIX-A-TRAN, the IN- programs, the NFS- programs
(network is parked) and about 30 single programs. Logs: `~/app-ue/logs-23` to `logs-25`.

**Lane B, the same programs on lane 2 (batch 1 of 2; name, 15 s, HELP, ESC):**
- The OR- part programs (ADUTILITY, COMMAND, DISPLAY, EDITOR, INVEDIT, JULIE) print nothing, and ESC brings no @
  within 10 s on lane 2. So the loop is real. Only the break differs: sintranx breaks four of the six.
- OR-MAIN-C00, PG-BATCH-1-K66, INST-ENCRYPT-A01, INST-BG-500-C02, INSTALL-ADA-A00 and the floppy installers behave
  the same as on sintranx.
- **Three rows differ, NOT VALIDATED why:**
  - OR-MAIN-EN-C00: lane 2 is back at @ at once with nothing printed, while sintranx asks for the terminal type;
  - INSTALL-FH-C01: lane 2 prints a TERMINAL-STATUS listing and "If anyone is using or has just used the File
    Handling system ...", then @, while sintranx stops at 321B function 7 (MON lane high has it);
  - INSTALL-UNIQ: lane 2 prints "Illegal user name ^ENTER def_user" and later "The user DIALOG-SYS must be
    created", while sintranx lists the directories and asks for one. The pack's users differ from the test root's,
    so this may be the user list and not a defect.
- Network rows, recorded only (network is parked): NFS-FSTAD-A00 "Terminal access not running", NFS-PLACE-*
  "NO SUCH USER NAME IN MAIN DIRECTORY".

**NOTIS-DRAW-B on ndmonlib af4c373 (sintranx 7dce522):** the 257B call for UE-ERMSG-EN-C:ERR now answers 255B, as
on lane 2. The program goes on further than before:
- it opens the file and draws its screen (about 100 output calls);
- then it waits in a SuspendProgram loop (104B, D=030155B), with no key typed;
- after about ten rounds it prints "Exit from NOTIS-DRAW" and ends with 0B.

It made nine XMSG calls (200B) early on; these are recorded only, since XMSG work is parked.
**Lane B, recipe 12:** on lane 2 it also exits by itself about 10 s after the answer 53. Before that it draws
"SORRY! THIS IS NOT A TERMINAL WITH A GRAPHIC OPTION". sintranx's call log carries the same SORRY box text
(OutString calls #180-#203). So NOTIS-DRAW-B now behaves as on lane 2. The only difference left is the screen codes
(ANSI on sintranx, TDV on lane 2), the open NOTIS item. Log: `~/app-ue/logs-26`.

### Round 8: the rest of the SYSTEM :PROG files (sintranx 7dce522, ndmonlib af4c373, 2026-12-22)

| Program | sintranx | Lane 2 (lane B) | Result |
|---|---|---|---|
| OR-UTILITY-C00, PG-BATCH-2/-3, PG-EDITOR, PG-JULIE, PG-PAGINATE, PG-UTILITY (-K66), TLX-RP1-B00 | print nothing, loop on 34B/33B/27B/323B; PG-UTILITY breaks on ESC within 1 s | print nothing, HELP not echoed, no @ within 10 s | same (part programs) |
| TELEFIX-A-TRAN-C, TELEFIX-A-RECE-C | 71B DisableEscape, then read keys; my ESC presses were taken as input, and the program then ran a 70B LOGOUT ("--EXIT--") | nothing printed, no @ within 10 s | same start; what the keys do was not compared |
| IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02 | "^callfile (21xxxx:f)in-:init", DIRECTORY NOT ENTERED, @ | the same | same |
| IN-HUFFMAN-D00 | "Usage: HUFFMAN <PACK/UNPACK> ..." | the same | same |
| 210636C00-IN-EN | AD ORDER install banner, waits in 317B | not run | works up to its question |
| 210733C00-IN | 321B UEAdministrator function 7 not measured | not run | stop, MON lane high (with INSTALL-FH-C01) |
| ADA-INST-DD-A00 | "Initialising.....", then sintranx: "program name: not done: a program name with a user that is not there (not measured)" | not run | stop, core lane |
| ACC-S-32/48 | NO SUCH FILE NAME (65B) | not run | NOT VALIDATED |
| AD-PROD-C00 | NO ROUTINEERROR HANDLER, ERRETURN=000056B | not run | NOT VALIDATED (likely the missing AD setup file, as OR-MAIN-C00) |
| MELD-LINKER, NORA-LINKER, DATABASE-GENERAT, PICASSO-LINKER | PICASSO-DABAS:DATA: NO SUCH FILE NAME | the same (lane B, round 46 rows) | same |
| P-BACKUP-SERV-I | "(050011) Illegal execution mode", "Stopping", @ | not run | NOT VALIDATED |
| SIMPLE-MAIN | NO SUCH SEGMENT NAME | not run | the PG segment kind, NOT VALIDATED |
| BEREGNING | "=== TERMINAL TYPE UNKNOWN ===" | not run | NOT VALIDATED |
| ER-S3WD-MANA-D01 | banner, then 65B ends it | not run | NOT VALIDATED |
| UTBILDNING, STOP-OSEBERG | COSMOS CONNECT-TO (X704 unknown; script question) | - | network, recorded only |
| ECHOPL, ECHOUD | SLinit status 20229 | the same as FINGER/ECHOMA | same |
| ACC-CONV, ASSEMBLER-500, COB-GEN-C00, DRAW-PDRIVER-B04, E-FORTRAN-100, ER-S3WD-LOG-D01, FILE-TEST-48, FILE-TEST-H, FONTLOAD, INIT-DATA, MAC-1415C, MAC-1628C, ND-500-MON-J, NORA-FRANZ-LINK, NPL-1896D, NRL-1935L, P-BACKUP-25I, PICASSO-COMPILER, PLANC-GEN-A00, S3CFG-COPY, SERVICE-PICDISP, NEW-SYSTEM, UE-RENAME-A01, UEER-RENAME-D00 | banner and first question, or run to the end with 0B | not run | works |

Not run: XMSG-COMMAND (XMSG is parked). Logs: `~/app-ue/logs-27` to `logs-31`.

### Summary: SYSTEM :PROG files on sintranx (all rounds of this lane, 2026-12-22)

| Result | Programs | Owner |
|---|---|---|
| Works (prompt or normal end) | the rest; not counted exactly (editors, BACKUP, COPY-FILE, compilers, FORTRAN with the 48-bit library, NEW-USER, the installers up to their floppy, the tools in rounds 5-8) | - |
| Same as lane 2 (real stop or real hang) | CPU-TYPE, FILE-MAN-EN-C00, DEBUGGER, PED's table message, the 1-BANK programs (INST-ENCRYPT-A01, K2, SNPCAL, BACKUP-SYSTEM-B:BPUN, FM-SIN-EN-C01), the OR-/PG-/TLX-RP1/TELEFIX part programs, INSTALL-TLX-B01, INST-BG-500-C02, DESCRIBE-PG/REGISTER-PG, PG-MAIN-NO/PG-BATCH-1, the IN- rows, the PICASSO-DABAS rows, FMAC-1920C, NC-A06's link, the SLinit rows | - |
| Differs from lane 2 | NOTIS screen codes (ANSI against TDV): WITHDRAWN, lane 2 sends `ESC [` too (MON lane high's trace; lane B's screens had `ESC [` removed by its tool) | - |
| | :BPUN files typed at @ are run (lane 2: NO SUCH FILE NAME); MON lane low reports no change needed, NOT VALIDATED by this lane | core lane, MON lane low |
| | OR-MAIN-EN-C00 asks for the terminal type (lane 2: back at @ at once). MON lane low, lane-2 call trace (SYSTEM, the root's OR-MAIN-EN-C00:PROG and UE-ERMSG-EN-B00:ERR put on the pack): the same first five calls, then 322B GetSegmentNo of the segment name at 060B ("OR...") comes back P+1, not found, and the program gives MON 0 (corrected by MON lane high: the trace line that said A 5B, D 3, T 12B, X 042312B was not the program's answer. The program's code, read in lane B's dump `~/laneB-keep/dump322-OR-MAIN-EN-C00.bin`, is 000375 SAA 3, 000376 MON 322, 000377 MON 0, so the P+1 return lands straight on MON 0, and the trace shows that MON 0 with A 177777B, D 047447B, T 0, X 2: the normal "not found", D T X unchanged. The [GRET] line (nd100x cpu_guest_mon_trace_return) prints whatever level-1 code first runs at the return address, without checking that it is the same program; the same four values show in all three runs and in WP-PRINT-N09, and 042312B is in S3CP. Any finding read from a [GRET] line needs checking again; the core lane has the trace fix. With OREDITO loaded the next call is 323B at P=304, so that run got the skip; probes M2SGV and M2SGW find the name in both page tables); on sintranx the same 322B gives skip, A 202B (the test root has the OR segments). So the difference is the test root, not a call: lane 2's pack has no OR segments loaded. A fair compare needs the OR install (210636C00-IN-EN) run on lane 2 first | test root / application lane |
| | INSTALL-FH-C01 and 210733C00-IN stop at 321B function 7 (lane 2: INSTALL-FH-C01 prints a TERMINAL-STATUS listing) | MON lane high |
| Stop, not compared with lane 2 | SERVER-ADM 122B (MON lane low reports fixed in e09aebf), FIND-FILE 70B LIST-FILES (the same), ADA-INST-DD-A00 program name with a missing user (core lane), SINTRAN-SERVICE-PROGRAM and CLEAR-DEVICE (core lane), the single NOT VALIDATED rows of round 8 | as named |
| Root items | AIM:PROG short, AD-SETUP:DATA, DINDX:DAT, DDBTABLES-C only under GAMES | test root |
| Network, recorded only | NFS-*, TCCOM, IDB-XREF, UTBILDNING, STOP-OSEBERG, NOTIS-DRAW-B's XMSG calls, (TCP-IP)TCPP-D02 (lane 2 makes no 125B: it talks XMSG to *TCPDSERVER and waits in an XMSG call, lane B recipe 17; sintranx's 125B end comes from XMSG being parked) | parked |

Round 8 NOT VALIDATED rows, now run on lane 2 by lane B (recipe 13):

- Same as on sintranx: ACC-S-32-203900A, ACC-S-48-203899B, AD-PROD-C00, P-BACKUP-SERV-I, BEREGNING.
- SIMPLE-MAIN: also the same. sintranx makes 26 2B calls before the NO SUCH SEGMENT NAME, which is the length of lane 2's "This is the main program" plus CR LF. The calls were counted; the bytes were not read one by one.
- ER-S3WD-MANA-D01 differs. On sintranx, 331B (A=66B, T=117000B) returns error 106160B and a 65B ends the program. Lane 2 prints "WD-MAN: " and a warning naming SEC 117000B, then waits for input. Sent to MON lane high.

### Round 9: the programs of the other users in the test root (2026-12-22, af4c373)

How these were run:

- The build was ndmonlib af4c373 / sintranx 7dce522.
- Each program was typed as `(USER)NAME` by SYSTEM, on a fresh root copy.
- Each was given 5 s, then ESC, then up to 20 s for USER BREAK or @.
- When a program did not come back to @, sintranx was restarted for the next one.
- Logs: `~/app-ue/logs-32` (UTILITY), `logs-33`/`logs-34` (ND-OPERATIONS), and `logs-35` to `logs-41` (USER-ENVIRONMENT, CVS, ADV-ENG, OTS-CRS-SOURC-1, TCP-IP, X25-NETWORK, and the users with one or two programs).
- Not run: COS-* and XMSG-* of UTILITY (network, parked), BACKUP-H06, BACKUP-SYS-I05, PC-FT-B00, OEC-EDIT/OEC-SERVER/SSY-PSHA/SSY-SERVER/VISI-SERVER, FM-SIN-NO-C00, and GAMES, NO-GA and NOTIS (not reached in this round).

| Result | Programs | Owner |
|---|---|---|
| Asks for its first input, ESC gives USER BREAK | the terminal type menu (FILE-MAN-NO-C00, OEA-, OEC-MAIN, OEF-, OEP-, OES-MAIN, OEV-, SSY-MAIN, NDP-COMPILER-E, UE-FUNC-C03, UE-MEMAIN-C03, UE-RUN-C03), REMOTE2-B02, SNA-3270-SW-C032, TO-B06, XIN0001U-A00, ZST0001B, ZX-ALL, ENCOS-MON-II-B01, OE-REGIST-A00, DACBM, PREP2B, ADVENTURE, SKATTEJAKT, CODPRO, RSH-CLIEN-D01, X25-PRINTLOG-C00, COS-BAS-IN-E04, MINTAN, X-TEST, START-OSEBERG | none compared with lane 2 |
| Ends by itself with a message, not compared | BACKUP-SERV-I05 (Illegal execution mode, as P-BACKUP-SERV-I), MELD-CONF-BITMSK, PICDISP-01..22 (TAG-NAMES files not in the root), PO-PWRFAIL/PO-STOP, FTP-CLIEN, TELNET-CLIEN, X25-DIAG, X25P-DEMO-I/L, STIN-CONFIG, CAT, UE-MENU-C00 | - |
| Same as lane 2 (lane B, recipe 14) | OEB-FIRE1-A00 (NO SUCH SEGMENT NAME), ZSB0001 (USER BREAK AT 3616B), ERFAR-S (Unknown remote system name), and OWS-MAIN-B00, OEB-FIRE2-EN-A00, SSY-SECO-A05 (no text, ESC does not break). On sintranx these three repeat 34B, 33B, 27B, 323B from P=13B; lane 2's calls were not logged | - |
| Differs from lane 2 | OWS-UTIL-B00, OES-NEXT-A00: sintranx breaks at ESC, lane 2 does not (CORRECTED: no 22B/23B calls are made; the break is SINTRAN's own, and OES-NEXT took over 20 s in a rerun; see the evidence check below) | MON lane low (M129) |
| | XCL001FD: SAME (MON lane low, 2026-12-23). Round 10 had sintranx "424B ERROR CODE OUTSIDE RANGE" against lane 2 "132B NO FILE OPEN WITH THIS NUMBER". On sintranx 681c8d9 (ndmonlib 6171f51) both print the same bytes apart from the date: the echo, an empty line, the date and `132B`, `NO FILE OPEN WITH THIS NUMBER`, `1757B`, an empty line, `@`. The 132B is 74B SetStartByte on file 0, which is not open. Evidence: lane 2 raw `~/laneB-keep/qxcl/session.log` and trace `~/laneB-keep/xcl001fd-guest-mon-trace.txt`; sintranx `~/laneB-keep/mlow-sx-XCL/root/MON-LOG/XCL001FD-20261223-022554-T36-1.LOG` | none |
| | XBU0001R: sintranx stops at 315B function 12 (not built), lane 2 prints SYSTEM UNAVAILABLE and waits | MON lane high |
| | OEB-BCKUP-A00: corrected, the SAME as lane 2. Lane B's trace (recipe 16) and the sintranx log give the same answers: ESC read as input (1B A=33B), three opens giving 56B, and 64B with 56B, then 132B. The "three more lines" were only cut off by this lane's runner, which showed 3 screen lines. One small difference, NOT VALIDATED: lane 2 makes 341B (A=4 D=2) where sintranx makes a fourth 321B | - |
| Stop, lane 2 asked (recipe 15) | UE-PSERVER-C03 ILLEGAL MONITOR CALL at 105B, TCPP-D02 ILLEGAL MONITOR CALL at 125B | MON lane low |
| | UE-ST-LAMU-C01 ILLEGAL MONITOR CALL at 342B, TELNET-SERV-B05 315B function 12 | MON lane high |
| | WERRA-TEXT-PROC PRIVILEGED INSTRUCTION after one call, ADVENTURE-RAW waits in 50B, KERMIT and TPE-MON-100-B00 not broken by ESC | lane B first |
| Lane 2 answers (recipe 15) | UE-ST-LAMU-C01 the same (ILLEGAL MONITOR CALL 342). UE-PSERVER-C03 the same end, but lane 2 prints error status 56 where sintranx prints 73: MON lane low says the test root gives USER-ENVIRONMENT 0 pages, so 73B is right for this root. TCPP-D02: lane 2 shows no error and breaks at 102321B (recipe 17 traces it, MON lane low). TELNET-SERV-B05: lane 2 prints an SLinit error and "TELNET SERVER ABORTED" (MON lane high, the 315B function 12). KERMIT and TPE-MON-100-B00 print a banner and a prompt on lane 2, and ESC gives no @ there either | as named |
| WERRA-TEXT-PROC | Alone in a fresh sintranx it is the SAME as lane 2 (USER BREAK AT 120152B). Run straight after PICDISP-22 or PICDISP-12 on the same terminal, it stops with PRIVILEGED INSTRUCTION at 120312 (measured twice). Lane B ran PICDISP-22 then WERRA on lane 2: the SAME fault at 120312. So real SINTRAN also leaves something from the program before; no sintranx difference (logs-47, logs-48) | - |
| Not clear from the screen | UE-LOGIN-C03, UE-LOGIN-NO-B00 (15595 16B calls), FILE-MAN-PRI-B00 and UE-PMAN-EXT-C03 (the 27B/323B loop), UE-MEUTIL-C03/-NO-B01 (NO SUCH FILE NAME, then the loop), UE-PMAN-MAIN-C03, UE-PMAN-NO-B00 | NOT VALIDATED |

### Round 10: GAMES, NO-GA, NOTIS, the server programs, and the unclear UE rows (2026-12-22, af4c373)

How it was run: the same way as round 9, a 5 s wait (15 s for the UE rows). Logs: `~/app-ue/logs-42` (GAMES), `logs-43` (NO-GA), `logs-44` (NOTIS), `logs-45` (servers), `logs-46` (UE). Each log is cut to 3000 lines. COS-/XMSG- programs were not run (parked); their names are COS-CONN-TO-E02, COS-FA-SERV-E04, COS-FILE-TRA-E02, COS-FS-ADMIN-E02, COS-SPOO-SER-E02, COS-XFTRA-E02 and the XMSG- programs of UTILITY.

| Result | Programs | Owner |
|---|---|---|
| Plays or asks, ESC gives USER BREAK | GAMES: DIGGER-32/48-NO, DUNGEON, FIDO-32/48-NO, INVADERS, MACMAN-32/48-NO, MASTERMIND-32/48-NO, SKATTEJAKT, SVHA-ADVENTURE, TERRANOVA-32/48-NO, TRON-32/48-NO, VALLEY, XKATTEJAKT, YATZY; NO-GA: BONDESJAKK, BREAKOUT, FIDO-48-NO, FYR-LAUS, LABYRINT, LIST-RANKING; NOTIS: DRAW0-B04, DS-SUBSTITUTE, ID-SERVICE-B03, ID-SETLNG-1-B03, IR-SERVICE/IR-SPADOK/IR-UPDATE-SW-G03, NCALC-S1-SW-D03, NOTIS-BG-SW-B02, NOTIS-ID-B06N, TF-LIB-COMPRESS, TF-MAIN-N09; BACKUP-H06, BACKUP-SYS-I05; UE-PMAN-MAIN-C03 | none compared |
| Ends by itself with a message | LIMERICKS, MAKE-DUNGEON, GAMES ORM (VTM-ERROR VTCSCR 10053), SPILL-32/48 (FORTRAN RUN-TIME ERROR 56), STAR-TREK, BG-RAST-C04, ID-TSSERVER/ID-USSERVER-B03 (ERRETURN 123B), NOTIS-DS-SW-D04 (UE server 16962), PC-FT-B00, OEC-SERVER-A00 (database ISTRT), UE-PMAN-NO-B00 (65B) | none compared |
| Fault at the first instruction | NO-GA KALENDER: PRIVILEGED at 140351, 0 calls. Lane 2 gives the SAME (lane B). The file's start 124631B holds JPL I *+1 to 137650B, page 47 (136000-137777B) is all zero in the file and in memory, and the CPU runs through it to 162024B (IOT PIN 24) at 140350B | - |
| | NO-GA MACMAN-48-NO (PRIVILEGED at 162606, 0 calls) and MASTERMIND-48-NO (ILLEGAL at 64104, after one 34B), also when run alone; NO-GA DIGGER-48-NO ends after 3 calls. The GAMES copies of the same names run. The NO-GA files are longer and part from the GAMES files after 2-18 KB with the same header words. Bytes compared with the floppies (norskdata-software-archive): each NO-GA copy starts with the WHOLE file of floppy OSM, user GAMES, byte for byte (DIGGER-48-NO 29184, MACMAN-48-NO 22016, MASTERMIND-48-NO 41984, KALENDER 77312 bytes); the extra bytes after it are zeros for DIGGER and not zeros for the others (they look like the rest of the last page; NOT VALIDATED). The GAMES copies are the files of floppy ND-10624A, user FLOPPY-USER, byte for byte. So the NO-GA copies are genuine OSM originals, another build than ND-10624A. Lane 2 run asked (recipe 19) | lane B, then as the answer shows |
| Stop | DS-SUPPORT-D04 and BG-UI0/BG-UI1-EN-C04: "[STOP] OpenFileInfo (257B) ... on a file opened with an access other than 0 was not measured" | MON lane high |
| The 34B/33B/27B/323B loop from P=13B (as in round 9) | NOTIS BA-SEG1-D04, BG-PR1/2/3-EN-C04, BG-UI1/2, DRAW1/2/3-B04, ID-UTIL-B04N, IR-DB/IR-START-SW-G03, NCALC-S2-SW-D03, TF-UTIL-N09, WP-CMD/EDITOR/IO/RES-N09; OEC-EDIT-A00, SSY-PSHA-A05, FM-SIN-NO-C00; UE: FILE-MAN-PRI-B00, UE-PMAN-EXT-C03, UE-MEUTIL-C03. Some break at ESC, some do not. Already measured silent on lane 2, the same as sintranx: BA-SEG1-D04, DRAW1/2/3-B04, NCALC-S2-SW-D03, OEC-EDIT-A00, FM-SIN-NO-C00, FILE-MAN-PRI-B00 (lane-c-round13, core-round29); BG-PR1/2/3-EN-C04, BG-UI1/2-EN-C04, ID-UTIL-B04N, IR-DB/IR-START-SW-G03, TF-UTIL-N09, WP-CMD/EDITOR/IO/RES-N09 (lane-c-round10, -round14); SSY-PSHA-A05, UE-MEUTIL-C03, UE-PMAN-EXT-C03 (lane-c-round15). Their ESC answers differ in places (M129). Not yet run on lane 2, and in this round the screen did not show their own result: WP-MAIN-N09, WP-PRINT-N09, WP-SPOL-N09, IR-MAIN-SW-G03, IR-EDIT-SW-G03 (lane-c-round14 has it silent), DS-BACKUP-SW-D04 | MON lane low / high (M129); lane B for the rest |
| Five NOTIS programs alone (recipe 20) | sintranx, with the whole NOTIS folder and with the folder thinned to the one program (the same both ways): WP-MAIN-N09 "You must log in via USER-ENVIRONMENT"; WP-PRINT-N09 "SPRINT not started."; DS-BACKUP-SW-D04 "041102B: Unknown name (of server or system)"; IR-MAIN-SW-G03 the terminal type menu; WP-SPOL-N09 a call loop, broken by ESC. Lane 2 on a fresh boot: NO SUCH SEGMENT NAME for WP-MAIN, WP-PRINT and DS-BACKUP, back at @ for IR-MAIN, no break for WP-SPOL. The set-ups differ: the test root's SEGMENTS.JSON names reentrant segments as loaded (DS-BACKUP's 322B "BA1D" gets 153B on sintranx), the fresh lane-2 boot has none loaded. A lane-2 run with those segments loaded is asked (recipe 21). Logs `~/app-ue/logs-50`, `logs-51`. Where the segments come from: the section "Installed into the owner's root (2026-12-17)" above. The discs' own NOTIS load modes (DUMP-DRAW-B-100, BG-100-DUMP-C, DS-LOAD-SW-D04, WP-100-DUMP-N, IR-100-DUMP-G, NCALC-DMP-SW-D03) and OR-DUMP-EN-C00 were run as SYSTEM on the root, which wrote the present SEGMENTS.JSON (46 segments, 23 reentrant names, file time 2026-12-17 17:59, one minute after root-backup-20261217.tar, whose copy holds 2 segments). So they are tied to a real install, done the discs' way. On real SINTRAN a segment loaded with LOAD-REENTRANT-SEGMENT stays in the segment file through a reboot, so an installed NOTIS system has them; this rests on how the segment file works and was NOT measured here. Recipe 21 (load them on lane 2, then run) is the fair comparison | lane B |
| UE-LOGIN-NO-B00 (recipe 18) | sintranx and lane 2 both loop, but different loops: they part at the first 321B A=3 (sintranx skip, then 263B/16B/317B; lane 2 goes on to 341B A=3 D=2). UE-LOGIN-C03: lane 2 makes XMSG 200B calls to "*UEXPM" and 277 22B calls before its 1B wait, sintranx 48 calls; not lined up yet | MON lane high |
| NO-GA on lane 2 (lane B, recipe 19) | MACMAN-48-NO (PRIVILEGED at 162606), MASTERMIND-48-NO (ILLEGAL at 64104), DIGGER-48-NO (no text, back to @): the SAME as sintranx, with the test root's copies (md5 as above; the lane-2 pack holds none of its own) | - |
| Waits, ESC gives no @ in 20 s | NO-GA BACKGAMMON, CASTLE; DS-SERVICE-D04; SSY-SERVER-A05 (SPRINT server errors 174, 133, 0, 73), VISI-SERVER-A05 (in 267B); UE-LOGIN-C03 (terminal type menu); UE-LOGIN-NO-B00 (46948 16B calls in 30 s, a loop) | NOT VALIDATED, not compared |


### Round 11: the next ND-100 compilers (2026-12-22, af4c373)

Which compilers the test root has: FORTRAN, CC-100, PLANC-100 (A, B, C), GPM, DMAC, NPL, MAC, BASIC, E-FORTRAN, NC and NDP-COMPILER-E. There is no PASCAL, COBOL or SIMULA. Log `~/app-ue/logs-52`.

| Compiler | What was run | Result on sintranx | Owner |
|---|---|---|---|
| BASIC | `BASIC`, `10 PRINT 3*7`, `20 END`, `RUN`, `EXIT` | GREEN: prints ` 21`, READY, EXIT gives @ | - |
| MAC-1628C | `)9ASSM NAME:MAC,,"NAME:BRF"`, then `)9TSS` | GREEN when the source is written the way lane2-nd100.sh writes probes ()9BEG, the text, )9END, )9EOF, )LINE, CR LF line ends, even parity): the lane-2 probe tools/image/nd100-probes/MXCQ.MAC and the same 12-line test program both give `**** 000000 DIAGNOSTICS ****` and a :BRF file (log `~/app-ue/logs-53`). My first try had only `)FILL` at the end and CR line ends: MAC read past the end of the file (7B blocks 0-3, block 4 error 22B) and stopped with `I/O-ERROR NO SUCH PAGE`. That was my source, not sintranx; lane2-nd100.sh notes the same read-on without `)LINE`. Linked with BRF-LINKER-C01 (PROGRAM-FILE, LOAD, EXIT, as lane2-nd100.sh) and run (log `~/app-ue/logs-54`): PAPPMW prints `M` and returns to @, so MAC is GREEN end to end. The linker says "Brl message: No main entry" for both the test program and MXCQ; the programs still run. PMXCQ prints its four cases (01 N 56, 02 S 101, 03 N 3, 04 S 72); against lane 2 (commit fa08aa80b of the probe: 56B; made, 101B; 124B): cases 01 and 02 the same, case 03 differs (sintranx 1B gives N A=3, lane 2 124B), as expected, since the ndmonlib fix ff7d022 is not in af4c373 (git merge-base); case 04 is a skip on both (A on lane 2 not checked here). "No main entry" is also on lane 2: the raw session.log of the lane2-nd100.sh probe run M2QAC (`~/m2-l2q`) holds `Brl message: No main entry\r\n` after EXIT | MON lane low (03, fixed in ff7d022) |


### Round 12: the ND-500 C chain, NC-A06 to LINKER-B01 (2026-12-22, af4c373)

Source APPC5:C, 6 lines with no #include (`int main()` ... `printf("h=%d\n", h);` ... `return 0;`), even parity, CR LF line ends; the same shape as lane B's APPC2:C. A first try with `#include <stdio.h>` stops in the preprocessor ("can't find include file stdio.h"), as on both lanes before: the test root holds no stdio.h. Log `~/app-ue/logs-59`.

| Step | What was run | sintranx | Lane 2 | Owner |
|---|---|---|---|---|
| A | NC-A06 `compile APPC5:C,"APPC5:LIST","APPC5:NRF"` | GREEN: preprocessing, syntax, semantic check and code generation all ok; :LIST and :NRF made | the same (recipe 22) | - |
| B | NC-A06 `link APPC5:C,"APPC5:PROG"` | First stop: `[STOP] ExecuteCommand (317B): 'MODE,SCRATCH-00036:MODE,,': the command MODE is not built through 317B` | NC writes the mode file and runs it; the mode's linkage-loader lines build no domain (recipe 22) | MON lane high (317B MODE) |
| C | the mode file's lines typed into LINKAGE-LOAD-H02 | not reached (no mode file was made, B stopped first) | no domain either way (recipes 22, 22a) | - |
| D | LINKER-B01: terminal type 2, `OPEN-DOMAIN "XA5"`, `LOAD APPC5`, `LOAD (SYSTEM)NC-LIB`, `LOAD (SYSTEM)CAT-LIB`, `CLOSE`, `EXIT`, then `XA5` | GREEN: the same load lines as lane 2 ("NC-LIB-A06.FROM.890116", "F64CAT-LIB-B06.FROM.890117"), the auto job's DEFINE-ENTRY/REFER lines, XA5:DOM made, and `XA5` prints `h=3`, "program APPC5 terminated" | builds and runs the same way (recipe 22b, "program APPC2 terminated") | - |

So the ND-500 C chain compiles, links and runs on sintranx by the LINKER-B01 path. The one stop is NC's own `link` command, at 317B MODE.

MON lane high: 317B MODE is not in ndmonlib dd52ac7 either (its 317B handler has no MODE case); queued there.

Include files for NC: the floppy catalogue holds no NC-A06 floppy and no header for it; the only `:H` files are CC-100's (floppy 10760A00-1, ND-10760 A00: 100-STDIO:H, 100-CTYPE:H and five more). On sintranx NC's only open before "can't find include file" is NC-A:INIT (56B, no such file). Where lane 2's NC looks (lane B, recipe 25, nd100x with the 128-character name log, `~/laneB-keep/nc-names2-emulator-err.txt`): its seven 50B opens are NC-A:INIT, X:NRF, X:LIST, X:C, **(CAT-NC-500)STDIO:H**, X:LIST, X:C, then MON 0. So the include file is user CAT-NC-500, file STDIO, type H, one place only; no catalogued floppy holds it. sintranx's NC makes NO open of (CAT-NC-500)STDIO:H: after X:C it makes 76B, 41B, 76B, 62B and the listing writes, then the error (`~/app-ue/logs-58`, NC-A06, calls #85-#119). That is a difference before the include open, NOT VALIDATED where; lane 2's calls in that stretch are asked.

PASCAL, COBOL, SIMULA in the catalogue: no PASCAL or SIMULA compiler. COBOL: COBOL-100-H00:PROG (floppy 10176H00-D, ND-10176 H00), COBOL-500-H00/J02 and COBOL-85-K01 (:PSEG, ND-10177/210177), COB-GEN-C00. COBOL-100-H00 was tried on a private root copy only (log `~/app-ue/logs-61`; md5 COBOL-100-H00:PROG bf078c01af1dca5f422848b9b508d2c2, COBOL-ERRORS-H00:DATA 5495521b6a5960af7bfe388b88cebfed): it starts ("ND-100 COBOL Compiler - ND-10176H"), HELP lists its commands, and `COMPILE APPCB:SYMB,"APPCB:LIST","APPCB:BRF"` on an 8-line program writes the listing and the BRF, then opens "(SYS)COBOL-100-H00:PROG" (50B) and gets 56B NO SUCH FILE NAME, and ends at 65B. Lane 2 (lane B, recipe 26, raw trace `~/laneB-keep/cobol2-guest-mon-trace.txt` line 10893): the same 50B at P=112602 (X=022233, the same name) answers skip, A=104B, so real SINTRAN takes "(SYS)" as SYSTEM and opens the file; sintranx's 56B is a DIFFERENCE (50B, MON lane low). After it lane 2 goes on (34B, 117B, many 131B) and then runs without calls at 131522B; ESC gives USER BREAK AT 131522B; its listing stops after line 8 with no summary. Why it stops there: not looked into. Adding COBOL to the test root is the core lane's call.

**COBOL-85-K01 on sintranx (application lane, 2026-12-23).** The lane-2 reference already exists: install with ND's
COPY-DOMAIN way (pack `~/lane2-packs/cobol500/COBOL500.IMG`), then compile, link and run of
`tools/image/nd500-probes/CIO1.COB` (planc-cobol-io-2026-12-01.md section 4, run 2026-12-02 on the binaries of that
day; not rerun now). sintranx 1b2a0e9 (ndmonlib 45b9967), private root copy with DEVICES.JSON kept, the pack's
SYSTEM files COBOL-85-K01:PSEG/:DSEG/:LINK, COBOL-85-LIB-K01:NRF, DESCRIPTION-FILE:DESC and EXCEPT-LIB-D02:NRF (from
USER-ENV-C02.IMG) put in SYSTEM, CIO1:COB (md5 d7a8882b):
- `ND COBOL` and `ND COBOL-85-K01` run ND-500-MON-J, which stops at its first call of that kind: `[STOP] N500M (60B)
  function 10B from an ND-100 program: this host runs no ND-500 domain for it` at P=146256 (A=000326 D=000077
  T=052100 X=000343; `~/app-ue/logs-bas72-cob`). This is the ND-500 hook the core lane is building (lane B's
  register dump); nothing new to route.
- `COBOL-85-K01` typed alone answers NO SUCH FILE NAME: sintranx starts an ND-500 program by name only from a :DOM
  file (NC-A06:DOM, PLANC-500-G00:DOM); COBOL-85-K01 is an old-format domain (:PSEG/:DSEG/:LINK and a DESC entry).
  `COBOL` alone starts the ND-100 COBOL-100-H00 (`ND-100 COBOL Compiler - ND-10176H`).
- So the first stop is the 60B 10B hook. The compile is not reached.

CC-100 with `#include <stdio.h>` (private root copy, logs `~/app-ue/logs-62`, `logs-64`): CC-100-A looks for the header as "(C-INCLUDE)100-STDIO:H", default type SYMB (its 50B, read in the call log). The test root has no user C-INCLUDE, so the open gives 47B and CC says "Can't find include file stdio.h". The header is on floppy 10760A00-1 (ND-10760 A00, image images/6265fdd3cb938a3cd0a6eb3fcd5f852a/ND-disk-00272.img.gz, user FLOPPY-USER): 100-STDIO:H, 1076 bytes, md5 f1b5caaeeadd2cd94869db96aee2ca18, with 100-CTYPE:H, 100-ERRNO:H, 100-FCNTL:H, 100-MATH:H, 100-SETJMP:H and 100-VARARGS:H beside it. A user C-INCLUDE made in the copy with CREATE-USER, and the file put in its folder by hand, gave 111B instead; that set-up was not complete (GIVE-USER-SPACE answered "not done: ... USERS.JSON has no ndfs.directory_pages_unreserved" (the screen line was cut off; the full key name is from the core lane, and the stop is on purpose: sintranx test_run.c checks it), and LIST-FILES (C-INCLUDE),, "NO SPACE IN DEFAULT DIRECTORIES"), so the 111B is NOT a measurement of a proper install. Adding user C-INCLUDE and its headers to the test root is the core lane's call.

ND-500 compilers in the test root: only NC-A06 (round 12) and PLANC-500-G00 (compile, LINKER-B01 link and run already equal to lane 2, in the compiler comparison section). No FORTRAN-500 or COBOL-500 in the root; COBOL-500-H00/J02 and COBOL-85-K01 are on floppies (:PSEG), not tried.

### Evidence check of the lane-2 comparisons in rounds 8-11 (2026-12-22)

Why: lane B's transcript tool drops `ESC [` sequences and CR, and this lane's runner (app-batch.py) judged a program by the last 6 screen lines and the ESC check by the last 3. So each comparison is marked by what it rests on. sintranx side: the text each program printed was rebuilt from the raw MON-LOG (every 2B OutByte, in order; the logs in `~/app-ue/logs-*`), not from the screen. Lane-2 side: "trace" is a guest MON trace kept in `~/laneB-keep`; "transcript" is lane B's cleaned transcript or its message.

| Row | sintranx evidence | Lane-2 evidence | Mark |
|---|---|---|---|
| OEB-BCKUP-A00 same; OR-MAIN-EN-C00 differs (322B); XCL001FD differs (424B against 132B); TCPP-D02; UE-LOGIN-NO-B00 and UE-LOGIN-C03 | raw MON-LOG | trace (`*-guest-mon-trace.txt`) | keep |
| PMXCQ cases 01-03; "No main entry" | raw MON-LOG / screen | probe commit fa08aa80b; raw session.log of M2QAC | keep |
| IN-CONV/IN-LINK/IN-NLL ("^callfile ... in-:init"), IN-HUFFMAN-D00 (Usage line), MELD-LINKER and the PICASSO-DABAS rows, ECHOPL/ECHOUD (SLinit 20229), OEB-FIRE1-A00 and SIMPLE-MAIN (NO SUCH SEGMENT NAME; SIMPLE-MAIN prints "This is the main program" first), ERFAR-S (Unknown remote system name X6XX), AD-PROD-C00 (NO ROUTINEERROR HANDLER, ERRETURN=000056B), P-BACKUP-SERV-I (DMA-SERVER (050011) Illegal execution mode), XCL001FD's text, UE-PSERVER-C03 (Error status 73) | raw MON-LOG, full text, rechecked | transcript | keep: plain text with no screen codes, so the cleaning cannot change it; lane B confirms from its raw logs |
| ER-S3WD-MANA-D01 differs | raw MON-LOG: the banner "ERS/SINTRAN III Watchdog Manager Version D01 March 22, 1990", then 65B; no "WD-MAN: " | transcript | keep |
| ZSB0001 "the same (USER BREAK AT 3616B)" | raw MON-LOG: sintranx prints " ZSB0001> Error in read" and a 64B before the break; the row did not say so (runner showed the last lines only) | transcript | RECHECK: does lane 2 print "Error in read" too |
| Programs that print nothing and loop or wait (the part programs, OWS-MAIN/OWS-UTIL/OES-NEXT/SSY-SECO, OEB-FIRE2, the NOTIS loop rows, TELEFIX); OWS-UTIL-B00 and OES-NEXT-A00 "break at ESC, lane 2 does not" | raw MON-LOG: no 2B, 22B or 23B output (counted). Rerun with the log end kept (`~/app-ue/logs-55`): OWS-UTIL and OES-NEXT make NO 22B or 23B call at all, only the 34B/33B/27B/323B loop; the end is SINTRAN's own break ("USER BREAK AT 0B" for OWS-UTIL, after 1 s; OES-NEXT gave no @ within 20 s this time and broke later, "USER BREAK AT 57B"). So the old "(22B, 23B)" was wrong, and OES-NEXT's ESC answer is not steady on sintranx | keep "silent"; CORRECTED: the ESC row rests on SINTRAN's break, not on 22B/23B; OES-NEXT's slow break is NOT VALIDATED and goes to MON lane low (M129) |
| ACC-S-32/48, BEREGNING, UE-ST-LAMU-C01, TELNET-SERV-B05, XBU0001R, INSTALL-FH-C01 | rechecked from the raw MON-LOG: ACC-S-32/48 open a file named "...R-PROG" (50B gives error 56B), then 65B ErrorMessage with A=56B, so SINTRAN's error 56 text ends them. BEREGNING prints with 4 22B OutUpTo8Bytes calls (the earlier rebuild took only 2B, so it looked silent; only BEREGNING of the compared rows uses 22B), then 0B. UE-ST-LAMU-C01: 342B, ILLEGAL MONITOR CALL 342 on the screen, as lane 2. XBU0001R and TELNET-SERV-B05: the sintranx [STOP] at 315B function 12. INSTALL-FH-C01 on af4c373 is CHANGED: it now prints the "If anyone is using ... File Handling system" banner and ends in ERROR 24 AT 24373; PRIVILEGED INSTRUCTION (the old 321B function 7 stop was on an earlier build); lane 2 prints a TERMINAL-STATUS listing, so it still differs | keep UE-ST-LAMU, XBU0001R, TELNET-SERV; ACC-S: lane B to confirm lane 2 gives error 56 too; INSTALL-FH: new stop (privileged instruction at 24373) for the core lane |
| KALENDER, MACMAN-48-NO, MASTERMIND-48-NO, DIGGER-48-NO | fault address from the dump/screen, 0-3 calls | transcript (fault line) | keep: a fault line holds no screen codes |
| WERRA-TEXT-PROC after PICDISP | screen (fault at 120312, measured twice) | transcript + `~/laneB-keep/werra-dump` | keep |
| Recipe 20/21 NOTIS rows | screen + MON-LOG | raw session.log (`~/laneB-keep/r21-*-session.log`) | keep. Recipe 21 (lane B): the first 24 of the 36 SEGMENTS.JSON lines load; from WPMAINN on, all 12 give "NO FREE SPACE ON THE SEGMENT FILES" (12 times in each raw log, read here). DS-BACKUP-SW-D04 now gives "041102B: Unknown name (of server or system)" on lane 2 too (in the raw log, read here): the SAME as sintranx, so its BA1D segment is the cause. WP-MAIN-N09 and IR-MAIN-SW-G03 are not tested (their segments did not load). WP-PRINT-N09 NO SUCH SEGMENT NAME although WPPRINN loaded: its 322B asks for WPMAINN (lane B read "WPMAINN'" in its data space at 60B, `~/laneB-keep/dump322-*.bin`; OR-MAIN-EN-C00 asks for OREDITO the same way), which had not loaded. WP-SPOL-N09 waits, the same as before. A run with larger segment files: DONE (raw `~/laneB-keep/segfil1b-session.log` and trace). With a second segment file made as in ND-30.003.7 section 3.3.3 (CREATE-FILE SEGFIL1:DATA,3000; SINTRAN-SERVICE-PROGRAM DEFINE-SEGMENT-FILE 1; RT-LOADER SET-SEGMENT-FILE 1), all 36 lines load, and on lane 2 DS-BACKUP-SW-D04, WP-MAIN-N09 ("You must log in via USER-ENVIRONMENT"), WP-PRINT-N09 ("SPRINT not started.") and IR-MAIN-SW-G03 (the terminal type menu) are the SAME as sintranx. WP-SPOL-N09 alone (raw `~/laneB-keep/segfil1c-session.log` and trace): on lane 2 it makes the same 34B/33B/27B/323B loop from P=13B (about 10000 rounds in 40 s), prints nothing, and ESC gives NO answer; sintranx breaks it at ESC. So it joins OWS-UTIL, OES-NEXT and PG-UTILITY: lane 2 does not break these loops at ESC, sintranx does (MON lane low, M129) |


Lane B reran the transcript-only rows on fresh boots with the raw session.log kept (`~/laneB-keep/raw-<program>-session.log`; no ESC byte in any of them, so the cleaning removed nothing). Against the sintranx raw MON-LOG:

| Program | Lane 2 (raw session.log) | sintranx (raw MON-LOG) | Mark |
|---|---|---|---|
| ZSB0001 | " ZSB0001> Error in read", "END OF FILE", USER BREAK AT 3616B | the same line, then 64B with A=3 returning to 3616B, then the break | same (the printed text of 64B A=3 not read on sintranx) |
| ACC-S-32 / -48 | NO SUCH FILE NAME, error device "File-system error / No such file name" at BAK01.66154B / 66164B | 50B error 56B, 65B with A=56B, at 66154B / 66164B | same error and place |
| AD-PROD-C00, ERFAR-S, SIMPLE-MAIN, OEB-FIRE1-A00, P-BACKUP-SERV-I | the texts in the table above | the same texts | same |
| BEREGNING | "=== TERMINAL TYPE UNKNOWN ===", @ | the same text, from its four 22B calls (bytes in A, D, L, X) | same |
| ER-S3WD-MANA-D01 | banner, "WD-MAN: ", a WARNING naming SEC 117000B, waits | banner, then 331B error and 65B | differs (with MON lane high) |
| OWS-MAIN, OEB-FIRE2, SSY-SECO, OWS-UTIL, OES-NEXT | no byte at all, ESC gives nothing | no output; OWS-UTIL and OES-NEXT break at ESC (SINTRAN's break) | differs for OWS-UTIL and OES-NEXT only |
| UE-ST-LAMU-C01 | ILLEGAL MONITOR CALL 342 | the same | same |
| UE-PSERVER-C03 | "Cannot open the error message file: UE-ERMSG-EN-D:ERR", status 56, then ILLEGAL MONITOR CALL 105 | "Make free(IS75B)-pool on user USER-ENVIRONMENT", status 73 | differs in text; the cause named before (the test root gives USER-ENVIRONMENT 0 pages; the lane-2 pack has no UE-ERMSG-EN-D) is NOT VALIDATED as the whole story. **Out of date (2026-12-24):** this was before USER-ENVIRONMENT got its pages and the EN-D00 message file; the current state is the UE-PSERVER-C03 row of the later lane-2 table (same lines as lane 2, the block printed) |
| MACMAN-48-NO, MASTERMIND-48-NO, DIGGER-48-NO | ERROR 24 AT 162606 PRIVILEGED; ERROR 24 AT 64104 ILLEGAL INSTRUCTION; straight back to @ | PRIVILEGED at 162606; ILLEGAL at 64104; ends after 3 calls | same |
| KALENDER | rerun with the :PROG (md5 878bfd89..., 77824 bytes): ERROR 24 AT 140351; PRIVILEGED INSTRUCTION | PRIVILEGED at 140351 | same |

Recipe 22 (lane B, raw `~/laneB-keep/ll-run-session.log`): NC-A06 on lane 2 writes SCRATCH-00001:MODE (201 bytes: @LINKAGE-LOADER, SET-DOMAIN,"APPC2:PROG",, OPEN-SEGMENT,"APPC2:PROG",,, LOCAL-TRAP-DISABLE,ALL, three LOAD-SEGMENT lines (SCRATCH-00001:NRF, (CAT-NC-500)NC-LIB-A, (SYSTEM)CAT-LIB-B), EXIT); after NC's exit there is no SCRATCH-00001:NRF. Typed into LINKAGE-LOAD-H02: SET-DOMAIN gives "Illegal character in parameter", OPEN-SEGMENT "FILE ALREADY OPEN/EXISTS ... Segment not available", the three loads NO SUCH FILE NAME / NO SUCH USER NAME (the base pack has no CAT-NC-500 user), EXIT to @; `ND APPC2` gives NO SUCH DOMAIN. So the run cannot answer step C yet; a rerun with the CAT-NC-500 files, CAT-LIB-B and APPC2:NRF in place, and a SET-DOMAIN without quotes, is asked. Step C stays NOT VALIDATED.

Recipe 22a/22b (lane B, raw `~/laneB-keep/recipe22-a-session.log`, `recipe22-b-session.log`, the base pack's own (SYSTEM)NC-LIB and CAT-LIB): Nll with SET-DOMAIN,APPC2, gives "No such (ambiguous) domain on the specified user", and every later line fails; no domain. Step D, LINKER-B01: it first asks the terminal type (answered 2; unanswered, it takes the next lines), then OPEN-DOMAIN "XA5", LOAD APPC2 ("Program: 153B P01 Data: 200B D01"), LOAD (SYSTEM)NC-LIB ("NC-LIB-A06.FROM.890116"), LOAD (SYSTEM)CAT-LIB ("F64CAT-LIB-B06.FROM.890117"), CLOSE, EXIT runs its "C Auto Job - Link/load part", makes XA5:DOM, and `ND XA5` prints "program APPC2 terminated". So on lane 2 the LINKER-B01 path builds and runs the domain; app-n5.py step D now answers the terminal type and loads the two libraries the same way. Whether NC's own short names (CAT-NC-500)NC-LIB-A and (SYSTEM)CAT-LIB-B are found: lane B is measuring it.

UE-LOGIN-NO-B00 on terminal 1 (sintranx "Log in on console", log `~/app-ue/logs-57`, T1 in the file name): the program loops 34B 312B 33B 71B 312B 321B 143B 312B 262B 143B 13B, the SAME cycle lane 2's trace shows on its terminal 1 (each call about 15200 times there). So on the same terminal the two agree; the earlier difference was the terminal (44B against 1), as MON lane high found. ESC gives no @ in 20 s on sintranx; lane 2's ESC answer not read.

INSTALL-FH-C01 alone in a fresh sintranx (`~/app-ue/logs-56`, dump `~/app-ue/dumps/INSTALL-FH-001.DUMP`): the same ERROR 24 AT 24373, so no carry-over. Lane 2 (lane B, recipe 24, raw session.log `~/laneB-keep/r-INSTALL-FH-C01-session.log`) gives the SAME ERROR 24 AT 24373; PRIVILEGED INSTRUCTION after the same banner. The one difference: lane 2 prints a TERMINAL-STATUS listing (" LOG.NO  USER ... TERM-STAT,,,,") above the banner, from the 317B call (the command processor prints it inside the call); sintranx prints none. So the fault is NOT a sintranx difference; the missing listing is (317B, MON lane high). The dump: P=24372B, the instruction 162140B IOT PIN 140. That word is in the file at word 24772B (the address plus 400B), so the program's own code is reached. The build lacks ndmonlib b4e3d25 (321B function 7) and aae1bfb/07fa17f (317B), core lane; rerun on the dd52ac7 build, and lane 2 asked for the same run (recipe 24).

### Compiler check, whole output line by line (sintranx d078182, ndmonlib 1920920)

Run in a fresh session, nothing else run first. Raw logs: ~/app-ue/logs-68. Each program's whole output is compared with lane 2's (recipes 27 and 28, raw session logs in ~/laneB-keep). Measured.

| Chain | Result | Output |
|---|---|---|
| BASIC | SAME | ` 21` |
| MAC-1628C + BRF-LINKER-C01 | SAME | `M` |
| FORTRAN-100-F02 | SAME | `  3`, `STOP 0` |
| FTN-2090I | SAME | `  3`, `000025 STOP    0` |
| CC-100-A + BRF-LINKER-C01 | SAME | `HELLO WORLD` |
| PLANC-100-A-I01 + BRF-LINKER-C01 | SAME | `HELLO, WORLD` |
| PLANC-500-G00 + LINKER-B01 | SAME | `HELLO, WORLD` |
| NC-A06 + LINKER-B01 | SAME | `h=3`, `program CKC5 terminated`, time lines (compared by their words, not the times) |

### NC `#include <stdio.h>`: where sintranx parts from lane 2

The first four calls after the X:C open are the same on both lanes: 76B, 41B, 76B, 62B. After that they differ:

- **Lane 2** (lane B's list): one 120B (`#   1 X:C`), 73B (file 0x40, 0x89), 73B, 117B, then the 50B open of STDIO:H.
- **sintranx** (raw MON log, logs-58 #90-#117): several 120B writes, the first 2048 bytes long and starting `#   1 AP`; then 73B twice on file 0x41 with 0405B, a 43B close, and the error text. There is no 117B and no STDIO:H open.

Sent to MON lane low. GUESS, NOT VALIDATED: the different line text comes from an earlier answer (41B or 62B).

### Application check, whole screen output line by line (sintranx d078182, ndmonlib 1920920)

Each program ran alone, in its own fresh sintranx with a fresh copy of the root. Its whole terminal output (the bytes sent to the terminal) was compared line by line with lane B's raw lane-2 session log. Raw logs: `~/app-ue/logs-70-*`, `logs-71-*`, `logs-72-*`.

How the comparison works:
- Lane 2 ran every program as a batch job. So lane 2 has no terminal, and the program's input is the rest of the batch file.
- Blank lines are dropped, and clock readings are masked.
- When sintranx gave no @ within 20 s, only the output before Claude's ESC is compared.
- The NOTIS lane-2 logs are the SEGFIL1 runs (all segments loaded): segfil1b-session.log, and segfil1c for WP-SPOL. On lane 2 those four NOTIS programs ran one after another in one session.

| Program | Result | Note |
|---|---|---|
| KALENDER, MACMAN-48-NO, MASTERMIND-48-NO (NO-GA) | SAME | ERROR 24 at 140351, ERROR 24 at 162606, ERROR 24 at 64104 |
| DIGGER-48-NO | SAME | nothing printed |
| BEREGNING | SAME | `=== TERMINAL TYPE UNKNOWN ===` |
| AD-PROD-C00, SIMPLE-MAIN, ACC-S-32-203900A, ACC-S-48-203899B, IN-NLL-XX-H02, ERFAR-S, OEB-FIRE1-A00, UE-ST-LAMU-C01 | SAME | |
| P-BACKUP-SERV-I | SAME | with the clock readings masked |
| OEB-FIRE2-EN-A00, OWS-MAIN-B00, SSY-SECO-A05 | SAME before ESC | nothing printed, no @ on either lane |
| OWS-UTIL-B00, OES-NEXT-A00 | SAME before ESC | Nothing printed. What ESC itself does differs: these break on sintranx, not on lane 2 (question 24) |
| WP-MAIN-N09, WP-PRINT-N09 | SAME | |
| IR-MAIN-SW-G03 | SAME before ESC | |
| WP-SPOL-N09 | SAME before ESC | Nothing printed. ESC breaks it on sintranx, not on lane 2 (question 24) |
| DS-BACKUP-SW-D04 | SAME before ESC | The program's two lines are the same. Lane 2's third line, `USER BREAK AT 171665B`, came from lane B's own ESC, so it is not compared |
| INSTALL-FH-C01 | DIFFERS only in the log number | The TERMINAL-STATUS listing now prints. Its first row shows log number 36 on sintranx and 1 on lane 2: sintranx's terminal is number 36, lane 2's is batch process 1. The rest is the same, up to `ERROR 24 AT 24373` |
| UE-PSERVER-C03 | DIFFERS, line 2 | sintranx: `Make free(IS75B)-pool on user USER-ENVIRONMENT`, status 73. Lane 2: `Cannot open the error message file: UE-ERMSG-EN-D:ERR`. Already known as a test-root difference (USER-ENVIRONMENT has 0 pages); lane 2's message-file line is a set-up difference too. Both lanes open the short name `UE-ERMSG-EN-D:ERR` (257B, 50B) and both get 56B: the test root has no EN-D version (it has EN-B00, EN-C09, SW-C09, SW-D00). On sintranx an earlier 50B (#4, `(USER-ENVIRONMENT)UE-LOG...`) has already given 73B, so the program prints that error first. On lane 2 the first error is the 56B, which is why line 2 differs. That lane 2's #4 succeeds is inferred from its output, not traced. The right message file is UE-ERMSG-EN-D00:ERR: it is on disk 1 (210518C03-SW-01D) of the same ND-210518 C03 set whose disk 2 (210518C03-XX-02D) holds UE-PSERVER-C03, and the set's installer UE-INSTAL-SW-C03:COM copies `UE-ERMSG-EN-D:ERR` into SYSTEM (line 1020). The file is 260096 bytes, md5 ad15fc0abd83f517f1c8b96f03892db4 (read from image a1fe302f here, the same as the core lane's). The core lane adds it from round 49. The 73B: the program's first call, 50B with T=2 on `(USER-ENVIRONMENT)UE-LOG-FILE:DATA` (not in the root, so it is created), answers 73B "No space in default directories". USERS.JSON gives USER-ENVIRONMENT 0 reserved and 0 used pages, beside 19 files. The installer (lines 674-697) needs 890 pages on that user for a complete install (+240 with UE-ME, +100 with the library), and has the operator run GIVE-USER-SPACE when they are missing. Sent to the core lane as a root item |
| ZSB0001 | DIFFERS, line 1 | sintranx's 2B calls on device 2 (T=2) write ` ZSB0001> Error in read` and answer ok, but the text never reaches the terminal. Lane 2 shows it. Sent to MON lane low |
| ER-S3WD-MANA-D01 | DIFFERS, line 2 | After the banner, sintranx's 331B (SEC 117000B) answers error 106160B and the program ends at 65B. Lane 2 prints the `WD-MAN:` prompt. Sent to MON lane high |
| WERRA-TEXT-PROC | NOT COMPARED | asked of lane B; no lane-2 session log kept (only `werra-dump`) |
| PICDISP-04, UE-MEMAIN-NO-B01, UE-RENAME-A01 | SAME | added in the second run (logs-73) |
| INSTALL-TLX-B01 | SAME before ESC | Nothing printed. Lane 2's only line, `USER BREAK AT 1016B`, came from lane B's ESC, so it is left out |
| UE-RUN-NO-B02 | SAME (set-up difference corrected) | Now compared with lane B's terminal-39 log, `t2-UE-RUN-NO-B02-term2.log`: nothing printed, back at @. sintranx is the same (logs-75). The first compare used the terminal-1 log, where lane 2 runs until it is broken. MON lane high and lane B found that only terminal 1 loops, and say it is because the 143B answer gives the terminal number. That reason is theirs and was not rechecked here |
| OR-MAIN-EN-C00 | DIFFERS (set-up) | sintranx shows the terminal-type menu. Lane 2 is back at @ at once, because lane 2's pack has no OR segments loaded (already known) |

Second run of the whole table (34 programs, `~/app-ue/logs-73-*`, logs-74 for the reruns): the same results as above for every earlier row.

### The real UE installer, C03 set (sintranx d078182, ndmonlib 1920920)

Set-up, made in a private root copy only:
- the floppy 210518C03-SW-01D (image a1fe302f) mounted with the MCP call `disc_mount` (FLOPPY-DISC-1 unit 0) and entered with `ENTER-DIRECTORY 210518C03-SW-01D,FLOPPY-DISC-1,0`;
- its UE-INSTALL-C01:PROG (md5 07f6c28ee9303b121dc8a2bf04b5cafd) and UE-INSTAL-SW-C03:COM (md5 9ad2fc574f92e4bbde8024ed209c9142) put into SYSTEM;
- USER-ENVIRONMENT given `ndfs.pages_reserved` 890, the installer's figure.

The run was `(SYSTEM)UE-INSTALL-C01`, terminal type 53, the defaults taken, and N to the reconfiguration question. Raw logs: `~/app-ue/logs-76-ueinst`.
- It prints FILE ALREADY EXISTS twice. The second part that runs is the root's own UE-INSTALL-C:PROG, the known root difference.
- It goes through the whole question list and past "Checking SINTRAN user USER-ENVIRONMENT ... Type RETURN when the UE system can be stopped". The earlier UE-AUTOMATIC-LOGIN stop no longer comes.

**The stop:** `[STOP] CallCommand (70B) ... the command LIST-RTOPEN-FILES (line LIST-RTOPEN-FILES (SYSTEM)TEMP-FILE-36D:TEMP) is not built here`, at P=076100. The installer line is UE-INSTAL-SW-C03:COM line 1588, `^@LIST-RTOPEN-FILES <TEMPFILE>`. The log's last call is #81, 317B ExecuteCommand.

Lane 2's answer is already measured (ue-installer-commands-lane2-2026-12-21.md section 1 rows 16-17 and section 4.5): to a file it writes the terminal text, `FILE NUMBER 000100 : (PACK-ONE:SYSTEM)PMA-ERS-BUFFER:DATA;1` with its CR LF lines, or only two empty lines once PROMAN has closed that file. Sent to MON lane high. **Blocked by question 31** (whether real-time programs have an open-files list), which is Ronny's to answer, so nothing is built until he does.

### NOTIS-IR past the terminal-type question (sintranx d078182, ndmonlib 1920920)

Run: `(NOTIS)IR-MAIN-SW-G03`, then terminal type 53, then `LOGOUT` at its `IR:` prompt. Fresh session; raw logs `~/app-ue/logs-77-notisir`. Lane 2 is lane B's `~/laneB-keep/notis-ir-lane2-transcript.txt` (IR segments loaded with IR-100-DUMP-G:MODE, then NOTIS-IR-SW-G, 53, LOGOUT).

The two lanes print the same, byte for byte in the visible text:
- after 53: the screen set-up codes `ESC Q`, `ESC [30;7;80l` and so on, then `NOTIS-IR-100 - Ver. G03 - 1987-11-01`, the column ruler, `16`, the Swedish `Formulärsdatabasen finns inte` (the form database does not exist) and the prompt `IR:`;
- after LOGOUT: `Okänt kommando` (unknown command), with LOGOUT shown in the command field.

So NOTIS-IR is the SAME as lane 2 as far as lane 2 was run. Going further needs NOTIS-IR's own commands, first making a form database. The local mirror lists the NOTIS-IR manual (ND-63.005.3, Norwegian, 1987), but only as an outside PDF, not a local copy. No lane-2 run goes past this point, so nothing beyond it can be compared yet.

### WP-PRINT's SPRINT, and NOTIS-IR's form database (sintranx d078182, ndmonlib 1920920)

**SPRINT is missing.** No floppy in floppies.json holds a file named SPRINT; the only match is USSPRINT:NRF on floppy UNIQUE (ND-211249), which is not that program. The test root has none either, and lane 2's pack prints the same "SPRINT not started." (segfil1b). WP-PRINT asks for SPRINT through MON 200B (XMSG), calls #45-#67 in `~/app-ue/logs-73-WP-PRINT-N09`. So it is also behind the XMSG park.

**BG-UI0-EN-C04 stops at MON 200B with the UE server (application lane, round 52, 2026-12-23).** A stop by name, blocked by the
XMSG hold. BG-UI0-EN-C04 parts from lane 2 at MON 200B in its talk with the UE server: sintranx's receive (T=040015B,
call #66) answers at once with a 52B-byte message, where lane 2 waits (A=000011 T=0) and gets the UE server's answer
later. The calls before it answer alike, apart from segment and terminal numbers (lane 2's trace does not show the file
calls). The first message sent (#64, "UEXPM ... NOTIS-DS") is the same on both. After this sintranx shows "No space in
default directories"; lane 2, logged in as NOTIS with the segments BGEN0C/1C/2C loaded by SYSTEM, shows "Cannot find
the BG-PRINTERS file on your user or on user SYSTEM". Logs: sintranx `~/app-ue/logs-bas72-sxbg/BG-UI0-EN-C04-20261223-010913-T36-1.LOG`,
lane 2 `~/app-l2/seg52-bgn/emulator.err` (transcript beside it).

**TF-MAIN-N09 stops at the NOTIS document open (application lane, 2026-12-23).** A stop by name, blocked by the XMSG
hold (question 25). Asked for a document (drawer NOTIS, no folder, document WP-EX-1-SW-N04, an example :TEXT file that
the NOTIS user has), both sides print "Open error for document NOTIS,,WP-EX-1-SW-N04:TEXT / RR: Unknown system / * Error *
in line 1 of (PACK-ONE:NOTIS)NOTIS-NTX-WP:INIT / Include request (^IN,xx;) ignored as document could not be read." and go
back to "Drawer name:": the SAME on sintranx 681c8d9 (`~/app-ue/tfx.txt`, logs `~/app-ue/logs-bas72-tfx`) and on lane 2
(`~/app-l2/tfsegb`, with the NOTIS segments loaded as in lane B's segfil1b, then a log-in as NOTIS). A new document name
(drawer TEST, DOC1) gives the same lines on sintranx. TF makes no 50B open for the :TEXT file; around the request it makes
200B XMSG calls (#257, #258, #498 on sintranx), so TF asks for documents by name, most likely from the NOTIS-DS document
servers (DSDS/DSBS), which stop at their first XMSG call under the hold. That the open goes to those servers is NOT
VALIDATED (the 200B messages were not decoded). Making a document in NOTIS-WP instead needs the UE log-in
("You must log in via USER-ENVIRONMENT"), which waits on the UE install.

**NOTIS-IR: the form database.**
- NOTIS-IR's own command table holds HJÄLP; at IR: it asks `Kommando:` and printed no text for DEFINIERA-FORMULÄR.
- ÖPPNA-DATABAS asks `Namn:`; RETURN gives `Databasnamn måste anges`; the name APPIR gives `Formulärsdatabasen finns inte`.
- DEFINIERA-FORMULÄR then gives `Otillåtet kommando`.
- The form database is made by (NOTIS)IR-SERVICE-SW-G3. Its menu says `FORMULÄR = Skapa eller utvidga formulärdatabasen`. FORMULÄR, S, RETURN (own user), RETURN (20 forms) print `Fil IR-FIELD:DATA / IR-REPORT:DATA / IR-PAGE:DATA / IR-NAME:DATA / IR-FORM:DATA har skapats och initierats` and `Formulärdatabas har skapats`. The files were made with MON 221B.
- NOTIS-IR started again still prints `Formulärsdatabasen finns inte`. Its 50B opens of `()IR-NAME:DATA` and `(SYSTEM)IR-NAME:DATA` with T=6 and T=7 now answer 112B and 114B (#127-#130; before the files existed, 56B).
- ndmonlib gives 112B and 114B for an INDEXED file opened with codes 6 and 7, as lane 2's probe MACC measured. Whether IR-SERVICE's 221B made the files contiguous on real SINTRAN (so that 6 and 7 open them) is NOT VALIDATED. Lane B has the same steps as a recipe.
- Raw logs: `~/app-ue/logs-78-irservice`.

### Round 47b's 22 "SINTRAN error" rows: who has each one (read 2026-12-22)

Every row was looked up in the measurement notes under docs/measurements; they were not run again and their raw logs were not reread, so each "same" below rests on those notes (recheck). None is unowned: 19 are the same as lane 2, 3 are owned elsewhere.
- **The same as lane 2 (not faults):**
  - ERROR 24 PRIVILEGED INSTRUCTION: ACCOUN-SERV-PROG, FILE-MAN-EN-C00 (round 5 rows of this page); FLOPPY-FU-1986F, MCOPY-HP-1650G, F32-MAC-1628C, DS-BDSEG-D04, DS-DDSEG-D04 (bpun-standalone-b3, mon36-lane2; FLOPPY-FU's 5072 is `IOX 303`, the DS- files are segment images, not programs); COP-VERIFY-H00, FLOPP-TO-WIN-E00, FLOPPY-MON-H01, WINCH-TO-FLO-E00, COS-TADADM (lane-b-round5).
  - ERROR 00 ILLEGAL MONITOR CALL 142: COS-FSART-E02, COS-COSP-VSX-E02, XMSG-XROUT-L03 (142b-lane2).
  - ERROR 14 OUTSIDE SEGMENT BOUNDS: DEBUGGER, DEBUGGER-F01 (core-round35, lane-b-round6).
  - TEST-REAL:DOM and BM-FILERE-B02:DOM: lane 2 refuses them the same way (core rounds 32-37).
- **Owned elsewhere:**
  - DMAC-1915E: question 32, MON lane low (dmac-f32-error24-lane2);
  - TCPP-D02: 125B, ndmonlib BUGS M144 (recipe 17);
  - UE-PSERVER-C03: a root item, the USER-ENVIRONMENT pages and the EN-D00 message file (core lane, round 49).

So round 47b's SINTRAN-error rows have no new item to drive.

**Recheck on sintranx d078182 / ndmonlib 1920920, each row alone in a fresh sintranx, against its raw lane-2 session log.** The rows were typed by full name as SYSTEM, the three COSMOS/XMSG rows also as UTILITY. Raw logs: `~/app-ue/logs-80-*`, `logs-81-*`.

| Row | Result | Lane-2 raw log |
|---|---|---|
| FILE-MAN-EN-C00 (1404), COS-TADADM (110211) | checked SAME | `~/lb5-work/l2-sy/session.log` |
| FLOPPY-FU-1986F (5073) | checked SAME | `~/lb5-work/l2-em/session.log` |
| MCOPY-HP-1650G (5725) | checked SAME | `~/lb5-work/l2-bp/session.log` |
| COP-VERIFY-H00 (11512), FLOPP-TO-WIN-E00 (60037), FLOPPY-MON-H01 (3), WINCH-TO-FLO-E00 (54214) | checked SAME | `~/lb5-work/l2-fu/session.log` |
| DEBUGGER (ERROR 14 AT 7, PAGE NO. 100) | checked SAME | `~/lb7-work/l2s2/session.log` |
| COS-FSART-E02 (ERROR 00 AT 20474, 142) | checked SAME as UTILITY. As SYSTEM, sintranx prints nothing and gives no @ in 30 s | `~/lb5-work/l2-ut/session.log` |
| COS-COSP-VSX-E02 (ERROR 00 AT 10261, 142) | checked SAME as UTILITY. As SYSTEM, sintranx gives ERROR 24 AT 67 | `~/lc4-work/l2-xr2/session.log` |
| XMSG-XROUT-L03 (ERROR 00 AT 21661, 142) | checked SAME (SYSTEM and UTILITY) | `~/lc4-work/l2-xr1/session.log`. Another lane-2 run, `l2-xr2`, gave ERROR 24 AT 116036 after other programs |
| F32-MAC-1628C | **differs**: sintranx ERROR 24 AT 145316, lane 2 AT 145622. This is the known parting point in dmac-f32-error24-lane2-2026-12-17.md | `~/lc10-work/f32-dap2/session.log` |
| ACCOUN-SERV-PROG (67402), DS-BDSEG-D04 (17505), DS-DDSEG-D04 (72235), DEBUGGER-F01 (ERROR 14 AT 7), TEST-REAL and BM-FILERE-B02 (FREE SEGMENT NOT FOUND) | no raw lane-2 log found; queued last with lane B | - |

So F32-MAC-1628C was wrongly in the "same" list above. With it, the count is 18 checked or claimed SAME and 4 owned elsewhere.

The COS rows as SYSTEM are not compared: lane 2 ran them as UTILITY. Whether real SINTRAN behaves differently as SYSTEM is NOT VALIDATED, and it is queued with lane B.


### Round 47b's "prints nothing" groups: DS-SUBSTITUTE checked (sintranx d078182, ndmonlib 1920920)

Every group in the table "Round 47b: the 86 prints nothing rows by their last calls" has an owner. The largest group still without a lane-2 answer ("not shown") is "2B/1B at the end, or waiting in 1B", 9 rows. Its first non-network program, (NOTIS)DS-SUBSTITUTE (md5 cf4889eb70bbf19b69e44314730a6ae9), was rerun as SYSTEM in a fresh session (raw MON log `~/app-ue/logs-79-dssub`):
- after the start it makes 34B and 143B, then 1B InByte on the terminal (A=1), which waits. Nothing is printed;
- the line ABC RETURN is read as four more 1B calls (A, B, C, CR), then it waits again. Nothing is printed;
- ESC gives `USER BREAK AT 24562B`.

Whether lane 2 also prints nothing and waits in 1B is not measured. Lane B has the same steps as a recipe, on a terminal, not in batch.

## F32-MAC-1628C: no monitor call before the stop; the program starts at 0 (application lane, 2026-12-22)

Order: find the last monitor call that is the same on both lanes and the first that differs. Lane C held
this row (lane table above); it is not in the lanes working now, so the application lane took it.

- **The start address** (read from `BPUN-FILES/F32-MAC-1628C.BPUN`, bit 7 taken off the preamble): the
  preamble is the paper-tape bootstrap, 38 numbers ending `... 146142 000000 125001 000000 164316`. The
  number after the first 125001B is 0, so LOAD-BINARY starts the program at **0**. The block after `!` is at
  145000B, 33000B words (to 177777B), checksum 170676B, action word 0. Lane 2's copy
  (`~/lc10-work/f32-dap2/back/F32-MAC-1628C.BPUN`) gives the same numbers. So this is the MAC-1415C case
  (`bpun-start-s98-2026-12-13.md` section 3): both lanes run whatever the terminal's memory holds at 0 to
  144777B, then reach the program's block somewhere.
- **sintranx makes no monitor call before the stop** (run, d078182 / ndmonlib 1920920, fresh root copy, SYSTEM,
  `LOAD-BINARY (BPUN-FILES)F32-MAC-1628C` first after start, `--mon-log`): the log
  (`~/app-ue/logs-82/LOAD-BINARY-...-T36-1.LOG`) holds the header and `ERROR 24 AT 145316; PRIVILEGED
  INSTRUCTION`, and no call line at all.
- So **there is no monitor call to name**: the two lanes part before the first one, in the words below
  145000B (or the registers) the program finds at 0. Lane 2's raw logs (`~/lc10-work/f32-dap2..4`) hold no
  call trace, so whether lane 2 makes a call before 145622B is NOT VALIDATED.
- **What is needed:** a lane-2 dump of the program's memory 0..200B and the registers at its first
  instruction (P=0, the program's page table), and the jump that enters 145000B..177777B. Asked of lane B.
  Nothing goes to the MON lanes from this row.

## P2-7 FILE-PATCHER with DDBTABLES-C11:VTM in SYSTEM (application lane, 2026-12-22)

- The file: `DDBTABLES-C11:VTM`, 28562 bytes, md5 12b4da75896d027466989627e1cb9a60, from the archive floppy
  8bfacec43c6a11c6686a4a83299381b4 (it also holds D11, E11 and G06). The catalogue lists C08, C09, C11 and C-B
  forms; C11 is the one the lane-2 pack holds (p2-3-to-p2-7-lane2-2026-12-20.md). Whether lane 2's copy has this
  md5 was NOT VALIDATED.
- Run (d078182 / ndmonlib 1920920, private root copy with that file put as `SYSTEM/DDBTABLES-C11.VTM`, SYSTEM,
  `FILE-PATCHER`, then ESCAPE; `~/app-ue/logs-83`): the 1-bank warning, the terminal type list, `What is your
  terminal type?`, then ESCAPE `USER BREAK AT 71121B`. That is the lane-2 output described in p2-3-to-p2-7 up
  to the question. No raw lane-2 log of FILE-PATCHER was found in the lane-2 work folders, so the comparison
  is with that document's text, not line by line.
- So P2-7 is the test-root layout item: (SYSTEM)DDBTABLES-C11:VTM is missing. Sent to the core lane to add.

## P2-4 CPU-TYPE: 2B to file 107B, never opened (application lane, 2026-12-22)

- sintranx call log (d078182 / ndmonlib 1920920, SYSTEM, terminal 36; `~/app-ue/logs-84`), all three calls:
  #1 262B GetSystemInfo (X=77B, 12 words written, skip); #2 2B OutByte A=270B (`8` with parity) T=**107B**,
  P+1 with error 123B; #3 65B ErrorMessage A=123B, return address 215B, and the program ends. The program makes
  no open call, so 107B is a file number it never opened. NOT OPEN FOR SEQUENTIAL WRITE is SINTRAN's text
  for 123B.
- Lane 2 prints the same line (lane B recipe 9 and p2-3-to-p2-7-lane2-2026-12-20.md, read from those pages,
  not from a raw log), then the Runtime System block `BAK01.215B` / `Not open for sequential write` on
  terminal 1, which there is also the error device.
- ndmonlib builds that block for the error device (mon_65B_ErrorMessage.c, filesystem_report). sintranx's MCP
  shows only one terminal (the user's, terminal 36). It printed `NOT OPEN FOR SEQUENTIAL WRITE`, `@` and nothing
  more, which is what lane 2's terminal 39 shows in Q65T. Where sintranx shows the error device's block was not
  found: not on that terminal, and not in the program's stdout/stderr log. NOT VALIDATED. Sent to the core lane.
- So no monitor call differs here: 2B and 65B answer as lane 2 does. Nothing goes to the MON lanes.

## Application lane on sintranx ae252fb / ndmonlib 5f106b1 (2026-12-22)

Build `~/m2-sxpin` (core lane, 12:05), root copy of `~/sintranx-test/root` with C-INCLUDE, UE-ERMSG-EN-D00,
USER-ENVIRONMENT's pages and DDBTABLES-C11/D11/E11. Logs `~/app-ue/logs-86` (compilers), `logs-87-*` (table),
`logs-88` (FILE-PATCHER); results `~/app-ue/r49-check.txt`, `r49-apps.txt`, `r49-fp.txt`.

- **Compiler check:** all 8 chains SAME line by line, NC-A06 + LINKER-B01 included.
- **FILE-PATCHER** from the test root itself now reaches `What is your terminal type?` (P2-7 closed by the root).
- **Application table, 34 programs:** 28 SAME, 6 differ. Real differences are unchanged: ZSB0001 (2B on device 2,
  MON lane low) and ER-S3WD-MANA-D01 (331B; ndmonlib 1495fd0 is not in this build, rerun when it is pinned).
  Set-up differences: INSTALL-FH-C01 (terminal 36 against 1), OR-MAIN-EN-C00 (no OR segments on lane 2's pack;
  sintranx now shows the terminal type list, since DDBTABLES-C11 is in SYSTEM).
- **UE-PSERVER-C03 moved:** with UE-ERMSG-EN-D00 there it gets past the error-message file, prints
  `UE P.SERVER: ISAM error in:` / `UP Isopf: Open User Profile Database` / `Error string: 99` /
  `000056B: No such file name`, then its 105B StopRTProgram from a background program gives `ERROR 00 AT 146252;
  ILLEGAL MONITOR CALL`, `105` (call log #235). Lane 2's only raw log (`~/laneB-keep/raw-UE-PSERVER-C03-session.log`)
  was taken without UE-ERMSG-EN-D and stops at `Cannot open the error message file`, so there is nothing to
  compare the new lines with. A lane-2 run with the same files is queued with lane B. Which file "User Profile
  Database" names was not read.
- Not in this build, so not rerun: ndmonlib 2669437 (321B fn 7), 1495fd0 (331B), f6946d9 (323B ERROR 16).

## COBOL-100-H00 on ndmonlib 5f106b1 (application lane, 2026-12-22)

Private root copy only (COBOL is not in the test root): COBOL-100-H00:PROG (md5 bf078c01af1dca5f422848b9b508d2c2)
and COBOL-ERRORS-H00:DATA (5495521b6a5960af7bfe388b88cebfed) from floppy 58a521d4453be26fbc367d46c63d7264 into
SYSTEM, and the 8-line APPCB:SYMB. Typed: `COBOL-100-H00`, `COMPILE APPCB:SYMB,"APPCB:LIST","APPCB:BRF"`, ESC,
`LIST-FILES APPCB,,` (`~/app-ue/logs-90`).

| | sintranx ae252fb | lane 2 (`~/laneB-keep/cobol3-session.log`) |
|---|---|---|
| start | `ND-100 COBOL Compiler  -  ND-10176H`, `*` | the same |
| COMPILE | no output, runs until ESC | the same |
| ESC | `USER BREAK AT  131511B` | `USER BREAK AT  131504B` |
| LIST-FILES | APPCB:SYMB, :LIST, :BRF | the same three |

Before 5f106b1 sintranx ended at 65B after 56B on `(SYS)COBOL-100-H00:PROG`; now it no longer ends there. The
call log is cut in the middle (first 1500 and last 600 lines kept), so the (SYS) open's own lines were not
read in this run. The ESC addresses differ by 5 words inside the same running part; whether both are in
the same loop was not read.

## Application lane on lane 2 itself: IR-SERVICE, NOTIS-IR, UE-PSERVER-C03, DS-SUBSTITUTE (2026-12-22)

Run by the application lane with `tools/image/lane2-commands.sh` on a private pack copy (users NOTIS 9000 pages
and USER-ENVIRONMENT 2933 pages added, the test root's 101 NOTIS and 19 USER-ENVIRONMENT files and
(SYSTEM)UE-ERMSG-EN-D00:ERR put on it), SYSTEM on terminal 1, `ND100X_GUEST_MON_TRACE=1`. Raw logs kept in WSL
`~/app-l2/run1`, `run3` (session.log, emulator.err = the guest call trace); the pack copies were deleted.
sintranx side: ae252fb / ndmonlib 5f106b1, the same typed lines, uncut call logs `~/app-ue/logs-91`.

| Program | lane 2 | sintranx | Result |
|---|---|---|---|
| IR-SERVICE-SW-G3, `53`, `FORMUL[R`, `S`, RETURN, RETURN | the menu, `Otill}ten funktion` for 53, the five `Fil IR-...:DATA har skapats och initierats` lines, `Formul{rdatabas har skapats` | the same | SAME |
| IR-MAIN-SW-G03 (NOTIS-IR), `53`, RETURN | with the IR segments loaded (run3, lane B's SEGFIL1 steps for IR only): the screen, `Formul{rsdatabasen finns inte`, `IR:`, `Otill}tet kommando`, `IR:` | the same | SAME |
| UE-PSERVER-C03 | `ISAM error in:` / `UP Isopf: Open User Profile Database` / `Error string: 99` / `000056B: No such file name`, `ERROR 00 AT 146252; ILLEGAL MONITOR CALL`, `105`; the error device also gets the Runtime System block `BAK01.146252B` / `Monitor call number...105B` | the same lines; no block (terminal 36: sintranx prints it nowhere, run.c, BUGS S75) | SAME but the block. **Rechecked 2026-12-24 (core lane):** on `~/m7-sxpin` (md5 51259a3e, ndmonlib 0398972), USER-ENVIRONMENT on terminal 1, the user's terminal gets exactly lane 2's lines (ISAM error ... 99 / 000056B: No such file name / ERROR 00 AT 146252; ILLEGAL MONITOR CALL / 105), WSL `~/core-ue1/screens.txt`. In round 60 (`~/m5-sxpin`, ndmonlib 789670f, the row on its own terminal) terminal 1 got the block `BAK13.146252B / SINTRAN III Runtime System / Illegal monitor call / Monitor call number...105B`, the same in round 58. So the block is printed now: **SAME**, except the background number (BAK13 here, BAK01 on lane 2, which follows the terminal the row ran on; not checked further). Not shown: what lane 2 prints when the program runs on terminal 1 itself; in the m7 run no block came on terminal 1 then (NOT VALIDATED whether lane 2 prints one there). The full UE start (UE-LOAD MODE, then START-PROFILE-MANAGER) waits on the UE install (Question 68) |
| DS-SUBSTITUTE, `ABC`, ESC | nothing printed, `USER BREAK AT 24562B` | the same (logs-79) | SAME |

- **NOTIS-IR call by call.** The four opens of `IR-NAME:DATA` with access 6 and 7 give 112B and 114B on lane 2 too
  (guest trace lines 24601-24610; sintranx #146-#149), and the two 50B opens at P=167372B give 56B on both
  (#171, #172). So "the form database does not exist" after IR-SERVICE made it is real SINTRAN behaviour.
  The earlier NOT VALIDATED note on 221B contiguous files is answered: no difference there.
- **Set-up items found on the way.** Without the IR segments loaded, NOTIS-IR on lane 2 ends at once: 322B for
  `IRDBSWG` answers 177777B there (run2; ndtool --segments shows no such segment on the base pack), while
  sintranx answers 171B. 143B ExecutionInfo answers D=T=1 on lane 2 and 44B on sintranx (the terminal number,
  1 against 36; what that word holds was not read).
- Nothing goes to the MON lanes from these four.

## Application lane on lane 2: WERRA and the six SINTRAN-error rows that had no lane-2 log (2026-12-22)

Lane 2 run by the application lane (`tools/image/lane2-commands.sh`, private pack copy with the test root's
files put under their users, SYSTEM on terminal 1, guest call trace on). Raw logs in WSL `~/app-l2/run4`
(typed as sintranx row commands) and `~/app-l2/run5` (LOAD-BINARY and ND, the SINTRAN ways); file md5s in
`~/app-l2/run4-md5.txt`; the pack copies were deleted. sintranx: ae252fb / ndmonlib 5f106b1, the same lines,
`~/app-ue/logs-92`, `logs-93`, `sx92.txt`, `sx93.txt`.

| Row | lane 2 | sintranx | Result |
|---|---|---|---|
| WERRA-TEXT-PROC (OTS-CRS-SOURC-1) | nothing printed; ESC `USER BREAK AT  120152B` | the same, the same address | SAME (now in the application table) |
| ACCOUN-SERV-PROG | `ERROR 24 AT  67402; PRIVILEGED INSTRUCTION`, `@` | the same | SAME but the error-device block (question 41) |
| DS-BDSEG-D04, DS-DDSEG-D04 (:BPUN) | typed bare: NO SUCH FILE NAME. `LOAD-BINARY`: ERROR 24 AT 17505 / 72235 | bare and LOAD-BINARY: the same ERROR 24 lines | SAME with LOAD-BINARY; bare name is the owner's sintranx extension (core.c) |
| DEBUGGER-F01 (:BPUN) | bare: NO SUCH FILE NAME. `LOAD-BINARY`: `ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS`, `PAGE NO.: 100` | the same two lines | SAME with LOAD-BINARY, but the block |
| TEST-REAL (:DOM) | bare: NO SUCH FILE NAME. `ND (SYSTEM)TEST-REAL`: `"(SYSTEM)FORTRAN-LIB-K02:SEG"`, FREE SEGMENT NOT FOUND | bare: the same two lines with `TEST-REAL.DOM: ` in front. `ND ...`: `[STOP] N500M (60B) function 55B from an ND-100 program: not measured` | **differs with ND**: 60B, sent to MON lane low with the lane-2 trace lines |
| BM-FILERE-B02 (:DOM) | `ND ...`: `"(BACKUP-MANAGER)BM-FILERE-XX-B02:SEG"`, FREE SEGMENT NOT FOUND | bare: the same with `BM-FILERE-B02.DOM: `. `ND ...`: `[STOP] N500M (60B) function 142B ...` | **differs with ND**: 60B, MON lane low |

- On lane 2 each ERROR 24 / ERROR 14 is followed on terminal 1 (the error device) by the Runtime System block
  (`15B:44B` Privileged instruction; `15B:16B` Outside segment bounds with `Page number...........100B`).
  sintranx does not show it on terminal 36: question 41.
- The lane-2 60B calls for the ND command are in `~/app-l2/run5/emulator.err` from line 662767; the call with
  sintranx's registers for function 55B (A=002003 D=000037 T=000006) takes the skip return with A=0 there. The
  function words are not in the trace, so which call is 142B was not read.

## Phase 3, deeper compiler tests: FORTRAN-100-F02 and PLANC-100-A-I01 (application lane, 2026-12-22)

Test programs (new, in the repository): `tools/image/nd100-probes/APPF2.FTN` (FORTRAN) and `APPP2.PLNC` (PLANC).
Each writes two numbers to a data file, reads them back, asks `NAME?` and reads a line from the terminal,
then prints a sum, a product and a quotient with formats, and the line. Typed the same on both lanes:
compile, BRF-LINKER-C01 (FORT32-2BANK-G02 / PLANC-1BANK-I01), `CREATE-FILE APPP2D:DATA,0` before the PLANC
run, then the program with `RONNY HELLO`, then `LIST-FILES APP,,`. Sources put with CR LF and even parity.
Lane 2: my own copy of `~/nd-planc-image/ND-PLANC.IMG` with FORTRAN-100-F02:PROG and FORT32-2BANK-G02:BRF from
the test root added (raw `~/app-l2/run7/session.log`, guest trace `emulator.err`). sintranx: ae252fb /
ndmonlib 5f106b1 (`~/app-ue/sx96.txt`, `logs-96`).

| Program | lane 2 | sintranx | Result |
|---|---|---|---|
| APPF2 (FORTRAN) | `I=  12 J=  34 S=   46 K=   415 X=     .5667`, `L=[RONNY HELLO         ]`, `STOP 0` | the same | SAME |
| APPP2 (PLANC) | `A=  12 B=  34 S=   46 C=   415 Q=   138`, `N=[RONNY HELLO         ]` | the same | SAME |
| files made | APPF2:BRF, APPF2D:DATA, APPP2:LIST, APPP2:BRF, APPP2D:DATA | the same | SAME |

**Rerun 2026-12-23 (application lane), APPF2 only:** sintranx 1b2a0e9 (ndmonlib 45b9967), private root copy with the
owner's DEVICES.JSON kept (terminal type 93 at start, no SET-TERMINAL-TYPE typed), APPF2:SYMB taken from lane 2's run7
(md5 0bc6ac47). The same steps print the same as lane 2's run7: `26 LINES COMPILED`, `NO MESSAGES`, `PROGRAM SIZE=107
DATA SIZE=221`, BRF-LINKER's FREE lines, then `I=  12 J=  34 S=   46 K=   415 X=     .5667`,
`L=[RONNY HELLO         ]`, `STOP 0`. No stop in the call logs (`~/app-ue/logs-bas72-f2`). Still SAME. (LIST-FILES
shows `FILE 0` for APPF2:SYMB, the file copied into the root from the host; the number lane 2 gives was not
compared.)

- Both lanes print `X=     .5667` where 415/3.0 is 138.3333. Since lane 2 prints it too, it is not a sintranx
  difference; why the FORTRAN chain prints it (the 32-bit library with this compile) was not read.
- Where the echo of the typed line falls (`NAME?RONNY HELLO` on lane 2, two lines on sintranx) is when the
  typing script sent it, not the program.
- A first PLANC version used `MONITOR_CALL('CreateFile',...)`; sintranx's compile said
  `The mon-call-names file was not found`. It was not run on lane 2, so it is not compared; the file is now made
  with CREATE-FILE before the run instead.
- The call logs were compared only by outcome (the same files, opens and output). A call-by-call comparison was
  not made: lane 2's guest trace holds every program on the machine together.

## NC-A06 on the same file, and COBOL-100's listing against lane B's 600 s run (application lane, 2026-12-22)

- **NC-A06, same file both lanes** (MON lane low's request: the earlier pair compiled APPC5:C against X:C).
  APPC5:C 75 bytes, CR LF, no parity bit (lane2-commands.sh refuses a :C whose CR has bit 7 set), `compile
  APPC5:C,"APPC5:LIST","APPC5:NRF"`, `exit`. Lane 2 (`~/app-l2/run10`, copy of ND-PLANC.IMG, `ND NC-A06`): the four
  `ok` lines, APPC5:NRF 1100 bytes, APPC5:LIST 116 bytes. sintranx (ae252fb, bare `NC-A06`, `~/app-ue/logs-98`): the
  same four lines, LIST 116 bytes, the same bytes apart from the clock (`date: 1996-12-22  time: 13:21:16` against
  `date: 1988-12-16  time:  9:35: 9`). SAME; the NRF on sintranx was not kept, so it is not compared.
- **`ND NC-A06` on sintranx** stops: `[STOP] N500M (60B) function 130B from an ND-100 program: not measured`
  (`~/app-ue/logs-99`). The same ND-command family as TEST-REAL (55B) and BM-FILERE-B02 (142B) above. Sent to
  MON lane low.
- **COBOL-100-H00:** lane B's lane-2 run with the compile left 600 s (`~/laneB-keep/cobol4-session.log`) never
  ends either; its APPCB:LIST (435 bytes) is byte for byte sintranx's (`~/app-ue/cob-list.txt`) once parity and
  the TIME/DATE fields are masked. Lane 2's APPCB:BRF is 0 bytes; sintranx's BRF size was not kept.

## Phase 3: why APPF2 printed X=.5667 (application lane, 2026-12-22)

My own linking mistake, not a CPU or floating-point fault. FORTRAN-100-F02 compiled REAL as three words
(48-bit), and I linked it with FORT32-2BANK-G02, the 32-bit floating run library ("FORTRAN-2BANK-G02 32-BIT
FLOATING" when loaded). Probe `tools/image/nd100-probes/APPF3.FTN` prints each value with F14.4 and its
three words in octal:

| value | words (both lanes, both libraries) | F14.4 with FORT32-2BANK-G02 (lane 2 and sintranx) | F14.4 with FORT48-2BANK-F02 (sintranx) |
|---|---|---|---|
| FLOAT(415) | 040011 147600 000000 | .5766 | 415.0000 |
| 3.0 | 040002 140000 000000 | .5215 | 3.0000 |
| 415/3 | 040010 105125 052525 | .5667 | 138.3333 |
| 415*3 | 040013 115640 000000 | .5907 | 1245.0000 |
| 415+3 | 040011 150400 000000 | .5767 | 418.0000 |

Worked out by hand from the 48-bit layout (sign and exponent biased 040000 in word 1, 32-bit mantissa in words
2-3, leading bit at bit 15 of word 2): 040011 147600 = 0.81055 * 2^9 = 415.0; 040010 105125 052525 =
0.540365 * 2^8 = 138.3333. All five words are right, so the CPU's FLOAT, divide, multiply and add are right for
these values. Only the 32-bit library's formatting misreads them. FORT48-2BANK-F02 is not in the test root; I
took it from floppy 210191F02-XX-01D (catalogue md5 5b6a3ad3...) into my own copy only. Lane 2 was not rerun
with FORT48; the bytes going in are the same, and the run with FORT32 was the same on both lanes.

Lane B also reports COS-FSART-E02 (no output, USER BREAK AT 77444B on ESC) and COS-COSP-VSX-E02 (ERROR 24 AT 67,
PRIVILEGED INSTRUCTION) the same on lane 2 as on sintranx (`~/laneB-keep/err47b-*-session.log`); not rerun by me.

## Phase 3: the other six compilers, a file, a terminal line and arithmetic (application lane, 2026-12-22)

Each program writes 12 and 34 to a file, reads them back, asks NAME?, reads a line from the terminal (answer
`RONNY HELLO`), and prints A, B, the sum, C = A*B+7, C/3 and the line. Lane 2: a copy of ND-PLANC.IMG with
the compilers put on from the test root (`~/app-l2/run12`, `run14`, `run15`). sintranx: ~/m2-sxpin (ae252fb),
private root copy (`~/app-ue/sx102`, `sx104`..`sx108`, call logs in `logs-102`, `logs-sx104`). Same source bytes
on both lanes. The probes are in `tools/image/nd100-probes/` (APPC2.C, APPF5.FTN, APPB2.BAS, APPM2.MAC) and
`tools/image/nd500-probes/` (APPN2.C, APPQ5.PLNC).

| Compiler | What it printed (both lanes unless said) | Verdict |
|---|---|---|
| CC-100-A + CC-2BANK-A | `A=  12 B=  34 S=   46 C=   415 Q=  138.3333`, `N=[RONNY HELLO]` | SAME |
| NC-A06 + LINKER-B01 | the same two lines, then `program APPN2 terminated` and the two time lines | SAME (elapsed 0:00:03 against 0:00:04) |
| PLANC-500-G00 + LINKER-B01 | `A=  12 B=  34 S=   46 C=   415 Q=   138`, `N=[RONNY HELLO         ]` | values SAME; the typed line is **not echoed** on sintranx (difference 2 below) |
| MAC-1628C + BRF-LINKER-C01 | `A=12 B=34 S=46 C=415 Q=138 R=1`, `N=[RONNY HELLO]` (sintranx); lane 2 ran an earlier copy with my STD mistake and printed R=138 on both lanes | SAME on the earlier copy; the fixed copy was run on sintranx only |
| FTN-2090I + FTNLIBR-2091F | `FORTRAN RUN-TIME ERROR 000123 AT ADDRESS 000025`, `NOT OPEN FOR SEQUENTIAL WRITE` | SAME; the program's OPEN is not one FTN-2090I takes (my program, not looked into further) |
| BASIC (JANUARY 85) | `BASIC RUN ERROR IN LINE 60: END OF FILE` | SAME; my file statements do not work as written (not looked into further) |

Two differences, both sent to MON lane low:

1. **BASIC: a typed line of 72 characters or more stops all input on sintranx.** Lines of 36 to 71
   characters are taken and listed (`sx107`). The 72-character line stops it (`sx105`), and so does a
   101-character line, whose echo stopped at 72 characters (`sx102`). From then on every InByte waits.
   The call log shows SetEcho and SetBreak with T=47B, then InByte on device 1, again and again. Lane 2
   takes the 72-, 73- and 101-character lines and lists them. NOT VALIDATED whether the cut is in ndmonlib
   or in sintranx's terminal line.
2. **PLANC-500 program: no echo of the typed line on sintranx.** The program reads through ND-500 1B InByte
   on device 1 (`logs-sx104/APPQ5-*`, #38 and #39), the bytes arrive and are printed back. Only the echo is
   missing. Lane 2 echoes the line, and on sintranx the MAC and NC programs are echoed.

Also measured by lane B and not rerun by me:
- **F32-MAC-1628C on lane 2:** `ERROR 24 AT 145622`, against `145316` on sintranx (round above). The program
  runs from P=0 through zero words up to 145000B, and no MON call is made before the error on lane 2.
  The two lanes stop at different addresses; the cause was not read.
- **COBOL-100-H00 on lane 2:** the compile is one loop at 131504B-131522B, walking a list whose pointer
  (data word 002075) is 0, and word 0 points to itself (`~/laneB-keep/cobol5-session.log`).
  GUESS, NOT VALIDATED (lane B): the list head should have been filled earlier.

## Phase 3: FTN-2090I and BASIC fixed, MAC on lane 2, and NOTIS TF-LIB-COMPRESS (application lane, 2026-12-22)

- **FTN-2090I (APPF5.FTN):** ND-60.074.01 section 7.4 says ACCESS= cannot be left out of OPEN. The program now
  opens with `ACCESS='W'` and `ACCESS='R'`. A 159-character comment line gave `FATAL COMPILER SYSTEM ERROR 21120
  LINE 0` on both lanes; split into two lines it compiles. Both lanes print `I=  12 J=  34 S=   46 K=   415
  X=  138.3333`, `L=[RONNY HELLO         ]`, `000261 STOP    0` (lane 2 `~/app-l2/run18`, sintranx `sx110`).
  SAME.
- **BASIC (APPB2.BAS):** the manual's file statements use a colon (`PRINT # 2: ...`, section 5.2.2). Now one value
  a line: `PRINT # 1: 12`, `PRINT # 1: 34`, `INPUT # 1: A`, `INPUT # 1: B`. Both lanes print `A= 12  B= 34
  S= 46  C= 415  Q= 138.333`, `N=[RONNY HELLO]` (lane 2 `run16`, sintranx `sx109`). SAME.
- **MAC (APPM2.MAC) fixed copy on lane 2 (`run16`):** `A=12 B=34 S=46 C=415 Q=138 R=1`, `N=[RONNY HELLO]`, as on
  sintranx. SAME.
- **New difference, sent to MON lane low, not traced:** running a program file whose BRF was empty (`No main
  entry` from BRF-LINKER-C01 on both lanes) prints `WRONG FORMAT IN FILE` on lane 2 and ` - STACK OVERFLOW AT
  000002B` on sintranx (`run16`, `sx109`).
- **NOTIS, smallest program: (NOTIS)TF-LIB-COMPRESS.PROG** (26624 bytes, the smallest NOTIS :PROG in the test root).
  It was put on lane 2 as SYSTEM's, and NOTIS-TF-SW-N05:LIB was copied into SYSTEM on both lanes. Steps:
  `CREATE-FILE APPTF:LIB,0`, run, input file `NOTIS-TF-SW-N05`, output file `APPTF`, `Suppress IR-directives`
  `Y`. Both lanes print the same text and prompts. The output file must exist on both lanes: without the
  CREATE-FILE both say NO SUCH FILE NAME. Both end normally at @. APPTF:LIB is 52944 bytes and byte-identical on
  both lanes (md5 71ff636f6cef06d868f785bf12443e17; lane 2 `~/app-l2/run21/back`, sintranx
  `~/app-ue/back-sx113`). The first stop is the normal end; SAME, nothing to route.

## Phase 3: DMAC-1915E with APPM2.MAC, the whole chain (application lane, 2026-12-23)

The same chain as MAC-1628C above, with DMAC-1915E in its place: `)9ASSM APPM2:MAC,,"APPM2:BRF"`, `)9TSS`,
BRF-LINKER-C01 (`PROGRAM-FILE "PAPPM2"`, `LOAD APPM2`, `EXIT`), then the program. Lane 2: ND-PLANC.IMG with
APPM2:MAC and the root's DMAC-1915E:PROG put on (`~/app-l2/dm1`). sintranx: `~/m2-sxpin` (d1cca56), a private
root copy (`~/app-ue/dm1.txt`, call log `~/app-ue/logs-bas72-dm1`).

- **First stop, SAME:** `)9ASSM` gives `ERROR 24 AT 126311; ILLEGAL INSTRUCTION` and @ on both lanes. So this is
  real SINTRAN's own answer: DMAC-1915E does not assemble APPM2.MAC on lane 2 either. (The one-instruction
  APPM1 file of round 3 assembled.) Why DMAC reaches an illegal instruction was not looked into.
- **DIFFER: a file left open after ERROR 24.** After the error, lane 2's `LOAD APPM2` reads the BRF
  (`FREE: P 000000-177777`). sintranx answers `FILE ALREADY OPENED FOR WRITE BY YOU`: the BRF that DMAC opened
  for write stays open after the program is stopped. Sent to MON lane low. Whether this happens in ndmonlib or in
  sintranx's end-of-program step is NOT VALIDATED.
- The rest follows from the error on both lanes: `No main entry`, `WRONG FORMAT IN FILE`. `RONNY HELLO` typed at @
  gives END OF FILE on sintranx (the test root has SYSTEM's RONNY:BPUN) and NO SUCH FILE NAME on lane 2 (the pack
  has no such file). That is a set-up difference.

## Phase 3: GPM-2365B with an input file (application lane, 2026-12-23)

GPM-2365B:PROG from the test root, run as SYSTEM with a two-line input file APPG1:SYMB (plain 7-bit text, no parity),
on lane 2 (`~/app-l2/gp1`, `gp2`) and on `~/m2-sxpin` d1cca56 (`~/app-ue/gp1.txt`, `gp2.txt`). **SAME on both.**

- GPM reads its answer to `CR/LF TO BE IGNORED ON INPUT?` as one character. `N` followed by CR gives the CR to
  `OUTPUT FILE NAME:`, so the name is empty, and both lanes answer AMBIGUOUS FILE NAME and @. Sent as `N` alone,
  both go on.
- `"APPGO"`, then `APPG1`: both print `PARITY ERROR. ? INSERTED.` 21 times, ask `INPUT FILE NAME:` again, and give
  `USER BREAK AT 232B` on ESC.
- APPGO:SYMB is 9 bytes on both, byte for byte the same (`HMGPM`, `N3`). Taking the file as text without
  parity is GPM's own way. A run with an even-parity input file has not been done.

## Phase 3: CC-COM-100 reads C source from the terminal (application lane, 2026-12-23)

CC-COM-100:PROG from the test root, run as SYSTEM on lane 2 (`~/app-l2/cc1`) and on `~/m2-sxpin` d1cca56
(`~/app-ue/cc1.txt`). It prints no prompt and takes C source typed at the terminal: the two lines `APPC2:C` and
`HELP` give, on both lanes and in the same order, `, line 1: warning: /old fashion initializtion: use =/`,
`, line 1: syntax error`, the same warning again, then `, line 2: warning: undeclared initializer name C` and the
warning; ESC gives `USER BREAK AT 154020B`. **SAME** line for line. A whole C program typed in was not tried.

## Phase 3: ND-500-MON-J, HELP, EXIT and ESC (application lane, 2026-12-23)

ND-500-MON-J:PROG, run as SYSTEM on lane 2 (`~/app-l2/nm1`) and on `~/m2-sxpin` d1cca56 (`~/app-ue/nm1.txt`).
- SAME up to ESC: banner `ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17`, `ND-5000:`; HELP gives
  `Command:`; EXIT gives `EXIT` and `ND-5000:` again.
- **DIFFER at ESC:** on lane 2 ESC only shows `ND-5000:` again, and the monitor goes on (the LOGOUT typed next is
  answered `Process number:`). sintranx gives @ at once. Sent to MON lane low. How ND-500-MON-J keeps ESC from
  stopping it on lane 2 is NOT VALIDATED.
- **Corrected (2026-12-23): the ND-100 program does not end at ESC on lane 2.** An earlier line here, from MON lane
  low, said it ended and that the ND-500 side printed the text; MON lane low has taken that back. In my trace
  (`~/app-l2/nm1/emulator.err`) the ESC gives the command processor's 4B, 3B and 1B waits, then the program's own
  1B at P=176265 comes again with the same B=000262, and the program itself prints `Process number: ` through 2B
  (lines 10826-10866). So the difference is on the ND-100 side: lane 2 keeps the program, ndmonlib ends it.
  **On lane 2 the ESC restarts the program at its entry** (read in the same trace, lines 10684-10740): the read at
  P=176265, the ESC (4B, 3B and the command processor's 1B), then MON 34B at P=177076 (L=000013), 312B, 33B and
  12B at 120143, and the program's output through 2B again. MON lane high's run shows the same. (An earlier line
  here said "carrying on"; my search had looked only at the last 40 calls and missed these.) MON lane high is
  carving SINTRAN's ESC path.

## Phase 3: CONVERT-DOM-A03, HELP and ESC (application lane, 2026-12-23)

CONVERT-DOM-A03:DOM with its :HELP and :INIT from the test root's DOMAIN-USER, put in SYSTEM on both lanes, run as
SYSTEM: lane 2 `~/app-l2/cv1`, `cv2`; sintranx `~/m2-sxpin` d1cca56 (`~/app-ue/cv1.txt`).
- By the bare name, lane 2 answers `"CONVERT-DOM-A03"` NO SUCH FILE NAME; sintranx runs it. This is the known
  bare-:DOM-name difference (NC-A06 above). With `ND CONVERT-DOM-A03`, lane 2 runs it.
- **SAME** apart from the date and time: banner `- Convert Domain, Version A03  January 24, 1989`, `CONV:`,
  `CONVERT-DOM:INIT`, the two `%` lines, `CONV:`; HELP gives `Topic:`; the second ESC gives `EXIT` and @.

## Phase 3: the two Ada installers, rank 2 of the round 44 list (application lane, 2026-12-23)

INSTALL-ADA-A00:PROG and ADA-INST-DD-A00:PROG from the test root, run as SYSTEM: start, one RETURN, ESC. Lane 2
`~/app-l2/ada1`; sintranx `~/m2-sxpin` d1cca56 (`~/app-ue/ada1.txt`). **SAME** on both apart from the date:
- INSTALL-ADA-A00: the IMPORTANT NOTE text, `Type "CR" to continue, or "ABORT" to abort the installation :`, then
  after RETURN the INSTALLATION OF ND-ADA VERSION A00 banner, `Checking ADA-COMMON is correctly set up`,
  `There is no user ADA-COMMON`, @.
- ADA-INST-DD-A00: `Initialising.....`, `"(ADA-COMMON)ADA-INST-DD-A00:PROG"` NO SUCH USER NAME IN MAIN DIRECTORY, @.
  The round 7 row ("sintranx does not name the missing user", RED) is out of date: sintranx names it now.
- Next step, the installer's own text: "make sure you have a user on the system called ADA-COMMON" with at least 70
  available pages to begin and 700 after its deletes. The Ada floppies are 10745A00-XX-01D (md5 fa0a2c6f...; it
  holds INSTALL-ADA-A00, ADA-INST-DD-A00, the compiler) and 10745A00-XX-02D (md5 0cf0bd0a...). No source names a
  page count, so 750 was used (my choice, to meet the 700). Made the same way on both lanes, as SYSTEM on private
  copies: `CREATE-USER ADA-COMMON`, `GIVE-USER-SPACE ADA-COMMON 750` (lane 2 `~/app-l2/ada3`, sintranx `~/app-ue/ada3.txt`).
  - **DIFFER, the set-up:** lane 2 gives the pages. sintranx answers NOT SO MUCH SPACE UNRESERVED IN DIRECTORY, for
    750 and for 1000 alike. ndmonlib takes the unreserved count from the root itself (`run_give_user_space` and
    `main_dir_size` in mon_command_line.c). The test root leaves less than 750 pages unreserved; how much was not
    read. Sent to the core lane, which owns the root.
  - Then INSTALL-ADA-A00 on lane 2: `Checking ADA-COMMON is correctly set up`,
    `"(10745A00-XX-01D:FLOPPY-USER)ADA-INST-DD-A00:PROG"` DIRECTORY NOT ENTERED, NO SUCH PAGE, @. So its next need
    is floppy XX-01D, mounted and entered. On sintranx it stops one step earlier: `There are only 0 pages instead of 70`.
  - **Lane 2 alone, to the end (`~/app-l2/ada7`, the full log kept for the sintranx comparison).** Floppies from the
    archive, mounted through nd100x's pipe control line (`\377mount 0 <image>`), then
    `ENTER-DIRECTORY 10745A00-XX-01D,FLOPPY-DISC-1,0`, `INSTALL-ADA-A00`, RETURN at each question.
    - With 750 pages: `Deleting unwanted files (if any) in ADA-COMMON`, then `There are only 678 pages instead of 700`,
      and the install ends (`~/app-l2/ada5`). So 800 pages were used, again my choice (written in `ada7/CHOICES.txt`).
    - With 800: `Copying compiler and linker loader domains`, `Copying files required for ADA-ENVIRONMENT`,
      `Building ADA-ENVIRONMENT`, `Remove floppy 10745A00-XX-01D`, `Insert floppy 10745A00-XX-02D`. Then XX-02D
      was mounted: `Copying run-time system and remaining required files`, three NO SUCH FILE NAME for
      `"ADA-LILO:PSEG"`, `:DSEG` and `:LINK`, then `INSTALLATION COMPLETE`. The notes say ADA-DEMO-A00:ADA and
      ADA-DEMO-A00:MODE were copied to ADA-COMMON, and the closing line is `Don't forget to delete (SYSTEM)X-COM-:MODE!`.
      **WRONG, corrected the same night: the three NO SUCH FILE NAME come from the pack, not the product.** On a pack with
      the reentrant ND-500-MONITOR and the LINKAGE-LOADER standard domain (run A below) the same installer made
      ADA-LILO-A00:PSEG/:DSEG/:LINK (79, 69, 13 pages) with no error. The reading that follows is kept as it was written,
      but its conclusion does not hold. No floppy in the
      catalogue has ADA-LILO:PSEG/:DSEG/:LINK. XX-01D holds ADA-LILO-A00:PSEG/:DSEG/:LINK of 0 pages each; XX-02D
      holds ADA-LILO-COPY:PSEG/:DSEG/:LINK (79, 69, 13 pages). ADA-INST-DD-A00:PROG's own command text (read with the
      parity bit cleared, at byte 216311 and on) is `@COPY-FILE ADA-LILO:PSEG (<ND>:<F_U>)ADA-LILO-COPY:PSEG`, and the
      same for :DSEG and :LINK. COPY-FILE takes the destination first, and the name has no double quotes, so it must
      already exist. On a first install it does not, so real SINTRAN answers NO SUCH FILE NAME three times. Its other
      copies quote the new name (`@COPY-FILE "ADA-DEMO-<VERSION>...`). So the linker loader is not made
      as ADA-LILO in ADA-COMMON. Whether a second install over this one, with the empty files there, copies them was
      not run.
    - Without the second floppy (`ada6`): `WRONG floppy!! Try once more` five times, `Too many errors`, `A B O R T E D`.
    - sintranx: waits on the root's unreserved pages (question 46).
  - **Why every run above made no compiler (measured 2026-12-23).** The installer hides the ND-500 monitor's output,
    so it prints INSTALLATION COMPLETE whatever happens. After the install: no ADA-COMPILER-A00 files anywhere,
    SYSTEM's DESCRIPTION-FILE unchanged, ADA-ENVIRONMENT:ALIB 0 bytes (`~/app-l2/ada10/pack-files.txt`). Typed by
    hand on that pack: `ND-500-MONITOR` gives NO SUCH FILE NAME (the pack has only `ND-500-MON-J:PROG`; `ada11`). With a
    file copy under that name the monitor starts, but `LINKAGE-LOADER` gives NO SUCH COMMAND OR DOMAIN (`ada13`). The
    nd-lang measurement `docs/measurements/ada-install-2026-12-01.md` sections 2-3 found the same and names both needs.
  - **The install and a compile that work, lane 2 (2026-12-23), as that measurement and NDInsight
    Installation/Software/ND-10745/TOOLCHAIN.md describe:**
    1. Pack: ND-PLANC.IMG, then nd100x `tools/installs/nd500-monitor-reentrant` (PASS, J04) and
       `tools/installs/linkage-loader-h02` (PASS, H.02), then `ndtool --useradd ADA-COMMON 5000` and `ADA-TEST 2000`.
    2. Run A, as SYSTEM (`~/app-l2/adaA`): floppy XX-01D entered, `(10745A00-XX-01D:FLOPPY-USER)INSTALL-ADA-A00`,
       RETURNs, XX-02D. It made ADA-COMPILER-A00 (183/133/19 pages), ADA-LILO-A00 (79/69/13), DESCRIPTION-FILE and
       ADA-ENVIRONMENT:ALIB of 10241 bytes. Then in the ND-500 monitor `DEFINE-STANDARD-DOMAIN ADA,(ADA-COMMON)ADA-COMPILER-A00`
       and `DEFINE-STANDARD-DOMAIN LINK-LOAD-ADA,(ADA-COMMON)LINK-LOAD-ADA`; LIST-STANDARD-DOMAINS shows both.
    3. Run B, logged in as ADA-TEST on that pack (`~/app-l2/adaB`), source `procedure HELLO is begin null; end HELLO;`
       (4 lines, even parity): `CREATE-FILE TEST:ALIB,0`, `ND ADA` (`- ND - ADA COMPILER - Version: A00 - MAY 17, 1985`),
       `LIBRARY`, `CREATE-LIBRARY-PARTITION TEST`, RETURN, `EXIT`, `COMPILE HELLO 0`: **`*** NO DIAGNOSTICS ***`, 17 code
       bytes, 44 data bytes, 4 source lines**, ADA-TEST-0000001:NRF (177 bytes) made. Full log kept for the sintranx
       comparison.
    - Earlier tries as SYSTEM on the plain pack also gave `ERROR IN PLACE SEGMENT ... ADA-COMPILER-A00PSEG / NOT READ
      ACCESS` (`ada15`). Whether that came from the non-reentrant monitor or from SYSTEM's access to ADA-COMMON was not
      separated.
- UE installer UE-INSTALL-C01 (UE C03) on sintranx 37e9a00 (ndmonlib 1c31bb6), 2026-12-23, against lane B's lane-2
  runs, with the same floppies (SW-01D a1fe302f, XX-01D 5099fea7, XX-02D 405c37ac) and lane B's answers:
  - **Root with UE** (a fresh copy of the test root; lane 2 = `~/laneB-keep/queinst3`, a pack where stage 1 had
    already installed UE): the questions are SAME up to "Deleting old UE version files". `CREATE-FILE UE-INSTALL-C:PROG 0`
    (317B) gives FILE ALREADY EXISTS on both. DIFFERS in form: lane 2 adds the command line (`^@CREATE-FILE ...`) and a
    caret line. Lane 2 also says it for :COM, which the test root does not hold. First stop: sintranx at 317B
    `LIST-FILE,,,,` (P=076100, "not built here"); lane 2 lists the 7 files it keeps, then `Type "return" to continue @:`.
    Logs `~/app-ue/ue1-*`, `~/app-ue/ue2-*`.
  - **Root with no UE** (a private copy with the USER-ENVIRONMENT user, its folder of 31 files and
    (SYSTEM)UE-INSTALL-C.PROG removed, listed in `~/app-ue/nue-removed.txt`; lane 2 = `~/laneB-keep/queinst1b`):
    SAME through @CREATE-USER USER-ENVIRONMENT and "requires approx. 1230 pages". First stop: sintranx at 317B
    `USER-STATISTICS PACK-ONE:USER-ENVIRONMENT,,,` (P=076100, "not built here"); lane 2 prints the USER 9 block and
    "1230 more pages must be given". Logs `~/app-ue/nue1-*`.
  - All three are with MON lane high. The USER-STATISTICS block is in ndmonlib 85087d4, which is queued for the next
    batch.
- DEBUGGER:PROG, the same day (lane 2 `~/app-l2/dbg1`, sintranx `~/app-ue/dbg1.txt`): first stop SAME, `ERROR 14 AT 7;
  OUTSIDE SEGMENT BOUNDS`, PAGE NO. 100. After it, HELP at @ gives `COMMAND:` on both. ESC there gives @ on
  lane 2; on sintranx nothing came back within the drive script's 4-second wait. Not looked into further.
- NPL main program through NPL-1896D, MAC-1415C, BRF-LINKER-C01 and a run, 2026-12-23. **The lane-2 chain runs; the test
  program is not right yet.** The program is a self-written one, not a known-good one: no NPL main program with its
  build commands was found in nd-lang. The archive floppy MIKAEL-4 (md5 359849b8) has a real one, NPL-RYMD-MJ, built
  by its MODE-RYMD-MJ with `@DEV (M:)NPL-RY,,100`, `@MAC`, `)9ASSM 100,,(SC)SKR`, `)9TSS`, then NRL (not BRF-LINKER),
  `DUMP RYMDKRIG 15366 15366`; that source opens with `*)9BEG START`. Not run here.
  - Lane 2 (`~/app-l2/nhel3`): NPL `0 ERRORS DETECTED`; MAC `**** 000000 DIAGNOSTICS ****`; BRF-LINKER loads it with no
    message once the source opens with `*)9BEG START` (a bare `*)9BEG` gave "No main entry"); PNHEL.PROG holds the
    expected words (171001 SAT 1, 170510 SAA 110, 153002 MON 2, ...). Running PNHEL prints `HHHH` and
    ` - STACK OVERFLOW AT 042460B`. The monitor-call trace shows why: every MON 2 returns with skip, so the word after
    it (the next SAA, then the MON 0) is jumped over. That is the program's fault, not SINTRAN's. The corrected
    source (a filler word after each MON 2, `nhel4`) stopped after `LOAD NHEL` in the runner; not looked into. Stopped
    there on the coordinator's order.
  - **Whole chain, 2026-12-23 (application lane): SAME.** Source `NHEL.NPL` with a filler word (`*SAX 0`) after each
    MON 2 (md5 7da89142). Lane 2: ND-PLANC.IMG copy with NPL-1896D:PROG and MAC-1415C:PROG from the test root put on
    (`~/app-l2/nh5`). sintranx: `~/m2-sxpin` 1b2a0e9 (ndmonlib 45b9967), private root copy. Typed on both: `NPL-1896D`,
    `@DEV NHEL:NPL,"NHEL:LIST","NHEL:MAC"`, `MAC-1415C`, `)9ASSM NHEL:MAC,,"NHEL:BRF"`, `)9TSS`, `BRF-LINKER-C01`,
    `PROGRAM-FILE "PNHEL"`, `LOAD NHEL`, `EXIT`, `PNHEL`. Both print `0 ERRORS DETECTED`, `**** 000000 DIAGNOSTICS ****`,
    `FREE: P 000016-177777`, then the program prints `HI` and returns to @. NHEL:BRF (d3040661) and PNHEL:PROG
    (2c0fce60) are byte for byte the same on both. NHEL:MAC differs by md5 (lane 2 1564d631, sintranx 7a558cf6).
    Both are 234 bytes; 157 bytes differ, every one only in bit 7, and with bit 7 taken off the two are the same
    (NHEL:LIST: the same bytes, no parity on either). Lane 2's file has even parity; sintranx's host file has
    none. The program writes the file with one 10B WriteBlock (#149, T 103B) whose words already carry the parity
    (106412B = CR LF with bit 7). So this is ndmonlib's way of keeping a file: an even-parity file is kept plain
    on the host and flagged in its `.xat`, and every read adds the bit back (`mon_file_table.c`, comment at the
    host copy rule). The `.xat` of this run was not kept, so the flag itself was not checked. Copies of both files:
    `~/app-l2/nhmac`. Lane 2's trace of the run: four MON 2 with skip, then MON 0 at P=000016.
  - sintranx: NPL-1896D and MAC-1415C on the earlier NSRC source are SAME (section of round 20 in
    nd100-compilers-shell-2026-11-30.md, and `)9ASSM` gives 000000 DIAGNOSTICS here). The BRF-LINKER and run steps
    were not run on sintranx.
- **Lane-2 reference for the whole UE-INSTALL-C01 (C03) run (application lane, 2026-12-23):** the uer1 run covers it
  from the start to "The User Environment version C03 installation is complete", one sitting, every question with
  its answer. Kept in WSL `~/app-keep/uer1/` (`transcript.txt`, `emulator.err` with the guest MON trace, and
  `questions-and-answers.txt`, 84 lines, each prompt followed by what was typed). The answers, in order:
  `(SYSTEM)UE-INSTALL-C01` (copied off 210518C03-SW-01D first), RETURN, `A`, then RETURN to every default except
  `N` at "Do you want to stop and do the reconfiguration" and `N` at "Do you want to enable UE on all of the
  terminals" (then RETURN at "Logical terminal number"). At the first "Type RETURN when finished" the line
  `@GIVE-USER-SPACE PACK-ONE:USER-ENVIRONMENT 1230` was typed before RETURN. The floppies were changed at the
  installer's own prompts: SW-01D, XX-01D, XX-02D. The installer itself then starts the profile server ("UE
  P.server is started"). **Base pack, by file list:** the run's pack, kept as `~/app-l2/ue-pack.img`, was compared
  with `ndtool -t` (every user's files) against the base images. It matches nd100x's own `ND5000.IMG` (WSL
  `~/repos/nd100x/ND5000.IMG`, md5 7fa5fbba...): the image has only one file the pack has not,
  `(SYSTEM)TEMP-FILE-1D:TEMP`, and the pack's 38 extra files are all the install's own (six in SYSTEM:
  UE-INSTALL-C01/-C:PROG, UE-INSTALL-C:COM, UE-ERMSG-EN/SW-D00:ERR, UEER-RENAME-D00; 32 in USER-ENVIRONMENT).
  ND-PLANC.IMG does not fit (39 of its files are not on the pack, 40 the other way), nor do USER-ENV-C02, COBOL500
  or the p19 pack. The file list cannot tell nd100x's ND5000.IMG from lane B's copies of it with the same list; that
  the run started from byte-for-byte that file is NOT VALIDATED.
- UE-RUN-C03 and the profile server, lane 2 (`~/app-l2/uer1`, 2026-12-23): on a pack where UE-INSTALL-C01 (C03)
    ran to "installation is complete", the installer itself types `@UE-FUNC-C START` and prints "The UE Profile
    server (RT-program) will be started" and "UE P.server is started". LIST-RT-PROGRAMS,,TERMINAL then shows `UEXPS
    15123B 65 RTWAIT`. `(USER-ENVIRONMENT)UE-RUN-C03` as SYSTEM, not logged in through UE, prints (Swedish) "Tyvärr -
    Denna funktion är inte tillgänglig, då du INTE arbetar i (inloggad på) USER ENVIRONMENT.", then
    `-- UE -- ... --EXIT--`, and the terminal is logged out (ENTER prompt). sintranx 37e9a00 on the test root gave
    "Profile server not available / Unknown name". So the readings differ in set-up: on lane 2 the profile server runs,
    started by the installer. Whether it runs in the test root on sintranx was not checked. The next sintranx step is
    `UE-FUNC-C START` on a private root copy, then UE-RUN-C03.
  - **Done (application lane, 2026-12-23), sintranx m2-sxpin, private root copy without DEVICES.JSON, against the
    lane-2 UE pack (`~/app-l2/ufa`, `ufb`, `ufc`):**
    - `UE-FUNC-C START`: lane 2 starts it because the installer made UE-FUNC-C a reentrant subsystem (LIST-REENTRANT
      on the pack: `0B 0B 137B UE-FUNC-C`). sintranx answers `"UE-FUNC-C" NO SUCH FILE NAME`; its root has no such
      entry. Set-up gap (installer not run on the root), not a wider name search.
    - `(USER-ENVIRONMENT)UE-FUNC-C03 START`, 93: 254B depends on who is on terminal 1. With SYSTEM still on terminal 1,
      lane 2 gives D=023337 (BAK01); with terminal 1 logged out before the start (`ufc`), lane 2 gives
      `[GRET 254B] P+1 A=000001 D=000000 T=000047`, the same as sintranx. Both then run 317B `SET-ERROR-DEVICE 36'`.
      Lane 2 goes on to a second 317B; sintranx calls 342B and ends with ILLEGAL MONITOR CALL.
    - The two sides run different program files. UE-FUNC-C03:PROG md5: floppy ND-disk-00180 3c5c33df, lane-2 pack
      after the install 4642ffdd, test root 592268f2. The test root's copy is not the floppy copy with changed
      parity: 23786 bytes differ from the floppy, only 15 of them in bit 7 alone, and its text area holds the Swedish
      texts ("Tryck på valfri tangent", UE-ERMSG-SW-D) where the floppy copy holds the English ones. So the test
      root holds an installed copy, from an install that is not this lane-2 one (11604 bytes differ from the pack
      copy). Its `.xat` holds only `"rights": 1087`.
    - **Every program in the test root's USER-ENVIRONMENT, by md5, against every file on the twelve UE floppies in the
      catalogue (C01, C02, C03, all languages):**
      - Differ from every floppy copy, so they are installed copies: UE-FUNC-C03, UE-LOGIN-C03, UE-MEMAIN-C03,
        UE-PMAN-MAIN-C03, UE-PSERVER-C03 and UE-RUN-C03 (all :PROG).
      - The same as a floppy copy: NDP-COMPILER-E, UE-MENU-C00, UE-MEUTIL-C03, UE-PMAN-EXT-C03 and UE-ST-LAMU-C01.
      - On no UE floppy: FILE-MAN-PRI-B00 and the Norwegian B versions (UE-FUNC-NO-B01, UE-LOGIN-NO-B00,
        UE-MCONV-NO-B00, UE-MEMAIN-NO-B01, UE-MEUTIL-NO-B01, UE-PMAN-NO-B00, UE-RUN-NO-B02).
      - So the six C03 programs that take texts at install time come from an installed machine. The rest of the test
        root's programs were not checked.
    - The install step that changes UE-FUNC-C03:PROG (uer1 transcript): the *-SW-C03 files (UE-FUNC-SW-C03:CONF and
      the others) are copied to USER-ENVIRONMENT, UE-FUNC-C03:PROG is copied from 210518C03-XX-02D, then "The
      Swedish texts will now be loaded into the program files" and "The Swedish UE files are loaded into the
      programs and then deleted". The installer on sintranx has to do that step. That it is this step and no
      other that writes the 23998 changed bytes is NOT VALIDATED.
    - Labelled comparison only, "with lane-2-installed files" (private root plus the pack's UE-FUNC-C03:PROG,
      UE-HIERAR-SW-C03:MENU and UE-STDHIE-SW-C03:CONF/:NDPF): no 342B. The second 317B is `RT UEXPS'` and answers
      ILLEGAL PARAMETER, because the root has no RT program UEXPS (the installer's UE-LOAD:MODE makes it). The
      program then waits for the server through 200B (XMSG, parked).
- **WP-MAIN-N09 through the UE login, lane 2 reference (application lane, 2026-12-23, `~/app-l2/wp6`)**, for the
  UE auto-login question. Pack: the lane-2 UE pack (uer1) plus user NOTIS (6000 pages) with the test root's NOTIS
  files, after `MODE (NOTIS)WP-100-DUMP-N:MODE,,,` (it made NOTIS-WP, NOTIS-TF, WP-PRINT and their segments; `wp1`).
  Every step as typed, screens from terminal 39's raw log:
  1. Terminal 1 (SYSTEM): `UE-AUTOMATIC-LOGIN N,1,39`. The install's `UE-ENABLE:MODE` is empty (0 bytes), because
     lane B answered N to "enable UE on all of the terminals" and gave no terminal, so without this line ESC on
     terminal 39 gives the plain SINTRAN `ENTER` (measured, `wp2`).
  2. Terminal 1: `UE-FUNC-C START`, terminal type 93: "UE P.server is started". Then `SET-AVAILABLE`.
  3. Terminal 39: ESC. "Vänta ...", then the terminal type list. Answer `93`.
  4. The UE login screen: `Användarnamn :`, `Lösenord :`, `Projektlösenord :`. Typed `SYSTEM`, a password, a
     password (the installer says the first login as SYSTEM takes any password and keeps it).
  5. `HUVUDMENY` (Användare SYSTEM, Användarområde SYSTEM): 1 Ordbehandling, 2 Andra NOTIS-produkter, 3 Byt
     användarområde, 4 File Manager, 5 Profile Manager, 6 Special-funktioner, 7 Gå till SINTRAN.
  6. Menu 1, then 1 "Skapa ett nytt dokument": `"NOTIS-WP-SW"` / "Funktionen/programmet du efterfrågar är inte
     tillgängligt (ej installerat?)". The Swedish UE menu calls NOTIS-WP-SW; WP-100-DUMP-N makes NOTIS-WP (`wp5`).
  7. Menu 7 "Gå till SINTRAN": `---> SINTRAN III  Användarområde: SYSTEM <---` and `@`. Typed `NOTIS-WP`: WP starts,
     `WP: Fetch  Drawer : SINTRAN  Folder :  Document :` (`wp6`). Without the UE login the same program prints
     "You must log in via USER-ENVIRONMENT" (rows above).
  sintranx cannot do step 2 yet (UE-FUNC-C03 on the test root, see above), so it has no UE login to reach step 7.
- FORTRAN-500-K02 (the first ND-500 compiler not in the Phase 3 tables). **Corrected:** it is NOT in the test root.
  The test root's DOMAIN-USER holds only CONVERT-DOM-A03 (.DOM, .HELP, .INIT); the FORTRAN-500-K02 files and
  DOMAIN-USER's DESCRIPTION-FILE are in `~/ND500USERS` and `~/npc-oracle-root`. My earlier listing ran two `ls`
  commands with no separator, and I read the second one as the test root (found by MON lane high). Test
  program F5IO from nd-lang fortran500-2026-12-02.md, 2026-12-23, as DOMAIN-USER, `SET-TERMINAL-TYPE ,6`, then
  `ND FORTRAN-500-K02`:
  - Lane 2 (copy of `~/lane2-packs/fortran500/FORTRAN500.IMG`, `~/app-l2/f5a`): `ND-500 ANSI 77 FORTRAN COMPILER -
    210190K02`, `FTN:`. My COMPILE line had no quotes on the new files, so it said NO SUCH FILE NAME F5IO:LIST (my
    input mistake). Rerun (`~/app-l2/f5b`) with `COMPILE F5IO,"F5IO:LIST","F5IO:NRF"`: `28 LINES COMPILED`,
    `- NO MESSAGES`, `PROGRAM SIZE=385 DATA SIZE=408 COMMON SIZE=0`; F5IO:NRF 1169 bytes (md5 45d45f9c), F5IO:LIST
    1341 bytes. Link and run (`~/app-l2/f5d`): `ND LINKAGE-LOADER` (H.02), `SET-DOMAIN "F5IO"`, `LOAD-SEGMENT F5IO`,
    `LOAD-SEGMENT (SYSTEM)FORTRAN-LIB-K02`, `LOAD-SEGMENT (SYSTEM)EXCEPT-LIB-D02`, `EXIT` (without the two libraries:
    "Undefined entries on the last used segment"). `ND F5IO` prints `NAME?`, then `HELLO RONNY`, then
    `FORTRAN EXCEPTION: (425B) NO MORE BUFFERS AVAILABLE IN LINE 13 ... UNIT 10 DEVICE 101B`, `*** JOB ABORTED ***`.
    The nd-lang run of 2026-12-02 (linked with the ND Linker and its FORTRAN job file) got to `RECORDS 3`. So the
    link commands differ. ND Linker rerun (`~/app-l2/f5e`; the F5IO commands of 2026-12-02 are not written down, so
    the form of stdio-fs-2026-12-01.md was used): `ND LINKER-B01`, `OPEN-DOMAIN "F5IO"`, `LOAD F5IO`, `CLOSE` (runs
    LINKER-AUTO-FORT:JOB: SPECIAL-LOAD (SYSTEM)FORTRAN-LIB and (SYSTEM)EXCEPT-LIB, then `SET-IO-BUFFERS`), `EXIT`.
    `ND F5IO`: `NAME?`, `HELLO RONNY`, `READ: LINE 1 1`, `LINE 2 4`, `LINE 3 9`, `RECORDS 3`, @. This is the
    2026-12-02 result. The auto job's SET-IO-BUFFERS is the step the linkage-loader run did not have.
  - sintranx, link and run from lane 2's F5IO:NRF (md5 45d45f9c) on a private root copy, as DOMAIN-USER
    (`~/app-ue/logs-bas72-f5b`): `ND LINKER-B01` gives `[STOP] N500M (60B) function 10B from an ND-100 program: this
    host runs no ND-500 domain for it` at P=146256 (A=000326 D=000077 T=052100 X=000343). So on sintranx the
    ND-500 monitor path (`ND name`) starts neither the old-format compiler domain nor the linker's :DOM. Later
    steps that can be tried once that path runs: OPEN-DOMAIN/LOAD/CLOSE with the auto job, then `ND F5IO`. The
    sintranx bare-name start (`LINKER-B01` with no ND, the owner's extension) was not tried here.
  - sintranx 37e9a00 (private root copy, F5IO:FORT byte for byte from that pack, md5 8fbeba4e): **DIFFERS at the
    start**: `DESCRIPTION FILE ERROR: DESCRIPTION-FILE` / `NO SUCH FILE NAME`, back to @. That is the right answer:
    this root has no DOMAIN-USER DESCRIPTION-FILE (MON lane high: the two runs part at 50B on DESCRIPTION-FILE:DESC,
    file 101B on lane 2, 56B here). A set-up difference, not a MON fault; question 52. MON-LOG `~/app-ue/logs-bas72-f5/ND-500-MON-J-20261223-062318-T36-1.LOG`: the command runs
    ND-500-MON-J (ND-100), MON 60B #71, 64B #72 (the message), 60B #73, 0B. The ND-500 side's file lookup is not in
    that log. Sent to MON lane high and the core lane.
  - sintranx with the FORTRAN files added to a private root copy (2026-12-23, `~/app-ue/logs-bas72-f5e`, every
    copy and md5 in its CHOICES.txt): from `~/ND500USERS`, read only, DOMAIN-USER's DESCRIPTION-FILE, FORTRAN-500-K02
    and FORTRAN-LIB-K02 .PSEG/.DSEG/.LINK, ND's FORTRAN job LINKER-AUTO-FORT:JOB (md5 65b838ea) into DOMAIN-USER, and
    FORTRAN-LIB-K02:NRF and EXCEPT-LIB-D02:NRF into SYSTEM. The test root's own (SYSTEM)LINKER-AUTO-FORT:JOB is the C
    job's text (md5 c90b6898); it was left as it is.
    - **ND-500 monitor path (`ND name`):** `ND FORTRAN-500-K02` now gets past the description file and stops with
      `[STOP] N500M (60B) function 6B from an ND-100 program: not measured` at P=146256 (A=001231 D=000011 T=001152
      X=001246). `ND LINKER-B01` stops at 60B function 10B, as before. `ND F5IO` gives `DESCRIPTION FILE ERROR:
      (SYSTEM)DESCRIPTION-FILE`. Sent to MON lane high.
    - **sintranx bare-name path (the owner's E4, not SINTRAN III behaviour):** `FORTRAN-500-K02` gives `NO SUCH FILE
      NAME` (it is an old-format domain, no :DOM file), so nothing compiles. With lane 2's F5IO:NRF put in,
      `LINKER-B01`, `OPEN-DOMAIN "F5IO"`, `LOAD F5IO`, `CLOSE`, `EXIT` give the same lines as lane 2: the same load
      sizes (605B/634B, 74761B/34724B, 111417B/62536B), the FORTRAN auto job and SET-IO-BUFFERS. Then `F5IO` prints
      `NAME?`, `HELLO RONNY`, the three READ lines and `RECORDS 3`, the same as lane 2. The F5D:DATA file and the
      :DOM bytes were not compared. Without an NRF, the linker's LOAD stays in its field editing and takes every
      later line as typing. Without ND's FORTRAN job (the root's C job text), CLOSE leaves 25 undefined entries
      and F5IO stops with a protection violation at program address 1 23B.
- DMAC-1915E, round 54 row "ends at @" (round54-vs-lane2-2026-12-23.md): the round-54 MON-LOG
  (`~/ts54-work/mon-logs/g5897-01/DMAC-1915E-20261223-050427-T42-12.LOG`) ends after MON 1B #24-#28 gave the typed HELP
  as 110 305 314 120 215B, then `ERROR 24 AT 126311; ILLEGAL INSTRUCTION`. That is the case of
  [dmac-f32-error24-lane2-2026-12-17.md](dmac-f32-error24-lane2-2026-12-17.md): the same five bytes on lane 2, where
  the program waits instead. The first difference is not in a MON answer and is still not found; that page's next step
  (a DAP breakpoint on lane 2 and on sintranx, comparing state before 126311) stands. Sent to the core lane.

The bare :DOM name (CONVERT-DOM-A03, NC-A06): sintranx running it is the owner's extension, sintranx PLAN E4
(`sx_core_start`, test `test_shell_bare_name_dom`, sintranx a6647ba), measured as not SINTRAN III's behaviour in
[bare-name-dom-2026-12-09.md](bare-name-dom-2026-12-09.md). Not a defect; nothing to route.

## Phase 3: all 51 NOTIS programs of the test root, to the first stop (application lane, 2026-12-22)

Every :PROG and :BPUN in the test root's NOTIS user, smallest first, WP-MAIN-N09 last. Each program was started,
left 30 s, then given ESC twice.
- **sintranx:** the test build, one fresh session per program, typed as `(NOTIS)<name>`. Output and call
  logs are in `~/app-ue/nsx/`.
- **Lane 2:** a copy of ND-PLANC.IMG, work user NOTIS, the program plus the 50 NOTIS data files, one boot per
  program (`~/app-l2/nE-<n>`). A first try in batches (`nA`, `nB`) lost its place whenever a program did not
  leave on ESC; only its results for programs 1 to 5 and for DS-SUPPORT, IR-UPDATE and ID-SETLNG are used.
- **NOTIS segments:** my lane-2 pack has none loaded. For the programs that need them, lane B's lane-2 run
  with the NOTIS segments loaded (`~/laneB-keep/segfil1b-session.log`) is the comparison.

**SAME on both lanes:**
- TF-LIB-COMPRESS: run to the end, output file byte-identical (section above).
- DS-SUBSTITUTE: the same USER BREAK address.
- DS-BDSEG-D04 and DS-DDSEG-D04: the same ERROR line.
- DS-SUPPORT-D04, ID-SERVICE-B03, IR-SERVICE-SW-G3, NOTIS-ID-B06N (terminal-type list), BG-RAST-C04: the
  same text and prompt.
- DRAW2-B04, DRAW3-B04, ID-UTIL-B04N, WP-CMD-N09: nothing printed on either lane.
- With lane B's segments: WP-MAIN-N09 ("You must log in via USER-ENVIRONMENT"), WP-PRINT-N09 ("SPRINT not
  started."), IR-MAIN-SW-G03 (terminal-type list), DS-BACKUP-SW-D04 ("041102B: Unknown name (of server or
  system)"), the same as sintranx.

**The same start-up loop on both lanes:** TF-UTIL, WP-SPOL, WP-RES, WP-EDITOR, WP-IO, DRAW1, BA-SEG1, BG-PR1,
BG-PR2, BG-PR3, BG-UI1 (on lane 2 it did not break on ESC), BG-UI2, DS-SEG1, DS-SEG2, IR-DB, IR-SERO, IR-EDIT (on lane 2 it did not break on ESC), IR-START and NCALC-S2.
- The loop is 34B, 33B, 27B and 323B (P+1, A=3), again and again.
- ESC breaks it at a start-up address (21B, 22B, 23B or 304B), or not at all, varying from run to run even on
  lane 2. Not counted as a difference.

**Differences, sent to MON lane low:**
1. **ESC during a terminal line read:** lane 2 prints `USER BREAK AT    2176B` before @; sintranx prints only @.
   - Programs: IR-UPDATE-SW-G03, ID-SETLNG-1-B03, TF-MAIN-N09, IR-SPADOK-SW-G03.
   - sintranx log: 1B InByte "ESCAPE while MONED read the line, the program ends".
2. **ESC in the start-up loop:** lane 2 can print `USER BREAK AT ...` and @. In the same loop sintranx
   sometimes prints nothing at all, not even @, although its log says "ended aborted".
   - Programs: TF-UTIL-N09, WP-IO-N09, BA-SEG1-D04.

**NOT COMPARED: my lane-2 set-up lacks files.**
- DRAW0-B04, BG-UI0-EN-C04, BG-PR0-EN-C04, NOTIS-DS-SW-D04, NCALC-S1-SW-D03 and NOTIS-BG-SW-B02 (lane 2 USER BREAK AT 164565B, sintranx the terminal-type list): NO SUCH
  SEGMENT NAME, or a silent @, on my pack. Lane B's segment run loads their segments but did not start them.
- ID-USSERVER-B03 and ID-TSSERVER-B03: lane 2 cannot open UE-ERMSG-SW-C (56B / NO SUCH FILE NAME), because my
  pack has no USER-ENVIRONMENT files. sintranx opens it, goes on, gets 123B from 2B OutByte to device 177777B
  (as SINTRAN gives on the ND-100, 2B_OutByte.yaml), and prints `NO ROUTINEERROR HANDLER, ERRETURN=000123B`.
- DS-SERVICE-D04: lane 2 "Missing mandatory parameter", sintranx a `DS(ds) :` prompt. NOT VALIDATED whether
  this is the same missing set-up.
- DS-BSSEG-D04 and DS-DSSEG-D04: NOT a difference. On both lanes they repeat the same loop with the same registers
  going into every call: 262B, 34B, 33B, then 220B on an empty file name (a quote, NUL bytes, a quote), which gives
  21B. The break address is only where ESC lands in that loop. Lane B's lane-2 run of DS-BSSEG broke at 2176B, a third place.

**Follow-up, both sides after the terminal-type-93 change (2026-12-22).** sintranx ran on a fresh copy of today's root
(DEVICES.JSON, type 93). Lane 2: my pack copy with the NOTIS files put in user NOTIS, lane B's segment-load commands typed
as SYSTEM (all came back to @), then one boot per program, with `SET-TERMINAL-TYPE ,93` typed first. MON 16B gives 135B
(93) on both lanes.
- SAME: BG-UI0-EN-C04 ("Cannot find the BG-PRINTERS file", then the Chart-description menu), BG-PR0-EN-C04,
  NOTIS-DS-SW-D04 ("Error occured when trying to communicate with UE server: 16962"), NOTIS-BG-SW-B02 (its banner,
  then `DIAGRAM FILE NAME :`).
- DRAW0-B04: sintranx draws the NOTIS-DRAW menu, lane 2 prints "SORRY! THIS IS NOT A TERMINAL WITH A GRAPHIC OPTION".
  This is a difference of the TERMINAL, not of sintranx. The program asks the terminal a question and reads the answer:
  on sintranx, 66B InBufferSpace gives 76B bytes waiting, from sintranx's own TDV terminal, and 1B reads them; on lane 2
  the same 66B (P=170304B) gives 0 every time (25 calls), because the lane-2 console does not answer. Not routed.
  **Finding for the terminal's owner (MON lane low, 2026-12-22), read from sintranx's MON log
  (WSL `~/app-ue/nsx93-24/logs-DRAW0-B04/DRAW0-B04-20261222-180123-T36-1.LOG`, calls #74-#85):**
  - The question: 3B echo off, 13B clear input, then 162B OutString of 6 bytes, `US ESC " 1 7 h` (037 033 042 061
    067 150 octal). This is the same question NOTIS-BG sends (NDInsight `Installation/Software/ND-210793/README.md`,
    "Why SHIFT+PRINT says no graphic option").
  - sintranx's answer: 66B gives 76B (62) bytes waiting. 1B reads 324B and 104B ("T", "D", even parity). 66B then
    gives 74B, and 13B clears the rest, so bytes 3 to 62 are not in the log.
  - A TDV 2200/9 S with the graphic option answers with its identify text and CR, per that README:
    `TD720 FW067 V1.4 (C) Copyright Digital Engineering, Inc. 1984` plus CR = 62 bytes, starting "TD".
  - So: SAME in length (62) and in the first two bytes. Bytes 3 to 62 are NOT VALIDATED, because DRAW0 clears them
    unread. The README names RetroTerm's `docs/spec/TDV2200/TDV2200-GRAPHIC-OPTION-TD720.md` as its source. I did not
    find this answer in an ND manual. Nothing to change in sintranx or ndmonlib.
- NCALC-S1-SW-D03: lane 2 "NCALC-xx-D:NDPF ERRCODE = 56B", sintranx "UE-ERRORMESSAGES not available ... ERRCODE = 56B".
  sintranx opens (SYSTEM)NCALC-SW-D03:NDPF, which the test root has and my lane-2 pack does not. It then fails on
  UE-ERMSG-SW-B:ERR, which neither side has. A set-up gap, not routed.
  Rerun with the root's own (SYSTEM)NCALC-SW-D03:NDPF put in the lane-2 pack: lane 2 now prints the same
  "UE-ERRORMESSAGES not available - Contact System Supervisor  ERRCODE = 56B" as sintranx. SAME. The NDPF file is on
  no floppy in the catalogue (no NCALC file at all), so the root's copy was used.
  Update 2026-12-23, sintranx 681c8d9 (round 53 build): it is no longer the same. sintranx now prints ERRCODE = 73B.
  Lane 2 was rerun with the root's NDPF file and all of the root's (SYSTEM)UE-ERMSG-*:ERR files put on its pack, and
  it still prints 56B. The difference is the MON 50B open of "UE-ERMSG-SW-B'" (P=162546, name at 002163): both take
  the error return, lane 2 with A=56B, sintranx with A=73B. The program prints that code. Sent to MON lane low.
  Cause, read in the code and the set-ups: both ran as NOTIS. But the lane-2 pack gave NOTIS 6000 pages, while the
  test root's USERS.JSON gives NOTIS pages_reserved 0 (with 202 files). ndmonlib answers 73B for a missing file
  when the user has no pages reserved (mon_file_table.c, M170, c7e145d). This is a set-up difference, not a code
  fault. NOT VALIDATED: what real SINTRAN answers for a user that has files and 0 reserved pages.
  What 56B and 73B each mean is NOT VALIDATED. Logs: lane 2 `~/app-l2/ncseg5/emulator.err` (line 31933); sintranx
  `~/app-ue/logs-bas72-tfx/NCALC-S1-SW-D03-20261223-031520-T36-1.LOG` (call #34).
- UE-ERMSG language files on floppy (catalog/floppies.json): EN B00-B06, C00-C03, C05, C06, C09, C13, D00, D02, D05;
  ENG A01, A03; NO B02, B04, B06, C03, C06; NOR A00; SW C02, C05, C06, C09, C13, D00, D07. There is no UE-ERMSG-SW-B*,
  which is the name NCALC-S1 opens.
- ID-USSERVER-B03, ID-TSSERVER-B03, DS-SERVICE-D04: still NOT COMPARED. They need the user-environment installer's data
  files, which neither the test root nor my pack has; that waits for the installer rerun.
- DRAW0, NOTIS-BG and BG-UI0 were the three that printed the terminal-type list before; with type 93 they get past it on
  both lanes.

**Empty-BRF program file (section above):** the cause is nd100x's :PROG loader starting a file whose bank 1
ends before it begins (2048-byte file, md5 a19bf5ab...). SINTRAN refuses such a file with 325B. MON lane low
reports a fix in nd100x af6d5df (NOT VALIDATED by me; queued by the core lane for the pin after round 50).

**COBOL-100-H00, corrected from lane B:** word B-137 (002075) is a local slot of the stack frame, not a list
head. The walk starts from B-135, which held 061436, so the list is not empty. The list has no end marker, so
the walk never ends. The same on both lanes; not a sintranx difference.

## Phase 2: SYSTEM tools not green, on the new build (application lane, 2026-12-22)

Build `~/m2-sxpin` (sintranx 3349b0a, ndmonlib 8381046), each program in a fresh copy of today's root (no XMSG link
entry: SINTRANX/settings/XMSG.json holds only system number 900 and the name). Lane 2: ND-PLANC.IMG copy, the program
put into work user LANE2, `SET-TERMINAL-TYPE ,93` first, one boot each. Both sides: started, 20 to 40 s, then ESC twice.
Row list from round 50's Phase 1 rows (`~/ts50-work/res-r50-1.json`). Logs: `~/app-ue/logs-bas72-sys-*`, `~/app-l2/sys-*`, `~/app-l2/fm1`.

| Program | sintranx | lane 2 | Result |
|---|---|---|---|
| FM-SIN-EN-C01 | `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK`, then the 34B/33B/27B/323B loop, ESC not taken | the same warning, the same loop (34B 3243 times, 323B 3229), ESC not taken | SAME |
| FILE-MAN-EN-C00 | `ERROR 24 AT 1404; PRIVILEGED INSTRUCTION`, `@` | the same, then on the console `ERROR * 15B:44B * <date> * BAK01.1404B` / `SINTRAN III Runtime System` / `Privileged inst...` | the block is the error-device report; lane 2 runs on terminal 1 (the console) as LANE2, sintranx on terminal 36 as SYSTEM. **SAME on matching terminal and user**: on sintranx's Console as LANE2 it prints the ERROR line, @, then the same error-device block on the console (instruction lane, `nd100-instruction-diffs-2026-12-23.md` section 8; the lane's run) |
| (USER-ENVIRONMENT)FILE-MAN-PRI-B00 | nothing printed, ESC not taken | nothing printed, ESC not taken | SAME |
| (BPUN-FILES)ACCRT-F00 | `USER BREAK AT 110150B` on ESC | `USER BREAK AT 110150B` | SAME |

Network programs (Phase 4, parked; compared only, nothing routed):

| Program | sintranx | lane 2 |
|---|---|---|
| (UTILITY)COS-FA-SERV-E04 | `USER BREAK AT 124032B` on ESC | `USER BREAK AT 123630B` on ESC |
| (UTILITY)COS-XFTRA-E02 | `USER BREAK AT 57162B` | `USER BREAK AT 57163B` |
| (UTILITY)XMSG-FIDO-L03 | runs until ESC, `USER BREAK AT 114426B` | `XMFIDO: Set_Privileged, position: 2, error # 16920` / `XMFIDO: ABORTS, cannot initialize.` **SAME on matching user**: run as LANE2 on sintranx it prints these two lines and @, as lane 2 does; the `USER BREAK AT 114426B` came from running it as SYSTEM (instruction lane, `nd100-instruction-diffs-2026-12-23.md` section 8; the lane's run) |

## Round 51: the three rows that now stop on a file, traced (application lane, 2026-12-22)

All three stopped at the terminal-type question in round 50 (type 0). With DEVICES.JSON type 93 in round 51 they
go further and reach a file. Read from `~/ts51-work/mon-logs` and one sintranx rerun of STAR-TREK (`~/app-ue/logs-bas72-st`).

| Row | The call that fails | Cause | Routed to |
|---|---|---|---|
| STAR-TREK (GAMES) | 50B OpenFile "DDB093:VTM" gives 56B, then 64B prints NO SUCH FILE NAME; it falls back to DDB999 (GAMES has DDB999-G02:VTM) and shows the generic terminal list | the root has no DDB093*; the floppy catalogue has DDB093-7S-G02, -7S, -7B-G02, -7B, -N and -O (:VTM). Root change | core lane |
| UE-MEMAIN-C03 (USER-ENVIRONMENT) | 50B OpenFile "(USER-ENVIRONMENT)UE-ME-SW-C:NDPF" gives 56B ("UE Menu Editor. Error in: Open NDPF file") | installer data: UE-ME-SW-C03:NDPF is on floppy 210518C03-SW-01D. Waits for the UE installer | core lane |
| UE-RUN-C03 (USER-ENVIRONMENT) | #68 257B OpenFileInfo "UE-ERMSG-SW-D:ERR" gives 56B; #69, 50B OpenFile on the same name, succeeds (file 101B) | the file exists only as (SYSTEM)UE-ERMSG-SW-D00:ERR: 50B finds it, 257B does not. Measured on lane 2 (probe M2QU, as LANE2): SYSTEM's FMAC-1408D and the shortened FMAC-14, not open, give 255B, so 257B looks in SYSTEM and takes a shortened name as 50B does. Built in ndmonlib 77c8f65 (BUGS M185). It then stops at "Profile server not available" (installer data) | MON lane high |

## Round 50's "prints nothing" rows on lane 2 (application lane, 2026-12-22)

Round 50 has 86 rows that print nothing on sintranx (`~/ts50-work/res-r50-1.json` and `-2.json`). Left out: 10 network
or XMSG rows (COS-FA-SERV, COS-XFTRA, XMSG-FIDO, NFS-FSTAD, TCCOM, FTP-SERVER, TELNET-SERV, X25-CLEAR, XMSG-KERNEL) and the
27 NOTIS rows (compared in the NOTIS sections above). ACCRT-F00 and FILE-MAN-PRI-B00 were compared in the Phase 2 section.
The other 48 ran on lane 2: a copy of ND-PLANC.IMG, the program put into user LANE2, `SET-TERMINAL-TYPE ,93` first,
then the program, 20 s, ESC twice. First four to a boot; the 26 whose result could not be trusted because an earlier
program in the same boot never came back to @ were run again, one to a boot. Transcripts: `~/app-l2/pn-<n>`.

**Tally: 47 of 48 print nothing on lane 2 either. 1 prints something: XBU0001R.**
- XBU0001R (UTILITY): lane 2 prints `XBU0001R, Text=Rutinfel, status=21`. The calls are the same on both lanes:
  315B LAMUFunction gives 25B (= 21 decimal), then the text goes out by 2B OutByte with T=2, the error device
  (round 51's log `XBU0001R-20261222-204721-T43-15.LOG`; lane 2's `GMON 2B P=040462 T=000002`). Lane 2 runs on terminal 1,
  so the error device is its own screen; sintranx runs it on terminal 43 and the text does not show. The known P2-3/P2-6
  item (text by 2B to device 2 lost); the core lane has a test planned for this path.
- Not taken as differences: where ESC breaks a program (USER BREAK at 2176B, 116101B, 131005B and others on lane 2) and
  whether ESC is taken at all; these vary from run to run on lane 2 too (P2-2).

## COBOL-100-H00: parked, behaves alike on both lanes, no working input found (application lane, 2026-12-23)

Lane 2 is SINTRAN III VSX/500 L on nd100x (pack ND-PLANC.IMG, private copy, terminal type 93). sintranx is 6e93175
(ndmonlib 59aaefc). The compile form is the manual's: ND-60.144.3 section 1.3.1, `COMPILE <source>,<list>,<object>`;
chapter 11 uses `COMPILE X-001,1,X-001` (list 1 = terminal). Sources had even parity and CR LF.

| Source | Lane 2 | sintranx |
|---|---|---|
| X-001 (the chapter 11 program cut to one DISPLAY) | listing stops after line 6 `01 NAME PIC X(30).`; waits; ESCAPE gives `USER BREAK AT 2176B` | the same stop; the level-5 log shows a 1B on device 0; ESCAPE ends it with no USER BREAK line (the GREP case (a) difference, MON lane low) |
| APPCB (the chain's program), as SYSTEM | all 8 lines listed, then runs until ESCAPE (lane B: USER BREAK AT 131504B-131511B) | the same; USER BREAK AT 131522B |

No BRF was made on either side (0 bytes). Run as LANE2 on lane 2, APPCB stops after line 4 at a 50B (P=112602B) with
NO SUCH FILE NAME. The compiler sat in LANE2 there, and sintranx's only open at that stage is `(SYS)COBOL-100-H00:PROG`.
So that is the set-up, not a difference. That the two 50B calls are the same open is NOT VALIDATED.

The set in the floppy catalogue: product ND-10176 H00 is three volumes, 10176H00-D, -3S and -4S. 10176H00-D holds every
file of the other two.

| File on 10176H00-D | Pages | In the test root |
|---|---|---|
| COBOL-100-H00:PROG | 105 | SYSTEM, MD5 bf078c01af1dca5f422848b9b508d2c2, the same as the floppy |
| COBOL-ERRORS-H00:DATA | 5 | SYSTEM, MD5 5495521b6a5960af7bfe388b88cebfed, the same as the floppy |
| COBOL-1BANK-H00:BRF, COBOL-2BANK-H00:BRF | 72, 74 | missing (run-time libraries, needed only to link) |
| ISAMRT-I00:BRF and :MODE, ISAM-SERVICE-I00:PROG, ISAM-INTER-I00:PROG | 14, 3, 65, 50 | missing (ISAM, not opened by a compile) |
| VTM-BRIDGE-1/2-H00:BRF and :MODE | 35, 36, 1, 1 | missing (VTM link files) |

The compile opens only the source, the object file and the compiler itself (sintranx level-5 log). So no file the compile
needs is missing. Why the compiler reads the terminal in WORKING-STORAGE and runs on after STOP RUN would need the compiler
carved. Parked until someone takes that on. To link a program later, the two COBOL-nBANK-H00:BRF files have to be put in
the root from 10176H00-D.

## Lane-2 references for PLANC-100-C and PLANC-100-I01 with APPP3 (2026-12-22)

Lane 2 is SINTRAN III VSX/500 L on nd100x, the pack ND-PLANC.IMG (private copy), terminal type 93 set first. Source:
tools/image/nd100-probes/APPP3.PLNC. Each run: compile, BRF-LINKER-C01 with `PROGRAM-FILE "PAPPP3"`, `LOAD APPP3:BRF`,
`LOAD PLANC-1BANK-I01`, `EXIT`, then `PAPPP3`. Both programs print `HELLO, WORLD`. Linker answers in both: `FREE: P 000220-177777`,
then `FREE: P 001562-177777`.

| Compiler | Banner | Compile answer | APPP3:BRF | APPP3:LIST | PAPPP3:PROG |
|---|---|---|---|---|---|
| PLANC-100-C (put on the pack from the test root, as LANE2) | `VERSION E` | `9 LINES COMPILED. 0 DIAGNOSTICS.` | 9e4010e8757840cafd685780c0481fe7 | f74d2bf2549d1c18b6bd735a8bb65750 | 0bbd0416310a28ab8c9855ff0b98f82d |
| PLANC-100-I01 (the pack's own reentrant install, segment 132B, as SYSTEM) | `- ND-100 Planc Compiler - July 22, 1988   Version I` | `8 Lines compiled.  No diagnostics.` | 9e4010e8757840cafd685780c0481fe7 | 9775525913525b459fc19baa32c4766e | 15965049790833621273510e7e438937 |

- **PLANC-100-C on sintranx, 2026-12-23 (application lane): SAME, byte for byte.** sintranx 1b2a0e9 (nd100x 4e0303f,
  ndmonlib 45b9967), private root copy with DEVICES.JSON kept, APPP3.PLNC put in with CR LF and even parity (md5
  44af7e27). The same steps print `VERSION E`, `9 LINES COMPILED. 0 DIAGNOSTICS.`, `FREE: P 000220-177777`, `FREE: P
  001562-177777`, and the program prints `HELLO, WORLD`. APPP3:BRF 9e4010e8, APPP3:LIST f74d2bf2 and PAPPP3:PROG
  0bbd0416 are the lane-2 md5s above. A first try with the repository file as it is (LF, no parity) gave `LINE IS TOO
  LONG` and `(PARITY ERRORS)`: the input, not a difference. (EXIT prints the `9 LINES COMPILED` line again; whether
  lane 2 does too was not read.)
- The pack already holds PLANC-100-I01: `DUMP-PROGRAM-REENTRANT` answered `NAME ALREADY USED ON REENTRANT SUBSYSTEM` and
  `LOAD-REENTRANT-SEGMENT` answered `SEGMENT NAME ALREADY DEFINED`, so the run used the pack's install (LIST-REENTRANT:
  `0B 1B 132B PLANC-100-I01`), not the test root's A and B files.
- The two BRF files are the same byte for byte. The two PAPPP3:PROG files differ; why was not looked at.
- PLANC-100-B-I01 is the second segment of PLANC-100-I01 and is not run by name. Read from the file (MD5 b5cd8969...): its
  word 2, the main program address, is 0. Its 323B (at 303B) asks for segment 0: RSEGM is 0 in all 9284 27B calls of
  a sintranx run (MON log level 5). The list words themselves (0, 0, 100B, 104B, 23B, 1) come from the lane-2 debugger run in
  nd100-compilers-shell-2026-11-30.md sections 22 and 26; they were not read again.

## MON lane 2: the UE installer's FILE ALREADY EXISTS, and where UE-AUTOMATIC-LOGIN keeps its bit (2026-12-22)

**FILE ALREADY EXISTS comes from the test root, not from ndmonlib.** The run: sintranx 270b2ed
(ndmonlib 699838d), a copy of the sintranx test root with "link" taken out of XMSG.json, SYSTEM, `UE-INSTALL-C`
typed at @, `--mon-log`. The call log shows these steps in order:
- calls #1 to #413: the start, then the "Please wait" text;
- call #414: MON 317B ExecuteCommand with the line `CREATE-FILE UE-INSTALL-C:PROG 0`, answered P+1;
- right after it, the terminal shows `FILE ALREADY EXISTS`.

The test root already holds `SYSTEM/UE-INSTALL-C.PROG`: the installer itself was copied there to run it. On a
real machine the installer runs from the floppy, so SYSTEM has no such file and the create succeeds. With the
file there, real SINTRAN answers the same way: lane B section 5.16 measured CREATE-FILE on an existing name (VERS1), and
it gave `FILE ALREADY EXISTS`. So nothing needs building. A test root without that copy would show the real path.

The same run then printed `"(210518:FL-US)UE-INSTALL:PROG" DIRECTORY NOT ENTERED` and the same for
`UE-INSTAL:COM`, because this run had no floppy entered. Lane B's run (5.24) had it entered and went on.

**UE-AUTOMATIC-LOGIN's bit (carve, L07 S3CP; NOT VALIDATED by a run):**
- The command's code starts at 115537B (command table row 239).
- Its questions are "ENABLE=1/DISABLE=0:", one ending "N ALL TERMINALS ?", and "TERMINAL NUMBER:" (text
  at 115477B-115536B).
- For each chosen terminal, the loop at 115322B-115457B sets or clears one bit in two places:
  - the word read with LDATX 2 and written back with STATX 2 (115340B, 115350B), an entry reached by a
    table multiply at 115334B. Which table that is was not read;
  - word 25B of the terminal's datafield: T = 25B, then GET1L (resident 015013B), then BSET, then PUT1L
    (015016B), at 115357B-115371B and 115443B-115445B.
- Both writes use the BSET field the disassembler prints as `130`, which is bit 13B octal (bit 11).
- MON 164B (save segment) follows at 115376B and 115452B, so the setting goes back to the image and
  survives a restart. Lane B is measuring it (section 5.25 of ue-installer-commands-lane2-2026-12-21.md).

## MON lane high: reentrant segments, what is missing (2026-12-22)

Asked: which programs need a segment that LOAD-REENTRANT-SEGMENT installs, how many round-44 rows that is,
and what sintranx and ndmonlib would need for it.

**Short answer: no new structure is needed.** ndmonlib already carries LOAD-REENTRANT-SEGMENT,
DUMP-PROGRAM-REENTRANT, DEFINE-REENTRANT-PROGRAM, DELETE-REENTRANT, LIST-REENTRANT and the RT-LOADER segment
commands, in its existing segment and reentrant lists (`mon_segments.c`, `mon_command_line.c`,
`mon_rt_loader.c`). The Round 4 note above ("the :PROG file was not found", "the reentrant list is full")
is out of date. Five of the six NOTIS install files now run to the end. One stops in RT-LOADER.

**1. The install files**, each run with the `~/m2-sxpin` build on a fresh copy of the test root, as SYSTEM, with `@MODE (NOTIS)<file>:MODE,,,`.

| Mode file | Result |
|---|---|
| NCALC-DMP-SW-D03 | runs to the end. LIST-REENTRANT then lists NOTIS-CALC-SW-D03 on segment 176B. `@NOTIS-CALC-SW-D03` then started and asked `What is your terminal type?`; that was sintranx before ndmonlib 1c31bb6, not lane 2. Lane 2 answers `TOO LONG PARAMETER` to the 17-character name (`~/app-l2/nclseg` transcript), and sintranx after 1c31bb6 answers the same: SAME |
| WP-100-DUMP-N | runs to the end (WP-PRINT, NOTIS-WP, NOTIS-TF and their segments) |
| DS-LOAD-SW-D04 | runs to the end (NOTIS-DS, DS-BACKUP). It prints `NO SUCH RT-PROGRAM NAME` for DSDS and DSBS, which the file itself says to ignore |
| IR-100-DUMP-G | runs to the end (NOTIS-IR-SW-G, IR-SERVICE-SW-G, IR-UPDATE-SW-G, IR-SPADOK-SW-G) |
| BG-100-DUMP-C | runs to the end (NOTIS-BG, BG-PROD-EN-C, BG-RAST-C) |
| DUMP-DRAW-B-100 | runs to the end (NOTIS-DRAW-B) |
| ID-LOAD-SW-B06 | RED. RT-LOADER stops at `DELETE-SEGMENT-NAME IDMS1SG,,,,` with `DELETE-SEGMENT-NAME without exactly one parameter (not measured)`. The empty fields after the name were never measured. The file then uses `WRITE-SEG X,,,,,,,`, `DECLARE-PROGRAM X,,,,,`, `CHANGE-RT-DESCRIPTION IDMS,45,IDMS1SG,,0,0,1,2,,,,,`, `DELETE-SEGMENT X` next to `DELETE-SEGMENT-NAME X`, and `@CLEAR-REENTRANT`. Lane B has been asked to run these lines on lane 2 |

**2. The round-44 rows that loop on segment calls.** In `~/ts44-work`, 52 of the 236 logs end in the same
four calls, over and over: 34B (from 13B), 33B (from 15B), 27B GetRTDescr (from 46B, answer A=0, writes 0 0
at 52B-53B), and 323B SegmentOverlay (from 304B, P+1). Examples: NCALC-S2-SW-D03, DS-SEG1-D04, BG-UI1-EN-C04,
DRAW1-B04, IR-DB-SW-G03, WP-IO-N09, PG-EDITOR-K66, OR-JULIE-C00, OEC-EDIT-A00, PLANC-100-B-I01. One more
row, BG-UI0-EN-C04, is different: it shows its screen and then swaps its own segments 140B, 142B, 77B and 100B
95 000 times until the runner stops it. Its segments are there, so that row does not lack a segment.

These 52 files are the PARTS that an install file loads as segments (NCALC-S2 is the second segment of
NOTIS-CALC-SW-D03, DS-SEG1 of NOTIS-DS, and so on). The round runs each one on its own with `@`. Lane 2 does
the same thing with them: lane C rounds 13 to 15 traced this loop there (`lane-c-round13-2026-12-14.md`,
`lane-c-round15-2026-12-14.md`), and core round 31 compared IR-EDIT-SW-G03 on both lanes. So these rows
print nothing on both lanes. They do not fail because sintranx lacks a reentrant segment. Not checked
here: which of the 52 were traced on lane 2.

**3. What that means for the test.**
- A row for a segment part should run the part's install file, then start the subsystem by its reentrant
  name (`@NOTIS-CALC-SW-D03`), as NCALC above. Starting the part file with `@` says nothing about it.
  That is a change to the runner's rows, for the application lane.
- The only thing left in sintranx and ndmonlib is the RT-LOADER line forms of ID-LOAD-SW-B06 (table above).
  They fit in ndmonlib's existing RT-LOADER records. The plan: lane B measures, then a test that fails
  first, then the build.
- Still open from before, and not about missing segments: ESCAPE timing in the loop (question 24).

## Round 61 (core lane): all 253 rows on `~/m10-sxpin`, sintranx c888df2, ndmonlib 87544ef (2026-12-25)

- Build `~/m10-sxpin/sintranx`, md5 ba3e97499d1f91edb963e0aaa4790ae6 (nd100x 770a918, nd500x f9c16f3); round script
  `runner_lo.py` (each row logs out and closes its terminal at its end); rows in two halves of 127 and 126, each on its
  own copy of the test root; results WSL `~/ts61-work/res-r61-1.json`, `res-r61-2.json`; comparison with round 60
  `~/ts61-work/cmp-r60-r61.txt` (scripts/compare.py, counts are round 60 / round 61).
- Groups 1-4: the same counts as round 60 (group 1: 19 start, 10 print nothing, 13 SINTRAN error, 9 END OF FILE;
  group 2: 7, 3, 1 part not built, 4, 1; group 3: 20 start, 22 print nothing, 2 SINTRAN error; group 4: 4 start).
- Group 5 (138 rows): start 52 / 52, stop on a file 24 / 25, print nothing 51 / 51, part not built 1 / 0, SINTRAN
  error 3 / 3, END OF FILE 7 / 7. Against round 60's whole first half, `~/ts60-work/res-r60-1all.json` (127 rows):
  round 60 ran that half in two parts, `res-r60-1.json` (105 rows) and a rerun of the last 22 rows (`rows-r60-1b.tsv`,
  `res-r60-1b.json`), and the first comparison (`cmp-r60-r61.txt`) was made against the 105-row file by mistake, so
  its 22 "NEW ROW" lines were not new. The right comparison is `~/ts61-work/cmp-r60all-r61.txt` (0 NEW ROW).
- 16 rows print something different. 12 now show their Runtime System error on terminal 1: ACC-S-32-203900A,
  ACC-S-48-203899B, COS-COSP-VSX-E02, COS-FSART-E02, DEBUGGER-F01, DEBUGGER, FTPRT-D02, PO-PWRFAIL-D02, TCPP-D02,
  UE-FUNC-NO-B01, UE-PSERVER-C03, XMSG-FIDO-L03. XMSG-XROUT-L03 shows on terminal 1 `ERROR * 15B:0B ... BAK03.21661B /
  SINTRAN III Runtime System / Illegal monitor call / Monitor call number...142B`. PICDISP-07 went from "a part not
  built" (122B on a busy device) to "stops on a file": `Open error of TAG-NAMES-07:TAGN / NO SUCH FILE NAME`, now that
  PICDISP-01 is logged out at its row's end. TCCOM and UE-PMAN-NO-B00 differ too (not read here). Each against lane 2:
  NOT VALIDATED here.

## Round 60 (core lane): all 253 rows on `~/m5-sxpin`, sintranx cf38678, ndmonlib 789670f (2026-12-24)

- **Build:** `~/m5-sxpin/sintranx` (sintranx cf38678: nd100x ec6e3a8, nd500x 63b6b1f, ndmonlib 789670f), Release,
  warnings as errors; ctest 122/123 (link_real_app, S118); md5 35aa78d587bf49ef2b79a8fcca348192. Not m4, as first
  planned: m5 was ready first.
- **Root:** a copy of the test root (`diff -rq` equal at the start), with `DEVICES.JSON` (type 93); runner and
  counting rule of round 58, one machine on port 5897.
- **How it ran:** side 1 was cut by its time limit at 21:07 after 105 of its 127 rows (the script gave both sides
  one shared limit, too short for 253 rows on one machine), and side 2 then found the port still held by side 1's
  last sintranx. Round 59 was cut the same way and is not counted. The script now gives each side its own limit
  (200 s a row) and waits for the port first. The 22 rows left on side 1 ran 21:56-22:12, side 2 22:12-23:39.
  All 253 rows have a result.
- **Result** (WSL `~/ts60-work/res-r60-1all.json` and `res-r60-2.json`; compared with round 58,
  `~/ts60-work/cmp-r58-r60.txt`): 102 start, 24 stop on a file, 86 print nothing, 2 part not built, 22 SINTRAN
  error, 17 END OF FILE at load (round 58: 103 / 25 / 86 / 0 / 22 / 17). Moved:
  - NC-A06:DOM (SYSTEM): starts -> a part not built: `GetTimeUsed (114B): the host gives no
    instructions-a-second of this machine's CPU`. A stop by name for a part not built, newer than round 58's
    build.
  - PICDISP-07 (OTS-CRS-SOURC-1): stops on a file -> a part not built: `ReserveResource (122B) from an ND-100
    program, wait flag 0: waiting for a busy device was not measured` (device 310B). In round 58 it passed that
    call. Who holds 310B is not known: the call logs of the round are cut; a rerun with full logs is queued for
    MON lane low.
  - 14 rows differ only in what they wrote on terminal 1: in 13 only the date and time (checked by taking the
    time stamps out), in TCCOM only where its endless message loop was cut.
  - UE-PSERVER-C03 is in the result (side 2): SINTRAN error in both rounds, and terminal 1 gets the error-device
    block `BAK13.146252B / SINTRAN III Runtime System / Illegal monitor call / Monitor call number...105B` in both.
- **Round 60 against round 44** (lane 7, 2026-12-24; both rounds re-sorted with round 60's `kind_of()`, which gives
  round 44's stored kinds for all 253 rows; files `~/ts44-work/res-r44-1.json`, `-2.json` and the round-60 files):
  starts 121 -> 102, prints nothing 86 -> 86, stops on a file 23 -> 24, SINTRAN error 22 -> 22, END OF FILE at
  load 0 -> 17, a part not built 1 -> 2. 25 rows moved:
  - 17 :BPUN rows, starts -> END OF FILE at load: CONFIGURATIO-C08, DMAC-1915G, ENCOS-SER-B0/B1/B2/B3-B01,
    ENCOSE0-DUMP, FS, INSTRUCTION-B, MEMTOF-2326A, RONNY, RTC, TCP-SER-B0/B1/B2/B3-D02, XDA0002. These follow the
    round 53 and 54 changes to how a :BPUN row is started and counted (see those rounds' headings below); that
    every one of the 17 moved there is NOT VALIDATED.
  - starts -> stops on a file: INSTALL-DS-D, UE-MEMAIN-C03, STAR-TREK.
  - starts -> a part not built: NC-A06:DOM (114B); stops on a file -> a part not built: PICDISP-07 (122B).
  - a part not built -> SINTRAN error: INSTALL-FH-C01.
  - stops on a file -> starts: PED-ENG-J:BPUN; SINTRAN error -> starts: BM-FILERE-B02:DOM.
  - Which round between 45 and 58 made each move, and why: NOT VALIDATED (only 44 and 60 were compared).
  - The three "starts -> stops on a file" rows, traced by lane 7 (stored results of rounds 44, 45, 48, 49, 50, 56,
    57, 58 and 60 re-sorted; 46, 47 and 51-55 have none; MON logs `~/ts60-work/mon-logs/`; not re-read by the core
    lane):
    - INSTALL-DS-D (SYSTEM), between round 45 and 48: the copies from `(210691D:F-U)` (DS-XCOM:PROG,
      DS-INSTALL-D:XCOM) give `DIRECTORY NOT ENTERED` and `NO SUCH FILE NAME` (rounds 48 to 57 also printed `NO SUCH
      PAGE` and `Error When Starting the Installation Procedure`; round 60 does not, lane 7's correction). The copy is 317B (#88, #168 COPY); no MON call returns an error, the text is
      SINTRAN's own. Whether round 45 already stopped there is NOT VALIDATED (its stored text is cut). Log
      `g5897-04/INSTALL-DS-D-20261224-203532-T42-13.LOG`.
      **Settled (MON lane high; round-60 text checked by the core lane, 2026-12-24): ROUND SET-UP, SAME as lane 2, not
      a sintranx defect.** The round never enters floppy 210691D. Round 60's start text is exactly: INSTALL-DS-D /
      `--->  Start Installation of  NOTIS-DS` / `Please Wait     (Copying Two Files)` / `Copying File  DS-XCOM:PROG
      ...` / `"(210691D:F-U)DS-XCOM:PROG"` / `DIRECTORY NOT ENTERED` / `Error Message: ` / `DIRECTORY NOT ENTERED` /
      `NO SUCH FILE NAME` / `NO SUCH FILE NAME` / `@`, with no NO SUCH PAGE and no "Error When Starting" (those were
      round 54's). Lane 2 without the floppy gives the same lines in the same order
      (`ue-installer-commands-lane2-2026-12-21.md` section 5.31; empty lines not compared). With the floppy entered
      lane 2 copies both files; that comparison is the NOTIS lane's DS work.
    - UE-MEMAIN-C03 (USER-ENVIRONMENT), at round 57: it no longer lists terminal types first and goes on to `UE Menu
      Editor. Error in: Open NDPF file / Status code: 46D / NO SUCH FILE NAME`, from #59, 50B OpenFile, error 56B, on
      the name `(USER-ENVIRONMENT)UE-ME-EN-C'`, type NDPF (MON lane low's reading). The round-60 root copy
      (`~/ts60-work/root-src/USER-ENVIRONMENT`) has no such file and no file of type NDPF, so 56B is the right answer
      for this root; MON lane low sees no ndmonlib change. Why round 56 and before listed terminal types first cannot
      be read (round 56's log keeps only the last 64 KB of 120,599 bytes, with no 50B left). That lane 2's pack
      holds the file is NOT VALIDATED; if the UE install makes it, the row waits on Question 68. Log
      `g5897-00/UE-MEMAIN-C03-20261224-220319-T52-8.LOG`.
      **On the floppies (core lane, 2026-12-24, catalogue `catalog/floppies.json`, checked):** the only UE-ME-EN file
      is `UE-ME-EN-C02:NDPF` (32 pages, 65536 bytes; with `UE-ME-EN-C02:CONF`) on 210518C02-EN-01D (md5
      c339bde88a55217fd71d5cf62e744eb5, FLOPPY-USER). No C03 floppy holds a UE-ME-EN file; the C03 disk 1
      (210518C03-XX-01D) holds UE-MEMAIN-C03, UE-MEUTIL-C03 and UE-MENU-C00 only. So the menu editor's data file for
      C03 is not on any floppy Ronny has; the C02 one is. Whether UE-MEMAIN-C03 takes the C02 file (the short name
      `UE-ME-EN-C` would find it) is NOT VALIDATED. Should the test root get it: it belongs to the UE install, so it
      goes with Question 68 rather than as a lone copy.
    - STAR-TREK (GAMES), at round 57: prints `NO SUCH FILE NAME` before the terminal-type list. The call is NOT
      VALIDATED: the stored logs of rounds 58 and 60 keep only the last 64 KB of 837,235 bytes, and round 57's is
      empty. Needs a run with the whole MON log. Likely the case of Question 44 (with terminal type 93 STAR-TREK
      opens `DDB093:VTM`, gets 56B NO SUCH FILE NAME and falls back to the plain list); that it is this call is
      NOT VALIDATED until that run.
    - Both round-57 moves come at the round where the terminal type became 93 (DEVICES.JSON, round 57's heading);
      that they are linked is NOT VALIDATED.

## Root change 2026-12-23 14:12 (core lane): the Ada domain files in DOMAIN-USER

- With the coordinator's leave, after round 57; no sintranx ran on the root (pgrep). Backup of the folder before:
  `~/core-rootbak-du-1412`.
- Copied byte for byte from NLL.IMG (md5 ea6f132b32aeab714eb9de3c3deb1671), user DOMAIN-USER, extracted with
  `ndtool -x -F 'DOMAIN-USER/*'`. No side files: the folder had none before either. md5 after the copy:
  DESCRIPTION-FILE.DESC 713b8ce5d3f969c3446d7aa312ab787a, LINKAGE-LOAD-H02.DSEG f6124632d45459af12fd0c9f12c2e797,
  LINKAGE-LOAD-H02.PSEG 3105e530df69fede93af2da61c513d55, SCRATCH-SEG-01.DSEG b7828e604eee06af95b63535580f6d02,
  SCRATCH-SEG-01.PSEG ca9c491ac66b2c62500882e93f3719a8, LINKAGE-LOAD-H02.LINK and SCRATCH-SEG-01.LINK empty
  (d41d8cd98f00b204e9800998ecf8427e). CONVERT-DOM-A03.DOM was already there with the same bytes and was not
  touched.

## Round 58 (core lane): all 253 rows on sintranx 6dacbf0, ndmonlib 678a97b, at terminal type 93 (2026-12-23)

- **Build:** `~/m2-sxpin/sintranx` at sintranx 6dacbf0: nd100x 35fe7ed (nd500x 9728226), ndmonlib 678a97b.
  Tests 121/122 (link_real_app, S118); binary md5 6f7d2ef74322aaf0632e5ce276e1639c.
- **Root:** a copy of the test root that keeps `DEVICES.JSON` (type 93), as round 57. Runner: `runner-s.py` (the
  log-in waits for its `@`).
- **WSL restarted from low memory at 18:36:09 and 19:19:29** and killed the run twice; rows already saved were
  kept and the rest run on ONE machine (port 5897) until 20:36. Logs of the cut runs: `~/ts58-work/old-logs-1836`,
  `old-logs-1919`.
- **Result** (`~/ts58-work/res-r58-1.json`, `-2.json`; compared with round 57's three files,
  `~/ts58-work/cmp-r57-r58.txt`): 103 start, 25 stop on a file, 86 print nothing, 0 part not built, 22 SINTRAN
  error, 17 END OF FILE at load (round 57: 102 / 25 / 85 / 0 / 24 / 17). Moved:
  - SNA-3270-SW-C032 (UTILITY): prints nothing -> starts; it draws its screen. Cause NOT VALIDATED.
  - TRON-48-NO (GAMES): SINTRAN error -> starts; banner and title text, no error this time (round 57's
    ERROR 24 AT 150343 did not come back). Cause NOT VALIDATED.
  - OR-EDITOR-C00: starts (STACK OVERFLOW AT 004122B) -> prints nothing. Run again alone: prints nothing
    again.
  - OR-INVEDIT-C00: SINTRAN error (NO SUCH SEGMENT NAME) -> prints nothing, ESCAPE gives USER BREAK AT 21B; run
    again alone: USER BREAK AT 22B.
  - Lane 2 (ND-500 lane, 2026-12-23, `~/n500-lane/or-OR-EDITOR-C00`, `or-OR-INVEDIT-C00`): both print only
    the echo of their name; HELP is not echoed and ESCAPE and RETURN give no `@`. So OR-EDITOR-C00 in round 58
    is SAME as lane 2; OR-INVEDIT-C00 differs only at ESCAPE (sintranx: USER BREAK AT 22B; lane 2 ignores it),
    the kind of BUGS M129. Why lane 2 ignores ESCAPE there: NOT VALIDATED (no MON trace in that run).
  - 14 rows differ only in what they wrote on terminal 1 (dates and addresses not checked).

## Root change 2026-12-23 21:59 (core lane): ND-500-MONITOR made a reentrant program

- With the coordinator's leave, after round 58; no sintranx ran (pgrep). Backup of the whole root before:
  `~/core-rootbak-n5m-2159` (checked equal with `diff -r`). md5 of every root file before and after:
  `~/core-n5m-before.md5`, `~/core-n5m-after.md5`.
- Typed once through sintranx itself (`~/m3-sxpin/sintranx`, md5 d6d33a930f7f55192a1ca661926a15d0, logged in as
  SYSTEM): `DUMP-PROGRAM-REENTRANT ND-500-MONITOR,(SYSTEM)ND-500-MON-J:PROG,N5MON`. Answer: the `@` prompt, no
  text.
- Result: SEGMENTS.JSON (1d924290d424a6395079c759ae29b43b -> 376b640ac41555b97327eedc81298ac5) gains segment 138
  N5MON, file (SYSTEM)ND-500-MON-J:PROG, 124 pages, and the reentrant entry ND-500-MONITOR, start and restart 9,
  segment 138; new `SEGMENTS/212.SEG` (91cd589e46bae96b158d6ace2b724af5, 253952 bytes). The ID1B and ID2B entries
  moved place in the file, same values.
- Also changed by the start itself, not by the command: USERS.JSON (dc0a7b07c847cf88684eb33faa6ca895 ->
  28da3db320535cd6c8ed203e340bfe7b: ndfs.last_entered and enter_count), SYSTEM-OUTPUT-1.SYMB (start-up output
  appended), new ND-500-MON-J.PROG.xat, and the .xat side files of LOAD-MODE.BATC and four COS-* files in UTILITY.
  That these come from the start-up and not from the command: NOT VALIDATED (no start without the command was
  compared).

## Round 57 (core lane): all 253 rows on sintranx 64fc3cf, ndmonlib 5287224, at terminal type 93 (2026-12-23)

- **Build:** `~/m2-sxpin/sintranx` from `~/m2-sxpin/sx-src` at sintranx 64fc3cf: ndmonlib 5287224, nd100x
  0c3ce6f. Tests 121/122 (link_real_app); binary md5 f876db24781523d2f2c36ab9022a4446.
- **Root:** a copy that keeps `DEVICES.JSON` (question 54: the file is Ronny's), so every terminal started at
  type 93, not round 56's 0. That alone moves rows that ask for a terminal type (see below).
- **Runner:** round 56's, plus the Console (SINTRAN terminal 1) opened and read per row (`rp57.py`). Of the rows,
  82 left the Console empty; 8 put device-2 text there.
- **WSL restarted at 13:57:32** (cause not known; no event log entry) and killed the run at 247 of 253 rows. The 6
  missing rows and 4 rows whose log-in was cut short (the runner went on before the `@` came) were run again at
  14:00 to 14:04 with a runner that waits up to 30 s for the `@` (`runner-s.py`, `res-r57-s.json`). All 4 cut rows
  then start.
- **Result** (`~/ts57-work/res-r57-1.json`, `-2.json`, `-s.json`): 102 start, 25 stop on a file, 85 print
  nothing, 0 part not built, 24 SINTRAN error, 17 END OF FILE at load (round 56: 105 / 23 / 86 / 0 / 22 / 17).
  Moved:
  - SNA-3270-SW-C032 (UTILITY) and UE-MEMAIN-C03: at type 93 they no longer print a terminal-type list; they
    draw their screen. The runner's classes "prints nothing" and "stops on a file" for them come from the screen
    text, not from an error. Set-up difference (terminal type), not a code change.
  - STAR-TREK (GAMES): start -> stop on a file: it now prints "NO SUCH FILE NAME" before its terminal-type list.
    SAME as lane 2 (instruction lane, `nd100-instruction-diffs-2026-12-23.md` section 9): lane 2 prints the same
    with GAMES/DDB999-G02:VTM on the pack. It came with terminal type 93: there is no DDB093 file.
  - TRON-48-NO (GAMES): start -> SINTRAN error (ERROR 24 AT 150343), after the same banner as round 56. Lane 2
    gives USER BREAK AT 2176B, as round 56 did, and the error did not come back on the same binary (instruction
    lane); sent to MON lane low. Cause NOT VALIDATED.
- **Round 56's 22 SINTRAN-error rows on lane 2** (instruction lane, same page section 9, each as its round-56
  user): 20 SAME (two only once lane 2 has the same files: UE-PSERVER-C03 with UE-ERMSG-EN-D00:ERR, TCPP-D02 with
  the six AIP-*:SYMB files); F32-MAC-1628C differs only by its start registers; TEST-REAL:DOM differs by
  sintranx's "TEST-REAL.DOM:" prefix before SINTRAN's own FREE SEGMENT NOT FOUND text (core lane, queued). Open:
  the error report on the Console after ILLEGAL MONITOR CALL 125 (ndmonlib 9433440, not in this build).
  - OR-EDITOR-C00: prints nothing -> starts; OR-INVEDIT-C00: prints nothing -> SINTRAN error. Their ESCAPE answer
    changed (STACK OVERFLOW AT 004122B / NO SUCH SEGMENT NAME); the silent-rows lane compares them with lane 2.

## Round 56 (core lane): all 253 rows on sintranx 1b2a0e9, ndmonlib 45b9967, at terminal type 0 (2026-12-23)

- **Build:** `~/m2-sxpin/b2` at sintranx 1b2a0e9: ndmonlib 45b9967 (the ESC restart after 60B 15B with the registers
  of the last 60B, B included), nd100x 4e0303f (sets B from ndmonlib, `escape_b_host`), nd500x 7ba7cba. 1396
  compiled files, 0 from `~/repos`; tests 121/122 (link_real_app); binary md5 0f37cc9341e82af3cda93328114aeca8.
- **Root:** the copy at 10:30 (1218 files), with `DEVICES.JSON` taken out of the copy: every terminal started at
  type 0, as lane 2's do. This is the one round run at type 0. Ronny answered question 54 since: the file is his
  and stays, so from round 57 the copies keep it (type 93).
- **Runner:** round 55's, plus terminal 1's output kept per row as `term1` (`rp56.py`). This did not work: `term1`
  is empty for every row. MCP terminal 1 is an ordinary window on another SINTRAN terminal. Device-2 text goes to
  SINTRAN terminal 1, the Console window (`s_console1`), which the runner never opened. Checked on a scratch root
  with NFS-FSTAD-A00: 88 bytes with T=2, none on MCP terminals 1 or 2. Once the Console was opened from the start
  menu, the text was on its terminal. Round 57's runner opens the Console and reads that terminal (`rp57.py`).
- **Time:** 10:30 to 11:57. **Result** (`~/ts56-work/res-r56-*.json`, `cmp-r56.txt`): 105 start, 23 stop on a
  file, 86 print nothing, 0 part not built, 22 SINTRAN error, 17 END OF FILE at load (round 55: 99 / 26 / 86 / 3 /
  22 / 17). Moved:
  - ID-SETLNG-1-B03 (NOTIS), ND-500-MON-J and PLANC-100-C: part not built -> start. The ESC restart after 60B 15B
    now runs. ND-500-MON-J then prints its banner and `ND-5000:`. The ESCAPE text of PLANC-100-C and
    ID-SETLNG-1-B03 is still "STACK OVERFLOW AT"; ndmonlib 20d84f9 (the restart address for its own terminal only)
    is for that and comes in the next batch.
  - STAR-TREK (GAMES), UE-MEMAIN-C03 and UE-RUN-C03: stop on a file -> start. At type 0 they print the
    terminal-type list and wait for a choice. Not compared with lane 2 row by row.

## Round 55 (core lane): all 253 rows on sintranx 2e8e198, ndmonlib e4b6a3e (2026-12-23)

- **Build:** `~/m2-sxpin/b2` from the own clone `~/m2-sxpin/sx-src` at sintranx 2e8e198, which carries ndmonlib
  e4b6a3e (237B takes back 26c14f1: SYSTEM on another user's file stops by name again; 257B: a short name that fits
  two files gives 57B), nd100x 1f47032, nd500x aa0f74c. 1396 compiled files, 0 from `~/repos`. Tests 121/122
  (link_real_app). Binary md5 15e7c9bfed6172e061f8a1946ac4ab3a. sintranx CI for 2e8e198 is green (pushed: libssh
  answered); its macOS job needed two reruns of that job alone because no runner took it.
- **237B:** the Ada fix 26c14f1 is not in this build (taken back), so no row was expected to move on 237B.
- **Root:** the copy at 07:58 (1219 files). It still holds `DEVICES.JSON`, so every terminal started at type 93,
  not lane 2's 0 (question 54). Round 56 takes it out of its copy.
- **Runner:** round 54's. **Time:** 07:58 to 09:26.
- **Result** (`~/ts55-work/res-r55-*.json`, `cmp-r55.txt`): 99 start, 26 stop on a file, 86 print nothing,
  3 part not built, 22 SINTRAN error, 17 END OF FILE at load (round 54: 101 / 26 / 86 / 1 / 22 / 17). Moved:
  - ID-SETLNG-1-B03 (NOTIS), ND-500-MON-J and PLANC-100-C: start -> part not built. Each now stops by name after
    60B 15B set the ESC restart address 000011: "SINTRAN restarts the program there, with registers that are not
    measured" (ndmonlib e4b6a3e `src/support/mon_nd500_state.c`, BUGS M190). The registers of that restart were
    measured since (ndmonlib e1d36fd, not in this build); the next batch carries it, with nd100x's B change
    (`escape_b_host`). Why these three rows reached the restart in round 55 and not in round 54 was not read.
  - SNA-3270-SW-C032: part not built -> start. It now gets past 332B and sets up its 3270 screen. Not compared
    with lane 2.

## Round 54 (core lane): all 253 rows on sintranx 37e9a00, ndmonlib 1c31bb6, an END OF FILE bucket (2026-12-23)

- **Against lane 2, row by row (MON lane low):** `round54-vs-lane2-2026-12-23.md` has the 69 non-network rows that
  give a SINTRAN error, stop on a file, or print nothing outside the 27B/323B loop. 52 are the same as lane 2, 8 are
  the same apart from a break address, 4 differ only because of the root, and 5 differ. Each
  row names its owner. This is Phase 2's green-or-red list.

- **Build:** `~/m2-sxpin/b2` from the own clone `~/m2-sxpin/sx-src` at sintranx 37e9a00, which carries ndmonlib
  1c31bb6 (libxmsg 47fcbab), nd100x f284a5f, nd500x 9c2b00b, and sintranx a4ea9e5 (the error block in a window on
  terminal 1). 1396 compiled files, 0 from `~/repos`. Tests 121/122 (link_real_app). sintranx's CI for 37e9a00 has
  not passed: git.libssh.org did not answer (question 49).
- **Root:** the copy at 04:52 (1219 files), round 53's plus NOTIS's pages used set to 7236 (question 46).
- **Runner:** round 53's, plus one rule: a LOAD-BINARY start text of only `END OF FILE` counts as its own result,
  "END OF FILE at load", as lane 2 gives the same for those rows (application lane, nd-lang 52e609af4).
  **Time:** 04:52 to 06:20.
- **Result** (`~/ts54-work/res-r54-*.json`, `cmp-r54.txt`): 101 start, 26 stop on a file, 86 print nothing,
  1 part not built, 22 SINTRAN error, 17 END OF FILE at load (round 53: 116 / 26 / 86 / 3 / 22, and the 17 counted
  as start). Moved:
  - The 17 :BPUN rows that give END OF FILE, by the new rule only; the program's text is the same.
  - OR-MAIN-EN-C00: part not built -> start. 315B function 4 now answers 271B as lane 2 (ndmonlib 29049d1); it
    then shows "NTX:Initializing - WAIT -". What it does after that was not compared with lane 2.
  - XIN0001U-A00: part not built -> start. 257B now answers 057B as lane 2 (ndmonlib 34025a6); it then prints
    "Fel 39 i ReadFile : No such user name in main directory". Not compared with lane 2.
- **Rows checked by hand against lane 2:**
  - NCALC-S1-SW-D03 (as NOTIS) now prints "UE-ERRORMESSAGES not available ... ERRCODE = 73B", the 73B lane 2 gave;
    in round 53 it gave 56B. The change is NOTIS's pages used (question 46).
    Where they part after that (application lane, 2026-12-23): nowhere. Both end at the same place, the MON 50B
    open of `UE-ERMSG-SW-B'` (P=162546). The program needs the Swedish User Environment error file of version B.
    The floppy catalogue holds no UE-ERMSG-SW-B file (and no NCALC file at all). The test root has only
    UE-ERMSG-SW-C09 and SW-D00, and lane 2 with all of the root's UE-ERMSG files still failed that open. So
    the stop is a product file that no source we have holds. Not a sintranx or ndmonlib fault. Sent to the
    coordinator. The way past it is a real UE-ERMSG-SW-B, or the English NCALC, if one is found.
  - BG-UI0-EN-C04 (NOTIS-BG, English), driven past its menu, 2026-12-23. Lane 2: `~/app-l2/bgk1`, `bgk2`, ND-PLANC
    pack with the test root's NOTIS files and the BG segments loaded as SYSTEM (as `seg52-bg`). sintranx: a fresh
    root copy, as SYSTEM, typed `(NOTIS)BG-UI0-EN-C04`. Both with `SET-TERMINAL-TYPE ,93`, then the same keys
    without RETURN:
    - start: "Cannot find the BG-PRINTERS file on your user or on user SYSTEM", then the `BG:` menu (Create,
      Work-area, Archive, Services): SAME;
    - `W`: the Work-area menu (Go-to, List, Clear): SAME;
    - `C`: `Clear from Work-area:` with a field of 8s: SAME;
    - `ABC` and RETURN: `"ABC" not found`, back to the `BG:` menu: SAME;
    - `S`: the Services menu (Defaults, Analyse, SINTRAN): SAME;
    - two ESCs: nothing printed on either side, and the program stays in its menu;
    - `D` after them: the Defaults screen (Active help line /On, Page border on screen /Off, Default drawer,
      Default folder, Default print device): SAME (lane 2's came from the runner's LOGOUT letters).
    No difference found, nothing to route. Not driven further: creating a chart (needs a data table) and printing
    (no BG-PRINTERS file on either side).
  - NOTIS-ID-B06N, XMSG part, parked (XMSG is parked). Run from terminal 39 on lane 2 and terminal 36 on
    sintranx, the call order counted from the program's first call: after each MON 30B (calls 33, 50, 184) lane
    2 makes 4 or 5 more MON 200B calls than sintranx, and some answers differ, for example A=161616B on lane 2
    against A=161610B on sintranx. Recorded only.
  - PLANC-500-G00 (the ND-500 compiler with the smallest gap: the test root has the whole chain; it has no
    COBOL-500 or PASCAL-500, and the floppy catalogue holds no file of the three). Test program (PLANC)HELLO500:PLNC
    from the lane-2 pack, copied only into private copies (Question 53). Steps logged in
    `~/app-ue/logs-bas72-p5b/CHOICES.txt`.
    - Lane 2 (`~/app-l2/p5a`, as SYSTEM, the image README's recipe): `ND PLANC-500`, `COMPILE ...`: `9 LINES
      COMPILED. 0 DIAGNOSTICS.` (NRF md5 4319b05b); `ND LINKER` lists the terminal types (type 0), answer 2;
      OPEN-DOMAIN, `LOAD HELLO500` (P01 64B, D01 2354B), `CLOSE` runs the PLANC auto job (SPECIAL-LOAD PLANC-LIB,
      PLANC-LIB-F00), EXIT; `ND HELLO500` prints `HELLO FROM PLANC-500 ...`.
    - sintranx `ND PLANC-500-G00` and `ND LINKER-B01`: `[STOP] N500M (60B) function 10B` at P=146256, the stop
      FORTRAN-500 has (core lane, the ND-500 domain hook). Log `~/app-ue/logs-bas72-p5`.
    - sintranx bare names (`PLANC-500-G00`, `LINKER-B01`, `HELLO500`) with `SET-TERMINAL-TYPE ,2` first: SAME as
      lane 2 at every step; NRF and LIST byte for byte lane 2's. Log `~/app-ue/logs-bas72-p5b`.
    - Without a type set, sintranx's terminal 36 is type 93, and the linker works in its screen mode
      (`QPL10\PL20...`, then field editing). Lane 2 at type 93 (`~/app-l2/p5c`) does the same and still links and
      runs HELLO500 when no "2" answer is typed. sintranx at type 93 without the "2" line: not rerun (the binary was
      being rebuilt). No difference found, nothing routed beyond the known 60B stop.
  - Ada A00 on lane 2, compile, link and run (the reference for the sintranx Ada run after the rebuild,
    2026-12-23, `~/app-l2/adr`): a copy of `~/lane2-packs/ada-a00/ADA-A00.IMG` (md5 81ececcd), as ADA-TEST,
    ADA-DEMO-A00:ADA from that pack's ADA-COMMON, the steps of ada-link-load-2026-12-01.md 13.3 with the empty
    answer to `PARENT-LIBRARY-PARTITION-NAME:`. `COMPILE ADA-DEMO 0`: `*** NO DIAGNOSTICS ***`, 2587 code bytes,
    552 data bytes. `ND LINK-LOAD-ADA`, `SET-DOMAIN "TEST"`, `OPEN-SEGMENT "TEST",,`, `ADA-PROGRAM-LOAD HANOI
    TEST`: IO_EXCEPTIONS, TEXT_IO, HANOI, the entry table and the run-time system loaded (Program 136671 P01,
    Data 23640 D01). `ND TEST`, `4`: all 15 moves drawn, then @.
  - Ada A00 install on sintranx 64fc3cf (2026-12-23): 274B (#1371) now returns skip A=0 D=0 T=41B; lane 2's
    ada6 trace gave T=12B, and why the two differ is not checked. The second 274B (A=1 on lane 2) is not reached.
    The new stop is 317B `CREATE-FILE (ADA-COMMON)ADA-INST-DD-A00:PROG,,`, answered `[STOP] ... CREATE-FILE with
    more than two parameters` at P=054713, after `Checking ADA-COMMON is correctly set up`. Routed to MON lane
    high. Log `~/app-ue/logs-bas72-adaR/INSTALL-ADA-A00-20261223-122631-T36-1.LOG`, call #1796.
  - FMAC-1920C: prints nothing, and ESCAPE gives "USER BREAK AT 101260B". Lane 2 alone gives the same kind of
    result with "USER BREAK AT 64334B" (lane B). The address differs; the words in low memory differ (lane B's
    trace, ndmonlib BUGS M99).
  - FILE-MAN-EN-C00, DEBUGGER and DEBUGGER-F01 still show only the ERROR line on the row's terminal: the round
    runs on a terminal other than 1, so the error block now goes to terminal 1, which the runner does not read.
  - PED-ENG-J still gets sintranx's own refusal; ndmonlib 7351575 fixes it in the next batch.
- **[STOP] lines:** SNA-3270-SW-C032 at 332B only. ndmonlib 44da822 answers its own terminal's number; it comes in
  the next batch.

## Round 53 (core lane): all 253 rows on sintranx 681c8d9, ndmonlib 6171f51, :BPUN rows by LOAD-BINARY (2026-12-23)

- **Build:** `~/m2-sxpin/b2` from the own clone `~/m2-sxpin/sx-src` at sintranx 681c8d9. It carries ndmonlib
  6171f51 (libxmsg 47fcbab), nd100x 6439851 and nd500x 6507300. 1396 compiled files, 0 from `~/repos`. Tests 121/122
  (link_real_app). This build does not yet hold sintranx a4ea9e5 (the error block in a window on terminal 1).
- **Root:** the copy at 02:00, the same as round 52's (1219 files). Each group ran on a fresh copy of it.
- **Runner:** round 52's, with one change: a row whose file is a :BPUN is started with `LOAD-BINARY <name>`, not
  by its bare name, as SINTRAN III answers NO SUCH FILE NAME to the bare name (application lane, lane 2).
  48 of the 253 rows are :BPUN rows. **Time:** 02:00 to 03:28.
- **Result** (`~/ts53-work/res-r53-*.json`, `cmp-r53.txt`): 116 start, 26 stop on a file, 86 print nothing,
  3 part not built, 22 SINTRAN error, the same as round 52. **No row moved:** the :BPUN rows give the same kind
  of result through LOAD-BINARY as by name.
  - Two things the counting gets wrong, seen in the :BPUN rows. Neither is fixed in the runner yet:
    - 17 :BPUN rows count as "start" with only `END OF FILE` before the `@`, for example ENCOS-SER-B0-B01,
      TCP-SER-B1-D02, DMAC-1915G and RTC. What lane 2 prints for them was not compared.
    - PED-ENG-J counts as "start" with sintranx's own refusal, "LOAD-BINARY: not done: the name is not in the own
      user but fits a f..." (the rest of the line not read). Whether lane 2 takes it was not measured.
    - Lane 2, application lane, 2026-12-23 (`~/app-l2/bp53`): each file was put under its own user, and LOAD-BINARY
      was typed logged in as that user, as in round 53. All 17 print `END OF FILE` and go back to @: **SAME** for
      ENCOS-SER-B0..B3-B01, ENCOSE0-DUMP, XDA0002 (UTILITY); TCP-SER-B0..B3-D02 (TCP-IP); FS, CONFIGURATIO-C08
      (RONNY); DMAC-1915G, INSTRUCTION-B, MEMTOF-2326A, RTC (BPUN-FILES); RONNY (SYSTEM). None said NO SUCH FILE
      NAME, so each file was found. So these rows are not "start" rows: the runner's count is wrong, not sintranx.
    - PED-ENG-J, logged in as BPUN-FILES, with the file only in SYSTEM: lane 2 loads it and the program runs, printing
      "UE-ERRORS-ENG-A:ERR missing, PED terminated" and NO SUCH FILE NAME. sintranx's refusal shown above:
      **DIFFER**. Real SINTRAN's LOAD-BINARY falls back to SYSTEM's file. Sent to MON lane low. Which of
      :BPUN or :PROG lane 2 loaded is NOT VALIDATED.
- **[STOP] lines:** the same three as round 52: SNA-3270-SW-C032 at 332B, XIN0001U-A00 at 257B, OR-MAIN-EN-C00
  at 315B. ndmonlib has fixes for 257B (34025a6) and 315B (29049d1); they come in the next batch.

## Round 52 (core lane): all 253 rows on sintranx 6e93175, ndmonlib 59aaefc, a build with its own checkouts (2026-12-22)

- **Build:** `~/m2-sxpin/b2`, Release, from the build's own sintranx clone `~/m2-sxpin/sx-src` at 6e93175. That
  clone carries ndmonlib 59aaefc with libxmsg 47fcbab, nd100x 2deb10f and nd500x b185537. The binary was copied to
  `~/m2-sxpin/sintranx`.
  - `compile_commands.json`: 1396 files, 0 of them from `~/repos`. For the first time the round runs only
    recorded commits, libxmsg included.
  - Tests: 121/122, the one failure is link_real_app, as always.
  - nd100x 2deb10f is e9952e3 plus a test fix: the Q38 test now reads ndmonlib's page-table flag at 120B, since
    ndmonlib d3720ca carries out 120B after MON 33B.
- **Root:** the copy taken at 23:05 (1219 files), round 51's root plus the ID-LOAD-SW-B06 load file run (section
  above). Every group of rows ran on a fresh copy of that copy, never on `~/sintranx-test/root`.
- **Runner:** the same as round 51. Checked: no old 12-09 or 12-13 logs. **Time:** 23:05 to 00:33.
- **Result** (`~/ts52-work/res-r52-*.json`, `cmp-r52.txt`): 116 start, 26 stop on a file, 86 print nothing,
  3 part not built, 22 SINTRAN error (round 51: 110 / 25 / 86 / 11 / 21). 11 rows moved:
  - **The 8 rows that stopped at 120B after MON 33B in round 51 now get past it** (ndmonlib d3720ca, as lane 2):
    - BG-UI0-EN-C04, ID-SERVICE-B03, TF-MAIN-N09, WP-PRINT-N09 (NOTIS) and PED-ENG-J:BPUN now start.
      What they print (for example "No space in default directories", "Failed to read Conversation Language from
      User Environment", "SPRINT not started") was NOT compared with lane 2.
    - NORA-FRANZ-LINK now stops on a file. Which file was not traced.
    - UE-PSERVER-C03 now gives a SINTRAN error: "ISAM error in: UP Isopf: Open User Profile Database ... 000056B: No
      such file name", then "ERROR 00 AT 146252; ILLEGAL MONITOR CALL". The profile database is installer data.
    - OR-MAIN-EN-C00 now stops at 315B LAMUFunction, function 4B, which is not built.
  - NOTIS-ID-B06N: SINTRAN error -> start, from its ID-LOAD-SW-B06 load file.
  - INSTALL-FH-C01: part not built -> SINTRAN error. TERMINAL-STATUS from 70B now runs and lists the terminals.
    What SINTRAN error follows was not traced.
  - XIN0001U-A00 is still not built, but now stops later in 257B: "a name that shortens two of SYSTEM's files,
    none open, was not measured".
- **[STOP] lines:** SNA-3270-SW-C032 at 332B (network, skipped by MON lane high), XIN0001U-A00 at 257B, and
  OR-MAIN-EN-C00 at 315B. The last two were sent to MON lane high.

## Round 51 (core lane): all 253 rows on sintranx 3349b0a, ndmonlib 8381046, the Q40 and Q38 hooks (2026-12-22)

- **Build** `~/m2-sxpin`, Release, rebuilt at 19:02 (121/122 tests, only link_real_app): sintranx 3349b0a
  (recorded: ndmonlib 8381046, nd100x d9bcd24). Its own nd100x clone at d9bcd24 with nd500x e8a1140 (414 nd100x files
  from it, 0 from the shared checkout). nd100x d9bcd24 holds the two hooks Ronny answered for: the write through the
  second page table (question 40, nd100x b7cf366) and the page-table switch told to ndmonlib (question 38, 7d59b9d).
  ndmonlib: sintranx's pin in the shared checkout, 8381046, **but its `external/libxmsg` is checked out at c5cd7da,
  not the pinned fadb203** (another session's XMSG work, left alone); the build compiles 50 libxmsg files from there.
  So this round ran libxmsg c5cd7da. From the next rebuild the build has its own checkouts and compiles nothing
  from `~/repos/sintranx`.
- **Root:** the copy at 19:19, with DEVICES.JSON (type 93), the four BM-...-XX-B02 segments, and the NOTIS load files
  run again (section above), and the COBOL and FORT48 files.
- **Runner:** as round 50. Checked: no old 12-09 or 12-13 logs. **Time:** 19:19 to 20:49.
- **Result** (`~/ts51-work/res-r51-*.json`, `cmp-r51.txt`): 110 start, 25 stop on a file, 86 print nothing,
  11 part not built, 21 SINTRAN error (round 50: 121 / 23 / 86 / 1 / 22). 15 rows moved:
  - **8 rows now stop at 120B after MON 33B:** BG-UI0-EN-C04, TF-MAIN-N09, WP-PRINT-N09, ID-SERVICE-B03 (NOTIS),
    NORA-FRANZ-LINK, OR-MAIN-EN-C00 (SYSTEM), PED-ENG-J:BPUN, UE-PSERVER-C03. The stop is ndmonlib 8381046's
    "WriteToFile (120B) from an ND-100 program on its alternative page table (after MON 33B): SINTRAN III refused one
    such call with 174B", which works now that nd100x tells ndmonlib about 33B (question 38). In round 50 seven of
    them started (UE-PSERVER-C03 gave a SINTRAN error). Lane 2 refused one 120B after 33B (probe M2SGY); whether it
    refuses these programs' 120B was NOT VALIDATED. Sent to MON lane high.
  - SNA-3270-SW-C032: start -> part not built, 332B TerminalLineInfo of a device other than 1 (not measured);
    XIN0001U-A00: start -> part not built, 257B OpenFileInfo with a type, user or quotes in the name (not measured).
    MON lane high, 2026-12-22: SNA-3270 is network, so skipped. 257B measured (probe M2QT): the type in the name is
    the one used, (own user) and a shortened part are taken; built in ndmonlib 77c8f65 (BUGS M185).
    Both to MON lane high. Why these two reach those calls now was not traced (type 93 is the likely change, NOT
    VALIDATED).
  - BM-FILERE-B02:DOM (BACKUP-MANAGER): SINTRAN error -> start. With the XX segments it now prints "You have to be
    logged in as user SYSTEM on the local computer to run this program." (the row runs as BACKUP-MANAGER).
  - NOTIS-ID-B06N: start -> SINTRAN error, NO SUCH SEGMENT NAME. Its load file `ID-LOAD-SW-B06:MODE` is not one of
    the five run; not traced further.
  - STAR-TREK, UE-MEMAIN-C03, UE-RUN-C03: start -> stop on a file. STAR-TREK now says NO SUCH FILE NAME before its
    terminal-type list; the UE two stop at "Open NDPF file" and a "UE runtime error". Which file each opens was not
    traced.
- **[STOP] lines:** the 8 120B stops, the 332B and 257B above, and INSTALL-FH-C01's 70B TERMINAL-STATUS as before.

## Round 50 (core lane): all 253 rows on sintranx 31e2b57, ndmonlib 2416b62, the build's own nd100x (2026-12-22)

- **Build** `~/m2-sxpin`, Release, rebuilt at 16:01 (121/122 tests, only link_real_app): sintranx 31e2b57
  (recorded: ndmonlib 2416b62, nd100x ada6ea7). **Question 36 answered (Ronny):** the build now has its own
  nd100x, a clone at `~/m2-sxpin/src/external/nd100x` at the recorded ada6ea7, with nd500x 69b7aeb inside it at
  its pin; the shared checkout's `src/external/nd100x` (2b37564) is untouched. Checked in the build's
  `compile_commands.json`: 414 nd100x files (316 of them nd500x) come from the own clone, none from the shared
  checkout. ndmonlib: the build takes one, sintranx's own pin (`SX_NDMONLIB_DIR`, the shared checkout's
  `src/external/ndmonlib`), at 2416b62 with no local changes, the same commit nd100x and nd500x pin. So this is
  the first round whose nd100x and ND-500 code is the recorded one.
- **Root:** the copy of `~/sintranx-test/root` at 16:18, round 49's plus COBOL-100-H00, COBOL-ERRORS-H00 and
  FORT48-2BANK-F02 (table above).
- **Runner:** as round 49. Checked: round 50's mon-logs hold no 12-09 or 12-13 file.
- **Time:** 16:18 to 17:45.
- **Result** (`~/ts50-work/res-r50-*.json`, `cmp-r50.txt`): 121 start, 23 stop on a file, 86 print nothing,
  1 part not built, 22 SINTRAN error, the same as round 49 in every group. No row moved: the move from nd100x
  2b37564 / nd500x 790cec7 to the recorded ada6ea7 / 69b7aeb, and ndmonlib 5f106b1 to 2416b62, changed no row's
  kind.
- **[STOP] lines:** only INSTALL-FH-C01's 70B TERMINAL-STATUS, as in rounds 48 and 49.

## Round 49 (core lane): all 253 rows on sintranx ae252fb, ndmonlib 5f106b1 (2026-12-22)

- **Build** `~/m2-sxpin`, Release, rebuilt at 12:05: sintranx ae252fb (recorded: ndmonlib 5f106b1). ndmonlib is
  compiled from the shared checkout's `src/external/ndmonlib`, which was at 5f106b1, the recorded one. nd100x and
  ND-500 code: the checkout's `src/external/nd100x` at 2b37564 with nd500x 790cec7, NOT the recorded ones (question 36).
- **Root:** the copy of `~/sintranx-test/root` as at 12:20, with the NC libraries, C-INCLUDE, UE-ERMSG-EN-D00,
  USER-ENVIRONMENT's pages and DDBTABLES-C11/D11/E11 (tables on this page). No COBOL or FORT48 files yet.
- **Runner:** as round 48. Checked: round 49's mon-logs hold no 12-09 or 12-13 file.
- **Time:** 12:20 to 13:49.
- **Result** (`~/ts49-work/res-r49-*.json`, `cmp-r49.txt`): 121 start, 23 stop on a file, 86 print nothing,
  1 part not built, 22 SINTRAN error (round 48: 120 / 24 / 86 / 1 / 22). One row moved:
  - PED-ENG-J:BPUN (BPUN-FILES): stop on a file -> start. It now lists the terminal types ("Available terminal
    types are: 2: Teletype ASR 33 ..."). What moved it was not traced.
- **[STOP] lines:** only INSTALL-FH-C01's 70B TERMINAL-STATUS, as in round 48. No stop at a call of 200B or above.

## Questions 12, 18 and 14 carried out in the owner's root (core lane, 2026-12-22, from round 51)

Ronny's answers through the coordinator. Done with no sintranx running (`pgrep -x sintranx`), no link in
`SINTRANX/settings/XMSG.json`, and one backup copy of the whole root first: `~/core-root-backup-20261222e`.

- **Question 14: `DEVICES.JSON` with terminal type 93.** New file at the top of the root, the text sintranx's
  `make run` writes for a fresh root (`{"comment": ..., "terminal_type": 93}`, md5 50a2055948b5f6c525aa802f3634c366).
  ndmonlib reads it for MON 16B (`mon_device_records.c`); so from round 51 every program in the root gets type 93
  instead of 0, and the 22 rows that asked "What is your terminal type?" with type 0 can move.
- **Question 18: the four Backup Manager language segments.** Floppy 211226B02-EN-01D (ND-211226 B02, image md5
  9ceed9f8b02aaa1ad44df78f0ec39d48, archive `images/9ceed9f8.../ND-disk-00034.img.gz`). Its `BM-LANG-EN-B02:MODE`
  (read on the floppy) creates `BM-OPERAT-XX-B02`, `BM-DEFINI-XX-B02`, `BM-FILERE-XX-B02` and `BM-SCHED-XX-B02:SEG` in
  the user that runs it, sets them `R,,,`, and copies each `BM-...-EN-B:SEG` into its `XX` file. Put under
  BACKUP-MANAGER as byte copies of the English files:

  | File | Bytes | Pages | md5 (the same as its EN source) |
  |---|---|---|---|
  | `BACKUP-MANAGER/BM-OPERAT-XX-B02.SEG` | 319500 | 156 | fe1680e6529cafc3665884762735f8f4 |
  | `BACKUP-MANAGER/BM-DEFINI-XX-B02.SEG` | 221196 | 108 | f001a1f31d74ff120b9cc3d53d787caf |
  | `BACKUP-MANAGER/BM-FILERE-XX-B02.SEG` | 139276 | 68 | 5e3f3bb66ad9af3ab9111c91d5408bf5 |
  | `BACKUP-MANAGER/BM-SCHED-XX-B02.SEG` | 221196 | 108 | e873557c425eb1367a53527a46c63e54 |

  Each `.xat` has the EN file's pages, dates and its one hole, and its access bits 1087. **NOT VALIDATED:** that
  `SET-FILE-ACCESS ... R,,,` on a new file gives 1087; the bits are the EN files' own. BACKUP-MANAGER's pages in
  USERS.JSON: used 0 -> 440, reserved 0 -> 440 (the four files; BM-FILERE-B02:DOM, already there, was not counted
  before and is still not).
- **Question 12: the five NOTIS load files, run as SYSTEM on the root itself** (`~/m2-sxpin/sintranx`, no window,
  port 5897; transcript `~/core-notis-load.txt`): `MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,`, `IR-100-DUMP-G`,
  `BG-100-DUMP-C`, `DS-LOAD-SW-D04`, `WP-100-DUMP-N`. Each came back to @. DS-LOAD-SW-D04 now runs through (core round
  36 stopped at `CLEAR-SEGMENT dsddseg`); its `NO SUCH RT-PROGRAM NAME` and `SEGMENT NAME NOT DEFINED` lines are the
  ones the file itself says can be ignored. **Found:** the root already held every segment these files make:
  SEGMENTS.JSON had the same 23 reentrant programs and 46 segments before (the load files were run on this root
  earlier, by an earlier session; when was not found), and after the run the names, numbers and the segment files
  in `SEGMENTS/` are unchanged byte for byte. LIST-REENTRANT afterwards: NOTIS-DRAW-B, NOTIS-IR-SW-G,
  IR-SERVICE/UPDATE/SPADOK-SW-G, NOTIS-BG, BG-PROD-EN-C, BG-RAST-C, NOTIS-DS, DS-BACKUP, WP-PRINT, NOTIS-WP, NOTIS-TF
  among the 23. So the rounds' NOTIS rows already had these segments.
- **NOTIS-ID's load file, added after round 51 (coordinator, under the same answer to question 12):** round 51's
  NOTIS-ID-B06N stopped with NO SUCH SEGMENT NAME because its `ID-LOAD-SW-B06:MODE` was not among the five. Run the
  same way, as SYSTEM on the root (`MODE (NOTIS)ID-LOAD-SW-B06:MODE,,,`), after a second backup of the root
  (`~/core-root-backup-20261222f`), no sintranx running before (pgrep); transcript `~/core-idload.txt`. It came back
  to @. It made two background segments for its RT programs (`NEW SEGMENT NO: 214` and `215`, RT-LOADER), the
  reentrant program NOTIS-ID (LIST-REENTRANT: 0B 1B, segment 210B) and the segment names ID1B (136) and ID2B (137),
  files `SEGMENTS/210.SEG` and `211.SEG`. Twice `@CLEAR-REENTRANT ...` printed `CLEAR-REENTRANT-SEGMENT: not in
  sintranx yet` (a command sintranx does not carry out); here it would have cleared segments that did not exist yet,
  so nothing was lost by it, but the command is missing. Built in ndmonlib f5c2362 (MON lane high, 2026-12-22, measured
  with lane2-commands/CRS1.cmds): a named segment is cleared and its number free; a name no segment has gives ILLEGAL
  SEGMENT NAME, a number no segment has NO SUCH REENTRANT SEGMENT. `DELETE-REENTRANT NOTIS-ID-SW` and `NOTIS-ID` gave NO SUCH
  NAME (none were there).
- **What sintranx itself wrote while it ran on the root** (not part of the three answers, recorded so the next
  round's diff is explained): `SINTRANX/settings/ND100.json`, `ND500.json` and `PACK.json` (its default settings,
  made when missing), `SINTRANX/RT-LOADER` and `RT-LOADER.json`, `SCRATCH/SCRATCH35.DATA`,
  `SYSTEM/SYSTEM-OUTPUT-1.SYMB`, USERS.JSON written again in its own layout (last-entered dates), and 49 `.xat` files
  with a new last-read date and open count.

## DDBTABLES, COBOL and FORT48 files (core lane, 2026-12-22)

Same terms as the tables below: no sintranx running (`pgrep -x sintranx`), USERS.JSON backed up first
(`~/core-root-backup-20261222c` for DDBTABLES, `~/core-root-backup-20261222d` for COBOL and FORT48), files byte for
byte under their floppy names, each `.xat` with the floppy's access bits, pages and dates. The coordinator allowed
each item. All go into user SYSTEM.

| What | Value | Source |
|---|---|---|
| `SYSTEM/DDBTABLES-C11.VTM` | 28562 bytes, 14 pages, 12b4da75896d027466989627e1cb9a60, access 2047 | floppy 210455G06-XX-01D (ND-210455 G06, image md5 8bfacec43c6a11c6686a4a83299381b4), as on lane 2's pack |
| `SYSTEM/DDBTABLES-D11.VTM` | 28562 bytes, 14 pages, the same md5 as C11, access 2047 | the same floppy |
| `SYSTEM/DDBTABLES-E11.VTM` | 30610 bytes, 15 pages, 67bd2e8c6401ab1b538803e752b3b324, access 2047 | the same floppy |
| `SYSTEM/COBOL-100-H00.PROG` | 593920 bytes, 105 pages (185 holes, kept in the .xat), bf078c01af1dca5f422848b9b508d2c2, access 1057 | floppy 10176H00-D (archive image 58a521d4...). The floppy has no install mode file; its ISAMRT note puts the files in user SYSTEM |
| `SYSTEM/COBOL-ERRORS-H00.DATA` | 9864 bytes, 5 pages, 5495521b6a5960af7bfe388b88cebfed, access 1279 | the same floppy |
| `SYSTEM/FORT48-2BANK-F02.BRF` | 114142 bytes, 56 pages, dee3a47221d748ed9712077e4d0142df, access 32767 | floppy 210191F02-XX-01D (ND-210191 F02, image md5 5b6a3ad3e72571540755b93d1607ff09). The floppy has no install file: the user SYSTEM is CHOSEN, not read, because the root's `SYSTEM/FORTRAN-100-F02.PROG` is byte for byte the compiler on this floppy (md5 4004c2ba5d0c22964a0072cf503885c3) and the FORT32 libraries are in SYSTEM too. Which user the compiler looks in was not checked |
| SYSTEM pages used | 11378 -> 11421 (DDBTABLES, +43) -> 11587 (COBOL and FORT48, +166) | the files' pages |

- **DDBTABLES:** FILE-PATCHER opens `DDBTABLES-C:VTM` with access 3 (application lane log `~/app-ue/logs-83`, call
  #7, 50B). On a copy of the root, sintranx gives only C11 for that name; `DDBTABLES-E` gives E11 and the existing
  DDBTABLES-E. Lane 2's result with all three present is the application lane's, not rechecked by the core lane.
  In the rounds from 49 on.
- **COBOL and FORT48:** in the rounds from 50 on. No row was added: the 253 rows stay fixed so rounds compare with
  round 44. COBOL is covered by the application lane's compiler check.

## Round 48 (core lane): all 253 rows on sintranx d078182, ndmonlib 1920920 (2026-12-22)

- **Build** `~/m2-sxpin`, Release, rebuilt just before the round (121/122 tests, only link_real_app): sintranx d078182 (recorded: ndmonlib 1920920, nd100x f192d4a,
  nd500x 063f847). **The nd100x and ND-500 code in it is NOT the recorded one**: the build compiles nd100x from
  the shared checkout's `src/external/nd100x`, which is at 2b37564 with nd500x 790cec7 (question 36). ndmonlib is
  1920920. Round 47b's binary was built from the same checkout; whether its nd100x folder was at 2b37564 then
  too was not recorded, so the two rounds are compared as rounds, not as "the pin batch".
- **Root:** the copy of `~/sintranx-test/root` as round 47b had it. The NC files added earlier today were taken
  out of this round's copy, so they come in from round 49 on.
- **Runner:** as 47b, plus one fix: the MON logs already in the root's MON-LOG folder (17 old runs from
  2026-12-09 and 12-13: CONNECT-TO, COS-LIB-IN-B02, COS-TADADM, SKATTEJAKT) are no longer copied out with a
  round's logs. Round 47b's mon-logs folders hold those 17 old logs too; they are not runs of 47b. Checked:
  round 48's mon-logs hold no 12-09 or 12-13 file.
- **CI on the way:** two macOS jobs were cancelled by a runner shortage, not by a timeout or a failure: sintranx
  263391b (run 51000152753) and nd100x 1010381 (run 51015696469, job 157502807132): "The job was not acquired by
  Runner of type hosted even after multiple attempts", no runner and no step ran. Only those jobs were rerun;
  the next nd100x commit, 3088a3a, was green on macOS.
- **Load:** the application lane's checks ran on the machine during this round, and the round ran slower than
  47b (09:46 to 11:11). Rows that depend on timing (the ESC loops) may move because of that.
- **Result** (`~/ts48-work/res-r48-*.json`, `cmp-r48.txt`): 120 start, 24 stop on a file, 86 print nothing,
  1 part not built, 22 SINTRAN error (round 47b: 118 / 23 / 86 / 4 / 22). Four rows moved:
  - BG-UI0-EN-C04 and DS-SUPPORT-D04 (NOTIS): part not built -> start. In 47b both stopped on "OpenFileInfo
    (257B) from an ND-100 program on a file opened with an access other than 0 was not measured"; in 48 neither
    stops there. ndmonlib e34c24f (in 1920920: 257B on a file opened with access 1 to 5, as lane 2) is the change
    by its name; that it is what moved these two rows was not traced. BG-UI0 now asks for the terminal type;
    DS-SUPPORT shows its menu.
  - SPILL-48 (GAMES): part not built -> start. TERMINAL-MODE Y N N N through 70B is built (ndmonlib 1920920).
  - INSTALL-DS-D (SYSTEM): start -> stop on a file. Before, sintranx said "Cannot open the program file: the
    file is empty" and the row ended; now the empty program file gives NO SUCH PAGE (ndmonlib dd52ac7, BUGS
    M42), and the installer prints its own "Error When Starting the Installation Procedure" and NO SUCH FILE
    NAME twice. Both versions say DIRECTORY NOT ENTERED for its floppy copies `(210691D:F-U)...`. What lane 2
    prints for this row was not checked in this round.

## C-INCLUDE, UE-ERMSG-EN-D00 and USER-ENVIRONMENT's pages (core lane, 2026-12-22, from round 49)

Same terms as the NC libraries below: no sintranx running (`pgrep -x sintranx`), USERS.JSON backed up first to
`~/core-root-backup-20261222b/USERS.JSON`, files byte for byte under their floppy names. The coordinator allowed
each item.

| What | Value | Source |
|---|---|---|
| user C-INCLUDE | slot 32 (lowest free), 7 pages reserved and used (its files), default access 1023, created date 0 | CC-100-A opens `(C-INCLUDE)100-STDIO:H` (application lane); the floppy's `INSTALL-1:MODE` copies every :H to user C-INCLUDE with BACKUP-SYSTEM; field set as for CAT-NC-500 |
| `C-INCLUDE/100-STDIO.H` | 1076 bytes, f1b5caaeeadd2cd94869db96aee2ca18 | floppy 10760A00-1 (ND-10760 A00, archive image 6265fdd3...), `(FLOPPY-USER)` |
| `C-INCLUDE/100-CTYPE.H` | 817 bytes, b7ac7a7db6e489b13384828541e4ffb9 | the same floppy |
| `C-INCLUDE/100-ERRNO.H` | 721 bytes, 238bfc3b16df9c0c3b4efac4817b844f | the same floppy |
| `C-INCLUDE/100-FCNTL.H` | 1009 bytes, 766bcb481dae5f3c856bb0927477103b | the same floppy |
| `C-INCLUDE/100-MATH.H` | 386 bytes, 7c3b5b0f75d22fcbb4b069b0437f3dac (the only one with parity in bit 7, kept as it is) | the same floppy |
| `C-INCLUDE/100-SETJMP.H` | 80 bytes, 90191e5479c1f2357feb0ab6c21de5c6 | the same floppy |
| `C-INCLUDE/100-VARARGS.H` | 248 bytes, 9f9bef021ae90e5ab3a567e448bde38c | the same floppy |
| `SYSTEM/UE-ERMSG-EN-D00.ERR` | 260096 bytes, 127 pages, ad15fc0abd83f517f1c8b96f03892db4, access 1087 | floppy 210518C03-SW-01D (ND-210518 C03 disk 1; both archive images a1fe302f and a218277b give the same bytes). UE-PSERVER-C03 is on disk 2 of that set (210518C03-XX-02D). The set's `UE-INSTAL-SW-C03:COM` copies it into SYSTEM (line 1018 `ENTER 'SYSTEM'`, then `COPY_V_FILE 'UE-ERMSG-EN-D:ERR'`) under the floppy's full name. It is the only EN-D version in the root, so the short name `UE-ERMSG-EN-D:ERR` fits one file. |
| the `.xat` of each file | access bits, pages and the three dates of the floppy's object entry | the floppies |
| SYSTEM pages used | 11251 -> 11378 (+127) | UE-ERMSG-EN-D00's pages |
| USER-ENVIRONMENT pages used | 0 -> 2043 | its 19 files: none has `ndfs.pages_in_file` in its .xat, so each file's host size rounded up to 2048-byte pages. ndmonlib reads a user's pages only from USERS.JSON (`mon_config_get_user_pages`, mon_config.c), never from the folder |
| USER-ENVIRONMENT pages reserved | 0 -> 2933 (2043 + 890) | `UE-INSTAL-SW-C03:COM` lines 677-681: NEEDED=890 for a complete install (150 when COMPLETE=0, +240 with UE-ME, +100 with the library); below that it stops and asks for `@GIVE-USER-SPACE`. Before: UE-PSERVER-C03's create of `(USER-ENVIRONMENT)UE-LOG-FILE:DATA` got 073B NO SPACE IN DEFAULT DIRECTORIES, what SINTRAN answers for a user with no pages (ndmonlib BUGS M170) |
| NOTIS | left at 0 / 0 | no installer figure for it was found; not changed |

GIVE-USER-SPACE still stops by name in the root ("USERS.JSON has no ndfs.directory_pages_unreserved"): it
needs the directory's stored unreserved count, which a folder root does not have. The directory size
(`SINTRANX/settings/PACK.json` size_pages, 36945 by default, the lane-2 reference pack DISC-75MB-1) is used
only by DIRECTORY-STATISTICS and 245B, not by GIVE-USER-SPACE. Not built: GIVE-USER-SPACE working from that size
(ndmonlib, MON lane low's area). See question 37 for the quota that grows on its own.

## NC's two libraries under their floppy names (core lane, 2026-12-22)

NC's mode file asks for `(CAT-NC-500)NC-LIB-A` and `(SYSTEM)CAT-LIB-B`. The test root had the bytes only as
`(SYSTEM)NC-LIB:NRF` and `CAT-LIB:NRF`. The coordinator gave an exception to the root layout for these two files
and the CAT-NC-500 user. The existing files were not renamed or changed.

What lane 2 does (lane B, raw log `~/laneB-keep/recipe22-c-session.log`, not rerun by the core lane): with user
CAT-NC-500 holding NC-LIB-A06:NRF and SYSTEM holding CAT-LIB-B06:NRF, `LIST-FILES (CAT-NC-500)NC-LIB-A,,` and
`(SYSTEM)CAT-LIB-B,,` find them by the normal shortening, the linkers load both, and without the user SINTRAN says
NO SUCH USER NAME IN MAIN DIRECTORY.

Added to `~/sintranx-test/root` (no sintranx running, checked with `pgrep -x sintranx`; USERS.JSON backed up to
`~/core-root-backup-20261222/USERS.JSON` first):

| What | Value | Source |
|---|---|---|
| `CAT-NC-500/NC-LIB-A06.NRF` | 101 442 bytes, md5 aa7c8c027b363d5e7a85a8f232f99da3 | floppy UNIQUE, ND-211249 3.01 (archive md5 af1c6cb2...), `(FLOPPY-USER)NC-LIB-A06:NRF`, read byte for byte; the same bytes as `(SYSTEM)NC-LIB:NRF` |
| `SYSTEM/CAT-LIB-B06.NRF` | 220 885 bytes, md5 716ae66fe6245bed8127a59286ec289c | the same floppy, `CAT-LIB-B06:NRF`; the same bytes as `(SYSTEM)CAT-LIB:NRF` |
| their `.xat` files | access bits 1087 (0x43F), pages 50 and 108, the floppy's three dates | the floppy's object entries |
| USERS.JSON, user CAT-NC-500 | slot 31 (the lowest free one, as ndmonlib's CREATE-USER picks), 50 pages reserved and used, default access 1023, created date 0 | 1023 and the field set: what ndmonlib's CREATE-USER writes (`mon_config.c`); the 50 pages: the file's size. Not measured: a real install's reservation for this user |
| USERS.JSON, SYSTEM | pages used 11 143 -> 11 251 (+108) | CAT-LIB-B06's pages |

Checked on a copy of the root with `~/m2-sxpin` (run): `LIST-FILES (CAT-NC-500)NC-LIB-A,,` gives
`FILE 0 : (PACK-ONE:CAT-NC-500)NC-LIB-A06:NRF;1` and `(SYSTEM)CAT-LIB-B,,` gives `FILE 22 : ...CAT-LIB-B06:NRF;1`,
as lane 2 named them. The file numbers are sintranx's own (lane 2 gave 92 on its pack). `(SYSTEM)CAT-LIB,,` now
lists both CAT-LIB-B06 and CAT-LIB (what lane 2 lists for that name with both files there was not measured). These files are in the root copies from
round 49 on.

## Round 47b (core lane): all 253 rows with the new runner, binary unchanged (2026-12-22)

Build `~/m2-sxpin`, sintranx 7dce522 (ndmonlib af4c373, nd100x 81a65ce, nd500x 6fdb385), Release, built 05:41.
Release ctest 121 of 122 (link_real_app needs SX_ND100X). The runner is the new one described under round 46
(`~/ts47b-work/scripts/runner.py`): each step waits for a named state. Ports 5897 and 5898. Root: a copy of the
owner's root taken 06:51:48 (1161 files, 110 570 694 bytes). Run 06:51 to 08:15. Results
`~/ts47b-work/res-r47b-1.json` and `res-r47b-2.json`, compared with round 46 (`~/ts47b-work/cmp-r47b.txt`).

Round 47 itself (`~/ts47-work`) stopped after 135 of 253 rows: the WSL disc was full (353 MB free at 06:50,
"No space left on device" while the runner copied MON logs). The MON log copies of rounds 26, 37, 41, 44, 45 and 47
and their root copies were deleted (their result files and compares are kept); 25 GB is free now. From round 47b on
the runner keeps only the last 64 KB of each MON log, with a `[cut: ...]` first line (19 MB for the whole round).

| Phase | rows | starts (round 46 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 to 4 | 115 | 59 / 57 | 1 / 1 | 35 / 35 | 0 / 2 | 20 / 20 |
| 5 the rest | 138 | 63 / 61 | 21 / 22 | 51 / 51 | 1 / 2 | 2 / 2 |
| all | 253 | 122 / 118 | 22 / 23 | 86 / 86 | 1 / 4 | 22 / 22 |

Round 46 read by hand was 121 / 23 / 86 / 1 / 22. Four rows left "starts", all on the same binary, so it is the
runner that changed: a program now gets up to 60 s to reach a state before HELP, and these got further.
- BG-UI0-EN-C04 and DS-SUPPORT-D04 (NOTIS): a part not built, 257B OpenFileInfo on a file opened with an access
  other than 0 (not measured).
- SPILL-48 (GAMES): a part not built, 70B TERMINAL-MODE with the answer Y to CAPITAL LETTERS? (not built).
- IN-NLL-XX-H02: stops on a file, DIRECTORY NOT ENTERED (rounds 45 and 46 counted it "starts" by timing).

The states after ESCAPE (read in the result files): 220 rows ended or are at @. 26 were still running after 20 s,
and 7 still waited in 1B InByte. Among the running ones: OR-COMMAND, OR-EDITOR and OR-JULIE (no break on lane 2
either), PG-UTILITY-K66 (no break in 20 s here, where the application lane saw a break at 271B; ndmonlib BUGS M129
covers the 323B loop), SSY-SERVER-A05 and SSY-SECO-A05, WP-CMD-N09, WP-SPOL-N09 and DRAW3-B04. These counts are the
first with states, so round 48 is the first that can be compared state by state.

## Round 46 (core lane): all 253 rows on `~/m2-sxpin` with ndmonlib 31b1902; the runner's timing fixed (2026-12-22)

Build `~/m2-sxpin`, sintranx 45bf843 (ndmonlib 31b1902, nd100x 47fc500, nd500x a2aeb5a; it holds sintranx 08a2395,
the ND-500 70B runner), Release, built 04:43. Release and Debug ctest 121 of 122 (link_real_app needs SX_ND100X).
Same rows, runner and counting rule as round 45 (`~/ts46-work/scripts`). Ports 5897 and 5898. Root: a copy of the
owner's root taken 05:00:18 (1161 files, 110 570 694 bytes). Run 05:00 to 05:40. Results `~/ts46-work/res-r46-1.json`
and `res-r46-2.json`, compared with round 45's (`~/ts46-work/cmp-r46.txt`).

| Phase | rows | starts (round 45 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 to 4 | 115 | 59 / 59 | 1 / 1 | 35 / 35 | 0 / 0 | 20 / 20 |
| 5 the rest | 138 | 65 / 63 | 19 / 21 | 51 / 51 | 1 / 1 | 2 / 2 |
| all | 253 | 124 / 122 | 20 / 22 | 86 / 86 | 1 / 1 | 22 / 22 |

Only two rows changed, and only by timing: IN-CONV-XX-A03 and IN-LINK-XX-B01 went back to "stops on a file" (their
text came inside the first wait this time). IN-NLL-XX-H02 is still "starts" for the same reason as in round 45 (its
`SINTRAN file-error` text came after HELP). With the text read, the counts are the same as rounds 44 and 45:
121 / 23 / 86 / 1 / 22. SSY-SERVER-A05 and INSTALL-FH-C01 are as in round 45.

**The runner's timing, fixed for round 47 on** (coordinator's order). Rounds 45 and 46 show the old runner sorts some
rows by when their text arrives: it waited for 2.5 s of quiet after each step. The new runner
(`~/ts47-prep/runner.py`, made from round 46's by `mk47.py`) waits for a named state after the program name, HELP and
ESCAPE. The first one that holds is used:
- **ended**: the screen shows the @ prompt at the cursor;
- **waits in CALL**: the last record of the terminal's monitor-call log is newer than at the start of the step, ends
  `return waits`, and is still the last one 1 s later;
- **running**: neither, after 60 s (the program name) or 20 s (HELP, ESCAPE).
A program that has ended gets HELP and ESCAPE at the @ prompt with the old short wait, since the counting rule reads
only its start text. Each row now keeps its three states (`state` in the result file). The log-in steps keep the old
wait (no program runs there). The counting rule itself is unchanged.

Checked (run): nine rows (the three IN-* rows, SSY-SERVER-A05, GPM-2365B, FMAC-1920C, CLEAR-DEVICE, ACC-S-32-203900A,
ACCOUN-SERV-PROG) run twice with the new runner gave the same kind and the same states both times. The three IN-*
rows are "stops on a file" (state ended). GPM-2365B: waits in 1B InByte. SSY-SERVER-A05: running (a new 267B TimeOut
record keeps coming). FMAC-1920C: running until ESCAPE. The probe that showed what the log says while a program waits
for input: GPM-2365B's last record is `#34 ND-100 MON 1B InByte ... return waits, the call is made again after the
wait`; after ESCAPE it is `return stopped: User break (ESCAPE)` and the screen is at @. The Inspector's program list
showed "(none)" while GPM waited, so it could not be used.

## Round 45 (core lane): all 253 rows on `~/m2-sxpin` with ndmonlib aed5e22 (2026-12-22)

Build `~/m2-sxpin`, sintranx 9ba2336 (ndmonlib aed5e22, nd100x f0dc7f2, nd500x 993b5e8), Release, built 03:24.
Release ctest 121 of 122 (link_real_app needs SX_ND100X). Same rows, runner and counting rule as round 44 (scripts
copied to `~/ts45-work/scripts`). Ports 5897 and 5898, checked free. Root: a copy of the owner's root taken 03:25:20
(1161 files, 110 570 694 bytes). Run 03:25 to 04:06. Results `~/ts45-work/res-r45-1.json` and `res-r45-2.json`,
compared row by row with round 44's (`~/ts45-work/cmp-r45.txt`).

| Phase | rows | starts (round 44 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 |
| 2 compilers | 16 | 9 / 9 | 0 / 0 | 3 / 3 | 0 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 62 / 65 | 22 / 19 | 51 / 51 | 1 / 1 | 2 / 2 |
| all | 253 | 121 / 124 | 23 / 20 | 86 / 86 | 1 / 1 | 22 / 22 |

**The three rows that changed their count did not change what they print.** IN-CONV-XX-A03, IN-LINK-XX-B01 and
IN-NLL-XX-H02 print the same `SINTRAN file-error when calling file!`, `^callfile (21xxxx:f)in-:init`,
`DIRECTORY NOT ENTERED`, `@` as in round 44. In round 44 the text came within the first wait (2.5 s of quiet after
the program name). In round 45 it came later, after HELP was typed, and the counting rule counts a file stop only
before HELP. So the move from "stops on a file" to "starts" is the runner's timing, not the programs. With the text
read, the real counts are the same as round 44: 121 / 23 / 86 / 1 / 22. Why the text came later this time was not
looked into.

Other rows read:
- **INSTALL-FH-C01**: same stop (70B TERMINAL-STATUS with another terminal, P=064675), a new reason with 9062c13:
  `... another terminal running a program that neither waits for its terminal's input nor hol[ds]`.
- **SSY-SERVER-A05**: starts, as in round 44. Its ten error lines are now, in octal, 73, 73, 73, 133, 174, 174, 174,
  133, 0, 73. Lines 4 to 7 were 132, 132, 132, 132; MON lane 2 says 133, 174, 174, 174 is what lane 2 prints
  (ndmonlib 90eac27 and aed5e22). Not compared byte for byte with a lane-2 log here.

Also this round, in sintranx 08a2395 (not in this build): an ND-500 program's 70B CallCommand now reaches ndmonlib's
`mon_command_run` through the session hooks, as in nd500x. Before, LINKAGE-LOAD-H02 stopped at "no command runner in
this frontend" (application lane). Test `70b_has_command_runner` in `src/tests/test_run.c`, seen failing first.

## Round 44: silent rows on lane 2 (lane B, 2026-12-22)

The 86 rows that round 44 counted as "prints nothing" (`runner.py` classify on `~/ts44-work/res-r44-*.json`), run
on lane 2 (real SINTRAN in nd100x, a private copy of the base pack). Each row as its own user, one boot per row,
the runner's steps: the program name, 15 s, HELP, 4 s, ESCAPE. Only the row's own file was put on the pack from
`~/ts44-work/root-src`, except NOTIS, whose whole folder was put. A row that needs other files of its user may
differ for that reason alone. A first try with all rows of one user in one session was not usable: after a program
that did not come back to @ on ESCAPE, the terminal gave no echo for the rest of the session.

**73 rows: same (silent on lane 2 too).** All 31 NOTIS rows, BACKUP-SYSTEM-B:BPUN (ESCAPE: USER BREAK AT 5473B), and
the rest of phases 1, 2 and 5 not named below.

**13 rows differ:**

| Row | User | Lane 2 prints |
|---|---|---|
| ACCRT-F00:BPUN | BPUN-FILES | `"ACCRT-F00"` `NO SUCH FILE NAME` @ |
| DB-GRAFS:BPUN | BPUN-FILES | `"DB-GRAFS"` `NO SUCH FILE NAME` @ |
| DB-SEGMENT-D:BPUN | BPUN-FILES | `"DB-SEGMENT-D"` `NO SUCH FILE NAME` @ |
| XMSG-KERNEL-L03:BPUN | UTILITY | `"XMSG-KERNEL-L03"` `NO SUCH FILE NAME` @ |
| DS-BSSEG-D04:BPUN | NOTIS | `"DS-BSSEG-D04"` `NO SUCH FILE NAME` @ |
| DS-DSSEG-D04:BPUN | NOTIS | `"DS-DSSEG-D04"` `NO SUCH FILE NAME` @ |
| TELNET-SERV-B05:PROG | TCP-IP | `TN: MtResMb : 000025B: You are not authorized to do this`, `--- TELNET-SERVER ABORTED ---`, `USER BREAK AT 12231B`, @ |
| XMSG-FIDO-L03:PROG | UTILITY | `XMFIDO:`, `Set_Privileged, position: 2, error # 16920`, `XMFIDO:  ABORTS, cannot initialize.`, @ |
| NFS-FSTAD-A00:PROG | SYSTEM | `Return status from TAD-LOGIN module:`, `Terminal access not running or unknown port name`, @ |
| TCCOM:PROG | SYSTEM | `Reading from socket 0`, `SLrecv data error = 47403[TCCOM]:`, `(tail) start is odd number`, `Lastseq / thisseq = 999 -1`, `Retransmit from sequence number 1000`, `Reading from socket 1`, ... |
| XBU0001R:PROG | UTILITY | `XBU0001R, Text=Rutinfel, status=21`, @ |
| WERRA-TEXT-PROC:PROG | OTS-CRS-SOURC-1 | `ERROR 24 AT 120312; PRIVILEGED INSTRUCTION`, @, and the console block 15B:44B BAK01.120312B |
| FMAC-1920C:PROG | SYSTEM | nothing at start, but HELP is echoed with control bytes between the letters; ESCAPE: USER BREAK AT 160066B |

All 13 were sent to the application lane.

**The six :BPUN rows are not a sintranx fault (MON lane low, 2026-12-22).** SINTRAN III finds a program typed at @
in its reentrant table first, then by one MON 50 open with one default type (RECOVER 070374B, NDInsight
re/command-processor/S3CP-PARSER/RECOVER-AND-CC.md section 2). So a name with only a :BPUN gives `"NAME"` NO SUCH
FILE NAME, as these rows show. BACKUP-SYSTEM-B:BPUN ran on lane 2 because the pack's boot makes it a reentrant
subsystem (DUMP-REENTRANT, bpun-start-s98-2026-12-13.md). ndmonlib does the same by default. sintranx runs a bare
:BPUN (and :DOM) on purpose: the owner's decision of 2026-12-09 (sintranx 6c8858b, core.c
`mon_file_set_program_bpun(1)`, ndmonlib `mon_file_find_program`). Nothing to fix.

## Round 44 (core lane): all 253 rows on `~/m2-sxpin` with ndmonlib 699838d (2026-12-22)

Build `~/m2-sxpin`, sintranx 270b2ed (ndmonlib 699838d, nd100x 6b6b5d7, nd500x 5dfb9a1, norskdata-ndfs 5d8a195),
Release, built 01:20. Release ctest 121 of 122 (link_real_app fails: it needs SX_ND100X). Same 253 rows, runner and
counting rule as round 41 (scripts copied to `~/ts44-work/scripts`). Ports 5897 and 5898, checked free, and
`pgrep -x sintranx` showed none. Root: a copy of the owner's root taken just before the run (1161 files, 110 570 694
bytes, the same size as round 41's). Run 01:44 to 02:23. Results `~/ts44-work/res-r44-1.json` and `res-r44-2.json`,
compared row by row with round 41's using `compare.py` (output `~/ts44-work/cmp-r44.txt`).

| Phase | rows | starts (round 41 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 |
| 2 compilers | 16 | 9 / 9 | 0 / 0 | 3 / 3 | 0 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 61 / 62 | 22 / 22 | 51 / 51 | 2 / 1 | 2 / 2 |
| all | 253 | 120 / 121 | 23 / 23 | 86 / 86 | 2 / 1 | 22 / 22 |

The two rows that changed (read from the two result sets):

| Row | Phase | Was (round 41) | Now | Read from the new text |
|---|---|---|---|---|
| SSY-SERVER-A05 (ND-OPERATIONS) | 5 | part not built: 327B function 1B on 73B (P=147726) | starts | 327B passes (ndmonlib 699838d). It prints ten `SPRINT server error` lines, in octal 73, 73, 73, 132, 132, 132, 132, 133, 0, 73, then waits in 267B TimeOut |
| INSTALL-FH-C01 (SYSTEM) | 5 | part not built: 70B TERMINAL-STATUS with another terminal | part not built, same call, a longer reason | `[STOP] CallCommand (70B) ... TERMINAL-STATUS (line TERM-STAT,,,,) is not built here: TERMINAL-STATUS through 70B with another terminal running a program that does not wait for its terminal's input`, at P=064675 (the stop text is cut off after `its mo`). ndmonlib 9062c13 (HOLD inside 104B) is not in this build |

**SSY-SERVER-A05 alone for 300 s** (same build, a fresh root copy, port 5899, as ND-OPERATIONS, run at the same time
as the round; script `~/ts44-work/scripts/ssy300.py`, result `~/ts44-work/ssy300.json`). Measured: after the ten
error lines, `timeout in ssyse_waitreq` first appears 20.1 s after the program name, then about every 20 s: 14 times
in 300 s. The program was still running at 300 s (no @ prompt). The same thing lane 2 prints. In the round itself
the runner reads each step for at most 15 s, which is why the line does not show there.

The other stops are the same as round 41, with the same rows.

## Round 41 (core lane): all 253 rows on `~/m2-sxpin` with ndmonlib 6ad5cfa (2026-12-21)

Build `~/m2-sxpin`, sintranx 3d9a4a5 (ndmonlib 6ad5cfa, nd100x 648c091, nd500x 4f4d7cf, norskdata-ndfs 5d8a195),
Release, built 19:51. Release ctest 121 of 122 (link_real_app needs SX_ND100X). Same 253 rows, runner and counting
rule as round 37 (its scripts copied to `~/ts41-work/scripts`, `sum41.py`). Ports 5897 and 5898, checked free. Root:
a copy of the owner's root taken 20:07:59 (1161 files, 110 570 694 bytes). Run 20:08 to 20:47. Results
`~/ts41-work/res-r41-1.json`, `res-r41-2.json`, compared row by row with round 37's.

| Phase | rows | starts (round 37 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 |
| 2 compilers | 16 | 9 / 9 | 0 / 0 | 3 / 3 | 0 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 61 / 61 | 22 / 22 | 51 / 51 | 2 / 2 | 2 / 2 |
| all | 253 | 120 / 120 | 23 / 23 | 86 / 86 | 2 / 2 | 22 / 22 |

No row changed its count. One row got further inside the same count:

- **SSY-SERVER-A05.** In round 37 it stopped at 232B RenameFile `(ND-OPERATIONS)SSY-SYSF-A04:DATA`, answer 73B not
  measured. Now 232B passes back 73B (ndmonlib 849d13d). The program then prints `SPRINT server error: 73 (octal)`
  three times and `SPRINT server error: 132 (octal)` four times, and stops at `[STOP] FileSystemFunction (327B) from
  the ND-100: function 1B on 73B is not built` (P=147726, A=000073). So 327B function 1B is the next thing to measure
  for it.

The other stops are the same as round 37, with the same rows.

## Round 42: GIVE-USER-SPACE through 70B (2026-12-21)

The UE installer's GIVE_USER_SPACE gives `GIVE-USER-SPACE <dir>:<user> <n>` through 70B. ndmonlib had only the
@ door.

**Carve.** The S3CP command table row of GIVE-USER-SPACE points at GIUSE, 006-S3FS 144612B. GIUSE reads the
user name (COLUN), checks for SYSTEM (TUSSY), reads the page count (CLPAR; a negative count gives 0174
ILLEGAL PARAMETER), then gives 054 (NOT SO MUCH SPACE UNRESERVED IN DIRECTORY) or 0160 (TWO PAGES MUST BE
LEFT UNRESERVED). Lane B's "44 and 112" are these two codes in decimal.

**Measured** on lane 2 (fpp 48) as SYSTEM, with probes `tools/image/nd100-probes/GUSA.MAC`, `GUSB.MAC` and
`GUSC.MAC` and the commands file `tools/image/lane2-commands/GUS.cmds`. A is the text, D is a buffer, T and X
are loaded with 3 and 4.

| Text | Printed | Return |
|---|---|---|
| `GIVE-USER-SPACE PACK-ONE:QQGU 5` | nothing; USER-STATISTICS then gave 0 PAGES USED OUT OF 5 PAGES | P+1, A D T X as loaded |
| `GIVE-USER-SPACE QQGU 999999` | CR LF, NOT SO MUCH SPACE UNRESERVED IN DIRECTORY, CR LF | P+1, A D T X as loaded |
| `GIVE-USER-SPACE QQGU,-1` | CR LF, ILLEGAL PARAMETER, CR LF | P+1, A D T X as loaded |

The error comes back as printed text, not as a code in A. How the installer gets codes 44 and 112 from it
is NOT VALIDATED.

Lane B's probe MUE1 gave the same result for `PACK-ONE:U 5` (`ue-installer-commands-lane2-2026-12-21.md`).

**Built** in ndmonlib as a 70B door that runs the @ prompt's code. It stops by name in two cases, which
were not measured from a program: a user other than SYSTEM, and no page count.

### SET-DEFAULT-FILE-ACCESS: measured, not built (ndmonlib BUGS M176)

Measured on lane 2 as SYSTEM, typed and through 70B, with `tools/image/lane2-commands/SDF.cmds` and the probe
`tools/image/nd100-probes/SDFA.MAC`. USER-STATISTICS SYSTEM was read after each command.

- **The fields:** public, friend and own. An empty field leaves that one as it was; N is none.
- **The installer's two forms:** `,N,RWAD,,` gave PUBLIC NONE and FRIEND READ, WRITE, APPEND, DIRECTORY.
  `,,RWACD,,` set FRIEND to all five.
- **A fourth field:** `UTILITY` did not change UTILITY.
- **Bad letters:** `X,,,` and `,,,NOSUCHU` gave ILLEGAL CHARACTER IN PARAMETER.
- **Through 70B:** nothing printed, back at P+1.
- **No parameters:** it asks `PUBLIC ACCESS (R,W,A,C,D IN COMBINATIONS OR N):`.

**The carve.** SDFIA (006-S3FS 157247B) touches the user entry (RUSER, WUSER) only on the
SET-INITIAL-FILE-ACCESS path (SIFIA 157245B). For SET-DEFAULT-FILE-ACCESS it writes a word through a pointer
and PUT1L. Whether that word lasts for this log-in only is NOT VALIDATED, so the command is not built.

## Round 41: the float programs at 48 bits, lane 2 against sintranx; second-directory user entries put to Ronny (2026-12-21)

- **LB6F at 48** (FMAC-1920C first in the log-in): prints nothing, HELP not echoed, ESCAPE `USER BREAK AT 12027B`. As
  at 32 bits (round 6: 2214B, 67635B; the address moves from run to run). sintranx at 48 (the default when the root
  has no `SINTRANX/settings/ND100.json`, read in sintranx `src/core/core.c`; runner as round 14, private root
  copy): prints nothing, no monitor call at all in its MON log, ESCAPE `USER BREAK AT 130327B`. Same.
- **LB6R at 48** (six programs in one log-in): CC-COM-100 USER BREAK AT 154020B, DEBUGGER ERROR 14 AT 7 PAGE NO. 100,
  as round 6. DMAC-1915E after DEBUGGER: banner, then after HELP ERROR 14 AT 13120 PAGE NO. 105, as round 6's run
  after DEBUGGER. FMAC-1920C after those: `ERROR 24 AT 125733; PRIVILEGED INSTRUCTION`; round 6 did not write down
  FMAC-1920C's line from LB6R, so there is nothing at 32 bits to set it against (NOT VALIDATED as same or
  different). PLANC-100-B-I01: the terminal took nothing more, as round 6, so ND-500-MON-J was not reached.
- **LANEB-P2-45 at 48:** the 21 rows with an error text and GREP (USER BREAK AT 2176B) gave the lines the 2026-12-20
  run gave at 32 bits (same as SINTRAN list above). OR-JULIE-C00 again took no ESCAPE and the rest of the run typed
  into it, as on 2026-12-20, so the silent rows from it on were not measured by this run.
- **INST-BG-500-C02 alone at 48** (with nd100x's guest MON trace): prints nothing in 25 s; ESCAPE `USER BREAK AT
  5335B`. Its calls are a loop of 33B AltPageTable, 34B NormalPageTable and 312B CheckMonCall (9954 each in the
  run) with 140606 FAD between them. sintranx at 48: the same three calls in a loop (27185 each), ESCAPE `USER
  BREAK AT 5402B`. Same loop; the float in it changes nothing the program prints in this time.
- So the 32-bit results for these programs stand at 48, except LB6R's FMAC-1920C line, which has no 32-bit record.
- **Second-directory user entries:** sintranx holds a second directory as an NDFS image (not a folder); ndmonlib has no
  route to its user entries. Put to Ronny (Questions for Ronny); not built.

## Round 40: 232B and 220B 073B for a user with no pages; the float check run again one program at a time; USER-STATISTICS with two directories (2026-12-21)

### 232B and SSY-SERVER-A05 with ND-OPERATIONS at 0 pages

- **Lane 2 (48 bits, as SYSTEM, `tools/image/lane2-commands/R232.cmds`):** before ND-OPERATIONS exists, `RENAME-FILE
  (ND-OPERATIONS)SSY-SYSF-A04:DATA,X:DATA` prints NO SUCH USER NAME IN MAIN DIRECTORY. After `CREATE-USER
  ND-OPERATIONS` (USER-STATISTICS: 0 PAGES USED OUT OF 0 PAGES, as the test root's entry) it prints NO SPACE IN
  DEFAULT DIRECTORIES, and SSY-SERVER-A05 prints `SPRINT server error:  73  (octal)` first.
- **The trace (R232 run with nd100x's `ND100X_GUEST_MON_TRACE`):** SSY-SERVER-A05 never gives 232B on lane 2. Its
  274B GetFileIndexes answers 073B (sintranx the same), then its 220B DirectOpen of (ND-OPERATIONS)SSY-SYSF-A05:DATA,
  D 6 T 2, answers 073B at P+1. sintranx answered that 220B with 056B (core lane's MON log
  `~/ts37-work/mon-logs/g5897-07/SSY-SERVER-A05-...LOG`, call 137), so the program went on to the 232B it then
  stopped at. The cause was the open, not 232B.
- **232B itself, from a program:** probe `tools/image/nd100-probes/MB73.MAC` (`MB73.cmds`): X
  (ND-OPERATIONS)SSY-SYSF-A04:DATA gave `N 000073 000022 000033`, X as loaded; (UTILITY)NOSUCH:DATA 056B.
- **Carve:** GDEFD (055263B, 006-S3FS), asked by the name lookup (GFILI, SEPOB), walks the entered directories,
  reads the user's entry in each (RUSER), takes the first whose double word at `LDD ,X 43` is not zero, and gives
  `SAA 73` at 055372B when none is. That the double word is the pages reserved is read from lane 2
  (GIVE-USER-SPACE turns 073B into 056B, BUGS M170), not from the code.
- **Built:** ndmonlib 4f6b381 and 47126c3 (232B; the open used by 50B and 220B gives 073B for a file not there of a
  user with no pages, no directory in the name), 849d13d and 7f2b55f the catalogue; NDInsight 068e5320 and e42db5a1.
  CI green. Tests failed first.

### Float check, run again one program at a time (rounds 38 and 39 corrected)

Round 38 ran four machines at once with fixed 25 s waits, and names were typed into earlier programs (round 39).
Run again: each program alone on its own lane-2 machine at 48 bits (three machines at a time), put on SYSTEM from
the test root as NAME:PROG, typed at `@`, then a wait of up to 120 s for `@`, then ESCAPE twice, with nd100x's
float log in that machine's own folder. The list was rebuilt from the command files of 2026-12-01 to 2026-12-21
(260 files): the typed names, also those typed with KEYS and those in brackets, matched to the root's :PROG files,
101 programs. The 91 of round 38 could not be rebuilt exactly (a first parse gave 82). Every count holds the one
NLZ of SINTRAN's start-up (SYSEVAL).

- **Four programs ran float arithmetic**, not one as round 38 said:
  - BACKGAMMON: FAD 201, FSB 494, FMU 69, NLZ 142, DNZ 627 (at the 120 s limit);
  - FMAC-1920C: FMU 59956, FDV 6 (at the 120 s limit, nothing printed);
  - INST-BG-500-C02: FAD 806589 (at the 120 s limit, nothing printed);
  - IDB-XREF: FAD 1, NLZ 1 besides SYSEVAL's, DNZ 1 (ended on its own).
- The other 97 ran none: 41 ended on their own within 120 s, the rest waited (at the limit). 9 printed NO SUCH FILE
  NAME when started, for their own files (ACC-S-32/48, DATABASE-GENERAT, MELD-LINKER, NORA-LINKER, PICDISP-07/08/09,
  UE-MENU-C00): they ran no float before that.
- **So earlier 32-bit lane-2 results with FMAC-1920C or INST-BG-500-C02 are NOT VALIDATED at 48 bits:**
  `lane2-commands/LANEB-P2-45.cmds`, `LB6F.cmds` and `LB6R.cmds` (lane-b-round6-2026-12-14.md). Rerun in round 41.
- Limit, as before: float that comes only after input the run did not give is not covered.

### USER-STATISTICS and DIRECTORY-STATISTICS with two directories entered

- **How sintranx holds a second directory (read 2026-12-21):** an NDFS image mounted in a drive unit
  (`sx_disc_mount`), entered with ENTER-DIRECTORY, read and written in place through norskdata-ndfs C; its host
  root is `ndfs:<slot>` (sintranx `src/host/sx_discs.h`). Not a folder, so no USERS.JSON of its own. The user
  entries are in the image, but no route of the host table carries one to ndmonlib (no function for it, and
  MonHostStat holds no entry). Reading them needs a new host function or a new dependency, so it is a question for
  Ronny (Questions for Ronny, "Where USER-STATISTICS reads the user entries ..."), not built.

- **Lane 2 (`UST2.cmds`, `UST3.cmds`, the UE floppy 210518C03-SW-01D entered as index 40):** SYSTEM, PACK-ONE:SYSTEM,
  FLOPPY-USER, :FLOPPY-USER and the empty name read PACK-ONE's users only; 210518C03-SW-01D:FLOPPY-USER,
  2105:FLOPPY-USER and 210518C03-SW-01D: gave `USER 0 : 210518C03-SW-01D:FLOPPY-USER` with no DEFAULT ... ACCESS
  lines; 210518C03-SW-01D:SYSTEM and NOSUCHDIR:SYSTEM printed nothing. With the floppy made a default directory,
  FLOPPY-USER gave both users, PACK-ONE's first. DIRECTORY-STATISTICS PACK-ONE gave PACK-ONE's block; no name gave
  both. SET-MAIN-DIRECTORY of the floppy: ILLEGAL DEVICE TYPE.
- **Carve:** USEST (145376B, 006-S3FS) prints the three access lines only when word 0 bit 14 of the user's
  directory entry is set (GDIRT at 145746B, `BSKP ONE 160 DA` at 145751B). That bit 14 means "main directory" is a
  GUESS, NOT VALIDATED (the floppy could not be made main).
- **Built (ndmonlib ea1648b, 0580aa8; NDInsight d08bbe07; CI green; tests failed first):** the main directory's users
  and block with a second directory entered; a directory not entered prints nothing. Still stop by name: another
  directory's users or counts (only the main directory's entries are in USERS.JSON), a bare name while another
  directory is a default one, DIRECTORY-STATISTICS with no name. Lane B was told to rerun the UE installer once the
  sintranx pin holds 0580aa8.

## Round 39: USER-STATISTICS built for the UE installer; round 26's stops 7 and 8 at 48 bits; the silent IN-CONV (2026-12-21)

**USER-STATISTICS through 70B** (the UE installer stopped at `USER-STATISTICS ...,(SYSTEM)TEMP-FILE-36D:TEMP`).
The installers' line templates (read in the root's programs): COS-BAS-IN-E04 `USER-STATISTICS,<<P1>>:<P0>,<TEMPFILE>`,
XMSG-IN-L03 `USER-STATISTICS,<P0>,<TEMPFILE>`. The L07 routine is 145376B in 006-S3FS (command table; a loop over the
user entries, not carved further). Measured on lane 2 at 48 bits (`tools/image/lane2-commands/UST1.cmds`, SYSTEM):

- `USER-STATISTICS SYSTEM,TERMINAL` and `,PACK-ONE:SYSTEM,TERMINAL`, `,:SYSTEM,TERMINAL`, `,SYS,TERMINAL`: the same
  block, right after the echo's CR LF: `USER 0 : PACK-ONE:SYSTEM`, then lines indented 14 blanks: `CREATED 13.09.05
  JULY 6, 1998`, `LAST DATE ENTERED 09.34.38  DECEMBER 16, 1988`, `DEFAULT PUBLIC ACCESS : READ`, `DEFAULT FRIEND
  ACCESS : READ, WRITE, APPEND`, `DEFAULT OWN ACCESS : READ, WRITE, APPEND, DIRECTORY`, `17092 PAGES USED OUT OF 24750
  PAGES`, `MAXIMUM NUMBER OF FILES : 256`.
- `,RONNY,TERMINAL`: `DEFAULT PUBLIC ACCESS : NONE`, COMMON in the others. `,,TERMINAL`: all nine users by user index;
  FLOPPY-USER (last entered 0 on the pack) has no LAST DATE ENTERED line. `,NOBODY,TERMINAL`: nothing.
- To `(SYSTEM)TEMP-FILE-36D:TEMP` after `SET-TEMPORARY-FILE` and to `"UST-NEW"`: nothing on the terminal; the file held
  the same text with even parity, 399 bytes. `,SYSTEM,UST-NOFILE`: CR LF, `NO SUCH FILE NAME`. No parameters:
  `USER NAME: `.

Built in ndmonlib (BUGS M175), test first in `test/unit/test_command_files.c` with the lane-2 texts and the pack's
entry values. Stops by name: no parameters, another directory, the start of more than one name, a user whose entry
values are not in USERS.JSON.

**Stop 7 at 48 bits** (`S7B.cmds`): `ND (SYSTEM)BM-FILERE-B02` gives `"(SYSTEM)BM-FILERE-XX-B02:SEG"` FREE SEGMENT NOT
FOUND, `ND (SYSTEM)TEST-REAL` gives `"(SYSTEM)FORTRAN-LIB-K02:SEG"` FREE SEGMENT NOT FOUND, as core round 33 at 32
bits. Missing files: BM-FILERE-XX-B02:SEG is made by the product's install (core round 33), FORTRAN-LIB-K02:SEG is on
no disc found. Typed by name (`S78.cmds`) a :DOM gives NO SUCH FILE NAME on lane 2.

**Stop 8 at 48 bits** (`S78.cmds`): DEBUGGER and `LOAD-BINARY DEBUGGER-F01`: `ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS`,
`PAGE NO.: 100`, and the console block `15B:16B ... BAK01.7B`, `Outside segment bounds`, `Page number...........100B`.
The cause (read in the program and the 205B YAML): words 4-5 are `SAT 0; MON 205B`, function 0 GET DATA SEGMENT, which
makes the debugger data segment the program's first segment; the next fetch, at 7, is outside it. Same as SINTRAN.

**The sweep's silent IN-CONV (round 38).** Not the program and not the order of programs: IN-CONV printed its three lines
after FTPRT-D02 and ESCAPE (`S78`), after the sweep's whole order (`INC3`), on a pack with the sweep's 23 files
(`INC4` via `INC2.cmds`), with the float log, and on four machines at once each typing only IN-CONV (`INC2`). With all of
those at once (four machines, float log, 23 files, INC3's order) two of four were silent; in both, no `@` came after the
earlier programs' ESCAPEs, and the script typed on after its 25 s waits ran out, so IN-CONV's name went to an earlier
program still holding the terminal. The sweep's line is a script out of step under load, not a result. The sweep's
"no float arithmetic" counts are per typed name, so programs typed out of step there are counted under the wrong name;
NOT VALIDATED which ones.

## Round 38: which 32-bit lane-2 results could depend on the float size; round 26's stops 3, 5 and 6 (2026-12-21)

### What the float size changes on lane 2 (read and measured)

- nd100x reads the float size in six places only: FAD, FSB, FMU, FDV, NLZ and DNZ (`src/cpu/cpu_instr.c`, the six
  `g_current_fpp_type == FPP48` tests). LDF and STF always move three words (T, A, D), at 32 bits as well.
  nd500x never reads it, so ND-500 programs (every PLANC-500 and FORTRAN-500 probe) cannot depend on it.
- So a lane-2 result from 2026-12-01 to 2026-12-21 can differ between 32 and 48 bits only through (a) an ND-100
  program that runs one of those six instructions, or (b) the CPU type SINTRAN works out at start-up (SYSEVAL's NLZ:
  MON 262B byte 2, and whatever reads it). Before the first such instruction both runs execute the same instructions.
- SINTRAN alone (F48C.cmds, new option `LANE2_TRACE_FLOAT` of `lane2-commands.sh`: nd100x's float log): boot, the
  start-up job, LIST-BATCH-PROCESS, TERMINAL-STATUS, WHO-IS-ON, LIST-FILES, DIRECTORY-STATISTICS, USER-STATISTICS,
  DATCL, LIST-REENTRANT, LIST-OPEN-FILES, CREATE-FILE, COPY-FILE, DELETE-FILE, PERFORMANCE-INFO: 237 274 LDF,
  215 835 STF and **one** NLZ (SYSEVAL); no FAD, FSB, FMU, FDV or DNZ. So results that only typed SINTRAN commands
  are not affected.
- The 574 ND-100 probes (`tools/image/nd100-probes/*.MAC`) hold none of the six instructions (read: searched the
  sources for the six names).
- Every program from the test root that a lane-2 command file of this period typed (the typed names of the 268
  command files added or changed from 2026-12-01 to 2026-12-21 matched against the root's :PROG files: 91 programs;
  the :BPUN files RONNY, DMAC-1915G and FMAC-1408D's :BPUN left out) run on lane 2 at 48 bits as SYSTEM, each typed at
  `@`, 25 s, then ESCAPE, with the float log, the float lines counted per program. All 91 started (the only `NO SUCH
  FILE NAME` is ACC-S-32/48's own file, as P2-4). **Only BACKGAMMON ran float arithmetic** (WRONG, corrected in round 40: four programs did; this sweep got out of step, round 39) (FAD 201, FSB 494, FMU 69,
  NLZ 141, DNZ 629); the other 90 ran none in their first 25 s. Limit: a program that runs float only after input
  it did not get here (a reply, a menu choice) is not covered; the earlier runs that typed such input into
  NOTIS-CALC, NOTIS-BG or TCCOM, for example, are NOT VALIDATED by this.

| Earlier lane-2 result (32 bits) | Float in it? | Status |
|---|---|---|
| IDB-XREF status digit (round 36) | yes (its own NLZ, FAD, DNZ; this sweep's 25 s did not reach them) | rechecked (round 37): no digit at 48, as sintranx |
| BACKGAMMON, `lane-c-round7-2026-12-14.md` section 3 | yes | rechecked (round 37, F48B): the board, as sintranx |
| 262B bytes, `262b-machine-variants-lane2-2026-12-18.md` | CPU type | not affected: both sizes measured there |
| `test-content-lane2-2026-12-17.md` `Computer :` lines | CPU type | not affected: measured per machine there |
| ND-100 probe pages (`moncall-*-nd100-*`, `mon3x-lane2`, `monb*`, lane B/C probe rounds) | no (sources) | not affected |
| ND-500 probe pages (PLANC-500, FORTRAN-500) | nd500x ignores the setting | not affected |
| SINTRAN-command pages (escape, terminal mode, batch, files, friends, users, RT, XMSG, COSMOS commands) | no (F48C) | not affected |
| the other 90 test-root programs' first 25 s (lane B/C rounds, P2 sweeps, `LANEB-P2-45.cmds`) | round 40, one at a time: FMAC-1920C and INST-BG-500-C02 run float too | NOT VALIDATED for `LANEB-P2-45`, `LB6F`, `LB6R` (round 40); the others not affected up to their first input |

### Round 26's stops 3, 5 and 6

- **Stop 3, 65B from a program on another terminal** (6 programs): already built (ndmonlib 24b482f, in sintranx's
  pin 32e70aa; sintranx prints the block on the console). It was built from OTH5's 105B block; now measured for 65B
  itself (`tools/image/lane2-commands/Q65T.cmds`, probe QERB built by `lane2-nd100.sh`, run by SYSTEM on terminal 39):
  terminal 39 gets `<`, `NO SUCH USER NAME`, `@` and nothing more; the console gets CR LF, `ERROR   * 15B:35B *
  1988-12-16 09:34:49 * BAK02.10B`, `SINTRAN III Runtime System`, `File-system error`, `No such user name`. As built.
  ndmonlib 4c78a43 cites it (BUGS M173).
- **Stop 5, `SINTRAN file-error when calling file!`** (IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02): the same on
  lane 2 (`INC1.cmds`, IN-CONV-XX-A03 from the root, as SYSTEM): `^callfile (211229:f)in-:init`, `DIRECTORY NOT
  ENTERED`, `@`. In sintranx (MON log) the failing calls are 256B FullFileName and 50B OpenFile of
  `(211229:F)IN-:INIT`, both 26B. Same as SINTRAN; not a gap. (In the 25 s sweep above IN-CONV printed nothing before
  ESCAPE, `USER BREAK AT 46B`; why it differs from INC1 was not looked into, NOT VALIDATED.)
- **Stop 6, `Error when opening the data base file`** (MELD-LINKER, NORA-LINKER, NORA-FRANZ-LINK): already sorted
  (round 22: PICASSO-DABAS:DATA is on no disc; same as SINTRAN).
- Left from round 26's list: stop 7 `FREE SEGMENT NOT FOUND` (BM-FILERE-B02, TEST-REAL) and stop 8 `ERROR 14` /
  `OUTSIDE SEGMENT BOUNDS` (DEBUGGER-F01, DEBUGGER). Not looked at this round.

## Round 37: lane 2 now runs 48-bit floating point (2026-12-21)

The owner's decision: the compare machine is an ND-120/CX with **48-bit** floating point. `tools/image/lane2-lib.sh`
now writes `cpu = ND120CX`, `fpp = 48`. The `fpp = 32` it had since 2026-12-01 was copied from nd100x's
`config/ND5000.ini` to get a CPU type NKSERV accepts; nobody checked the float size then.

Measured on lane 2 with `fpp = 48` (command files `tools/image/lane2-commands/F48A.cmds` and `F48B.cmds`):

- Boot and Nucleus: the start-up text has `No domino controllers found in system` (1050B:35B, as with 32 bits) and
  nothing else from PROMAN in 150 s after boot; no `Nucleus not started`, no `Error in Nucleus initialisation`.
  So NKSERV accepts this machine too. Why (which CPU-type values NKSERV takes; 262B gives 6 here, 7 at 32 bits): NOT READ.
- The start-up job ran and ended; batch 1 then `IDLE`.
- `TERMINAL-STATUS 670,,`: `670 SYSTEM COMMAND 0 3`.

IDB-XREF, side by side (lane 2: F48A; sintranx: build `~/m2-sxpin`, the round-26 runner, copies of the owner's root
with `XMSG.json` removed, IDB-XREF as SYSTEM):

| Machine | `" A-DBSERV-IN ", status is` |
|---|---|
| lane 2, ND-120/CX, 48 bits | no digit |
| sintranx, root as it is (no `ND100.json`: ND-100/CX, 48 bits) | no digit |
| sintranx, `ND100.json` `{ "cpu": 120, "fpu": 48 }` | no digit |
| sintranx, `ND100.json` `{ "cpu": 120, "fpu": 32 }` | `2` |

So at 48 bits lane 2 and sintranx agree. The digit comes out only on a 32-bit unit. The conversion is at
012133B-012210B in IDB-XREF (divide by 10, `NLZ 20`, `FAD 102`, `DNZ -20`); `FAD 102` reads the words at 012267B,
`040640B 000000B 012370B`. As a 32-bit number (A,D: 040640B 000000B) or a 48-bit one (T,A,D) they give
different values, which is why the result depends on the unit. Which value each gives and which is the one the
program was written for: NOT WORKED OUT.

Background, not needed for the change (all read, sources given):

- SINTRAN finds the float size itself at start-up: `SYSEVAL` in `PH-P2-OPPSTART.NPL` (NDInsight
  `SINTRAN/NPL-SOURCE/NPL`, version L) does `T:=0; A:=1; *NLZ 20` and takes T changed as 48 bits. Nothing in the
  generation picks the size.
- The MON 262B manual text (NDInsight `Developer/MON/Monitor Calls.md`): CPU type 4 = ND-110/CX or ND-120/CX with
  48-bit, 5 = the same with 32-bit floating point.
- ND-120/CX boards were made with either size: the local sintran.com mirror lists board 3202 as 350102, 350104,
  350106 "ND-120 CX CPU with 48 bit floating point" and 350002, 350103, 350105 "... with 32 bit floating point"
  (mirror `docs/hardware/nd-100/nd-3501*.md`, `nd-350002.md`). The ND-100/CX product sheet (NDInsight
  `Installation/Product-Info/ND-100CX-A1-EN.md`) calls 48 bits standard and 32 bits optional.
- Which size the real ND-5000 machine this pack came from had: not known.

Earlier lane-2 results that ran with 32 bits and used floating point (found by searching the measurement pages for
float words, so the list may be short):

- IDB-XREF status digit (round 36): rerun above; at 48 bits no digit, as sintranx.
- BACKGAMMON (`lane-c-round7-2026-12-14.md` section 3): lane 2 at 32 bits gave `BASIC RUN ERROR AT ADDRESS 124662:
  ZERO OR NEGATIVE MARGIN`. Rerun at 48 bits (F48B): it draws the board, as the 48-bit shell and sintranx do.
- 262B GetSystemInfo bytes (`262b-machine-variants-lane2-2026-12-18.md`): measured for both sizes already; the
  ND-120/CX 48-bit row (6, 8, 0200B, 014B) is now the lane-2 machine. No rerun needed.
- ND-BASIC FOR loop (NDInsight `Installation/Software/ND-BASIC-100/TOOLCHAIN.md`): `0 0 0` with "the machine of
  lane 2"; that was the nd100x shell, not lane 2. Not rerun.
- `test-content-lane2-2026-12-17.md` `Computer :` line and other runs from 2026-12-01 to 2026-12-21 that print
  computed numbers: not checked one by one.

## Round 36: IDB-XREF's missing status digit is the root's floating-point size

IDB-XREF prints `" A-DBSERV-IN ", status is  2` on lane 2; on sintranx no digit (a 0 byte). Checked again this round:

- The connect routine's status is the same on both machines. After XFREA it reads the answer letter's word 0
  (000441B, the same on both) and returns 2 (005041B-005076B, IDB-XREF.PROG, address 0 at file word 400B).
- No monitor call between the last XFREL and the print writes the program's text (sintranx MON log).
- The digit is made with floating-point instructions (ndmonlib BUGS M165, closed 2026-12-18).
- Lane 2's machine then was an ND-120/CX with 32-bit floating point (`fpp = 32`, an unchecked copy of ND5000.ini;
  48 since round 37). The test
  root has no `SINTRANX/settings/ND100.json`, so sintranx runs it as an ND-100/CX with 48 bits (its default).
- Measured (round-26 runner, build `~/m2-sxpin`, copies of the owner's root, IDB-XREF as SYSTEM):
  - as the root is: `status is  ` and no digit;
  - with `ND100.json` = `{ "cpu": 120, "fpu": 32 }`: `status is  2`, as lane 2.

So no monitor call or emulator fault: the cause is the root's machine setting. Not changed here: the owner's root
is not this lane's, and the floating-point size is a whole-root choice (sintranx's note says a program built for 48
bits, SPILL-48, hangs on a 32-bit machine). It is a question for the owner and the test-system lane.

## Round 35: TERMINAL-STATUS's batch row from the carve

Built in ndmonlib 32e70aa (BUGS M155), through 70B. The carve is in NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/TERMINAL-STATUS-ROW.md`.

- **The two number columns** (TERMS, L07 S3CP):
  - CPU-MIN is a double word from a table indexed by the RT-description number, divided by the word at 004122B (9TIM2).
  - OUT OF is now - TIMON (144115B, the time taken with MON 11 at 120743B, stored at B-61), divided by 9TIM2.
  - Both use `RDIV`, which drops the remainder. 9TIM2's value was not read; on lane 2 OUT OF counted one a minute.
- **The INLOG test:** when the word is 0, DTDEC prints A = 0 and the row ends, as lane 2 printed for 672.
- **Which process has INLOG set:** the stores into INLOG were read (1 at 047652B and 065302B, 0 at 065357B and 067375B,
  -1 at 102740B). Their callers were not, and no segment carve writes TIMON. So which code sets the two words for the
  boot's batch process is NOT READ. The earlier "nearest symbol" names (RBACK, UEPRE and the rest) come from a
  resident list whose addresses overlap S3CP; they are not routine names.
- **Built from lane 2:**
  - a process the initial commands start has INLOG set (TSB4, also with its job file missing): OUT OF in whole
    minutes since it started, two blanks, an empty last command;
  - one a typed BATCH starts does not (TSB5 to TSB8): OUT OF 0, nothing after;
  - ABORT-BATCH and BATCH keep both (TSB2).
  - The host says when it runs the initial commands: `mon_initial_commands_set_running(true/false)`.
- **Still stopped by name:** a batch process running a job (lane 2 showed `HOLD` and `(SYSTEM)ND-500-MON-J`), and
  a minute or more of CPU time.
- **For the core lane:**
  - sintranx calls `mon_initial_commands_set_running(true)` before the first initial command and `false` after the
    last, in `src/services/initial_commands.c` `sx_initial_commands_run`;
  - move the ndmonlib pin to 32e70aa.

## Round 34: DIRECTORY-STATISTICS built for a folder root (question 29 answered)

Ronny answered question 29: no page store. Built in ndmonlib 2bd26fb (BUGS M174), through 70B only (the form
INST-BASY-I05 uses); the @ prompt still answers "not in sintranx yet".

- **The numbers** are sintranx's own emulated counts for a folder root, not SINTRAN's bit-file counts:
  - OUT OF = the size the host sets for the root (a new field in ndmonlib's directory entry; sintranx must read it
    from `SINTRANX/settings/PACK.json`, core lane). No size set: stops by name.
  - UNRESERVED = size - every user's reserved pages - 7.
  - UNUSED = size - every user's used pages - 7.
  - The largest free area = UNUSED.
  - The 7 are the directory's own pages, read in the carve (round 33).
  - A user without page counts in USERS.JSON: stops by name.
- **The limits** (Ronny: the numbers must stay within what SINTRAN and its monitor calls can hold):
  - every count is kept to 0 .. the size, so quotas larger than the size give 0;
  - the size is at most 2^30 - 1 pages. Read in the carve: DIRST keeps the size as a double word and finds the
    bit-file blocks by shifting it left 2 (141715B), which wraps at 2^30.
  - The numbers are printed by MDDEC (S3FS 040521B), which steps through nine double words. The words at DPT10
    (010034B) in the S3IDPIT carve are 10^9 down to 10^1, so up to ten digits, and 2^30 - 1 has ten.
  - NOT READ: which segment is mapped at 010034B while DIRST prints, and whether MDDEC prints signed.
- **GetNameEntry (245B)** now gives the same size in its capacity words (8 and 9), so both calls agree; 36945 gives
  lane 2's words. No size, or one above 2^30 - 1: stops by name.
- **Tests at the edges** (ndmonlib `test_command_files`, `test_mon_handlers`): the lane-2 users give UNRESERVED
  4986 as lane 2; the largest size prints 1073741823; one above it stops; quotas larger than the size give 0; a
  size of 0 stops.
- **Not the same as lane 2:** with lane 2's users the formula gives UNUSED 19432; lane 2's bit file gave 19381
  (DST2) and 19371 (DSTA). The largest area on a real disc is smaller than UNUSED (11756 on lane 2).
- **For the core lane:** sintranx reads the size from `PACK.json`, refuses a size above 2^30 - 1 by name when the
  root is read, passes it to the directory entry, and moves the ndmonlib pin to 2bd26fb.

## Round 33: the carve gaps for the owner's option 1 closed; design of the page store (question 29)

**Carve gaps.** Everything below was read in the L07 code; the NDInsight DIRST README has the addresses.

- **The 7th page is page 0.** CREATE-DIRECTORY's loop starts at page 0, and page 0 goes straight to ALPAG and takes
  one off the count (137173B-137176B to 137322B). So the directory takes 4 pages itself (page 0 and the 3 bit-file
  pages). Then the user file's index and data page (WUSER) and the object file's index page (WOBJE) make 7. ndfs-py
  states the same rule as measured on SINTRAN M; this round checked it in the L07 code.
- **The "+1" in WUSER** is the new user-file data page that WUSER takes (RSPAG, 053451B) when a slot is empty.
- **The object file's data pages are charged to their user,** not to the unreserved count. WOBJE calls CUSED with +1
  for the user (056036B-056044B), and CUSED adds to the user's pages-used count.
- **TAKE-USER-SPACE's 55B:** the new reserved count (reserved - n) minus the pages used is below 0. A negative n
  gives 174B.
- **The used pages no file holds** (lane-2 base pack): 17563 used - 17506 charged to users - 7 (the directory's own
  pages) = **50 pages used and charged to nobody**. Separately, SYSTEM's charge is **1504 pages more** than its files
  and object pages hold. Neither was identified. Both are this pack's own history (how they came about is not known),
  not something a command makes. Named stop: a sintranx root starts clean, so it will not have them, and the lane-2
  numbers can be checked only as changes (DST4), not as the pack's totals.

**Design note: the page store.** Ronny chose a real unreserved count and a free-page map per root. What it needs:

1. **The size,** in pages: a new key in `SINTRANX/settings/PACK.json`, next to the pack name.
2. **The unreserved count:** USERS.JSON's top-level key `ndfs.directory_pages_unreserved`. ndmonlib already reads and
   writes this key (mon_config_get/set_unreserved_pages), but the test root does not have it.
3. **The free-page map:** a new file, one bit a page in bit-file order (bit 0 = free), e.g. `SINTRANX/PAGES.MAP`.
4. **Where each file's pages are:** a page list in the file's `.xat` side file. A delete must free the exact pages,
   and the largest free area depends on where files sit.
5. **Which page a new page gets:** SINTRAN's allocator (RSPAG, ALPAG), which must be carved before coding. It is NOT
   VALIDATED which page SINTRAN picks.
6. **A root that already has files** needs a first layout: page 0, the bit file, the user file and the object file as
   CREATE-DIRECTORY, WUSER and WOBJE place them, then the files in a fixed order through the carved allocator.

Every path the carve shows then changes the store: CREATE-USER (nothing), GIVE/TAKE-USER-SPACE and DELETE-USER (the
count), user and object entry writes (count, map, CUSED), and file create, extend and delete (map, the user's pages
used). The question is number 29 in "Questions for Ronny".

## Round 32: carve gaps behind DIRECTORY-STATISTICS and the TERMINAL-STATUS batch row

Nothing built. The carve write-ups in NDInsight were extended (DIRST README, TERMINAL-STATUS-ROW.md, the same paths as
round 31).

- **What moves the unreserved count (field 23B), read in the code:** CREATE-DIRECTORY sets it to the size and takes
  off only the bit-file pages (3 on this pack; it sets the object and user file pointers to 0). WUSER takes off the
  user file's new index pages plus one, and gives one back when a page is freed. WOBJE takes off the object file's new
  index pages. GIVE-USER-SPACE takes off n, TAKE-USER-SPACE adds n, and DELETE-USER (through ALPOF) adds the user's
  reserved pages. CREATE-USER does not touch it.
- **Measured** (`DST4.cmds`): CREATE-USER 4986, GIVE-USER-SPACE 10 → 4976, TAKE-USER-SPACE 5 → 4981, DELETE-USER →
  4986.
- **The 7 pages:** by the code, 6 are explained: bit file 3, object-file index 1, user file index and data 2. The
  seventh is NOT VALIDATED.
- **The used pages no file holds:** I walked all 140 object entries from their file pointers, with no name lookups.
  1555 used pages are held by no file: 1512 of them are charged to users (SYSTEM 1507, UTILITY 1, SCRATCH 2,
  DOMAIN-USER 1, RONNY 1), and 43 to nobody. Not identified, apart from the single pages 0 and 10256 and five runs
  (17314-17565, 19323-19372, 32762-32859, 33138-33652, 34213-34850).
- **INLOG** (the word TERMINAL-STATUS tests before printing OUT OF, the two blanks and the last command): S3CP stores
  1 into it at 047652B and 065302B, 0 at 065357B and 067375B, and -1 at 102740B. Which of these runs at a log-in, a
  batch job's start or the boot's initial commands was not read. So the batch row is not built, and it still stops by
  name.
- **Not done this round:** DIRST's parameter reading, questions and error exits.

## Round 31: the owner's DIRECTORY-STATISTICS formulas checked against the carve and a real pack; PICDISP-07 run

Nothing built. The owner's choice for sintranx (a size set per root; UNRESERVED = size - the users' reserved pages;
UNUSED = size - the users' used pages; the largest area = UNUSED) was checked first, as asked, against the lane-2
pack. The carve is written up in NDInsight next to it:
`tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/141531-DIRST/README.md` and
`DIRST.pseudo.c`; the TERMINAL-STATUS row in
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/TERMINAL-STATUS-ROW.md`.

**Bytes.** `DST3.cmds`: DIRECTORY-STATISTICS into an existing file writes the terminal's text with even parity (219
bytes, read back with ndfs-py), with and without the directory name PACK-ONE.

**UNRESERVED.** SINTRAN prints a stored count, the directory-table field 23B (the master block's unreserved count).
CREATE-DIRECTORY sets it to the size and takes one off for each page it allocates for itself (CRDIR 137153B-137161B,
137322B-137336B, read). On the lane-2 pack: 36945 - 31952 (nine users' reserved pages) = 4993, SINTRAN 4986. The 7:
the new directory's own pages (bit file 3, object file index block and page, user file index block and page), counted
on the pack with ndfs-py. NOT VALIDATED: that CRDIR's loop takes exactly those 7 (its trip count was not traced), and
how CREATE-USER, GIVE-, TAKE-USER-SPACE and DELETE-USER change the field (their code was not read). So the owner's
formula is 7 off on the real pack; size - reserved - 7 matches it, but only for a directory made like this one.

**UNUSED.** SINTRAN counts the 0 bits of the bit file (read, DIRST 141747B-142014B). On the lane-2 pack (base, no run)
36945 - 17506 (the users' used pages) = 19439, but the bit file has 19382 free: 57 pages are used and charged to no
user. 14 of them are the directory's own structures (bit file 3, object file 1 + 8, user file 1 + 1); 43 were not
identified (an ndfs-py walk of every file's pages failed on 90 of the names, so it does not count). The owner's
UNUSED formula does not give the real pack's number, and with only the users' counts no formula can.

**MAXIMUM UNUSED CONTIGUOUS AREA.** The longest run of 0 bits (read). The owner's "= UNUSED" is sintranx's own
choice: on the lane-2 pack it is 11756, not 19382.

So the build waits: the formulas are back with the owner, with these numbers.

**TERMINAL-STATUS batch row** (carve, TERMINAL-STATUS-ROW.md above): after CPU-MIN, GET1L reads the word INLOG of the
terminal's datafield (115147B-115152B). If it is 0 the row prints one number (DTDEC) and ends; otherwise it prints
OUT OF, the two blanks (TCO2 of 020040B, 115162B) and the last command. This fits every lane-2 row (670 from the
boot's initial commands has the blanks, 672 from a typed BATCH never does). Not read: what sets INLOG, and what the
two numbers are. The batch row still stops by name.

**PICDISP-07** run on lane 2 as OTS-CRS-SOURC-1 (`PIC7.cmds`): see round 27's text, now measured.

## Round 30: how DIRECTORY-STATISTICS counts, and the row of a batch process 1 that ran no job

Nothing built in ndmonlib this round.

**DIRECTORY-STATISTICS, read in the L07 carve and checked on lane 2.** The command is DIRST at 141531B in S3FS
(NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/141531-DIRST/DIRST.ASM`).
What it prints, read in the code:

| Printed | Where it comes from (carve) |
|---|---|
| `PAGES UNRESERVED` | `LDD ,X 23` at 142414B: a double word kept in the directory's entry, not computed. ndfs-py reads it as the master block's `unreserved_pages` |
| `PAGES UNUSED` | B56, counted at 141772B: one for every 0 bit in the bit file (the loop 141747B-142014B reads the bit file a block at a time with RBLOC and tests each bit with an executed BSKP ONE n DT, 142060B) |
| `OUT OF ... PAGES` | B52, from GSIZE at 141665B: the directory's capacity (36945, ndfs-py `ext_pages_available`) |
| `MAXIMUM UNUSED CONTIGUOUS AREA` | B46: the longest run of 0 bits. The run (B50) goes on across bit-file blocks; a 1 bit (141777B) or the end (142025B) closes it, and the longest is kept |

Checked on one pack: command file `tools/image/lane2-commands/DST2.cmds` ran DIRECTORY-STATISTICS on lane 2 and
printed `4986 PAGES UNRESERVED AND 19381 PAGES UNUSED OUT OF 36945 PAGES` and `... 11756 PAGES`. On that same pack
after the run, ndfs-py gives unreserved 4986, 19381 free bits among pages 0 to 36944, and a longest free run of 11756
(the same in page order and in the bit order the loop walks). All four match. Round 29's 19371 was a pack that the run
had already written files to.

For sintranx's pack, a folder of host files, there is no bit file and no stored unreserved count, so the decision for
the owner stays as round 29 wrote it. DIRECTORY-STATISTICS still stops by name.

**The batch row of a process 1 that never ran a job.** On a private copy of the lane-2 pack,
`(SYSTEM)LOAD-MODE:BATC` was renamed (ndfs-py, the copy only), so the boot's `BATCH` starts process 1 and its
`APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1` finds no file (`Batch input error`, `No such file name` on the
error device). This is the same pair of initial commands as the test root's `SINTRANX/initial-commands.txt`. Command
file `TSB4.cmds`: LIST-BATCH-PROCESS shows `1 IDLE, NO USER LOGGED IN`, and the row is

```
    670 SYSTEM           COMMAND      0     1  
```

so it has the two blanks after OUT OF, like round 29's 670. Process 2 (672), started with a typed BATCH, never shows
them:

- TSB5/TSB6: after an `APPEND-BATCH 2` of a missing file, with the same input error, the row was still
  `    672 SYSTEM           COMMAND      0     0`;
- TSB7/TSB8: 75 s and 180 s after BATCH, the row was the same, and OUT OF stayed 0. Meanwhile process 1's OUT OF counts
  up (round 29).

The run did not show what makes the difference. Process 1 is started by the boot's initial commands, and process 2 by
a typed BATCH. Process 1's OUT OF counts and process 2's stays at 0. What OUT OF counts is also not known. It is not
minutes since BATCH, because 672 stays at 0 after 180 s. NOT VALIDATED: it may count from the boot. The batch row
still stops by name, because sintranx would have to print a number for OUT OF and the rule for it is not known. Next
step: read TERMINAL-STATUS's batch-row code in the carve, or measure process 1 started by a typed BATCH after
ABORT-BATCH on this pack.

## Round 29: DIRECTORY-STATISTICS for INST-BASY-I05, and the batch process row of TERMINAL-STATUS

Measured on lane 2 (SYSTEM). Nothing built in ndmonlib this round: both need one more step, named below.

**DIRECTORY-STATISTICS ,(SYSTEM)TEMP-FILE-37D:TEMP** (INST-BASY-I05; the call is MON 317B ExecuteCommand, which
goes through the same command door as 70B). Its monitor-call log in `~/ts28-work` shows what comes before:
`SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-37D:TEMP"`, `SET-FILE-ACCESS ...`, `LIST-DIRECTORIES-ENTERED 210337,(SYSTEM)TEMP-FILE-37D:TEMP`,
an open of that file, then DIRECTORY-STATISTICS into it; so the program reads the statistics back from the file.
Probe `tools/image/nd100-probes/DSTA.MAC` (70B):

- with no such file on the pack: CR LF, `NO SUCH FILE NAME`, CR LF, back at P+1, A D T X as loaded;
- no parameters: `DIRECTORY NAME: ` and `OUTPUT FILE: ` asked (both answered with RETURN), then CR LF, CR LF and

```
DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE
      (MAIN AND DEFAULT DIRECTORY)
      4986 PAGES UNRESERVED AND 19371 PAGES UNUSED OUT OF 36945 PAGES
      MAXIMUM UNUSED CONTIGUOUS AREA ON DIRECTORY 11756 PAGES
```

36945 is 110121B, the capacity in DISC-75MB-1's name entry (245B, MB9B). The other three numbers are not the plain
sums: on the run's own pack (`ndtool -u`) 36945 minus the users' reserved pages is 4993 (SINTRAN 4986) and minus
their used pages 19427 (SINTRAN 19371); ndfs-py's page map gives 20824 free of 38400. How SINTRAN counts them was not
read (the command's body in the L07 carve is the next step). For sintranx's pack, a folder of host files, "pages
unused" and "maximum unused contiguous area" have no source: what sintranx answers there is a decision for the owner,
as the pack's name was (BUGS M153). Until then DIRECTORY-STATISTICS stops by name.

**The batch process row** (TERMINAL-STATUS, INSTALL-FH-C01). Command files `tools/image/lane2-commands/TSB1.cmds`,
`TSB2.cmds`, `TSB3.cmds`. The pack's boot runs batch process 1 (670) with `(SYSTEM)LOAD-MODE:BATC` (XMSG, the
servers, two HOLDs, then `(SYSTEM)ND-500-MON-J`), so round 28's `HOLD` / `(SYSTEM)ND-500-MON-J` was that job still
running. Once the job has ended, LIST-BATCH-PROCESS shows `1 IDLE, NO USER LOGGED IN` and the row is

```
    670 SYSTEM           COMMAND      0     0  
```

(two blanks after OUT OF, LAST COMMAND empty). OUT OF counts the process's minutes: 0, 1 and 4 at the log-in, 60 s
and 240 s later (TSB1). After ABORT-BATCH 1 and BATCH it went on counting (2, TSB2). A second process started with
BATCH 150 s after the log-in (TSB3) showed 0 while 670 showed 3, so the count is the process's own, and its row ended
right after OUT OF, with no blanks:

```
    672 SYSTEM           COMMAND      0     0
```

ndmonlib's batch process is one started by BATCH with no job ever run (mon_batch_start); on lane 2 that is 672's
state, but sintranx's process is number 1 (670), and lane 2's 670 has always run the boot job. Whether the row of a
process 1 that never ran a job also ends after OUT OF is not separated by these runs (a pack whose boot starts no batch
would show it). So the batch row still stops by name.

## Round 28: 70B RELEASE-DIRECTORY with no name, 70B TERMINAL-STATUS with another terminal, 245B index 23B

Three stops of round 26's top 10, each measured on lane 2 (SYSTEM), then built test-first in ndmonlib (section 13 of
the C standard checked: clang-format clean, ASCII only, Doxygen on the new function; ctest Debug and Release
57 of 57 except `sessions`, which fails on another session's new 44B tests (UE44) that were not committed yet).

**RELEASE-DIRECTORY through 70B with no name** (UE-INST-C07 gives `RELEASE-DIRECTORY ` with a blank). Lane B's
installer runs never reach it (lane B, 2026-12-21: they stop earlier, at 44B and at DEFINE-TERMINATION-HANDLING).
Probe `tools/image/nd100-probes/RLDN.MAC` (the form of MPAZ): with the blank and without, SINTRAN asks
`DIRECTORY NAME: ` at the terminal and waits (ESCAPE gave `USER BREAK AT 2176B`); an empty answer printed CR LF,
`FILES OPEN ON THIS DIRECTORY`, CR LF; the answer `ND-10624A` CR LF, `DIRECTORY NOT ENTERED`, CR LF; each back at P+1
with A D T X as loaded. The same as at the @ prompt. Built: ndmonlib de12b39 (the 70B door asks, as OPERATOR and
HOLD do already).

**TERMINAL-STATUS through 70B with another terminal** (INSTALL-FH-C01 gives `TERM-STAT,,,,`). Probe
`tools/image/nd100-probes/TSTA.MAC`; run once alone and once with `tools/image/lane2-commands/TST2.cmds` (SET-AVAILABLE,
SYSTEM logged in at terminal 39 over telnet, WHO-IS-ON typed there, then the probe on terminal 1):

```
 LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND
      1 SYSTEM           COMMAND      0     0  TERM-STAT,,,,
     39 SYSTEM           COMMAND      0     0  WHO-IS-ON
    670 SYSTEM           COMMAND      0     0
```

Alone (no SET-AVAILABLE, right after the boot) row 670 read `HOLD` and `(SYSTEM)ND-500-MON-J` instead. `TERMINAL-STATUS`
with no parameters asked `TERMINAL NUMBER: ` and then `INTERVAL(SEC.): `; after those two answered with RETURN the own
row's LAST COMMAND was empty. Built: ndmonlib 14ce3eb - another terminal at @ gets its row (mode COMMAND, the line it
typed last, kept now at the @ prompt too), in the order of the terminal numbers. Still stopped by name: another
terminal running a program, one whose last line answered a question, and a running batch process (what decides
670's mode and line was not read).

**245B GetNameEntry name index 23B** (INST-BASY-I05). Probe `tools/image/nd100-probes/MB9E.MAC` (22B, 23B, 24B): 23B
gave the skip return with 14 words of 0, as 22B; 24B P+1 with A 174B. Built: ndmonlib 4e01993.

**The three rows again** (`~/ts28-work`, the same runner, port 5897, a copy of the owner's root of 2026-12-21). The
build: `~/m2-sx28`, sintranx ae8ffc0 Release with ndmonlib `~/repos/ndmonlib` at 4e01993 (SX_NDMONLIB_DIR; the
pinned ndmonlib of sintranx is 6ea5606, the pin move belongs to the core lane), nd100x e0f83d5:

| Row | Round 27 | Now |
|---|---|---|
| UE-INST-C07 | a part not built (RELEASE-DIRECTORY with no name) | starts: its banner, then `The correct directory is not entered.` |
| INST-BASY-I05 | a part not built (245B index 23B) | a part not built, later: 70B `DIRECTORY-STATISTICS ,(SYSTEM)TEMP-FILE-37D:TEMP` |
| INSTALL-FH-C01 | a part not built (another terminal in the list) | a part not built: a batch process is running in sintranx, and its row was not measured |

**PICDISP-07/08/09 (stop 2 of round 26).** On the real c3 disc (`WD0-M.IMG` of the c3 machine, read only with
ndfs-py) TAG-NAMES-07/08/09:TAGN are in user RT's directory, as in the test root, and PICD07 is "a 2-bank RT-program"
loaded by `(RT)LOAD-PICDISP-07:MODE` (RT-LOADER, `(OTS-CRS-BRF-1)HELP-PICD07`). Started from a terminal as
OTS-CRS-SOURC-1, a name with no user is looked up in that user's directory and then SYSTEM's. That reasoning alone
was not enough to mark the stop correct; round 31 ran it on lane 2 (`PIC7.cmds`): real SINTRAN prints the same
`PICD07:  Open error of TAG-NAMES-07:TAGN` and `NO SUCH FILE NAME`, so for PICDISP-07 the stop is what SINTRAN does
(measured). PICDISP-08 and -09 were not run.

**Counts after this round** (round 27's, with UE-INST-C07 moved; the build above, not yet the pinned one):

| Phase | rows | starts (round 27 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 24 / 24 | 1 / 1 | 10 / 10 | 2 / 2 | 14 / 14 |
| 2 compilers | 16 | 9 / 9 | 0 / 0 | 3 / 3 | 0 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 60 / 61 | 20 / 20 | 49 / 49 | 7 / 6 | 2 / 2 |

## Round 27: round 26's stops 1, 2 and 4 sorted; UTILITY's user entry

Each program of round 26's stops 1, 2 and 4 is put in one of three: real SINTRAN does the same on lane 2 (correct),
a file the test root lacks, or a sintranx gap. Earlier lane-2 results are used where they exist; one program had none
and was run on lane 2 now.

| Stop (round 26) | Programs | Same as lane 2 | File the test root lacks | sintranx gap |
|---|---|---|---|---|
| 1 `ERROR 24` / `PRIVILEGED INSTRUCTION` | 12 | 12 | 0 | 0 |
| 2 `NO SUCH FILE NAME` (PICDISP) | 11 | 0 | 11 | 0 |
| 4 `ERROR 00` / `ILLEGAL MONITOR CALL` | 5 | 5 | 0 | 0 |

**Stop 1.** 11 stop at the same address as on lane 2, each an I/O instruction a background program may not run:
ACCOUN-SERV-PROG 67402, DS-BDSEG-D04 17505, DS-DDSEG-D04 72235 (this page, round 13 table), COS-TADADM 110211,
FILE-MAN-EN-C00 1404, COP-VERIFY-H00 11512, FLOPP-TO-WIN-E00 60037, FLOPPY-MON-H01 3, WINCH-TO-FLO-E00 54214,
MCOPY-HP-1650G 5725, FLOPPY-FU-1986F 5073 (`mon36-lane2-2026-12-14.md` section 1, `lane-b-round5-2026-12-14.md`);
round 26 gives the same addresses. F32-MAC-1628C gives the same error on lane 2 at another address (lane 2 145622,
sintranx 145316): its file starts it at 0 while its words are at 145000B on, so it runs memory it never loaded
(`mon36-lane2-2026-12-14.md`, `lane-c-round10-2026-12-14.md`, `dmac-f32-error24-lane2-2026-12-17.md`). Counted as the
same as lane 2; why the address differs is not known (the words below 145000B on lane 2 were not read).

**Stop 2.** All 11 print `PICDnn:  Open error of TAG-NAMES-nn:TAGN`, `NO SUCH FILE NAME`. TAG-NAMES-01, -02, -03, -05,
-06, -11, -12 and -22 are on no disc image found (`monb9-2026-12-14.md`). TAG-NAMES-07, -08 and -09 are in the test
root, but only in the folder of user RT (`RT/TAG-NAMES-07.TAGN` etc.); the rows run as OTS-CRS-SOURC-1, and a name
is looked up in the user's own folder and then SYSTEM's, so the open cannot find them. With the files where the
program can reach them, PICDISP-07/08/09 got past the open in earlier rounds (round 22). All 11: the test root.

**Stop 4.** COS-FSART-E02 (`lane-b-round5-2026-12-14.md`) and XMSG-XROUT-L03 (`lane-c-round4-2026-12-14.md`,
`lane-c-round6-2026-12-14.md`): `ILLEGAL MONITOR CALL`, `142` at the same address on lane 2. TCPP-D02 (`monb8-2026-12-14.md`):
the same on the user's own terminal (125). UE-PSERVER-C03 (`mon35-lane2-2026-12-14.md` section 4): the same (105) with
the same users. COS-COSP-VSX-E02 had only its 142B call measured with its registers (`142b-lane2-2026-12-17.md`), so it
was run on lane 2 now (`tools/image/lane2-commands/CSP1.cmds`, the root's `UTILITY/COS-COSP-VSX-E02.BPUN` put as
LANE2's, LOAD-BINARY, HELP, ESCAPE): `ERROR 00 AT  10261; ILLEGAL MONITOR CALL`, `142`, `@`, the same as sintranx
(the error report went to the console, terminal 1).

So none of the 28 programs is a sintranx gap.

**UTILITY's user entry (stop 9 of round 26, question 9).** On lane 2 (`tools/image/lane2-commands/UENT.cmds`,
`ND_WORK_USER=UTILITY`, a user the pack has already) UTILITY logs in with an empty password and WHO-IS-ON shows
`1  UTILITY`. So the six keys 44B needs were put into the owner's `~/sintranx-test/root/USERS.JSON` for UTILITY only,
with the lane-2 pack's values (ndmonlib `tools/users_json_from_pack.py`, print only, read on the pack): enter count 0,
date created 3251425930, last entered 2602604700, pages reserved 1002, pages used 184, default file access 1271.
Backup: `~/sintranx-test/root-USERS.JSON.20261221-r27.bak`; the diff is those six lines only. ERFAR-S and TO-B06 run
again with the same runner on a copy of the changed root (`~/ts27-work`, `m2-sxpin` f6593c1, port 5897): both now
count "starts" and print what lane 2 printed for them in round 13 (ERFAR-S `UNSUCCESSFUL CONNECT:` / `Unknown remote
system name X6XX`; TO-B06 `SPECIFY DESIRED SCRIPT PLEASE:`, then for HELP `NAME NOT FOUND, AVAILABLE NAMES ARE:` and
the names).

**Counts after this round** (round 26 with ERFAR-S and TO-B06 moved; nothing else run again):

| Phase | rows | starts (round 26 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 24 / 24 | 1 / 1 | 10 / 10 | 2 / 2 | 14 / 14 |
| 2 compilers | 16 | 9 / 9 | 0 / 0 | 3 / 3 | 0 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 58 / 60 | 20 / 20 | 49 / 49 | 9 / 7 | 2 / 2 |

## Round 26

Build `~/m2-sxpin`, sintranx f6593c1 (ndmonlib 67c709f, nd100x 4295c33, nd500x 23d33a5), Release, built 2026-12-20
23:23 from the sintranx checkout's submodules while they were at those commits (their reflogs: moved there at 23:22,
moved on by another session at 00:10). The same 253 rows, runner and counting rule as round 25 (round 15's scripts,
copied to `~/ts26-work/scripts`), ports 5897 and 5898 (checked free, pgrep showed no sintranx). Root: a copy of the
owner's root taken 2026-12-20 23:48 (1161 files, 110 566 745 bytes); backup `~/sintranx-test/root-backup-20261220-r26.tar`.
Run 23:48 to 00:28. Results `~/ts26-work/res-r26-1.json`, `res-r26-2.json`; counts and ranking by
`scripts/sum26.py`. Round 25's result files were deleted before this round, so it is compared by its counts only
(phases 1-4 as round 22's table, phase 5 from the round 25 section); which rows moved is NOT VALIDATED row by row.

| Phase | rows | starts (round 25 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 24 | 1 / 1 | 10 / 10 | 0 / 2 | 14 / 14 |
| 2 compilers | 16 | 8 / 9 | 0 / 0 | 3 / 3 | 1 / 0 | 4 / 4 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| 5 the rest | 138 | 53 / 58 | 22 / 20 | 52 / 49 | 8 / 9 | 3 / 2 |
| all | 253 | 111 / 115 | 23 / 21 | 87 / 84 | 9 / 11 | 23 / 22 |

The two new phase-1 stops are FTPRT-D02 and PO-PWRFAIL-D02, both at the 65B ErrorMessage stop below (the 65B
Runtime System report came with ndmonlib 67c709f). No fix was made in this round.

**The stops, ranked by programs blocked (round 26).** "Prints nothing" rows have no stop text and are not in it.

| # | What stops | Programs | Rows |
|---|---|---|---|
| 1 | `ERROR 24 AT ...` / `PRIVILEGED INSTRUCTION` | 12 | ACCOUN-SERV-PROG, COP-VERIFY-H00, COS-TADADM, DS-BDSEG-D04, DS-DDSEG-D04, F32-MAC-1628C, FILE-MAN-EN-C00, FLOPP-TO-WIN-E00, FLOPPY-FU-1986F, FLOPPY-MON-H01, MCOPY-HP-1650G, WINCH-TO-FLO-E00 |
| 2 | `NO SUCH FILE NAME` (PICDISP's own files) | 11 | PICDISP-01, -02, -03, -05, -06, -07, -08, -09, -11, -12, -22 |
| 3 | `ErrorMessage (65B) on terminal n: the error device's report goes to terminal 1, not measured from another terminal` | 6 | ACC-S-32-203900A, ACC-S-48-203899B, FTPRT-D02, PO-PWRFAIL-D02, UE-FUNC-NO-B01, UE-PMAN-NO-B00 |
| 4 | `ERROR 00 AT ...` / `ILLEGAL MONITOR CALL` | 5 | COS-COSP-VSX-E02, COS-FSART-E02, TCPP-D02, UE-PSERVER-C03, XMSG-XROUT-L03 |
| 5 | `SINTRAN file-error when calling file!` | 3 | IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02 |
| 6 | `Error when opening the data base file` | 3 | MELD-LINKER, NORA-FRANZ-LINK, NORA-LINKER |
| 7 | `FREE SEGMENT NOT FOUND` | 2 | BM-FILERE-B02, TEST-REAL |
| 8 | `ERROR 14 AT ...` / `OUTSIDE SEGMENT BOUNDS` | 2 | DEBUGGER-F01, DEBUGGER |
| 9 | `GetUserEntry (44B): the entry of UTILITY cannot be given: USERS.JSON: ndfs.enter_count of user UTILITY is not there` | 2 | ERFAR-S, TO-B06 |
| 10 | one program each: 70B TERMINAL-STATUS with another terminal in the list (INSTALL-FH-C01); 70B RELEASE-DIRECTORY without one directory name (UE-INST-C07); 245B name index 23B not measured (INST-BASY-I05); `ERROR 24` / `ILLEGAL INSTRUCTION` (DMAC-1915E); PICASSO and data-base file opens (IDB-SIMULATOR, DATABASE-GENERAT) | 1 each | |

## Round 25

Build `build-20261218-r25` (ndmonlib 3382175), the same 253 rows, runner and counting rule, ports 5897 and 5898, a
fresh copy of the owner's root taken 2026-12-18 14:20:46, folder `~/ts25-work`; no row shows a disk error. Against
round 24 three rows changed, all in phase 5 from "a part not built" to "starts" (phase 5 now 53 / 22 / 52 / 8 / 3;
phases 1-4 as before): NFS-PLACE-FS-A00, NFS-PLACE-PC-A00 and NFS-PLACE-PM-A00 get past 60B and end at the @ prompt
after `BAKnn:` and `NO SUCH USER NAME IN MAIN DIRECTORY`. Watched and unchanged: XMSG-FIDO-L03 prints nothing and is
back at @; IDB-XREF still stops at the 200B XROUT letter whose length field says more (XRMTL), as the build note
said; DS-BACKUP-SW-D04 still prints `041102B: Unknown name (of server or system)`. The ranking is regenerated from this
round (its ndmonlib status column read at 5ca2fd2).

**Log-in and question 27 (r25, port 5899, a copy of the same root):** the log-in as SYSTEM now stops one step later,
at `N500M (60B) function 23B from an ND-100 program: not measured` (round 24: `MON 60B from an ND-100 program is not
built`), at the same P=036727, in the root's log-in programs (SYSTEM CONFIGURATION A00). DSDS and DSBS from
DS-LOAD-SW-D04 were there after a restart with the same INITIAL lines and ACTUAL 0B, as in round 24.

## Round 24

Build `build-20261218-r24` (ndmonlib f923689, nd100x 21f37ef, nd500x 944989a; ndmonlib 6bd8152 and 5e13f65 not
in it), the same 253 rows, runner and counting rule, ports 5897 and 5898, a fresh copy of the owner's root taken
2026-12-18 13:00:01 (1155 files, 110 548 869 bytes, no `link`), run 13:00 to 13:40 with 37 GB free, folder
`~/ts24-work`; no row shows a disk error. The counts are the same as round 22 in every phase and column (table
below), and no row changed its result. Two stop texts differ: UE-PSERVER-C03 by its clock time only, and PICDISP-02,
whose screen bytes between `+` and the open error changed (`+)7` in round 22, `+` and a new line now; which part of
the build changed them was not looked into, NOT VALIDATED). The ranking is regenerated from this round; its ndmonlib
status column was read from `~/repos/ndmonlib` at 7da4086.

**Question 27 in sintranx (r24):** on a copy of the same root, as SYSTEM, port 5899. First start: LIST-RT-DESCRIPTION
DSDS gave ILLEGAL PARAMETER; `MODE (NOTIS)DS-LOAD-SW-D04:MODE,,,` ran to its end; then DSDS INITIAL `210B 211B 2B 1B
1 40B` and DSBS `212B 213B 2B 1B 1 35B`, ACTUAL with their priorities; the root then held `SINTRANX/RT-LOADER.json`
and `SINTRANX/RT-LOADER/210.WORDS` to `213.WORDS`. Second start of sintranx on that root: DSDS and DSBS there with
the same INITIAL lines, ACTUAL `0B 0B 0B 0B 0 0B`, CPU 0, registers 0, as lane 2 showed for REGSA after a new start
([rt-loader-files-2026-12-18.md](rt-loader-files-2026-12-18.md), RTP4). In both starts the log-in stopped at
`MON 60B from an ND-100 program is not built` in the root's log-in programs (SYSTEM CONFIGURATION A00), as before.

## Round 23 (only the rows that read terminal input through 1B)

Build `build-20261218-r23` (round 22's build plus the nd100x parity fix 334a42f), the same runner on port 5897,
a fresh copy of the owner's root taken 2026-12-18 05:08:52 (1155 files, 110 548 869 bytes, no `link`), folder
`~/ts23-work`. Rows: those whose round-22 monitor-call log has a 1B InByte call with T = 1 (the own terminal): 24
names, 25 rows (GPM-2365B as :BPUN and :PROG): ADA-INST-DD-A00, BACKGAMMON, BACKUP-H06, BACKUP-SYS-I05,
BACKUP-SYSTEM-B:BPUN, BG-PR0-EN-C04, CASTLE, CC-COM-100, DMAC-1915E, DS-BACKUP-SW-D04, F32-EXTR-2232B:BPUN, FONTLOAD,
GPM-2365B:BPUN, GPM-2365B, GREP, INSTALL-ADA-A00, INSTALL-FH-C01, KERMIT, LOOK-FILE-2244E:BPUN, P-BACKUP-25I,
PICASSO-LINKER, TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C, TRON-48-NO, XKATTEJAKT.

Compared with round 22 row by row (result, and the screen text after the start, HELP and ESCAPE): 24 rows are
byte for byte the same. BACKGAMMON's result is the same; its start text differs only in the dice it throws
("Ditt kast er  5  og  4" in round 22, "3  og  6" in round 23). No row changed. Results `~/ts23-work/res-r23.json`.

## Counts (round 22)

The same 253 rows, runner and counting rule as round 21 (scripts in `~/ts22-work/scripts`). **Round 21**: sintranx
8890e9d. **Now**: sintranx 0271812 (ndmonlib c798ba8, nd100x f2f5e04, nd500x 9c9e3b0), build `build-20261218-r22`,
ports 5897 and 5898 (checked free). Root: a copy of the owner's root taken 2026-12-18 03:41:49 (1155 files,
110 548 869 bytes, no `link` in XMSG.json). A first run (03:45 to 04:24) ran while the WSL disk was full: six rows
answered "program name: not done: cannot write ... .xat", so its results were deleted and the round was run again on
the same root copy, 04:26 to 05:05, with 37 GB free; no row of the second run shows that text. Results
`~/ts22-work/res-r22-1.json`, `res-r22-2.json`; `stops-r22.tsv`; 234 logs in `mon-logs/`, ranked in
[mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md). The round-21 folder was deleted for disk space
before this comparison, so round 21 is taken from its counts below and its rows in the committed ranking page.

| Phase | rows | starts (round 21 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 | 0 |
| 2 compilers | 16 | 8 / 8 | 0 / 0 | 3 / 3 | 1 / 1 | 4 / 4 | 0 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 | 0 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 50 / 50 | 19 / 22 | 52 / 52 | 14 / 11 | 3 / 3 | 3 |

Three rows changed, all from "a part not built" to "stops on a file": PICDISP-07, -08 and -09 (ndmonlib 29a0b7b 122B,
994379a 201B). Each now prints `--- HDLC device reserved by another user. / --- Waiting for device to be released /
--- HDLC released, continue / HDLC device clear error: - / Error when dr.resp. to dev. clear: -`. Their 201B calls,
now logged: receive (1) on 1363B with USize 6 and MSize 0, then send (0) on 1363B with USize 6 and MSize 6, each
answered A 177776B. Probe MPEL measured receive with USize 0 and send with USize 2, MSize 40B; that the sizes do not
change the answer is NOT VALIDATED, and what lane 2 prints for these three rows was not run. INSTALL-UNIQ is still
"a part not built", now at the disc's device name (`LIST-DIRECTORIES-ENTERED through 70B: no device name is known
for the directory`, BUGS M153), as expected. The ranking's ndmonlib status column was read from `~/repos/ndmonlib`
at c798ba8.

## Counts (round 21)

The same 253 rows, runner and counting rule as round 20 (scripts in `~/ts21-work/scripts`). **Round 20**: sintranx
bb151f3. **Now**: sintranx 8890e9d (ndmonlib 7983796, nd100x a9294fb, nd500x 0a427bd), build `build-20261218-r21`,
ports 5897 and 5898 (checked free). Root: a copy of the owner's root taken 2026-12-18 01:52:15 (1155 files,
110 548 869 bytes, no `link` in XMSG.json). Run 01:52 to 02:32. Results `~/ts21-work/res-r21-1.json`, `res-r21-2.json`;
`stops-r21.tsv`; `cmp-r21.txt`; 236 logs in `mon-logs/`, ranked in
[mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md).

| Phase | rows | starts (round 20 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 | 0 |
| 2 compilers | 16 | 8 / 8 | 0 / 0 | 3 / 3 | 1 / 1 | 4 / 4 | 0 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 | 0 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 50 / 50 | 19 / 19 | 50 / 52 | 16 / 14 | 3 / 3 | 2 |

Two rows changed, both in phase 5, from "a part not built" to "prints nothing": UE-RENAME-A01 and UEER-RENAME-D00.
They no longer stop at the 215B of the open file (ndmonlib db40a1a and 7983796 are in this build). Each now walks the
whole object list - 4048 and 4096 calls of 215B, the last ones answered error 305B - and then ends itself with MON 0
(LEAVE), printing nothing but its name before the @ prompt. Lane 2 the runner's way (2026-12-18,
`tools/image/lane2-commands.sh`, SYSTEM, both :PROG files from the round's root put on the pack, each typed at @,
then ESCAPE; `~/ts21-work/l2-uerename/session.log`): each printed its name, CR LF, CR LF and came back to @ - the
same bytes as round 21 (the name and CR LF, then CR LF and @ before the runner's HELP). How many 215B calls lane 2
made and how its walk ended cannot be seen on the console, and its pack holds other files than the round's root,
so the 4048/4096 counts are not compared. Stop texts: the same as round 20 except the date in UE-PSERVER-C03's own message, and
PICDISP-02, whose text lost "9 / " after the "+" (cause not read). INSTALL-UNIQ, PICDISP-07, -08 and -09 stop as in
round 20; their fixes (ndmonlib 52c5f9b, 29a0b7b, 994379a) are not in this build. The ranking's ndmonlib status column
was read from `~/repos/ndmonlib` at 64e6ce6.

**Rows that end themselves after an ok answer, run on lane 2 the runner's way (2026-12-18).** Each as its row's user
(SYSTEM, UTILITY, X25-NETWORK, NOTIS; GAMES, X25-NETWORK and NOTIS added to a private copy of the pack), its file from
the round's root put on the pack, then the program name, HELP and ESCAPE as the runner types them (`~/ts21-work/l2-sys`,
`l2-util`, `l2-x25`, `l2-notis`, each `transcript.txt`). Round 21's screen is quoted from `res-r21-*.json`.

| Row | Round 21 (sintranx) | Lane 2 |
|---|---|---|
| X25-CLEAR-C00 (X25-NETWORK) | name, CR LF, CR LF, @ | the same |
| STAR-TREK (SYSTEM) | name, CR LF, CR LF, @ (50B of `DDB999`, default type VTM: error 56B) | the same, with GAMES' DDB999-G02:VTM put on the pack: SYSTEM's program does not find GAMES' file there either |
| XBU0001R (UTILITY) | name only | `XBU0001R, Text=Rutinfel, status=21` |
| NFS-FSTAD-A00 (SYSTEM) | name only | `Return status from TAD-LOGIN module: / Terminal access not running or unknown port name` |
| TCCOM (SYSTEM) | name only, then USER BREAK at the ESCAPE | `Reading from socket 0 / SLrecv data error = 47403[TCCOM]: ...` repeated |
| XMSG-FIDO-L03 (UTILITY) | name only | `XMFIDO: Set_Privileged, position: 2, error # 16920 / XMFIDO: ABORTS, cannot initialize.` (XMSG: question 25) |
| DS-DSSEG-D04:BPUN (NOTIS) | name, then USER BREAK at the ESCAPE (sintranx ran the :BPUN) | `"DS-DSSEG-D04"` / `NO SUCH FILE NAME`: typing the name did not run the :BPUN |

XBU0001R, NFS-FSTAD-A00 and TCCOM write all their text with 2B OutByte to device 2 (the error device: 88 and 23 307
calls with T 2B in their round-21 logs; XBU0001R's bytes decode to exactly the lane-2 line). sintranx sends device 2 to
its console, which the runner does not read; on lane 2 the run's terminal IS the console (terminal 1), so these lane-2
runs cannot tell where SINTRAN sends device 2 for a program started on another terminal. Measured from the second
(telnet) terminal (`~/ts21-work/l2-xbu-t2`; terminal 39 answers SYSTEM UNAVAILABLE to ESCAPE after a boot until
SYSTEM types SET-AVAILABLE on terminal 1, `log-in-out-2026-12-02.md`): UTILITY on terminal 39 ran XBU0001R; terminal
39 got `XBU0001R`, CR LF, CR LF, `@` (term2.log) and the console (terminal 1) got CR LF, `XBU0001R, Text=Rutinfel,
status=21`, CR LF, CR LF (session.log). So device 2 goes to the console, as sintranx does, and the program's own
terminal shows only its name - the same bytes as round 21. Not a defect; nothing changed. The runner does not read the
console, so for these rows "prints nothing" means "nothing on the program's own terminal". DS-DSSEG-D04: SINTRAN
did not run a :BPUN by its bare name on lane 2, sintranx did - differs on purpose (owner decision of 2026-12-09:
sintranx `src/core/core.c`, `mon_file_set_program_bpun(1)` and its comment; `bare-name-dom-2026-12-09.md`), not a
defect.

## Counts (round 20)

The same 253 rows, runner and counting rule as round 19 (scripts in `~/ts20-work/scripts`). **Round 19**: sintranx
f5312a5. **Now**: sintranx bb151f3 (ndmonlib 3b824bc, nd100x 66f0dad, nd500x c477e4f), build `build-20261217-r20`,
ports 5897 and 5898 (checked free). Root: a copy of the owner's root taken 2026-12-18 00:40:36 (1155 files,
110 548 869 bytes, no `link` in XMSG.json). Run 00:40 to 01:20. Results `~/ts20-work/res-r20-1.json`,
`res-r20-2.json`; `stops-r20.tsv`; `cmp-r20.txt`; 236 logs in `mon-logs/`, ranked in
[mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md).

| Phase | rows | starts (round 19 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 | 0 |
| 2 compilers | 16 | 8 / 8 | 0 / 0 | 3 / 3 | 1 / 1 | 4 / 4 | 0 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 | 0 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 50 / 50 | 19 / 19 | 50 / 50 | 16 / 16 | 3 / 3 | 0 |

No row changed its result. One row changed its stop text: INSTALL-UNIQ (phase 5, still "a part not built"). It
gets past CREATE-USER DIALOG-SYS (ndmonlib 3b824bc, probe MPEF) and now stops at its next 317B line,
`LIST-DIRECTORIES-ENTERED,,,,`: "LIST-DIRECTORIES-ENTERED through 70B with other than a directory name and an output
file: not measured". UE-RENAME-A01 and UEER-RENAME-D00 still stop at the 215B of an open file. Their fixes are in
ndmonlib db40a1a and 7983796, which this build does not carry. The ranking's ndmonlib status column was read from
`~/repos/ndmonlib` at 7983796.

## Counts (round 19)

The same 253 rows, runner and counting rule as round 18 (scripts in `~/ts19-work/scripts`). **Round 18**: sintranx
97ca5ca. **Now**: sintranx f5312a5 (ndmonlib f13ecc3, nd100x f25b926), build `build-20261217-core7`, ports 5897 and
5898 (checked free). Root: a copy of the owner's root taken 2026-12-17 22:38:36 (1155 files, 110 548 869 bytes, no
`link` in XMSG.json). A first run was cut off at 22:54:53 by a restart of the whole WSL system (not caused by the run;
cause not known); its results were deleted and the run started again on the same root copy, 22:55 to 23:34. Results
`~/ts19-work/res-r19-1.json`, `res-r19-2.json`; `stops-r19.tsv`; `cmp-r19.txt`; 236 logs in `mon-logs/`, ranked in
[mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md).

| Phase | rows | starts (round 18 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 | 0 |
| 2 compilers | 16 | 8 / 8 | 0 / 0 | 3 / 3 | 1 / 1 | 4 / 4 | 0 |
| 3 NOTIS | 44 | 20 / 20 | 0 / 0 | 22 / 22 | 0 / 0 | 2 / 2 | 0 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 50 / 50 | 19 / 19 | 50 / 50 | 16 / 16 | 3 / 3 | 0 |

No row changed its result or its stop text (`compare.py` lists none).

## Counts (round 18)

The same 253 rows, runner and counting rule as round 17 (scripts in `~/ts18-work/scripts`). **Round 17**: sintranx
3a02f49. **Now**: sintranx 97ca5ca (ndmonlib a7af8b8, nd100x 8381b5b), Release build `build-20261217-r18`, ports 5897
and 5898 (checked free). Root: a copy of the owner's root taken 2026-12-17 20:29:36 (1155 files, 110 548 869 bytes, no
`link` in XMSG.json). It already holds the NOTIS and OR segments and SINTRAN:DATA that MON lane 2 installed. Run 20:29
to 21:09. Results `~/ts18-work/res-r18-1.json`, `res-r18-2.json`; `stops-r18.tsv`; `cmp-r18.txt`; logs `mon-logs/`,
ranked in [mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md).

| Phase | rows | starts (round 17 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 | 0 |
| 2 compilers | 16 | 8 / 8 | 0 / 0 | 3 / 3 | 1 / 1 | 4 / 4 | 0 |
| 3 NOTIS | 44 | 13 / 20 | 0 / 0 | 23 / 22 | 0 / 0 | 8 / 2 | 7 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 45 / 50 | 20 / 19 | 52 / 50 | 17 / 16 | 4 / 3 | 5 |

Rows whose result changed. All 12 now count as "starts". Under the counting rule, "starts" means only that the
program printed text of its own, so several of them print an error of the program itself:
- Phase 3, from SINTRAN error:
  - BG-PR0-EN-C04 now draws its screen and returns to @.
  - BG-UI0-EN-C04 asks for a terminal type.
  - DS-BACKUP-SW-D04: `041102B: Unknown name (of server or system)`.
  - NOTIS-DS-SW-D04: `Error occured when trying to communicate with UE server: 16962`.
  - WP-MAIN-N09: `You must log in via USER-ENVIRONMENT`.
  - WP-PRINT-N09: `SPRINT not started.`
- Phase 3, from prints nothing: IR-MAIN-SW-G03 asks for a terminal type.
- Phase 5:
  - DRAW0-B04 (was SINTRAN error) asks for a terminal type.
  - NCALC-S1-SW-D03 and OR-MAIN-EN-C00 (were prints nothing) ask for a terminal type.
  - MULTI-FUNCTION (was stops on a file) prints the SINTRAN installation data.
  - SSY-SERVER-A05 (was a part not built, 274B): `SPRINT server error: 56 (octal)`.

Same result, new stop text: INSTALL-FH-C01 (70B TERMINAL-STATUS, the reason now says "with another logged-in"
terminal).

## Counts (round 17)

The same 253 rows, runner (round 15's `runner.py`, kept in `~/ts17-work/scripts`) and counting rule. **Round 16**: sintranx
5f24513. **Now**: sintranx 3a02f49 (ndmonlib 5bcd199, nd100x cc735ad), Release build `build-20261217-r17`, two sintranx at
a time (ports 5897 and 5898, checked free), each group of 15 rows on its own copy of `~/ts17-work/root-src`. That is a
copy of the owner's root taken 2026-12-17 17:42:18 (1097 files, 103 091 102 bytes, no `link` in XMSG.json), before
anything MON lane 2 may install during the run. Run 17:42 to 18:22. Results `~/ts17-work/res-r17-1.json`,
`res-r17-2.json`; stop texts `stops-r17.tsv`; comparison `cmp-r17.txt`; monitor-call logs `mon-logs/` (236 written
in the run), ranked in [mon-usage-ranking-2026-12-17.md](mon-usage-ranking-2026-12-17.md).

| Phase | rows | starts (round 16 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 0 / 0 | 14 / 14 | 0 |
| 2 compilers | 16 | 7 / 8 | 0 / 0 | 3 / 3 | 2 / 1 | 4 / 4 | 1 |
| 3 NOTIS | 44 | 13 / 13 | 0 / 0 | 23 / 23 | 0 / 0 | 8 / 8 | 0 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 44 / 45 | 20 / 20 | 53 / 52 | 17 / 17 | 4 / 4 | 4 |

Rows whose result changed:
- ADA-INST-DD-A00 (2): a part not built (70B MODE) -> starts (`Initialising.....`).
- UE-MENU-C00 (5): a part not built (70B UE-RUN) -> starts (`"UE-RUN" AMBIGUOUS FILE NAME`, then @).
- UE-RENAME-A01, UEER-RENAME-D00 (5): prints nothing -> a part not built: 215B GetObjectEntry of a file that is open, not measured.
- VISI-SERVER-A05 (5): a part not built (200B XROUT XSCRS) -> prints nothing.

Same result, new stop text: INST-BASY-I05 (245B now "name index 0B: the device entry of the disc is not decided"),
INSTALL-FH-C01 (70B TERMINAL-STATUS with another logged-in terminal), INSTALL-UNIQ (70B CREATE-USER, was
DELETE-USERS-FILES), PICDISP-07 (201B not built, was 122B), SSY-SERVER-A05 (274B GetFileIndexes, was 200B XFGST),
UE-INST-C07 (70B LIST-DIRECTORIES-ENTERED, a later case).

## Counts (round 16)

The same 253 rows, runner and counting rule. **Round 15**: sintranx 8efa9e9, run before NORA-07/08/09:NORA were in
the root. **Now**: sintranx 5f24513 (ndmonlib 45a855d, nd100x 8be200e), a fresh clone, Release build
`build-20261214-r16`, on a copy of the owner's root with the NORA files. **Changed** counts the rows whose result is not
the same as in round 15.

| Phase | rows | starts (round 15 / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error | changed |
|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 | 1 / 1 | 10 / 10 | 1 / 0 | 13 / 14 | 1 |
| 2 compilers | 16 | 7 / 7 | 0 / 0 | 3 / 3 | 2 / 2 | 4 / 4 | 0 |
| 3 NOTIS | 44 | 12 / 13 | 0 / 0 | 23 / 23 | 1 / 0 | 8 / 8 | 1 |
| 4 games | 4 | 4 / 4 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 |
| 5 the rest | 138 | 44 / 44 | 23 / 20 | 53 / 53 | 14 / 17 | 4 / 4 | 4 |

The six changed rows are the ones that round 15 already reported on 5f24513 and after the NORA files were added.
- COS-COSP-VSX-E02 gets past XFPRV and then stops with ERROR 00 ILLEGAL MONITOR CALL 142.
- ID-TSSERVER-B03 gets past XFGST, prints NO ROUTINEERROR HANDLER, ERRETURN=000123B, and returns to @.
- SSY-SERVER-A05 stops at a new place: XFGST answers 0.
- PICDISP-07/08/09 reach 122B.

No other row changed. Details: Round 16 below.

## Counts (round 15)

The same 253 rows with the same runner and counting rule (round 14 below). **Round 14**: sintranx db05bfc.
**a1dcff7**: the XMSG lane's pin move. **New**: sintranx 8efa9e9 (lane B's move, ndmonlib 9135d1f). The owner's build
at the end of this round is 5f24513, on which only 11 rows were run (Round 15 below). Phases 2 to 4 did not change; details in Round 15 below.

| Phase | rows | starts (round 14 / a1dcff7 / new) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 26 / 26 / 26 | 1 / 1 / 1 | 9 / 9 / 10 | 2 / 2 / 1 | 13 / 13 / 13 |
| 2 compilers | 16 | 7 / 7 / 7 | 0 / 0 / 0 | 3 / 3 / 3 | 2 / 2 / 2 | 4 / 4 / 4 |
| 3 NOTIS | 44 | 12 / 12 / 12 | 0 / 0 / 0 | 23 / 23 / 23 | 1 / 1 / 1 | 8 / 8 / 8 |
| 4 games | 4 | 4 / 4 / 4 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| 5 the rest | 138 | 39 / 42 / 44 | 20 / 23 / 23 | 51 / 53 / 53 | 25 / 16 / 14 | 3 / 4 / 4 |

After the run, NORA-07/08/09:NORA were added to the owner's root (Round 15 below). PICDISP-07/08/09 then move
from "stops on a file" to "stops at a part not built" (phase 5 after that: stops on a file 20, a part not built 17).

## Counts (round 14)

The 253 rows of round 12 (not green in round 11, in the root), all run again on the owner's build sintranx 520a0d7
(round 14 below), with round 14's written counting rule. **Before**: round 12's new column (sintranx cccd8b7).
**Now**: sintranx 520a0d7. The counting rule changed in two places, so part of the change is the rule, not the build:
a "NO SUCH SEGMENT NAME" or "FREE SEGMENT NOT FOUND" from SINTRAN is now a SINTRAN error (round 12 counted these 9
rows "starts"), and a NO SUCH FILE NAME that comes only after HELP was typed as an answer is not a file stop.

**New**: sintranx db05bfc (the next owner's build, the same rule).

| Phase | rows | starts (before / now / new) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 24 / 26 / 26 | 1 / 1 / 1 | 8 / 8 / 9 | 7 / 3 / 2 | 11 / 13 / 13 |
| 2 compilers | 16 | 7 / 6 / 7 | 0 / 0 / 0 | 3 / 3 / 3 | 3 / 3 / 2 | 3 / 4 / 4 |
| 3 NOTIS | 44 | 18 / 12 / 12 | 0 / 0 / 0 | 23 / 23 / 23 | 1 / 1 / 1 | 2 / 8 / 8 |
| 4 games | 4 | 4 / 4 / 4 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| 5 the rest | 138 | 30 / 39 / 39 | 26 / 20 / 20 | 48 / 50 / 51 | 33 / 26 / 25 | 1 / 3 / 3 |

## Counts (round 13)

Round 13 on the same owner's build (sintranx cccd8b7), phase 5 only; no other phase changed. **Before**: round 12's
new column. **Now**: with `TAG-NAMES-07/08/09:TAGN` in SYSTEM (round 13 below). On the new build 67daf6e only the
changed rows were run again (round 13 below): NEW-SYSTEM and UE-RUN-C03 move from "a part not built" to "starts"
(phase 5 now: starts 32, a part not built 34). The other 251 rows were not run on 67daf6e.

| Phase | rows | starts (before / now) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 5 the rest | 138 | 30 / 30 | 26 / 23 | 48 / 48 | 33 / 36 | 1 / 1 |

## Counts (round 12)

The 253 rows that were not green in round 11 and are in the root (the 71 rows not in the root and the 14 whose user
the root lacks are left out). **Before**: round 11, owner's build sintranx 34c01e9. **Now**: the same build after this
round's runs one by one (the two new files, the 12 rows on a fresh log-in). **New**: sintranx cccd8b7 (owner's new build
`build-20261214-0446`), every row again. A row that ends at once without a word is counted as "prints nothing" in the
new column; round 11 counted some of those as "starts" (NCALC-S1-SW-D03, GREP, Z and others), so "prints nothing" grows
partly by the way of counting. Details: Round 12 below.

| Phase | rows | starts (before / now / new) | stops on a file | prints nothing | stops at a part not built | SINTRAN error |
|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 51 | 25 / 25 / 24 | 0 / 0 / 1 | 6 / 6 / 8 | 9 / 9 / 7 | 11 / 11 / 11 |
| 2 compilers | 16 | 9 / 9 / 7 | 0 / 0 / 0 | 2 / 2 / 3 | 1 / 1 / 3 | 4 / 4 / 3 |
| 3 NOTIS | 44 | 20 / 20 / 18 | 0 / 0 / 0 | 19 / 19 / 23 | 3 / 3 / 1 | 2 / 2 / 2 |
| 4 games | 4 | 4 / 4 / 4 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| 5 the rest | 138 | 30 / 32 / 30 | 12 / 14 / 26 | 42 / 42 / 48 | 54 / 50 / 33 | 0 / 0 / 1 |

## Questions for Ronny

**Q76 (new, 25 Dec): run the missing product installs in the test root?** 29 round-60 rows are parts of
subsystems, which real SINTRAN loops on too when they are typed alone. 23 more have no segment in the root at
all (PG-K66, OWS, OES, OEC, SSY, TLX, UE-MEUTIL, FILE-MAN-PRI and others), and COS-FA-SERV-E04's subsystem
name FA-SERVER-TAD is missing because UTILITY/COS-HENT-E04.MODE was never run. The UE segment UEMUNO is
also missing (UE-LOAD-NO:MODE on floppy S12, bug M158). Options: (a, recommended) Claude runs each product's
own install MODE file in a backed-up copy of the root, from Ronny's floppies, then reruns those rows; (b) leave
the root as it is and count these rows as "not installed". Blocks: about 25 rows and the UE Norwegian parts.
The silent lane's install list (25 Dec, from catalog/floppies.json): 10 of the 23 parts have a ready install
file on a floppy (FILE-MAN-PRI-B00, UE-MEUTIL-NO-B01, TLX-RP1-B00, OEB-FIRE2-EN-A00, the six PG-*-K66 via
DUMP-PG-K01:XCOM, though the floppy is K02); 5 have an installer program that writes its own MODE file
(OEC-EDIT, OES-NEXT, UE-MEUTIL-C03, UE-PMAN-EXT-C03, and INSTALL-TLX-B01, which is the TLX installer itself);
INST-BG-500-C02 is NOTIS-BG's installer, not a part; 7 are on no floppy (FM-SIN-NO-C00, OR-INVEDIT-C00, OWS-MAIN
and OWS-UTIL-B00, PLANC-100-B-I01, SSY-PSHA and SSY-SECO-A05).
Tried on m8 in private root copies (25 Dec): FILE-MAN-INSTALL, DUMP-RP-TLX-B00 and DUMP-FIRE-EN-A00 run to the
end and their main programs (FILE-MAN-EN-B, TLX-RP, FILE-RESTORE-A) start by name; they then stop on files the
installs could not put in place, because SYSTEM got NOT DIRECTORY ACCESS creating or deleting files in other
users' directories (whether real SINTRAN allows it is NOT VALIDATED, queued for lane 2). UE-LOAD-NO stops at
READ-PROGFILE of UE-PSERVER-B, which is on no floppy of that set. So option (a) works for the subsystem
dumping itself.
Also missing from the test root: BACKUP-SYSTEM as a reentrant subsystem (lane 2 lists BACKUP-SYSTEM-I; the test
root's SEGMENTS.JSON has 25 subsystems and not this one), so NOTIS-ID's install says "The subsystem
BACKUP-SYSTEM is not found". Being tried in a private copy first; adding it to the shared root is part of this
question.
Parked with XMSG (Ronny's XMSG freeze): NOTIS-BG Archive > Fetch sends a letter to *DSSERVER on *DSSYSTEM and
prints "RR: Unknown system" from the reply (calls #853-#876, ~/app-keep/bgc-m8); NOTIS-ID's *UEXPM lookup.
The 317B DEFINE-ESCAPE-CHARACTER stop is in at least 8 installer programs on the floppies (IN-OE, IN-OEA,
IN-OEC, IN-OEV, IN-OEP, IN-FM, IN-OEM, IN-BCKMAN); run on m8: 7 of them stop at the same place, P=116453, after the third
"Press CR to continue". One fix opens all 7. IN-BCKMAN-XX-B02 stops earlier, at once, on MON 330B TerminalStatus
for a terminal with a user ("the text after the minutes is not understood", P=117607); routed to MON lane high.

**Q78 (new, 25 Dec): replace damaged test-root files with Ronny's floppy copies?** Checked 25 Dec (application lane,
~/app-keep/sys-eof-m8): MEMTOF-2326A, INSTRUCTION-B and RTC differ from catalogue-valid floppy copies and the floppy
copies load on m8 (INSTRUCTION-B runs to its prompt); DMAC-1915G is byte-equal to the floppy and gives END OF FILE because
it has no start address (no 125001B in its lead-in); that is SINTRAN's rule, measured on lane 2 for 9 files of the same
layout (bpun-start-s98-2026-12-13.md). PLACE-BINARY + GOTO-USER 64000 runs it on m8 to ERROR 24. Lane 2 for DMAC itself:
boot 8a. Some "END OF FILE at load"
files in the test root differ from the floppy copies of the same name: MEMTOF-2326A:BPUN (2169 of 2612 bytes
differ) and INSTRUCTION-B:BPUN (44061 of 46566). The root copies look damaged; the floppy copies are a whole
BPUN text. FMAC-1920C:PROG is the same kind of case: the floppy file (SYSTEM)F32-FMAC-1920C:PROG has the
size its header asks for and runs to a terminal read, while the root copy is 1928 bytes longer, differs in 5769
bytes and runs into zeros. DB-GRAFS:BPUN is byte-for-byte the floppy file, so it is not damaged. Where the root
copies came from is not known. Options: (a, recommended) Claude puts the floppy copy
in place for each such file, after a root backup, records old and new md5 per file, and reruns those rows;
(b) leave them, the rows stay "END OF FILE at load". Blocks: 7 of the 17 rows that have floppy copies.

**Q80 (new, 25 Dec): should the sintranx terminal answer the graphics cross-hair request?** NOTIS-DRAW-B asks
the terminal for the cross-hair position (ESC SUB, the TD720 graphics board's request, per RetroTerm's TDV2200
code). The sintranx terminal never answers, so DRAW says "Sorry! The cursor position was not found" and nothing
can be drawn. Options: (a) Claude adds a cross-hair answer to the sintranx terminal, measured first against
RetroTerm and the TD720 manual (a new terminal feature, so Ronny's answer is needed); (b) leave DRAW at its
menu for now. Recommendation: (a). Blocks: drawing in NOTIS-DRAW-B.
ANSWERED by Ronny (25 Dec): the terminal comes from ndterm/ndtermx (RetroTermWeb), which already answers the
cross-hair; update the externals. Checked: the sintranx pin (1b53d5a) already holds the cross-hair code (a0e8fb5)
but sintranx never calls it; the pin is 126 commits behind. Given to the core lane: move the pin, wire the
existing call, rerun DRAW.

**Q79 (new, 25 Dec): give user NOTIS disc pages in the test root?** The root's USERS.JSON gives NOTIS 0 pages
reserved and 7236 used, so every NOTIS program that opens or creates a file gets error 73B "NO SPACE IN DEFAULT
DIRECTORIES" (TF-LIB-COMPRESS, IR-SPADOK, NOTIS-BG, ORDER, and OEB-BCKUP / SSY-SERVER in round 3). Lane 2's
NOTIS user has 6000 pages. Options: (a, recommended) Claude sets NOTIS's reserved pages above its use (for
example 20000), after a root backup, and reruns the NOTIS rows; (b) leave it, and NOTIS stays blocked on space.
Whether real SINTRAN checks the name or the space first is being measured separately.

**Q77 (new, 25 Dec): a CPU trace switch in sintranx?** sintranx cannot trace the ND-100 CPU; nd100x has the
code but sintranx never turns it on. Options: (a, recommended) add a setting that turns on nd100x's existing
instruction ring and writes it out at program end, with a test; (b) keep using nd100x's own shell for traces,
which loads some files differently (LOAD-BINARY refused, DB-GRAFS will not load). Blocks: 4 rows with no MON
calls, and any future "runs but does nothing" case.

**Q81 (new, 25 Dec): change nd100x's terminal card, which throws away every 0 byte a program writes?** The
line `if (value == 0) break;` has been in nd100x's terminal card since its first commit, with no reason given
(nd100x BUGS T2). sintranx drops 0 bytes too, copied from a lane-2 run that was in fact measuring that card.
SINTRAN's own output path does not test the byte (NDInsight 2B-OutByte/ZERO-BYTE-OUTPUT.md). Options: (a,
recommended) after boot 8b shows what the terminal really receives, pass 0 bytes through in both nd100x and
sintranx, with tests; (b) keep the drop. Blocks: BACKGAMMON's screen and any program that sends 0 as padding.

**Q82 (new, 25 Dec): start sintranx's terminal windows on the Norwegian character set?** Norwegian programs send
`[ \ ] { | }` for Æ Ø Å æ ø å; a Norwegian TDV 2200 draws them so when its set-up picks the Norwegian set (TDV
2200/9 User's Guide). The terminal library already has the Norwegian set but sintranx never selects it, so
games show `R\D` for RØD. Options: (a, recommended) a sintranx setting for the national set, passed to the
terminal window, default Norwegian; (b) leave US ASCII. Blocks: correct letters in every Norwegian program.

**Q83 (25 Dec, rewritten): no speed needed; is the 114B tick counter covered by the answer to question 24?**
SINTRAN does not compute an ND-500 program's CPU time from a speed. Each 20 ms tick, its clock routine adds 1 to
the counter of the process running on the ND-500 (NPL `MP-P2-N500.NPL`, routines 500HIST and MCHANDEL; lane 2's
GTPC probe agrees: 3750 ticks = 1 min 15 s). ndmonlib divides instructions run by a rate instead, which is wrong.
Ronny's answer to question 24 ("count emulated time") fits: count ticks of sintranx's emulated clock while the
domain runs. The 20 ms clock exists (ndmonlib's slicer) and already does this for ND-100 programs: each tick it
asks sintranx "is this terminal's ND-100 program running now?". The ND-500 needs one more answer in that same
question, "is this terminal's ND-500 domain running now?". Options: (a, recommended) add that answer, counting
only while the domain runs instructions, not while it waits in a monitor call; (b) keep 114B stopping by name.
Blocks: NC-A06, CAT-CAT5-B and any ND-500 program that asks for its CPU time.

**Q84 (new, 25 Dec): fill the disc entry's head words in MON 244B with lane 2's values?** On 2026-12-09 Ronny
decided ndmonlib gives 0 for the directory entry's head and table-pointer words (ndmonlib BUGS M90, M105).
Lane 2 fills them (words 0-4 and 13-18, measured by probe MONWE), and SINTRAN's code copies its own entry word
for word (NDInsight 244B-GetDirEntry/PACK-ONE-ENTRY-COMPARED.md). OEA-AREAS-A00 lists no areas with the zeros.
Options: (a, recommended) give lane 2's measured values for the disc that holds the root, with the test already
written; (b) keep the zeros. Blocks: OEA-AREAS-A00 and any program that reads those words.

**Q85 (new, 25 Dec): may ndmonlib ask the host for an entered floppy's page counts?** DIRECTORY-STATISTICS on a
floppy (INST-BASY-I05 runs it on its product floppy) prints that floppy's free pages, capacity and longest free
run. Those numbers are on the floppy image, which sintranx reads through norskdata-ndfs; ndmonlib has no way to
ask for them today (it works them out only for the main directory). Options: (a, recommended) add one host
function "page counts of directory n", answered by sintranx from the image, with a test; (b) keep stopping by
name at the count lines. It is a new host interface, so it is Ronny's call. Blocks: INST-BASY-I05.

**Q86 (new, 25 Dec): may sintranx tell ndmonlib "the ND-500 was already started at boot"?** On real SINTRAN the
first ND-500 use after a boot prints "Loading Control Store" and "Loading Swapper" (lane 2, MRVB run 5), and
ndmonlib prints the same. Ronny's rule for sintranx is that the ND-500 behaves as if its microcode is already
loaded and the swapper started, so in sintranx those lines should never show (OEP-PERFO-A00 prints them on m10,
lane 2 printed neither in that run). Options: (a, recommended) one start-up setting that sintranx turns on, so
ndmonlib starts with the ND-500 marked as started; nd100x leaves it off and keeps the real text; (b) keep the
lines in sintranx. It is a new host setting, so it is Ronny's call. Blocks: OEP-PERFO-A00 matching lane 2.
Lane 2's trace of OEP-PERFO-A00 (instruction lane, section 31): the same 60B "read register 5" there answers skip
with A 0, where m10 answers P+1 with A 002007B and the two lines. So with the ND-500 already running the answer
itself differs too, not only the text; what a started ND-500 answers for each register is to be measured before
building.

**Q87 (new, 25 Dec): should sintranx get a debugger for its ND-100 programs?** Today only real SINTRAN (lane 2)

**Q88 (new, 25 Dec): how much emulated time does one ND-500 instruction take?** An ND-500 program asks SINTRAN how much CPU time it has used (MON 114B; ND-500 COBOL-85 does it while compiling). Real SINTRAN counts the 1/50-second clock ticks during which the program was the one running on its ND-500 (NPL MP-P2-N500.NPL lines 272-282 and 1303-1308). sintranx has no emulated clock while an ND-500 program runs; it only counts the ND-500 instructions the program executes, so it needs the emulated time of one ND-500 instruction. No document gives it (Ronny, 2026-12-03: the microcode clock was about 40 MHz). Options: (a, recommended) Ronny gives a figure and where it comes from, and it becomes a sintranx setting with that source written next to it; (b) measure it on lane 2 (ND-500 instructions per TIME-USED second), which only gives the speed of lane 2's own emulated ND-500 on this PC, not the real machine; (c) leave 114B from ND-500 programs stopped by name. Blocks: ND-500 COBOL-85 compiling, and any ND-500 program that asks for its CPU time.

**Q89 (new, 25 Dec): should the test files' user list match the NOTIS pack?** sintranx's shared test files have user NOTIS with 0 pages reserved (the real NOTIS pack has 9400) and a user NOTIS-DS that the real pack does not have until the NOTIS DS installer creates it. So on sintranx the installer skips making NOTIS-DS and prints a line real SINTRAN does not ("Giving PACK-ONE:NOTIS 8106 pages."). NOTIS and NOTIS-DS both first appear in the root backups between 13 Dec 12:10 and 13:27; NOTIS's 0 reserved pages appear between 19 and 22 Dec; which run wrote either is not known. Options: (a, recommended) give NOTIS the pack's 9400 pages and take NOTIS-DS out, with a backup first, so the install starts from the same state as on the real pack; (b) only give NOTIS its 9400 pages and keep NOTIS-DS; (c) leave the test files as they are and accept that the DS install differs from real SINTRAN at that point. Blocks: nothing hard (the DS install stops later at Q70 either way), but the comparison with real SINTRAN is not clean until it is decided.

**Q90 (new, 25 Dec): how should the program loader learn which pages of a :PROG file are missing?** A
SINTRAN file can have "holes": pages in its index with no disc page behind them. KALENDER (user NO-GA) has
its start code in such a page, on the original pack too. Real SINTRAN's loader (read in the L07 code) refuses
to start a program when a page of its first bank is missing, and starts it as 1-bank with warning 310B when a
page of its second bank is missing. sintranx's loader (in nd100x) reads the host file and sees zeros in a
hole, so KALENDER starts and fails with ERROR 24. The list of holes is only in the file's side file, which
ndmonlib reads; nd100x's loader does not. Options: (a) the program that starts the run
(sintranx, or nd100x's own program mode) reads the hole list through ndmonlib and passes it to the loader;
the loader itself stays free of ndmonlib; (b) nd100x's loader calls ndmonlib's side-file code itself (nd100x
already calls ndmonlib in its program mode); (c) leave it, and KALENDER stays stopped. Both (a) and (b) are a
new connection between nd100x and ndmonlib, so it is Ronny's call. Read in the code since: the load
step takes only a file name today, so (a) changes the load function's arguments and every caller; and
nd100x's file-opening code already calls ndmonlib when nd100x is built with it (checked in nd100x
src/ndlib/ndlib.c, the open of a program image), so (b) widens a link that exists rather than adding a new
one. Builds without ndmonlib (the browser build) keep today's behaviour with either. Both need a new
ndmonlib reader for the hole list. On these facts (b) is the smaller change; Claude's recommendation moves
to (b). A test that fails today is written and
waits; the lane-2 run on a copy of the SMD0-L pack, which shows what real SINTRAN prints, is queued. Blocks:
KALENDER and any other program with a hole.

**Q94 (new, 25 Dec): how should the SINTRAN root folder say that a name is a device ("peripheral file")?**
On a real pack, (SYSTEM)FLOPPY-1 is a file entry marked PERIPHERAL with device number 1000B (beside TERMINAL
and LINE-PRINTER). Measured on real SINTRAN (boots 18 and 19): opening FLOPPY-1 always works and gives back
1000B as the file number, with or without a floppy; a read without reserving the device gives error 5. sintranx's
root folder has no way to describe such an entry today (TERMINAL and LINE-PRINTER are known by name in the code),
so DUMPFL-2327A stops at "no such file". Options: (a, recommended) the file's side file (.xat, which already
carries values copied from the real file entry, such as parity and rights) gets one more such value, the device
number, and SYSTEM gets an empty FLOPPY-1 file with it; every pack's peripheral files can then be described the
same way, as on the real disc; (b) a list of peripheral files in the existing DEVICES.JSON; (c) FLOPPY-1 known by
name in the code, as LINE-PRINTER is now (smallest, but a name-keyed case). (a) and (b) are new parts of the root
folder's format, so it is Ronny's call. Blocks: DUMPFL-2327A and any program that opens a peripheral file.

**Q93 (new, 25 Dec): four program files in the test root were damaged when they were copied in on
2026-12-09. Put the disc originals back?** The documentation lane compared every file in the test root with
the floppy catalogue (table: Claude's scratch file front-block-sweep.md, md5s of every image checked). In
INSTRUCTION-B, MEMTOF-2326A, FILE-MAN-EN-C00 and RTC, the copy wrote 2048 bytes of counting numbers at the
front and pushed the real file down, so its last 2048 bytes are lost; on the floppies the same files are
whole. That is why they stop with END OF FILE. (RTC is a name on no floppy; its bytes are a damaged copy of
RTC-12-1902B, which the root also holds undamaged.) Five more (SNPCAL, INST-ENCRYPT-A01, K2, AIM, FLOTE) start
with the same block but are on no catalogued floppy, so it cannot be proved. 22 others differ from their
floppy copy in other ways (some only in the parity bit; some may have been written by program runs); those
are not judged. The script that made the copy was not found. Options: (a, recommended) the core lane puts the
floppy bytes of the four proven files into the test root, after a backup and when Ronny's sintranx is not
running, and RTC gets the bytes of RTC-12-1902B; the five unproven and the 22 stay as they are, listed; (b)
the same, and RTC is removed instead of repaired, since no floppy has that name; (c) leave the root as it is.
Blocks: those four programs.

**Q92 (new, 25 Dec): at the end of a line, should a sintranx TDV 2200 window wrap to the next line or stop
at column 80?** Today it stops: every further byte overwrites column 80, so a long message looks cut short
(read in the code by the instruction lane: sintranx src/app/console.c hands bytes to RetroTermWeb, whose TDV
model stops unless its wrap switch is on; a VT100 window wraps). A real TDV 2200 has a front-panel switch for
this; which way it was usually set is not checked. RetroTermWeb's own docs (c/docs/rendering.md section 7)
already ask Ronny this and recommend wrap; its code does the opposite. Options: (a, recommended) wrap, so no
text is lost on screen; (b) stop, as the TDV switch's default position is said to be (not checked in the
manual). RetroTermWeb is owned by its own session, so the change is made there. Blocks nothing; it hides the
end of long lines.

**Q91 (new, 25 Dec; waits for probe M66T on real SINTRAN): should keys typed into sintranx reach a program
at terminal speed?** On a real terminal, keys arrive one at a time (9600 baud is about 1 ms a key), so a
program that asks "is another key waiting?" (MON 66B) right after reading one usually hears "no". sintranx
puts a whole typed or pasted line into the program's input at once, so the same question hears "yes, 4".
MULTI-1820P reads a key, asks 66B, and throws away any key already waiting, on purpose: on sintranx,
HELP typed in one go becomes "HL" (NO SUCH COMMAND); on real SINTRAN it works. (Read in the code by the
instruction lane: sintranx src/app/console.c:640-660 and src/run/run.c:196-206; nd100x
src/devices/terminal/device_terminal.c:143-200.) Options: (a, recommended if M66T shows SINTRAN counts
typed-ahead keys the same way) sintranx feeds typed and pasted keys to the program at a set terminal speed,
counted in emulated time, as nd100x's terminal does; (b) keep it as it is, and type slowly into such
programs; (c) a setting per terminal. (a) changes how sintranx's terminals take input, so it is Ronny's
call. Blocks: MULTI-1820P, INSTRUCTION-B (the same pattern, seen once its file was repaired, Q93) and any
program that drops typed-ahead keys.

and nd100x on its own can be stopped at an address and have memory read; sintranx cannot (checked in its source:
no debugger connection on the ND-100 side). So when a program goes wrong only in sintranx (F32-EXTR-2232B writes
1 byte instead of 19 records), the lanes must rebuild the case in nd100x's own program mode to look inside.
Options: (a, recommended) sintranx starts the debugger nd100x already has, on a port of its own, when asked
with a start-up switch; nothing changes when the switch is off; (b) leave it out and keep using nd100x's program
mode for such cases. It is a new connection in sintranx, so it is Ronny's call. Blocks nothing today (the
nd100x program mode works around the need), but slows every sintranx-only fault.

**Answered by Ronny on 2026-12-18** (his words, as passed on by the coordinator):

- **Question 24 (ESCAPE while a program loops on 323B):** "carve out the binary to disassembly for mon 323b to
  understand what's going on instead of guessing". The core lane is carving it.
- **Question 25 (XMSG, monitor call 200B):** "XMSG is super important to get finished early with high quality to
  unblock all systems needing missing functionality". The hold is lifted; MON lane 2 is planning and building it.
- **Questions 21 and 22 (the disc name):** "mounted HDD files map to a DISC-xxxx; maybe map folders to a SCSI disc
  that can be quite big; analyse the correct response for SCSI". Lane B is measuring this.
- **Question 8 (programs that start the ND-500):** "keep a started state for all CPUs (up to 4 CPUs)". The core lane
  builds it after 323B.
- **Question 26 (which machine ND-100 programs run on):** a global setting - CPU 100, 110 or 120 (default 100), MMU1
  or MMU2 (default MMU2), FPU 32 or 48 bits (default 48) - plus a per-file override for :PROG and :BPUN if needed.
  Lane B is researching it.
- **Question 27 (keeping the RT loader's work):** "do #1, but we should probably analyse the segment md documents in
  NDInsight to learn more, even if most of them are LLM-made. So we may need to carve more SINTRAN code to be 100%
  sure how to do this right." The test-system lane has it.
- **Question 2 (SINTRAN's own RT programs):** yes, one at a time. MON lane 2 has it.
- **Question 4 (memory a program borrows from SINTRAN):** start in ndmonlib, maybe move to the sintranx kernel later.
  The core lane has it.

1. **Starting a :BPUN by name at @ (S98).** On real SINTRAN III a :BPUN is started only with
   `@LOAD-BINARY NAME` (or `@PLACE-BINARY` and `@GOTO-USER`). Typing the bare name `NAME` gives NO SUCH FILE
   NAME, and typing `NAME:BPUN` loads the file as if it were a :PROG, which does not run it properly
   (measured on lane 2). sintranx today also starts a :BPUN when you type `NAME` or `NAME:BPUN`, and since
   this round it starts it exactly as LOAD-BINARY would. That came from your words of 2026-12-09, "find and
   execute :DOM files also. in addition to prog and bpun". Your words assumed :BPUN was already found by
   name; no one asked you directly. Should sintranx keep starting a :BPUN by name (an addition of our own),
   or answer as real SINTRAN III does?

2. **ANSWERED 2026-12-18 (see the top of this section).** **SINTRAN's own RT programs (round 6, blocks XMSG-FIDO-L03).** A real SINTRAN III always has some RT
   programs of its own, for example one called DUMMY. A program can ask SINTRAN for "the address of the RT
   program called DUMMY" (monitor call 151B). XMSG-FIDO-L03 does that first, and on real SINTRAN it gets an
   answer and goes on. sintranx has no such RT programs, answers "no such RT program", and XMSG-FIDO stops
   with `Get_Dummy_RTD ... cannot initialize`. Options: (a) (recommended) sintranx gets SINTRAN's own RT
   program names (DUMMY first), each made to do what the real one does, measured on lane 2 one by one;
   costs work in ndmonlib for each name; (b) keep the answer "no such RT program" and leave XMSG-FIDO red.
   Blocks: XMSG-FIDO-L03, and any other program that looks up DUMMY or STSIN.

3. **X.25 and TCP-IP background programs (round 6, B4).** Both are on the discs, but their install files
   do things sintranx cannot do: X.25 (`X25-SYS-LOAD-C00:MODE` on 110.2/HD00_imaged.img) uses the SINTRAN
   service program (`@SINTRAN-SERVICE`, `CHANGE-VARIABLE`, `DEFINE-USER-RESTART-PROGRAM`) and the RT LOADER's
   `WRITE-SEGMENT`, none built in ndmonlib; TCP-IP (`TCP-IP-LO-D02:MODE` on HDD/1325.img) patches the
   SINTRAN kernel itself with DMAC (`DEFINE-TCPP-D02:MODE`, `DEFINE-FTPRT-D02:MODE`). Options:
   (a) (recommended) build the X.25 steps in ndmonlib first (the three commands and WRITE-SEGMENT), then
   install X.25 the discs' way; leave TCP-IP red, since a kernel patch has no meaning in sintranx until the
   TCP-IP part of SINTRAN is built there; (b) leave both red for now. Blocks: the 7 programs of B4.

4. **ANSWERED 2026-12-18 (see the top of this section).** **Memory that a program borrows from SINTRAN (round 26, B8, TELNET-SERV-B05).** TELNET-SERV-B05 asks
   SINTRAN (monitor call 315B, function 12B) for 6 pages of memory of its own and to see them at the top of
   its address space. On real SINTRAN III (lane 2) this works: SINTRAN takes 6 free pages of the machine's
   real memory (it answered page 500B) and records "this program sees those pages at its page 272B". The
   SINTRAN code that does this has been read (NDInsight `mon-analysis/315B-LAMUFunction/README.md`). In
   sintranx nobody hands out the machine's real memory pages: the program runner just gives each program its
   own memory, page for page. To build this, something must keep a list of free real memory pages and
   give out runs of them. Options: (a) (recommended) ndmonlib keeps that list (one per emulated SINTRAN, as
   SINTRAN III does) and asks nd100x only to put a page into a program's page table (that request exists
   already); nd100x tells ndmonlib how much memory the machine has; (b) nd100x keeps the list and ndmonlib
   asks it for pages through a new request; (c) leave TELNET-SERV-B05 stopped by name. Either way SINTRAN
   III puts the borrowed pages into the program's page table each time it sets up that program's memory
   (read in the SINTRAN source, routine SLAMU), so ndmonlib would do the same at the same moments.
   Blocks: TELNET-SERV-B05.

5. **Which version of a run-time library (round 8).** The plan's rule picks the copy on the lane-2 pack, then
   the copy on disc 3 (BIGDISK0-L), then the newest. For PLANC-100 that rule gives PLANC-1BANK-E (disc 3), but
   the compiler in the root is PLANC-100-A-I01 (version I, July 1988), and disc 5 keeps PLANC-1BANK-I01 next to
   that compiler. Round 8 installed I01 (taken from HDD/c3-k-bd-files.img, see below) and linked HELLO with
   it; E was not tried. Options: (a) (recommended) a library takes the version of the compiler installed with
   it, from the disc that has both; the plan's rule stays for programs; (b) the plan's rule for libraries too:
   PLANC-1BANK-E and -2BANK-E from disc 3 replace I01, and HELLO is linked again to see if E works with the I
   compiler.

6. **Floating point: 32-bit or 48-bit (round 31, G8 and G1).** An ND-100 had one of two floating point units,
   and a program built for one does wrong sums on the other. The machine sintranx runs ND-100 programs on has
   the 48-bit unit (nd100x `nd100_run_machine.c` sets 48, and sintranx does not change it). Real SINTRAN on
   lane 2 runs on a machine with the 32-bit unit (`fpp = 32` in nd-lang `tools/image/lane2-lib.sh`). The test
   system holds programs built for each, named -32 or -48: 9 for 32-bit (DIGGER-32-NO, FIDO-32-NO,
   MACMAN-32-NO, MASTERMIND-32-NO, SPILL-32, TERRANOVA-32-NO, TRON-32-NO in GAMES; ACC-S-32-203900A,
   FILE-TEST-32 in SYSTEM; also the test T-32B-FLOA-1860B:BPUN) and 9 for 48-bit (DIGGER-48-NO, FIDO-48-NO,
   MACMAN-48-NO, MASTERMIND-48-NO, each in both GAMES and NO-GA; ACC-S-48-203899B, FILE-TEST-48, SPILL-48,
   TERRANOVA-48-NO, TRON-48-NO in SYSTEM). These counts come from the names only: the files themselves carry
   no mark of the unit that a text search finds (all name FTNLIBR, none a 32 or 48 library). The unit was
   proved by running only for SPILL-32 and SPILL-48 (round 30, nd100x --shell, each width). CASTLE in NO-GA
   offers SPILL-48 and TRON-48 in its menu. Options: (a) (recommended) 32-bit, as lane 2: SPILL-32 and the
   other -32 programs work, the -48 ones are blocked; (b) 48-bit, as today: the -48 programs work, SPILL-32
   and the other -32 ones stay blocked; (c) a setting chosen per installation (costs a setting in sintranx
   and in its start-up file; one installation still runs only one kind).
   Lane C round 8 (nd100x --shell, each program run with `--fpp=32` and `--fpp=48`, float instructions
   counted with `--trace-float`): BACKGAMMON (NO-GA) and XKATTEJAKT (GAMES) depend on the choice -
   BACKGAMMON stops after 21 float instructions with 32 and draws the board with 48 (lane C round 7);
   XKATTEJAKT prints "hulen er stengt" and ends with 48, and with 32 runs 350,000 float instructions and
   prints in a loop until stopped. CASTLE (NO-GA) ran 430,635 instructions (2,666 float) with both widths;
   SPILL-32 (GAMES) 40,226 and 40,209 (5 float each), with the same number of output lines. So up to their first question (each run typed
   only the program name and waited 12 s) the float unit changes nothing for those two; SPILL-32 depends on it
   later in the game (round 30). Their differences from lane 2 at start are not the float unit.

7. **Two files that exist nowhere we have looked (round 12, 8 programs blocked).** Six PICASSO programs
   (DATABASE-GENERAT, IDB-SIMULATOR, MELD-LINKER, NORA-LINKER, NORA-FRANZ-LINK, PICASSO-LINKER) open
   `PICASSO-DABAS:DATA` at start, and ACC-S-32-203900A and ACC-S-48-203899B open `ACCOUNT-SER-PROG`. Neither
   file is on any of the 1145 floppies in the archive catalogue, nor on any of the 367 disc images of the ND disc-image tree that
   open, nor on the TCP-M image (checked twice, rounds 11 and 12; the same search finds ACC-S-48-203899B, so it
   works). The disc images hold the PICASSO compiler and linker (user OTS-PICASSO on the c3 images), but not
   its data file. Options: (a) (recommended) leave the 8 programs stopped on the missing file, named on this
   page, until Ronny finds a floppy or disc that holds the files; (b) Ronny names another place to search
   (another drive, a box of floppies not yet imaged); (c) take the 8 programs out of the test system as
   programs that cannot be run without their missing parts. Blocks: those 8 programs.

8. **ANSWERED 2026-12-18 (see the top of this section).** **ND-100 programs that drive the ND-500 (MON lane 2, 6 programs blocked).** NFS-PLACE-FS/-PC/-PM-A00,
   ND-500-MON-J and SYSTEM-CONFIG first ask SINTRAN to reserve an ND-500 process (monitor call 60B, function
   15B); OEP-PERFO-A00 first reads ND-500 register 5 (function 0B). On real SINTRAN the very first use of the
   ND-500 after a boot starts it: "> Loading Control Store" and "> Loading Swapper" appear on the terminal
   (only a line end showed when that first use was a reserve). The answers after that depend on it (measured on
   lane 2, `moncall-60b-104b-users-monb2-2026-12-14.md`). sintranx never starts an ND-500 this way: it runs each
   ND-500 program on its own machine. Options: (a) (recommended) ndmonlib keeps a "the ND-500 has been
   started" state for the sintranx system, set at the first ND-500 use, printing what SINTRAN prints then.
   Each function these programs use (15B, 16B, 0B, then whatever comes next) is built as lane 2 answers it;
   costs work for each next function; (b) leave 60B stopped by name for ND-100 programs: those 6 stay red.
   Blocks: those 6 programs.

9. **The user entries of the test root's users (44B GetUserEntry).** Done 2026-12-21: all 31 users of
   `~/sintranx-test/root/USERS.JSON` have the six keys (checked with a script: no user without
   `ndfs.enter_count`). The last 12 - ND-OPERATIONS, TCP-IP, X25-NETWORK, TPE-USER, NOTIS-DS, BACKUP-MANAGER,
   EMULATOR, BPUN, NO-GA, ADV-ENG, KERMIT, MAG-TAPE - are on no real disc (not on the lane-2 pack; no image in the
   floppy catalogue, norskdata-software-archive `catalog/floppies.json`, 1145 images, lists them). Source:
   **lane-2 CREATE-USER, 2026-12-21** (core lane, round 38). Run: `tools/image/lane2-commands.sh` as SYSTEM on a
   private copy of the lane-2 pack, one `CREATE-USER <name>` each; every one came back to `@` with no error
   (transcript read). Then `users_json_from_pack.py --write` from that copy: 72 keys (12 users x 6). Measured on
   all 12: enter count 0, last entered 0, 0 pages reserved, 0 used, default access 1023; date created
   ND-OPERATIONS 2602604721, TCP-IP ...723, X25-NETWORK ...725, TPE-USER ...727, NOTIS-DS ...729, BACKUP-MANAGER
   ...731, EMULATOR ...737, BPUN ...739, NO-GA ...741, ADV-ENG ...743, KERMIT ...745, MAG-TAPE ...747 (read back
   from the root after the write; one value for each user, in the order they were made). sintranx was not running
   (`pgrep -x sintranx`); the root was backed up first as `~/sintranx-test/root-backup-20261221-r38-cu.tar`.
   Earlier fill (round 37), filled on 2026-12-21 (core lane, round 37) in `~/sintranx-test/root/USERS.JSON`, sintranx not running, the root
   backed up first as `~/sintranx-test/root-backup-20261221-r37-users.tar`. Values copied byte for byte from the
   user's entry on the image by ndmonlib's `tools/users_json_from_pack.py --write` (a key already there is never
   changed), in this order:
   - from the lane-2 pack (nd100x repository `ND5000.IMG`): FLOPPY-USER, BPUN-FILES, SCRATCH, RT, DOMAIN-USER
     (UTILITY was done in round 27 from the same pack);
   - from catalogue image `nd-211092-a01-d1-cd10f825`, volume 211092A01-EN-01D (`ND-disk-00246.img.gz`), the only
     catalogue image that lists them: USER-ENVIRONMENT, GUEST, NOTIS. USER-ENVIRONMENT: enter count 0, created
     2503798202, last entered 0, 0 pages reserved, 0 used, default access 1023.
   SYSTEM, RONNY, GAMES, COSMOS-BASIC, CVS, N500-USER-TEST, ND5000-SEMICS, NT-NETADM, NT-START and
   OTS-CRS-SOURC-1 had their values already and were not changed.
   What 44B needs, read in ndmonlib (round 6 of the second MON lane, `monb6-2026-12-14.md` section 2): the
   handler builds the 64-byte entry from six keys of the user in USERS.JSON - `ndfs.enter_count`,
   `ndfs.user_date_created`, `ndfs.last_entered`, `ndfs.pages_reserved`, `ndfs.pages_used`,
   `ndfs.default_file_access` - and a key that is not there stops the program by name ("not there"); it
   never guesses. `ndfs.friends` may be missing (then no friends). UTILITY in the owner's root has only its
   name and indexes (directory 0, user 2), so ERFAR-S and TO-B06 stop there. The lane-2 pack's UTILITY entry
   (the tool, print only, on a copy) gives: enter count 0, date created 3251425930, last entered 2602604700,
   pages reserved 1002, pages used 184, default file access 1271. With option (a) these are the values UTILITY
   would get.

10. **The registers a program starts with, kept between starts of sintranx (ndmonlib BUGS M99, lane C round 6).**
   What is verified (corrected 2026-12-23, MON lane low): the start-register block ESCBL (144330B, the eight
   words a background program's registers are loaded from) lies in the command processor's data for the terminal;
   right after a boot of the lane-2 pack it held X 24 ... B 201, and those eight words are on the base pack
   `ND5000.IMG`, 2048-byte page 2942 (lane C round 6). Page 2942 is in none of the segments `ndtool --segments`
   lists (they end at disc page 2502, then 8129). So nothing shows that SINTRAN saves a program's registers to disc
   on purpose; that the block comes back from that page at a boot because the page is never set up again is
   NOT VALIDATED, and what page 2942 is (swap area or something else) is not read. Ronny (2026-12-23): carry the
   block over in memory only. sintranx starts the block at 0 each time the app starts; since ndmonlib bc5e5bf a
   log-in keeps it, as on lane 2.
   **Ronny's answer, 2026-12-23 (through the coordinator):** in memory only; he doubts SINTRAN saves the registers
   on disc for a normal program (RT programs may differ). The options were: (a) sintranx keeps each terminal's
   block in its root between starts; (b) leave it at 0 after every start of sintranx. What changes: only the address
   COS-FAU-VSX-E03 prints in its stack-overflow message as the first program (sintranx `027765B`, lane 2
   `027111B`), and DMAC-1915E after HELP as the first program (sintranx `ERROR 24 AT 126311; ILLEGAL
   INSTRUCTION`, lane 2 runs on): lane B round 7 found its memory differs from lane 2 only in the three words
   where it keeps its start registers (lane 2 D 124B, T 1027B, X 24B, B 201B; sintranx 0), see
   `lane-b-round7-2026-12-14.md` section 1. Nothing else is blocked by this.
   Measured in lane C round 12 (`lane-c-round12-2026-12-14.md` section 1), correcting round 11: a LOGOUT and a
   new log-in keep the block (the next program starts with the registers the last program ended with, as
   sintranx already does). Round 11's X 42 T 1 A 0 D 26125 L 27034 B 144200 come from a second ESCAPE typed at
   the ENTER prompt after the log-out: ESCAPE stores the registers of what runs on the terminal, and there that
   is SINTRAN's command processor waiting for the user name. sintranx has no such program running at its
   log-in, so those six values could only be copied, and are not built. Option (a) is unchanged by this.
   GRAFS:BPUN as the first program is one more case (MON lane 1 round 35, `mon35-lane2-2026-12-14.md` section 2): lane 2 prints L=055702B in its stack-overflow line, sintranx L=057327B; after PREGSZ (X T A D B 0) lane 2 prints L=057327B too.
   F32-MAC-1628C:BPUN as the first program is one more (core lane 2026-12-23, `dmac-f32-error24-lane2-2026-12-17.md`
   section 4): on lane 2 it reaches 145000B with A 0, D 124B, T 1, X 24B, B 201B, L 1027B, exactly the block lane C
   round 6 read after a boot; sintranx, where every round row is a fresh start, gives it 0. A :BPUN start already
   takes the block like a :PROG start (nd100x `nd100_run.c` start_registers; lane C round 10: PREGSA then
   LOAD-BINARY F32-MAC-1628C started with PREGSA's end registers), so only this question is left. That the 0 is
   what makes sintranx stop at 145316B is NOT VALIDATED.

11. **Where a segment lives on the disc, as WRITE-SEGMENT prints it (round 27, TCP-IP install).** The RT
    **Ronny's answer, 2026-12-22 (through the coordinator):** WRITE-SEGMENT gets a real segment file in ndmonlib; MON lane low builds it.
   LOADER command WRITE-SEGMENT prints, for each segment, its "MASS ADDR.": the page in SINTRAN's segment file
   on the disc where the segment's pages are kept. Real SINTRAN III gives out those pages in order (measured on
   lane 2, run TCL2: TCPPS at 17763B, the next segment at 17763B plus TCPPS's 45B pages = 20030B, and so on).
   sintranx keeps no segment file, so it has no such address, and the line stops by name. Options:
   (a) (recommended) sintranx keeps a real segment file of its own in its root, laid out the way SINTRAN's is,
   so the address printed is a real place in that file; costs building that file in ndmonlib, and the first
   address is sintranx's own, not the lane-2 pack's 17763B; (b) leave WRITE-SEGMENT stopped by name. Blocks:
   `TCP-IP-LO-D02:MODE` from WRITE-SEGMENT TCPPS on (and with it the TCP-IP install).

12. **Running the NOTIS load files in the owner's own root (round 27).** NOTIS-DRAW-B and NOTIS-IR each have a
    **Ronny's answer, 2026-12-22 (through the coordinator):** Claude runs the NOTIS load files in the owner's root; the core lane does it.
   load file (`DUMP-DRAW-B-100:MODE`, `IR-100-DUMP-G:MODE`) that makes the program's segments. On a copy of the
   owner's root both programs then reach their prompts; in the owner's root itself the load files have not been
   run, so the programs there do not start. Options: (a) (recommended) Claude runs the two load files in
   `~/sintranx-test/root` with sintranx closed, after a backup copy of the root, and Ronny's build is updated
   to one that has the page fix; (b) Ronny runs them himself; (c) leave the owner's root as it is. Blocks:
   NOTIS-DRAW-B and NOTIS-IR in the owner's own test system. Core round 35 (`core-round35-2026-12-14.md`)
   measured the same on lane 2: the 7 NOTIS rows with NO SUCH SEGMENT NAME (round 15) come only from load files
   not yet run. A load file run as NOTIS is refused with PROTECTED COMMAND; as SYSTEM,
   `MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,` makes the segment, and then DRAW0-B04 and NOTIS-DRAW-B start. Option (a)
   would also run BG-100-DUMP-C, DS-LOAD-SW-D04 and WP-100-DUMP-N (under NOTIS), as SYSTEM. Core round 36
   (`core-round36-2026-12-14.md` section 3) ran all four on a copy of the root and lists the steps. DS-LOAD-SW-D04
   needs ndmonlib 35d5c67 in the build.

13. **The XMSG link to the D100 in the owner's root (`~/sintranx-test/root/SINTRANX/settings/XMSG.json`).** That
    **Ronny's answer, 2026-12-22 (through the coordinator):** take the D100 link out of the owner's root. The core lane checked: the root has no D100 link today, so nothing was needed.
   file holds a link (`"mode": "connect"`, port 10362, remote name D100) to the D100 machine. The rule is that no test run ever links to the D100, so every test copy of the root has
   that link taken out first. Options: (a) (recommended) take the link out of the owner's root as well, so the
   root is safe to test in directly; (b) keep it, because Ronny uses it himself; test copies go on removing it.
   Blocks: nothing now; question 12 option (a) is only safe after this one.
14. **Terminal type and the screen table file in the owner's root (lane C round 8,
    **Ronny's answer, 2026-12-22 (through the coordinator):** add DEVICES.JSON with terminal type 93; the core lane does it.
   `docs/measurements/lane-c-round8-2026-12-14.md`).** sintranx no longer sets a terminal type when a window
   opens; a program now gets the type from the root's `DEVICES.JSON` (the logical-device database), and 0 when
   the root has none. The owner's root (`~/sintranx-test/root`) has no `DEVICES.JSON`, so every program there
   reads 0 and asks "Available terminal types are:", as on lane 2. Also, PED-ENG-J always opens
   `DDBTABLES-C:VTM`, which the lane-2 pack has as `DDBTABLES-C11` and the owner's root does not have.
   Options: (a) (recommended) Claude puts `DEVICES.JSON` with type 93 and `DDBTABLES-C11.VTM` from the lane-2 pack
   into the owner's root; (b) only `DEVICES.JSON`; (c) leave the root as it is (programs ask for the type, PED stops
   at the missing table). Blocks: PED-ENG-J and the type every program in the owner's root gets.

15. **Eight PICDISP data files exist nowhere we have looked (round 13).** Each PICDISP-nn program opens its own
   `TAG-NAMES-nn:TAGN` file at start. Only 07, 08 and 09 were found, under user RT on 23 disc images (the c3
   discs and the SINTRAN-M discs). 01, 02, 03, 05, 06, 11, 12 and 22 are on none of the 1145 floppies in the
   archive catalogue and none of the 541 disc images in the two ND disc-image archives kept outside this repository that open (63 do not); the same
   search finds all 12 PICDISP programs, so the search works. Options: (a) (recommended) leave the 8 programs
   stopped on their missing file until Ronny finds a floppy or disc that has them; (b) Ronny names another
   place to search; (c) take the 8 programs out of the test system. Blocks: PICDISP-01/02/03/05/06/11/12/22.
   Also `PICASSO-DABAS:DATA` (the PICASSO database file): no record in the floppy catalogue names it (text search for
   PICASSO and DABAS, 0 hits, 2026-12-23), and it is not in the test root. It also blocks NORA-FRANZ-LINK (round 52:
   "Error when opening the data base file PICASSO-DABAS:DATA ... NO SUCH FILE NAME"), MELD-LINKER, NORA-LINKER,
   DATABASE-GENERAT and PICASSO-LINKER.

16. **ND-500 fixes do not reach sintranx (lane C round 9).** nd100x carries nd500x as `external/nd500x`, and
   its reference there is still nd500x b63cc2a. nd500x has 5 commits after it. They cannot be taken in, because
   inside nd100x's `external/nd500x` the `external/ndmonlib` folder has uncommitted changes from another
   session. Options: (a) (recommended) Ronny or that session commits or clears those changes, then Claude moves
   nd100x's nd500x reference to the newest nd500x; (b) leave it: sintranx's ND-500 programs keep running on
   nd500x b63cc2a. Blocks: every ND-500 fix made after nd500x b63cc2a, for sintranx.
17. **How a floppy image is put in sintranx's floppy drive (core round 30, the TCP install's floppy item).** On
   lane 2 the floppy drive is FLOPPY-DISC-1, unit 0; `ENTER-DIRECTORY ,FLOPPY-DISC-1,0` enters the floppy under
   its own name (210518C03-SW-01D) and `LIST-FILES (210518C03-SW-01D:FLOPPY-USER),TERMINAL` lists its 17 files
   (`core-round29-2026-12-14.md` section 4). sintranx has no floppy drive and no ENTER-DIRECTORY today; its files
   are host folders. Something must say which image file is in the drive. Options: (a) (recommended) a setting in
   the root, `SINTRANX/settings/FLOPPY.json`, naming the image file for FLOPPY-DISC-1 unit 0; sintranx reads it at
   start, and ENTER-DIRECTORY then reads the image's directory with the norskdata-ndfs library, which ndmonlib
   would carry as a new external; changing the floppy = edit the file and restart. (b) a sintranx command of its
   own to put an image in the drive while it runs (real SINTRAN has no such command; the operator changes the
   disc by hand). (c) unpack the image into a host folder first and treat that folder as the floppy (no
   norskdata-ndfs in ndmonlib, but writes to the floppy are not the image's). Blocks: ENTER-DIRECTORY,
   LIST-DIRECTORIES-ENTERED and file access by (directory:user)name on a floppy, so the TCP install from floppies.
18. **BACKUP-MANAGER's language segment in the owner's root (core round 33, `core-round33-2026-12-14.md`).**
    **Ronny's answer, 2026-12-22 (through the coordinator):** Claude adds the BACKUP-MANAGER language segment files; the core lane does it.
   BM-FILERE-B02:DOM needs a second file, `BM-FILERE-XX-B02:SEG` (its texts in one language). The product's own
   install makes it: `BM-LANG-EN-B02:MODE` on floppy 211226B02-EN-01D creates `BM-FILERE-XX-B02:SEG` and copies
   `BM-FILERE-EN-B02:SEG` into it. The owner's root never had that install run, so the program stops with FREE
   SEGMENT NOT FOUND, which is also what real SINTRAN (lane 2) answers without the file. With the file there,
   lane 2 starts the program (it asks for the terminal type); sintranx would still stop, by name, because nd500x
   cannot yet place a free segment (a build item, not a question). Options: (a) (recommended) Claude puts the
   four `BM-...-XX-B02:SEG` files (copies of the English ones from that floppy) into the owner's root under
   BACKUP-MANAGER with sintranx closed, after a backup copy of the root; (b) Ronny runs the product's install
   himself; (c) leave the root as it is. TEST-REAL:DOM needs `(SYSTEM)FORTRAN-LIB-K02:SEG`, which is on no floppy
   in the archive catalogue (only `FORTRAN-LIB-K02:NRF` is) and not on the lane-2 pack (disc images not searched); lane 2 refuses it the same way, so nothing to decide there. Blocks: BM-FILERE-B02 in the
   owner's test system.
19. **The NUCLEUS message server that TCP-IP's programs talk to (XMSG round 5, `xmsg-round5-lane2-2026-12-14.md`
   section 4).** TCCOM (the TCP-IP command program) and ECHOUD, ECHOPL, ECHOMA and FINGER call monitor call
   347B, which hands a request to the NUCLEUS server, a message server inside SINTRAN. On real SINTRAN (lane 2)
   the boot job's `START-SERVERS` starts six server programs that are part of SINTRAN itself, each on its own
   SINTRAN segment: NKSERV (the NUCLEUS server, segment 105B), NKNAME (its name server), PROMAN (boots I/O
   controller cards), BOPCOM, MTSERV, EVMESG. sintranx has none of them, answers 347B with "NUCLEUS not
   started", and TCCOM then asks again for ever. Options: (a) (recommended) ndmonlib gets a NUCLEUS server
   written in C that follows NKSERV's own steps, read from the carved segment 105B (it serves request codes 1 to
   14B) and measured on lane 2 one request at a time, starting with the ones TCCOM sends; `START-SERVERS` in
   sintranx then starts it; costs a carve and a server, larger than one monitor call. (b) run the real NKSERV
   code from the pack inside sintranx: it is SINTRAN segment code that expects the SINTRAN kernel under it,
   which sintranx does not have, so this means building that kernel layer first. (c) leave the five programs
   stopped by name. Blocks: TCCOM, ECHOUD, ECHOPL, ECHOMA, FINGER (ndmonlib BUGS M104, M148).
20. **Where the console's text goes in sintranx (test-system round 15, second MON lane `monb8-2026-12-14.md`
   section 1).** On real SINTRAN (lane 2) a program running on another terminal sends its error lines
   (device 2) and SINTRAN's error report for it to terminal 1, the operator's console; its own terminal shows
   only the rest. TELNET-SERV-B05 as TCP-IP writes "TN: MtResMb : 000025B: You are not authorized to do this"
   and "--- TELNET-SERVER ABORTED ---" that way; FTPRT-D02 and TCPP-D02 have console lines too. sintranx shows
   the user's terminal as lane 2 does, but has no console window, so those lines are shown nowhere. Options:
   (a) (recommended) sintranx gets a console window (terminal 1) that receives device-2 text and error reports
   of programs on other terminals, as on real SINTRAN; (b) sintranx also prints those lines on the program's
   own terminal (not what SINTRAN does); (c) leave them unshown. Blocks: nothing stops, but the owner cannot
   see why TELNET-SERV-B05 ends.
21. **ANSWERED 2026-12-18 (see the top of this section).** **Which disc sintranx names for a directory (lane B round 9, `lane-b-round9-2026-12-14.md` section 2).**
   On real SINTRAN, LIST-DIRECTORIES-ENTERED prints one line per directory, with the disc it sits on:
   `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE` on lane 2. The disc name and unit number are given when a
   directory is entered (ENTER-DIRECTORY). sintranx has no discs: its directory is a folder on the PC, and
   nothing in the SINTRAN root says which disc name and unit to print. Options: (a) (recommended) always print
   `DISC-75MB-1 UNIT 0` for the root's PACK-ONE, the same as lane 2's test system, and give an image
   directory its own when image directories come (sintranx plan I1); (b) a new setting per directory in the
   root that holds the disc name and unit; (c) something else. Blocks: LIST-DIRECTORIES-ENTERED for an entered
   directory, from a program (UE-INST-C07 writes it to a file) and at the prompt, stops by name (ndmonlib BUGS
   M140). Also on the sintranx plan, item I2. Since 2026-12-17 ndmonlib (971a2b8) writes the line from a disc
   name and unit the host gives; only this answer is missing, then sintranx passes it in and UE-INST-C07 goes
   on (`317b-lane2-2026-12-17.md`). The same name is question 22's.
22. **ANSWERED 2026-12-18 (see the top of this section).** **What sintranx answers when a program asks for the description of its disc (second MON lane round 9,
   `monb9-2026-12-14.md` section 3).** INST-BASY-I05 (SYSTEM) asks SINTRAN for the description of disc number 0
   (monitor call 245B GetNameEntry). On real SINTRAN (lane 2) the answer describes the real disc drive: its name
   `DISC-75MB-1`, its size (110121B pages, about 75 MB), sector size, kind-of-drive flags, the address of the
   drive's routine inside SINTRAN and a lock number. sintranx has no disc drive, only folders on the PC, so there
   is no true answer to copy. Options: (a) (recommended) sintranx answers with a description of its own: the name
   `PACK-ONE` (the name sintranx already gives its one disc in the other disc calls), the size from the free space
   as GetDirEntry does today, and 0 for the drive-only fields (sector size, flags, routine address, lock number);
   (b) sintranx gives lane 2's answer word for word (DISC-75MB-1 and its numbers), as if the PC folder were that
   75 MB disc; (c) keep stopping the program by name. Blocks: INST-BASY-I05 stops at that call until this is
   decided. Disc numbers 1 to 18 (empty) and the numbers past the end of the table are already built. Related to
   question 21 (the same disc name).
23. **Which DDBTABLES-C:VTM to put in the owner's root (test-system round 15).** PED-ENG-J (the program editor,
   version J, 1983) stops with `'DDBTABLES-C     :VTM' FILE DOES NOT EXIST`: it wants the terminal table file of
   format C. The VTM product's floppy 210455G03-XX-01D (in the software archive) has no file of that name; it has
   `DDBTABLES-C08:VTM` (30534 bytes, MD5 586811648f7c...). A file with the exact name, `(SYSTEM)DDBTABLES-C:VTM`, is
   on the first archive's disc image `cv/BD.IMG` (27798 bytes, MD5 b6f9107fc4bd..., the same as the copy in NDInsight
   Installation/Software/ND-10080). The two are different files. The install rule says floppy first, disc image
   only as a fallback, and nothing measured says whether the floppy's C08 table may stand in for the name -C.
   Options: (a) (recommended) Claude puts the disc image's `DDBTABLES-C:VTM` into the root's SYSTEM (backup first,
   no sintranx running), the exact name the program asks for; (b) Claude copies the floppy's `DDBTABLES-C08:VTM`
   under the name `DDBTABLES-C:VTM`; (c) leave it out. Blocks: PED-ENG-J in the owner's test system.

24. **ANSWERED 2026-12-18 (see the top of this section).** **ESCAPE while a program loops on monitor call 323B (lane C round 14, `lane-c-round14-2026-12-14.md`
    **Ronny's answer, 2026-12-22 (through the coordinator):** count emulated time. sintranx keeps a clock based on the instructions run, and SINTRAN's timing checks (ESCAPE, the 323B timeouts) use it. MON lane high carves how SINTRAN times ESCAPE and 323B and designs the clock where the run library and ndmonlib meet; the core lane owns the nd100x and sintranx side.
    2026-12-22 (MON lane high): carve read again (no timer in ESCAPE or 323B, see question 43); ndmonlib cf0fd6d gives the host a way to hand its emulated clock to the time queue. The host side is question 43.
   section 1).** 32 of the programs that print nothing (FILE-MAN-PRI-B00 and others) go round a small loop for ever.
   In each turn they call SINTRAN's 323B, which puts a shared program segment over part of the program's memory.
   While 323B runs, SINTRAN switches ESCAPE off for that terminal and switches it back on at the end. An ESCAPE typed
   while it is off is kept as an ordinary character, not as a break (measured 2026-12-12,
   `escape-during-323b-loop-lane2-2026-12-12.md`). On real SINTRAN (lane 2) these programs spend nearly all their
   time inside 323B, so nearly every ESCAPE is lost. This round, from a terminal that is not the console, 5 ESCAPEs
   in about 6 minutes did not stop FILE-MAN-PRI-B00. sintranx follows the same rule, but its 323B takes no time,
   so nearly every ESCAPE lands between two calls and stops the program at once. Options: (a) (recommended) keep
   sintranx as it is: the rule is the same, only the timing differs; it is written down as a difference in timing; (b) make sintranx's 323B take as
   long as the real one, so that ESCAPE is lost as on real SINTRAN. That needs a measurement of where the time goes
   on lane 2. Reading the SINTRAN source, each such call writes the program's memory back to the swap disc, but
   that this is where the time goes is a GUESS, NOT VALIDATED. It would make those 32 programs impossible to stop
   with ESCAPE.
   2026-12-22 (MON lane low): the carve Ronny asked for (`323b-carve-2026-12-18.md`) shows the time is the swap
   write in WSEGX, inside the window where ESCAPE is off, so the GUESS above is now read in the code. PG-UTILITY-K66,
   OWS-UTIL-B00 and OES-NEXT-A00 are the same case (ndmonlib BUGS M129). Option (b) would need something new: a way
   for nd100x and sintranx to let a host call (the swap write) use emulated time. No such way exists today.
   2026-12-22 (MON lane high, research only, nothing built). When SINTRAN holds an ESCAPE back and when it acts:
   - Read in the code: SINTRAN decides at the moment the key is typed, never later. The terminal input routine
     (ESCAP 007050B) looks at the terminal's "escape off" bit (5IESC). If the bit is set, the ESCAPE is put in the
     input buffer as an ordinary character (byte 33B). If it is clear, the break is started. Nothing keeps a
     "break waiting for later", and nothing in the routine looks at time.
   - Read in the code: 323B sets the bit at its start (071075B), before any check. It clears it again in ESPLRE
     (071052B) only at the normal end, and only if the bit was clear when 323B began (the old value is kept in
     one word for the whole system, SVDFLAG 071042B). The ERROR 15 and 16 exits and the return for a background
     segment other than NSEGB leave the bit set. So does a second entry after a wait for the swap resources
     (VENT), because that entry saves a value that already has the bit set. What clears the bit after those
     exits was not read, and none of those exits was measured on lane 2.
   - Measured on lane 2, 2026-12-12 (`escape-during-323b-loop-lane2-2026-12-12.md`): an ESCAPE held back during
     the loop is returned by the program's next terminal read (MON 1B) as the byte 33B. It does not break.
   - Measured on lane 2 today (nd-lang probe M2EZE: S, 1500 calls of 323B, E, then MON 0B with no read; ESCAPE
     typed during the loop, 2 runs): run 1 held the ESCAPE. The loop ran to its end, the program ended normally,
     and at the @ that followed, SINTRAN printed a bell (byte 07B) and nothing else (raw console bytes
     `SE` CR LF CR LF `@` 07B). The command processor read the held character, and it never became a break.
     Run 2 broke at once (USER BREAK AT 7B, after 346 calls).
   - So a held ESCAPE never acts later, not when the program reads the terminal, and not when it ends. It is an
     ordinary character for whoever reads next. "ESC waits until the program leaves 323B" is therefore NOT what
     SINTRAN does, and building it would be wrong.
   - What sintranx would have to do to break these loops as rarely as lane 2: let the time of 323B's swap write
     pass on the emulated clock while the bit is set. sintranx already uses the same type-time rule (ndmonlib
     M128, M129). Only the length of the window differs: about 13.7 ms per call on lane 2, close to 0 in
     sintranx. That needs emulated time (a new way for a host call to use emulated time, which nd100x and
     sintranx do not have), so it stays a point for Ronny. This changes nothing in option (a) or (b) above.
     It only removes the third idea.
25. **ANSWERED 2026-12-18 (see the top of this section).** **May the second MON lane work on the XMSG monitor call (200B) in ndmonlib? (MON lane 2, 2026-12-17,
   `200b-xmsg-rows-lane2-2026-12-17.md`.)** XMSG is the message system ND programs use to talk to each other. Two
   test-system programs stop inside it in sintranx: IDB-XREF (it asks to be connected to a server called
   A-DBSERV-IN that does not exist) and VISI-SERVER-A05 (it registers itself as a server). What real SINTRAN does
   with both is already measured: IDB-XREF prints "Error when connecting to DBSERV input port ... status is 2" and
   ends; VISI-SERVER-A05 starts and waits for clients. The standing rule is "no XMSG development until Ronny says
   so" (nd-lang PLAN.md hold of 2026-10-12, and the ndmonlib rules), although other sessions have already put some
   200B answers into ndmonlib. Options: (a) (recommended) yes, but only these two answers, each from a lane-2
   measurement with a test that fails first, inside ndmonlib's existing 200B code (no new XMSG library, no XMSG
   daemon, no XMP routines); (b) yes, XMSG work in ndmonlib in general; (c) no, keep the hold: both programs keep
   stopping by name. Blocks: IDB-XREF and VISI-SERVER-A05 (2 rows); also SSY-SERVER-A05 later, which reaches
   200B after its file calls.
   Update 2026-12-17 (MON lane 2, `test-content-lane2-2026-12-17.md` section 12): the NOTIS-DS servers DSDS and DSBS
   (RT programs from DS-LOAD-SW-D04) now run in sintranx up to their first XMSG call and stop only there, at the
   registration of their server names (XSCRS of *DSSERVER and *BASERVER). So the XMSG hold blocks them too, and with
   them DS-BACKUP-SW-D04 ("041102B: Unknown name") and the other NOTIS-DS rows that need the servers. Under (a) that
   would be a third answer to measure (XSCRS from an RT program), not covered by the two above.
   Update 2026-12-23 (application lane, round 52): the hold also blocks BG-UI0-EN-C04, which parts from lane 2 at MON
   200B with the UE server (see "BG-UI0-EN-C04 stops at MON 200B with the UE server").
   Update 2026-12-23 (application lane): the hold also blocks opening any NOTIS document in TF-MAIN-N09 (see "TF-MAIN-N09
   stops at the NOTIS document open").
26. **ANSWERED 2026-12-18 (see the top of this section).** **Which machine should sintranx run ND-100 programs on? (MON lane 2, 2026-12-17, ndmonlib BUGS.md M159.)**
   MULTI-FUNCTION prints what computer it runs on. sintranx runs ND-100 programs on an emulated ND-100/CX with the
   48-bit floating point unit; lane 2 (real SINTRAN on nd100x) is an ND-120/CX with the 32-bit unit. Measured on
   lane 2 with the same program and disc: as lane 2 is, it prints `Computer: Commercial extended with
   "micro-segadm" (CX)`; with only the 48-bit unit, `Computer: Commercial extended (CE)`; as an ND-100/CX with the
   48-bit unit, exactly what sintranx prints (`Computer: ND-100 with 48 bit floating point arithmetic`). So the
   machine is the cause, not a monitor call. But sintranx already answers monitor call 262B (system information)
   with lane 2's ND-120 words, so today the two disagree. Options: (a) (recommended) run on an ND-120/CX with the
   32-bit unit, as lane 2: every comparison with lane 2 then uses the same machine, and MULTI-FUNCTION prints what
   lane 2 prints. A program that computes with 48-bit floating point would then get 32-bit results, as it does on
   lane 2 (which programs do that was not checked); (b) keep the ND-100/CX with the 48-bit unit and change the
   262B answer to match it: a machine of its own that lane 2 cannot measure; (c) a setting per root, default (a).
   The change is in the nd100x run library (`src/ndmon/nd100_run_machine.c`), carried by sintranx.
27. **ANSWERED 2026-12-18 (see the top of this section).** **Should the RT loader's work survive a sintranx restart, and where should it be kept? (MON lane 2,
   2026-12-17, `rt-loader-state-kept-2026-12-17.md`, ndmonlib BUGS.md M158.)** Install files such as
   DS-LOAD-SW-D04 use the RT LOADER to make segments and declare RT programs (here DSDS and DSBS, the servers
   DS-BACKUP talks to). sintranx keeps that only in memory, so it is gone at the next start; real SINTRAN writes it
   to its segment files and its RTFIL file on disc. Options: (a) (recommended) ndmonlib keeps it in a file of its
   own under the root's SINTRANX folder, written when the loader changes something and read at start, with the
   segment words next to the existing reentrant segments: small, like SEGMENTS.JSON today; (b) put it into
   SEGMENTS.JSON: one file, but other code reads that file and would be touched; (c) write real
   SEGFILE0:DATA and RTFIL files laid out as SINTRAN does: most faithful, the layout must be carved first, much
   larger; (d) keep as now: the load files must be run again after every start.

28. **ANSWERED 2026-12-20: option (a), ndmonlib runs its own tick where the host has none (Ronny, through the coordinator).** **Should a HOLD (monitor call 104B, "wait this long") become an entry in the new time queue? (architecture
   lane, 2026-12-20, ndmonlib BUGS.md M171, `time-manager-host-time-2026-12-19.md`.)** ndmonlib now has SINTRAN's
   time queue: programs started with SET or INTV wait in it, and sintranx steps it every 20 ms. In real SINTRAN a
   program in HOLD also waits in that queue, so LIST-TIME-QUEUE shows it and the clock tick ends it. In ndmonlib a
   HOLD still waits on the host clock on the program's own thread (it also ends at once when an XMSG message
   reaches a port the program armed, measured on lane 2). The catch: only sintranx has the 20 ms tick. nd100x
   (shell mode) and nd500x also run 104B and step no queue, so a HOLD that only the queue ends would never end
   there. Options: (a) (recommended) ndmonlib steps the queue itself when the program it runs in gives no tick
   (nd100x, nd500x), and sintranx keeps its own tick: HOLD then behaves as in SINTRAN everywhere; cost: a timer
   inside ndmonlib, and two ways the tick can come; (b) give nd100x and nd500x the same 20 ms tick sintranx has:
   one way only; cost: work in two emulators that today need no tick; (c) keep HOLD on the host clock and the
   queue for SET and INTV only: no work; cost: LIST-TIME-QUEUE never shows a program in HOLD, and setting the
   clock does not touch it, unlike SINTRAN. Until answered, HOLD stays as it is.

29. **Closed 2026-12-21. How should a sintranx root keep its disc pages?** Ronny's answer: no page store. A
   sintranx folder root gives simple emulated numbers; real page tracking belongs only to NDFS disc and floppy
   images (the ndfs libraries). The numbers stay within what SINTRAN and its monitor calls can hold. Built in
   ndmonlib 2bd26fb (round 34).

30. **TERMINAL-STATUS for another terminal whose program is running, not waiting (MON lane low, 2026-12-22;
    **Ronny's answer, 2026-12-22 (through the coordinator):** option (a): ndmonlib marks, per session, "inside a monitor call that waits" where every wait is requested; TERMINAL-STATUS answers USER for a program running and not in such a wait, and the waits stay stopped by name until measured (lane B measures the 135B wait). MON lane high builds it.
   blocks INSTALL-FH-C01).** On lane 2 such a row shows USER (measured for a CPU loop and for a batch job, lane B
   sections 5.17 to 5.28; a program waiting for its terminal's input also shows USER, 5.28). SINTRAN picks the
   text from the program's queue links (USER when it is in the execution queue or a wait queue, HOLD in the time
   queue, RTWT in neither). The host already tells ndmonlib "running" or "waiting for input" for each terminal's
   program (read in the code: ndmonlib `mon_slicer_set_host`; sintranx `src/run/run.c` `slicer_now` says
   "running" when a program is loaded and not reading keys). The gap: that same mark also says "running" for a
   program inside a monitor call that waits for something other than keys (WaitForRestart 135B, ReserveResource
   122B, an XMSG wait, a full output buffer). Those were not measured on lane 2, and at least the 135B wait
   should show RTWT by the rule above (NOT VALIDATED). Today the whole case stops by name. Options:
   (a) (recommended) ndmonlib marks, per user session, "inside a monitor call that waits" from the one place
   every such wait goes through (the wait request a handler makes, `mon_request_wait`); TERMINAL-STATUS answers
   USER for "running" and not inside such a wait, and the waits themselves stay stopped by name until lane 2
   measures them; cost: a new field in the user session record, and the run libraries' wait step in nd100x and
   nd500x must clear it (a small change in how they hand a wait to ndmonlib); (b) answer USER for everything the
   host calls "running": no change at all; cost: a program in a 135B wait would show USER where SINTRAN most
   likely shows RTWT (not measured); (c) leave it stopping by name; INSTALL-FH-C01 stays red.

Note (MON lane low, 2026-12-22): the ndmonlib checkout in WSL has an untracked file named `;` in its root. Not
made by the MON lanes as far as known; left alone.

31. **LIST-RTOPEN-FILES: ndmonlib cannot see the files that RT programs hold open (MON lane high, 2026-12-22;
   blocks UE-INSTALL-C01).** The UE installer's command file runs `LIST-RTOPEN-FILES (SYSTEM)TEMP-FILE-36D:TEMP`
   through 317B, reads the file back, and runs RTCLOSE-FILE for every file in it. This command lists the files that
   RT programs (programs that run with no terminal, such as servers) hold open. What it prints is carved
   (NDInsight L07 carve, routine LIRTO at S3FS 124002B) and agrees with lane 2
   (`ue-installer-commands-lane2-2026-12-21.md` cases 16 and 17): CR LF, then one line per file
   `FILE NUMBER 000100 : (PACK-ONE:SYSTEM)NAME:TYPE;1`, then CR LF CR LF. With nothing open it prints CR LF CR LF.
   The gap (read in the code): sintranx gives each RT program its own session record, but does not put it on
   ndmonlib's list of sessions (sintranx `src/subsys/nd100/nd100.c`, `j->mon.rt_program = p`, with no
   `mon_session_add`). So ndmonlib cannot tell whether an RT program has a file open, and answering "nothing open"
   would be a guess. Today the command stops by name. Options:
   (a) (recommended) ndmonlib keeps one list of the RT programs' session records. sintranx adds each RT session
   when it starts the program and takes it off when the program ends. LIST-RTOPEN-FILES and RTCLOSE-FILE walk
   that list. Cost: a small addition to ndmonlib's system record, two calls in sintranx, and RTCLOSE-FILE must
   close a file in another program's record. Lane 2 must also show how the file numbers are given when two RT
   programs each have a file open (one number series for all RT programs, or one per program; not measured);
   (b) sintranx puts its RT sessions on the same list as the terminal sessions. Cost: all code that walks
   that list (STOP-TERMINAL is one place, read in `mon_command_line.c`; the others were not counted) would
   then also meet RT sessions, and each place would have to be checked;
   (c) leave it stopping by name; UE-INSTALL-C01 stays red at RTCLOSE_DB.

32. **DMAC saves SINTRAN's own DMAC segment when it ends (MON lane low, 2026-12-22; blocks DMAC-1915E, and
    **Ronny's answer, 2026-12-22 (through the coordinator):** 164B answers and saves nothing.
   every program run after DMAC that wants its output file, since the file stays open).** On lane 2, DMAC's
   `)9TSS` (leave DMAC) makes two MON 164B SaveSegment calls on segment 7, which is S3DMAC, SINTRAN's own segment
   that holds DMAC (measured: nd-lang `docs/measurements/moncall-164b-dmac-lane2-2026-12-22.md`; segment table
   read by lane B). On a real machine this writes DMAC's changed pages back to the system's segment file, so
   DMAC keeps its state for the next use. sintranx runs DMAC from its :PROG file instead; there is no S3DMAC
   segment. Options: (a) (recommended) 164B on a SINTRAN system segment that sintranx does not have answers as
   lane 2 did (back at P+1, registers as loaded) and writes nothing, with the reason written in the code and in
   ndmonlib BUGS M181; DMAC then ends normally and closes its file; cost: whatever DMAC kept in that segment
   does not carry over to the next DMAC run, and whether DMAC ever reads it back was not measured; (b) give
   sintranx a real S3DMAC segment (DMAC loaded and saved as SINTRAN does): the behaviour of a real machine;
   cost: a new kind of segment store in sintranx and ndmonlib, a larger piece of work; (c) leave it stopping
   by name; DMAC-1915E stays red.

33. **A page no one in the run wrote reads the terminal's background segment (core lane, 2026-12-22; ndmonlib
    **Ronny's answer, 2026-12-22 (through the coordinator):** keep a swap segment per terminal; the core lane builds it.
   BUGS M45 and M139).** When MON 323B takes a reentrant segment off a page that this program never wrote, SINTRAN
   III gives the program back the words of the terminal's background segment on the disc: the swap copy that the
   last program on that terminal wrote, whichever program it was. On a fresh pack those words are 0 (measured by
   MON lane high, nd-lang probes MONFW and MONSW, `docs/measurements/reentrant-unwritten-page-2026-12-22.md`;
   ndmonlib 0d51b4b). Today nd100x fills such a page with 0 (read in the code: nd100x `src/ndmon/nd100x_ndmon.c`,
   ndmon_page_unwritten). nd100x does keep a swap copy (ndmon_swap_write), but it lives with the CPU, and
   sintranx gives every program run a CPU of its own and frees it when the program ends (read in the code:
   sintranx `src/subsys/nd100/nd100.c`, cpu_new and cpu_free per run). So nothing on sintranx keeps a terminal's
   background segment from one program to the next; doing so is new state, and it is not built.
   When SINTRAN III writes it was measured by lane B on lane 2, terminal 1, SYSTEM, with private pack copies
   (`ue-installer-commands-lane2-2026-12-21.md` section 5.33; probes `tools/image/nd100-probes/MWA.MAC` and
   `MWB.MAC`, case list `tools/image/lane2-commands/BGW.cmds`).
   MON lane high's MONSWSUB read the segment, and two writer probes were added: MWA ends with MON 0, and MWB waits
   in MON 1. Neither calls 323B.
   - On a fresh disc, after MWA's end, MWB broken with ESC, MWB's normal end, and MWA followed by LOGOUT and log
     in: the segment still read 000000.
   - After PMONFW's 323B wrote 062002/062004, those words were still there after each of the same four cases. The
     writers' own words never showed.
   - So ending a program, an ESC break and LOGOUT do not write the segment. Only 323B with segment 0 does (WSEGX).
     What it wrote lasts through later programs and through a log out and log in.
   - The next boot of the same pack read 000000 again. Not measured: a swap-out while memory is short.
   Options:
   (a) (recommended) sintranx keeps one background segment per terminal (128 pages of 1024 words, 256 KB). It
   is written only where nd100x writes its swap copy today (323B with segment 0, ndmon_swap_write). It lasts
   while sintranx runs, through program ends and log outs, and starts at 0 when sintranx starts, as at a boot.
   nd100x gets two calls: one that hands the CPU's swap copy out when a program ends, and one that hands it in
   when the next program starts. ndmon_page_unwritten then reads that copy, and 0 for a page no program has
   written. Cost: new state in sintranx, two new nd100x functions, and a test for each;
   (b) keep 0 for every such page. This is right on a fresh pack and wrong after any program on the terminal
   wrote its swap copy. Which test rows depend on it was not counted.

35. **After call 33B, results go to the program's second page table, and sintranx cannot put them there (MON lane
   high, 2026-12-22; ndmonlib BUGS M183).** A program can switch SINTRAN III to its second page table with
   call 33B. From then on SINTRAN reads the call's inputs from that table and also writes the call's results
   there, not into the program's own memory. Measured on lane 2 with nd-lang probe M2SGU: 57B's five words and 262B's
   buffer were written into the second page table only, and the program's own memory at the same addresses
   stayed 0. Reading inputs from there is already built (ndmonlib 0804819 and 5ce8ec0, through the read hook the
   hosts already give). Writing results there needs a matching write hook, which does not exist.
   - **Blocks:** not known for certain. In round 47b's call logs (`~/ts47b-work/mon-logs`), 87 programs get
     a result from 56B, 57B, 262B, 113B, 215B, 244B, 245B, 330B, 41B, 44B, 15B, 25B, 343B, 27B, 117B, 7B, 5B, 144B or 336B between a
     33B and the next 34B. They include the OR, PG, WP, IR, DS, BG and PICDISP programs, UE-LOGIN-NO-B00,
     FTP and TELNET. Whether each one then reads that result through the second page table, and so goes
     wrong, was not checked.
   - **One program checked, OR-EDITOR-C00** (its round 47b call log, `~/ts47b-work/mon-logs/g5897-05/
     OR-EDITOR-C00-*.LOG`). It makes only four calls, 48 times over: 34B, 33B, 27B GetRTDescr, 323B
     SegmentOverlay. The only result is 27B's: two words, both 0, written at 052B and 053B, each time.
     The next call, 323B, reads words 3 to 11B and 20B to 24B. It does not read 052B or 053B. So no later call reads that
     result back. Whether the program's own code reads 052B and 053B cannot be seen in a call log, and it was
     not checked. 27B's result is a block of memory (an "area"), and that kind was not measured after 33B on
     lane 2. OR-MAIN-EN-C00 starts with the same four calls (lane 2 trace,
     `~/laneB-keep/OR-MAIN-loaded2-guest-mon-trace.txt`). So for this program the question is not yet shown to
     break anything.
   - **Options:**
     - (a) (recommended) Add a write hook next to the read hook that is already there. nd100x and sintranx
       supply it, as they supply the read hook, and the library sends every result through it. It is the
       mirror of the reader that already exists. Cost: one new function each in nd100x and sintranx, a test
       that fails first (M2SGU), and new pins.
     - (b) Leave it as it is: results keep going into the program's own memory, and BUGS M183 stays open
       and red.

- **Question 63: ndtool leaves a user one page over quota for every 32 files (application lane, 2026-12-23).**
   - **What is wrong:**
     - ndtool can put a file into a user that has too few pages reserved. It then grows the user's
       reservation by the pages the file needs.
     - That count includes the user's directory page (the object page, which holds 32 file entries)
       only for the user's first file.
     - Files 33, 65, 97 and so on each start a new directory page. That page is used but never
       reserved, so the user ends one page over quota for each one.
     - SINTRAN installers check that a user has at least 0 pages left (the NOTIS installer's
       CHECK_USER), and they refuse such a user. The NOTIS RP install looped on exactly this.
   - **Evidence** (ndtool 0.0.9, norskdata-ndfs 5d8a195, on a copy of the nd100x ND5000.IMG):
     - A user with quota 10 was given 1-byte files one at a time. Reserved/Used after file 31 was
       63/63; after file 32, 65/65; after file 33, 67/68; after file 35, 71/72.
     - The 101 NOTIS files, put with quota 6000, end at 7338/7339. The gap starts at file 97,
       WP-IO-N09:PROG. `ndtool --fsck` says "User 'NOTIS' over quota: using 7339, reserved 7338".
     - The code: norskdata-ndfs `ndfs-c/src/filesystem.c`, the put path around lines 2810-2850. Line
       2819 adds the directory page only when the user has none yet:
       `if (existing_idx < 0 && count_user_object_pages(fs, user->user_index) == 0) new_real_pages++;`.
       `NDFS_ENTRIES_PER_PAGE` is 32 (`ndfs-c/include/ndfs/types.h:89`).
     - A second effect, on the pack's unreserved pages (NOTIS lane, `notis-lane-2026-12-23.md`): pack
       wp1v (md5 77a2d1a2df1318a81f9ab3a80f138cfd) is wp1u after SINTRAN's own TAKE-USER-SPACE
       PACK-ONE:BPUN-FILES,1000. Booted as it is on lane 2, DIRECTORY-STATISTICS ,, prints "1000 PAGES
       UNRESERVED AND 10042 PAGES UNUSED OUT OF 36945 PAGES". After the INSTALL-DS-C floppy files are put
       under SYSTEM with ndtool --put, it prints "0 PAGES UNRESERVED AND 9064 PAGES UNUSED OUT OF 36945
       PAGES". INSTALL-DS-C's "give-user-space PACK-ONE:NOTIS-DS 400" then fails with "NOT SO MUCH SPACE
       UNRESERVED IN DIRECTORY". Which field ndtool writes is NOT VALIDATED (ndtool's code for it not read).
   - **What it blocks:** every pack built with ndtool that has more than 32 files in one user whose
     reservation ndtool had to grow, and every installer that checks that user's free pages. Not yet
     changed in norskdata-ndfs. The NOTIS lane now uses a pack where NOTIS was created with 9400 pages,
     so ndtool never had to grow it.
   - **Options:**
     - (a) (recommended) Fix ndtool's count in norskdata-ndfs: also count a new directory page when a
       new file starts one (file 33, 65, ...). This needs a test that fails first, then the change.
     - (b) Leave ndtool as it is, and give every user enough pages by hand when a pack is built
       (`--useradd NAME PAGES` or `--quotaadd`). It costs nothing now, but every new pack can hit it
       again.


## Round 47b: the 22 SINTRAN-error rows, the last call before the error (MON lane high, 2026-12-22)

From each row's own round 47b call log (`~/ts47b-work/mon-logs/*/<program>-20261222-*.LOG`, the last `#` line) and
its start text (`res-r47b-1.json`, `res-r47b-2.json`). "Lane 2" says where an earlier run already showed the same
ending. 0 calls: the error comes before the first call.

| Program | Calls | Last call | Error on sintranx | Lane 2 | Owner |
|---|---|---|---|---|---|
| ACCOUN-SERV-PROG | 3 | 214B | ERROR 24 AT 67402 PRIVILEGED INSTRUCTION | the same (214b-205b-lane2-2026-12-17.md) | - |
| DEBUGGER | 1 | 205B | ERROR 14 AT 7 OUTSIDE SEGMENT BOUNDS | the same (core round 32) | - |
| DEBUGGER-F01 | 1 | 205B | ERROR 14 AT 7 OUTSIDE SEGMENT BOUNDS | the same (core round 32) | - |
| COS-COSP-VSX-E02 | 5 | 142B | ERROR 00 AT 10261 ILLEGAL MONITOR CALL | XMSG 200B XFPRV row above | XMSG lane |
| COS-FSART-E02 | 5 | 142B | ERROR 00 AT 20474 ILLEGAL MONITOR CALL | not shown | MON lane low (142B; COSMOS) |
| XMSG-XROUT-L03 | 2 | 142B | ERROR 00 AT 21661 ILLEGAL MONITOR CALL | not shown | MON lane low (142B; XMSG) |
| UE-PSERVER-C03 | 162 | 105B | ERROR 00 AT 146252 ILLEGAL MONITOR CALL | not shown | MON lane low (105B) |
| TCPP-D02 | 92 | 125B | ERROR 00 AT 102321 ILLEGAL MONITOR CALL | the same | - |
| DMAC-1915E | 28 | 1B | ERROR 24 AT 126311 ILLEGAL INSTRUCTION | - | question 32 |
| COP-VERIFY-H00 | 0 | - | ERROR 24 AT 11512 PRIVILEGED INSTRUCTION | two notes disagree | lane B |
| FILE-MAN-EN-C00, F32-MAC-1628C, COS-TADADM, FLOPP-TO-WIN-E00, FLOPPY-FU-1986F, FLOPPY-MON-H01, MCOPY-HP-1650G, WINCH-TO-FLO-E00, DS-BDSEG-D04, DS-DDSEG-D04 | 0 | - | ERROR 24 PRIVILEGED INSTRUCTION, each at its own address | the same address | - |
| BM-FILERE-B02, TEST-REAL | 0 | - | FREE SEGMENT NOT FOUND | the same | - |

So none of the 22 ends at a call of 200B or above that differs from lane 2: the three with a 200B+ last call
(214B, 205B twice) end the same on lane 2. The open ones are 142B and 105B (sent to MON lane low) and COP-VERIFY-H00
(lane B).

## Round 47b: the 86 "prints nothing" rows by their last calls (MON lane high, 2026-12-22)

From each row's round 47b call log (`~/ts47b-work/mon-logs/*/<program>-20261222-*.LOG`, the last three `#` lines).

| Group (last calls) | Rows | Programs | Lane 2 | Owner |
|---|---|---|---|---|
| The 34B/33B/27B/323B loop (about 190 calls, broken by the 60 s wait) | 51 | BA-SEG1-D04, the BG-PR/BG-UI, DRAW, DS-SEG, IR, OR (7), PG (6), WP (5), UE-MEUTIL and UE-PMAN-EXT sets, FILE-MAN-PRI-B00, FM-SIN-NO-C00, ID-UTIL-B04N, NCALC-S2-SW-D03, OEB-FIRE2-EN-A00, OEC-EDIT-A00, OES-NEXT-A00, OWS-MAIN/UTIL-B00, PLANC-100-B-I01, SSY-PSHA/SECO-A05, TF-UTIL-N09, TLX-RP1-B00, DB-SEGMENT-D | most already measured silent on lane 2 (the M129 row above) | M129, question 12 |
| 322B not found, then 0B | 1 | UE-MEMAIN-NO-B01 (322B 'UEMUNO'': P+1 177777B, then exit) | SAME: prints nothing, back at @ (application lane, `~/app-ue/logs-73`, above) | MON lane high: done |
| 215B many times, then 0B | 2 | UE-RENAME-A01, UEER-RENAME-D00 (299 calls) | SAME: UE-RENAME-A01 in logs-73; UEER-RENAME-D00 in the "Same as lane 2" row above | MON lane high: done |
| 220B then 262B, ESC | 2 | DS-BSSEG-D04, DS-DSSEG-D04 | DS-BSSEG-D04 SAME: lane B's lane-2 trace `~/laneB-keep/lb-DS-BSSEG-D04-guest-mon-trace.txt` (read 2026-12-22) has the same loop at the same return addresses as sintranx's round 47b log: 220B at 163676B (38 053 calls, P+1 error 21B), then 262B at 102062B (skip, D 13B, T 2601B), 34B at 073367B, 33B at 073507B, 6 343 rounds until lane B's ESC; nothing printed. DS-DSSEG-D04 SAME (MON lane high on lane 2, 2026-12-22, LOAD-BINARY as SYSTEM, 60 s, then ESC: `USER BREAK AT 2176B`): the same loop as sintranx at the same return addresses, 220B at 164440B (45 326 calls, P+1 error 21B), 262B at 102624B (skip, D 13B), 34B at 074131B, 33B at 074251B, 7 561 rounds; nothing printed | MON lane high: done |
| 312B and 317B, then 0B | 1 | UE-RUN-NO-B02 | SAME on terminal 39 (application lane, logs-75, above) | MON lane high: done |
| 34B 312B 33B, then 0B | 1 | PICDISP-04 (4 calls) | SAME (logs-73, above) | MON lane high: done |
| 34B/312B/33B loop (151 000 calls) | 3 | COS-FA-SERV-E04, INST-BG-500-C02, INSTALL-TLX-B01 | SAME: INSTALL-TLX-B01 and INST-BG-500-C02 print nothing on lane 2 and break on ESC (rows above); COS-FA-SERV-E04 is a server, silent on lane 2 too (round 5) | MON lane high: done |
| 267B waits | 1 | VISI-SERVER-A05 | in the waits row above | - |
| 263B 16B, then 65B ends | 2 | UE-FUNC-NO-B01, UE-PMAN-NO-B00 | not shown | MON lane low (65B) |
| 143B 43B 0B | 3 | BG-RAST-C04, MAKEDRL-F02, Z | not shown | MON lane low |
| 2B/1B at the end, or waiting in 1B | 9 | DS-SUBSTITUTE, TELEFIX-A-TRAN-C, TELEFIX-A-RECE-C, TCCOM, CC-COM-100, NFS-FSTAD-A00, XBU0001R, XMSG-FIDO-L03, TELNET-SERV-B05 | not shown | MON lane low (XMSG and network ones skipped) |
| 104B at the end | 2 | COS-XFTRA-E02, FTP-SERVER-C07 | not shown | network / XMSG |
| one call or none | 7 | ACCRT-F00 (134B), WERRA-TEXT-PROC (34B), X25-CLEAR-C00 (151B), DB-GRAFS, FILE-EXTRACT, FMAC-1920C, XMSG-KERNEL-L03 | not shown | MON lane low; X25 and XMSG skipped |
| 13B 263B 16B | 1 | UE-LOGIN-NO-B00 | parts on the terminal (row above) | - |

## Stops by name at calls of 200B and up, ranked by programs (MON lane high, 2026-12-22)

From round 48 (`~/ts48-work/res-r48-*.json`, every `[STOP]` line, read by the core lane: none at 200B or above) and
every call log of the application table (`~/app-ue/logs-*`, the `[STOP]` lines joined, the first call number taken,
XMSG 200B left out). A program is counted once per stop text.

| Call | Programs | Status now |
|---|---|---|
| 321B function 7 after a program that ended neither by 0B, 65B nor a user break | 7 (210733C00-IN, CONNECT-TO and others; last in logs-67) | built, ndmonlib 2669437 (BUGS M42) |
| 315B function 12B (create a temporary LAMU), with 0 6 272B and 0 1 100B | 2: TELNET-SERV-B05, XBU0001R (logs-55, both network) | open. Carved (BUGS M135): it needs physical pages handed out and the program's page table filled for the LAMU. What MON 61B function 5 answers (500B on lane 2) is not read. Next: carve FIXC5 |
| 257B on a file opened with an access other than 0 | 2: BG-UI0-EN-C04, DS-SUPPORT-D04 (logs-44) | gone in round 48 (core lane) |
| 317B MODE | 1: CAT-CAT5-B06 (logs-59) | gone: on logs-86 its 317B goes on (ndmonlib da7ae35) |
| 412B on a file flagged ndfs.parity | 1: LINKER-B01 (logs-58) | gone: on logs-86 it runs to its 0B with no stop |

## Calls of 200B and up the programs use that were not VALIDATED (MON lane high, 2026-12-22)

From the call logs of the 9 compiler chains and the application table (~/app-ue/logs-*): every call of 200B and up that a program makes, counted by programs, with its status in ndmonlib's registry. ndmonlib's rule for VALIDATED (docs/mon-catalogue.md): a test names the call, no open M heading in BUGS.md names it, and no variant row is neither built nor stopping. On top of that rule, each call was checked case by case: do lane-2 measurements back every case that the logs show the programs hitting? 9 of the 61 call and CPU pairs were VALIDATED before.

Made VALIDATED (ndmonlib e2a63d5, 0bf16b8, 2416b62; the second batch c0b19a1, 689aa6a, 95cbb76):

| Call | Programs | Cases the programs hit | Lane-2 evidence |
|---|---|---|---|
| 245B ND-100 | 1 (INST-BASY-I05) | name index T 0 to 24B | MB9B to MB9E; new probe M2NE for 5 to 7 and 12B to 17B: skip, 14 words of 0, the same as sintranx |
| 310B ND-100 | 8 | T 44B, the own terminal by its device number | MONQX, MONQZ; new probe M2OT run on terminal 47B: T 47B gives the same as T 1 |
| 313B ND-100/ND-500 | 1 (LED-NEW) | the own terminal by number | IBSTA, MC23, M2OT. A fault was fixed: the ND-100 path stopped on the own terminal's number |
| 422B ND-500 | 7 | segment 0 (the system picks) and 400B | G42A, G42C, M2G42. With no host allocator the call now stops by name instead of giving error -1 |
| 322B ND-100 | 22 | names that have a segment (NOTIS, IR, DS) | MONSG to MONSG5 |
| 206B ND-100 | 2 | EnDisFlag 1 with Flag 3, with and without a termination defined | MB8B, TRM2 |
| 213B ND-100 | 4 | PACK-ONE:USER, USER | MONFH |
| 243B ND-100 | 1 | ND-10624A (026B) | MONFI |
| 255B ND-100 | 1 (PO-STOP-D02) | T 7 and T 5 on 2240B | MPIO |
| 257B ND-100 | 20 | no file 056B, not open 255B; a type, the own user or a shortened part in the name; SYSTEM's file asked by another user | MONQA (test added); M2QT, M2QU (ndmonlib 77c8f65, BUGS M185); round 52's XIN0001U-A00 on UE-ERMSG--C:ERR, two of SYSTEM's files none open: 057B AMBIGUOUS FILE NAME (probe M2QV as LANE2; ndmonlib 34025a6) |
| 242B ND-100 | 14 | A 47B: skip, A 0 | MONUS (test added) |
| 230B ND-100 | 9 | T 1 and 60000B | ELOCA; new probe M2EU: T 60000B gives P+1, A 33B |
| 504B ND-500 | 8 | device 1 (own terminal), device 0 | the lane-2 compiler check (NC-A06 output the same line by line), DEV505 (test added) |
| 332B ND-100 | 6 | functions 1 and 2, T 1; T the own terminal by number (SNA-3270-SW-C032, round 53: A 1, T 53B on terminal 43) | TLINA (test added); new probe M2TL on terminal 39 (47B): T 47B with functions 1, 2, 0 gives the skip, A 0, as T 1 (ndmonlib 44da822); T 44B, another terminal, P+1 with 5B, one case, still stops |
| 277B ND-100 | 3 | T 1 | LOCFA (test added) |
| 260B ND-100 | 2 | A 100B, T 1 | USCNA; new probe M2EU: P+1, 240B |
| 413B ND-500 | 1 (CAT-CAT5-B06) | the file and the segment 412B gave | new probe M2G43: normal return, error 0, the segment free again. Cases not measured now stop by name instead of made-up error numbers |
| 307B ND-100 | 6 | own terminal by number (44B), IOFlag 0, flag 0 and 1 | MC27, MONTW; BUGS M17 closed by new probes M2NW, M2NX, M2NV: IOFlag 1 and 2 keep nothing for output and leave input as it was (ndmonlib 3637184) |

Still not VALIDATED. Each has an open BUGS heading in ndmonlib or no test, so the rule itself fails; nothing was measured for these this round:

| Call | Programs | Why not |
|---|---|---|
| 321B ND-100 | 115 | used forms proven and tested (2026-12-22): ND-100 functions 1 to 7, all as SYSTEM, skip; function 4 with a bit-1 word 312B (UE-RUN-NO-B02, OEB-BCKUP; M2G32); ND-500 function 1 from NC-A06, LED-NEW, LED-FORTRAN (M42). The function-7 stops in the logs are from logs-1 to logs-28, before 2669437. M42 open for ND-500 functions 3 to 8 and a terminal with a user on it, neither used |
| 323B ND-100 | 80 | NOT proven. Every call (WP, PG, FILE-MAN, OWS, NOTIS and others, thousands each) is a reentrant overlay. M45's area page the segment has no page for measured (probe M2SP: it reads the swap copy, the program goes on) and built, ndmonlib bb40d53. Open: the rest of a page a first call leaves out of its areas (M139, a few words read; nd100x gives 0 where lane 2 gives the terminal's last swap copy, nd100x's side); how long ESCAPE stays off (M129, waits on question 43) |
| 263B ND-100 | 53 | ND-100 forms proven and tested (2026-12-22): device 1, own terminal 44B, 60B, open files 100B and 102B (MONQK, M2DT, M2DU). ND-500 files 101B-103B (G263). ND-500 terminals 44B and 47B by number, IOFlag 0 and 1: type 1, 5B (probe G2DT on the console; ndmonlib 4f30954). From an ND-500 program on terminal 39 (47B; lane 2's telnet offers 39, 48-50, not 44B): its own number 47B, 44B and device 1, IOFlag 0 and 1, all type 1, 5B (G2DT2.cmds; ndmonlib test rows). Terminal 44B itself could not be reached on lane 2. M157 open for device 1 on an MTAD line, not used (the programs run on 44B) |
| 214B ND-100 | 45 | used forms proven and tested (2026-12-22): 100 of 101 calls X 0, one X 20B, a user there: skip with the name (MONUX). M62 open for a remote user, M3 for PLANC-500 forms, neither used |
| 241B ND-100 | 16 | used form proven and tested (2026-12-22): every call is SYSTEM to SYSTEM, the project password at the name's own text (T = X): skip, A 2 (MONUS, MONNP; test_sessions "T the name's own text"). M105 open for accounting started, not used |
| 221B ND-100 | 14 | used forms proven and tested (2026-12-22): (SYSTEM)name:TYPE with start word 0 and 0 to 107B pages, indexed or contiguous (ALC1, ALC2, MONPW, QC4-QC8; M221 03); ND-500 NC-A06, XAPN2 the same. No call gives a start page (M118). M23's open points are 50B's |
| 336B ND-100 | 10 | used forms proven and tested (2026-12-22): function 12B on a 7-bit line 356B, also from the ND-500 (LINKER-B01; G336P, MONIF, MONIG); S3-CONFIG devices 2206B, 2207B (MONNA); RSH-CLIEN, TCPIP-MONITOR function 2B device 0 (MONNB, network programs). M66 open for functions no program uses |
| 347B ND-100 | 8 | used form proven and tested: T 1 with no NUCLEUS server, A 101025B at P+1 (R21B; test_mon_handlers). All 8 programs are TCP-IP (FINGER, ECHO*, TCCOM, FTP, TELNET, TCPIP-MONITOR): with the server running is network, parked |
| 220B ND-100 | 8 | used forms proven and built: names of 0 words give 021B (M156, probes MDSB, M2ZN); (NOTIS)NOTIS-DS:INIT opens (M95, MONDA, MONDB); the owner on its own files answers as 50B (MONDA as LANE2, DOP2, 2026-12-22). Open in M156: the DS-BSSEG-D04 loop run as NOTIS |
| 327B ND-100 | 6 | used forms proven and built (2026-12-22): function 1 on an open file (skip), on 0 (132B), on 1 and 73B (133B, lane B MF327); function 2 on 1 and 2 (133B, MONWA, MONWB); ND-500 function 3 on an open file (the full name, MC23). M103 stays open for 152B, 250B and 254B only |
| 302B, 303B ND-100 | 5 | used forms proven and built (2026-12-22): from a background program on its terminal, skip with A 0 for any A D T X (ELOFA, lane 2, terminal 1; the programs run on terminals 1, 36, 42 and 51, and NPL ELON and ELOFF work on the own terminal with no terminal number in them); an ESCAPE typed in between ends the program at 302B (M2EL). Tests in test_sessions. M83 open for the kept LOCAL and the unmeasured cases; M66 is 336B function 303B, not this call |
| 250B ND-100 | 5 | used form proven and built: X SYSTEM gives skip, A 0, T 0, D and X as loaded (MONWA, MONWD; BUGS M104). M104 open for other directories, odd names and the ND-500 form, none used |
| 215B ND-100 | 5 | used forms proven and built (2026-12-22): every call in the logs (UE-INSTALL-C01, UE-INSTALL-C, UE-RENAME-A01, UEER-RENAME-D00, INST-BASY-I05) got the skip with the 64-byte entry, 305B for an index too large or 247B for an unused entry, all measured as SYSTEM (MONWE, MONWH, MOTHU; BUGS M108); none stopped. M108 open for directory above 1 and the ND-500 form, not used |
| 267B ND-100 | 5 | used forms proven and built (2026-12-22): (0,2) and (0,1) back at P+1 with A 0 (MONTO, M2TU); (5,2) 5 s and (24B,2) 20 s (lane B, probe LBTU; ndmonlib 65344bc); (1,3) one minute (M2TU); (1,4) one hour: back at P+1 after 180000 basic units of 20 ms by the machine's own clock (probe M2T4; ndmonlib 8f98d33), so VISI-SERVER-A05's (77777B,4) is 32767 hours; on lane 2 that hour took between 82 and 90 minutes of wall-clock time, so the lane-2 clock runs slow over long waits (question 43); waits ended by an XMSG message (M89). Tests in test_mon_handlers. M84 and M68 open for cases not used |
| 412B ND-500 | 4 | used forms proven and built (2026-12-22): CAT-CAT5-B06, LINKER-B01, LED-NEW, LED-FORTRAN-A01 call it with segment 0 and access types 0 to 3 and get the next free segment with no error (G42A-G42C, M2G41). M182 open: what a program then reads through the segment (no probe can read it yet) |
| 343B ND-100 | 4 | used forms proven and built (2026-12-22): S3-CONFIG-E01, S3CFG-COPY, UE-CH-LAMU, UE-CH-LAMU-C00, all as SYSTEM (the logs say so), get skip or 3201B past the last descriptor entry, as measured as SYSTEM (MONIE, MONMA). M67 open for writes, live counts and array elements, not used |
| 244B ND-100 | 4 | used forms proven and built: DS-SERVICE-D04, INST-BASY-I05, UE-INSTALL-C, UE-INSTALL-C01, all as SYSTEM (the logs say so), directory 0, skip with the entry (MONWE e, f; MONRH, MONRI). Tests in test_mon_handlers |
| 274B ND-100 | 4 | used forms proven and built (2026-12-22): (SYSTEM)FLOPPY-4, MAG-TAPE-0, MAG-TAPE-4 056B; SSY-SERVER-A05 (ND-OPERATIONS)SSY-SYSF-A05:DATA 073B, a user with no pages, as (RT) on lane 2 (M2FI); MFIX for the other user forms. Tests in test_mon_handlers |
| 227B ND-100 | 3 | used forms proven and built (2026-12-22): A 33B (ELOCB) and A 66433B, local character 155B, P+1 with A T kept, also as a user other than SYSTEM (M2EC as LANE2; ERFAR-S runs once as UTILITY). Tests in test_sessions |
| 300B ND-100 | 3 | used forms proven and tested (2026-12-22, ndmonlib 59aaefc, test_sessions): open M133, M84 for parts no program uses. Measured as LANE2 (probe EUSLA, run EUW2): skip, A 0; an ESCAPE goes to the handler with A 4, T 4214, X 44, L 177777B and D the program's own, as SYSTEM |
| 334B ND-100 | 2 | used forms proven and tested (2026-12-22): XCL001FD asks 424B and STIN-CONFIG 56B, both as SYSTEM; the texts and apostrophe as lane 2 wrote them (MONGA, MON3H, MON3I; test_mon_handlers). M30 open for the bytes after the apostrophe (whether these programs read them was not checked), M47 for 7600B-7604B and the ND-500 form |
| 315B ND-100 | 2 | open M135, M116 (network, parked). Round 52's OR-MAIN-EN-C00 form, function 4 on LAMU 133B with 0 36153B: 271B at P+1 (probe M2LA as SYSTEM, with 133B 0 0 271B, 133B 1 36153B 274B, LAMU 3 276B); built, ndmonlib 29049d1 |
| 325B ND-100 | 2 | used forms proven and tested (2026-12-22): MULTI-FUNCTION masks 0, JEC-B00 -1, both as SYSTEM outside a job: P+1 with A 0 (MONLA l, o). M115 open for the call inside or after a job, not used |
| 254B ND-100 | 2 | used form proven and tested (2026-12-22, ndmonlib 59aaefc): A 1, D 23337B as LANE2 the same as SYSTEM (probe MONWD, run EUW2). M104, M103 open for other error devices and the ND-500 form, none used |
| 237B ND-100 | 2 | open M105. (NOPG)SSY-SYSF-A05:DATA, a user with no pages, gives 073B and (RONNY)ZZNOFIL 056B (probe M2SA); test in test_mon_handlers (ndmonlib 334abbb) |
| 205B, 331B, 342B ND-100 | 2, 1, 1 | used forms proven (2026-12-22): 205B every call T 0, function 0 GETDSEG (DEBUGGER, DEBUGGER-F01, LOAD-BINARY; lane 2 round 28); 331B ER-S3WD-MANA-D01 function 17B with 2 words, skip A 0 (ndmonlib 1495fd0; the 106160B in the logs is older); 342B UE-ST-LAMU-C01 ILLEGAL MONITOR CALL, the program ends, as lane 2 (test_mon_handlers). M113 open for the other DIMIR and 205B functions, not used |

Not counted: 200B (XMSG). The ND-500 rows of 221B, 263B, 321B, 327B and 336B are the same calls as the ND-100 rows above, with the same open headings.

## What the manuals say

- Standard users (SINTRAN III System Supervisor, ND-30.003.7, table 5 "Standard SINTRAN user areas", manual page 149): BPUN-FILES (ND applications of type :BPUN), FLOPPY-USER, PROGRAM-FILES (applications of type :PROG), RT, SCRATCH, SYSTEM ("SINTRAN and other important system files"), UTILITY ("ordinary ND software applications and software closely integrated with SINTRAN"); on ND-500 also DOMAINS and N502-MICRO-TEST. Large products get their own user, the manual names USER-ENVIRONMENT and NOTIS.
- A file named without a user is looked for under the current user, then under user SYSTEM (SINTRAN III Reference Manual ND-60.128.5, page 441; the same rule for ND-500 domains in ND-60.136.04A). Nothing else is searched. A program kept under UTILITY, BPUN-FILES or a product user is therefore NOT found by its bare name on a real SINTRAN: it is run by its full name, e.g. `@(UTILITY)XMSG-FIDO-L03`, or made a command with DUMP-REENTRANT. sintranx does the same lookup (own user, then SYSTEM); the plan does not add a search path that SINTRAN does not have.
- Installers copy to SYSTEM unless told otherwise ("If the files should be copied to user SYSTEM, type CR, otherwise type user name.", NDInsight Installation/Software/ND-10609/README.md). The subsystem package names BPUN-FILES as the standard user for :BPUN files (NDInsight Installation/OS/SUBSYSTEM/210400B_Subsystem_Package_II.md).

## Lane C, rounds 2 and 3 (2026-12-14)

**Round 2 (evidence `~/lc2-work`, transcripts read):**

- The 51 hardware-test :BPUNs: the three that differed (CACHE-2063D, MAIN-GRAFS, ND500-MONITOR) run again on lane 2
  with 240 s waits (`l2-c`, `l2-d`): same as sintranx, see round 10 below.
- The registers a program starts with (ndmonlib BUGS M99, ffc1fdf), probes REGSA (prints X T A D L B) and REGSW
  (sets them, then loops) on lane 2 as SYSTEM (`l2-regsa`, `l2-regsw`): after a log-in 000042 000001 000000 026125
  027034 144200 twice; after an ESCAPE stop the stopped program's own registers; after an error end 000040 000001
  000000 026125 027043 144200. sintranx gives all zeros in those three cases.
- ZFILL (`l2-zfill`): a probe that stores 0 in every word from 200B to 124630B (below BACKGAMMON's load range), then
  MON 0, built and run on lane 2 (it ends at @). It is the test for G7.

**Round 3, M99 carved in the L07 resident code** (`resident/SINTRAN-DATA_commoncode.dis` and `re/003-S3CP.dis` of
the NDInsight L-VSX-500 carve; all numbers octal):

- The program start (S3CP RECOVER, then resident 013637/013641, which jumps to 014220 with A = the start
  address): `014220 LDX 37` gives X = M[014257] = 144330, `014221 STA ,X 0` stores the start address in word 0;
  014222-014233 set or clear bit 0 of word 6. Nothing else of the block is written there. [byte]
- So 144330-144337 is a register block P X T A D L S B (word 6 = the status word, as DSREG = 6 in the symbol
  list), and the program's X T A D L B are what that block held before the start [inferred from the measured
  registers; the instruction that loads the block into the CPU is not read].
- Writers of 144330 found (the pool word 144330 is at 002230, 013225, 014257, 017130 in the resident code and
  at 8 places in S3CP):
  - XEROP 002165 and ESCOP 002170: M[144205] := X, then `002175 SRB 10` stores the level-1 registers into
    144330, then word 1 (X) := M[144205]. [byte] This is the ESCAPE case: the stopped program's own registers.
  - 017057-017061: `LRB` from X = B+7 (words 7-16 of the record in B; that these are ZPREG..ZBREG, the registers saved at
    the program's monitor call, is inferred from the symbol values ZPREG = 7 .. ZBREG = 16), then `SRB 40` into 144330 = M[017130], when word 22 of the record X points at
    is 2. [byte for the instructions; who runs 017044-017061, and when, is not read]
  - That this copy runs after a log-in and after an error end, while the background program waits in S3CP TCI's
    MON 1 (027063), would give exactly the measured values (L 027034 or 027043, T 1 from `SAT 1`, B 144200):
    GUESS, NOT VALIDATED.
- S3CP 042300-042310 does the same copy: X = 144457 (042406), `LRB`, X = 144330 (042407), `SRB 40`, then
  word 22 of a record := 2. 144450 is also the B that resident 013172 sets, so 144457 = 144450 + 7. [byte; who
  enters 042300 is not read]
- Built (ndmonlib 7cbdefb, nd500x 5db76ed, nd100x c84a9a1): the ESCAPE case. When an ESCAPE stops an ND-100
  program (USER BREAK in a wait, or the host's stop flag), nd100x passes the CPU's P X T A D L S B to
  `mon_nd100_escape_registers`, and the next program of the terminal starts with them. Tests in ndmonlib
  test_command_files and nd100x test_run_end failed first. ctest: ndmonlib Debug and Release -Werror 54 of 54
  (3 skipped), nd500x 106 of 106, nd100x 134 of 134. The sintranx pin is not moved yet (lane B's files).
- Still stopped by name: after a log-in and after an error end, the block holds S3CP's own registers at TCI.
  sintranx's @ prompt is not the real S3CP, so those values do not exist there, and sintranx still gives 0.
  Who runs 017044-017061 and 042300, and when, is not read.

**Round 3, PLANC-100-C AMBIGUOUS FILE NAME** (`~/lc3-work/p100c.*`, monitor-call log read): the program's first
call is MON 50B OpenFile of `PLANC-100'` with type `PROG'`, answered 057B. The test root's SYSTEM holds
PLANC-100-A-I01, PLANC-100-B-I01 and PLANC-100-C, and all three fit the abbreviation PLANC-100 (S3FS COMPS, with
no exact match), so 057B follows from ndmonlib's carved rule. The lane-2 pack (`ND5000.IMG`) holds none of the
three, so round 7's lane-2 run did not have the same files. The lane-2 run with all three in SYSTEM
(`~/lc3-work/l2-p100c`) was queued on the lane-2 lock and had not run when the round ended. Whether real SINTRAN
also answers 057B there is not measured. No change made.

**Round 3, G7 BACKGAMMON:** the lane-2 run BACKGAMMON, then PZFILL, then BACKGAMMON again (`~/lc3-work/l2-bg`)
was queued on the lane-2 lock and had not run when the round ended. The trace comparison waits for it.

## Second MON lane round 5: three rows of round 12's one-each list (2026-12-14)

Details: `monb5-2026-12-14.md` (same folder).

- **TELNET-SERV-B05, 315B function 12B.** On lane 2, run as its own user TCP-IP, the call gives error 25B
  (YOU ARE NOT AUTHORIZED TO DO THIS). The program prints `TN: MtResMb : 000025B: You are not authorized to do this`
  and `--- TELNET-SERVER ABORTED ---`, then ends. As SYSTEM the same call got the memory that question 4 is about (round 4). ndmonlib
  a616f0e builds the TCP-IP answer (fixed in f9aea13 and 9efab49). It is not in a sintranx build yet: the pins have
  not been moved, so the row has not been run again.
- **BACKUP-H06, 64B code 33712B.** Already measured and built by lane B (ndmonlib f60800b). The current sintranx pin
  has it.
- **UE-FUNC-C03, server UEXPM.** The server is the RT program UEXPS, made from UE-PSERVER-C03 by the installer's
  `(USER-ENVIRONMENT)UE-LOAD:MODE` (RT-LOADER) and started with `@UE-FUNC-C START` after XMSG is started. The owner's
  root has the two programs, but not the floppy's bytes. It has none of the installed parts: no UE-LOAD:MODE, no
  UEXPS, no :CONF texts in the programs. To be done: install User Environment C03 from ND-disk-00049 and 00050, or
  do the installer's steps by hand. This needs WRITE-SEGMENT in the RT loader, which is not built.

## Round 15: the owner's build a1dcff7, every row again, TELNET-SERV-B05, ADA-INST-DD-A00 (2026-12-14)

**The owner's build: sintranx a1dcff7** (the XMSG lane's pin move: ndmonlib 3539f0c, nd100x 71bf674, which carries
ndmonlib 738e340 and nd500x c806cc7; its CI build run 49237905161 green on Linux, macOS and Windows). Built Release from a
fresh clone of the pushed commit with its submodules (`~/ts15-work/src-a1dcff7`) into
`~/sintranx-test/build-20261214-r15x`; the build records `sx_build_dirty = 0`. Lane B's move (LOGOUT shell fix,
ndmonlib 7be7442) was not pushed in time for this round. The owner's root was copied first to
`~/sintranx-test/root-backup-20261214-r15`. The full run below, on root copies with no `link` entry, was the smoke
test; after it, with no test sintranx running (pgrep), start.sh was pointed at `build-20261214-r15x` (backup
`start.sh.20261214-r15.bak`). The root's XMSG settings still have no `link` entry.

**Every row again.** The 253 rows of round 14, the same runner and counting rule (`~/ts15-evidence/scripts`,
`full.sh <binary> <tag>`, `compare.py`). Results `~/ts15-evidence/res-x-1.json`, `res-x-2.json`, stop texts
`stops-x.tsv`, rows that changed `cmp-x.txt`, the "prints nothing" rows `prints-nothing-x.tsv`. Counts: top of
this page. 12 rows changed, all phase 5:

| Program (user) | db05bfc | a1dcff7 |
|---|---|---|
| FONTLOAD (SYSTEM) | 70B APPEND-SPOOLING-FILE | starts: the Xerox printer start text, "Sl} p} RETURN f|r att forts{tta." |
| UE-LOGIN-C03 (SYSTEM) | 70B LOGOUT | starts: asks for the terminal type |
| PC-FT-B00 (UTILITY) | 200B XFCLS of port 0 | starts: prints "NO ROUTINEERROR HANDLER, ERRETURN=041677B", not compared with lane 2 |
| PICDISP-07/08/09 (SYSTEM) | 120B | stops on a file: "PICD07:  Open error of NORA-07:NORA", NO SUCH FILE NAME (question 15) |
| UE-FUNC-NO-B01, UE-PMAN-NO-B00 (SYSTEM) | 65B error 10066B | prints nothing |
| UE-PSERVER-C03 (SYSTEM) | 105B | "Cannot open the error message file: UE-ERMSG-EN-D:ERR", ERROR 00 AT 146252; ILLEGAL MONITOR CALL 105; not compared with lane 2 |
| IDB-XREF (SYSTEM) | 200B XFGET | a part not built, later: 200B XROUT, "a letter of 30 bytes whose length field says more" |
| INST-BASY-I05 (SYSTEM) | 70B LIST-DIRECTORIES-ENTERED | a part not built, later: MON 245B |
| UE-INST-C07 (SYSTEM) | 70B LIST-DIRECTORIES-ENTERED | the same command, a later form (`LIST-DIRECTORIES-ENTERED,,UE-INST-ERMSG-C:TEMP`) |

Two of the new "starts" run on lane 2 as SYSTEM with the same keys (name, 10 s, HELP, ESCAPE; `~/ts15-evidence/lane2-*`):
FONTLOAD gives the same text and USER BREAK AT 32100B on both. UE-LOGIN-C03 gives the same terminal-type list and
"This terminal type is unknown"; after ESCAPE they part: sintranx prints "Status: The user input 'ESC' when prompted
for her/his terminal type" and logs the terminal out (--EXIT--, @); lane 2 prints NO SUCH FILE NAME, NO FILE OPEN WITH
THIS NUMBER, "Status: 'DDBTABLES-E'    :VTM' FILE DOES NOT EXIST", unreadable bytes and asks for SYSTEM's password
for the menu system. The owner's root has `SYSTEM/DDBTABLES-E.VTM` and the pack has not. Lane B round 10
(`lane-b-round10-2026-12-14.md` section 4) put that file on the pack and got the same lane-2 text, including the
FILE DOES NOT EXIST line, so the missing file is not why the two differ; which file lane 2 fails to find is not known.

Rows round 14 listed as "not in db05bfc yet": UE-PSERVER-C03, PC-FT-B00 and IDB-XREF are in the table above.
OEB-BCKUP-A00 still stops at MON 6B and SSY-SERVER-A05 at 232B; their fixes are in ndmonlib (6B in 9135d1f) but not in
a1dcff7. UE-MENU-C00 still stops at 70B 'UE-RUN'. ERFAR-S and TO-B06 stay on question 9.

**TELNET-SERV-B05 prints nothing (item 3).** Bisected between round 14's two builds: sintranx db05bfc's tree built
with only the ndmonlib folder changed (`SX_NDMONLIB_DIR`), at a616f0e and at 8cad3a7 (`~/ts15-work/build-ndm-*`).
At 19a3bfb (sintranx 520a0d7) the program stopped at 315B; at a616f0e it already prints nothing, as on db05bfc. So
the commit is ndmonlib a616f0e (315B function 12B answers 25B for a user other than SYSTEM), which is right: the
program now goes on. Its MON log (`~/ts15-evidence/bisect/`) shows what it does next: about 90 MON 2B OutByte calls
to device 2 (the error device) carrying "TN: MtResMb : 000025B: You are not authorized to do this" and
"--- TELNET-SERVER ABORTED ---", then 104B and 134B, which gives USER BREAK AT 12231B. The second MON lane measured
(`monb8-2026-12-14.md` section 1) that on lane 2 device-2 text of a program on another terminal goes to terminal 1, the
console, and not to the program's own terminal; and USER BREAK AT 12231B was seen on lane 2 too (round 5). So on
the user's own terminal sintranx gives what lane 2 gives; that sintranx shows the console text nowhere is
question 20. Sent to the second MON lane.

**ADA-INST-DD-A00, MON 206B (item 5).** sintranx db05bfc and a1dcff7: "Initialising....." and then MON 206B
TerminationHandling not built, at P=052262 with A=62B D=152B T=2. Lane 2, as SYSTEM on terminal 1, the program put on
the pack (`~/ts15-evidence/lane2-ada1/`): "Initialising.....", `"(ADA-COMMON)ADA-INST-DD-A00:PROG"`, NO SUCH USER NAME
IN MAIN DIRECTORY, then @. Neither the pack nor the owner's root has a user ADA-COMMON. Whether that line is
206B's own answer was not measured. Sent to MON lane 1, which passed it to the second MON lane; 206B is built
there in ndmonlib 2034c27, not in a1dcff7.

**The 13 rows with ERROR 24 PRIVILEGED or ILLEGAL INSTRUCTION, against lane 2** (the measurements of rounds 5, 6 and
13 on this page; the sintranx addresses are the same in a1dcff7 and 8efa9e9): 11 are the same at the same address
(ACCOUN-SERV-PROG, COS-TADADM, DS-BDSEG-D04, DS-DDSEG-D04, FILE-MAN-EN-C00, FLOPP-TO-WIN-E00, FLOPPY-FU-1986F,
FLOPPY-MON-H01, MCOPY-HP-1650G, WINCH-TO-FLO-E00, and COP-VERIFY-H00: round 6's lane-2 CHECKSUM ERROR is old; MON
lane 1 round 36 ran it again on lane 2 as SYSTEM and got ERROR 24 AT 11512, as sintranx, `mon36-lane2-2026-12-14.md`
section 1). 2 differ: F32-MAC-1628C (145316 against 145622), DMAC-1915E (ERROR 24 after HELP against nothing until
ESCAPE); lane C round 11 names the start registers (question 10) as a possible cause, NOT VALIDATED. Sent to lane C.

**The next owner's build: sintranx 8efa9e9** (lane B's move f10b9bf: ndmonlib 9135d1f, nd100x 326807b, the LOGOUT
shell fix; 8efa9e9 adds only a plan note; CI build run 49249239931 green). Built the same way into
`~/sintranx-test/build-20261214-r15` (`sx_build_dirty = 0`); all 253 rows again (`res-f-1.json`, `res-f-2.json`,
`stops-f.tsv`, `cmp-f.txt` in `~/ts15-evidence`). Then, with no sintranx on the owner's root (pgrep), start.sh was
pointed at it (backup `start.sh.20261214-r15b.bak`). 6 rows changed from a1dcff7:

| Program (user) | a1dcff7 | 8efa9e9 |
|---|---|---|
| ADA-INST-DD-A00 (SYSTEM) | MON 206B | past it; 70B `MODE (SYSTEM)X-COM-55:MODE,(SYSTEM)INSTALL-ADA:TEMP` not built |
| OEB-BCKUP-A00 (ND-OPERATIONS) | MON 6B | starts: asks for the terminal type |
| GRAFS:BPUN (SYSTEM) | MON 167B | "- STACK OVERFLOW - L=057327B", @ |
| SSY-SERVER-A05 (SYSTEM) | 232B | past it; 200B XFGST not built |
| COS-XFTRA-E02 (UTILITY) | 200B XSCRS | prints nothing; ESCAPE gives USER BREAK AT 57162B |
| INSTALL-UNIQ (SYSTEM) | 70B DELETE-USER-FILES | the same command, now "as SYSTEM with files matching" |

**Added to the owner's root (`~/sintranx-test/root/SYSTEM`), round 15**, with no sintranx on that root (pgrep), after
a backup copy `~/sintranx-test/root-backup-20261214-r15n`, nothing else changed (XMSG.json compared equal to the
backup, no `link` entry):

| File added | Bytes | MD5 | From |
|---|---|---|---|
| `NORA-07.NORA` | 21522 | 6cc4c1195391363d48bb41bda54bd8e5 | `(RT)NORA-07:NORA` |
| `NORA-08.NORA` | 21522 | 6cc4c1195391363d48bb41bda54bd8e5 | `(RT)NORA-08:NORA` |
| `NORA-09.NORA` | 13558 | 173a3e4356f58c20b73fd80ae3964cb2 | `(RT)NORA-09:NORA` |

Found by the second MON lane (`monb9-2026-12-14.md` section 5) on no floppy, only on the c3 disc images (the
disc-image fallback of the install rule). Extracted with ndtool (no parity change) from four images, the first archive's
`c3/2024/WD0-M.IMG` and `HDD/c3_2024_1.img` and the second archive's `SINTRAN-L/HDD/WD0-M.IMG` and
`RonnyTest/SINTRAN-M/HDD/WD0-M.IMG`: the same bytes on all four. Put in SYSTEM, where the root keeps the PICDISP
programs and the TAG-NAMES files of round 13. On 8efa9e9 PICDISP-07/08/09 (SYSTEM) then get past the open and print
"--- HDLC device reserved by another user. --- Waiting for device to be released", then stop at ReserveResource
(122B) "this device, part or wait flag was not measured" (07 at P=141424, A=155162 D=1 T=3). Sent to MON lane 1.

**DDBTABLES-C:VTM (PED-ENG-J, stops on a file):** question 23.

**The owner's build at the end of round 15: sintranx 5f24513** (the XMSG lane: ndmonlib 45a855d, nd100x 8be200e; CI
build run 49251043813 green). Built the same way into `~/sintranx-test/build-20261214-r15b` (`sx_build_dirty = 0`).
NOT every row was run on it, only the 11 XMSG rows (`~/ts15-evidence/res-xm.json`), with the NORA files in the root
copy: ID-TSSERVER-B03 (NOTIS) now starts (was XFGST); COS-COSP-VSX-E02 (UTILITY) now gives ERROR 00 AT 10261;
ILLEGAL MONITOR CALL 142 (was XFPRV); SSY-SERVER-A05 stops at XFGST "gave 0 ... not measured" (P=127201);
IDB-XREF and VISI-SERVER-A05 as on 8efa9e9; ECHOMA, FINGER and PC-FT-B00 start; COS-XFTRA-E02, NFS-FSTAD-A00 and
TCCOM print nothing. Then, with no sintranx on the owner's root (pgrep), start.sh was pointed at
`build-20261214-r15b` (backup `start.sh.20261214-r15c.bak`). The next round runs every row on it.

**The stops, ranked by programs blocked (sintranx a1dcff7):**

| # | What stops | Programs | Sent to |
|---|---|---|---|
| 1 | Files on no disc we have: round 14's 16 (TAG-NAMES-nn, PICASSO-DABAS:DATA, ACCOUNT-SER-PROG) and PICDISP-07/08/09 at NORA-nn:NORA (the NORA files were added after the run; those 3 now stop at 122B) | 19 | questions 7, 15 |
| 2 | ERROR 24 PRIVILEGED or ILLEGAL INSTRUCTION: 11 the same as lane 2, 2 differ | 13 (2 open) | lane C |
| 3 | NO SUCH SEGMENT NAME: NOTIS programs whose load files were not run in the root | 7 | core, question 12 |
| 4 | MON 60B from an ND-100 program (ND-500-MON-J, NFS-PLACE-FS/PC/PM-A00, SYSTEM-CONFIG) | 5 | MON lane 1, question 8 |
| 5 | XMSG 200B: XSCRS with no parameter 2 (COS-XFTRA-E02, VISI-SERVER-A05), XFGST (ID-TSSERVER-B03), XFPRV as UTILITY (COS-COSP-VSX-E02), XROUT letter length (IDB-XREF) | 5 | XMSG lane |
| 6 | CallCommand 70B: TERMINAL-STATUS (INSTALL-FH-C01), DELETE-USER-FILES (INSTALL-UNIQ), LIST-DIRECTORIES-ENTERED (UE-INST-C07), 'UE-RUN' (UE-MENU-C00) | 4 | lane B |
| 7 | ERROR 00 ILLEGAL MONITOR CALL: COS-FSART-E02 (142), XMSG-XROUT-L03 (142), TCPP-D02 (125, the same as lane 2), UE-PSERVER-C03 (105) | 4 | MON lane 1 |
| 8 | Two each: 44B GetUserEntry of UTILITY (ERFAR-S, TO-B06, question 9); ERROR 14 OUTSIDE SEGMENT BOUNDS (DEBUGGER, DEBUGGER-F01); FREE SEGMENT NOT FOUND (BM-FILERE-B02, TEST-REAL, the same as lane 2) | 6 | MON lane 1, core |

One each: MON 6B (OEB-BCKUP-A00, built in 9135d1f), MON 167B (GRAFS:BPUN), MON 206B (ADA-INST-DD-A00, built in
2034c27), MON 245B (INST-BASY-I05), 232B (SSY-SERVER-A05); the 200B and up went to the second MON lane, the rest to MON
lane 1. 88 rows print nothing (list sent to lane C).

## Round 14: the owner's build from a clean clone, every row again (2026-12-14)

**The owner's build: sintranx 520a0d7** (pins ndmonlib 19a3bfb, nd100x 94f2f2e; its CI build run 49221253008 and
docs run green). Built Release from a fresh clone of the pushed commit with its submodules (`~/ts14-work/src-520a0d7`),
into `~/sintranx-test/build-20261214-r14a`. The build records `sx_build_dirty = 0`, so no session's uncommitted
changes are in it. Round 13's `build-20261214-p13x` was built from the shared checkout and is no longer used.
Smoke test: three rows on a root copy with no `link` entry (MCP port 5897), all ran. After that, with no test sintranx
running (pgrep), start.sh was pointed at `build-20261214-r14a` (backup `start.sh.20261214-r14a.bak`).

**How the rows were run (the runner is kept with the evidence, `~/ts14-evidence/scripts/runner.py`; to repeat:
`rows.py`, then `full.sh <build folder> <tag>`, then `summary.py`).** Rows: the 253 of round 12's `resall.json`, each
as its round-12 user (`~/ts14-evidence/rows.tsv`). Two sintranx at a time (ports 5897 and 5898, checked free),
at most 15 rows per sintranx, each sintranx on a new copy of the owner's root (`link` checked absent before each start).
Each row: a new terminal, LOGOUT (a new terminal starts logged in as SYSTEM), ESCAPE, the user and an empty
password, the bare program name, HELP, ESCAPE; each step waits for 2.5 s with no output, at most 15 s.
No row got "waiting for an ND-100 machine", and none failed to log in.

**The counting rule** (the first that matches, on everything printed from the program name on; control bytes taken
out; cut at the first @ prompt, since HELP and ESCAPE after that went to @, not to the program):
1. `[STOP]`: stops at a part not built;
2. `ERROR nn AT`, ILLEGAL MONITOR CALL, PRIVILEGED or ILLEGAL INSTRUCTION, NO SUCH SEGMENT NAME, FREE SEGMENT NOT
   FOUND: SINTRAN error;
3. NO SUCH FILE NAME, FILE DOES NOT EXIST, ERROR IN FILE, file-error, Error when opening, printed BEFORE HELP was
   typed: stops on a file;
4. nothing but the echo, line ends, USER BREAK and @: prints nothing;
5. anything else: starts.

Results: `~/ts14-evidence/res-a-1.json`, `res-a-2.json`; every row with round 12 beside it: `rows14.md`; stop texts:
`stops-a.tsv`; monitor-call logs: `mon-logs/` (in round 15 only the logs of 2026-12-14 for rows this section and the stop lists name were kept). Counts: top of this page.

**What changed (27 rows):**

- Get past XMSG 200B now: TELNET-CLIEN-D01 and FTP-CLIEN-D01 end as on lane 2. ECHOMA, ECHOPL, ECHOUD, FINGER and
  FTP-SERVER-C07 give the same as lane 2 (XMSG lane, `xmsg-round3-lane2-2026-12-14.md`). TCCOM prints nothing and
  loops on MON 347B; lane 2 prints "Lastseq / thisseq = 999 -1" (ndmonlib BUGS M148).
- Ask "Available terminal types are:" (the root has no DEVICES.JSON, question 14) and stop at ESCAPE with USER BREAK:
  UE-RUN-C03, UE-FUNC-C03, UE-MEMAIN-C03, OEP-PERFO-A00 (was 60B), XIN0001U-A00, SNA-3270-SW-C032.
- NEW-SYSTEM starts: prints the system data and asks "Do you want to update the clock".
- PICDISP-07/08/09: past the open (the TAG-NAMES files are in SYSTEM since round 13), now WriteToFile 120B.
- New stops: OEB-BCKUP-A00, MON 6B not built (was: starts). UE-FUNC-NO-B01, ErrorMessage 65B for error 10066B (was:
  prints nothing). TCPP-D02: ERROR 00 AT 102321; ILLEGAL MONITOR CALL (125) (was: 125B not built). DMAC-1915E: ERROR 24
  AT 126311; ILLEGAL INSTRUCTION after HELP (question 10).
- UE-RUN-NO-B02 and UE-LOGIN-NO-B00 now print nothing and go back to @ (were: 70B). STAR-TREK: back at @ with no text.
- FTPRT-D02 (TCP-IP): YOU ARE NOT AUTHORIZED TO DO THIS (was: prints nothing). GREP asks "Ge str{ng ?".

**The stops, ranked by programs blocked (sintranx 520a0d7):**

| # | What stops | Programs | Sent to |
|---|---|---|---|
| 1 | Files on no disc we have: TAG-NAMES-nn:TAGN (PICDISP-01/02/03/05/06/11/12/22), PICASSO-DABAS:DATA (6), ACCOUNT-SER-PROG (ACC-S-32/48) | 16 | questions 7, 15 |
| 2 | ERROR 24 PRIVILEGED or ILLEGAL INSTRUCTION (12 at the round-12 addresses, and DMAC-1915E) | 13 | CPU lane C |
| 3 | CallCommand 70B: SET-TEMPORARY-FILE (2), LIST-DIRECTORIES-ENTERED (2), TERMINAL-STATUS, DELETE-USER-FILES, LOGOUT, APPEND-SPOOLING-FILE, 'UE-RUN' | 9 | lane B |
| 4 | NO SUCH SEGMENT NAME: the NOTIS programs whose load files have not been run in the root (BG-PR0/UI0-EN-C04, DS-BACKUP-SW-D04, NOTIS-DS-SW-D04, WP-MAIN/PRINT-N09, DRAW0-B04) | 7 | core, question 12 |
| 5 | XMSG 200B: XSCRS with no parameter 2 (COS-XFTRA-E02, VISI-SERVER-A05), XFGST (ID-TSSERVER-B03), XFGET (IDB-XREF), XFCLS of port 0 (PC-FT-B00), XFPRV as UTILITY (COS-COSP-VSX-E02) | 6 | XMSG lane |
| 6 | MON 60B from an ND-100 program (ND-500-MON-J, NFS-PLACE-FS/PC/PM-A00, SYSTEM-CONFIG) | 5 | MON lane 2, question 8 |
| 7 | WriteToFile 120B on a file not open for random write (PICDISP-07/08/09) | 3 | MON lane 2 (built in ndmonlib 1abc6ee, not in this build) |
| 8 | ERROR 00 ILLEGAL MONITOR CALL: COS-FSART-E02 (142), XMSG-XROUT-L03 (142), TCPP-D02 (125) | 3 | CPU lane C, MON lane 2 |
| 9 | "SINTRAN file-error when calling file" in-:init, NO SUCH FILE NAME (IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02) | 3 | not sent |
| 10 | Two each: LAMUFunction 315B function 12B (TELNET-SERV-B05, XBU0001R), GetUserEntry 44B of UTILITY (ERFAR-S, TO-B06, question 9), ErrorMessage 65B error 10066B (UE-FUNC-NO-B01, UE-PMAN-NO-B00), ERROR 14 OUTSIDE SEGMENT BOUNDS (DEBUGGER, DEBUGGER-F01), FREE SEGMENT NOT FOUND (BM-FILERE-B02, TEST-REAL) | 10 | MON lane 2, core |

One each: MON 167B (GRAFS:BPUN), MON 6B (OEB-BCKUP-A00), RenameFile 232B (SSY-SERVER-A05), StopRTProgram 105B from a
program that is not an RT program (UE-PSERVER-C03; core). 84 rows print nothing; they are not one stop.

**The next owner's build: sintranx db05bfc** (pins ndmonlib 26c3fa2, nd100x bae888a; its CI build run 49229462990
green on Linux, macOS and Windows). Built the same way from a fresh clone into `~/sintranx-test/build-20261214-r14b`
(`sx_build_dirty = 0`). Smoke-tested on a root copy with no `link` entry, then start.sh was pointed at it (backup
`start.sh.20261214-r14b.bak`, pgrep showed no test sintranx). All 253 rows were run again with the same runner
(results `res-b-1.json`, `res-b-2.json`, stop texts `stops-b.tsv` in `~/ts14-evidence`). 4 rows changed from 520a0d7:

| Program (user) | 520a0d7 | db05bfc |
|---|---|---|
| ADA-INST-DD-A00 (SYSTEM) | 70B SET-TEMPORARY-FILE | gets past it, then stops at MON 206B from an ND-100 program, not built (P=052262) |
| INSTALL-ADA-A00 (SYSTEM) | 70B SET-TEMPORARY-FILE | starts: "IMPORTANT NOTE: Before the installation starts, make sure you have a user on the system called ADA-COMMON ..." |
| TELNET-SERV-B05 (TCP-IP) | 315B function 12B not built | prints nothing; ESCAPE gives USER BREAK AT 12231B. Lane 2 as TCP-IP prints `TN: MtResMb : 000025B: You are not authorized to do this` and `--- TELNET-SERVER ABORTED ---` (MON lane round 5): differs |
| XBU0001R (UTILITY) | 315B function 12B not built | ends at once with no text. Not run on lane 2 |

The other 249 rows gave the same kind and the same stop text on both builds. Not in db05bfc yet, and so not
retested: 120B for PICDISP (ndmonlib 1abc6ee), 'UE-RUN' (57fbe3d), 65B error 10066B (5e789e6), LOGOUT,
APPEND-SPOOLING-FILE and LIST-DIRECTORIES-ENTERED through 70B (36b5304, fb2899e), XFGET (f30d920), 105B (738e340).

**Item 4 (PICDISP 120B on lane 2)** was done by MON lane 2 (`monb6-2026-12-14.md`), not here, so that it was not run
twice.

## Round 13: TAG-NAMES files, the D100 link at 05:13, seven rows on lane 2

**TAG-NAMES-nn:TAGN.** Searched: the archive catalogue (no TAG-NAMES file of any number) and every NDFS image
in the two ND disc-image archives kept outside this repository (541 open, 63 do not). Found: `(RT)TAG-NAMES-07`, `-08`, `-09:TAGN` on 23 images, nothing
for the other eight numbers (question 15). There are two versions. On `HDD/1325.img` (first archive) 07 and 08 differ (MD5
c72a5d14..., bc31a883...). On `c3-recovered.img`, `SINTRAN-L/HDD/WD0-M.IMG` (second archive) and the others, 07 and 08 are the
same bytes (e63e23d0...). 09 is the same everywhere (8633d4af...). None has a hole page or bit 7 set, so they
were copied byte for byte. The 1325.img copies were used.
On a root copy (`link` taken out, MCP port 5897) with the files in RT, PICDISP-07/08/09 run as SYSTEM still get NO
SUCH FILE NAME: SINTRAN looks under the user's own area and then under SYSTEM. With the files in SYSTEM (where
the root keeps the PICDISP programs), all three get past the open. They then stop at `WriteToFile (120B) from an
ND-100 program on a file not open for random write was not measured` (07 at P=136202B, to the file opened just
before as number 101B). So 3 rows move from "stops on a file" to "stops at a part not built". The three files were
put into `~/sintranx-test/root/SYSTEM` with no sintranx running on that root (backup
`root-backup-20261214-p13r13`).

**The D100 link at 05:13 (round 12's smoke test).** Measured on the D100 side by reading its console log
(`D100-console.log` in the real D100's folder, read only, no connection). It has
`[2026-12-14 05:13:30.778] ** XROUT: Link restarted, LUN 1362B **`, 1.2 s after the smoke test wrote its first
files (05:13:29.58). It has the same line again at 05:14:07.777, about 17 s after the run ended. The log also
has that line 10 more times today (00:53-00:54, 03:07-03:08, 04:10, 04:32), so something else restarts that link too.
What this shows: the D100 restarted its link LUN 1362B at the time of the run. What it does not show: whether the
restart came from sintranx's connection, and whether any XMSG letter crossed. The run's own log is gone, and
sintranx logs no line when a first connection succeeds (src/net/xlink.c logs only "lost" and "back"). The
run's `SYSTEM-OUTPUT-1:SYMB` (its two initial commands) says nothing about the link. The D100 machine (PID 87584,
listening on 10362 since 2026-12-13 11:37) is still running.

**Seven rows on lane 2** (`tools/image/lane2-commands.sh`, one OUT-DIR each under `~/ts13-work/l2`; each program
typed, then HELP, then ESCAPE; :BPUN files with LOAD-BINARY):

| Program (user) | Lane 2 | sintranx cccd8b7 | Same? |
|---|---|---|---|
| ACCOUN-SERV-PROG (SYSTEM) | ERROR 24 AT 67402; PRIVILEGED INSTRUCTION | the same | same |
| DS-BDSEG-D04 (lane 2: LANE2, sintranx: NOTIS) | ERROR 24 AT 17505 | the same | same |
| DS-DDSEG-D04 (as above) | ERROR 24 AT 72235 | the same | same |
| F32-MAC-1628C (lane 2: LANE2, sintranx: BPUN-FILES) | ERROR 24 AT 145622 | ERROR 24 AT 145316 | differs: address |
| DMAC-1915E (SYSTEM) | `* DMAC-1915E *`; HELP gives nothing in 15 s; ESCAPE gives USER BREAK AT 126155B | after HELP: ERROR 24 AT 126311; ILLEGAL INSTRUCTION | differs |
| ERFAR-S (UTILITY) | COSMOS CONNECT-TO F03; UNSUCCESSFUL CONNECT: Unknown remote system name X6XX | stops at GetUserEntry 44B: no enter count for UTILITY | differs (question 9) |
| TO-B06 (UTILITY) | COSMOS CONNECT-TO F03; SPECIFY DESIRED SCRIPT PLEASE:; HELP gives NAME NOT FOUND, AVAILABLE NAMES ARE: | stops at 44B, the same way | differs (question 9) |

**The new owner's build: sintranx 67daf6e** (pins ndmonlib 6b155c3, nd100x dd3b395; its CI build and docs runs
green). Built Release from `~/repos/sintranx` into `~/sintranx-test/build-20261214-p13`. That checkout had uncommitted
changes from another session in `Makefile`, `src/app/main.c` (no terminal type set when a window opens) and
`src/tests/test_mcp_app.py`, so they are in this build. start.sh now points at it (backup
`start.sh.20261214-p13.bak`). Smoke test and retest on a new root copy with `link` taken out (MCP port 5897), one
sintranx per row, each row run as its round-12 user:

| Program (user) | Round 12 (cccd8b7) | 67daf6e |
|---|---|---|
| ADA-INST-DD-A00, INSTALL-ADA-A00 (SYSTEM) | 70B SET-TEMPORARY-FILE | the same |
| INST-BASY-I05 (SYSTEM) | 70B LIST-DIRECTORIES-ENTERED | the same |
| INSTALL-FH-C01 (SYSTEM) | 70B TERMINAL-STATUS | the same |
| UE-LOGIN-C03 (SYSTEM) | 70B LOGOUT | asks "What is your terminal type?", then the same 70B LOGOUT stop |
| UE-RUN-NO-B02 (SYSTEM) | 70B with an empty name | the same (ndmonlib 0d18fec, which builds it, is not in 6b155c3) |
| UE-MENU-C00 (USER-ENVIRONMENT) | 70B 'UE-RUN' | the same |
| UE-RUN-C03 (SYSTEM) | 70B CONNECT-FILE ... NEW-MENU-SW:NDPF 90D RX | starts: asks "What is your terminal type?"; ESCAPE gives USER BREAK AT 156566B |
| NEW-SYSTEM (SYSTEM) | a part not built | starts: prints the system data and asks "Do you want to update the clock (def=no)?" |
| BACKUP-H06 (UTILITY) | starts, `Ba-sy:` | the same; ESCAPE gives @ |
| TCPP-D02 (TCP-IP) | MON 125B not built | stops at ForceRelease 125B: only user SYSTEM with the measured devices and flags was measured |
| PICDISP-07 (SYSTEM) | (round 13 above) | the same WriteToFile 120B stop |

**The 14 XMSG rows on sintranx 520a0d7** (ndmonlib 19a3bfb, nd100x 94f2f2e; built Release into
`~/sintranx-test/build-20261214-p13x`. Its CI was still running when this was written. start.sh was later pointed at
p13x (backup `start.sh.20261214-p13x.bak`). p13x was built from the shared checkout, so round 14 replaced it with a
clean-clone build).
Same root copy, one sintranx per row, each as its round-12 user:

| Program (user) | 520a0d7 |
|---|---|
| FTP-CLIEN-D01, TELNET-CLIEN-D01 (TCP-IP) | NO ROUTINEERROR HANDLER, ERRETURN=000056B, @ (as lane 2, round 12 lane-2 run) |
| FTP-SERVER-C07 (TCP-IP), TCCOM (SYSTEM) | print nothing and hold the terminal; ESCAPE gives USER BREAK AT 100064B / 23264B. Lane 2 not run for these |
| ECHOMA, ECHOPL, ECHOUD (SYSTEM) | `ESINI (SLINIT) FAILED, -STATUS -20229` / `SLinit status 20229`, back at @. Lane 2 not run |
| FINGER (SYSTEM) | "SLinit not ready, retrying in 10 s, status 20229"; ESCAPE gives USER BREAK AT 72606B. Lane 2 not run |
| COS-XFTRA-E02 (UTILITY) | new stop: 200B XSCRS *XFTRA without parameter 2 and parameter 3 = 1, not measured |
| VISI-SERVER-A05 (SYSTEM) | the same: XSCRS *VISSERVER, not measured |
| IDB-XREF (SYSTEM) | new stop: 200B XFGET (T 100002B, A 36B, D 6057B, X 100000B) not built |
| ID-TSSERVER-B03 (NOTIS) | the same: XFGST not built |
| COS-COSP-VSX-E02 (UTILITY) | the same: XFPRV from a user other than SYSTEM |
| PC-FT-B00 (UTILITY) | the same: XFCLS of port 0, not measured |

So 8 of the 14 now get past 200B. FTP-SERVER-C07, TCCOM, the three ECHO programs and FINGER have not been run on
lane 2, so whether their new answers are right is not known.

From lane B (its round 6, `docs/measurements/lane-b-round6-2026-12-14.md`): an empty command name in CallCommand
70B is built in ndmonlib 0d18fec. UE-RUN-NO-B02 has to be run again on a build that has it. APPEND-SPOOLING-FILE
is not built (ndmonlib BUGS M145).

## Round 12: the two new files, the silent programs on lane 2, the OEC-EDIT loop on lane 2

Part 1 on the owner's build `build-20261214-0058` (sintranx 34c01e9), headless on a copy of the root in
`~/p12-work/s1/root` (`link` taken out of XMSG.json, MCP port 5887, checked free; no sintranx ran on the owner's root).
Every row started by name as its user on a new terminal, then HELP, then ESCAPE; each step waited for 2.5 s of quiet
(at most 15 s). Results: `~/p12-evidence/res1.json`, monitor-call logs in `~/p12-evidence/mon-logs/`.

**NOTIS-CALC (NCALC-SW-D03:NDPF now in SYSTEM).** NCALC-S1-SW-D03 (as NOTIS) ends at once and prints nothing, as in
round 11. NCALC-S2-SW-D03 (as NOTIS) prints nothing and holds its terminal: from its first monitor call it loops on
GetRTDescr 27B (return to 46B) and SegmentOverlay 323B (return to 304B), 88,901 calls before the run was left, the
same loop as OEC-EDIT-A00. The NDPF file is never opened. So the new file changes nothing; the loop is the stop.

**UE-FUNC-C03 (UE-ERMSG-SW-D00:ERR now in SYSTEM).** It now gets past the error-message file and shows the Swedish
message box "SYSTEM-fel i modulen UE-FUNKTION ... Felorientering: Profile server not available. Status: Unknown name
(of server or system)", then waits for a key; HELP gives `"ELP"` NO SUCH FILE NAME. Before the box it sends XMSG
letters (MON 200B, calls 28-36 of its log) to a server named `UEXPM`: the User Environment profile server, which no
one starts in sintranx. Was: "stops on a file". Now: "stops at a part not built" (the UE profile server).

**The OEC-EDIT-A00 loop on lane 2.** Lane 2 (SINTRAN III VSX/500 L, user LANE2, own OUT-DIR `~/p12-work/l2oec`,
nd100x with its debugger on a private port) was given `OEC-EDIT-A00`, left 900 s, then ESCAPE: nothing printed in
900 s and no @ after ESCAPE, as sintranx. The debugger's trace ring (the last 65,536 instructions, taken while the
program ran) shows the program on lane 2 making the SAME two calls at the SAME places: `MON 27` at 45B and `MON 323`
at 303B. The difference is what comes after MON 323. On lane 2 the instruction after it (304B, `LDD I 102`) reads a
word pair that leads to a copy loop (311B-320B), an EXIT, a jump to 0 and on to `MON 34` at 12B and `MON 33` at 14B:
the program moves on. On sintranx the next call after every 323B is 27B again at 45B: it never gets past. Of the
65,536 instructions in the ring, 3,728 are on level 1 (programs) and 42,270 on level 0; why the program prints
nothing in 900 s on lane 2 is not measured. So the 27B/323B loop is ours: after SegmentOverlay 323B the overlay segment is not seen as it is on real SINTRAN. Not yet
measured: what 323B loads on lane 2 (which segment, which pages). The same loop stops NCALC-S2-SW-D03.
Evidence: `~/p12-evidence/oec-lane2-level1.txt` (every level-1 instruction below 1000B in the ring).

**The phase-5 programs that print nothing, on lane 2.** All 42 rows of round 11 were run on lane 2, one run each,
four at a time, each with its own OUT-DIR under `~/p12-work/l2` and LANE2_TELNET_PORT=auto; only the program file
was put on the pack, under LANE2 (data files of its own user were not), :BPUN files with LOAD-BINARY. Table:
`~/p12-evidence/lane2-silent-compare.tsv`.

| What lane 2 does, against sintranx | Programs |
|---|---|
| Same as lane 2: prints nothing, and ends or holds the terminal the same way | 25: DB-GRAFS, DB-SEGMENT-D, DRAW1-B04, FILE-EXTRACT, INST-BG-500-C02, NCALC-S2-SW-D03, OEB-FIRE2-EN-A00, OEC-EDIT-A00, OR-INVEDIT-C00, OR-JULIE-C00, OR-UTILITY-C00, OWS-UTIL-B00, PG-BATCH-3-K66, PG-EDITOR-K66, PG-JULIE-K66, PG-PAGINATE-K66, SSY-PSHA-A05, SSY-SECO-A05, TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C, UE-FUNC-NO-B01, UE-MEUTIL-C03, UE-PMAN-EXT-C03, UE-RENAME-A01, UEER-RENAME-D00 |
| Differs: lane 2 prints nothing and keeps running (no @ after ESCAPE); sintranx was back at @ | 12: BA-SEG1-D04, DRAW2-B04, DRAW3-B04, OR-ADUTILITY-C00, OR-COMMAND-C00, OR-DISPLAY-C00, OR-EDITOR-C00, OWS-MAIN-B00, PG-BATCH-2-K66, PG-UTILITY-K66, TLX-RP1-B00, UE-MEUTIL-NO-B01 |
| Differs: lane 2 answers ESCAPE with USER BREAK or @; sintranx held the terminal | 4: INSTALL-TLX-B01 (USER BREAK AT 1561B), OES-NEXT-A00 (USER BREAK AT 304B), STAR-TREK (@), WERRA-TEXT-PROC (USER BREAK AT 120152B) |
| Differs: lane 2 prints `TADRT : 21D` and ends; sintranx printed nothing and held the terminal | 1: NFS-FSTAD-A00 |

Lane B (round 12, `~/lb4-work/l2-b2/transcript.txt`, checked here) also measured six phase-1 :BPUN rows on lane 2 with
LOAD-BINARY as SYSTEM: COP-VERIFY-H00, FLOPP-TO-WIN-E00, FLOPPY-FU-1986F, FLOPPY-MON-H01, MCOPY-HP-1650G and
WINCH-TO-FLO-E00 give ERROR 24 PRIVILEGED INSTRUCTION at the same addresses as sintranx: same as lane 2.

Lane B round 5 (`docs/measurements/lane-b-round5-2026-12-14.md`) ran the phase-1 rows as their round-11 users on
both: ACCRT-F00, COS-FSART-E02, COS-TADADM, FILE-MAN-EN-C00, XMSG-KERNEL-L03 (as the first program of the log-in)
and the six :BPUN rows above are the same as lane 2. BACKUP-H06 differed only at ESCAPE (64B 33712B, measured and
built in ndmonlib f60800b). DATCL and CONNECT-FILE through 70B (NEW-SYSTEM, UE-RUN-C03) measured with MPBJ, MPBK.

**The 12 rows that stopped at UEAdministrator 321B function 7, each on its own new sintranx.** In round 11 each of
them ran in the same log-in right after a program that was stopped by name (MON lane 2's reading of round 11's run
order), so they showed that program's stop. Run again one per new sintranx (new root copy, new log-in), owner's build;
results `~/p12-evidence/res321.json`, logs `~/p12-evidence/mon-logs/f/`. None stops at 321B now. Their own first stops:

| Program | What it does now |
|---|---|
| IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02 | "SINTRAN file-error when calling file! ^callfile (211229:f)in-:init" (211224, 210319 for the others): NO SUCH FILE NAME, ends |
| INST-BASY-I05 | stops at CallCommand 70B: LIST-DIRECTORIES-ENTERED not built |
| INSTALL-FH-C01 | stops at CallCommand 70B: TERMINAL-STATUS not built |
| UE-INST-C07 | starts: "Installation of UE-ERMSG files from floppy", asks, ends at HELP |
| UE-INSTALL-C | prints "Please wait, starting the installation procedure" and holds the terminal |
| UE-LOGIN-C03 | "Menysystemet User Environment k\|rs ej" (the menu system is not running), then stops at CallCommand 70B: LOGOUT not built |
| UE-MEMAIN-C03 | "UE Menu Editor. Error in: Open NDPF file ... 46D NO SUCH FILE NAME", waits for a key |
| UE-RUN-C03 | stops at CallCommand 70B: CONNECT-FILE not built |
| UE-RUN-NO-B02 | prints nothing, then stops at CallCommand 70B with an empty command name |
| UE-MENU-C00 | stops at CallCommand 70B: 'UE-RUN' is a name the program runner cannot start |

**A smoke test that ran on the owner's root, with the D100 link (a mistake, round 12).** After start.sh was pointed
at the new build, the smoke test ran `start.sh --exit-after 20000` headless, on the owner's root, whose XMSG.json has
the `link` to D100. It started at 05:13:29 (the first files it wrote) and ended by itself 20 s later, about 05:13:50,
exit 0. Its log said `XMSG link: connecting to 172.24.48.1 port 10362, system D100 (100)`. Whether the TCP line
came up and whether any XMSG frame went out is NOT known: sintranx logs no line when a first connection succeeds
(only "lost" and "back", src/net/xlink.c), the run's full log was deleted after its last 3 lines were read, and the
D100 side was not looked at. The run also did what any start of the owner's root does: its 2 initial commands ran
as SYSTEM and wrote SEGMENTS/132.SEG, 133.SEG, SEGMENTS.JSON, USERS.JSON, SYSTEM-OUTPUT-1:SYMB and some .xat side
files at 05:13:29-30. From now on a smoke test runs start.sh's binary on a root copy with `link` taken out.

**Part 2: the new build.** sintranx cccd8b7 (pins ndmonlib 8021df5, nd100x 5ff5e99; its CI green on Linux, macOS
and Windows), built Release from `~/repos/sintranx` into `~/sintranx-test/build-20261214-0446`; start.sh points at it
(backup `start.sh.20261214-0513.bak`). Every one of the 253 rows run again, on root copies with `link` taken out, a new
terminal per row. A sintranx gives at most 16 ND-100 machines: after 16 programs that hold their terminal, the next
program only says "waiting for an ND-100 machine; all 16 are in use". 8 rows got that answer; they were run again, each
on its own new sintranx. Results: `~/p12-evidence/resall.json`, every row with round 11 and round 12 side by side:
`~/p12-evidence/rows12.md`.

What changed (rows whose kind and text both changed, 48; the main groups):

- The 12 PICDISP programs no longer stop at SuspendProgram 104B (built in ndmonlib 3bbd72f): 11 now open
  `TAG-NAMES-nn:TAGN` and get NO SUCH FILE NAME; PICDISP-04 ends at once.
- OEC-EDIT-A00 and NCALC-S2-SW-D03 still loop on 27B/323B (846 and 1143 pairs in their logs), but ESCAPE now stops them
  (`USER BREAK AT 23B`, back at @).
- TPE-MON-100-B00 and -B01 start: "TPE Monitor, ND-100 series", the `TPE>` prompt (were: a part not built).
- BACKUP-H06 and P-BACKUP-25I start ("BACKUP-SYSTEM ... Ba-sy:"); INSTALL-DS-D, INSTALL-GAMES-NO and OEB-BCKUP-A00 start
  and print their own text; COS-FAU-VSX-E03 prints "STACK OVERFLOW AT 027765B".
- STAR-TREK now prints NO SUCH FILE NAME; PED-ENG-J says `'DDBTABLES-C :VTM' FILE DOES NOT EXIST` and goes on to `PED:`.
- ADA-INST-DD-A00 and INSTALL-ADA-A00 stop at CallCommand 70B SET-TEMPORARY-FILE (were: start).
- XMSG-XROUT-L03 and COS-FSART-E02 give ERROR 00 ILLEGAL MONITOR CALL; F32-MAC-1628C ERROR 24 PRIVILEGED INSTRUCTION;
  XMSG-KERNEL-L03 and FMAC-1920C now print nothing (were ERROR 24); DMAC-1915E prints `* DMAC-1915E *`.
- SPILL-48 (as SYSTEM): FORTRAN RUN-TIME ERROR 56 (no such file), as its data file is in GAMES.

**The stops, ranked by programs blocked (new build cccd8b7):**

| # | What stops | Programs |
|---|---|---|
| 1 | XMSG MON 200B calls not built: XFSND (send a letter) and XFGST (TCP-IP clients and servers, ECHO, FINGER, TCCOM, ID-TSSERVER, VISI-SERVER, PC-FT, IDB-XREF, COS-XFTRA), XFPRV from a user other than SYSTEM (COS-COSP-VSX-E02) | 14 |
| 2 | CallCommand 70B: a SINTRAN command not built (SET-TEMPORARY-FILE, LIST-DIRECTORIES-ENTERED, TERMINAL-STATUS, LOGOUT, CONNECT-FILE, APPEND-SPOOLING-FILE, an empty name, UE-RUN) | 13 |
| 3 | ERROR 24 PRIVILEGED INSTRUCTION (6 of them measured the same on lane 2 by lane B; the others not yet) | 13 |
| 4 | Files on no disc we have: TAG-NAMES-nn:TAGN (11 PICDISP), PICASSO-DABAS:DATA (6), ACCOUNT-SER-PROG (2) | 19 |
| 5 | MON 60B from an ND-100 program (the ND-500 interface) not built | 6 |
| 6 | Programs still holding their terminal after HELP and ESCAPE, with or without text first (25 rows; of the 42 silent phase-5 rows of round 11, 25 do the same on lane 2) | 25 |
| 7 | The 27B/323B loop after SegmentOverlay (OEC-EDIT-A00, NCALC-S2-SW-D03; lane 2 goes on after 323B) | 2 |
| 8 | ERROR 14 OUTSIDE SEGMENT BOUNDS at 7, page 100 (DEBUGGER, DEBUGGER-F01) | 2 |
| 9 | GetUserEntry 44B of user UTILITY: no `ndfs.enter_count` (ERFAR-S, TO-B06) | 2 |
| 10 | One each: MON 125B (TCPP-D02; ndmonlib e096604 builds it, not in this build), LAMUFunction 315B function 12B (TELNET-SERV-B05), WarningMessage 64B code 33712B (BACKUP-H06), the UE profile server UEXPM not started (UE-FUNC-C03) | 4 |

The TAG-NAMES files were not searched for this round.

**PICASSO-DABAS:DATA and ACCOUNT-SER-PROG, searched again.** The archive catalogue (1145 floppies): no file of either
name (the search finds ACC-S-32/48 and ACCOUN-SERV-PROG, so it works). Disc images: the 367 images of the ND disc-image tree that open
(52 do not) and the TCP-M image WD0-TCP.IMG: no PICASSO-DABAS and no ACCOUNT-SER-PROG; the same search finds
`(FLOPPY-USER)ACC-S-48-203899B:PROG` on ND-10315D-PART1.img and the PICASSO compiler and linker under OTS-PICASSO on
the c3 images. Question 7 above.

## Round 11: retest on sintranx 34c01e9, the file hunt, the stops ranked

sintranx: `~/repos/sintranx` master 34c01e9 (the S98 :BPUN start and 205B; other sessions' uncommitted changes in
`src/tests/test_main.c` and the nd100x pin as the checkout stood), built Release into `/tmp/p11build`, the same
commit as the owner's `build-20261214-0058` (the commit id string is in both binaries). Headless on a copy of the
root in `~/p11-work/root`, `link` taken out of XMSG.json, MCP port 5897 (free). No sintranx ran on the owner's root
(checked before each change). Backup first: `root-backup-20261214-p11r11`. Each row not green before was started by
name as its user (LOGOUT, ESCAPE, user, blank password), then HELP, then ESCAPE; every step waited until the screen
had been quiet for 2.5 s (at most 15 s), never a fixed sleep. A program that ended by itself got no HELP. The
hardware-test :BPUNs (same as lane 2) and the green rows were not run again. Results per row:
`~/p11-evidence/retest-res.json`, `retest3-res.json` (phase 3), `retest4-res.json` (rows run again under the user that
holds the file now), the table below.

The first pass went wrong at OEC-EDIT-A00: it held terminal 1 and two ESCAPEs gave nothing, so the 195 rows after it
saw nothing. The run was made again with a new terminal opened whenever one hangs.

**Counts, rows retested (each row counted once, its last run):**

| Phase | rows retested | starts | stops on a file | prints nothing | stops at a part not built | SINTRAN error (ERROR nn) | not in the root | not run (user missing) |
|---|---|---|---|---|---|---|---|---|
| 1 SYSTEM tools | 65 | 25 | 0 | 6 | 9 | 11 | 14 | 0 |
| 2 compilers | 16 | 9 | 0 | 2 | 1 | 4 | 0 | 0 |
| 3 NOTIS (first test here) | 112 | 33 | 0 | 20 | 3 | 2 | 54 | 14 |
| 4 games | 4 | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| 5 the rest | 141 | 30 | 12 | 42 | 54 | 0 | 3 | 0 |

Before (round 10) phase 5 had 42 stopping on a file and 43 printing nothing; now 12 and 42. 30 of the 42 "file"
rows of round 10 now start: most had taken HELP as a file name, which the round-10 sort counted as a file stop.
"Not in the root" is an exact NO SUCH FILE NAME for the program's own name under every user of the root copy
(`~/p11-work/root`); the phase-1 rows of that kind were already "not in the root" in round 7. The 14 phase-3 rows
not run belong to users the root does not have (DIALOG-SYS, VTM-COMPOUND, BPUN-FILES copies of ISAM). Every row
with what was seen and what its row said before:
`~/p11-evidence/rows-table.md`. What changed, in short: the S98 fix starts ACCOUNTS-2183A, DUMPFL-2327A and
F32-EXTR-2232B (round 5: RED, "does not start by itself"); ACCRT-F00 now stops at ReserveResource 122B (was USER
BREAK); TCP-SER-B0..B3-D02 and ENCOS-SER-B0..B3-B01 give END OF FILE (they hold 68000 firmware, not ND-100
blocks); XMSG-KERNEL-L03 gives ERROR 24 ILLEGAL INSTRUCTION.

**The files the 12 "stops on a file" open (read from each program's monitor-call log, MON 50B with error 56B):**

| File opened | Programs | Floppies (archive catalogue) | Disc images (the ND disc-image tree, 1511 images, 367 opened) | Done |
|---|---|---|---|---|
| PICASSO-DABAS:DATA | DATABASE-GENERAT, IDB-SIMULATOR, MELD-LINKER, NORA-LINKER, NORA-FRANZ-LINK, PICASSO-LINKER | none | none | not found; stays |
| ACCOUNT-SER-PROG | ACC-S-32-203900A, ACC-S-48-203899B | none (the root's ACCOUN-SERV-PROG is another name) | none | not found; stays |
| BACKUP-I (a short name) | P-BACKUP-25I | BACKUP-III-RT:BPUN only, not a match | none | not found; stays |
| SINTRAN:DATA | MULTI-FUNCTION | on several SINTRAN floppies | - | not put in: it is SINTRAN's own image, which sintranx does not run from |
| SPILL-BRUKSANV:DATA | SPILL-48 | ND-10624A (the games floppy) | - | already in GAMES; the row runs SPILL-48 as SYSTEM, where SINTRAN does not look in GAMES |
| UE-ERMSG-SW-D | UE-FUNC-C03 | 210518C03-SW-01D (USER ENVIRONMENT C03, Swedish) holds UE-ERMSG-SW-D00:ERR | - | put into SYSTEM (md5 272bdf45df); the floppy's own installer UE-INSTALL-C01 with UE-INSTAL-SW-C03:COM was not run (ENTER-DIRECTORY of a floppy image is not built); UE-FUNC-C03 not run again |

A search that found nothing was checked with a name known to be there: PASCAL-ERR (10 hits in the same tree). ZSB0001 is
not a missing file: it opens ZSB0001:DATA, gets 56B, makes the file itself (quoted name), then reads END OF FILE
from the empty file.

**NCALC (NOTIS-CALC).** No NCALC file is on any floppy of the archive catalogue. As the fallback, the disc images
hold `(SYSTEM)NCALC-SW-D03:NDPF` (51200 bytes) on HDD/MacDisk.img, scsi-1.img, scsi-k.img, test.IMG and
tor-disk.img, next to `(NOTIS)NCALC-S1-SW-D03:PROG`, `NCALC-S2-SW-D03:PROG` and `NCALC-DMP-SW-D03:MODE`. The root's
three NOTIS files are byte-equal to scsi-1.img, so the versions match; the NDPF was put into SYSTEM from scsi-1.img
(read only; md5 0372ccf2ac). Only the Swedish D03 set exists. Log for both: `~/sintranx-test/ARCHIVE/phase11-install.log`.
NOTIS-CALC was not run again this round.

**OEC-EDIT-A00 (ND-OPERATIONS).** On sintranx it prints nothing, and from its first monitor call it loops on
GetRTDescr 27B (A=3; answer A=0, words 52B-53B set to 0) and SegmentOverlay 323B (answer ok): 11.5 million calls in
100 minutes. ESCAPE does not stop it. On lane 2 (SINTRAN III VSX/500 L, run as LANE2, no lock, own OUT-DIR
`~/p11-work/lane2-oec2`) it also prints nothing for 40 s; ESCAPE gives no text, and neither a RETURN nor
WHO-IS-ON brings @ within 30 s. So ESCAPE not stopping it is the same as lane 2. Whether lane 2 also loops on 27B and
323B is not measured: the lane-2 runner logs ND-500 monitor calls only. Log:
`~/p11-evidence/OEC-EDIT-A00/OEC-EDIT-A00-20261214-013052-T36-25.LOG.gz`.

**P3, the ones that print nothing**, now 42 in phase 5, 20 in phase 3, 6 in phase 1 and 2 in phase 2: each was
given HELP and ESCAPE on the new build (results in the rows table). They were not run on lane 2 this round.

**The stops, ranked by programs blocked (rows retested, round 11, build 34c01e9; ndmonlib 373ded9 of the MON lane builds SET-LOCAL-MODE, RELEASE-DIRECTORY, DELETE-USERS-FILES and LIST-DIRECTORIES-ENTERED after this build):**

| # | What stops | Programs |
|---|---|---|
| 1 | OEC-EDIT-A00 holds its terminal: a 27B/323B loop, ESCAPE does nothing (lane 2 also does not answer ESCAPE; the loop not measured there) | 1 |
| 2 | SuspendProgram with a count of 0 or below and unit type 0 or above 4, not measured (PICDISP-01..22 and others) | 12 |
| 3 | UEAdministrator 321B function 7 after a program that did not end by 0B, 65B or a user break (the UE programs) | 10 |
| 4 | XMSG 200B XFSMC not built (TCP-IP clients, FTP server, TCPIP-MONITOR) | 9 |
| 5 | PICASSO-DABAS:DATA, on no floppy and no disc image | 6 |
| 6 | MON 60B from an ND-100 program not built (the ND-500 interface) | 6 |
| 7 | CallCommand 70B: a SINTRAN command not built (APPEND-SPOOLING-FILE, SET-LOCAL-MODE, RELEASE-DIRECTORY, DELETE-USERS-FILES, DATCL, LIST-DIRECTORIES-ENTERED, CONNECT-FILE, an empty name) | 8 |
| 8 | Other MON calls not built (MON 5B, 125B and two more) | 4 |
| 9 | OutBufferSpace 67B for device 44B; GetUserEntry 44B of user UTILITY (no `ndfs.enter_count`) | 2 + 2 |
| 10 | ACCOUNT-SER-PROG, on no floppy and no disc image | 2 |

## Round 10: floppies, TCP-IP from TCP-M, the hardware tests on lane 2, the 49 rows left

sintranx: `~/repos/sintranx` master 6118607 as the checkout stood (other sessions' uncommitted pin changes in
`src/external/nd100x` and `src/external/ndmonlib`), built Release into `/tmp/p10build`; headless, on a copy of the
root in `~/p10-work/root` with `link` taken out of XMSG.json, MCP port 5897 (checked free first). No sintranx was
running on the test root (pgrep). Backup first: `root-backup-20261213-p10r10`. Screens were read when they had been
quiet for 2.5 s (at most 15 s), never after a fixed sleep. Lane 2: SINTRAN III VSX/500 L under `flock /tmp/lane2.lock`,
as user SYSTEM, OUT-DIRs `~/p10-work/lane2-bpun`, `~/p10-work/lane2-tcp`. Evidence: `~/p10-evidence/`.

**Floppies first (task 1).** Every one of the 292 floppy images was extracted (read only) and each file compared
with the root file of the same name: 250 root files are byte-equal to a floppy copy, 31 differ. None of the floppies
named in the Phase 5 rows carries an install or mode file for its programs, except these: the games floppy
ND-10624A (`tingo/8_nd_f17b_nd-10624a.img`, installer `INSTALL-GAMES-NO:PROG`), the ND linker floppy (LINKER-AUTO
jobs), BACKUP-SYSTEM 210337I05 (RESERVE-SYSTEM:MODE), the test-microprogram floppy (INST-EXT/INST-SEMICS:MODE) and
the telex floppy 10732B01 (TLX mode files). So for the other floppies a plain copy is their own install, and the
byte-equal files need nothing done. Running an installer from a floppy needs ENTER-DIRECTORY of a floppy image,
which sintranx has not built (named in sintranx `src/docs/plan-directories.md`); so the games installer was not
run. What it copies was read from its own text: each game's -48 and -32 :PROG and its data files from
`(ND-10624A:FLOPPY-USER)` to `(GAMES)`, and PASCAL-ERR:SYMB. Installed from that floppy into the test root (log
`ARCHIVE/phase10-install.log`, old copies in `ARCHIVE/ROUND10-2026-12-14/GAMES`): GAMES DIGGER-DATA:DATA,
FIDO-LISTE:DATA, SVHA-TILFTEXT:SYMB (the root copies differed from the floppy), DIGGER-48-NO, FIDO-48-NO,
MACMAN-48-NO, MASTERMIND-48-NO (not in GAMES before; the NO-GA copies differ from the floppy and stay), and
SYSTEM PASCAL-ERR:SYMB = the floppy's PASCAL-ERR-J:SYMB (G6). Where the installer puts PASCAL-ERR was not read in its
code; SYSTEM was chosen because SINTRAN looks there after the user's own area. The floppy's ORM.PROG also has pages
1-9 all zero, so ORM stays "same as lane 2". The other differing files (FMAC, F32-FMAC, COS-TADADM, LINKER-B01:INIT,
LINKER-AUTO-FORT:JOB, BACKUP-H06, FILE-MAN-EN-C00, the ADV-ENG sources) are other versions or installed-and-patched
copies; they were left as they are. The list: `~/p10-work/floppies/compare.txt`.

**TCP-IP from TCP-M (owner rule).** WD0-TCP.IMG in the owner's TCP-M test folder (copied out, read only), as
`tcp-ip.md` there describes. Every TCP-IP program in the root is already byte-equal to that image (TCPP-D02, FTPRT-D02,
FTP-SERVER-C07, PO-STOP-D02, PO-PWRFAIL-D02, TCP-SER-B0..B3-D02, TCPIP-MONITOR, FTP-CLIEN-D01, TELNET-CLIEN-D01,
RSH-CLIEN-D01), so nothing was replaced. Its 25 other TCP-IP files (the mode files TCP-IP-LO-D02, TCP-START-D02,
TCP-STOP-D02, DEFINE-TCPP-D02, DEFINE-FTPRT-D02, TCP-OPTFIX-D02, the SLIB, SKP and NK libraries) and the six
`(SYSTEM)AIP-*:SYMB` were added under the same users. The image holds no TELNET-SERV: its TELNET server is TCPP.
What the mode files do (read on the image):

| Mode file | Steps | What sintranx cannot do yet |
|---|---|---|
| TCP-IP-LO-D02 (HENT, cold start) | ABORT tcpp/ftprt/popwr, PO-STOP-D02 0, then the RT LOADER: NEW-BACK-SEGMENT TCPPS, READ-PROGFILE, DECLARE-PROGRAM, CHANGE-RT-DESCRIPTION, WRITE-SEGMENT, SET-PAGE-TABLE 2, NEW-SEGMENT TCPS0B0..B3 with READ-BI of the four :BPUN, the same for FTPRT and popwr; then DEFINE-TCPP-D02 and DEFINE-FTPRT-D02 | see the table of the run below |
| DEFINE-TCPP-D02, DEFINE-FTPRT-D02 | DMAC: `)CLOAD S3PATCH`, SYMBOL-1-LIST, then writes server-table entry 7B (TCPP) / 10B (FTPRT) and the server name into the command segment | a patch of the SINTRAN kernel's memory |
| TCP-OPTFIX-D02 | LOOK-AT SEGMENT TCPS0B0, word 133412B to 060050B (the card firmware's option parser) | |
| TCP-START-D02 | ABORT, PO-STOP-D02 0, `@RT TCPP`, `@RT FTPRT` | |

Product sheets (ND-895070-2, ND-895071-2): TCPP D02 needs USER ENVIRONMENT ND-210518 D03 or newer, BACKUP-SYSTEM
ND-210337 H or newer, SINTRAN L06 patch file 2000B or later; the D01 clients need gateway 211185 C07 or newer.

| Product | test root | TCP-M WD0-TCP.IMG |
|---|---|---|
| USER ENVIRONMENT | C03 (UE-FUNC-C03, UE-LOGIN-C03, ...) and the NO-B versions: older than D03 | none |
| BACKUP-SYSTEM | BACKUP-H06, BACKUP-SYS-I05, BACKUP-SERV-I05: H or newer | BACKUP-SYSTEM-B:BPUN only |
| gateway | TCPP-D02 = 211185 D02 (newer than C07) | the same file |

**TELNET and FTP clients: every copy on the indexed discs and floppies.** 141 disc images and 292 floppies searched;
`~/p10-evidence/tcp-clients/versions.txt`. "Sound" = no FAILED line of `ndtool --fsck -v` names the file.

| Copy (md5, first 10) | Version text | Where | Sound | lane 2 (no TCP software) | sintranx |
|---|---|---|---|---|---|
| FTP-CLIEN-D01 d268de3457 (in the root) | FTP CLIENT ND-211154D01, May 22 1990 | TCP-M, c3-recovered, c3_2024_*, Mega64 WD0 | yes | nothing in 40 s; ESCAPE: USER BREAK AT 2176B | stop: MON 200B XFSND T 003014B, A 4, D 4 in an XFSMC list, not built (ndmonlib 898f8f5; `xfdmm-lane2-2026-12-14.md`) |
| FTP-CLIEN-D01 0dc74fa22d | none readable | HDD/c3-k-bd(-files), WD0-M, BD.IMG | fsck yes, but pages 39-86 all zero | STACK OVERFLOW AT 103120B | the same |
| FTP-CLIEN-D01 d5fe0ec363 | - | every 1325.img | FAILED | not run | not run |
| FTP-CLIENT-B05 a405765264 | FTP CLIENT ND-211154B05, July 5 1988 | tingo_raw_debug | yes | back to @, nothing printed | the same |
| FTP-CLIENT-B05 eb316b3c83 | the same | tingo_micropolis_1325 | yes | `Error Status from Slib : Error when establishing contact with PL` | stop: MON 200B XFSND T 003014B, A 4, D 4 in an XFSMC list, not built (ndmonlib 898f8f5; `xfdmm-lane2-2026-12-14.md`) |
| TELNET-CLIEN-D01 4762d61e5b (in the root) | TELNET CLIENT ND-211154D01, April 18 1990 | as d268 | yes | NO ROUTINEERROR HANDLER, ERRETURN=000056B | stop: MON 200B XFSND T 003014B, A 4, D 4 in an XFSMC list, not built (ndmonlib 898f8f5; `xfdmm-lane2-2026-12-14.md`) |
| TELNET-CLIEN-D01 c4adeb1399 | none readable | as 0dc7 | fsck yes, but pages 34-82 all zero | STACK OVERFLOW AT 000002B | the same |
| TELNET-CLIEN-D01 6948e09f33 | - | 1325.img | FAILED | not run | not run |
| TELNET-CLIEN-B05 770e09acbd, 1ac21e599f | TELNET client ND-211154B05, July 5 1988 | tingo images | yes | the Slib error | stop: MON 200B XFSND T 003014B, A 4, D 4 in an XFSMC list, not built (ndmonlib 898f8f5; `xfdmm-lane2-2026-12-14.md`) |

The two STACK OVERFLOW copies are damaged files (their bank-2 pages are zero), not other versions. No copy names
TCPP, SOCKMAN or the gateway's product number in its text. The working candidates are the TCP-M D01 copies already
in the root; on sintranx they stop first at MON 200B XFSMC (P5). The files: `~/p10-evidence/tcp-clients/files/`.

**P1, the 51 hardware tests, on lane 2 (task 5).** All 51 started with `LOAD-BINARY NAME` as SYSTEM in one lane-2
session (`~/p10-evidence/P1-hardware-tests/lane2-transcript.txt`). 48 stop at the same address as on sintranx with
`ERROR 24 AT nnn; PRIVILEGED INSTRUCTION`; SINTRAN also logs `ERROR * 15B:44B ... BAK01.<address> SINTRAN III
Runtime System / Privileged instruction`, prints nothing more and gives `@`. Three
looked different in that run: CACHE-2063D, MAIN-GRAFS and ND500-MONITOR printed nothing for 20 s on lane 2 (ESCAPE
gave @), while sintranx gave ERROR 24 at 15221B, 4B and 40003B (see lane C's longer run below).
Not done this round: a byte comparison of the start registers, a check for a trap handler the program sets up first,
and the RECOVER form. Why they stop: SINTRAN runs background programs on protection ring 0 ("Background programs use
ring 0", NDInsight `Developer/MON/Monitor Calls.md`, line 29981, citing the SINTRAN III Real Time Guide ND-860133),
and the instructions at the stops are ones that ring 0 may not run (nd100x `cpu_instr.c` line 158 allows them in
rings 2 and 3 only; that is nd100x's comment, not a manual). The tests' own sheets give an operator's-panel start
address (ND-10324E, BIG-RAND: "Start address: 0, Restart address: 20"); a sentence "not under SINTRAN" was not found.
The instruction at each stop, decoded from the :BPUN's block (after `!`: address, count, words) with `nd100-dis`
(`~/p10-evidence/P1-hardware-tests/stop-instructions.txt`). Where the word at the stop is not privileged, the word
before it is shown (the stop then names the word after the instruction):

| Instruction at the stop | Programs |
|---|---|
| IOX 306/303/302/307 (console) | 100-ERRCOR-2339B, DS1172-2282C, FLOATING-1529D, S1172-2235C, STC-RUNNER-2410B, STC-TEST-2411E, SUPER-RAND-2222C, TERMBUF-1751A, FOUR-CH-1418E (-1), PROCES-PAN-1865A (-1), T-32B-FLOA-1860B (-1), TANB-MAG-1559H (-1), TESTMONO-1534A (-1) |
| IOX 313 (terminal 2) | BIG-RAND-1876C, BIMS-1871C, CARDR-1642A, CHATA-1832A, DSERV-1395A, EXTEN-ONE-1519B, PFAIL-1355G, RTC-12-1902B, TLINE-1541B, TREAL-1399B, TREPU-1269C, TSTAD-1870B |
| IOX 5xx (discs: 515, 535, 545, 555), IOX 1562, IOX 764 | DRUMS-1297A, FL-LOOPS-1996A, HPMAG-1523C, TCODR-1299A, TECOD-1451E, MEMTOF (-1), ND500-MONITOR (-1) |
| IOT 3001 | MAIN-GRAFS (-1) |
| TRA STS, TRR PID/PCR/IIE (system registers) | CACHE-2063D, ECCTEST-2224B, PASCAN-2226A, TWO-CHECK-1190A (-1), ERRCOR-2112A (-1), INTER-T-2233A (-1) |
| IOF, POF (interrupts, paging off) | THREE-CH-1528D, ES-PICT-2216A (-1), PARAL-BYTE-1942C (-1), PFAIL-12-1940B (-1) |
| IDENT PL12, WAIT, IRR, EXR | GREMS-2231G (-1), MINI-LOAD-H00 (-1), RGCHK-1543D (-1), ONE-CHECK-1192A (-1), BIGFUNC-1824I (-1), 1158-SIMPL-2219A (-1), HDLC-2-2370A (-1) |
| not found: STZ at the stop, a zero word before it | TTEST-1206A |

Lane C then ran the three that differed with 240 s waits (`~/lc2-work/l2-c`, `l2-d`, transcripts read): CACHE-2063D
gives ERROR 24 AT 15221 and MAIN-GRAFS ERROR 24 AT 4 on lane 2 too (the 20 s wait above was too short), and
ND500-MONITOR gives 4B, 40003B or no stop depending on the program run before it, on both lanes the same for the same
order. So all 51 are the same as lane 2, marked so in their rows, and question 6 is gone.

**TCP-M install, run on the copy of the root (`~/p10-work/root`), as SYSTEM** (`~/p10-evidence/phase5/round10b-screens.json`):

| Line | sintranx's answer | Named stop |
|---|---|---|
| `@MODE (TCP-IP)DEFINE-TCPP-D02:MODE,,` and DEFINE-FTPRT | `@DMAC` gives `DMAC: not in sintranx yet`, then `)RESSM` ILLEGAL COMMAND, BATCH JOB ABORTED | DMAC not built |
| `@MODE (TCP-IP)TCP-IP-LO-D02:MODE,,` | `@OPERATOR` not done on a terminal other than 1; `@ABORT tcpp/ftprt/popwr` ILLEGAL PARAMETER (no such RT programs yet); `@(TCP-IP)PO-STOP-D02 0` stops at MON 70B `PRLS 2240B 1` not built; RT LOADER: CLEAR-SEG TCPPS gives SEGMENT NAME NOT DEFINED (as on a first install, tcp-ip.md), `DEL-SEG-NAME` refused as a shortened name not measured, `NEW-BACK-SEGMENT` ILLEGAL COMMAND, BATCH JOB ABORTED | RT LOADER DEL-SEG-NAME and NEW-BACK-SEGMENT; PRLS through MON 70B |
| `@DUMP-PROGRAM-REENTRANT TELNET-CLIEN-D (TCP-IP)TELNET-CLIEN-D01:PROG` (and FTP, RSH) | `not done: DUMP-PROGRAM-REENTRANT without its file or segment name (not measured)` | the two-parameter form of DUMP-PROGRAM-REENTRANT |
| `@MODE (TCP-IP)TCP-START-D02:MODE,,` | the same OPERATOR, ABORT and PO-STOP stops; `@RT TCPP`, `@RT FTPRT` ILLEGAL PARAMETER (TCPP was never declared) | follows from the lines above |
| `TELNET-CLIEN-D`, `FTP-CLIEN-D` | NO SUCH FILE NAME (the reentrant names were never made) | follows |

The TCP group started by full name as SYSTEM: TCPIP-MONITOR prints `TCPIP-MONIT-100 version D00 of October 22, 1991`,
then stops at MON 200B XFSMC not built; TCPP-D02 stops at MON 125B not built; FTP-SERVER-C07 at MON 200B XFSMC;
FTPRT-D02 prints nothing; RSH-CLIEN-D01 starts (`RSH CLIENT ND-211154D01 - April 18, 1990`, `Rsh>`); PO-STOP-D02 0 at
MON 70B PRLS; TELNET-SERV-B05 at MON 315B function 12B (question 4).

USER ENVIRONMENT D03 or newer (asked by TCPP D02): searched on the 141 disc images and 292 floppies. No UE program of
version D or later was found; only the error-text files UE-ERMSG-EN-D00/D02/D06, UE-ERMSG-NO-D02 and UE-ERMSG-SW-D00
(UE-ERMSG-EN-D06 is on WD0-TCP.IMG, HDD/1325.img, c3-recovered and others). List: `~/p10-work/tcpsearch/ue.txt`.

**The 49 rows left (task 2)**, each started as the user of its row (LOGOUT, ESCAPE, user, blank password), HELP
typed, then ESCAPE. Results are in the rows (`~/p10-evidence/phase5/round10b-screens.json`, `round10c-screens.json`;
UE-FUNC-NO-B01, UE-INST-C07, UE-INSTALL-C and UE-LOGIN-C03 from `round10-screens.txt`): 16 start, 19 stop at
something not built, 12 print nothing, 2 stop on a file. New stops seen: GetUserEntry (44B) of user UTILITY
(USERS.JSON has no `ndfs.enter_count` for UTILITY; ERFAR-S, TO-B06), UEAdministrator (321B) function 7 (UE-INST-C07,
UE-INSTALL-C, UE-LOGIN-C03, UE-MEMAIN-C03, UE-RUN-C03, UE-RUN-NO-B02, UTBILDNING, XCOM-L02), MON 70B with an empty
name (UE-LOGIN-NO-B00) and with `UE-RUN` (UE-MENU-C00), ErrorMessage 65B number 10066B (UE-PMAN-NO-B00), StopRTProgram
105B (UE-PSERVER-C03, after `Cannot open the error message file: UE-ERMSG-EN-D:ERR`), XSCRS `*VISSERVER`
(VISI-SERVER-A05), XFCLS of port 0 (PC-FT-B00), TerminalLineInfo 332B (SNA-3270-SW-C032), LAMUFunction 315B 12B
(XBU0001R), OpenFileInfo 257B (XIN0001U-A00).

**Games and G6, retested as GAMES and KERMIT.** MACMAN-32-NO shows its title and `Skriv navnet ditt`; ESCAPE gives
USER BREAK, with no `Failed to open PASCAL-ERR` any more. The floppy's -48 copies, now in GAMES, start:
MACMAN-48-NO (title, name prompt), MASTERMIND-48-NO (`Velkommen til M A S T E R M I N D`), DIGGER-48-NO (title),
FIDO-48-NO (`Velkommen til`). The G1 stops (ERROR 24 for MACMAN-48-NO and MASTERMIND-48-NO, nothing from DIGGER-48-NO)
came from the NO-GA copies, which differ from the floppy (1007 to 15781 bytes). KERMIT answers `HELP\r` with its
command list (the run typed a backslash and r; HELP itself was not given cleanly), and no PASCAL-ERR message.
P2 and P3 (task 3 and 4) were not run again this round.

Counts, phase 5 (283 rows installed, all tested now):

| | round 9 | round 10 |
|---|---|---|
| start (banner or prompt, no stop) | 85 | 101 |
| same as lane 2 (the hardware tests) | 0 | 51 |
| stop on a file (P2) | 40 | 42 |
| print nothing (P3) | 31 | 43 |
| stop at something not built | 27 + 51 hardware tests counted RED | 46 |
| not tested | 49 | 0 |

## Compiler output, byte comparison (round 10, phase 2)

The question: are the files the compilers write on sintranx the same bytes as on real SINTRAN, or only the
messages? sintranx: `~/repos/sintranx` master 6118607 as the checkout stood (ndmonlib pin ee5355b, nd100x pin
b43cd0b, both moved in the checkout and not committed), built Release into `~/cmp-work/build`, headless, on a copy
of the test root in `~/cmp-work/root` with `link` taken out of XMSG.json, MCP port 5887 (checked free first), as
SYSTEM. Lane 2: SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`, own OUT-DIRs
`~/cmp-work/lane2-p100`, `lane2-cc2`, `lane2-p500c`), as SYSTEM. The same commands file on both (kept in
`~/p10-evidence/compare/`); only the start of an ND-500 program differs (lane 2 `ND PLANC-500-G00`, sintranx
`PLANC-500-G00:DOM`), and lane 2's ND Linker asks the terminal type the first time (answered 93). The lane-2 pack
has no MAC, PLANC-100, CC-100 or their libraries, so the test root's copies were put on it; PLANC-500-G00,
LINKER-B01, PLANC-LIB and the LINKER-AUTO jobs on the pack equal the test root's byte for byte.

Sources, all with CR LF and even parity, the same bytes on both lanes: MAC small `tests/npl/tutorial/ch01/T0101.mac`
(M1S), medium `tests/moncall/nd100/M307.MAC` (M2M, 8483 bytes); PLANC small `tests/oracle100/HELLO.PLNC` (P1S),
medium `tests/oracle100/LVP.PLNC` (P2M, 214 lines, prints 64), for PLANC-100 and PLANC-500; C small
`tools/image/nd500-probes/HW.C` (C1S). No medium C source: every other C source in the repository includes
stdio.h, which no disc in the test root holds (both lanes: `Can't find include file stdio.h`); none invented.
FORTRAN and PASCAL: no source, as round 8.

A file whose `.xat` says `ndfs.parity` is kept on the host without parity (ndmonlib docs/parity.md); it was
compared as a program reads it, with even parity added to every byte. Without that step every listing byte
with bit 7 set differs.

| Compiler | File | Lane 2 / sintranx bytes | Result |
|---|---|---|---|
| MAC-1628C | M1SA:LIST | 35 / 35 | equal |
| MAC-1628C | M1SA:BRF, M2MA:BRF | 0 / 0 | equal: MAC wrote no object for either source on either lane |
| MAC-1628C | M1SA:PROG, M2MA:PROG (BRF-LINKER-C01, `No main entry` on both) | 2048 / 2048 | equal |
| MAC-1628C | M2MA:LIST | 10240 / 8704 | the first 8704 bytes equal; lane 2 has 1536 more zero bytes. Real difference, see (1) |
| MAC-1415C | M1SB:LIST, M1SB:BRF, M2MB:BRF | 35 / 35, 0 / 0 | equal |
| MAC-1415C | M2MB:LIST | 10240 / 8704 | as M2MA, see (1) |
| PLANC-100-A-I01 | P1S:BRF, P2M:BRF | 134 / 134, 1210 / 1210 | equal |
| PLANC-100-A-I01 | P1S:LIST, P2M:LIST | 229 / 229, 6530 / 6530 | equal |
| BRF-LINKER-C01 | P1SQ:PROG (HELLO, WORLD on both) | 4096 / 4096 | 1384 bytes differ from offset 2676 (counted from 0); data, not a stamp, see (2) |
| BRF-LINKER-C01 | P2MQ:PROG (64 on both) | 6144 / 6144 | 918 bytes differ from offset 5218; as (2) |
| CC-100-A | C1T:C (made by COPY-FILE from C1S:SYMB on each lane) | 42 / 42 | equal |
| CC-100-A | C1T:BRF | 132 / 132 | equal |
| CC-100-A | C1S:BRF from `CC-100-A C1S:SYMB` | 132 / 128 | lane 2 `Errors: none`; sintranx `"C1S:SYMB", line 5: illegal character: 000 (octal)`. Real difference, see (3) |
| BRF-LINKER-C01 | C1TQ:PROG (HELLO WORLD on both) | 137216 / 137216 | 1400 bytes differ from offset 10663; as (2) |
| PLANC-500-G00 | P1S5:NRF, P2M5:NRF | 164 / 164, 1026 / 1026 | equal |
| PLANC-500-G00 | P1S5:LIST, P2M5:LIST | 301 / 301, 8213 / 8213 | equal |
| LINKER-B01 | P1S5:DOM, P2M5:DOM (HELLO, WORLD and 64 on both) | 6301920 / 6301920, 6301964 / 6301964 | 2 bytes differ, offsets 0 and 1: a time stamp, see (4) |

1. **MAC, M2M: the last page is read differently.** The source has no end line, so MAC reads past the text;
   both lanes stop with `**** ERROR AT: 000564 **** I/O-ERROR NO SUCH PAGE`. sintranx's monitor-call log: MAC
   reads the source with ReadBlock (7B) in blocks of 256 words (512 bytes); block 21B (17) is answered error 22B
   NO SUCH PAGE, because ndmonlib's `mon_file_read_block` (src/support/mon_file_table.c) refuses a block that
   starts at or past the host file's byte count (8483). On SINTRAN the file has 5 pages of 2048 bytes (0-10239).
   Lane 2's listing is exactly 3 blocks (1536 bytes) longer and those bytes are zero: what MAC writes when it
   lists blocks 17, 18 and 19 read as zeros from the rest of page 4, before NO SUCH PAGE at block 20. That lane 2
   read those three blocks is taken from the listing's length and content; lane 2 has no monitor-call log for
   ND-100 programs. Cause: file reading, ReadBlock past the byte count but inside the last page.
2. **The linked :PROG files hold leftover memory on lane 2.** Every differing byte is zero on sintranx. On lane 2
   they lie past the words the loaded modules fill (P1SQ: program ends at 002072B words = byte 2164) and hold
   pieces of the program run before on the same terminal: in P1SQ and P2MQ, bytes found in PLANC-100-A-I01:PROG
   (P1SQ offset 2976 = PLANC-100-A-I01 offset 148914, text such as `Missing keyword, ENDIF/ENDCASE`); in C1TQ,
   bytes found in CC-COM-100:PROG (offsets 10663, 131072, 136433; the run at 12099-12261 not traced). The
   linker writes the :PROG with WriteToFile (120B) of whole 1024-word pages from its own memory (sintranx log
   #281, #282), so what is in the untouched words is what that memory held. sintranx starts every program on a
   fresh, zeroed CPU (nd100x run library); real SINTRAN does not clear it. Not code: the programs run the same on
   both lanes. Cause: memory of a program at start.
3. **CC-100-A on a source of type :SYMB.** The same 42 bytes compile on sintranx as C1T:C and fail as C1S:SYMB.
   CC-100-A writes the preprocessed text (`# 1 "C1S:SYMB"` and the source, 58 bytes) from byte 0 of the terminal
   scratch file 100B with WriteToFile (120B). With an odd byte count (C1T:C, 55 bytes) it then sets the end with
   SetMaxBytes (73B); with an even count it does not. CC-COM-100 then asks GetBytesInFile (62B) on 100B and
   sintranx answers 024000B (10240 bytes): the scratch file `SCRATCH/SCRATCH02.DATA` has been 10240 bytes since
   2026-12-09 in the test root, and writing 58 bytes from 0 leaves that count. CC-COM-100 reads 1024 bytes, gets
   the text and then zeros, and stops at the first zero (line 5). Log: `~/p10-evidence/compare/CC-100/mon-log/`
   (CC-100-A ...020407 #103, CC-COM-100 ...020407 #25-#26). The same bytes and steps explain round 8's
   "flagged CR LF HW:C fails" (`HW:C` gives an even count; round 28 did not see it on a fresh root). What real
   SINTRAN gives as bytes in the scratch file after such a write was not measured; lane 2 compiled, so the
   compiler did not see the old bytes there. Cause: the byte count of the terminal scratch file (a monitor-call
   answer).
4. **The :DOM time stamp.** Word 0 of the domain file is the low 16 bits of the GetBasicTime (11B) answer the
   linker received: sintranx P1S5 001420B, P2M5 002466B (the linkers' monitor-call logs, call #53, `out
   W1=00000001420B` and `W1=00000002466B`); the two links were 11 s apart, and 002466B - 001420B = 1046B = 550
   basic time units of 20 ms = 11.0 s. Lane 2 gave 007604B (P1S5) and 011202B (P2M5) in this round's last run, and 005754B for P1S5 in an
   earlier run: time since the system started, different on every run. A time stamp; everything
   else in the 6 MB domains is equal.

No date, time, version or user stamp was found in any BRF, NRF or listing (they are equal). Evidence: both
lanes' files, the sintranx files as kept and as a program reads them, transcripts and monitor-call logs in
`~/p10-evidence/compare/<language>/` (MAC-1628C, MAC-1415C, PLANC-100, CC-100, PLANC-500). Nothing was fixed.

## Round 9: games leftovers, Phase 5 first pass, HDD/1325.img checked

sintranx: `~/repos/sintranx` master 3148119 as the checkout stood (other sessions' uncommitted changes in
`src/run`, `src/shell`, the nd100x and ndmonlib pins), built Release into `/tmp/p9build`; headless, on a copy of
the root in `~/p9-work/root` with `link` taken out of XMSG.json, MCP port 5897 (checked free first). No sintranx
was running on the test root (pgrep). Backup first: `root-backup-20261213-p9r9`. Each program was run as the
user of its row on a new terminal (LOGOUT, ESCAPE, user name, blank password). Screens were read when they had been
quiet for 2.5 s (games 4 s), never after a fixed sleep. Lane 2: SINTRAN III VSX/500 L under `flock /tmp/lane2.lock`,
OUT-DIRs `~/p9-work/lane2-games`, `lane2-p5a`, `lane2-p5b`, as user LANE2. Evidence for each stop that may be ours:
`~/p9-evidence/<program>/` (input files with .xat, the monitor-call log, README with build, root and user).

**Games (task 1).**

- The 5 "not judged" games: with a 4 s quiet wait SKATTEJAKT, XKATTEJAKT, ADVENTURE and SVHA-ADVENTURE answer
  the move (GREEN). SPILL-32 does not: after it opens SPILL-BRUKSANV:DATA (file 101B) and SPILL-HANGMAN:DATA, it
  calls InByte on 101B about 62000 times, each answered error 3B, and draws nothing. Lane 2 draws the game menu
  (`1 - Othello ... 0 - SLUTT`, `Angi spill nummer:`). A fault on our side; which answer differs has not been found
  (`~/p9-evidence/SPILL-32/`, with the lane-2 transcript).
- ORM: sintranx makes no monitor call at all, and ESCAPE gives USER BREAK AT 5B. The file is broken: pages 1-9 of
  ORM.PROG are all zero (checked on `~/p9-evidence/ORM/ORM.PROG`), and lane C measured on lane 2 that its start
  address is zero and that real SINTRAN also ends at USER BREAK AT 5B, only more slowly. Same as lane 2. (This
  round's lane-2 run gave ERROR 24 AT 27421; ILLEGAL INSTRUCTION; what made that run differ was not looked at.)
- BREAKOUT: the bytes written hold `DO YOU NEED INSTRUCTIONS (Y/N)?`. Lane C measured on lane 2 that SINTRAN drops
  NUL bytes, so the D lands in the cursor-address column and a real TDV 2200 also shows `O YOU NEED`. Same as
  lane 2.
- CASTLE: now prints `NO TERMINATION DEFINED!` and then the menu as escape codes, as lane 2 did in round 8; no
  stray codes. Same as lane 2 (lane 2 not run again this round).
- BACKGAMMON: sintranx draws the board and asks `Ditt trekk ?`. Lane 2 again: `BASIC RUN ERROR AT ADDRESS 124662:
  ZERO OR NEGATIVE MARGIN`. Before the board, sintranx's only monitor calls are GetBasicTime (11B) and CallCommand
  (70B) `HOLD 1,1`, so the margin does not come from a monitor-call answer. The same unknown as ORM
  (`~/p9-evidence/BACKGAMMON/`).

Counts, phase 4 (26): 17 GREEN, 7 same as lane 2 (CASTLE, ORM, BREAKOUT and the four G1), 2 RED (SPILL-32, BACKGAMMON).

**HDD/1325.img (task 3).** `ndtool --fsck -v` on a copy: IMAGE VERDICT FAILED, 598 files with a page that
another file also uses (pages cross-linked). 48 files in the root are byte-equal to their copy on 1325.img. Zero
pages alone prove nothing, since a :PROG has empty pages. The test used was this: the file is cross-linked on
1325.img, or it is all zero. For each such file the copy on ND archive `c3/2024/c3-recovered.img` was taken. That disc
fsck-checks DAMAGED only for 14 orphan pages, with no failed file, and it is the disc
`tools/image/lane2-planc100-i.sh` already names as holding the good PLANC-100-I01. 38 files were replaced, the old
copies moved to `ARCHIVE/ROUND9-2026-12-13/<user>/`, one line each in `ARCHIVE/phase9-install.log`:
BPUN-FILES DEBUGGER-F01, TPE-MON-100-B01; FLOPPY-USER COP-VERIFY-H00; SYSTEM CODPRO, CVS, DACBM, DEVTEST,
E-FORTRAN-100, IDB-SIMULATOR, JEC-B00, MELD-CONF-BITMSK, PICDISP-01/03/05/06/07/08/09/11/12/22,
PLANC-100-B-I01 (the root held the damaged copy; round 8's PLANC-100 test passed with it), PREP2B, STIN-CONFIG,
TELEFIX-A-TRAN-C, UUU:BPUN; TCP-IP FTP-CLIEN-D01, FTP-SERVER-C07, FTPRT-D02, PO-PWRFAIL-D02, RSH-CLIEN-D01,
TCP-SER-B0..B3-D02, TCPIP-MONITOR, TCPP-D02, TELNET-CLIEN-D01. Kept, because c3-recovered holds the same bytes:
SYSTEM J, MON321; TCP-IP PO-STOP-D02. The other 7 files equal to 1325.img are not cross-linked and not all zero.
They are ACCRT-F00, ACCOUN-SERV-PROG, START-OSEBERG, PICDISP-02/04, TELEFIX-A-RECE-C and WERRA-TEXT-PROC; they stay.
Where the TCP-IP files come from now (round 11, md5 of each root file against the same file on WD0-TCP.IMG in the
owner's TCP-M folder; the image's md5 64066f666b equals the round-10 copy): all 13 TCP-IP files named above (the 12
replaced from c3-recovered and PO-STOP-D02) are byte-equal to WD0-TCP.IMG, so the TCP-IP programs in the root are the
TCP-M copies, as the owner's rule asks. Nothing was replaced. (The task named 14 files; the list above holds 13.) The lists and both
fsck reports are in `~/p9-evidence/HDD-1325/`. PLANC-100-A-I01 in the root matches neither 1325.img nor c3-recovered; where it came from
was not looked at.

**Floppies first (owner rule, this round).** 292 floppy images under the ND archive and the five in nd100x were
listed with ndtool (read only). 107 Phase 5 programs and 193 files already in the root (NOTIS and NOTIS-DS not
counted) have a copy on a floppy. For the Phase 5 rows the floppy is now named in the Source column. None was
installed again from its floppy with the floppy's own install files this round: that is next round's first item.

**Phase 5 (task 2), first pass.** 283 rows were installed from the archived root copies under their target users.
These are the rows that are not LEFT OUT and are not the 7 NOTIS files that Phase 3 holds. KERMIT and MAG-TAPE were
added to USERS.JSON. Each was then started, one command was given (HELP, when the program was waiting for input),
then ESCAPE. Tested 234 of the 283; the pass stopped after UE-FUNC-C03:PROG (the next row in the plan's order is the first one
left). The 49 rows after it are installed but not tested. Results, by what the screen showed: 85 start (banner or
prompt, no stop); 51 RED with ERROR 24 ... PRIVILEGED INSTRUCTION (all of them :BPUN; P1); 40 stop on a file
(NO SUCH FILE NAME, END OF FILE, Failed to open; P2); 31 print nothing in 2.5 s (not judged; P3); 27 stop at
something sintranx has not built (P4-P8). Rows of this pass with a floppy copy carry "floppy:" in Source. The
results were put into each row automatically from the screen text, and the classes were sorted by a script, so
a few may be in the wrong class (the full-screen OE- programs print escape codes that the script did not
decode). The raw screens are in `~/p9-evidence/phase5-round9-screens.json`.

Measured on lane 2 this round:

| Program | sintranx | lane 2 | Judged |
|---|---|---|---|
| 100-ERRCOR-2339B, CHATA-1832A (:BPUN) | ERROR 24 AT 4556 / AT 1215; PRIVILEGED INSTRUCTION | the same at the same addresses | same as lane 2 |
| TPE-MON-100-B01:BPUN | the damaged 1325 copy: END OF FILE (tested before the replacement) | the c3-recovered copy: TPE Monitor B01 banner, `TPE>`; ESCAPE does not leave it | test again |
| ACC-S-32-203900A | NO SUCH FILE NAME | NO SUCH FILE NAME (a file-system error at BAK01.66154B) | same as lane 2 |
| CLEAR-DEVICE | `CLEAR-DEVICE: not in sintranx yet` | `PROTECTED COMMAND` (the name is a SINTRAN command, LANE2 is not SYSTEM) | the command is missing in ndmonlib |
| DB-GRAFS:BPUN | prints nothing, ESCAPE gives USER BREAK AT 0B | ` - STACK OVERFLOW AT 076522B` | differs |
| ECHOMA | stops at a call that is not built | `ESINI (SLINIT) FAILED, -STATUS -20229` | both fail; ours first at the call |

## Phase 5 blockers (round 9, ranked by programs blocked)

| # | Stop | Programs |
|---|---|---|
| P1 | :BPUN stand-alone test programs stop at ERROR 24 PRIVILEGED INSTRUCTION. Round 10: all 51 the same as lane 2 (48 in this round's 20 s run, CACHE-2063D and MAIN-GRAFS with lane C's 240 s waits, ND500-MONITOR depends on the program run before it, the same on both lanes for the same order). Closed as same as lane 2 | 0 (51 same as lane 2) |
| P2 | a file the program opens is not in the root: PICDISP-01..22 (13), the ND-500 installers IN-CONV/IN-LINK/IN-NLL, the linkers (MELD, NORA, PICASSO), ACC-S-32/48 (same as lane 2), KERMIT's help and PASCAL-ERR, ER-S3WD-LOG:DATA, DRAW-PDRIVER's input. Each needs its data files from its own disc or floppy | 40 |
| P3 | prints nothing within 2.5 s: OR-*-C00 (8), PG-*-K66 (6), OEC-EDIT, OES-NEXT, TELEFIX-A (2), STAR-TREK, GREP and more. DB-GRAFS differs from lane 2 (lane 2: STACK OVERFLOW AT 076522B). The rest is not judged | 31 |
| P4 | MON 60B from an ND-100 program is not built (OEP-PERFO-A00 and 4 more) | 5 |
| P5 | MON 200B XMSGFunction XFSMC is not built (read on ECHOMA's screen; ECHOPL, ECHOUD, FINGER and one more end with the same X=000004B line). On lane 2 ECHOMA fails later anyway (ESINI (SLINIT) FAILED -20229: no Ethernet) | 5 |
| P6 | LOAD-BINARY: not done: a :BPUN that ends inside its block (CONFIGURATIO-C08 and 3 more) | 4 |
| P7 | a SINTRAN command or mode-file line not built: CLEAR-DEVICE (lane 2 has the command), SET-LOCAL-MODE, TERM-STAT, RELEASE-DIRECTORY, DELETE-USER-FILES, the XEROX:INIT line of FONTLOAD, a TEMP-FILE line | 7 |
| P8 | single monitor calls not built: 5B (OEB-BCKUP-A00), 167B (GRAFS), 232B, OutBufferSpace 67B on device 45B, and two whose call the shortened screen text does not name | 6 |

## Phase 4 blockers (round 9, ranked by programs blocked)

| # | Stop | Programs |
|---|---|---|
| G1 | ERROR 24 at the same address on sintranx and lane 2 (KALENDER, MACMAN-48-NO, MASTERMIND-48-NO), DIGGER-48-NO prints nothing on both. Both lanes run the nd100x CPU, so "same as lane 2" does not clear the CPU. Whether the -48- versions need a CPU with 48-bit floating point: GUESS, NOT VALIDATED | 4 |
| G7 | the program runs differently on sintranx and on lane 2, with no monitor call in between: BACKGAMMON (lane 2 ZERO OR NEGATIVE MARGIN, sintranx draws the board). The load or the start state differs: GUESS, NOT VALIDATED. Evidence `~/p9-evidence/BACKGAMMON/` | 1 |
| G8 | SPILL-32 loops on InByte of SPILL-BRUKSANV:DATA, each read answered error 3B; lane 2 draws the menu. Evidence `~/p9-evidence/SPILL-32/`. Cause found (round 30): not a monitor call. SPILL-32 is FORTRAN linked for the 32-bit floating point unit: its line count compares each byte with LF by NLZ and FSB on two-word numbers (133645B-133655B). sintranx runs ND-100 programs on the run library's machine, which has the 48-bit unit (nd100x nd100_run_machine_defaults: fpp_bits 48); there FSB of LF minus LF never gives 0, so no line ends and the reads run past the end of the file. Lane 2's machine has `fpp = 32` (ND-120/CX). Run in nd100x --shell: SPILL-32 gets past the file with fpp 32 and loops with 48; SPILL-48 gets past it with 48 and loops with 32. Which unit the sintranx machine has is the owner's to decide (the test system holds both -32- and -48- programs) | 1 |
| G6 | MACMAN-32-NO after ESCAPE: `Failed to open PASCAL-ERR`; (SYSTEM)PASCAL-ERR:SYMB is on no disc's SYSTEM. KERMIT gives the same message after HELP (Phase 5) | 1 (+ KERMIT) |

G2 (slow answers) is closed by longer waits. G4 (ORM) and G5 (BREAKOUT) are closed as the same as lane 2: lane C measured both (ORM.PROG is broken; SINTRAN drops NUL bytes). G3 is now G7.
## Round 8: run-time libraries, DDBTABLES for LINKER-B01, UE-ERMSG-EN-B, phase 4 games

sintranx: `~/repos/sintranx` master 3148119 as the checkout stood (other sessions' uncommitted changes in
`src/run`, `src/shell`, the nd100x and ndmonlib pins), built Release into `/tmp/p8build`; headless (SDL dummy
video), on a copy of the root in `~/p8-work/root` with `link` taken out of XMSG.json, MCP port 5897 (checked
free first), as SYSTEM. Lane 2: SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh` under
`flock /tmp/lane2.lock`, own OUT-DIR `~/p8-work/lane2-g`), as user LANE2. No sintranx was running on the test
root (pgrep). Backup first: `root-backup-20261213-p8r8`. Every file taken off a disc with `ndtool -x --xat`, its
byte count equal to the disc's listing; one line each in `ARCHIVE/phase8-install.log`; a name already in the
root was never written over.

**Installed into root/SYSTEM** (as the discs lay them out: all in SYSTEM):

| Language | Files | Disc |
|---|---|---|
| PLANC-100 | PLANC-1BANK-I01:BRF, PLANC-2BANK-I01:BRF (the version of PLANC-100-A-I01; question 5) | HDD/c3-k-bd-files.img |
| C, ND-100 | CC-1HEADER-A, CC-1BANK-A, CC-1TRAILER-A, CC-2HEADER-A, CC-2BANK-A, CC-2TRAILER-A (:BRF) | disc 3, BIGDISK0-L |
| FORTRAN, ND-100 | E-FORT-1BANK, E-FORT-2BANK, FORT32-1BANK-G02, FORT32-2BANK-G02 (:BRF) | HDD/c3-k-bd-files.img |
| FORTRAN, ND-100 | FTNLIBR-2091F, FTNRTLIBR-2092F (:BRF; the only copies of these versions, on disc 6) | disc 6, SMD0 |
| ND-500 | PLANC-LIB, NC-LIB, CAT-LIB, USLIB3, MON-CALL-LIB-A00 (:NRF) | lane-2 L pack |
| LINKER-B01 | DDBTABLES-G06:VTM; LINKER-AUTO, LINKER-AUTO-PLNC, LINKER-AUTO-C, LINKER-AUTO-FORT (:JOB) | lane-2 L pack |
| COB-GEN, PLANC-GEN | UE-ERMSG-EN-B00:ERR (82688 bytes) | the COB-GEN-C00 floppy, ND archive S/COBOL/8_nd_f17b_10535c00-xx-1d_fe.img (FLOPPY-USER) |

- **HDD/1325.img (disc 5) has pages of zeros inside files.** Its PLANC-1BANK-I01 does not start as BRF
  (062021B, not 015017B) and the BRF Linker said `File does not contain BRF-code`; its E-FORT-1BANK is all
  zeros; its PLANC-2BANK-I01, E-FORT-2BANK and both FORT32-G02 hold fewer non-zero bytes than the copies on
  HDD/c3-k-bd-files.img and HDD/COPYTEST.IMG, which agree with each other (and with 9 more images for
  PLANC-1BANK-I01). The six were taken from c3-k-bd-files.img instead. Other files taken from disc 5 were not
  checked this way.
- **BASIC:** BASIC:PROG came from disc 3, which has no BASLIBR; BASLIBR-2001G is only under user
  OTS-CRS-BRF-1 (disc 5), BASLIBR-H00 only on cv/BD.IMG. None installed; whether BASIC needs one was not looked at.
- **C, ND-500:** NC-LIB:NRF is installed, but NC-A06 still stops at P4, so nothing was linked with it.
- **UE-ERMSG-EN-B:** no disc holds a file named exactly that except cv/BD.IMG (21248 bytes). The disc COB-GEN
  came from is its floppy, which holds B00. PLANC-GEN-A00's floppy (tingo/8_nd_f17b_planc-screen-h.img) holds no
  EN-B file. B00 serves both (they name it `UE-ERMSG-EN-B`).

**Real tests** (the round-7 sources, flagged with ndparity, in the work root only):

| Language | Steps | Result |
|---|---|---|
| PLANC-100 | PLANC-100-A-I01 `COMPILE HELLO:PLNC,"HELLO:LIST","HELLO:BRF"`; BRF-LINKER-C01 `PROGRAM-FILE "HELLOQ"`, `LOAD HELLO:BRF`, `LOAD PLANC-1BANK-I01`, `EXIT`; `HELLOQ` | GREEN: 8 Lines compiled, no undefined entries, prints HELLO, WORLD |
| C, ND-100 | CC-100-A HWF:C; BRF-LINKER-C01 CC-2HEADER-A, HWF:BRF, CC-2BANK-A, CC-2TRAILER-A; `HWQ` | GREEN: Errors none, prints HELLO WORLD. With the 1-bank set: `Mixed one/two bank routines` (CC-100-A makes 2-bank code) |
| PLANC-500 | PLANC-500-G00 COMPILE; LINKER-B01 `OPEN-DOMAIN "HELLO5"`, `LOAD HELLO5`, `CLOSE`, `EXIT` (as tools/oracle/planc500-oracle.sh); `HELLO5` | GREEN: CLOSE runs LINKER-AUTO-PLNC:JOB, which SPECIAL-LOADs (SYSTEM)PLANC-LIB (PLANC-LIB-F00); prints HELLO, WORLD. HELLO5:DOM is 6301920 bytes on the host, not looked at |
| FORTRAN, BASIC | - | no source of these in the nd-lang tests, none invented |

LINKER-B01's HELP printed nothing and the linker did not come back until ESCAPE.

**Source parity (task from the owner's rule, ndmonlib docs/parity.md).** The rule: a source written on a PC is
kept plain and flagged (`ndparity FLAG`, the usual way since 2026-12-01), or copied in raw with the parity added
(`ndparity COPY-IN`); no file is converted by guessing. Round 7's sources did neither: HELLOE:PLNC, HWE:C and
T0101E:MAC were raw copies with parity, made without ndparity (each equals `ndparity ADD` of the plain copy,
byte for byte), and the plain HELLO:PLNC, HW:C, T0101:MAC carried no flag. Round 8 flagged them with ndparity
(built from `~/repos/ndmonlib` into `/tmp/p8build/ndparity-build`). The way the owner would do it:
`ndparity --root <root> COPY-IN hello.plnc "(USER)HELLO:PLNC"`, or put the file there and
`ndparity FLAG <root>/USER/HELLO.PLNC`. Measured with them:

| Source | Kept | CC-100-A |
|---|---|---|
| repo HW.C (LF line ends, 38 bytes) | flagged | Errors: none |
| repo HW.C | raw, `ndparity COPY-IN` | Errors: none |
| round-7 HW:C (CR LF line ends, 42 bytes) | flagged | `"HW:C", line 5: illegal character: 000 (octal)`, `cannot recover from earlier errors` |
| round-7 HWE:C (the same 42 bytes with parity) | raw | Errors: none |

The same bytes reach the compiler both ways (the monitor-call log shows ReadFromFile 117B giving 166741B ... with
parity from the flagged file), yet the flagged CR LF file fails. A defect in the flagged path, sent to the MON
lane; cause not found. MON lane, round 28: not reproduced on build-20261213-2250 with HW.C CR LF + FLAG
(tools/image/nd500-probes/HW.C with CR LF, 42 bytes, `ndparity FLAG`, CC-100-A HW:C as SYSTEM in headless
sintranx: Errors: none, Code 14w); the failing file was not kept. PLANC-100, PLANC-500 and NPL read flagged sources without fault.

**Phase 4, games.** Installed as the discs lay them out, under the users of "Where each program goes" (that
section wins over the Target user column): disc 3's user NO-GA whole (29 files), disc 4's (110.2/HD00) user
GAMES whole (41 files, the -32- games with their data and DDBTABLES), disc 6's (SMD0) user GAMES (9 files) and
user ADV-ENG whole (32 files). Users NO-GA and ADV-ENG added to USERS.JSON (indexes 25, 26). DUNGEON and its
data were already in root/GAMES. Disc 3's LIST-RANKING:PROG is 4096 bytes against 12288 in the archive and
sintranx refused it (`Bank1 needs words 000000B to 01324`): moved to `ARCHIVE/ROUND8-2026-12-13`, the 12288-byte
copy put in NO-GA. The data files of the -32- and -48- games have the same names and differ (disc 4 exact
byte counts, disc 3 whole pages); with the users apart, both sets are kept. Each game was started by name as
its user on a new terminal, then one move, then ESCAPE; the ones that differed were run on lane 2.

Counts, phase 4 (26): 12 GREEN, 5 same as lane 2, 2 RED, 2 differ from lane 2 (sintranx goes further; not
judged), 5 start shown but the move got no answer in 2.5 s (not judged).

## Phase 4 blockers (round 8, ranked by programs blocked)

| # | Stop | Programs |
|---|---|---|
| G1 | ERROR 24 at the same address on sintranx and lane 2 (KALENDER PRIVILEGED 140351, MACMAN-48-NO PRIVILEGED 162606, MASTERMIND-48-NO ILLEGAL 64104), DIGGER-48-NO prints nothing on both. Both lanes run the nd100x CPU, so "same as lane 2" does not clear the CPU. Whether the -48- versions need a CPU with 48-bit floating point: GUESS, NOT VALIDATED | 4 |
| G2 | start shown, the move not answered within 2.5 s: SKATTEJAKT (N), XKATTEJAKT and ADVENTURE ("Are you a wizard?" NO), SVHA-ADVENTURE (the banner stays), SPILL-32 ("... du m} vente"). Needs a longer wait or the right key, then lane 2 | 5 |
| G3 | screen differs from lane 2: CASTLE (lane 2: NO TERMINATION DEFINED! then the menu as escape codes; sintranx draws the menu with stray "#6", "Ng", "Ni"), BACKGAMMON (lane 2: BASIC RUN ERROR AT ADDRESS 124662: ZERO OR NEGATIVE MARGIN; sintranx draws the board with "#6" codes). The terminal type each lane gives the program was not compared | 2 |
| G4 | ORM: sintranx prints nothing and waits (ESCAPE: USER BREAK AT 5B); lane 2: ERROR 24 AT 27421; ILLEGAL INSTRUCTION. MON lane, round 28: not a MON item - in sintranx ORM makes no monitor call at all before the ESCAPE (MON log empty); (NO-GA)ORM.PROG.xat lists pages 1-9, 18, 20, 21, 28 as holes, so the program runs into words the file does not hold. How the :PROG start and the holes are loaded belongs to the loader | 1 |
| G5 | BREAKOUT: sintranx shows only "O YOU NEED" at column 68; lane 2 prints "  DO YOU NEED INSTRUCTIONS (Y/N)? ". MON lane, round 28: not a MON item - the program's 2B calls (sintranx MON log) give 031B, 020B 0 0, 020B 002B, two spaces, 020B 002B 0, then DO YOU NEED INSTRUCTIONS (Y/N)? and a space, every byte as the program gave it; so the program hands the D to 2B and the screen of sintranx does not show it while it handles the 020B codes (how its terminal reads 020B was not read); the lane-2 console shows them as text. Which terminal the game is written for, and what terminal type each lane gives it, was not compared | 1 |
| G6 | MACMAN-32-NO after ESCAPE: `Failed to open PASCAL-ERR / NO SUCH FILE NAME / IN LINE 209`; it opens (SYSTEM)PASCAL-ERR:SYMB. No disc keeps one in SYSTEM (disc 4 has PASCAL-ERR-J under GAMES; only cv/BD.IMG has (SYSTEM)PASCAL-ERR-J). Not run on lane 2 | 1 (the game itself is GREEN) |

## Round 27: NOTIS-IR and NOTIS-DRAW-B reach their prompts, PO-STOP-D02, the TCP-IP RT LOADER lines (2026-12-14)

sintranx: built from the sintranx checkout at 685b7bf with its submodules (ndmonlib 8021df5, nd100x 5ff5e99); for the
TCP-IP lines a second build of the same checkout against the ndmonlib working tree (`SX_NDMONLIB_DIR`). Run with no
window on a copy of the owner's root (XMSG link removed, MCP port 5893), as SYSTEM. Lane 2 = SINTRAN III VSX/500 L on
nd100x, run by Claude (`tools/image/lane2-nd100.sh`, `lane2-commands.sh`), SYSTEM.

| Program or line | Lane 2 | sintranx now |
|---|---|---|
| NOTIS-IR-SW-G (after `MODE (NOTIS)IR-100-DUMP-G:MODE`) | banner, `Formulärsdatabasen finns inte`, prompt `IR:` (round 24) | the same: banner `NOTIS-IR-100 - Ver. G03 - 1987-11-01`, the ruler line, `Formul{rsdatabasen finns inte`, `IR:`. No terminal-type question: sintranx gives the type from its own table. Item done; no code change was needed (ndmonlib 8021df5 has the 122B) |
| NOTIS-DRAW-B (after `MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,`) | menu (round 23) | menu: `DRAW: Draw Library Manipulate Pen Font Archive View Services NOTIS`, `ND-211016 B04 NOTIS-DRAW`. Its files (DRAW0-3-B04:PROG and the rest) are already in the owner's root under NOTIS; no floppy in the archive catalogue holds a DRAW file. Not run in the owner's root: see below |
| `(TCP-IP)PO-STOP-D02 0`, MON 255B (A, X 2240B, T 7 and T 5) | probe MPIO: P+1, T 177746B (-32B Illegal LDN), A X as loaded; also 2241B | built in ndmonlib 93c54d6: PO-STOP-D02 prints nothing and ends, as lane 2 |
| RT LOADER `DEL-SEG-NAME TCPPS` | TCL1: DELETE-SEGMENT-NAME (SEGMENT NAME NOT DEFINED for a new name, nothing for a named segment) | built in ndmonlib 9e1eac0 (a short name that fits one command part by part) |
| `NEW-BACK-SEGMENT TCPPS,,DM,,,,,` | TCL1: `NEW SEGMENT NO:   132`; WRITE-SEGMENT then showed ring 0, DEMAND | built in ndmonlib 81ce285 (NEW-BACKGROUND-SEGMENT, the segment marked) |
| `READ-PROGFILE (TCP-IP)tcpp-D02,TCPPS,,,,,` | TCL1: nothing printed; WRITE-SEGMENT TCPPS `0 111777` (TCPP-D02's Bank 1 to its page's end) | built in ndmonlib 9afc274 (the load operation's one segment named) |
| CLEAR-SEG of a name no segment has | TCL1: SEGMENT NAME NOT DEFINED | the same (was already built) |

Lane-2 run files: `tools/image/nd100-probes/MPIO.MAC`, `tools/image/lane2-commands/TCL1.cmds`. In TCL1 the first
CLEAR-SEG line went in as the answer to HELP's `COMMAND:` question, so its answer (NO SUCH FILE NAME, PARAMETER NO. 2
IS ILLEGAL) says nothing about CLEAR-SEGMENT. The rest of TCL1 (DECLARE-PROGRAM, END-LOAD, YES, CHANGE-RT-DESCRIPTION
printed nothing; WRITE-SEGMENT printed its table) is the measurement for the next lines of TCP-IP-LO-D02.

**The whole TCP-IP-LO-D02 on lane 2** (run TCL2: a copy of the lane-2 pack with user TCP-IP and every TCP-IP file of
the TCP-M image put there, as SYSTEM): every line ran. OPERATOR printed `***09.34.40 TERMINAL 1:` and the text; the
three ABORTs ILLEGAL PARAMETER; PO-STOP-D02 nothing; the RT LOADER made TCPPS 132B, TCPS0B0 to TCPS0B3 133B to 136B,
FTPS0 137B, popwr 140B, each CLEAR-SEGMENT and DELETE-SEGMENT-NAME of a new name SEGMENT NAME NOT DEFINED, the rest
nothing; both DEFINE modes ran DMAC (`* DMAC-1915G *`, the S3PATCH and S3CP symbols, `PSSD/106660 ^+16/000000`, server
names TCPP and FTPRT written). LIST-RT-DESCRIPTION TCPP: segment 132B, page tables 1B 1B, ring 2, priority 30B, start
20B. WRITE-SEGMENT: TCPPS `0 111777 17763 0 0 1 RFW DEMAND`, TCPS0B0 `0 177777 20030 0 0 2 RFW NON DEMAND`, FTPS0
`0 45777 20430 0 0 1 RFW NON DEMAND`. The MASS ADDR. column goes up by each segment's page count (17763B + 45B pages
of TCPPS = 20030B; + 4 x 100B pages of TCPS0B0-B3 = 20430B): SINTRAN gives out segment-file pages in order, from a
start that is the pack's own (17763B was also COSPOOL's first page on this pack).

**Next TCP-IP stop in sintranx: WRITE-SEGMENT TCPPS** (after READ-PROGFILE, DECLARE-PROGRAM, END-LOAD,
CHANGE-RT-DESCRIPTION, which now run). ndmonlib stops it by name because it keeps no SINTRAN segment file, so it has
no MASS ADDR. to print. Building it needs a decision: either sintranx keeps a segment-file page counter of its own
(its start value is then sintranx's, not a measured number), or the line stays stopped.

Not done this round:
- **NOTIS-DRAW-B in the owner's root.** Its files are there already; installing it means running its load file in
  that root, and that root's XMSG settings link to the D100 (the rule is never to link to it), and its start build
  (build-20261214-0058) does not have the page fix NOTIS-DRAW-B needs. Not done.
- **DMAC** (`DEFINE-TCPP-D02:MODE`): it patches SINTRAN's own memory (`)CLOAD S3PATCH`, the server table entry 7B
  and the name TCPP on the command segment). sintranx has no SINTRAN memory to patch; this is question 3 at the top
  of this page. Not built.
- **ENTER-DIRECTORY of a floppy image**: not started.

## Round 25: the NOTIS programs on the page fix, the never-written page, two TCP-IP install lines (2026-12-14)

sintranx: the round-24 build dir, built again against ndmonlib 4410298 and nd100x 89b6ac6 (later e975880 for the
TCP-IP lines), run with no window on the round-24 root copy (no link, MCP port 5893), as SYSTEM. Lane 2 = SINTRAN III
VSX/500 L on nd100x, run by Claude (`tools/image/lane2-commands.sh`, `lane2-nd100.sh`), ND_WORK_USER=SYSTEM, base the
pack `lane2-nd100.sh` left after `nd100-probes/MONSV.MAC`.

| Program or line | Lane 2 | sintranx before | sintranx now |
|---|---|---|---|
| NOTIS-BG | after terminal type 93: `Cannot find the BG-PRINTERS file ...`, `BG: Create  Work-area  Archive  Services`, the Create line (round 23) | page fault at 002000B | the same text as lane 2, and the Create line `Chart-description  Data-table  Page`. Phase 3 change |
| NOTIS-IR-SW-G | banner, `Formulärsdatabasen finns inte`, prompt `IR:` (round 24) | page fault at P=003032B | banner `NOTIS-IR-100 - Ver. G03 - 1987-11-01` and the ruler line, then stops at 122B ReserveResource: device 1223B, input part, wait flag 0, from an ND-100 program (not measured). Gets further: phase 3 change. Next: measure that 122B on lane 2 |
| NOTIS-DRAW-B | menu (round 23) | page fault | not in this root copy: `NO SUCH FILE NAME`. Not run |
| `DUMP-PROGRAM-REENTRANT TELNET-CLIEN-D (SYSTEM)TELNET-CLIEN-D01:PROG` (two parameters, the TCP-IP-LO-D02 line) | nothing printed; LIST-REENTRANT `6310B 6310B 132B TELNET-CLIEN-D`; the same form for PMONSV (SVTWO, 133B): its 322B of the name SVG found no segment (` N 177777`, ERROR 15 ILLEGAL SEGMENT NUMBER), so the segment has no name | stops: without its segment name (not measured) | built in ndmonlib e975880: nothing printed, `6310B 6310B 153B TELNET-CLIEN-D` (the next free number) |
| `PO-STOP-D02 0` (its 70B text `PRLS 2240B 1`, CR LF, a 0 byte, more bytes) | nothing printed, back at @ | stops at PRLS: the parameter `1` CR LF not measured | built in e975880 (the CR ends PRLS's parameters); it now stops at MON 255B (A 2240B, T 7), the next item |
| `PRLS` at @ (for the record) | `LOGICAL UNIT NUMBER:`; `PRLS 0`: `ILLEGAL PARAMETER` | not compared | |

Run files: `lane2-commands/SVF.cmds` and `DP2.cmds`.

**The never-written page (ndmonlib BUGS M139), measured** (SVF): MONSV as subsystem MONSVSUB, the first program after
log-in, then FL1 (lane C's probe, fills Bank 1 words 2000B-177777B), then MONSVSUB again. Both runs read case 2
`2N 000111 051001 000000 000333 051004 000132`: the page outside the areas (word 4000B) is 0, after FL1 too, and case
3's 222 was not there at the next run. So the page is not the memory an earlier program left, and the hook's zeros
(nd100x 215ab39) match: not changed. Only the first word of the page was read. The 044602B of the 2026-12-09 run
(`reentrant-subsystem-start-2026-12-09.md` section 7) is not explained. M139 written again in ndmonlib d119c25.

Not done this round: the RT LOADER's DEL-SEG-NAME, NEW-BACK-SEGMENT and CLEAR-SEGMENT; DMAC; entering a floppy
directory. No owner test build: NOTIS-BG and NOTIS-IR need ndmonlib 72b5ad5 and nd100x 215ab39 or later, and no
sintranx commit pins them yet (origin master pins ndmonlib ee5355b and nd100x b43cd0b; moving the pins is the XMSG
lane's). The owner's build-20261214-0058 does not have the fix.

## Round 24: NOTIS-BG, NOTIS-IR, NOTIS-CALC and NOTIS-WP against lane 2 (2026-12-14)

Lane 2 = SINTRAN III VSX/500 L on nd100x, run by Claude with `tools/image/lane2-commands.sh` and the command files
`lane2-commands/NIR.cmds`, `NCA.cmds` and `NWP.cmds`. Base: a copy of ND5000.IMG with user NOTIS added and the
program files of the sintranx test root put there. The reentrant lines of the NOTIS load files were typed as
SYSTEM. sintranx: a root copy, as SYSTEM.

| Program | Lane 2 | sintranx | State |
|---|---|---|---|
| NOTIS-BG, NOTIS-DRAW-B | menu drawn (round 23) | page fault at 002000B | fixed in ndmonlib 72b5ad5 + nd100x 215ab39 (ndmonlib BUGS M139): a segment page that the first 323B leaves out of the areas, never written, is now the program's own usable page |
| NOTIS-IR-SW-G | asks for the terminal type; after 93: banner `NOTIS-IR-100 - Ver. G03 - 1987-11-01`, `Formulärsdatabasen finns inte`, prompt `IR:` | page fault at P=003032B, address 003005B (call page 101B through page table 2, the same cause as M139) | see the check on the fixed build below |
| NOTIS-CALC-SW-D03 | asks for the terminal type; after 93: `NCALC-xx-D:NDPF  ERRCODE = 56B`, back at @ | `NCALC-xx-D:NDPF  ERRCODE = 56B`, back at @ | same as lane 2. The printer file **NCALC-xx-D:NDPF** (the name as the program prints it) is missing from the test root and from the files copied so far: the test lane should look for it on the NOTIS floppies |
| NOTIS-WP (WP-MAIN-N09), user NOTIS | `You must log in via USER-ENVIRONMENT`, back at @, no terminal-type question | the same text | same as lane 2: the pack has no User Environment. Nothing installed |

## Round 23: DUMP-REENTRANT from a :BPUN, the NOTIS load files, COS-HENT on SINTRAN K

**DUMP-REENTRANT** measured on lane 2 (`dump-reentrant-bpun-lane2-2026-12-13.md`, runs DRB, NTS, SHB) and built in
ndmonlib cf082ec. The segment is the block's own pages, filled through the RT LOADER's buffer, the same buffer as
DUMP-PROGRAM-REENTRANT. A start of -1 is kept as 177777B; starting such a subsystem stops by name. References moved:
nd500x db5ced0, nd100x b58b507. The sintranx references wait for lane B (its test run uses those checkouts).

**The 7 NOTIS load mode files** run on a root copy (build-20261213-2250). Lines that stopped or went wrong, measured on
lane 2 (`notis-load-lines-lane2-2026-12-13.md`) and fixed in cf082ec:
- `@@ ... @@` banner lines run nothing;
- RT LOADER `Y <comment>` lines are ignored;
- 17-character subsystem names are taken (TOO LONG SUBSYSTEM NAME at 18; NOTIS-CALC-SW-D03 is 17);
- IR-UPDATE-SW-G's bank, which starts inside a page and needs two buffer pieces, is built.

The steps after them (DS-LOAD and ID-LOAD: NEW-BACKGROUND-SEGMENT, READ-BINARY, READ-PROGFILE, WRITE-SEG,
DECLARE-PROGRAM, CHANGE-RT-DESCRIPTION; ID-LOAD's CLEAR-REENTRANT, RT-LOAD and DELETE-SEGMENT short forms) are to be
run again on a build with cf082ec.

**COS-HENT on 110.2** (`cos-xftra-mode-sintran-k-2026-12-13.md`): 110.2/HD00_imaged.img runs SINTRAN III VSX/500 K.
On a K pack (nd100x's BIGDISK0-K-100.IMG, booted as lane 2), `@MODE file` with no output file inside a mode file asks
nothing and takes no line. So on 110.2 COS-HENT went on past COS-XFTRA, while SINTRAN L (and sintranx) abort there.
sintranx not changed.

## Round 22: SYSTEM-OUTPUT-1, and MODE with one parameter inside a mode file

**SYSTEM-OUTPUT-1 is an ordinary file.** On the lane-2 pack (`ndtool -t -v -u SYSTEM`, read only) it is
`(SYSTEM)SYSTEM-OUTPUT-1:SYMB`, 1053 bytes, 1 page, beside the peripheral files TERMINAL, FLOPPY-1 and
LINE-PRINTER (0 bytes, 0 pages). ndmonlib's APPEND-BATCH already takes an existing output file; the root simply
did not have the file. Done in `~/sintranx-test/root` (backup `~/sintranx-test/root-backup-20261213-core22`,
owner's sintranx not running): an empty `(SYSTEM)SYSTEM-OUTPUT-1:SYMB` made, `initial-commands.txt` back to the
pack's form `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`, `(SYSTEM)LOAD-MODE:OUT` deleted. Checked on a
root copy (no link in XMSG.json, MCP port 5893, build-20261213-2250): "initial commands: 2 of 2 carried out as
SYSTEM", and the batch heading and the COS-HENT job are written into SYSTEM-OUTPUT-1:SYMB.

**MODE with no output file inside a mode file, measured on lane 2** (probe XFT1, run as SYSTEM). Mode file XFA:
`@CC XFA START`, `@MODE (SYSTEM)XFI:MODE`, an empty line, `@CC XFA AFTER` (CR LF ends, as COS-HENT-E04). Mode
file XFI: `@CC XFI FIRST`, `@CC XFI SECOND` (CR ends only, as COS-XFTRA-E02). `MODE XFA,TERMINAL` printed:

    @CC XFA START
    @MODE (SYSTEM)XFI:MODE
    OUTPUT FILE: @CC XFI FIRST
    NO SUCH FILE NAME
     *** BATCH JOB ABORTED ***

So real SINTRAN L reads the answer to OUTPUT FILE: from the first line of the NEW mode file, not from the empty
line after the MODE line, and aborts the job. sintranx does exactly this already (ndmonlib mon_command_line.c,
carve vector Q1). COS-HENT-E04 calling COS-XFTRA-E02 (first line `@ENTER RT,,,10`) therefore stops on real
SINTRAN L in the same place: it is not a sintranx fault, and sintranx is left as it is. How 110.2 ran this pair is
not known (its SINTRAN version was not read). The same probe's three batch jobs (XFB1 to XFB3:BATC, put with
ndtool) gave "Batch input error / Not open for sequential read" on the error device and ran nothing; why is not
found, so the batch-level case is not measured.

## Round 21: COSMOS laid out as disc 110.2/HD00, cold start, SEGMENTS.JSON

**Which disc the root's COS-HENT-E04:MODE came from.** The root's copy (2121 bytes, under COSMOS-BASIC)
names every file under UTILITY (`(UTILITY)COS-CONN-TO-E:PROG`, `(UTILITY)COS-XFTRA-E:MODE`, ...). Read with
ndtool 0.0.9 (`-x -p`, read only) on four discs:

| Disc | COS-HENT-E04:MODE | the files it names | a cold-start file that runs it |
|---|---|---|---|
| 110.2/HD00_imaged.img | (UTILITY), 2121 bytes, text = the root's | all under UTILITY, COS-CONN-TO-E02:PROG too | yes: (SYSTEM)HENT-MODE:MODE has `@MODE (UTILITY)COS-HENT-E:MODE,,` |
| HDD/scsi-k.img | (UTILITY), the same text | under UTILITY, but no COS-CONN-TO-E02 on the disc (it has (SYSTEM)CONNECT-TO-F03:PROG) | no: its (SUPERVISOR)COSMOS-HENT:MODE does the COSMOS steps without CONNECT-TO |
| HDD/BIGDISK0-L.IMG | (COSMOS-BASIC), 2161 bytes, names (COSMOS-BASIC) | all under COSMOS-BASIC | none found among its :MODE and :BATC files |
| Studio-54 SMD0.IMG | both copies, one under each user | both | none found |

The lane-2 L pack has no COSMOS files. So the root follows 110.2/HD00, the one disc where the text, the
files and the cold-start file agree: no question for the owner.

**Done in `~/sintranx-test/root`** (backup `~/sintranx-test/root-backup-20261213-core21`, owner's sintranx
not running, checked with pgrep): COS-CONN-TO-E02:PROG and the COS mode files (HENT, START, XFTRA, COSP-VSX,
DEF-PRIN, FAU-VSX, FSART, FA-SERV) moved from COSMOS-BASIC to UTILITY, their .xat owner set to UTILITY.
COS-BAS-IN-E04:PROG and COS-COSP-VSE-E02:MODE stay in COSMOS-BASIC (not named by the HENT file; only SMD0
has them). COS-DEF-PRIN-E02:MODE is the BIGDISK0-L copy (1252 bytes; 110.2 has 1247), not called by HENT.

**Cold start.** `root/SINTRANX/initial-commands.txt` = `BATCH`, `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC
(SYSTEM)LOAD-MODE:OUT` (the lane-2 pack's two initial commands; its output there is SYSTEM-OUTPUT-1, which
sintranx refuses as "an output file that does not exist (not measured)", so the batch writes to an empty
(SYSTEM)LOAD-MODE:OUT made for it). `(SYSTEM)LOAD-MODE:BATC` holds `@ENTER SYSTEM,,,` and the COSMOS line of
110.2's HENT-MODE, `@MODE (UTILITY)COS-HENT-E:MODE,,`. Checked on a root copy (link taken out of XMSG.json,
MCP port 5893): both initial commands carried out, LIST-REENTRANT lists CONNECT-TO (5314B 5314B 132B),
LIST-SYSTEMS (2B 3B 132B), TRANSFER-FILE and its four names; `CONNECT-TO` at @ prints the E02 banner and
`C-T:`, `LIST-SYSTEMS` prints `LIST-SYSTEMS SYSTEM-NAME:`, as lane 2 (round 20).

**Still stops in COS-HENT-E04:MODE.** `@MODE (UTILITY)COS-XFTRA-E:MODE` has no commas, so MODE asks
`OUTPUT FILE:` and takes the mode file's next line (`@ENTER RT,,,10`) as the answer: NO SUCH FILE NAME,
BATCH JOB ABORTED. Spooling, remote file access and the file server after it are not reached. What real
SINTRAN does with that line inside a batch is not measured yet (next: lane 2).

**SEGMENTS.JSON.** Its 18 segments (126-143: OEB-FIRE, PG-*-K66, TLX-RP, UE-ME*, UE-PMAN, WP-MAIN-NO-M08)
and 7 reentrant names named (SYSTEM) files that are only in ARCHIVE; none of those programs is installed
(the root has only NOTIS/WP-MAIN-N09, another version, which the NOTIS load mode dumps itself). All were
removed from SEGMENTS.JSON; the old file and its 18 segment files went to
`~/sintranx-test/ARCHIVE/SEGMENTS-2026-12-13-core21`. The NOTIS and UE load modes make them again the
disc's way.

## How the real discs are laid out (read with ndtool, read only)

| # | Disc | Users holding programs |
|---|---|---|
| 1 | lane 2, SINTRAN III VSX/500 L (nd100x repository ND5000.IMG) | SYSTEM 95 files (S3-CONFIG-E01, XMSG-COMMAND, ND-500-MON-J, PLANC-500-G00, the ND-500 domains), UTILITY (BACKUP-SERV-I05, BACKUP-SYS-I05), DOMAIN-USER (CONVERT-DOM-A03) |
| 2 | the D100, SINTRAN K (copy of BIGDISK0-K-100.IMG) | SYSTEM, UTILITY (XMSG-*-L03, ENCOS), BPUN-FILES (QED-1644L, NPL-1896D, MAC, FMAC), COSMOS-BASIC (COS-*-E0x) |
| 3 | ND image archive HDD/BIGDISK0-L.IMG (named L; version not read from the pack) | SYSTEM, UTILITY (XMSG-*-L03), BPUN-FILES (30 files: PED, QED, NOTIS WP-*-K, compilers), COSMOS-BASIC, VTM-COMPOUND, KERMIT, NO-GA (games) |
| 4 | ND image archive 110.2/HD00_imaged.img | SYSTEM, UTILITY (COS-*, XMSG-*-L03), NOTIS, NOTIS-DS, USER-ENVIRONMENT, DIALOG-SYS (SIBAS), SIB2-500, X25-NETWORK, ND-OPERATIONS, GAMES |
| 5 | ND image archive HDD/1325.img | SYSTEM, UTILITY (COS-*-D00, XMSG-*-K), COSMOS-BASIC (COS-*-F03), TCP-IP, FLOPPY-USER |
| 6 | ND image archive Frode2/Studio-54/adventure/nd100x/SMD0.IMG | SYSTEM, UTILITY (XMSG-*-L03, COS-*-E0x), BPUN-FILES, COSMOS-BASIC, GAMES, ADV-ENG |

On every disc SYSTEM holds the programs started by bare name; XMSG and COSMOS packages sit in UTILITY or COSMOS-BASIC with their version in the name; :BPUN copies sit in BPUN-FILES; big products have their own user.

## How one version is chosen

1. Programs are grouped by name without the version (QED-1644L and QED-1644K are one program; FMAC-1408 and FMAC-1920 are two, the product number differs). Names known to be the same product under another name are joined by hand (PED / PED-ENG-J, CONNECT-TO / COS-CONN-TO, the XMSG CX/NX/S variants into XMSG-KERNEL / XMSG-XROUT, and so on).
2. In a group: the copy on the lane-2 L pack wins, taken from that pack with whole pages; else the copy on disc 3 (BIGDISK0-L); else the newest version letter. A :PROG and a :BPUN of the same program are two forms, not two versions: the :BPUN goes to BPUN-FILES as on the real discs.
3. Byte-equal copies under two names (QED.PROG = QED-1644L.PROG) keep one name.
4. Target user: the user the real discs keep it under (standard and product users only); games go to GAMES; else SYSTEM.
5. Empty files and files shorter than the same file on a real disc are left out (list below).
6. Everything not chosen moves to `~/sintranx-test/ARCHIVE/`, nothing is deleted.

Dependencies: only what is known now is written (side files of the same name: .MODE, .HELP, .INIT, .VTM, .ERR). Libraries and data a program opens are found at its test and added to the row.

Test: on `~/sintranx-test/build-20261213-1130/sintranx`, on a copy of the root, headless, own MCP port, no D100 link. A crash or MON stop is sent to its owner and the row turns red with the exact text.

## Phase 1 state, 2026-12-13 round 2

Round 2 tested the 62 untested phase-1 rows on the same build, on a headless copy of the root with the XMSG link taken out (no D100). Each program was started as SYSTEM by its full name (`(USER)NAME:TYPE`, bare name in SYSTEM), then HELP typed. Every red row was run on lane 2 (SINTRAN III VSX/500 L on nd100x, nd-lang tools/image/lane2-commands.sh, user LANE2) where the run reached it: on lane 2 FM-SIN-EN-C01 and FM-SIN-NO-C00 left the machine silent and FILSYS-INV-2135H did not leave with ESCAPE, so the rows after them in those runs say "lane 2 not measured yet". Measured on lane 2: a :BPUN with no :PROG beside it is NOT found by its bare name (NO SUCH FILE NAME); LOAD-BINARY NAME:BPUN starts it.

sintranx BUGS (sintranx 180c17b): S95 ACCOUN-SERV-PROG, S96 ENNS0-LNK, S97 FILE-MAN-NO-C00, S98 the :BPUN files sintranx refuses. MON stop (321B, COS-FILE-TRA-E02) sent to the MON lane, 200B XFSND (COS-XFTRA-E02) to the XMSG lane, 70B PRLS (PO-STOP-D02) to the sintranx lane.

Changes to the root in round 2 (backup `root-backup-20261213-p1r2`): DDBTABLES-D:VTM moved to `ARCHIVE/SYSTEM-2026-12-13-round2` (S3-CONFIG-E01 names only `DDBTABLES-E :VTM` in its own text); the 804 USERS.JSON file numbers under SYSTEM for files no longer in root/SYSTEM taken out (ndmonlib uses them for 217B and the LIST-FILES order; list kept in the same ARCHIVE folder); `ARCHIVE/README.txt` written.

Phase 1 is NOT green: reds without a lane-2 answer remain (rows say so). Phase 2 has not started. The user each program is installed under was re-checked against every disc image in round 3: section "Where each program goes"; where it differs from the Target user column of the phase tables, that section wins.

## Phase 1 state, 2026-12-13 round 5

Backup first: `root-backup-20261213-p1r5` (no sintranx was running from ~/sintranx-test, pgrep).

**User Environment messages.** The NOTIS programs installed in round 4 name the file by its prefix only: `UE-ERMSG-EN-C` (read in BA-SEG1-D04, DS-SEG1-D04, ID-SERVICE-B03, NOTIS-DS-SW-D04 and others under root/NOTIS). No mode file names a full version. The disc they come from, HDD/scsi-k.img, holds exactly one EN C version in SYSTEM: `UE-ERMSG-EN-C09:ERR` (311808 bytes, 1988-08-02; the others there are B06, D00, ENG-A03). The lane-2 User Environment pack has C05, the archive has C06. So C09 was put in root/SYSTEM, taken off scsi-k with `ndtool 0.0.9 -x --xat`, byte count checked against the pack. C05 and C06 stay out. Also on scsi-k and not installed: `UE-ERMSG-SW-C09:ERR`, which NOTIS-ID-SW-B06 names (`UE-ERMSG-SW-C`).

**LIST-SYSTEMS.** Read from the :MODE and :BATC files of the lane-2 L pack (nd100x ND5000.IMG), HDD/BIGDISK0-L.IMG and HDD/scsi-k.img:
- XMSG-COMMAND is a plain :PROG. It is run by name: `@XMSG-COMMAND` in (SYSTEM)XMSG-STARTEX:MODE on the L pack and BIGDISK0-L, and `@(UTILITY)XMSG-COMMAND` on scsi-k. No disc makes it a reentrant command. It is already in root/SYSTEM as on the L pack.
- LIST-SYSTEMS at @ does NOT come from XMSG-COMMAND. It is an entry of CONNECT-TO: `@DEFINE-REENTRANT-PROGRAM LIST-SYSTEMS 2 3 CCT` after `@DUMP-PROGRAM-REENTRANT CONNECT-TO (UTILITY)COS-CONN-TO-E:PROG CCT` in COS-HENT-E04:MODE (BIGDISK0-L under COSMOS-BASIC, scsi-k under UTILITY).
- Typed in round 5: at @, `LIST-SYSTEMS` gives `"LIST-SYSTEMS" NO SUCH FILE NAME`. Inside XMSG-COMMAND, `LIST-SYSTEMS` answers `*- WARNING: You can now bypass system protection mechanisms -*`, `XMSG kernel table area initialised.`, `XROUT system?`, so XMSG-COMMAND takes it as another command. The text in this answer says nothing more than that.
- Not installed, because the real way cannot run on sintranx yet: DUMP-PROGRAM-REENTRANT refuses a file under another user, and DEFINE-REENTRANT-PROGRAM is not in ndmonlib's command table (round 4 above, sintranx BUGS S99). This is blocker B6.

**Retest.** All 93 rows on build-20261213-1907, headless (SDL dummy video), on a copy of the root in ~/p5-work, with `link` taken out of XMSG.json (no D100), MCP port 5897 (checked free first), as SYSTEM. Each program was typed by its full name `(USER)NAME[:TYPE]` from the folder it is in now (bare name in SYSTEM). If it waited for input, HELP was typed. The exact text is in the Result column.

| Count | State |
|---|---|
| 21 | GREEN (COS-FILE-TRA-E02 and PED-ENG-J:PROG are new) |
| 4 | same answer as lane 2: not a fault (ACCOUN-SERV-PROG now gives ERROR 24, as lane 2 does) |
| 7 | start, then need the X.25 or TCP-IP RT programs, which are not installed |
| 14 | not in the root (in ARCHIVE since round 3), not tested. CPU-STAT:DOM, green in round 2, is among them |
| 47 | RED |

## S98 round, 2026-12-13 (how a :BPUN is started)

Measured on lane 2 and written up in `bpun-start-s98-2026-12-13.md` (same folder). Fixed: ndmonlib a6d2b59 and
1a354b1, nd500x 5105c22, nd100x f44d469, and sintranx (the shell starts a found :BPUN through
`mon_command_load_binary_path`). The cause: sintranx used nd100x's own :BPUN loader, which stops on the
action word and reads the preamble another way. SINTRAN III's LOAD-BINARY never reads the action word.

Retest: build `~/sb-work/sx-debug` (sintranx master plus this work), headless, on a copy of the root in
`~/sb-work/root-s98` with `link` taken out of XMSG.json, MCP port 5895 (checked free first), as SYSTEM, each
typed by its full name. ESCAPE was typed when the program waited for input.

| Program | sintranx now | Lane 2, LOAD-BINARY | State |
|---|---|---|---|
| ACCOUNTS-2183A | `SINTRAN III ACCOUNTING PROGRAM`, `SUT-2183A`, `DO YOU WANT TO RESET THE ACCOUNTS FILE ? :`, ESCAPE `USER BREAK AT 23752B` | the same | GREEN |
| DUMPFL-2327A | `-- DUMPFL V0.0 --`, `ERROR ** 000056 ... MEMTOF:BPUN`, `015120 STOP 99` | the same | same as lane 2 (needs MEMTOF:BPUN) |
| F32-EXTR-2232B | `- NORD FILE EXTRACT UTILITY COMMAND, VER. 25 OCT 78 -`, `INPUT FILE:`, ESCAPE `USER BREAK AT 62751B` | the same | GREEN |
| BACKUP-SYSTEM-B | `BACKUP-SYSTEM / VERSION: B.`, `BA-SY:` | the same | GREEN (installed on the discs with DUMP-REENTRANT, S99) |
| COS-TADADM | `ERROR 24 AT 110211; PRIVILEGED INSTRUCTION` | the same | same as lane 2 |
| TCP-SER-B0/B1/B2/B3-D02, ENCOSE0-DUMP, ENCOS-SER-B0/B1/B2/B3-B01 | `END OF FILE` | the same | same as lane 2: their preambles have no start, so LOAD-BINARY does not start them. How they are used was not measured |
| PED-ENG-J:BPUN | not run: typed as `(BPUN-FILES)PED-ENG-J:BPUN`, but the file is in SYSTEM | `UE-ERRORS-ENG-A:ERR missing, PED terminated` (that file is not on the lane-2 pack) | NOT TESTED this round |
| XMSG-XROUT-L03 | runs, waits; ESCAPE `USER BREAK AT 115752B` | `ERROR 24 AT 116036; PRIVILEGED INSTRUCTION` | RED: differs, cause not looked at. Started through XMSG-COMMAND on the discs, not with LOAD-BINARY |
| COS-COSP-VSX-E02 | `[STOP] 200B XMSGFunction: function XFDMM ... is not built` | `ERROR 00 AT 10261; ILLEGAL MONITOR CALL`, `142` | RED: differs. An RT program (RT LOADER READ-BINARY in COS-COSP-VSX-E02:MODE) |
| COS-FAU-VSX-E03 | `- STACK OVERFLOW AT 030101B` | `- STACK OVERFLOW AT 034042B` | RED: the address differs. An RT program (COS-FAU-VSX-E03:MODE) |

## Phase 2 state, 2026-12-13 round 7

sintranx: built from `~/repos/sintranx` master 3148119 as the checkout stood (with the nd100x f44d469 and
ndmonlib 1a354b1 checkouts and other sessions' uncommitted files in it) into `/tmp/p7build`, Release, headless,
on a copy of the root in `~/p7-work/root` with `link` taken out of XMSG.json, MCP port 5897 (checked free first),
terminal 1 as SYSTEM, monitor-call log on. Lane 2: SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`
under `flock /tmp/lane2.lock`, own pack copies `~/p7-work/lane2-a` and `lane2-b`), as SYSTEM.

**Installed.** Backup first: `root-backup-20261213-p2r7` (no sintranx running from ~/sintranx-test, pgrep). The 52
files of the table below (and their .xat, .HELP and .INIT files) copied from `ARCHIVE/SYSTEM-2026-12-09` into
`root/<target user>/`, 58 files, one line each in `ARCHIVE/phase2-install.log`. Every size equals the plan's size.
The rows whose source is "lane-2 L pack" were taken from the archive copy of the same size; not compared byte by
byte with the pack.

**Real tests** (tiny sources from the nd-lang tests, put in the work root only):

| Language | Source | Steps | Result |
|---|---|---|---|
| NPL | tests/npl/tutorial/ch01/T0101.npl | NPL-1896D:PROG, @DEV | GREEN: 0 ERRORS; the MAC text equal byte for byte to T0101.mac from the real compiler |
| MAC | T0101.mac (even parity) | MAC-1628C and MAC-1415C, )9ASSM | GREEN: 000000 DIAGNOSTICS, BRF written. A source without parity: ILL. CHARACTER on every line |
| PLANC-100 | tests/oracle100/HELLO.PLNC | PLANC-100-A-I01 COMPILE, BRF-LINKER-C01 with PLANC-1BANK-F00, run | GREEN: HELLO, WORLD, as HELLO.out. The library came from BIGDISK0-K-100.IMG into the work root only (P1) |
| PLANC-500 | HELLO.PLNC | PLANC-500-G00 COMPILE | compile GREEN (0 DIAGNOSTICS, NRF); link RED: LINKER-B01 stops (P2) |
| C (ND-100) | tools/image/nd500-probes/HW.C (even parity) | CC-100-A HW:C | compile GREEN (Errors: none); no C library in the root to link (P1) |
| C (ND-500) | HW.C | NC-A06 COMPILE | RED: 317B cannot start the code generator CAT-CAT5-B (P4) |
| FORTRAN, BASIC, COBOL, PASCAL | - | - | no source of these in the nd-lang tests, so no real test (none invented); COBOL and PASCAL compilers are not in phase 2 |

During the run one of the test scripts typed a program name as the answer to LIST-FILES' OUTPUT FILE question
and the listing was written over the WORK copy of MAC-1628C:PROG; it was copied back from the test root (cmp
equal) before the MAC test. The owner's root was not touched.

Counts, phase 2 (52), counted from the Result column: 32 GREEN (a start with its prompt or banner, or a real
test passed; PLANC-500-G00 and CC-100-A compile only), 3 same as lane 2 (E-FORTRAN-100, COB-GEN-C00, MACM-1718L),
12 RED, 5 not judged. Round 8: 35 GREEN (+COB-GEN-C00, PLANC-GEN-A00, LINKER-B01), 2 same as lane 2, 10 RED, 5 not judged (DEBUGGER-F01 CHECKSUM ERROR and DMAC-1915G END OF FILE are LOAD-BINARY answers not run on
lane 2; CONVERT-DOM-A03, CC-COM-100, INSTALL-ADA-A00 print little and were not compared).

## Phase 2 blockers (round 7, ranked by programs blocked)

| # | Stop | Programs |
|---|---|---|
| P1 | FIXED round 8 for PLANC-100, C ND-100 and PLANC-500 (all three link and run in the test root); FORTRAN libraries installed but no source to test; BASIC none found on its disc. Round 7: run-time libraries not installed: no BRF library at all in the test root or the archive (PLANC-1BANK-F00 is on BIGDISK0-K-100.IMG; C and FORTRAN libraries not looked for). Nothing compiled can be linked in the test root | every compiler's "run the result": PLANC-100 (3), CC-100, FTN (3), FORTRAN-100 |
| P2 | FIXED round 8: DDBTABLES-G06:VTM and the four LINKER-AUTO:JOB files from the lane-2 pack; LINKER-B01 links HELLO5 and it runs. NC-A06 still stops at P4. Round 7: LINKER-B01:DOM: 'Format of found DDBTABLES is not supported by this VTM.' Lane 2 not compared (a :DOM is started through the ND-500 monitor there) | LINKER-B01, so every ND-500 object (PLANC-500-G00, NC-A06, ASSEMBLER-500) |
| P3 | ND-500-MON-J: '[STOP] MON 60B from an ND-100 program is not built'; lane 2 starts it (ND-5000: prompt). Parked: owner decision, low priority (real ND-500 monitor :PROG support in sintranx is wanted, in the sintranx PLAN) | ND-500-MON-J |
| P4 | NC-A06: MON 317B 'CAT-CAT5-B: no program starter in this frontend' | NC-A06 (and CAT-CAT5-B06 as its second pass) |
| P5 | MON 205B from an ND-100 program not built (lane 2: ERROR 14 AT 7 OUTSIDE SEGMENT BOUNDS). Round 28 (`round28-lane2-2026-12-13.md` section 1): function 0 (the code is in T) returns at P+2 after making the debugger data segment the program's first segment, so DEBUGGER:PROG started at @ loses its own page 0 and ends with ERROR 14; building that needs the nd100x run library to keep the program's segments (ndmonlib BUGS.md M113). F32-MAC-1628C makes no 205B: its bootstrap starts at 0, the 205B is what lay there | DEBUGGER:PROG, F32-MAC-1628C:BPUN |
| P6 | NOT A FAULT (S98 round): MAC-1415C:BPUN's preamble gives start 0, and SINTRAN III's LOAD-BINARY also runs whatever is at 0 (lane 2: after a probe placed at 0 it printed the probe's Z; bpun-start-s98-2026-12-13.md section 3). Use MAC-1415C:PROG | MAC-1415C:BPUN |
| P7 | start differs from lane 2: PLANC-100-C AMBIGUOUS FILE NAME (lane 2 VERSION E banner); FMAC-1920C PRIVILEGED at 177771 (lane 2 waits); DMAC-1915E ILLEGAL at 126311 (lane 2 PRIVILEGED at 124006); ADA-INST-DD-A00 NO SUCH FILE NAME (lane 2 names the missing user ADA-COMMON) | 4 |
| P8 | FIXED round 8: UE-ERMSG-EN-B00:ERR from the COB-GEN-C00 floppy; both draw their form (Input file / List file / Result file). Round 7: UE-ERMSG-EN-B:ERR not installed (same on lane 2) | COB-GEN-C00, PLANC-GEN-A00 |

## Phase 1 leftovers, round 7 (same build)

- COP-VERIFY-H00:BPUN: `CHECKSUM ERROR`, back to @, as on lane 2: now same as lane 2.
- LOOK-FILE-2244E:BPUN as `(BPUN-FILES)LOOK-FILE-2244E:BPUN` and with LOAD-BINARY: banner `LOOK-FILE-2244E Created: 16.12.1983`, `>>`, HELP asks COMMAND: GREEN.
- TCPP-D02: round 7 wrote here that the start address 16446B holds 0 in the file and the words 16446B-17377B
  are 0. That is wrong (lane C round 3, read from `(TCP-IP)TCPP-D02:PROG` of the test root, file word N =
  address N, as word 0 = 016446B is the start): word 16446B holds 060055B, followed by 004613B 146156B 044612B,
  code; the zero runs near it are 15000B-15330B and 17325B-17524B, and text starts at 17530B. Round 10: TCPP-D02
  prints the same text as lane 2 since 200B XFSMC was built (ndmonlib b48e008).

Counts, phase 1 after round 7: 22 GREEN (+LOOK-FILE-2244E:BPUN), 20 same as lane 2 (+COP-VERIFY-H00), 7 need X.25
or TCP-IP, 14 not in the root, 30 RED.

## Phase 1 state, 2026-12-13 round 6

sintranx: build-20261213-1907 (before the S98 fix above), headless (SDL dummy video), on a copy of the root in
`~/p6-work/root` with `link` taken out of XMSG.json, MCP port 5897 (checked free first), as SYSTEM, each
program typed by its full name in a terminal window opened as SYSTEM, then HELP, with the monitor-call log
on. Lane 2: SINTRAN III VSX/500 L on nd100x (nd-lang `tools/image/lane2-commands.sh` under
`flock /tmp/lane2.lock`, own pack copies in `~/p6-work/lane2-a` .. `lane2-e`), logged in as SYSTEM, the
same files put under SYSTEM; a :PROG typed by name, a :BPUN with `LOAD-BINARY NAME:BPUN`, then HELP, then
ESCAPE. In run a, FM-SIN-NO-C00 left the lane-2 terminal silent (ESCAPE not taken), so the programs after
it were run again in runs b to e.

**The 12 of B3 (prints nothing, no named stop).**

| Program | sintranx (round 6) | Lane 2 | State |
|---|---|---|---|
| COS-FSART-E02:BPUN | nothing printed, no monitor call | nothing printed; ESCAPE `USER BREAK AT 77444B` | same as lane 2 |
| FM-SIN-NO-C00 | nothing printed; 7856 monitor calls, MON 27B and 323B by turns from the first call (323B returns to 304B) | nothing printed, ESCAPE not taken (terminal silent) | same as lane 2 |
| FM-SIN-EN-C01 | `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK`, then the same 27B/323B loop (back to 304B) | the same warning, nothing more; ESCAPE `USER BREAK AT 304B` | same as lane 2 (both wait at 304B) |
| FILE-MAN-PRI-B00 | nothing printed; the same 27B/323B loop, 5714 calls | nothing printed, ESCAPE not taken | same as lane 2 |
| PO-PWRFAIL-D02 | nothing printed, no monitor call | nothing printed; ESCAPE `USER BREAK AT 67464B` | same as lane 2 |
| RSH-CLIEN-D01 | nothing printed, no monitor call | nothing printed; ESCAPE `USER BREAK AT 127427B` | same as lane 2 |
| XMSG-KERNEL-L03:BPUN | nothing printed, no monitor call | nothing printed; ESCAPE `USER BREAK AT 116302B` | same as lane 2 |
| FTP-SERVER-C07 | back to @, no text: 312B, then MON 0 | back to @, no text | same as lane 2 |
| X25-CLEAR-C00 | back to @, no text: 151B for `X25STOP'` gives 177777B, then MON 0 | back to @, no text | same as lane 2 |
| TCPP-D02 | `ERROR 24 AT 17532; ILLEGAL INSTRUCTION`, no monitor call before it. 17532B holds 060554B, a word of text (the words around it are ASCII) | `ERROR 24 AT 17627; PRIVILEGED INSTRUCTION`, error device `BAK01.17627B` | RED: differs. The jump into the text is not found (an nd100x trace from the start 16446B is the next step) |
| XMSG-FIDO-L03 | MON 151B for `DUMMY'` and `STSIN'` gives 177777B; then `Get_Dummy_RTD, position: 0, error # -1`, `XMFIDO:  ABORTS, cannot initialize.` written with MON 2B to device 2, not shown in the terminal window | `Open_Ports, position: 2, error # 16963`, `XMFIDO:  ABORTS, cannot initialize.` on the terminal | RED: differs. sintranx has no RT program DUMMY (ndmonlib `mon_151B_GetRTAddress.c` looks only in its own tables, by design, header comment); lane 2 has DUMMY at 012071B. Question 2 at the top. Where device 2 output goes in sintranx versus lane 2 (logged in on the console there) was not measured |
| LOOK-FILE-2244E:BPUN | not run this round (typed without its user; the file is in BPUN-FILES). LOOK-FILE-2244E:PROG in SYSTEM: banner and `>>` prompt | not run | not retested |

No faked answer was found in these 12: where sintranx returns without stopping (151B 177777B), the answer
is what lane 2 gives for a name it does not have; the difference is that lane 2 has the name.

**B2, ERROR 24 PRIVILEGED INSTRUCTION, as SYSTEM.**

| Program | sintranx | Lane 2 (LOAD-BINARY) | State |
|---|---|---|---|
| FLOPP-TO-WIN-E00 | `ERROR 24 AT 60037; PRIVILEGED INSTRUCTION` | the same | same as lane 2 |
| FLOPPY-FU-1986F | `ERROR 24 AT 5073` | the same | same as lane 2 |
| FLOPPY-MON-H01 | `ERROR 24 AT 3` | the same | same as lane 2 |
| MCOPY-HP-1650G | `ERROR 24 AT 5725` | the same | same as lane 2 |
| WINCH-TO-FLO-E00 | `ERROR 24 AT 54214` | the same | same as lane 2 |
| COP-VERIFY-H00 | `ERROR 24 AT 11512; PRIVILEGED INSTRUCTION` | `CHECKSUM ERROR`, back to @ | RED: differs. The file is byte-equal to the copy on HDD/1325.img (cmp). On build-1907 sintranx used nd100x's :BPUN loader, which logs a checksum mismatch and loads on (nd100x `src/ndlib/load_bpun.c`, the `CRC ERROR` branch). Not retested on the S98 build, which starts a :BPUN as LOAD-BINARY |

**B5, STACK OVERFLOW.** FTP-CLIEN-D01: `- STACK OVERFLOW AT 103731B` on both: same as lane 2.
TELNET-CLIEN-D01: sintranx `- STACK OVERFLOW AT 000002B`, lane 2 `- STACK OVERFLOW AT 032576B`: RED, the
address differs, cause not found.

**Installed (round 6).** Backup first: `root-backup-20261213-p1r6` (no sintranx running from ~/sintranx-test,
pgrep). `UE-ERMSG-SW-C09:ERR` (396800 bytes, 1988-08-02, the one SW C version on HDD/scsi-k.img; B02 and D00
are the others) taken off with `ndtool 0.0.9 -x --xat` and put in root/SYSTEM with its .xat; byte count equal
to the pack. NOTIS-ID-SW-B06 was not retested.

**B4, X.25 and TCP-IP background programs.** On the discs, not installed (question 3 at the top):
110.2/HD00_imaged.img user X25-NETWORK has the BRF files and `X25-SYS-LOAD-C00:MODE` (it runs X25C-LOAD,
X25L-LOAD, X25P-LOAD and X25NS-LOAD); those use `@SINTRAN-SERVICE` with `CHANGE-VARIABLE` and
`DEFINE-USER-RESTART-PROGRAM`, and the RT LOADER's `WRITE-SEGMENT`, none of which is in ndmonlib's
source (searched for the command names). HDD/1325.img user TCP-IP has `TCP-IP-LO-D02:MODE`, which patches
the SINTRAN kernel with DMAC (`DEFINE-TCPP-D02:MODE`, `DEFINE-FTPRT-D02:MODE`); DMAC is only a name in
ndmonlib's command table.

Counts after round 6 (round-5 table, only the rows measured here moved; the S98 round's moves of the :BPUN
rows are in its own section): 21 GREEN, 19 same as lane 2 (+9 of B3, +5 of B2, +FTP-CLIEN-D01), 7 need X.25
or TCP-IP background programs, 14 not in the root, 32 RED.

## Phase 1 blockers (round 6, ranked by programs blocked)

| # | Stop | Programs | Which |
|---|---|---|---|
| B1 | FIXED for the start itself (S98, ndmonlib a6d2b59 + 1a354b1): a :BPUN found at @ is read and started as LOAD-BINARY does it. The 18 now give what lane 2 gives, with the differences in section "S98 round" | 18 | see section "S98 round" |
| B2 | ERROR 24 PRIVILEGED INSTRUCTION in floppy and tape tools: lane 2 gives the same at the same address for 5 (now "same as lane 2"). COP-VERIFY-H00 differs: lane 2 says CHECKSUM ERROR, sintranx build-1907 loaded it anyway (round 6) | 1 | COP-VERIFY-H00 |
| B3 | was "prints nothing, no named stop" (12). Round 6: 9 do the same on lane 2. Left: TCPP-D02 (ILLEGAL INSTRUCTION at 17532B, a text word; lane 2 PRIVILEGED INSTRUCTION at 17627B; jump not found), XMSG-FIDO-L03 (no RT program DUMMY for MON 151B, question 2), LOOK-FILE-2244E:BPUN (not retested) | 3 | TCPP-D02, XMSG-FIDO-L03, LOOK-FILE-2244E:BPUN |
| B4 | missing RT programs: the X.25 RT programs (X25SUPV and the test processes) and the TCP-IP RT programs are not installed (a missing install, not a sintranx stop) | 7 | X25-COMMAND, X25-DIAG (also its DTE file), X25-LTEST, X25-PTEST, X25P-DEMO-I, X25P-DEMO-L (C00), TCPIP-MONITOR |
| B5 | STACK OVERFLOW at start. FTP-CLIEN-D01 gives the same on lane 2 (103731B). TELNET-CLIEN-D01: sintranx 000002B, lane 2 032576B, cause not found (round 6) | 1 | TELNET-CLIEN-D01 |
| B6 | DUMP-PROGRAM-REENTRANT refuses a file under another user, and DEFINE-REENTRANT-PROGRAM is not built (S99). This blocks CONNECT-TO and LIST-SYSTEMS as @ commands | (LIST-SYSTEMS, CONNECT-TO) | the HENT mode file |
| B7 | MON 200B function XFSND not built | 1 | COS-XFTRA-E02 |
| B8 | MON 315B (LAMU) function 12B not built | 1 | TELNET-SERV-B05 |
| B9 | MON 70B command PRLS not built | 1 | PO-STOP-D02 |
| B10 | 'Errorcode: 46 Error in texts' (S97). Lane 2 asks the terminal type | 1 | FILE-MAN-NO-C00 |
| - | one program each: USER BREAK AT 110150B (ACCRT-F00); FREE SEGMENT NOT FOUND for BM-FILERE-XX-B02:SEG (BM-FILERE-B02); DMA-SERVER Illegal execution mode (BACKUP-SERV-I05); NO SUCH FILE NAME (BACKUP-SYS-I05); ERROR 12 ILLEGAL TIME PARAMETER (FTPRT-D02) | 5 | |

## Phase 1 - SYSTEM: base SINTRAN programs and system tools (93 programs)

Test: start by name as SYSTEM; works = its prompt or banner, then its HELP/main command, no MON stop. Result column: round 5, build-20261213-1907, the exact text seen.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ACCOUNTS-2183A:BPUN | A | 20988 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: RED (S98, blocker B1): 'Could not load the :BPUN file - not running.' |
| ACCRT-F00:BPUN | F00 | 8756 | root copy of 2026-12-09 (archived); also on disc 5 | BPUN-FILES | - | round 5: RED: 'USER BREAK AT  110150B' |
| DITAP-1880D:BPUN | D | 1974 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - | round 5: GREEN: DESTINATION FILE:, HELP taken as a file name (NO SUCH FILE NAME) |
| DUMPFL-2327A:BPUN | A | 117691 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: RED (S98, blocker B1): 'DUMPFL-2327A.BPUN: a :BPUN that does not start by itself (action 46114)' |
| F32-EXTR-2232B:BPUN | B | 38912 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: RED (S98, blocker B1): 'F32-EXTR-2232B.BPUN: a :BPUN that does not start by itself (action 40100)' |
| FIL-EXTR-2221B:BPUN | B | 38029 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: GREEN: banner VER. 25 OCT 78, INPUT FILE:, HELP taken as a file name (*** NO SUCH FILE ***) |
| FILSYS-INV-2135H:BPUN | H | 36544 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: GREEN: banner SUT-2135H, > prompt, answers NO SUCH COMMAND |
| LOOK-FILE-2244E:BPUN | E | 83968 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| PED-ENG-J:BPUN | J | 131124 | root copy of 2026-12-09 (archived); also on disc 3,3,2 | BPUN-FILES | PED-ENG-J.HELP | round 5: RED (S98, blocker B1): 'PED-ENG-J.BPUN: a :BPUN that does not start by itself (action 4616)' |
| PERFORM-2412F:BPUN | F | 51200 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | round 5: GREEN start: banner, :MCRO Filename prompt; HELP taken as a file name: FORTRAN RUN-TIME ERROR 000056, NO SUCH FILE NAME, JOB ABORTED (program behaviour) |
| QED-1644L:BPUN | L | 17520 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - | round 5: GREEN: "QED 4.3", * prompt |
| COS-CONN-TO-E02:PROG | E02 | 335872 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | COSMOS-BASIC | - | round 5: GREEN: banner E02, C-T:, HELP asks COMMAND: |
| COS-COSP-F03:BPUN | F03 | 37238 | root copy of 2026-12-09 (archived); also on disc 5 | COSMOS-BASIC | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| COS-COSP-VSX-E02:BPUN | E02 | 37238 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-COSP-VSX-E02.MODE | round 5: RED (S98, blocker B1): 'Could not load the :BPUN file - not running.' |
| COS-FA-SERV-E04:PROG | E04 | 231424 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-FA-SERV-E04.MODE | round 5: prints nothing (a server), as on lane 2: NOT A FAULT |
| COS-FAU-F03:BPUN | F03 | 102774 | root copy of 2026-12-09 (archived); also on disc 5 | COSMOS-BASIC | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| COS-FAU-VSE1-E03:BPUN | E03 | 45430 | root copy of 2026-12-09 (archived); also on disc 6 | COSMOS-BASIC | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| COS-FAU-VSE2-E03:BPUN | E03 | 45430 | root copy of 2026-12-09 (archived); also on disc 6 | COSMOS-BASIC | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| COS-FAU-VSX-E03:BPUN | E03 | 90486 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-FAU-VSX-E03.MODE | round 5: RED (S98, blocker B1): 'COS-FAU-VSX-E03.BPUN: a :BPUN that does not start by itself (action 30614)' |
| COS-FILE-TRA-E02:PROG | E02 | 74752 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | - | round 5: GREEN (was red): banner E02, Hello SYSTEM, F-T:, HELP asks Command-name? (no 321B stop any more) |
| COS-FS-ADMIN-E02:PROG | E02 | 77824 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | - | round 5: GREEN: banner E02, FSA:, HELP asks COMMAND: |
| COS-FSART-E02:BPUN | E02 | 66074 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-FSART-E02.MODE | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| COS-SPOO-SER-E02:PROG | E02 | 20992 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | - | round 5: GREEN: banner E02, C-S-S:, HELP asks Command-name? |
| COS-XFTRA-E02:PROG | E02 | 65026 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-XFTRA-E02.MODE | round 5: RED: '[STOP] 200B XMSGFunction: function XFSND (T 003014B, A 050133B, D 000014B, X / [STOP] 000001B) is not built / [STOP] at P=057312: A=050133 D=000014 T=003014 X=000001 B=000222 L=057042' |
| COP-VERIFY-H00:BPUN | H00 | 22726 | root copy of 2026-12-09 (archived); also on disc 5 | FLOPPY-USER | - | round 5: RED (blocker B2): 'ERROR 24 AT  11512; PRIVILEGED INSTRUCTION'; lane 2 not measured yet |
| FILE-MAN-NO-C00:PROG | C00 | 401408 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 5: RED: '30;7;80l62;62hL10L20L30L4078l1;1H / Errorcode:   46 / Error in texts' |
| FM-SIN-NO-C00:PROG | C00 | 403456 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| ACCOUN-SERV-PROG:PROG | - | 481280 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - | round 5: ERROR 24 AT 67402; PRIVILEGED INSTRUCTION (was silent), now as on lane 2 (as LANE2): NOT A FAULT |
| BACKUP-H06:PROG | H06 | 239354 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: NO SUCH FILE NAME, then waits, as on lane 2: NOT A FAULT |
| BACKUP-SYSTEM-B:BPUN | B | 131096 | root copy of 2026-12-09 (archived); also on disc 3,2 | SYSTEM | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| BM-FILERE-B02:DOM | B02 | 1040384 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - | round 5: RED: 'BM-FILERE-B02.DOM: "BM-FILERE-XX-B02:SEG" / FREE SEGMENT NOT FOUND' |
| COS-LIB-IN-B02:PROG | B02 | 184754 | root copy of 2026-12-09 (archived); also on disc 2 | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| COS-TADADM:BPUN | - | 8035 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,3,6,2,4,5 (root copy 8035 bytes differs: lane-2 copy taken) | SYSTEM | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| CPU-STAT:DOM | - | 38912 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| DIR-BACKUP-D01:BPUN | D01 | 117168 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| DITAP:PROG | - | 2088 | root copy of 2026-12-09 (archived); also on disc 3,2 | SYSTEM | - | round 5: GREEN: DESTINATION FILE: |
| ENCOSE0-DUMP:BPUN | - | 41093 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| ENNS0-LNK:PROG | - | 40960 | root copy of 2026-12-09 (archived); also on disc 2 | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| FIL-EXTR-2232B:PROG | B | 38532 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 5: GREEN: banner, INPUT FILE: |
| FILE-MAN-EN-C00:PROG | C00 | 401408 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - | round 5: ERROR 24 AT 1404; PRIVILEGED INSTRUCTION, as on lane 2: NOT A FAULT |
| FILE-MAN-PRI-B00:PROG | B00 | 137216 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| FLOPP-FORM-1990B:BPUN | B | 5754 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| FLOPP-TO-WIN-E00:BPUN | E00 | 51796 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED (blocker B2): 'ERROR 24 AT  60037; PRIVILEGED INSTRUCTION'; lane 2 not measured yet |
| FLOPPY-FU-1986F:BPUN | F | 6908 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED (blocker B2): 'ERROR 24 AT   5073; PRIVILEGED INSTRUCTION'; lane 2 not measured yet |
| FLOPPY-MON-H01:BPUN | H01 | 4332 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED (blocker B2): 'ERROR 24 AT      3; PRIVILEGED INSTRUCTION'; lane 2 not measured yet |
| FLOPPY-RAN-1988B:BPUN | B | 9526 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| FM-SIN-EN-C01:PROG | C01 | 131072 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED: 'WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK' |
| FTP-CLIENT-B05:PROG | B05 | 372736 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| IN-COS-BAS-F03:PROG | F03 | 203570 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| LOOK-FILE-2244E:PROG | E | 82434 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 5: GREEN: banner, >>, HELP asks COMMAND: |
| MCOPY-HP-1650G:BPUN | G | 6716 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED (blocker B2): 'ERROR 24 AT   5725; PRIVILEGED INSTRUCTION'; lane 2 not measured yet |
| MCOPY-TANB-P03:BPUN | P03 | 36678 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: GREEN: banner P03, > prompt |
| PED-ENG-J:PROG | J | 131072 | root copy of 2026-12-09 (archived); also on disc 6,4 | SYSTEM | PED-ENG-J.HELP | round 5: GREEN (was red): 'DDBTABLES-C :VTM' FILE DOES NOT EXIST, then banner Version J, PED:, HELP lists the commands |
| PERFORM-G00:PROG | G00 | 61440 | root copy of 2026-12-09 (archived); also on disc 4 (CUT SHORT: 61440 bytes, ND image archive 110.2/HD00_imaged.img has 270336) | SYSTEM | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| QED-1644L:PROG | L | 17468 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 5: GREEN: "QED 4.3", * prompt |
| S3-CONFIG-E01:PROG | E01 | 112640 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2 (root copy 112640 bytes differs: lane-2 copy taken) | SYSTEM | - | round 5: GREEN: CONFIG: menu, HELP answered on the screen |
| TELNET-SERV-B05:PROG | B05 | 356352 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED: '[STOP] LAMUFunction (315B) from an ND-100 program, function 12B with 0B 6B 272B, / [STOP] is not built / [STOP] at P=053273: A=000055 D=000003 T=000004 X=000061 B=000247 L=007642' |
| WINCH-TO-FLO-E00:BPUN | E00 | 46082 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 5: RED (blocker B2): 'ERROR 24 AT  54214; PRIVILEGED INSTRUCTION'; lane 2 not measured yet |
| XMSG-COMMAND:PROG | - | 111103 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,3,6 | SYSTEM | - | round 5: GREEN: banner (Release M), X-C:, HELP asks Commands? |
| FTP-CLIEN-D01:PROG | D01 | 178176 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: ' - STACK OVERFLOW AT 103731B' |
| FTP-SERVER-C07:PROG | C07 | 299008 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: back to @ with no text, no MON stop in the log (blocker B3) |
| FTPRT-D02:PROG | D02 | 276480 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: '  ERROR 12 AT  43413; ILLEGAL TIME PARAMETER' |
| PO-PWRFAIL-D02:PROG | D02 | 276480 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| PO-STOP-D02:PROG | D02 | 264192 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: '[STOP] CallCommand (70B) from an ND-100 program: the command PRLS (line PRLS / [STOP] 2240B 1 / ) is not built here / [STOP] at P=003513: A=000166 D=002331 T=000337 X=002776 B=000412 L=153317' |
| RSH-CLIEN-D01:PROG | D01 | 147456 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| TCP-SER-B0-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED (S98, blocker B1): 'TCP-SER-B0-D02.BPUN: a :BPUN that does not start by itself (action 47064)' |
| TCP-SER-B1-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED (S98, blocker B1): 'TCP-SER-B1-D02.BPUN: a :BPUN that does not start by itself (action 53041)' |
| TCP-SER-B2-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| TCP-SER-B3-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| TCPIP-MONITOR:PROG | - | 206848 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: starts, then '*.*.* / TCPIP-MONIT-100 version D00 of October 22, 1991 / ** Error Status from Slib: Error when establishing contact with PL /  Could NOT Connect to TCP / Slib:': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |
| TCPP-D02:PROG | D02 | 299008 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| TELNET-CLIEN-D01:PROG | D01 | 169984 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | round 5: RED: ' - STACK OVERFLOW AT 000002B' |
| BACKUP-SERV-I05:PROG | I05 | 118574 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | UTILITY | - | round 5: RED: '*E* 1996-12-13 20:56:01 DMA-SERVER /     (050011) Illegal execution mode / *I* 1996-12-13 20:56:01 DMA-SERVER /     (050102) Stopping, Version : C01 November 5, 1988' |
| BACKUP-SYS-I05:PROG | I05 | 245156 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | UTILITY | - | round 5: RED: 'NO SUCH FILE NAME' |
| COS-COSP-VSE-D00:BPUN | D00 | 37238 | root copy of 2026-12-09 (archived); also on disc 5 | UTILITY | - | round 5: NOT IN ROOT: in ARCHIVE (round 3: user not known or another version), not tested |
| ENCOS-MON-II-B01:PROG | B01 | 40960 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | round 5: GREEN: banner B01, ENTER COMMAND:, HELP lists commands |
| ENCOS-SER-B0-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| ENCOS-SER-B1-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| ENCOS-SER-B2-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| ENCOS-SER-B3-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | round 5: RED (S98, blocker B1): 'The :BPUN file gives no start address (empty preamble), not running.' |
| XMSG-FIDO-L03:PROG | L03 | 290816 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | round 5: RED: back to @ with no text, no MON stop in the log (blocker B3) |
| XMSG-HDLC-TEST-L:PROG | L | 13312 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | round 5: GREEN: banner 1.13, asks the HDLC unit, HELP answered |
| XMSG-IN-L03:PROG | L03 | 180372 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | round 5: GREEN: asks for the X-MESSAGE user, HELP refused as a user name |
| XMSG-KERNEL-L03:BPUN | L03 | 47668 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | round 5: RED: prints nothing, no MON stop in the log (blocker B3) |
| XMSG-XROUT-L03:BPUN | L03 | 80450 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | round 5: RED (S98, blocker B1): 'XMSG-XROUT-L03.BPUN: a :BPUN that does not start by itself (action 50344)' |
| X25-CLEAR-C00:PROG | C00 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: RED: back to @ with no text, no MON stop in the log (blocker B3) |
| X25-COMMAND-C00:PROG | C00 | 53248 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: starts, then '5 Command Program - ND 210573 - Version C00 of NOVEMBER 13, 1986 / The RT program X25SUPV (SUPERVISOR) is not present (Is the system loaded ?) / Program aborted': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |
| X25-DIAG-C00:PROG | C00 | 57344 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: starts, then '- X.25 DIAGNOSTIC PROGRAM.  November 1986 - / *** Sintran error return in routine ReadDTEs : 46 / NO SUCH FILE NAME / - X.25 DIAGNOSTIC  terminated -': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |
| X25-LTEST-C00:PROG | C00 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: starts, then 'ND X.25 Link Level Test System - ND 210573 - Version C00 of NOVEMBER 13, 1986 / No link level test processes are present. / Program aborted': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |
| X25-PRINTLOG-C00:PROG | C00 | 63488 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: GREEN: banner C00, Output on TER/<file name>:, then asks the log file |
| X25-PTEST-C00:PROG | C00 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: starts, then 'ND X.25 Packet Level Test System - ND 210573 - Version C00 of NOVEMBER 13, 1986 / No packet level test processes are present. / Program aborted': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |
| X25P-DEMO-I-C00:PROG | C00 | 268288 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: starts, then 'Error from Open. Error Number: 16993 (= 265/33) / Program aborted': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |
| X25P-DEMO-L-C00:PROG | C00 | 268288 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | round 5: starts, then 'Error from Open. Error Number: 16993 (= 265/33) / Program aborted': needs the X.25 / TCP-IP RT programs, not installed (blocker B4) |

## Phase 2 - compilers, assemblers, linkers (52 programs)

Test: start by name; works = compiles/assembles/links a small known source to the end.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ASSEMBLER-500:BPUN | 500 | 39327 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - || round 7: GREEN start: banner NORD-500 ASSEMBLER 2.13, HELP asks COMMAND NAME:; no ND-500 source assembled |
| BRF-EDITOR-1858F:BPUN | F | 18432 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - || round 7: GREEN: banner 83.12.01, * prompt, HELP lists the commands |
| DEBUGGER-F01:BPUN | F01 | 107060 | root copy of 2026-12-09 (archived); also on disc 5 | BPUN-FILES | - || round 7: CHECKSUM ERROR, back to @ (the LOAD-BINARY answer; lane 2 not run for this file) |
| DMAC-1915G:BPUN | G | 57476 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,3,6,5 | BPUN-FILES | - || round 7: END OF FILE, back to @ (S98: no start in the preamble, as LOAD-BINARY on lane 2 for the 8 files of S98) |
| F32-FMAC-1920C:BPUN | C | 28844 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - || round 7: GREEN start: - MACF -, IMAGE-FILE : prompt (HELP taken as a file name) |
| F32-MAC-1628C:BPUN | C | 29001 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - || round 7: RED: '[STOP] MON 205B from an ND-100 program is not built' at P=000005. Lane 2 (LOAD-BINARY): ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS, PAGE NO. 100: differs |
| FMAC-1408D:BPUN | D | 28844 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - || round 7: GREEN start: - MACF -, IMAGE-FILE : prompt |
| FTN:BPUN | - | 64550 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - || round 7: GREEN start: FTN-2090I banner, $ prompt, HELP lists the commands; no FORTRAN source in the nd-lang tests, so no compile |
| GPM-2365B:BPUN | B | 3852 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - || round 7: GREEN start: CR/LF TO BE IGNORED ON INPUT? (HELP taken as answers) |
| MAC-1415C:BPUN | C | 28389 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - || round 7: shows the PREVIOUS program's text (GPM's question after GPM, QED 4.3 after QED). Same as lane 2: LOAD-BINARY starts it at 0, whatever is there (S98 round, not a fault) |
| NPL-1896D:BPUN | D | 62288 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - || round 7: GREEN start: NORD PL NOVEMBER 1979 (HELP: 1 ERROR, ILL. STATEMENT) |
| NRL-1935I:BPUN | I | 20790 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - || round 7: GREEN: LDR-1935I, * prompt, HELP lists the commands |
| PLANC-100-A:BPUN | A | 128597 | root copy of 2026-12-09 (archived) | BPUN-FILES | - || round 7: GREEN start: ND-100 PLANC COMPILER FEBRUARY 1, 1982, HELP lists the commands |
| CONVERT-DOM-A03:DOM | A03 | 339968 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | DOMAIN-USER | CONVERT-DOM-A03.HELP, CONVERT-DOM-A03.INIT || round 7: back to @ with no text ; lane 2: the name alone gives NO SUCH FILE NAME (a :DOM is not started by name there), not compared |
| ADA-INST-DD-A00:PROG | A00 | 219856 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: NO SUCH FILE NAME at start, back to @. Lane 2: "(ADA-COMMON)ADA-INST-DD-A00:PROG" NO SUCH USER NAME IN MAIN DIRECTORY: RED, differs (sintranx does not name the missing user) |
| ASSEMBLER-500:PROG | 500 | 41472 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN start: ND-500 ASSEMBLER 2.15, HELP asks COMMAND NAME: |
| AUTOMAKE-500-C00:DOM | C00 | 108544 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - || round 7: GREEN: Version C00, Auto: prompt, HELP lists the commands |
| BASIC:PROG | - | 56834 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: GREEN start: BASIC COMPILER JANUARY 85, READY, HELP lists the commands; no BASIC source in the nd-lang tests |
| BRF-EDITOR:PROG | - | 16696 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: GREEN: banner 83.12.01, HELP lists the commands |
| BRF-LINKER-C01:PROG | C01 | 155648 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2,4 | SYSTEM | - || round 7: GREEN, real test: linked HELLO:BRF (PLANC-100-A-I01) with PLANC-1BANK-F00:BRF, no undefined entries; HELLOP ran and printed HELLO, WORLD (as tests/oracle100/HELLO.out). The library is not in the test root (blocker P1); round 8: GREEN: linked HELLO with PLANC-1BANK-I01 and HW (CC-100-A) with the CC-2 set, both from the test root, both run |
| CAT-CAT5-B06:DOM | B06 | 280957 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - || round 7: GREEN start: Version B06, Cat-500: prompt, HELP lists the commands |
| CC-100-A:PROG | A | 205824 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: GREEN, real test: tools/image/nd500-probes/HW.C with even parity: Errors: none, Code 14w, Data 13w, HW:BRF written. Without parity: illegal character 000 at line 5 (lane 2 run lost: the terminal was left in the ND-500 monitor). Not linked: no C library in the root (P1); round 8: GREEN, linked and run (HELLO WORLD). A flagged CR LF source fails (illegal character 000), the raw one passes: flagged-path defect, see Round 8 |
| CC-BRF-100:PROG | 100 | 143360 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: GREEN start: prints its usage, back to @ |
| CC-COM-100:PROG | 100 | 243200 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: prints nothing, waits (HELP taken); not judged |
| COB-GEN-C00:PROG | C00 | 155648 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: RED: 'Error in accessing UE-ERMSG-EN-B:ERR / NO SUCH FILE NAME' (an error-message file not installed, P8); lane 2 gives the same: same as lane 2; round 8: GREEN start: form ND-100 COB-GEN ND-10536C00; CR on an empty Input file gives Ambiguous file name; ESCAPE does not leave it |
| CODE-COVERAGE:DOM | - | 67637 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - || round 7: GREEN start: banner DECEMBER 3, 1986, Program language: prompt |
| DEBUGGER:PROG | - | 107010 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: RED: '[STOP] MON 205B from an ND-100 program is not built' at P=000005. Lane 2: ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS, PAGE NO. 100: differs |
| DMAC-1915E:PROG | E | 24570 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: banner * DMAC-1915E *, then HELP gives ERROR 24 AT 126311; ILLEGAL INSTRUCTION. Lane 2: ERROR 24 AT 124006; PRIVILEGED INSTRUCTION: RED, differs |
| E-FORTRAN-100:PROG | 100 | 608256 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - || round 7: NOT OPEN FOR SEQUENTIAL WRITE, NO SUCH FILE NAME, back to @; lane 2 the same two lines: same as lane 2 |
| F32-FMAC-1920C:PROG | C | 28792 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN start: - MACF -, IMAGE-FILE : |
| F48-FMAC-1408D:PROG | D | 32768 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN start: - MACF -, IMAGE-FILE : |
| FMAC-1408D:PROG | D | 30720 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2 | SYSTEM | - || round 7: GREEN start: - MACF -, IMAGE-FILE :. The installed archive copy is 30720 bytes; ndtool gives the lane-2 file 28791 bytes (15 pages); not compared byte by byte |
| FMAC-1920C:PROG | C | 30720 | root copy of 2026-12-09 (archived); also on disc 3,4,5 | SYSTEM | - || round 7: RED: first start printed only H; started again: ERROR 24 AT 177771; PRIVILEGED INSTRUCTION. Lane 2: prints nothing, waits, ESCAPE gives USER BREAK AT 43136B: differs |
| FORTRAN-100-F02:PROG | F02 | 655360 | root copy of 2026-12-09 (archived); also on disc 6,2 | SYSTEM | - || round 7: GREEN start: 203053F02 banner, FTN: prompt; no FORTRAN source in the nd-lang tests |
| FTN-2090I:PROG | I | 64498 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN start: FTN-2090I banner, HELP lists the commands |
| GPM-2365B:PROG | B | 3800 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - || round 7: GREEN start: CR/LF TO BE IGNORED ON INPUT? |
| INSTALL-ADA-A00:PROG | A00 | 214788 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: NO SUCH FILE NAME at start, back to @ (an install program; its input files are not in the root) |
| LED-FORTRAN-A01:DOM | A01 | 1302269 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - || round 7: GREEN start: LED screen editor May 26, 1987, HELP page drawn |
| LED-NEW:DOM | - | 625949 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN start: LED August 24, 1988, HELP page drawn |
| LINKER-B01:DOM | B01 | 724992 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | LINKER-B01.HELP, LINKER-B01.INIT || round 7: RED: 'Format of found DDBTABLES is not supported by this VTM.', back to @. Lane 2: a :DOM is not started by name there (NO SUCH FILE NAME), not compared. Blocks linking every ND-500 object (PLANC-500, NC); round 8: GREEN: banner B01, NDL(ADV):, linked HELLO5 (PLANC-500), the domain runs. HELP prints nothing until ESCAPE |
| MAC-1415C:PROG | C | 28160 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN, real test: assembled T0101 (tests/npl/tutorial/ch01/T0101.mac, even parity): 000000 DIAGNOSTICS |
| MAC-1628C:PROG | C | 28160 | root copy of 2026-12-09 (archived); also on disc 6,4,5 | SYSTEM | - || round 7: GREEN, real test: assembled T0101 (even parity): 000000 DIAGNOSTICS, T0101E:BRF written. A source without parity gives ILL. CHARACTER on every line (the oracle scripts set even parity for the same reason) |
| MACM-1718L:BPUN | L | 35350 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: ERROR 24 AT 132444; PRIVILEGED INSTRUCTION; lane 2 (LOAD-BINARY) the same at the same address: same as lane 2 |
| NC-A06:DOM | A06 | 333041 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - || round 7: RED, real test: HW:C: preprocessing, syntax check, semantic check ok, then '[STOP] MON halt: ExecuteCommand (317B): CAT-CAT5-B: no program starter in this frontend' (the code generator is started through 317B) |
| ND-500-MON-J:PROG | J | 253356 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6 | SYSTEM | - || round 7: RED: '[STOP] MON 60B from an ND-100 program is not built' at P=146256. Lane 2: ND-500/5000 MONITOR Version J04, ND-5000: prompt, HELP answered: differs |
| NPL-1896D:PROG | D | 62236 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - || round 7: GREEN, real test: @DEV T0101:NPL,"T0101:LIST","T0101X:MAC": END OF COMPILATION, 0 ERRORS; T0101X:MAC equal byte for byte (CR and parity taken off) to tests/npl/tutorial/ch01/T0101.mac from the real compiler |
| NRL-1935L:PROG | L | 21812 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: GREEN: LDR-1935J banner, HELP lists the commands |
| PLANC-100-A-I01:PROG | I01 | 399360 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - || round 7: GREEN, real test: COMPILE HELLO:PLNC (tests/oracle100/HELLO.PLNC): 8 Lines compiled, No diagnostics; linked and ran, see BRF-LINKER-C01; round 8: GREEN: linked with PLANC-1BANK-I01 from the test root, runs |
| PLANC-100-B-I01:PROG | I01 | 395264 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - || second segment of PLANC-100-I01, not run by name (see the PLANC-100 references section). round 7: prints nothing (once an H); ESCAPE: USER BREAK AT 22B. Lane 2: prints nothing, ESCAPE not taken (terminal silent): both print nothing; ESCAPE differs |
| PLANC-100-C:PROG | C | 169984 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - || round 7: RED: AMBIGUOUS FILE NAME at start, back to @. Lane 2: banner ND-100 PLANC COMPILER JANUARY 20, 1984 VERSION E, * prompt, HELP lists the commands: differs |
| PLANC-500-G00:DOM | G00 | 1050031 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - || round 7: GREEN compile, real test: COMPILE HELLO:PLNC: 9 LINES COMPILED, 0 DIAGNOSTICS, HELLO5:NRF written. Not linked or run: LINKER-B01 stops (P2); round 8: GREEN: compiled, linked with LINKER-B01 and run: HELLO, WORLD |
| PLANC-GEN-A00:PROG | A00 | 155648 | root copy of 2026-12-09 (archived) | SYSTEM | - || round 7: RED: 'Error in accessing UE-ERMSG-EN-B:ERR / NO SUCH FILE NAME' (P8); round 8: GREEN start: form ND-100/500 PLANC GENerator Version A00 |

## Phase 3 - NOTIS and the office programs (one at a time) (112 programs)

Test: start by name; works = its first screen or prompt, then one main command.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ISAM-INTER-G:BPUN | G | 99745 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| ISAM-SERVICE-G:BPUN | G | 127393 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| NOTIS-TF-NO-L00:BPUN | L00 | 87037 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| NOTIS-TF-SWE-K:BPUN | K | 98678 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| SIB2-LOOKLOG-D:BPUN | D | 51617 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| WP-EDITOR-K:BPUN | K | 127188 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| WP-MAIN-NO-L00:BPUN | L00 | 32790 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| WP-MAIN-SWE-K:BPUN | K | 32068 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| WP-PRINT-K:BPUN | K | 129642 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| DOC-IN-S5-C05:PROG | C05 | 190982 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DBCONV-F02:PROG | F02 | 225280 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DBM-500-F04:PROG | F04 | 11264 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DPA-F00:PROG | F00 | 83968 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DRL-500-F02:PROG | F02 | 11264 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-LOOKLOG-F00:PROG | F00 | 92160 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIBAS-SERV-F02:PROG | F02 | 131072 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIBINTER-F00:PROG | F00 | 249856 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| UNIQ-CONV-C06:PROG | C06 | 231424 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| UNIQ-IN-S5-C06:PROG | C06 | 192644 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| XTRA-IN-S5-C06:PROG | C06 | 189362 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| ID-MS-500-B03:PROG | B03 | 36864 | root copy of 2026-12-09 (archived); also on disc 4 | DOMAIN-USER | - |  |
| DS-SUBSTITUTE:PROG | - | 28672 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| ID-SERVICE-B03:PROG | B03 | 176128 | root copy of 2026-12-09 (archived); also on disc 4,4 | ND-OPERATIONS | - |  |
| DS-BS-500-D03:PROG | D03 | 36864 | root copy of 2026-12-09 (archived); also on disc 4 | NOTIS | - |  |
| DS-DS-500-D03:PROG | D03 | 36864 | root copy of 2026-12-09 (archived); also on disc 4 | NOTIS | - |  |
| TF-LIB-COMPRESS:PROG | - | 28672 | root copy of 2026-12-09 (archived); also on disc 4 | NOTIS | - |  |
| BG-PR0-EN-C04:PROG | C04 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-PR1-EN-C04:PROG | C04 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-PR2-EN-C04:PROG | C04 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-PR3-EN-C04:PROG | C04 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-RAST-C04:PROG | C04 | 235520 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-UI0-EN-C04:PROG | C04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-UI1-EN-C04:PROG | C04 | 411648 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-UI2-EN-C04:PROG | C04 | 409600 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BACKUP-NO-D04:PROG | D04 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BACKUP-SW-D04:PROG | D04 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BDSEG-D04:BPUN | D04 | 87467 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BSSEG-D04:BPUN | D04 | 119285 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-DDSEG-D04:BPUN | D04 | 131163 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-DSSEG-D04:BPUN | D04 | 119993 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SEG1-D04:PROG | D04 | 409600 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SEG2-D04:PROG | D04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SERVICE-D04:PROG | D04 | 172032 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SUPPORT-D04:PROG | D04 | 262144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-XCOM-A06:PROG | A06 | 151552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-SETLNG-1-B03:PROG | B03 | 266240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-TSSERVER-B03:PROG | B03 | 239616 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-USSERVER-B03:PROG | B03 | 221184 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-UTIL-B04N:PROG | - | 129024 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-TABLES-G02:PROG | G02 | 266240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-WP-100-M04:PROG | M04 | 195144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-WP-100-L:PROG | L | 6144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-DB-SW-G03:PROG | G03 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-EDIT-SW-G03:PROG | G03 | 417792 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-MAIN-SW-G03:PROG | G03 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SERO-SW-G03:PROG | G03 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SERVICE-B:PROG | B | 236544 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SERVICE-SW-G3:PROG | - | 221184 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SPADOK-SW-G03:PROG | G03 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-START-SW-G03:PROG | G03 | 405504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-UPDATE-B:PROG | B | 313344 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-UPDATE-SW-G03:PROG | G03 | 258048 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ISAM-INTER-K01:PROG | K01 | 120832 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ISAM-SERVICE-K02:PROG | K02 | 211456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-BG-SW-B02:PROG | B02 | 464896 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-CALC-B00:PROG | B00 | 169984 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-DS-NO-D04:PROG | D04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | NOTIS-DS-NO-D04.CONF, NOTIS-DS-NO-D04.NDPF |  |
| NOTIS-DS-SW-D04:PROG | D04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-ID-B06N:PROG | - | 233472 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-TF-EN-M05:PROG | M05 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-TF-NO-M08:PROG | M08 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-TF-NO-MM06:PROG | - | 266240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTS-SERVICE-C01:PROG | C01 | 88064 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2 | SYSTEM | - |  |
| SIB2-DATA-F02:BPUN | F02 | 115887 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DBM-100-F02:PROG | F02 | 264192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DBM-D:PROG | D | 466944 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DRL-A-F02:PROG | F02 | 532480 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DRL-B-F02:PROG | F02 | 729088 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DRL-D:PROG | D | 520192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-PROG-F02:BPUN | F02 | 130999 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-SCHEMAS-D:BPUN | D | 34209 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIBAS-SERV-MH-D:BPUN | D | 90529 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIBINTER-MH:BPUN | - | 82327 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIBTEST-MAINT:PROG | - | 38400 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| TEXT-CONVERT:PROG | - | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TEXT-SYS-IN:PROG | - | 166496 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TF-MAIN-N09:PROG | N09 | 200704 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TF-UTIL-N09:PROG | N09 | 45056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UNIQ-IN-S1-C06:PROG | C06 | 191600 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-COMPOUND-A-C:PROG | C | 76288 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-COMPOUND-D-C:PROG | C | 92160 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-SEGMENT-E-D:BPUN | D | 131326 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-SEGMENT-N-D:BPUN | D | 131326 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-SEGMENT:BPUN | - | 57718 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-CMD-N09:PROG | N09 | 131072 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-EDITOR-N09:PROG | N09 | 118784 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-HYPH-M08:PROG | M08 | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-INST-100-N08:PROG | N08 | 212796 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-IO-N09:PROG | N09 | 126976 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-MAIN-EN-M05:PROG | M05 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-MAIN-N09:PROG | N09 | 213504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-MAIN-NO-M08:PROG | M08 | 198656 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-N-TO-M-N05:PROG | N05 | 165888 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-OUT-TO-S-N05:PROG | N05 | 212992 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-PRINT-N09:PROG | N09 | 133120 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-PRM-M08:PROG | M08 | 147456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-RES-N09:PROG | N09 | 108544 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-SPOL-N09:PROG | N09 | 98304 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-UTIL-M08:PROG | M08 | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| XTRA-IN-S1-C06:PROG | C06 | 191084 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-TABLES:PROG | - | 53248 | root copy of 2026-12-09 (archived); also on disc 3 | VTM-COMPOUND | - |  |
| VTM-COMPOUND-G03:PROG | G03 | 253952 | root copy of 2026-12-09 (archived); also on disc 3 | VTM-COMPOUND | - |  |

## Phase 4 - games, under user GAMES (26 programs)

Test: start by name as user GAMES; works = first screen, one move. Round 8: each game under the user of "Where each program goes" (GAMES, NO-GA or ADV-ENG), results and blockers in the Round 8 section.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ADVENTURE-RAW:PROG | - | 61440 | root copy of 2026-12-09 (archived); also on disc 6 | ADV-ENG | - | round 8: same as lane 2: prints ?, a CR gives AMBIGUOUS FILE NAME, back to @ |
| ADVENTURE:PROG | - | 131584 | root copy of 2026-12-09 (archived); also on disc 6 | ADV-ENG | - | round 8: start GREEN (colossal cave is closed ... Are you a wizard?); NO got no answer in 2.5 s (G2); round 9: GREEN: NO gives Very well ... Would you like to do that? |
| BACKGAMMON:PROG | - | 32768 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: draws the board with stray #6 codes; lane 2: BASIC RUN ERROR AT ADDRESS 124662: ZERO OR NEGATIVE MARGIN: differs (G3); round 9: RED: draws the board and asks Ditt trekk; lane 2 again BASIC RUN ERROR AT ADDRESS 124662: ZERO OR NEGATIVE MARGIN. The monitor calls before the board are GetBasicTime 11B and HOLD (70B) only (G3). Evidence ~/p9-evidence/BACKGAMMON/ |
| BONDESJAKK:PROG | - | 26624 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: GREEN: Kan du reglene? N prints the rules |
| BREAKOUT:PROG | - | 20480 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: RED: only 'O YOU NEED' at column 68; lane 2: DO YOU NEED INSTRUCTIONS (Y/N)? (G5); round 9: same as lane 2: SINTRAN drops NUL bytes, so the D lands in the cursor-address column and a real TDV 2200 also shows 'O YOU NEED' (lane C, measured on lane 2); round 9's reading of the bytes written showed the D, not the drawn screen |
| CASTLE:PROG | - | 32768 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: menu drawn with stray #6/Ng/Ni, CR back to @; lane 2: NO TERMINATION DEFINED!, the menu as escape codes: differs (G3); round 9: prints NO TERMINATION DEFINED! and the menu as escape codes, as lane 2 did in round 8; the round-8 stray codes are gone (not run on lane 2 again) |
| DIGGER-32-NO:PROG | - | 30208 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: GREEN: asks the name, CR asks the next question |
| DIGGER-48-NO:PROG | - | 30720 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: prints nothing, back to @; lane 2 the same: same as lane 2 (G1) |
| DUNGEON:PROG | - | 186368 | root copy of 2026-12-09 (archived) | GAMES | - | round 8: GREEN: Welcome to Dungeon, OPEN MAILBOX: A leaflet |
| FIDO-32-NO:PROG | - | 27648 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: GREEN: banner, CR asks Navn |
| FIDO-48-NO:PROG | - | 28672 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: GREEN: banner, CR asks Navn |
| FYR-LAUS:PROG | - | 268288 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: GREEN: N to the instructions question asks Antall punkter (1-100) |
| KALENDER:PROG | - | 77824 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: ERROR 24 AT 140351; PRIVILEGED INSTRUCTION; lane 2 the same: same as lane 2 (G1) |
| LABYRINT:PROG | - | 266240 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: GREEN: N draws the maze |
| LIST-RANKING:PROG | - | 12288 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: GREEN (12288-byte copy; disc 3's 4096-byte copy refused, moved to ARCHIVE): asks File name, then (NO-GA)LABYRINT (J/N)? |
| MACMAN-32-NO:PROG | - | 22016 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: GREEN: banner, name, next question; after ESCAPE Failed to open PASCAL-ERR (G6) |
| MACMAN-48-NO:PROG | - | 22528 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: ERROR 24 AT 162606; PRIVILEGED INSTRUCTION; lane 2 the same: same as lane 2 (G1) |
| MASTERMIND-32-NO:PROG | - | 46592 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: GREEN: rules, CR asks who sets the code |
| MASTERMIND-48-NO:PROG | - | 43008 | root copy of 2026-12-09 (archived); also on disc 3 | NO-GA | - | round 8: ERROR 24 AT 64104; ILLEGAL INSTRUCTION; lane 2 the same: same as lane 2 (G1) |
| ORM:PROG | - | 71680 | root copy of 2026-12-09 (archived); also on disc 3,4 | NO-GA | - | round 8: RED: prints nothing, ESCAPE USER BREAK AT 5B; lane 2: ERROR 24 AT 27421; ILLEGAL INSTRUCTION (G4); round 9: same as lane 2: the file is broken (pages 1-9 all zero, checked on the evidence copy; zero start address measured by lane C), and lane C's lane-2 run also ends at USER BREAK AT 5B, only more slowly. Evidence ~/p9-evidence/ORM/ |
| SKATTEJAKT:PROG | - | 131584 | root copy of 2026-12-09 (archived); also on disc 6,6 | GAMES | - | round 8: start GREEN (banner, ... se reglene?); N got no answer in 2.5 s (G2); round 9: GREEN: with a 4 s quiet wait N prints the start room (Du st}r ved enden av en vei ...) |
| SPILL-32:PROG | - | 79360 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: shows '... begynner med spillet Othello', '... du m} vente', nothing more in 2.5 s (G2); round 9: RED: after the two OpenFile calls (SPILL-BRUKSANV:DATA as 101B, SPILL-HANGMAN:DATA) it calls InByte on 101B about 62000 times, each answered error 3B, and draws nothing; lane 2 draws the menu (1 - Othello ... 0 - SLUTT, Angi spill nummer:) (G7). Evidence ~/p9-evidence/SPILL-32/ |
| SVHA-ADVENTURE:PROG | - | 87040 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: banner text, CR got no answer in 2.5 s (G2); round 9: GREEN: CR shows the second page (This ADVENTURE is based on ...) |
| TERRANOVA-32-NO:PROG | - | 25088 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: GREEN: banner, CR asks the name |
| TRON-32-NO:PROG | - | 24064 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - | round 8: GREEN: S gives TRON er her! Hvor mange skal spille? (2-4) |
| XKATTEJAKT:PROG | - | 131584 | root copy of 2026-12-09 (archived); also on disc 6 | GAMES | - | round 8: start GREEN (hulen er stengt ... Er du en trollmann?); N got no answer in 2.5 s (G2); round 9: GREEN: N gives Javel ... Har du lyst til } gj|re det. |

## Phase 5 - everything else (293 programs)

Test: start by name; works = prompt or banner, no MON stop.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| TPE-MON-100-B01:BPUN | B01 | 56182 | root copy of 2026-12-09 (archived); also on disc 5; floppy: ND archive cv/1.img | BPUN-FILES | - | round 9: stops on a file: LOAD-BINARY TPE-MON-100-B01 / END OF FILE //  |
| KERMIT:PROG | - | 45568 | root copy of 2026-12-09 (archived); also on disc 3; floppy: ND archive Frode/NTH-Kermit/NTH-Kermit.img | KERMIT | - | round 9: stops on a file: NTH Kermit for ND-10/100 Version 3.1e / Kermit-ND> // IN LINE 230 / AT ADDRESS 153641 |
| MINTAN:PROG | - | 44032 | root copy of 2026-12-09 (archived); also on disc 4,4 | MAG-TAPE | - | round 9: starts: =========================================== / MAG-TAPE CONTROLLER           (1 OR 2): // MAG-TAPE SUB-UNIT       (0, 1, 2 OR 3): / USER BREAK AT   50743B |
| OE-REGIST-A00:PROG | A00 | 147456 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: starts: Give new input on the next line (CR to exit) / Enter input: // Error in OE-regist Open file: HELP / Status returned from SINTRAN: 56B |
| OEA-AREAS-A00:PROG | A00 | 256000 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: stops on a file: OEA-AREAS-A00 / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1H[2J[1;1H[5;1H[5;1H    NgN'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N' |
| OEB-BCKUP-A00:PROG | A00 | 399360 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: RED, stop: [STOP] MON 5B from an ND-100 program is not built / [STOP] at P=157502: A=000002 D=000045 T=000000 X=104017 B=104756 L=153005 //  |
| OEC-EDIT-A00:PROG | A00 | 409600 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: prints nothing: OEC-EDIT-A00 //  |
| OEC-MAIN-A00:PROG | A00 | 399360 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: stops on a file: OEC-MAIN-A00 / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1H[6;5H[6;5HNgN'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N |
| OEC-SERVER-A00:PROG | A00 | 174080 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: starts: You must be user SYSTEM when running in background / You are not authorized to do this //  |
| OEF-FUNCT-A00:PROG | A00 | 161792 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: starts: OEF-FUNCT-A00 / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1H[24;1H[2K[24;1H[24;1H[24;1H[2;7m Velg den funksjonen du /nsker. Trykk SLUTT for } g} ut av programme |
| OEP-PERFO-A00:PROG | A00 | 245760 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: RED, stop: [STOP] MON 60B from an ND-100 program is not built / [STOP] at P=031012: A=056062 D=000033 T=000337 X=056067 B=056247 L=061654 //  |
| OES-MAIN-A00:PROG | A00 | 399360 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: stops on a file: OES-MAIN-A00 / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1H[3;1H[3;1H[3;1H[2;7m    SYSTEMSTATUS                  Versjon : A00 - 1987-03-01        ND211069    [ |
| OES-NEXT-A00:PROG | A00 | 397312 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: prints nothing: OES-NEXT-A00 //  |
| OEV-VERIF-A00:PROG | A00 | 249856 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | round 9: stops on a file: OEV-VERIF-A00 / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1HPL31\[2J[1;1H[1;1H[1;1HKlargj/r Verifikasjon av filsystemet[1;37H[0K[1;37H[1;1H[2J[1;1H[5;1H[5;1HNgN'N'N'N'N |
| START-OSEBERG:PROG | - | 98314 | root copy of 2026-12-09 (archived); also on disc 5 | RT | - | round 9: starts: [STOP] GetUserEntry (44B) by user RT was not measured on SINTRAN III / [STOP] at P=135303: A=004070 D=000037 T=000000 X=005537 B=004330 L=005155 //  |
| 100-ERRCOR-2339B:BPUN | B | 18574 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY 100-ERRCOR-2339B / ERROR 24 AT   4556; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| 1158-SIMPL-2219A:BPUN | A | 758 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY 1158-SIMPL-2219A / ERROR 24 AT     27; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| 210636C00-IN-EN:PROG | - | 176404 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-en-1d.img | SYSTEM | - | round 9: starts: *               13-DEC-96     --     23:21:03               * / * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //  |
| 210733C00-IN:PROG | - | 173244 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210733c00-xx-1d.img | SYSTEM | - | round 9: starts: *               13-DEC-96     --     23:21:11               * / * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //  |
| ACC-CONV-203904A:PROG | A | 72192 | root copy of 2026-12-09 (archived); floppy: ND archive Frode/ND-10315D/ND-10315D-PART3.img | SYSTEM | - | round 9: starts: ACC-CONV-203904A / WAS PREVIOUS VERSION USED A-,B- OR C(81.11.13)-VERSION? (A/B/C) // HELP / WAS PREVIOUS VERSION USED A-,B- OR C(81.11.13)-VERSION? (A/B/C) |
| ACC-S-32-203900A:PROG | A | 479232 | root copy of 2026-12-09 (archived); floppy: ND archive Frode/ND-10315D/ND-10315D-PART2.img | SYSTEM | - | round 9: stops on a file: ACC-S-32-203900A / NO SUCH FILE NAME //  |
| ACC-S-48-203899B:PROG | B | 479232 | root copy of 2026-12-09 (archived); floppy: ND archive Frode/ND-10315D/ND-10315D-PART1.img | SYSTEM | - | round 9: stops on a file: ACC-S-48-203899B / NO SUCH FILE NAME //  |
| AD-PROD-C00:PROG | C00 | 176128 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: starts: AD-PROD-C00 / NO ROUTINEERROR HANDLER, ERRETURN=000056B //  |
| AIM:PROG | - | 10240 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: AIM / Could not load the :PROG file - not running. Bank1 needs words 000000B to 025260B; the file ends at word 011400B, 6065 words short. SINTRAN III loads whole pages, s |
| BA-SEG1-D04:PROG | D04 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BEREGNING:PROG | - | 155648 | root copy of 2026-12-09 (archived); also on disc 4,4 | SYSTEM | - | round 9: starts: BEREGNING / Q[78lQ[30;7;80l[62;62hPL10\PL20\PL30\PL40\[2J[1;1H[1;1HPROGRAM BEREGNING[5;10HOPPGI INNSATT-NR:   /    /  [5;28H06[5;28H // [5;28H[5;28H[5;28H[5;28H[5;31H.... |
| BIG-RAND-1876C:BPUN | C | 4662 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY BIG-RAND-1876C / ERROR 24 AT   2010; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| BIGFUNC-1824I:BPUN | I | 16174 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-10115J.img | SYSTEM | - | round 9: RED: LOAD-BINARY BIGFUNC-1824I / ERROR 24 AT  17020; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| BIMS-1871C:BPUN | C | 11661 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-10115J.img | SYSTEM | - | round 9: RED: LOAD-BINARY BIMS-1871C / ERROR 24 AT   5532; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| CACHE-2063D:BPUN | D | 39314 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY CACHE-2063D / ERROR 24 AT  15221; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| CARDR-1642A:BPUN | A | 3560 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY CARDR-1642A / ERROR 24 AT   2502; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| CAT:PROG | - | 141312 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - | round 9: starts: CAT / Usage: cat < file 1 > [ < file 2 > ]... [ < file N > ] //  |
| CHATA-1832A:BPUN | A | 2114 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY CHATA-1832A / ERROR 24 AT   1215; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| CLEAR-DEVICE:PROG | - | 12288 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: CLEAR-DEVICE / CLEAR-DEVICE: not in sintranx yet //  |
| CODPRO:PROG | - | 225280 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: Description source file / / (OTS-CRS-SOURC-1)PD-COND-TAB:SYMB / : // Description data file / / (OTS-CRS-SOURC-1)COMPO-DESC-DATA:DATA / : |
| CONFI-INV-1672N:BPUN | N | 34100 | root copy of 2026-12-09 (archived); floppy: ND archive moved/T1.IMG | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // NO SUCH COMMAND / > |
| CONFIGURATIO-C08:BPUN | C08 | 1536 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - | round 9: RED, stop: LOAD-BINARY CONFIGURATIO-C08 / LOAD-BINARY: not done: a :BPUN that ends inside its block (LODX's END OF FILE, not measured) //  |
| CONO:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ***************************** / COMMAND: // COMMAND: / USER BREAK AT   65615B |
| CPU-TYPE:PROG | - | 133120 | root copy of 2026-12-09 (archived); floppy: ND archive S/nddisk5.img | SYSTEM | - | round 9: starts: CPU-TYPE / NOT OPEN FOR SEQUENTIAL WRITE //  |
| CVS:PROG | - | 28792 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: CVS / - MACF - // HELP / USER BREAK AT  160066B |
| DACBM:PROG | - | 110592 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: DACBM / INPUT ? // FORTRAN RUN-TIME ERROR 000412 AT ADDRESS 000025 / BAD CHAR. ON INPUT |
| DATABASE-GENERAT:PROG | - | 154112 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: File system error is: / NO SUCH FILE NAME //  |
| DB-GRAFS:BPUN | - | 57718 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: LOAD-BINARY DB-GRAFS // USER BREAK AT       0B |
| DB-SEGMENT-D:BPUN | D | 112172 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: LOAD-BINARY DB-SEGMENT-D // USER BREAK AT      14B |
| DCON:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ***************************** / COMMAND: // COMMAND: / USER BREAK AT   63273B |
| DESCRIBE-PG-K03:PROG | K03 | 337920 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-xx-01d.img | SYSTEM | - | round 9: starts: DESCRIBE-PG-K03 / Missing text 2177D in NORTX-SEM //  |
| DEVTEST:PROG | - | 34304 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: DEVICE 206B:           -32608 / DEVICE 207B:           -32608 //  |
| DIMS-1453F:BPUN | F | 17004 | root copy of 2026-12-09 (archived); floppy: ND archive moved/T1.IMG | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // > / USER BREAK AT   17230B |
| DISC-TEMA-E:BPUN | E | 48366 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ISSUED : 1. FEBRUARY 1983 / DISC NAME: // DISC NAME: / USER BREAK AT   53556B |
| DRAW-PDRIVER-B04:PROG | B04 | 188416 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1HPlotting program for Computer Graphics Metafiles / ND-100 version FEBRUARY 16, 1988[4;1H[2K[4;1HInput file name: //  |
| DRAW0-B04:PROG | B04 | 233472 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW1-B04:PROG | B04 | 131072 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW2-B04:PROG | B04 | 129024 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW3-B04:PROG | B04 | 129024 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRUMS-1297A:BPUN | A | 4666 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY DRUMS-1297A / ERROR 24 AT      2; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| DS1172-2282C:BPUN | C | 15118 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY DS1172-2282C / ERROR 24 AT   3222; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| DSERV-1395A:BPUN | A | 3346 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY DSERV-1395A / ERROR 24 AT   1525; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| ECCTEST-2224B:BPUN | B | 14398 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY ECCTEST-2224B / ERROR 24 AT     22; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| ECHOMA:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] 000004B) is not built / [STOP] at P=042130: A=000744 D=000000 T=000044 X=000004 B=001112 L=036335 //  |
| ECHOPL:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] 000004B) is not built / [STOP] at P=042417: A=000417 D=000000 T=000044 X=000004 B=000565 L=036624 //  |
| ECHOUD:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] 000004B) is not built / [STOP] at P=041433: A=000414 D=000000 T=000044 X=000004 B=000562 L=035640 //  |
| ER-S3WD-LOG-D01:PROG | D01 | 88064 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: ERS/SINTRAN III Error Log Lister  Version D01 March 22, 1990 / Log file name    /ER-S3WD-LOG:DATA/ : // NO SUCH FILE NAME / Log file name    /ER-S3WD-LOG:DATA/ : |
| ER-S3WD-MANA-D01:PROG | D01 | 26624 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ER-S3WD-MANA-D01 / ERS/SINTRAN III Watchdog Manager  Version D01 March 22, 1990 //  |
| ERRCOR-2112A:BPUN | A | 6882 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY ERRCOR-2112A / ERROR 24 AT   2223; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| ES-PICT-2216A:BPUN | A | 1978 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY ES-PICT-2216A / ERROR 24 AT     25; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| EXTEN-ONE-1519B:BPUN | B | 4768 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY EXTEN-ONE-1519B / ERROR 24 AT    707; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| FILE-COMPARE:DOM | - | 2136064 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ---   ND FILE-COMPARE, vers. ND-10603B   SEPTEMBER 10, 1985   --- / FCOM: // FCOM: / aborted |
| FILE-EXTRACT:PROG | - | 38912 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: prints nothing: FILE-EXTRACT // USER BREAK AT   73600B |
| FILE-HANDLER-C00:PROG | C00 | 206848 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10516c01-1d.img | SYSTEM | - | round 9: starts: ............ File Handler ND-10516C Explain(y/n),Exit(e):Save command file:Split file:Input file..:Record type input file :Record length..:Output file.:Record type output |
| FILE-PATCHER:PROG | - | 60510 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: 'DDBTABLES-C     :VTM' FILE DOES NOT EXIST / NO ROUTINEERROR HANDLER, ERRETURN=000056B //  |
| FILE-TEST-32:PROG | - | 23552 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: -- PATCH-FILE   TEST PROGRAM     VER.H 171182 -- / MODE TO USE (CONSISTENS/OUTPUT):? // [STOP] built here: OPERATOR on another terminal than 1 (not measured) / [STOP] at  |
| FILE-TEST-48:PROG | - | 23552 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: -- PATCH-FILE   TEST PROGRAM     VER.H 171182 -- / MODE TO USE (CONSISTENS/OUTPUT):? // [STOP] built here: OPERATOR on another terminal than 1 (not measured) / [STOP] at  |
| FILE-TEST-H:PROG | H | 18432 | root copy of 2026-12-09 (archived); floppy: ND archive S/nddisk5.img | SYSTEM | - | round 9: starts: PATCH-FILE TEST PROGRAM V.3.0 FOR SINTRAN III VER.H  JANUARY 17, 1984 / Mode to use (CONSISTENCY/OUTPUT) : // HELP / SYMBOL-1-LIST file : |
| FIND-FILE:PROG | - | 16384 | root copy of 2026-12-09 (archived); also on disc 6 | SYSTEM | - | round 9: starts: FIND-FILE / Filename: // [STOP] ndfs.enter_count of user FLOPPY-USER is not there / [STOP] at P=015266: A=010014 D=000037 T=000000 X=007701 B=000250 L=007652 |
| FINGER:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] 000004B) is not built / [STOP] at P=055060: A=000414 D=000000 T=000044 X=000004 B=000562 L=051265 //  |
| FL-LOOPS-1996A:BPUN | A | 1172 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY FL-LOOPS-1996A / ERROR 24 AT      1; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| FLOATING-1529D:BPUN | D | 4272 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY FLOATING-1529D / ERROR 24 AT   3461; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| FLOTE:PROG | - | 34815 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: FLOTE / WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK //  |
| FONTLOAD:PROG | - | 34816 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: FONTLOAD // [STOP] (ND-OP)XEROX:INIT,1, ) is not built here / [STOP] at P=032116: A=000365 D=000435 T=000001 X=000356 B=000550 L=000057 |
| FOUR-CH-1418E:BPUN | E | 2976 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY FOUR-CH-1418E / ERROR 24 AT      4; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| FS:BPUN | - | 124 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - | round 9: stops on a file: LOAD-BINARY FS / END OF FILE //  |
| GRAFS:BPUN | - | 131446 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] MON 167B from an ND-100 program is not built / [STOP] at P=167221: A=167130 D=000000 T=002000 X=000005 B=000000 L=000000 //  |
| GREMS-2231G:BPUN | G | 15274 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-10115J.img | SYSTEM | - | round 9: RED: LOAD-BINARY GREMS-2231G / ERROR 24 AT   6546; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| GREP:PROG | - | 145920 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: GREP // Ge str{ng ? / Ge utfil ( *=Terminal ) ? |
| HDLC-2-2370A:BPUN | A | 16494 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY HDLC-2-2370A / ERROR 24 AT  17000; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| HDLC-MEGALINK-B:BPUN | B | 28350 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-disk-00507.img | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // NO SUCH COMMAND / > |
| HPMAG-1523C:BPUN | C | 9826 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY HPMAG-1523C / ERROR 24 AT    430; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| IDB-SIMULATOR:PROG | - | 204288 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: Program terminates !! / ---- Exit from IDB service program ---- //  |
| IDB-XREF:PROG | - | 30208 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] 100000B) is not built / [STOP] at P=007460: A=000036 D=006057 T=100002 X=100000 B=005650 L=005455 //  |
| IN-CONV-XX-A03:PROG | A03 | 195250 | root copy of 2026-12-09 (archived); floppy: ND archive 500/CONVERT-DOMAIN/ND-disk-00037.img | SYSTEM | - | round 9: stops on a file: ^ / NO SUCH FILE NAME //  |
| IN-HUFFMAN-D00:PROG | D00 | 145408 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: IN-HUFFMAN-D00 / Usage: HUFFMAN <PACK/UNPACK> <from-file> <to-file> (<crypto-key>) //  |
| IN-LINK-XX-B01:PROG | B01 | 192510 | root copy of 2026-12-09 (archived); floppy: ND archive 500/nd-linker/ND-disk-00029.img | SYSTEM | - | round 9: stops on a file: ^ / NO SUCH FILE NAME //  |
| IN-NLL-XX-H02:PROG | H02 | 194484 | root copy of 2026-12-09 (archived); floppy: ND archive 500/linkage-loader/ND-disk-00042.img | SYSTEM | IN-NLL-XX-H02.INIT | round 9: stops on a file: ^ / NO SUCH FILE NAME //  |
| INDX:PROG | - | 117760 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ***************************** / COMMAND: // COMMAND: / USER BREAK AT   53147B |
| INIT-DATA:PROG | - | 15360 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: INIT-DATA / FILENAVN ? // RECORDLENGDE ? / USER BREAK AT   31250B |
| INST-BASY-I05:PROG | I05 | 181422 | root copy of 2026-12-09 (archived); floppy: ND archive Frode/210337I05-XX/210337I05-XX-01D.img | SYSTEM | - | round 9: RED, stop: [STOP] 210337,(SYSTEM)TEMP-FILE-37D:TEMP) is not built here / [STOP] at P=076660: A=000125 D=000045 T=000000 X=076651 B=000310 L=077006 //  |
| INST-BG-500-C02:PROG | C02 | 194560 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10793c02-en-01d.img | SYSTEM | - | round 9: prints nothing: INST-BG-500-C02 //  |
| INST-ENCRYPT-A01:PROG | A01 | 149504 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: INST-ENCRYPT-A01 / WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK //  |
| INSTALL-DS-D:PROG | D | 135168 | root copy of 2026-12-09 (archived); floppy: ND archive Frode/210691D03-NO/210691D03-XX-01S.img | SYSTEM | - | round 9: RED, stop: [STOP] (line SET-LOCAL-MODE) is not built here / [STOP] at P=001223: A=000603 D=000045 T=000000 X=001214 B=000766 L=001351 //  |
| INSTALL-FH-C01:PROG | C01 | 157562 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10516c01-1d.img | SYSTEM | - | round 9: RED, stop: [STOP] (line TERM-STAT,,,,) is not built here / [STOP] at P=064675: A=000123 D=000001 T=000000 X=064666 B=000306 L=065005 //  |
| INSTALL-GAMES-NO:PROG | - | 16384 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_nd-10624a.img | SYSTEM | - | round 9: RED, stop: [STOP] (line RELEASE-DIRECTORY ND-10624A) is not built here / [STOP] at P=013112: A=000126 D=000001 T=000000 X=000033 B=000310 L=013035 //  |
| INSTALL-TLX-B01:PROG | B01 | 189086 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10732b01-en-01d.img | SYSTEM | - | round 9: prints nothing: INSTALL-TLX-B01 //  |
| INSTALL-UNIQ:PROG | - | 156710 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] (line DELETE-USER-FILES !22D,N) is not built here / [STOP] at P=071324: A=000125 D=000001 T=000000 X=071315 B=000310 L=071434 //  |
| INSTRUCTION-B:BPUN | B | 46566 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: LOAD-BINARY INSTRUCTION-B / LOAD-BINARY: not done: a :BPUN that ends inside its block (LODX's END OF FILE, not measured) //  |
| INTER-T-2233A:BPUN | A | 4496 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY INTER-T-2233A / ERROR 24 AT   2002; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| INVADERS:PROG | - | 109056 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: INVADERS / ;@ @ @ @ @ @ @ //  |
| J:PROG | - | 12288 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: J / 0.000000E+00 //  |
| JEC-B00:PROG | B00 | 88064 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - | round 9: starts: == Jec ==   The value of SSI code is       :     0       0B / == Jec ================================================================== //  |
| K2:PROG | - | 45568 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: K2 / WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK //  |
| LIMERICKS:PROG | - | 21504 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: In the sexual game / So he might just as well have stayed home. //  |
| LINKAGE-LOAD-H02:DOM | H02 | 2316049 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: Nll entered:               13. December   1996 Time: 23:28 / Nll: // HELP / Command: |
| LIST-ALL-FILES:PROG | - | 14932 | root copy of 2026-12-09 (archived); also on disc 5 (CUT SHORT: 14932 bytes, ND image archive HDD/1325.img has 16384) | SYSTEM | - | LEFT OUT: cut short |
| LOOK-AT-IDB:PROG | - | 62976 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: C5 / Enter machine name: // Unknown name, try again / Enter machine name: |
| LP-TEST-1878D:BPUN | D | 19238 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-disk-00507.img | SYSTEM | - | round 9: starts: Issued: 1 November 1983 / Printer file name: // Printer file name: / > |
| MAIN-GRAFS:BPUN | - | 57718 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY MAIN-GRAFS / ERROR 24 AT      4; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| MAIN-SEGMENT-D:BPUN | D | 130028 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ERROR 00 AT    110; ILLEGAL MONITOR CALL / 212 //  |
| MAKE-DUNGEON:PROG | - | 133120 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: MAKE-DUNGEON / Klarte ikke } }pne TEKST-FIL:DUN //  |
| MAKEDRL-F02:PROG | F02 | 40960 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f0b_210166f02-xx-04s.img | SYSTEM | - | round 9: prints nothing: MAKEDRL-F02 //  |
| MATCH-IDB:PROG | - | 33792 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: C4 / Enter machine name: // Unknown name, try again / Enter machine name: |
| MELD-CONF-BITMSK:PROG | - | 55295 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: IN LINE 53 RETURN ADDRESS 24B UNIT 10 DEVICE 12B / *** JOB ABORTED *** //  |
| MELD-LINKER:PROG | - | 235008 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: NO SUCH FILE NAME / Check the       "PICASSO PICTURE-LINKER AND                        DATABASE MANAGER"for further info. //  |
| MEMORY-C:BPUN | C | 35872 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-disk-00507.img | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // NO SUCH COMMAND / > |
| MEMTOF-2326A:BPUN | A | 2612 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: LOAD-BINARY MEMTOF-2326A / LOAD-BINARY: not done: a :BPUN that ends inside its block (LODX's END OF FILE, not measured) //  |
| MEMTOF:BPUN | - | 2612 | root copy of 2026-12-09 (archived); floppy: ND archive Frode/ND-10022T/ND-10022T.img | SYSTEM | - | round 9: RED: LOAD-BINARY MEMTOF / ERROR 24 AT   2001; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| MERO:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ***************************** / COMMAND: // COMMAND: / USER BREAK AT   60613B |
| MINI-LOAD-H00:BPUN | H00 | 1492 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY MINI-LOAD-H00 / ERROR 24 AT 176553; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| MON321:PROG | - | 642 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: [STOP] terminal with a user logged in: not measured / [STOP] at P=000002: A=000007 D=000045 T=000045 X=000100 B=000411 L=001655 //  |
| MOVER-1863C:BPUN | C | 3572 | root copy of 2026-12-09 (archived); floppy: ND archive moved/T1.IMG | SYSTEM | - | round 9: starts: MAXIMAL MEMORY ADDRESS: 177777 / DO YOU KNOW THIS PROGRAM (Y OR N) ? // DO YOU KNOW THIS PROGRAM (Y OR N) ? / USER BREAK AT    2441B |
| MTXT:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ***************************** / COMMAND: // COMMAND: / USER BREAK AT   57352B |
| MULTI-1820P:BPUN | P | 22908 | root copy of 2026-12-09 (archived); floppy: ND archive moved/T1.IMG | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // NO SUCH COMMAND / > |
| MULTI-FUNCTION:PROG | - | 36864 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: --- Program aborted!!! --- / --- Please contact your local ND-service office for support --- //  |
| NCALC-S1-SW-D03:PROG | D03 | 405504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NCALC-S2-SW-D03:PROG | D03 | 407552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ND500-MONITOR:BPUN | - | 98197 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY ND500-MONITOR / ERROR 24 AT  40003; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| NEW-SYSTEM:PROG | - | 36864 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK5.img | SYSTEM | - | round 9: RED, stop: [STOP] is not built here / [STOP] at P=027761: A=010601 D=000012 T=000000 X=027760 B=000242 L=027734 //  |
| NEW-USER-F05:PROG | F05 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 9: starts: N E W - U S E R          (ND/CK-880114F05 (Prel. F06)) / New-User : // HELP / COMMAND : |
| NEW:PROG | - | 4608 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: NEW / You are now entered as user SYSTEM //  |
| NFS-FSTAD-A00:PROG | A00 | 274432 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: NFS-FSTAD-A00 // USER BREAK AT   34773B |
| NFS-PLACE-FS-A00:PROG | A00 | 49152 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] MON 60B from an ND-100 program is not built / [STOP] at P=052211: A=000417 D=000024 T=000151 X=000434 B=000612 L=004000 //  |
| NFS-PLACE-PC-A00:PROG | A00 | 53248 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] MON 60B from an ND-100 program is not built / [STOP] at P=056211: A=004417 D=000024 T=004151 X=004434 B=004612 L=010000 //  |
| NFS-PLACE-PM-A00:PROG | A00 | 53248 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] MON 60B from an ND-100 program is not built / [STOP] at P=056211: A=000417 D=000024 T=000151 X=000434 B=000612 L=004000 //  |
| NMN-INSTALL:PROG | - | 45056 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: NMN-INSTALL / Klarte ikke } }pne DINDX:DAT //  |
| NORA-FRANZ-LINK:PROG | - | 262144 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: Total data size     : / Number of tags      : //  |
| NORA-LINKER:PROG | - | 245760 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: NO SUCH FILE NAME / Check the       "PICASSO PICTURE-LINKER AND                        DATABASE MANAGER"for further info. //  |
| ONE-CHECK-1192A:BPUN | A | 4524 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY ONE-CHECK-1192A / ERROR 24 AT   1701; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| OR-ADUTILITY-C00:PROG | C00 | 145408 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: prints nothing: OR-ADUTILITY-C00 //  |
| OR-COMMAND-C00:PROG | C00 | 139264 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: prints nothing: OR-COMMAND-C00 // USER BREAK AT      22B |
| OR-DISPLAY-C00:PROG | C00 | 143360 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: prints nothing: OR-DISPLAY-C00 //  |
| OR-EDITOR-C00:PROG | C00 | 135168 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: prints nothing: OR-EDITOR-C00 //  |
| OR-INVEDIT-C00:PROG | C00 | 139264 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210733c00-xx-1d.img | SYSTEM | - | round 9: prints nothing: OR-INVEDIT-C00 // USER BREAK AT      17B |
| OR-JULIE-C00:PROG | C00 | 143360 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: prints nothing: OR-JULIE-C00 //  |
| OR-MAIN-C00:PROG | C00 | 184320 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210733c00-xx-1d.img | SYSTEM | - | round 9: starts: OR-MAIN-C00 / NO ROUTINEERROR HANDLER, ERRETURN=000056B //  |
| OR-MAIN-EN-C00:PROG | C00 | 215040 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-en-1d.img | SYSTEM | - | round 9: prints nothing: OR-MAIN-EN-C00 //  |
| OR-UTILITY-C00:PROG | C00 | 135168 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210636c00-xx-2d.img | SYSTEM | - | round 9: prints nothing: OR-UTILITY-C00 //  |
| P-BACKUP-25I:PROG | - | 245248 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: P-BACKUP-25I / NO SUCH FILE NAME //  |
| P-BACKUP-SERV-I:PROG | I | 114688 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: *I* 1996-12-13 23:31:34 DMA-SERVER / (050103) Stopping, Prerelease : 08C JUNE 9, 1987 //  |
| PAGING-B:BPUN | B | 25740 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // NO SUCH COMMAND / > |
| PARAL-BYTE-1942C:BPUN | C | 6226 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY PARAL-BYTE-1942C / ERROR 24 AT     13; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| PASCAN-2226A:BPUN | A | 11940 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-10115J.img | SYSTEM | - | round 9: RED: LOAD-BINARY PASCAN-2226A / ERROR 24 AT     22; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| PC-LINK:PROG | - | 24576 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: 0  Exit PC-LINK / Enter option number: // 0  Exit PC-LINK / Enter option number: L                    Bad choice, press 1, 2, 3, 4, 5 or 0 :P                    Bad choic |
| PFAIL-12-1940B:BPUN | B | 2316 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY PFAIL-12-1940B / ERROR 24 AT      4; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| PFAIL-1355G:BPUN | G | 3108 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY PFAIL-1355G / ERROR 24 AT   2131; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| PG-BATCH-1-K66:PROG | K66 | 399360 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-no-02d.img | SYSTEM | - | round 9: starts: PG-BATCH-1-K66 / NO SUCH SEGMENT NAME //  |
| PG-BATCH-2-K66:PROG | K66 | 413696 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-no-02d.img | SYSTEM | - | round 9: prints nothing: PG-BATCH-2-K66 //  |
| PG-BATCH-3-K66:PROG | K66 | 403456 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-no-02d.img | SYSTEM | - | round 9: prints nothing: PG-BATCH-3-K66 // USER BREAK AT      45B |
| PG-EDITOR-K66:PROG | K66 | 421888 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-xx-01d.img | SYSTEM | - | round 9: prints nothing: PG-EDITOR-K66 // USER BREAK AT     315B |
| PG-JULIE-K66:PROG | K66 | 415744 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-xx-01d.img | SYSTEM | - | round 9: prints nothing: PG-JULIE-K66 //  |
| PG-MAIN-NO-K66:PROG | K66 | 403456 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-no-02d.img | SYSTEM | - | round 9: starts: PG-MAIN-NO-K66 / NO SUCH SEGMENT NAME //  |
| PG-PAGINATE-K66:PROG | K66 | 413696 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-xx-01d.img | SYSTEM | - | round 9: prints nothing: PG-PAGINATE-K66 // USER BREAK AT      22B |
| PG-UTILITY-K66:PROG | K66 | 405504 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-xx-01d.img | SYSTEM | - | round 9: prints nothing: PG-UTILITY-K66 //  |
| PICASSO-COMPILER:PROG | - | 206336 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ** PICASSO picture compiler V.2 ** / => // COMMAND: / USER BREAK AT  125534B |
| PICASSO-LINKER:PROG | - | 207360 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: _________________________________________________________________ / => // COMMAND: / USER BREAK AT   26151B |
| PICDISP-01:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141350: A=105641 D=000073 T=000002 X=014202 B=110034 L=014205 //  |
| PICDISP-02:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141313: A=105641 D=000073 T=000002 X=014145 B=110016 L=014150 //  |
| PICDISP-03:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141313: A=105641 D=000073 T=000002 X=014145 B=110016 L=014150 //  |
| PICDISP-04:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: prints nothing: PICDISP-04 //  |
| PICDISP-05:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141313: A=105641 D=000073 T=000002 X=014145 B=110016 L=014150 //  |
| PICDISP-06:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141313: A=105641 D=000073 T=000002 X=014145 B=110016 L=014150 //  |
| PICDISP-07:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141350: A=105641 D=000073 T=000002 X=014202 B=110034 L=014205 //  |
| PICDISP-08:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141313: A=105641 D=000073 T=000002 X=014145 B=110016 L=014150 //  |
| PICDISP-09:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141311: A=105641 D=000073 T=000002 X=014143 B=110016 L=014146 //  |
| PICDISP-11:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141313: A=105641 D=000073 T=000002 X=014145 B=110016 L=014150 //  |
| PICDISP-12:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=141311: A=105641 D=000073 T=000002 X=014143 B=110016 L=014146 //  |
| PICDISP-22:PROG | - | 258048 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: stops on a file: [STOP] unit type 0 or above 4 is not measured / [STOP] at P=134123: A=106151 D=000073 T=000002 X=014444 B=110524 L=014447 //  |
| PREP2B:PROG | - | 43008 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: Output file size will be 129 pages ~ 250 kbytes / Enter input file name: // Enter output file name: / USER BREAK AT   15746B |
| PROCES-PAN-1865A:BPUN | A | 4740 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY PROCES-PAN-1865A / ERROR 24 AT   1216; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| REGISTER-PG-K01:PROG | K01 | 294912 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_210260k02-xx-01d.img | SYSTEM | - | round 9: starts: REGISTER-PG-K01 / Missing text 2177D in NORTX-SEM //  |
| RGCHK-1543D:BPUN | D | 1842 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY RGCHK-1543D / ERROR 24 AT   1126; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| RONNY:BPUN | - | 88064 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: LOAD-BINARY RONNY / LOAD-BINARY: not done: a :BPUN that ends inside its block (LODX's END OF FILE, not measured) //  |
| RTC-12-1902B:BPUN | B | 2342 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY RTC-12-1902B / ERROR 24 AT   1434; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| RTC:BPUN | - | 2342 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: LOAD-BINARY RTC / END OF FILE //  |
| S1172-2235C:BPUN | C | 23378 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY S1172-2235C / ERROR 24 AT   4162; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| S3CFG-COPY:PROG | - | 202752 | root copy of 2026-12-09 (archived); also on disc 2 | SYSTEM | - | round 9: starts: S3CFG-COPY / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1H[6;11H          [1;1H[1;1HNgN'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N'N' SINTRAN III configuration N'N' |
| SCREEN-COPY-K:BPUN | K | 33185 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f0b_nd-10013k-part3.img | SYSTEM | - | round 9: starts: ************************************************* / SOURCE      FILE   : // HELP                                                                               SOURCE      |
| SERVER-ADM:PROG | - | 81920 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: [STOP] flag was not measured / [STOP] at P=000423: A=000327 D=000045 T=000200 X=000002 B=000200 L=000402 //  |
| SERVICE-PICDISP:PROG | - | 136192 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: C4 / Enter machine name: // Unknown name, try again / Enter machine name: |
| SIMPLE-MAIN:PROG | - | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: SIMPLE-MAIN / This is the main programNO SUCH SEGMENT NAME //  |
| SMALL-RAND-2448A:BPUN | A | 16842 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // NO SUCH COMMAND / > |
| SNPCAL:PROG | - | 61439 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: SNPCAL / WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK //  |
| SORT-MERGE:PROG | - | 31952 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ---  NORD-100 SORT/MERGE SYSTEM (203079) D-VERSION --- / * // MERGE              <NO.OF FILES> <INPUT-FILE>.... <OUTPUT-FILE> / * |
| SPILL-48:PROG | - | 79360 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_nd-10624a.img | SYSTEM | - | round 9: stops on a file: NO SUCH FILE NAME / ***JOB ABORTED*** //  |
| SSY-MAIN-A05:PROG | A05 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: SSY-MAIN-A05 / Q[30;7;80l[62;62hPL10\PL20\PL30\PL40\[78l[1;1H[2J[1;1H[6;1H[7m                                                                                [0m //  |
| SSY-PSHA-A05:PROG | A05 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: SSY-PSHA-A05 //  |
| SSY-SECO-A05:PROG | A05 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: SSY-SECO-A05 //  |
| SSY-SERVER-A05:PROG | A05 | 239616 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] MON 232B from an ND-100 program is not built / [STOP] at P=132520: A=134076 D=000024 T=000337 X=134052 B=134311 L=153232 //  |
| STAR-TREK:PROG | - | 131584 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: prints nothing: STAR-TREK //  |
| STC-RUNNER-2410B:BPUN | B | 24794 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY STC-RUNNER-2410B / ERROR 24 AT  27271; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| STC-TEST-2411E:BPUN | E | 30356 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY STC-TEST-2411E / ERROR 24 AT  34626; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| STIN-CONFIG:PROG | - | 38400 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 9: starts: IN LINE 177 RETURN ADDRESS 26261B UNIT 30 DEVICE 36B / *** JOB ABORTED *** //  |
| STOP-OSEBERG:PROG | - | 82038 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: COSMOS CONNECT-TO PROGRAM  VERSION - D , JUNE 03, 1986 / SPECIFY DESIRED SCRIPT PLEASE: // COMPACT-4 / SPECIFY DESIRED SCRIPT PLEASE: |
| SUPER-RAND-2222C:BPUN | C | 12210 | root copy of 2026-12-09 (archived); floppy: ND archive moved/T1.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY SUPER-RAND-2222C / ERROR 24 AT   3034; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| SYNC-MODEM-A:BPUN | A | 22618 | root copy of 2026-12-09 (archived); floppy: ND archive S/ND-disk-00507.img | SYSTEM | - | round 9: starts: Issued date : 11.nov. 1983 / Give modem device number    (Oct.): // Give modem device number    (Oct.): / > |
| SYSTEM-CONFIG:PROG | - | 40448 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 9: RED, stop: [STOP] MON 60B from an ND-100 program is not built / [STOP] at P=036727: A=034553 D=000006 T=000003 X=034553 B=036053 L=027306 //  |
| T-32B-FLOA-1860B:BPUN | B | 3892 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY T-32B-FLOA-1860B / ERROR 24 AT     23; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TANB-MAG-1559H:BPUN | H | 8484 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED: LOAD-BINARY TANB-MAG-1559H / ERROR 24 AT   6426; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TCCOM:PROG | - | 311296 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: RED, stop: [STOP] 000004B) is not built / [STOP] at P=075606: A=006431 D=000000 T=000044 X=000004 B=006577 L=072013 //  |
| TCODR-1299A:BPUN | A | 4906 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY TCODR-1299A / ERROR 24 AT     22; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TECOD-1451E:BPUN | E | 7198 | root copy of 2026-12-09 (archived); floppy: ND archive moved/test-rw-testimage.img | SYSTEM | - | round 9: RED: LOAD-BINARY TECOD-1451E / ERROR 24 AT    574; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TELEFIX-A-RECE-C:PROG | C | 8192 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - | round 9: prints nothing: TELEFIX-A-RECE-C //  |
| TELEFIX-A-TRAN-C:PROG | C | 8192 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - | round 9: prints nothing: TELEFIX-A-TRAN-C //  |
| TELEX-EN-LOC-B01:PROG | B01 | 206848 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10732b01-en-01d.img | SYSTEM | - | round 9: starts: *Cannot read file: (SYSTEM)TLX:INIT (not initialized)?                * / ----------------------------------------------------------------------- //  |
| TERMBUF-1751A:BPUN | A | 3221 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY TERMBUF-1751A / ERROR 24 AT   2315; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TERMINAL-ASYNC-C:BPUN | C | 29756 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // > / USER BREAK |
| TERRANOVA-48-NO:PROG | - | 23552 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_nd-10624a.img | SYSTEM | - | round 9: starts: TT   EEEEEE RR  RR RR  RR AA  AA  __ __ __  NN  NN  OOOO    VV   AA   AA / Kan du reglene...?  (J/N) // Skriv navnet ditt, avslutt med } trykke <CR>...ElpSer f/lgende teg |
| TEST-REAL:DOM | - | 6305716 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: TEST-REAL.DOM: "(SYSTEM)FORTRAN-LIB-K02:SEG" / FREE SEGMENT NOT FOUND //  |
| TESTMONO-1534A:BPUN | A | 15492 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY TESTMONO-1534A / ERROR 24 AT  16410; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TET2200-A:BPUN | A | 26330 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: THE COMMAND HELP GIVES YOU A LIST OF THE COMMANDS / > // > / USER BREAK AT   30352B |
| THREE-CH-1528D:BPUN | D | 1176 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY THREE-CH-1528D / ERROR 24 AT     21; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TLINE-1541B:BPUN | B | 2400 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY TLINE-1541B / ERROR 24 AT   1245; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TLX-RP0-B00:PROG | B00 | 399360 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10732b01-en-01d.img | SYSTEM | - | round 9: starts: NOTIS-RP Report Production  --  ND-100 version B02 -- 1985-06-20 / NO SUCH SEGMENT NAME //  |
| TLX-RP1-B00:PROG | B00 | 397312 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10732b01-en-01d.img | SYSTEM | - | round 9: prints nothing: TLX-RP1-B00 //  |
| TLX-SERVICE-B01:PROG | B01 | 192512 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_10732b01-en-01d.img | SYSTEM | - | round 9: starts: INPUT SYSTEM PARAMETERS. / TELEX LINE DEVICE NUMBER (oct.) : // -- ILLEGAL CHARACTER IN PARAMETER. / TELEX LINE DEVICE NUMBER (oct.) : |
| TNCT-2039B:BPUN | B | 16552 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: DATE ISSUED:  1 FEBRUARY 1983 / SPECIFY FILE-NAME FOR NCT: // NO SUCH FILE NAME / SPECIFY FILE-NAME FOR NCT: |
| TPE-MON-100-B00:PROG | B00 | 56320 | root copy of 2026-12-09 (archived); also on disc 2,4; floppy: ND archive S/Test-microprogram/211124B00-XX-01D.img | SYSTEM | - | round 9: RED, stop: [STOP] OutBufferSpace (67B) from an ND-100 program for device 45B is not built / [STOP] at P=057150: A=000045 D=000045 T=000045 X=007402 B=007514 L=030142 //  |
| TRAP2:DOM | - | 12288 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: starts: ADD4 -2147483648 / ADD2       -32768 //  |
| TREAL-1399B:BPUN | B | 1884 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY TREAL-1399B / ERROR 24 AT   1136; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TREPU-1269C:BPUN | C | 2598 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY TREPU-1269C / ERROR 24 AT   1330; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TRGEN:PROG | - | 174592 | root copy of 2026-12-09 (archived); also on disc 5,5 (CUT SHORT: 174592 bytes, ND image archive HDD/1325.img has 196608) | SYSTEM | - | LEFT OUT: cut short |
| TRON-48-NO:PROG | - | 23040 | root copy of 2026-12-09 (archived); floppy: ND archive tingo/8_nd_f17b_nd-10624a.img | SYSTEM | - | round 9: stops on a file: din prioritet, diskplass og access. / Hva /nsker du ? ( Svar H for hjelp eller S for spill ) // Failed to open PASCAL-ERR / NO SUCH FILE NAME |
| TRUE-TRMH-OE-A00:PROG | A00 | 8192 | root copy of 2026-12-09 (archived); also on disc 4 (CUT SHORT: 8192 bytes, ND image archive 110.2/HD00_imaged.img has 135168) | SYSTEM | - | LEFT OUT: cut short |
| TSTAD-1870B:BPUN | B | 5748 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY TSTAD-1870B / ERROR 24 AT   1474; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TTEST-1206A:BPUN | A | 3038 | root copy of 2026-12-09 (archived); floppy: ND archive BPUN/ND-disk-00501.img | SYSTEM | - | round 9: RED: LOAD-BINARY TTEST-1206A / ERROR 24 AT   2143; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| TWO-CHECK-1190A:BPUN | A | 1576 | root copy of 2026-12-09 (archived); floppy: ND archive moved/DISK77.IMG | SYSTEM | - | round 9: RED: LOAD-BINARY TWO-CHECK-1190A / ERROR 24 AT    512; PRIVILEGED INSTRUCTION // ; round 10: same as lane 2 (the same stop on lane 2, run as SYSTEM) |
| UE-FUNC-C03:PROG | C03 | 264192 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 9: stops on a file: NO FILE OPEN WITH THIS NUMBER / [2m[2m[11;1H[2K[11;1H[12;1H[12;1H  Ett fel har uppst}tt i modulen UE-funktion:[12;46H[0K[12;46H[13;1H[2K[13;1H[14;1H[2K[14;1H[15;1H[15;1H  |
| UE-FUNC-NO-B01:PROG | B01 | 169936 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing: (no text after the command; HELP echoed) |
| UE-INST-C07:PROG | C07 | 157656 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by 0B, 65B nor a user break: not measured |
| UE-INSTALL-C:PROG | C | 303893 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by 0B, 65B nor a user break: not measured |
| UE-LOGIN-C03:PROG | C03 | 167936 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by 0B, 65B nor a user break: not measured |
| UE-LOGIN-NO-B00:PROG | B00 | 155648 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] CallCommand (70B) from an ND-100 program: '' (an empty name or a name / [STOP] this long) was not measured / [STOP] at P=020645: A=013605 D=000001 T=000000 X=000007 B=013767 L=020570 |
| UE-MCONV-NO-B00:PROG | B00 | 172032 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: starts: HELP |
| UE-MEMAIN-C03:PROG | C03 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop:  / [STOP] UEAdministrator (321B) function 7 after a program that ended neither by / [STOP] 0B, 65B nor a user break: not measured / [STOP] at P=135340: A=000007 D=000046 T=000000 X=116415 B |
| UE-MEMAIN-NO-B01:PROG | B01 | 248776 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing:  |
| UE-MEUTIL-C03:PROG | C03 | 411648 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing:  |
| UE-MEUTIL-NO-B01:PROG | B01 | 141312 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing:  |
| UE-PMAN-EXT-C03:PROG | C03 | 407552 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing:  |
| UE-PMAN-MAIN-C03:PROG | C03 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: starts:  / g(full-screen form drawn) |
| UE-PMAN-NO-B00:PROG | B00 | 208896 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] ErrorMessage (65B) for error number 10066B: not measured on SINTRAN III / [STOP] at P=133004: A=010066 D=000001 T=001747 X=036466 B=074752 L=036422 |
| UE-PSERVER-C03:PROG | C03 | 196608 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: 1996-12-14 00:12:15  UE P.SERVER: Error in: / Cannot open the error message file: UE-ERMSG-EN-D:ERR / Error status:  56  (octal) / [STOP] StopRTProgram (105B) from a program that is not an  |
| UE-RENAME-A01:PROG | A01 | 38912 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing:  |
| UE-RUN-C03:PROG | C03 | 264192 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by / [STOP] 0B, 65B nor a user break: not measured / [STOP] at P=162465: A=000007 D=000014 T=000000 X=131360 B=13 |
| UE-RUN-NO-B02:PROG | B02 | 228464 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by / [STOP] 0B, 65B nor a user break: not measured / [STOP] at P=115757: A=000007 D=000014 T=000000 X=115174 B=11 |
| UEER-RENAME-D00:PROG | D00 | 40960 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 10: prints nothing:  |
| UTBILDNING:PROG | - | 97356 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by / [STOP] 0B, 65B nor a user break: not measured / [STOP] at P=131427: A=000007 D=000027 T=000000 X=004153 B=00 |
| UUU:BPUN | - | 1825 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 10: starts: DESTINATION FILE: |
| VALLEY:PROG | - | 98816 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: starts:            Do you wish to enter an old character?H |
| VERSATEST-2297A:BPUN | A | 15650 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: starts: VERSATEC PRINTER/PLOTTER TESTPROGRAM / HAR-2297A    JAN. 4, 1979 / WHAT IS THE FILENAME OF THE VERSATEC? :HELP |
| VERSATEST-C:BPUN | C | 15832 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: starts: VERSATEC PRINTER/PLOTTER TESTPROGRAM / HAR-2297C / ISSUED : 1 FEBRUARY  1983 / WHAT IS THE FILENAME OF THE VERSATEC? :HELP |
| VISI-SERVER-A05:PROG | A05 | 358400 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] 200B XMSGFunction: XROUT: XSCRS *VISSERVER without parameter 2 and / [STOP] parameter 3 = 1: not measured / [STOP] at P=110521: A=000000 D=000000 T=002014 X=000002 B=110277 L=111035 |
| WERRA-TEXT-PROC:PROG | - | 60928 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | round 10: prints nothing:  |
| X-TEST:PROG | - | 56832 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | round 10: starts:  / Give no. of b.t.u. delay between XMSG-calls:HELP |
| XCOM-L02:PROG | L02 | 182272 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: RED, stop: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by / [STOP] 0B, 65B nor a user break: not measured / [STOP] at P=040774: A=000007 D=000013 T=000000 X=003542 B=00 |
| YATZY:PROG | - | 55296 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: starts: HELP |
| Z:PROG | - | 12288 | root copy of 2026-12-09 (archived) | SYSTEM | - | round 10: prints nothing:  |
| NDP-COMPILER-E:PROG | E | 67584 | root copy of 2026-12-09 (archived); also on disc 4 | USER-ENVIRONMENT | - | round 10: starts: NDP Table Compiler - Version 5.3 AUGUST 1, 1986 / NDP:HELP |
| UE-MENU-C00:PROG | C00 | 738 | root copy of 2026-12-09 (archived); also on disc 4 | USER-ENVIRONMENT | - | round 10: RED, stop: [STOP] CallCommand (70B) from an ND-100 program: 'UE-RUN' may name a program the / [STOP] frontend cannot start (a shortened name?) / [STOP] at P=000034: A=000100 D=000046 T=000000 X=000110 |
| UE-ST-LAMU-C01:PROG | C01 | 137216 | root copy of 2026-12-09 (archived); also on disc 4 | USER-ENVIRONMENT | - | round 10: starts: ERROR 00 AT     15; ILLEGAL MONITOR CALL / 342 |
| ERFAR-S:PROG | S | 97408 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: RED, stop: [STOP] GetUserEntry (44B): the entry of UTILITY cannot be given: USERS.JSON: / [STOP] ndfs.enter_count of user UTILITY is not there / [STOP] at P=135303: A=004070 D=000037 T=000000 X=005537 |
| KBS-PAD-GATE-A00:PROG | A00 | 106052 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: starts: COSMOS BYGG-PAD Program Version B02Prel June 27, 1990 / Special issue to test FUNCTION-KEY Filter. / X29-PAD:HELP |
| OEB-FIRE1-A00:PROG | A00 | 397312 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: starts: NO SUCH SEGMENT NAME |
| OEB-FIRE2-EN-A00:PROG | A00 | 401408 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: prints nothing:  |
| OWS-MAIN-B00:PROG | B00 | 399360 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: prints nothing:  |
| OWS-UTIL-B00:PROG | B00 | 397312 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: prints nothing:  |
| PC-FT-B00:PROG | B00 | 264192 | root copy of 2026-12-09 (archived); also on disc 6,4 | UTILITY | - | round 10: RED, stop: [STOP] 200B XMSGFunction: XFCLS of port 000000B: the answer is not measured / [STOP] at P=062476: A=000000 D=000000 T=000013 X=001111 B=001275 L=022401 |
| REMOTE2-B02:PROG | B02 | 264192 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: starts: Vilken maskin ska du till ? HELP |
| SNA-3270-SW-C032:PROG | - | 249856 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: RED, stop:  / [STOP] TerminalLineInfo (332B) of a device other than 1 was not measured / [STOP] at P=167435: A=000001 D=001000 T=000046 X=167014 B=001366 L=153332 |
| TO-B06:PROG | B06 | 104008 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: RED, stop: [STOP] GetUserEntry (44B): the entry of UTILITY cannot be given: USERS.JSON: / [STOP] ndfs.enter_count of user UTILITY is not there / [STOP] at P=135303: A=004070 D=000037 T=000000 X=005537 |
| XBU0001R:PROG | - | 34816 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: RED, stop: [STOP] LAMUFunction (315B) from an ND-100 program, function 12B with 0B 1B 100B, / [STOP] is not built / [STOP] at P=027526: A=004052 D=000003 T=000004 X=004056 B=004244 L=013642 |
| XCL001FD:PROG | - | 276480 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: starts: 1996-12-14 00:32:29  424B / ERROR CODE OUTSIDE RANGE / 1757B |
| XDA0002:BPUN | - | 82053 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: stops on a file: END OF FILE |
| XIN0001U-A00:PROG | A00 | 305152 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: RED, stop:  / [STOP] OpenFileInfo (257B) from an ND-100 program with a type, a user or quotes / [STOP] in the name was not measured / [STOP] at P=077351: A=117776 D=000046 T=000112 X=120000 B=120136 L |
| ZSB0001:PROG | - | 43008 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: stops on a file: END OF FILE / USER BREAK AT    3616B |
| ZST0001B:PROG | - | 40960 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: starts: HELP |
| ZX-ALL:PROG | - | 264192 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - | round 10: starts: HELP |

## Where each program goes (round 3, 2026-12-13)

Owner orders 2026-12-13: every program to the user real discs keep it under, from evidence, with segment and reentrant facts. Read by Claude for the owner from the round-2 index of every file on all 415 images in the ND image archive (name, user, image), with each image's SINTRAN version read from its own segment table by `ndtool --segments` (L 23, M 10, K 20, version not readable 9, no segment table 353: floppies, data and backup discs), and every :MODE and :BATC file on every image (taken out with `ndtool -x -p`) searched for the lines that install each program (DUMP-PROGRAM-REENTRANT, DUMP-REENTRANT, LOAD-REENTRANT-SEGMENT, RT-LOADER). Documents: every NDInsight Markdown file under Installation/ that names the file.

Rule, in this order: (1) TPE-* to TPE-USER (owner 2026-12-13); (2) NOTIS programs wait for the owner (below); (3) the user on the SINTRAN L system discs (images counted; several users = the most images, the rest under Disagreements); (4) a user an NDInsight product document writes before the name, `(USER)NAME`; (5) the user on M, then K system discs; (5b) the user another version of the same program has on a system disc (the versions round 2 grouped, table "Moved to ARCHIVE"); (6) a user on an image with no segment table, never FLOPPY-USER (a distribution floppy's user is where the files were copied from, not where they are installed); (7) else "user not known": the program stays in ARCHIVE. No default to SYSTEM: SYSTEM only where a disc keeps it in SYSTEM.

Product guides were not read one by one for a user: only `(USER)NAME` written in a guide is used. A program row without a guide user means none of the documents that name it writes it that way.

### Users

System Supervisor ND-30.003.7, table 5 "Standard SINTRAN user areas", manual page 149 (NDInsight: Operations/SINTRAN/ND-30.003.007 EN SINTRAN III System Supervisor.md). Users not in table 5 are the users real discs hold the files under (some of those discs were customers' machines, so some users are personal ones).

| User | Programs | What the manual says (ND-30.003.7 page 149) |
|---|---|---|
| user not known | 125 | no evidence: kept in ARCHIVE |
| SYSTEM | 91 | "SINTRAN and other important system files" |
| NOTIS (waits for owner) | 81 | "Some large software applications developed by ND must be placed on dedicated users. Examples: USER-ENVIRONMENT, NOTIS"; which release and language: owner to choose |
| UTILITY | 41 | "Ordinary ND software applications and software closely integrated with SINTRAN" |
| BPUN-FILES | 22 | "ND software applications of type :BPUN" |
| USER-ENVIRONMENT | 19 | "Some large software applications developed by ND must be placed on dedicated users. Examples: USER-ENVIRONMENT, NOTIS" |
| ND-OPERATIONS | 18 | not in table 5: a user the discs keep it under |
| NO-GA | 17 | not in table 5: a user the discs keep it under |
| OTS-CRS-SOURC-1 | 16 | not in table 5: a user the discs keep it under |
| TCP-IP | 15 | not in table 5: a user the discs keep it under |
| GAMES | 14 | not in table 5: a user the discs keep it under |
| DIALOG-SYS | 11 | not in table 5: a user the discs keep it under |
| EMULATOR | 11 | not in table 5: a user the discs keep it under |
| OTS-PICASSO | 10 | not in table 5: a user the discs keep it under |
| FLOPPY-USER | 8 | "Copying files to/from floppy diskettes" |
| RELEASE-NTX | 8 | not in table 5: a user the discs keep it under |
| X25-NETWORK | 8 | not in table 5: a user the discs keep it under |
| GRAFS-USER | 7 | not in table 5: a user the discs keep it under |
| CVS | 6 | not in table 5: a user the discs keep it under |
| COSMOS-BASIC | 5 | not in table 5: a user the discs keep it under |
| NFS | 5 | not in table 5: a user the discs keep it under |
| RONNY | 4 | not in table 5: a user the discs keep it under |
| LASSE | 3 | not in table 5: a user the discs keep it under |
| NILS-M-NILSSEN | 3 | not in table 5: a user the discs keep it under |
| ADV-ENG | 2 | not in table 5: a user the discs keep it under |
| BPUN | 2 | not in table 5: a user the discs keep it under |
| KERMIT | 2 | not in table 5: a user the discs keep it under |
| MAINTENANCE-NTX | 2 | not in table 5: a user the discs keep it under |
| RT | 2 | "Owner of RT-programs" |
| TPE-USER | 2 | not in table 5; owner 2026-12-13: every TPE test program goes under TPE-USER |
| VTM-COMPOUND | 2 | not in table 5: a user the discs keep it under |
| ADA-COMMON | 1 | not in table 5: a user the discs keep it under |
| BACKUP-MANAGER | 1 | not in table 5: a user the discs keep it under |
| BRF | 1 | not in table 5: a user the discs keep it under |
| CT3 | 1 | not in table 5: a user the discs keep it under |
| DDBTABLES | 1 | not in table 5: a user the discs keep it under |
| DOMAIN-USER | 1 | not in table 5: a user the discs keep it under |
| EXTRA-SYSTEM | 1 | not in table 5: a user the discs keep it under |
| IMAGES | 1 | not in table 5: a user the discs keep it under |
| MAG-TAPE | 1 | not in table 5: a user the discs keep it under |
| N500-USER-TEST | 1 | not in table 5: a user the discs keep it under |
| NT-NETADM | 1 | not in table 5: a user the discs keep it under |
| NT-START | 1 | not in table 5: a user the discs keep it under |
| PROBAS | 1 | not in table 5: a user the discs keep it under |
| SIBAS-TEST | 1 | not in table 5: a user the discs keep it under |

### Products

Product = the first NDInsight document under Installation/ that names the file. A document can name a file of another product (a list of what is on a disc, a toolchain note), so a row here is where to read, not proof of the product; GREP under the IBM page and ADVENTURE under FORTRAN-100 are such cases (a Software/ND-* folder README first, then Installation-Description, Communication, OS). "no document found" = no Markdown file under Installation/ (Software, Installation-Description, Communication, OS, Product-Info, Sales-Info) names it.

| # | Product | Document | Programs |
|---|---|---|---|
| P1 | AUTOMAKE-500: files, install and state | NDInsight: Installation/Software/ND-210887/TOOLCHAIN.md | 1: AUTOMAKE-500-C00 |
| P2 | CONVERT-DOMAIN: files, install and state | NDInsight: Installation/Software/ND-211229/TOOLCHAIN.md | 1: CONVERT-DOM-A03 |
| P3 | COSMOS Basic - Extracted Distribution Files | NDInsight: Installation/Communication/COSMOS Basic/x/README.md | 2: COS-FAU-VSE1-E03, COS-FAU-VSE2-E03 |
| P4 | COSMOS Basic Module — Installation & Start Guide (rev E04, SINTRAN III/VSX) | NDInsight: Installation/Communication/COSMOS Basic/COSMOS-Basic-Install-Guide.md | 6: COS-CONN-TO-E02, COS-FILE-TRA-E02, COS-FS-ADMIN-E02, COS-FSART-E02, COS-SPOO-SER-E02, COS-XFTRA-E02 |
| P5 | COSMOS Basic — boot wiring (how it hooks into cold/warm start) | NDInsight: Installation/Communication/COSMOS Basic/COS-BOOT-WIRING.md | 3: COS-COSP-VSX-E02, COS-FA-SERV-E04, COS-FAU-VSX-E03 |
| P6 | COSMOS Ethernet II - Extracted Distribution Files | NDInsight: Installation/Communication/Ethernet/x/README.md | 3: ENCOS-MON-II-B01, ENCOS-SER-B0-B01, ENCOS-SER-B3-B01 |
| P7 | COSMOS TCP/IP for SINTRAN III | NDInsight: Installation/Communication/TCP/README.md | 8: TELNET-SERV-B05, FTP-CLIEN-D01, FTPRT-D02, PO-PWRFAIL-D02, RSH-CLIEN-D01, TCPIP-MONITOR, TCPP-D02, TELNET-CLIEN-D01 |
| P8 | COSMOS X.25 Option, version C00 - extract and installer | NDInsight: Installation/Communication/X.25/COSMOS-X25-OPTION-C00/README.md | 1: PERFORM-G00 |
| P9 | Copying files onto a SINTRAN III pack | NDInsight: Installation/Communication/TCP/COPYING-FILES-TO-SINTRAN.md | 5: TCP-SER-B0-D02, TCP-SER-B1-D02, TCP-SER-B2-D02, TCP-SER-B3-D02, FS |
| P10 | ENCOS-SER 68000 Firmware - Stripped Binaries | NDInsight: Installation/Communication/Ethernet/x/stripped/README.md | 1: ENCOSE0-DUMP |
| P11 | Extraction trust report | NDInsight: Installation/Communication/TCP/x/B05-gateway-and-telnet-server/TRUST.md | 1: FTP-CLIENT-B05 |
| P12 | Extraction trust report | NDInsight: Installation/Communication/TCP/x/D02-gateway-and-clients/TRUST.md | 1: TCCOM |
| P13 | FILE-COMPARE (ND-500, no ND article number known) | NDInsight: Installation/Software/ND-FILE-COMPARE/README.md | 1: FILE-COMPARE |
| P14 | FORTRAN-100: files, install and state | NDInsight: Installation/Software/ND-210191/TOOLCHAIN.md | 2: E-FORTRAN-100, ADVENTURE |
| P15 | GPM (macro processor): files, install and state | NDInsight: Installation/Software/ND-GPM/TOOLCHAIN.md | 2: GPM-2365B, GPM-2365B |
| P16 | How SINTRAN talked to IBM machines - what is proved, and what is not | NDInsight: Installation/Communication/IBM-Mainframe/HOW-SINTRAN-TALKED-TO-IBM.md | 1: SNA-3270-SW-C032 |
| P17 | IBM Mainframe Links (3270 terminal emulation, HASP, SNA job entry) | NDInsight: Installation/Communication/IBM-Mainframe/README.md | 1: GREP |
| P18 | ID Software Library Diskette | NDInsight: Installation/Installation-Description/ND-210373L-EN.md | 2: XMSG-FIDO-L03, XMSG-HDLC-TEST-L |
| P19 | LED: files, install and state | NDInsight: Installation/Software/ND-211160/TOOLCHAIN.md | 2: LED-NEW, LINKAGE-LOAD-H02 |
| P20 | LOC-XMSG - the on-card XMSG client library | NDInsight: Installation/Communication/Ethernet/RE/PIOCOS/LOC-XMSG-CLIENT.md | 1: MULTI-FUNCTION |
| P21 | MAC (ND-100 assembler): files, install and state | NDInsight: Installation/Software/ND-MAC/TOOLCHAIN.md | 2: FMAC-1920C, MAC-1628C |
| P22 | ND C (NC-A06 + CAT-500): files, install and state | NDInsight: Installation/Software/ND-211149/TOOLCHAIN.md | 2: CAT-CAT5-B06, NC-A06 |
| P23 | ND Norsk Data | NDInsight: Installation/Installation-Description/ND-895191-04-NO.md | 2: BEREGNING, CPU-TYPE |
| P24 | ND Norsk Data | NDInsight: Installation/Installation-Description/ND-895498-1A-EN.md | 1: K2 |
| P25 | ND-10013 — NSHS (NORD Screen Handling System) | NDInsight: Installation/Software/ND-10013/README.md | 2: BASIC, SCREEN-COPY-K |
| P26 | ND-10023K — FORTRAN (48-bit), version K | NDInsight: Installation/Software/ND-10023/ND-10023K/README.md | 2: FTN, FTN-2090I |
| P27 | ND-10076J — Pascal for ND-100, version J | NDInsight: Installation/Software/ND-10076/ND-10076J/README.md | 3: DITAP, J, Z |
| P28 | ND-10079 / ND-210079 - NOTIS-WP (word processor) with NOTIS-TF (text formatter), ND-100 | NDInsight: Installation/Software/ND-10079/README.md | 1: WP-INST-100-N08 |
| P29 | ND-10079M - NOTIS-WP for ND-100, version M (revisions M05, M07, M08) | NDInsight: Installation/Software/ND-10079/ND-10079M/README.md | 3: TF-LIB-COMPRESS, INST-WP-100-M04, NEW |
| P30 | ND-10130 — Xmessage for SINTRAN-III/VS | NDInsight: Installation/Software/ND-10130/README.md | 1: XMSG-COMMAND |
| P31 | ND-10176 — COBOL for ND-100/NORD-10 | NDInsight: Installation/Software/ND-10176/README.md | 1: DEBUGGER |
| P32 | ND-10176H00 — COBOL for ND-100, version H00 (latest complete set) | NDInsight: Installation/Software/ND-10176/ND-10176H00/README.md | 1: BRF-EDITOR |
| P33 | ND-10188 — FOCUS Level 1 Screen Handling System | NDInsight: Installation/Software/ND-10188/README.md | 1: PLANC-GEN-A00 |
| P34 | ND-10309A — PLANC for ND-100, version A | NDInsight: Installation/Software/ND-10309/ND-10309A/README.md | 1: PLANC-100-A |
| P35 | ND-10311A — Assembler for ND-500, version A | NDInsight: Installation/Software/ND-10311/ND-10311A/README.md | 2: ASSEMBLER-500, ASSEMBLER-500 |
| P36 | ND-10337B — Backup-System, version B | NDInsight: Installation/Software/ND-10337/ND-10337B/README.md | 1: BACKUP-SYSTEM-B |
| P37 | ND-10340 — SIBAS-II Data Base System for ND-500 | NDInsight: Installation/Software/ND-10340/README.md | 6: SIB2-LOOKLOG-D, SIB2-DBM-D, SIB2-DRL-D, SIB2-SCHEMAS-D, SIBAS-SERV-MH-D, SIBINTER-MH |
| P38 | ND-10516 — FILE-HANDLER | NDInsight: Installation/Software/ND-10516/README.md | 2: FILE-HANDLER-C00, INSTALL-FH-C01 |
| P39 | ND-10536C00 — COB-GEN, version C00 | NDInsight: Installation/Software/ND-10536/ND-10536C00/README.md | 1: COB-GEN-C00 |
| P40 | ND-10609 — COSMOS Programmers Library | NDInsight: Installation/Software/ND-10609/README.md | 2: COS-LIB-IN-B02, BRF-LINKER-C01 |
| P41 | ND-10732 — ND Telex | NDInsight: Installation/Software/ND-10732/README.md | 1: INSTALL-TLX-B01 |
| P42 | ND-10745A00 — ND-Ada, version A (rev 00) | NDInsight: Installation/Software/ND-10745/ND-10745A00/README.md | 2: ADA-INST-DD-A00, INSTALL-ADA-A00 |
| P43 | ND-10760A — C-Compiler for ND-100, version A | NDInsight: Installation/Software/ND-10760/ND-10760A/README.md | 4: CC-100-A, CC-BRF-100, CC-COM-100, CAT |
| P44 | ND-210073 — ISAM for ND-100/ND-500 | NDInsight: Installation/Software/ND-210073/README.md | 4: ISAM-INTER-G, ISAM-SERVICE-G, ISAM-INTER-K01, ISAM-SERVICE-K02 |
| P45 | ND-210166F02 — SIBAS II for ND-100, version F (rev 02) | NDInsight: Installation/Software/ND-210166/ND-210166F02/README.md | 11: SIB2-DBCONV-F02, SIB2-DPA-F00, SIB2-LOOKLOG-F00, SIBAS-SERV-F02, SIBINTER-F00, SIB2-DATA-F02, SIB2-DBM-100-F02, SIB2-DRL-A-F02 ... |
| P46 | ND-210191F02 — Fortran 77 for ND-100/NORD-10, version F02 | NDInsight: Installation/Software/ND-210191/ND-210191F02/README.md | 1: FORTRAN-100-F02 |
| P47 | ND-210260 — NORTEXT-100 Book Pagination | NDInsight: Installation/Software/ND-210260/README.md | 3: PG-EDITOR-K66, PG-MAIN-NO-K66, PG-PAGINATE-K66 |
| P48 | ND-210336F01 — ND-100 Symbolic Debugger, version F (rev 01) | NDInsight: Installation/Software/ND-210336/ND-210336F01/README.md | 1: DEBUGGER-F01 |
| P49 | ND-210337I05 — Backup-System, version I05 | NDInsight: Installation/Software/ND-210337/ND-210337I05/README.md | 3: BACKUP-SERV-I05, BACKUP-SYS-I05, INST-BASY-I05 |
| P50 | ND-210400B — Subsystem Package II, version B | NDInsight: Installation/Software/ND-210400/ND-210400B/README.md | 13: DITAP-1880D, QED-1644L, QED-1644L, F32-FMAC-1920C, F32-MAC-1628C, FMAC-1408D, MAC-1415C, NPL-1896D ... |
| P51 | ND-210455G04 — VTM terminal tables (Standard), version G (rev 04) | NDInsight: Installation/Software/ND-210455/ND-210455G04/README.md | 1: INSTALL-TABLES |
| P52 | ND-210636 — NORTEXT-100 AD System, AD Order Entry w/Editor Extension | NDInsight: Installation/Software/ND-210636/README.md | 5: 210636C00-IN-EN, OR-ADUTILITY-C00, OR-EDITOR-C00, OR-MAIN-EN-C00, OR-UTILITY-C00 |
| P53 | ND-210729 — UNIQUE II (SIBAS, for ND-100) | NDInsight: Installation/Software/ND-210729/README.md | 1: INSTALL-UNIQ |
| P54 | ND-210733 — NORTEXT-100 AD System, AD Order Entry Module | NDInsight: Installation/Software/ND-210733/README.md | 3: 210733C00-IN, OR-INVEDIT-C00, OR-MAIN-C00 |
| P55 | ND-210793 — NOTIS-BG for ND-500 (English) | NDInsight: Installation/Software/ND-210793/README.md | 9: BG-PR0-EN-C04, BG-PR1-EN-C04, BG-PR2-EN-C04, BG-PR3-EN-C04, BG-RAST-C04, BG-UI0-EN-C04, BG-UI1-EN-C04, BG-UI2-EN-C04 ... |
| P56 | ND-211005C — UNIQUE Text System, version C (rev 04) | NDInsight: Installation/Software/ND-211005/ND-211005C/README.md | 1: TEXT-SYS-IN |
| P57 | ND-211019B04 — NOTIS-DRAW for ND-100, version B, revision 04 | NDInsight: Installation/Software/ND-211019/ND-211019B04/README.md | 5: DRAW-PDRIVER-B04, DRAW0-B04, DRAW1-B04, DRAW2-B04, DRAW3-B04 |
| P58 | ND-211159 — LED-FORTRAN | NDInsight: Installation/Software/ND-211159/README.md | 1: LED-FORTRAN-A01 |
| P59 | ND-211224B01 — ND LINKER for ND-500/ND-5000, version B01 | NDInsight: Installation/Software/ND-211224/ND-211224B01/README.md | 3: LINKER-B01, IN-LINK-XX-B01, IN-NLL-XX-H02 |
| P60 | ND-211226B02 — Backup Manager for ND-500/5000, version B (rev 02) | NDInsight: Installation/Software/ND-211226/ND-211226B02/README.md | 1: BM-FILERE-B02 |
| P61 | NDBusEthernetII.cs — Interrupt & Timer Wiring Validation vs. Schematics | NDInsight: Installation/Communication/Ethernet/Schema/Analysis/EthII-emulator-validation.md | 1: RTC |
| P62 | NORD SOFTWARE LIBRARY DISKETTE | NDInsight: Installation/Installation-Description/10079M05_NOTIS-WP_for_ND-100.md | 2: NOTIS-TF-EN-M05, WP-MAIN-EN-M05 |
| P63 | NORD SOFTWARE LIBRARY DISKETTE | NDInsight: Installation/Installation-Description/ND-10324E.md | 8: FLOPP-FORM-1990B, FLOPPY-RAN-1988B, BIG-RAND-1876C, CONFI-INV-1672N, EXTEN-ONE-1519B, MOVER-1863C, MULTI-1820P, SUPER-RAND-2222C |
| P64 | NORSK DATA A/S | NDInsight: Installation/Installation-Description/ND-10719-1-EN.md | 3: VTM-COMPOUND-A-C, VTM-COMPOUND-D-C, PC-LINK |
| P65 | NOTIS on SINTRAN III (ND-100) - install guide built from the Software Archive floppies | NDInsight: Installation/Software/NOTIS-FAMILY-INSTALL-GUIDE.md | 4: NOTIS-CALC-B00, NOTIS-DS-NO-D04, WP-MAIN-NO-M08, INST-ENCRYPT-A01 |
| P66 | NOTIS-BG, NOTIS-DRAW and TPE test programs: manual copy steps | NDInsight: Installation/Software/NOTIS-BG-DRAW-TPE-MANUAL-COPY-STEPS.md | 1: INST-BG-500-C02 |
| P67 | Norsk Data A.S | NDInsight: Installation/Installation-Description/ND-211124-2-EN.md | 1: TPE-MON-100-B00 |
| P68 | Norsk Data A.S | NDInsight: Installation/Installation-Description/ND-895045-1A-EN.md | 3: DS-SUBSTITUTE, INSTALL-DS-D, UE-RENAME-A01 |
| P69 | Norsk Data A.S Program Description | NDInsight: Installation/Installation-Description/ND-211419-1-EN.md | 1: UEER-RENAME-D00 |
| P70 | Norsk Data A.S Program Description | NDInsight: Installation/Installation-Description/ND-895030-1A-EN.md | 1: ND-500-MON-J |
| P71 | Norsk Data A.S. Program Description | NDInsight: Installation/Installation-Description/ND-210731-2-EN.md | 1: PERFORM-2412F |
| P72 | Norsk Data A/S Program Description | NDInsight: Installation/Installation-Description/ND-10174-10-EN.md | 3: COS-TADADM, F48-FMAC-1408D, MACM-1718L |
| P73 | PED: files, install and state | NDInsight: Installation/Software/ND-10080/TOOLCHAIN.md | 2: PED-ENG-J, PED-ENG-J |
| P74 | PICASSO: files, install and state | NDInsight: Installation/Software/ND-PICASSO/TOOLCHAIN.md | 1: PICASSO-COMPILER |
| P75 | PLANC-100: files, install and state | NDInsight: Installation/Software/ND-10309/TOOLCHAIN.md | 3: PLANC-100-A-I01, PLANC-100-B-I01, PLANC-100-C |
| P76 | PLANC-500: files, install and state | NDInsight: Installation/Software/ND-210310/TOOLCHAIN.md | 1: PLANC-500-G00 |
| P77 | Plan: patch the TCP option parser in TCP-SER-D02 | NDInsight: Installation/Communication/TCP/RE/PLAN-PATCH-TCP-OPTION-PARSER.md | 2: PO-STOP-D02, FINGER |
| P78 | Product Information | NDInsight: Installation/Installation-Description/ND-895076-2A-EN.md | 2: TPE-MON-100-B01, CLEAR-DEVICE |
| P79 | Product Information | NDInsight: Installation/Installation-Description/ND-895080-1-EN.md | 1: INIT-DATA |
| P80 | Product Information | NDInsight: Installation/Installation-Description/ND-895230-2H-EN.md | 1: MEMTOF |
| P81 | Product Information | NDInsight: Installation/Installation-Description/ND-895275-1A-EN.md | 1: UE-RUN-C03 |
| P82 | Product Information | NDInsight: Installation/Installation-Description/ND-895496-1-EN.md | 1: SYSTEM-CONFIG |
| P83 | Product Information | NDInsight: Installation/Installation-Description/ND-895616-1-EN.md | 1: SORT-MERGE |
| P84 | Product Information | NDInsight: Installation/Installation-Description/ND-896058-2-EN.md | 1: NDP-COMPILER-E |
| P85 | Product Information | NDInsight: Installation/Installation-Description/ND-896058-4-EN.md | 2: KERMIT, JEC-B00 |
| P86 | Running COSMOS TCP/IP on a RetroCore ND-100 | NDInsight: Installation/Communication/TCP/RUNNING-TCPIP-ON-RETROCORE.md | 5: FTP-SERVER-C07, ECHOPL, ER-S3WD-LOG-D01, ER-S3WD-MANA-D01, NEW-SYSTEM |
| P87 | SNA-3270-SW-C032:PROG - reverse engineering copies | NDInsight: Installation/Communication/IBM-Mainframe/Reverse-Engineering/README.md | 5: XMSG-IN-L03, KBS-PAD-GATE-A00, XCL001FD, XDA0002, ZST0001B |
| P88 | VTM terminal tables: what they are, why they are needed, how to install them | NDInsight: Installation/Software/VTM-TERMINAL-TABLES-INSTALL-GUIDE.md | 1: VTM-COMPOUND-G03 |
| P89 | no document found | searched NDInsight: Installation/Software, Installation/Installation-Description, Installation/Communication, Installation/OS, Installation/Product-Info, Installation/Sales-Info | 362 |

### NOTIS: which release and language (stopped for the owner)

Owner rule: NOTIS under NOTIS and NOTIS-DS as on HD00_imaged and its install guide, ONE release, ONE language, English if a complete English set exists. Read from the index (every :PROG, :BPUN, :PSEG, :D100, :D500 file of the NOTIS parts on all images):

| Language | What exists | Complete? |
|---|---|---|
| English | WP-MAIN-EN-M05 and NOTIS-TF-EN-M05 (with the language-free WP-CMD/EDITOR/PRM/UTIL-M05), NOTIS-BG BG-*-EN-C04 (ND-100) and BG-500-EN-C02:PSEG | no: no English NOTIS-DS, NOTIS-ID, NOTIS-IR or NOTIS-CALC file on any image |
| Swedish | user NOTIS on HDD/scsi-k.img (HDD/MacDisk.img, scsi-1, test.IMG, tor-disk.img and their img-backup copies hold 108 NOTIS and NOTIS-DS files each, as scsi-k does; not compared byte for byte): WP and TF N09, NOTIS-DS-SW-D04 with DS-LOAD-SW-D04:MODE, NOTIS-ID-SW-B06 with ID-LOAD-SW-B06:MODE, IR-*-SW-G03 with IR-100-DUMP-G:MODE, NCALC-*-SW-D03 with NCALC-DMP-SW-D03:MODE, NOTIS-BG-SW-B02, DRAW B04; NOTIS-DS data files under NOTIS-DS | every part has its program files and its load mode file on one disc (ND-100); one version letter per product, not one letter for all |
| Norwegian | user NOTIS on 110.2/HD00_imaged.img: the ND-500 parts (NOTIS-DS-NO-D03 :PSEG/:DSEG, NOTIS-ID-NO-B06:D500, NOTIS-CALC-NO-E, NOTIS-TF-NO-N05:LIB, WP N04 texts and help); the NOTIS-WP program is not under NOTIS there. ND-100 Norwegian files elsewhere: WP-MAIN-NO-M08, NOTIS-TF-NO-M08, NOTIS-DS-NO-D04, no Norwegian IR | not shown complete on one disc |

No complete English set: the NOTIS rows (81) are marked "NOTIS (waits for owner)" and nothing of NOTIS was moved in round 3.

Owner decision 2026-12-13: the complete Swedish set from HDD/scsi-k.img, one release; every other NOTIS version and language stays in ARCHIVE. Installed in round 4, below.

### Round 4: CONNECT-TO at the @ prompt

How a real system makes CONNECT-TO a command, read with ndfs-py (read only) from every :MODE and :BATC file on the 366 images of the ND image archive that open as NDFS (52 did not open). It is a reentrant subsystem, put in at cold start by the COSMOS load mode file:

```
@DELETE-REENTRANT CONNECT-TO
@DUMP-PROGRAM-REENTRANT CONNECT-TO (COSMOS-BASIC)COS-CONN-TO-E:PROG CCT
@DEFINE-REENTRANT-PROGRAM LIST-SYSTEMS 2 3 CCT
```

That is `(COSMOS-BASIC)COS-HENT-E04:MODE` ("TO BE RUN DURING COLD-START IN THE FILE HENT-MODE:MODE"), on 9 images, BIGDISK0-L.IMG and SMD0.IMG among them. The same three lines, from other users and versions, are in `(UTILITY)COS-HENT-E04:MODE` (17 images), `(COSMOS-BASIC)COS-HENT-F03:MODE` (19) and `(SYSTEM)COSMOS-HENT:MODE` (16, `(UTILITY)COS-CONN-TO-D:PROG`). No disc has a renamed copy of E02 in SYSTEM. The 12 images that have `(SYSTEM)CONNECT-TO-F03:PROG` all also have a HENT mode file that installs CONNECT-TO as a reentrant subsystem. No command alias was found.

The test root has `(COSMOS-BASIC)COS-CONN-TO-E02:PROG` and `COS-HENT-E04:MODE`. Test (build-20261213-1400, headless, on a copy of the root under ~/p1r4-work, no D100 link, as SYSTEM):

| Typed | Answer |
|---|---|
| `DUMP-PROGRAM-REENTRANT CONNECT-TO (COSMOS-BASIC)COS-CONN-TO-E:PROG CCT` (the real line) | RED: `DUMP-PROGRAM-REENTRANT: not done: the :PROG file was not found (not measured)` |
| the same with the full name `COS-CONN-TO-E02`, with and without `:PROG` | RED: the same answer |
| check only: the file copied to SYSTEM as `CTTEST:PROG`, then `DUMP-PROGRAM-REENTRANT CONNECT-TO CTTEST CCT`, then `CONNECT-TO` | works: `COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987`, `C-T:` prompt, HELP asks `COMMAND:` |

Cause, read in ndmonlib 902071b: `mon_segment_dump_program` and `build_pages` (`src/support/mon_segments.c`) find the file through `mon_file_host_path` (`src/support/mon_file_table.c`), and that function passes `MON_ERR_NOT_DIRECTORY_ACCESS` as its "another user" error. As a result DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT refuse every file under a user other than the logged-in one, even for SYSTEM, while the check before them (`prog_there`, through `mon_file_open`) opens the same file. A real disc names `(COSMOS-BASIC)`, `(UTILITY)` or `(NOTIS)` files in these commands. DEFINE-REENTRANT-PROGRAM (the LIST-SYSTEMS line) is not in ndmonlib's command table. Both belong with sintranx BUGS S99.

Nothing was changed in the root for CONNECT-TO: no copy in SYSTEM, because no real disc has E02 there. The nearest real arrangement is already in place: COS-CONN-TO-E02 and COS-HENT-E04:MODE under COSMOS-BASIC, as on BIGDISK0-L.IMG. Until then the owner can start it by its full name, `@(COSMOS-BASIC)COS-CONN-TO-E02` (green in round 2).

### Round 4: what the ND-500 parts of the Norwegian set are

Read from 110.2/HD00_imaged.img (users NOTIS and DOMAIN-USER), from its own load mode files, and from NDInsight.

- **`:PSEG`, `:DSEG`, `:LINK` = an ND-500 domain in the old format.** These are the program segment, the data segment and the link information, with an entry in the user's `DESCRIPTION-FILE:DESC` (NDInsight Installation/Installation-Description/ND-895067-2-EN.md: "the old domain format, (with Description-file and :PSEG, :DSEG and :LINK files)"). The NOTIS DESCRIPTION-FILE on HD00 names seven domains: SCRATCH-DOMAIN, DS-DSSERVER-D03, DS-BSSERVER-D03, NOTIS-DS-NO-D03, DS-BACKUP-NO-D03, DS-SUPPORT-D03, NOTIS-CALC-NO-E. They run on the ND-500.
- **How they are started:** `(NOTIS)DS-LOAD-NO-D03:MODE` makes them ND-500 standard domains (`@ND-500-MONITOR`, `DEFINE-STANDARD-DOMAIN NOTIS-DS,(NOTIS)NOTIS-DS-NO-D03`, the same for DS-BACKUP). It also loads `DS-DS-500-D03:PROG` and `DS-BS-500-D03:PROG` with the RT-LOADER as ND-100 RT programs DSDS and DSBS, and with the ND-100 program `(NOTIS)DS-SERVICE` it sets `SERVER-DOMAIN (NOTIS)DS-DSSERVER-D03`. So the user program and the servers run on the ND-500, and a small RT program on the ND-100 goes with each server.
- **NOTIS-WP and NOTIS-ID for the ND-500** are under DOMAIN-USER, not under NOTIS: `WP-500-N08` and `WP-PRINT-N08` (:PSEG/:DSEG/:LINK), installed by `(DOMAIN-USER)WP-500-DUMP-N:MODE` as standard domains NOTIS-WP and WP-PRINT. `NOTIS-ID-B06N`, `ID-USSERVER-B03` and `ID-TSSERVER-B03` are domains there too. `ID-LOAD-NO-B06:MODE` loads `ID-MS-500-B:PROG` as ND-100 RT programs IDMS and IDTS and makes `(DOMAIN-USER)NOTIS-ID-B` standard domain NOTIS-ID.
- **`NOTIS-ID-NO-B06:D500`** (50,452 bytes) is not a program. Its content is NOTIS-ID's screen and message texts (`DP-500-VERSION`, `NOTIS-ID-500 VERSJON B06M`, Norwegian prompts). The Swedish set has the same kind of file as `NOTIS-ID-SW-B06:D100`, and `ID-SETLNG-1-B03` asks for a "Binary file (:D100)". The NOTIS-ID for ND-500/5000 product information (NDInsight Installation/Installation-Description/ND-210792-2-EN.md, 4.1) only says "Delete all files on user NOTIS with extension :D500" before the install. No document found says more.
- **`NOTIS-TF-NO-N05:LIB`** is NOTIS-TF's printer and macro library, a data file (its content: printer names such as `PHILIPS-300`, macro texts). It is not ND-500 code. The Swedish set has `NOTIS-TF-SW-N05:LIB`.
- **WP N04 texts and help** (`WP-EKS-*-NO-N04`, `NOTIS-WP-NO-N04:HELP`) are data files read by NOTIS-WP.
- **The Swedish set (scsi-k) has no ND-500 part.** Details: its 108 NOTIS and NOTIS-DS files have no :PSEG, :DSEG, :LINK, :DOM or :D500. Every program is an ND-100 :PROG or :BPUN, loaded by its ND-100 load mode files (DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT, RT-LOADER).

### Round 4: NOTIS installed, the Swedish set from scsi-k

Backup first: `root-backup-20261213-p1r4`. No sintranx was running from ~/sintranx-test (pgrep). What changed in the root:

- All 108 files of users NOTIS (101) and NOTIS-DS (7) on HDD/scsi-k.img were taken off with `ndtool 0.0.9 -x --xat` (read only, no parity change), each one checked against its byte count on the pack, and put under root/NOTIS and root/NOTIS-DS with their own access word (`rights` = the pack's access bits, `rights.owner` = the user).
- The other NOTIS versions' segments (numbers 90-125: WP/TF M05/M08/N09 from SYSTEM, BG C04, DRAW B04, DS D04 Norwegian, ID B06N) and their 13 reentrant names (NOTIS-WP-EN-M, NOTIS-TF-NO-M, NOTIS-TF-EN-M, WP-PRINT, NOTIS-WP, NOTIS-TF, NOTIS-BG, BG-PROD-EN-C, BG-RAST-C, NOTIS-DRAW-B, NOTIS-DS, DS-BACKUP, NOTIS-ID) were taken out of SEGMENTS.JSON. The 36 .SEG files and the old SEGMENTS.JSON are in `ARCHIVE/ROUND4-2026-12-13/`, nothing was deleted. Segments 126-143 (OEB, PG, TLX, UE, NOTIS-WP-NO-M) are not part of this decision and stay.

Install steps: each load mode file run as the disc runs it, `@MODE (NOTIS)<file>:MODE,,,` as SYSTEM (build-20261213-1400, headless, on a copy of the root under ~/p1r4-work, own port, no D100 link). Every one stops in sintranx before it loads anything:

| Mode file | Installs | Where sintranx stops |
|---|---|---|
| WP-100-DUMP-N | NOTIS-WP, NOTIS-TF, WP-PRINT + 6 segments | `@RT-LOADER Clearing WPPRINN segment`: `RT-LOADER with parameters (not measured)`, batch job aborted |
| DS-LOAD-SW-D04 | NOTIS-DS, DS-BACKUP; RT programs DSDS, DSBS (:BPUN segments) | first line `@new system` gives `NO SUCH FILE NAME`; then in RT-LOADER `YES with text after it (not measured)`, aborted |
| ID-LOAD-SW-B06 | NOTIS-ID, ID2B; RT programs IDMS, IDTS | RT-LOADER `YES with text after it (not measured)`, aborted |
| IR-100-DUMP-G | NOTIS-IR-SW-G, IR-SERVICE-SW-G, IR-UPDATE-SW-G, IR-SPADOK-SW-G | RT-LOADER `the command DELETE-SEGMENT-NAME is not built`, aborted |
| NCALC-DMP-SW-D03 | NOTIS-CALC-SW-D03 | the same |
| BG-100-DUMP-C | NOTIS-BG, BG-PROD-EN-C, BG-RAST-C | the same (and its `@@ DUMP ...` comment line answers `DUMP: not in sintranx yet`) |
| DUMP-DRAW-B-100 | NOTIS-DRAW-B | the same |

Past the RT-LOADER steps the reentrant lines would still fail: every one names a `(NOTIS)` file, and DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT refuse another user's file (see CONNECT-TO above). Typed by hand, `LOAD-REENTRANT-SEGMENT (NOTIS)NCALC-S2-SW-D03:PROG NC2SWD` answered `the :PROG file was not found (not measured)`, and `DUMP-PROGRAM-REENTRANT NOTIS-CALC-SW-D03 ...` answered `the reentrant list is full, or the name is too long` (the name has 17 characters; the real limit was not read). The RT-LOADER parts (DSDS, DSBS, IDMS, IDTS) need the RT-LOADER steps that are not built (S99). Nothing is faked: no segment was made by hand, and no reentrant name points at NOTIS now.

Test of each program, one at a time, each in a fresh sintranx: `@(NOTIS)<name>`, then HELP when it waited for input, then ESCAPE.

| Program | Result |
|---|---|
| WP-MAIN-N09, WP-PRINT-N09, NOTIS-DS-SW-D04, DS-BACKUP-SW-D04, BG-UI0-EN-C04, BG-PR0-EN-C04, DRAW0-B04 | RED: `NO SUCH SEGMENT NAME`. They are the main part of a reentrant subsystem and need their other segments, which the mode file loads (above) |
| TF-MAIN-N09 | RED: `Failed to read Conversation Language from User Environment`, `Cannot open message file: UE-ERMSG-EN-C` |
| DS-SERVICE-D04 | RED: `Unable to open the file UE-ERMSG-EN-C:ERR` for every language, then prints its own text tables as messages |
| DS-SUPPORT-D04 | RED: `Error when opening the UE-ERMSG file`, `Error code (decimal): 46` |
| ID-SERVICE-B03 | RED: banner `NOTIS-ID Service Program. Version B03 JUNE 17, 1987`, then `[STOP] WarningMessage (64B) for error code 41102B: not measured on SINTRAN III` |
| NOTIS-ID-B06N | RED: `4202      DDBTABLES-G??` and back at @ |
| ID-UTIL-B04N | RED: prints `H` and does not come back to @ |
| DS-SUBSTITUTE | RED: `USER BREAK AT 24562B` after HELP |
| IR-MAIN-SW-G03, NCALC-S1-SW-D03, BG-RAST-C04 | RED: prints nothing, back at @ (main part of a subsystem, see above) |
| IR-SERVICE-SW-G3 | GREEN: `IR-SERVICE - Ver. G03 - 1987-11-01`, Swedish list of functions, `Funktion:` prompt |
| IR-UPDATE-SW-G03 | GREEN: `- UPPDATERING AV TEXTDATABASEN -`, asks for the database name . **2026-12-23, against lane 2 (application lane, `~/app-l2/nt3`, sintranx 1b2a0e9 `~/app-ue/logs-bas72-nt3`):** the same banner and database prompt; `APPIR` then asks `Scratch-anv{ndare` on both. The answer `X` differs by set-up only: 213B on `X'` answers skip, user 15B on sintranx (the test root has one user starting with X, X25-NETWORK) and P+1 A=47B on lane 2 (the ND-PLANC pack has no user with an X), so sintranx goes on to `Önskar Du att det skall visas? (J/N)` and lane 2 says `Anv{ndarnamnet ok{nt eller tvetydigt`. Not a difference; ESCAPE gives `USER BREAK AT 2176B` on both |
| IR-SPADOK-SW-G03 | GREEN: asks `Textfil:`; HELP answers `Tvetydig eller icke-existerande fil` . **2026-12-23, against lane 2 (`~/app-l2/nt1`, `nt2`):** SAME: banner, `Textfil:`, `Tvetydig eller icke-existerande fil` for APPIR and for an APPIR:SYMB put on both sides, `USER BREAK AT 2176B` on ESCAPE |
| ID-SETLNG-1-B03 | GREEN: asks `Binary file (:D100):` and `:PROG file name (:PROG):` |
| NOTIS-BG-SW-B02 | GREEN: `< NOTIS-BG VERSION B02 85-12-15 >`, `DIAGRAM FILE NAME :`; HELP gives `NO SUCH FILE NAME` (ESCAPE did not leave it). **2026-12-23, against lane 2 (application lane):** lane 2 (`~/app-l2/bg1`) and sintranx 1b2a0e9 (`~/app-ue/logs-bas72-bg1`) give the same banner and prompt; `APPBG` gives NO SUCH FILE NAME on both; ESCAPE does not leave it on lane 2 either. **First difference:** the name `LIST-FILES APPBG,TERMINAL` (opened as `LIST-FILES:PLOTG,TERMINAL'`): lane 2's 50B answers 21B, ILLEGAL CHARACTER IN PARAMETER; sintranx's answers 56B, NO SUCH FILE NAME (calls #117, #118). Sent to MON lane low |
| TF-LIB-COMPRESS | GREEN: its text, `Input file (default type :LIB):`; HELP gives `NO SUCH FILE NAME` |

Found at the tests: TF-MAIN, DS-SERVICE, DS-SUPPORT and ID-SERVICE need the User Environment message files `UE-ERMSG-<language>-C:ERR`, which the root does not have. That belongs to the USER-ENVIRONMENT product, not to NOTIS. Not compared with lane 2 in this round.

### What sintranx cannot install the discs' way yet (gaps)

Checked in ndmonlib fed03ca (`src/support/mon_command_line.c` command table) and the test root's SEGMENTS.JSON. sintranx BUGS S99 (sintranx src/docs/BUGS.md).

| Gap | Programs |
|---|---|
| DUMP-REENTRANT (the form with start and restart address, `DUMP-REENTRANT BACKUP-SYSTEM-B 0 0 (SYSTEM)BACKUP-SYSTEM-B`) is only a name in ndmonlib's command list: no routine carries it out (DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT are built) | BACKUP-SYSTEM-B:BPUN, DEBUGGER-F01:BPUN, NOTIS-TF-SWE-K:BPUN, WP-MAIN-SWE-K:BPUN |
| RT-LOADER: ndmonlib's loader refuses the steps not measured (`mon_rt_loader.c`, "not measured") | GRAFS:BPUN (`@RT-LOADER GRAFS` in LASSE/DUMP-GRAFS:MODE) |
| a disc installs it with DUMP-PROGRAM-REENTRANT or LOAD-REENTRANT-SEGMENT and the test root has no segment for it | PED-ENG-J, BRF-LINKER-C01, PLANC-100-A-I01, PLANC-100-B-I01, SIB2-DBCONV-F02, SIB2-DBM-500-F04, SIB2-DPA-F00, SIB2-DRL-500-F02, SIB2-LOOKLOG-F00, SIBAS-SERV-F02, SIBINTER-F00, DS-BACKUP-SW-D04, NOTIS-DS-SW-D04, OEA-AREAS-A00, NCALC-S1-SW-D03, NCALC-S2-SW-D03, SSY-MAIN-A05, SSY-PSHA-A05, SSY-SECO-A05, OWS-MAIN-B00, OWS-UTIL-B00, ZX-ALL |
| SEGMENTS.JSON names every one of its 54 segments' files as `(SYSTEM)...`; the discs keep those files under NOTIS, UTILITY or ND-OPERATIONS (e.g. FIRMAI from `(UTILITY)OEB-FIRE1-A00` on SMD0.IMG) | all 54 SEGMENTS.JSON entries |

### One row per program

Segment / install: the install lines found in the discs' mode files (up to two, with the total), and the entry in the test root's SEGMENTS.JSON. "-" = no such line on any disc: it runs as a plain :PROG/:BPUN as far as the discs show.

| Program | Phase | User | Evidence | Segment / install | Reentrant | Product | Disagreements |
|---|---|---|---|---|---|---|---|
| ACCOUNTS-2183A:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN on 1, BPUN-FILES on 1; versions seen: BPUN(L), BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | L discs differ: BPUN, BPUN-FILES |
| ACCRT-F00:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 13; versions seen: BPUN-FILES(K), BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| DITAP-1880D:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN on 1, BPUN-FILES on 6; versions seen: BPUN(L), BPUN-FILES(L), BPUN-FILES(M), SYSTEM(M) | - | not known | P50 | L discs differ: BPUN, BPUN-FILES |
| DUMPFL-2327A:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN on 1, BPUN-FILES on 1; versions seen: BPUN(L), BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | L discs differ: BPUN, BPUN-FILES |
| F32-EXTR-2232B:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| FIL-EXTR-2221B:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| FILSYS-INV-2135H:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN on 1, BPUN-FILES on 1; versions seen: BPUN(L), BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | L discs differ: BPUN, BPUN-FILES |
| LOOK-FILE-2244E:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| PED-ENG-J:BPUN | 1 | SYSTEM | SINTRAN L disc(s): BPUN on 1, BPUN-FILES on 1, SYSTEM on 3; versions seen: BPUN(L), BPUN-FILES(K), BPUN-FILES(L), BPUN-FILES(M), SYSTEM(L), SYSTEM(M) | SYSTEM/HENT-MODE-C3.MODE on HDD/c3-k-bd-files.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT PED-ENG-J (SYSTEM)PED-ENG-J:PROG`; SUPERVISOR/DUMP-REENTRANT.MODE on HDD/MacDisk.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT PED-ENG-J PED-ENG-J` | yes: made a reentrant subsystem by that line | P73 | L discs differ: BPUN, BPUN-FILES, SYSTEM; round 2 had BPUN-FILES |
| PERFORM-2412F:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P71 | - |
| QED-1644L:BPUN | 1 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 6; versions seen: BPUN-FILES(L), BPUN-FILES(M), SYSTEM(M) | - | not known | P50 | - |
| COS-CONN-TO-E02:PROG | 1 | COSMOS-BASIC | SINTRAN L disc(s): COSMOS-BASIC on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K) | - | not known | P4 | - |
| COS-COSP-F03:BPUN | 1 | COSMOS-BASIC | SINTRAN L disc(s): COSMOS-BASIC on 13; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M) | - | not known | P89 | - |
| COS-COSP-VSX-E02:BPUN | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P5 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-FA-SERV-E04:PROG | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P5 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-FAU-F03:BPUN | 1 | COSMOS-BASIC | SINTRAN L disc(s): COSMOS-BASIC on 13; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M) | - | not known | P89 | - |
| COS-FAU-VSE1-E03:BPUN | 1 | COSMOS-BASIC | SINTRAN L disc(s): COSMOS-BASIC on 3; versions seen: COSMOS-BASIC(L) | - | not known | P3 | - |
| COS-FAU-VSE2-E03:BPUN | 1 | COSMOS-BASIC | SINTRAN L disc(s): COSMOS-BASIC on 3; versions seen: COSMOS-BASIC(L) | - | not known | P3 | - |
| COS-FAU-VSX-E03:BPUN | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P5 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-FILE-TRA-E02:PROG | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P4 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-FS-ADMIN-E02:PROG | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P4 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-FSART-E02:BPUN | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P4 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-SPOO-SER-E02:PROG | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P4 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COS-XFTRA-E02:PROG | 1 | UTILITY | SINTRAN L disc(s): COSMOS-BASIC on 4, UTILITY on 4; versions seen: COSMOS-BASIC(K), COSMOS-BASIC(L), COSMOS-BASIC(M), UTILITY(K), UTILITY(L) | - | not known | P4 | L discs differ: COSMOS-BASIC, UTILITY; round 2 had COSMOS-BASIC |
| COP-VERIFY-H00:BPUN | 1 | FLOPPY-USER | SINTRAN L disc(s): FLOPPY-USER on 13; versions seen: FLOPPY-USER(K), FLOPPY-USER(L), FLOPPY-USER(M) | - | not known | P89 | - |
| FILE-MAN-NO-C00:PROG | 1 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 5; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| FM-SIN-NO-C00:PROG | 1 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 5; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| ACCOUN-SERV-PROG:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| BACKUP-H06:PROG | 1 | UTILITY | no L disc holds it; SINTRAN K disc(s): UTILITY on 3; versions seen: UTILITY(K) | - | not known | P89 | round 2 had SYSTEM |
| BACKUP-SYSTEM-B:BPUN | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: BPUN-FILES(M), SYSTEM(L) | SYSTEM/DUMP-1.MODE on HDD/BIGDISK0-L.IMG (SINTRAN L): `@DUMP-REENTRANT BACKUP-SYSTEM-B 0 0 (SYSTEM)BACKUP-SYSTEM-B`; SYSTEM/DUMP-REENTRANT.MODE on HDD/BIGDISK0-L.IMG (SINTRAN L): `DUMP-REENTRANT BACKUP-SYSTEM-B 0 0 (SYSTEM)BACKUP-SYSTEM-B` | yes: made a reentrant subsystem by that line | P36 | - |
| BM-FILERE-B02:DOM | 1 | BACKUP-MANAGER | product document writes (BACKUP-MANAGER)BM-FILERE-B02: Installation/Software/ND-211226/ND-211226B02/README.md | - | not known | P60 | round 2 had SYSTEM |
| COS-LIB-IN-B02:PROG | 1 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P40 | round 2 had SYSTEM |
| COS-TADADM:BPUN | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 23; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P72 | - |
| CPU-STAT:DOM | 1 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P89 | round 2 had SYSTEM |
| DIR-BACKUP-D01:BPUN | 1 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| DITAP:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 3; versions seen: SYSTEM(L), SYSTEM(M) | - | not known | P27 | - |
| ENCOSE0-DUMP:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 1; versions seen: UTILITY(L) | - | not known | P10 | round 2 had SYSTEM |
| ENNS0-LNK:PROG | 1 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P89 | round 2 had SYSTEM |
| FIL-EXTR-2232B:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| FILE-MAN-EN-C00:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: ND-OPERATIONS(K), SYSTEM(L) | - | not known | P89 | - |
| FILE-MAN-PRI-B00:PROG | 1 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | - | not known | P89 | round 2 had SYSTEM |
| FLOPP-FORM-1990B:BPUN | 1 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| FLOPP-TO-WIN-E00:BPUN | 1 | FLOPPY-USER | this version on no system disc; other version FLOPP-TO-WINCH-D:BPUN (round-2 grouping) on SINTRAN L disc(s): FLOPPY-USER (FLOPP-TO-WINCH-D:BPUN) on 13 | - | not known | P89 | round 2 had SYSTEM |
| FLOPPY-FU-1986F:BPUN | 1 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| FLOPPY-MON-H01:BPUN | 1 | FLOPPY-USER | this version on no system disc; other version FLOPPY-MON-G01:BPUN (round-2 grouping) on SINTRAN L disc(s): BPUN (FLOPPY-MON-2010F:BPUN) on 1, BPUN-FILES (FLOPPY-MON-G01:BPUN) on 13, EMULATOR (FLOPPY-MON-2010G:BPUN) on 1, FLOPPY-USER (FLOPPY-MON-G01:BPUN) on 13, UTIL-2 (FLOPPY-MON-H00:BPUN) on 1, UTILITY (FLOPPY-MON-H00:BPUN) on 12 | - | not known | P89 | round 2 had SYSTEM |
| FLOPPY-RAN-1988B:BPUN | 1 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| FM-SIN-EN-C01:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| FTP-CLIENT-B05:PROG | 1 | TCP-IP | no L disc holds it; SINTRAN K disc(s): TCP-IP on 3; versions seen: TCP-IP(K) | - | not known | P11 | round 2 had SYSTEM |
| IN-COS-BAS-F03:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| LOOK-FILE-2244E:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| MCOPY-HP-1650G:BPUN | 1 | BPUN | SINTRAN L disc(s): BPUN on 1; versions seen: BPUN(L) | - | not known | P89 | round 2 had SYSTEM |
| MCOPY-TANB-P03:BPUN | 1 | FLOPPY-USER | this version on no system disc; other version MCOPY-TANB-O01:BPUN (round-2 grouping) on SINTRAN L disc(s): BPUN (MCOPY-TANB-1649I:BPUN) on 1, FLOPPY-USER (MCOPY-TANB-O01:BPUN) on 13 | - | not known | P89 | round 2 had SYSTEM |
| PED-ENG-J:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 15; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | SYSTEM/HENT-MODE-C3.MODE on HDD/c3-k-bd-files.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT PED-ENG-J (SYSTEM)PED-ENG-J:PROG`; SUPERVISOR/DUMP-REENTRANT.MODE on HDD/MacDisk.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT PED-ENG-J PED-ENG-J` | yes: made a reentrant subsystem by that line | P73 | - |
| PERFORM-G00:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 14; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P8 | - |
| QED-1644L:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P50 | - |
| S3-CONFIG-E01:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 7; versions seen: SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| TELNET-SERV-B05:PROG | 1 | TCP-IP | no L disc holds it; SINTRAN K disc(s): TCP-IP on 3; versions seen: TCP-IP(K) | - | not known | P7 | round 2 had SYSTEM |
| WINCH-TO-FLO-E00:BPUN | 1 | FLOPPY-USER | this version on no system disc; other version WINCH-TO-FLOPP-D:BPUN (round-2 grouping) on SINTRAN L disc(s): FLOPPY-USER (WINCH-TO-FLOPP-D:BPUN) on 13 | - | not known | P89 | round 2 had SYSTEM |
| XMSG-COMMAND:PROG | 1 | SYSTEM | SINTRAN L disc(s): SYSTEM on 23; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P30 | document says UTIL/UTILITY |
| FTP-CLIEN-D01:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| FTP-SERVER-C07:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P86 | - |
| FTPRT-D02:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| PO-PWRFAIL-D02:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| PO-STOP-D02:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P77 | - |
| RSH-CLIEN-D01:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| TCP-SER-B0-D02:BPUN | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P9 | - |
| TCP-SER-B1-D02:BPUN | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P9 | - |
| TCP-SER-B2-D02:BPUN | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P9 | - |
| TCP-SER-B3-D02:BPUN | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P9 | - |
| TCPIP-MONITOR:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| TCPP-D02:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| TELNET-CLIEN-D01:PROG | 1 | TCP-IP | SINTRAN L disc(s): TCP-IP on 13; versions seen: TCP-IP(K), TCP-IP(L), TCP-IP(M) | - | not known | P7 | - |
| BACKUP-SERV-I05:PROG | 1 | UTILITY | this version on no system disc; other version BACKUP-SERV-H01:PROG (round-2 grouping) on SINTRAN L disc(s): UTIL-2 (BACKUP-SERV-H01:PROG) on 1, UTILITY (BACKUP-SERV-H01:PROG) on 12, UTILITY (BACKUP-SERV-I02:PROG) on 4 | - | not known | P49 | - |
| BACKUP-SYS-I05:PROG | 1 | UTILITY | product document writes (UTILITY)BACKUP-SYS-I05: Installation/Software/ND-210337/ND-210337I05/README.md | - | not known | P49 | - |
| COS-COSP-VSE-D00:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTIL-2 on 1, UTILITY on 12; versions seen: UTIL-2(L), UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P89 | L discs differ: UTIL-2, UTILITY |
| ENCOS-MON-II-B01:PROG | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P6 | - |
| ENCOS-SER-B0-B01:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P6 | - |
| ENCOS-SER-B1-B01:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P89 | - |
| ENCOS-SER-B2-B01:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P89 | - |
| ENCOS-SER-B3-B01:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P6 | - |
| XMSG-FIDO-L03:PROG | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 5; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P18 | - |
| XMSG-HDLC-TEST-L:PROG | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 5; versions seen: RONNY(M), UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P18 | - |
| XMSG-IN-L03:PROG | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 5; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P87 | - |
| XMSG-KERNEL-L03:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 5; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P89 | - |
| XMSG-XROUT-L03:BPUN | 1 | UTILITY | SINTRAN L disc(s): UTILITY on 5; versions seen: UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P89 | - |
| X25-CLEAR-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25-COMMAND-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25-DIAG-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25-LTEST-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25-PRINTLOG-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25-PTEST-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25P-DEMO-I-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| X25P-DEMO-L-C00:PROG | 1 | X25-NETWORK | no L disc holds it; SINTRAN K disc(s): X25-NETWORK on 5; versions seen: X25-NETWORK(K) | - | not known | P89 | - |
| ASSEMBLER-500:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P35 | - |
| BRF-EDITOR-1858F:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| DEBUGGER-F01:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 13; versions seen: BPUN-FILES(K), BPUN-FILES(L), BPUN-FILES(M), RONNY(M) | SYSTEM/HENT-MODE-C3.MODE on HDD/c3-k-bd-files.img (SINTRAN K): `@DUMP-REENTRANT DEBUGGER-100 0 1 (BPUN-FILES)DEBUGGER-F01:BPUN` | yes: made a reentrant subsystem by that line | P48 | - |
| DMAC-1915G:BPUN | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 23; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | round 2 had BPUN-FILES |
| F32-FMAC-1920C:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 6; versions seen: BPUN-FILES(L), BPUN-FILES(M), SYSTEM(M) | - | not known | P50 | - |
| F32-MAC-1628C:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 6; versions seen: BPUN-FILES(L), BPUN-FILES(M), SYSTEM(M) | - | not known | P50 | - |
| FMAC-1408D:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 6; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P50 | - |
| FTN:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P26 | document says SYSTEM |
| GPM-2365B:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P15 | document says FLOPPY-USER/SYSTEM |
| MAC-1415C:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 6; versions seen: BPUN-FILES(K), BPUN-FILES(L), BPUN-FILES(M), SYSTEM(M) | - | not known | P50 | - |
| NPL-1896D:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 6; versions seen: BPUN-FILES(K), BPUN-FILES(L), BPUN-FILES(M), SYSTEM(M) | - | not known | P50 | - |
| NRL-1935I:BPUN | 2 | BPUN-FILES | SINTRAN L disc(s): BPUN-FILES on 1; versions seen: BPUN-FILES(K), BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| PLANC-100-A:BPUN | 2 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P34 | round 2 had BPUN-FILES |
| CONVERT-DOM-A03:DOM | 2 | SYSTEM | product document writes (SYSTEM)CONVERT-DOM-A03: Installation/Software/ND-211229/TOOLCHAIN.md | - | not known | P2 | round 2 had DOMAIN-USER |
| ADA-INST-DD-A00:PROG | 2 | ADA-COMMON | product document writes (ADA-COMMON)ADA-INST-DD-A00: Installation/Software/ND-10745/TOOLCHAIN.md | - | not known | P42 | round 2 had SYSTEM |
| ASSEMBLER-500:PROG | 2 | SYSTEM | SINTRAN L disc(s): EMULATOR on 1, SYSTEM on 1; versions seen: EMULATOR(L), SYSTEM(L) | - | not known | P35 | L discs differ: EMULATOR, SYSTEM; document says BPUN-FILES |
| AUTOMAKE-500-C00:DOM | 2 | SYSTEM | product document writes (SYSTEM)AUTOMAKE-500-C00: Installation/Software/ND-210887/TOOLCHAIN.md | - | not known | P1 | - |
| BASIC:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P25 | - |
| BRF-EDITOR:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 2; versions seen: SYSTEM(L) | - | not known | P32 | - |
| BRF-LINKER-C01:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 2; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT BRF-LINKER-C01 (SYSTEM)BRF-LINKER-C01` | yes: made a reentrant subsystem by that line | P40 | - |
| CAT-CAT5-B06:DOM | 2 | SYSTEM | product document writes (SYSTEM)CAT-CAT5-B06: Installation/Software/ND-211149/TOOLCHAIN.md | - | not known | P22 | - |
| CC-100-A:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P43 | - |
| CC-BRF-100:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P43 | - |
| CC-COM-100:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P43 | - |
| COB-GEN-C00:PROG | 2 | SYSTEM | product document writes (SYSTEM)COB-GEN-C00: Installation/Software/ND-10536/ND-10536C00/README.md | - | not known | P39 | - |
| CODE-COVERAGE:DOM | 2 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P89 | round 2 had SYSTEM |
| DEBUGGER:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 2; versions seen: SYSTEM(L) | - | not known | P31 | - |
| DMAC-1915E:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| E-FORTRAN-100:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P14 | - |
| F32-FMAC-1920C:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P50 | document says BPUN-FILES |
| F48-FMAC-1408D:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P72 | - |
| FMAC-1408D:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 4; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P50 | - |
| FMAC-1920C:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 19; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P21 | - |
| FORTRAN-100-F02:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P46 | - |
| FTN-2090I:PROG | 2 | SYSTEM | product document writes (SYSTEM)FTN-2090I: Installation/Software/ND-10023/ND-10023K/README.md; versions seen: SYSTEM(K) | - | not known | P26 | - |
| GPM-2365B:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 13; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P15 | - |
| INSTALL-ADA-A00:PROG | 2 | FLOPPY-USER | product document writes (FLOPPY-USER)INSTALL-ADA-A00: Installation/Software/ND-10745/TOOLCHAIN.md | - | not known | P42 | round 2 had SYSTEM |
| LED-FORTRAN-A01:DOM | 2 | SYSTEM | product document writes (SYSTEM)LED-FORTRAN-A01: Installation/Software/ND-211160/TOOLCHAIN.md | - | not known | P58 | - |
| LED-NEW:DOM | 2 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P19 | round 2 had SYSTEM |
| LINKER-B01:DOM | 2 | SYSTEM | product document writes (SYSTEM)LINKER-B01: Installation/Software/ND-211224/TOOLCHAIN.md | - | not known | P59 | - |
| MAC-1415C:PROG | 2 | BPUN-FILES | product document writes (BPUN-FILES)MAC-1415C: Installation/OS/SINTRAN-BOOT-AND-MODE-FILES-GUIDE.md; versions seen: SYSTEM(K) | - | not known | P50 | round 2 had SYSTEM |
| MAC-1628C:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 15; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P21 | - |
| MACM-1718L:BPUN | 2 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P72 | round 2 had SYSTEM |
| NC-A06:DOM | 2 | SYSTEM | product document writes (SYSTEM)NC-A06: Installation/Software/ND-211149/TOOLCHAIN.md | - | not known | P22 | - |
| ND-500-MON-J:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P70 | - |
| NPL-1896D:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P50 | - |
| NRL-1935L:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| PLANC-100-A-I01:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 13; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | SYSTEM/HENT-MODE-C3.MODE on HDD/c3-k-bd-files.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT PLANC-100-I01 (SYSTEM)PLANC-100-A-I01,XPLANC1` | yes: made a reentrant subsystem by that line | P75 | - |
| PLANC-100-B-I01:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | SYSTEM/HENT-MODE-C3.MODE on HDD/c3-k-bd-files.img (SINTRAN K): `@LOAD-REENTRANT-SEGMENT (SYSTEM)PLANC-100-B-I01,XPLANC2` | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P75 | - |
| PLANC-100-C:PROG | 2 | SYSTEM | SINTRAN L disc(s): SYSTEM on 3; versions seen: SYSTEM(L) | - | not known | P75 | - |
| PLANC-500-G00:DOM | 2 | SYSTEM | product document writes (SYSTEM)PLANC-500-G00: Installation/Software/ND-210310/TOOLCHAIN.md | - | not known | P76 | - |
| PLANC-GEN-A00:PROG | 2 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P33 | round 2 had SYSTEM |
| ISAM-INTER-G:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P44 | round 2 had BPUN-FILES |
| ISAM-SERVICE-G:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P44 | round 2 had BPUN-FILES |
| NOTIS-TF-NO-L00:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P89 | - |
| NOTIS-TF-SWE-K:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: BPUN-FILES(L), BPUN-FILES(M) | SYSTEM/WP-DUMP-K.MODE on HDD/BIGDISK0-L.IMG (SINTRAN L): `@DUMP-REENTRANT,NOTIS-TF-SWE-K,-1,-1,(BPUN-FILES)NOTIS-TF-SWE-K:BPUN` | yes: made a reentrant subsystem by that line | P89 | - |
| SIB2-LOOKLOG-D:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P37 | round 2 had BPUN-FILES |
| WP-EDITOR-K:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| WP-MAIN-NO-L00:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P89 | - |
| WP-MAIN-SWE-K:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: BPUN-FILES(L), BPUN-FILES(M) | SYSTEM/WP-DUMP-K.MODE on HDD/BIGDISK0-L.IMG (SINTRAN L): `@DUMP-REENTRANT,NOTIS-WP-SWE-K,0,1,(BPUN-FILES)WP-MAIN-SWE-K:BPUN`; SYSTEM/X-COM-1.MODE on cv/BD.IMG (SINTRAN L): `@DUMP-REENTRANT,NOTIS-WP-SWE-K,0,1,(BPUN-FILES)WP-MAIN-SWE-K:BPUN` | yes: made a reentrant subsystem by that line | P89 | - |
| WP-PRINT-K:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: BPUN-FILES(L), BPUN-FILES(M) | - | not known | P89 | - |
| DOC-IN-S5-C05:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | - | not known | P89 | - |
| SIB2-DBCONV-F02:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@CC @DUMP-PROGRAM-REENTRANT SIB2-DBCONV-F    (DIALOG-SYS)SIB2-DBCONV-F02` | yes: made a reentrant subsystem by that line | P45 | - |
| SIB2-DBM-500-F04:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT SIB2-DBM-500-F   (DIALOG-SYS)SIB2-DBM-500-F04` | yes: made a reentrant subsystem by that line | P89 | - |
| SIB2-DPA-F00:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@CC @DUMP-PROGRAM-REENTRANT SIB2-DPA-F       (DIALOG-SYS)SIB2-DPA-F00` | yes: made a reentrant subsystem by that line | P45 | - |
| SIB2-DRL-500-F02:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT SIB2-DRL-500-F   (DIALOG-SYS)SIB2-DRL-500-F02` | yes: made a reentrant subsystem by that line | P89 | - |
| SIB2-LOOKLOG-F00:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@CC @DUMP-PROGRAM-REENTRANT SIB2-LOOKLOG-F   (DIALOG-SYS)SIB2-LOOKLOG-F00` | yes: made a reentrant subsystem by that line | P45 | - |
| SIBAS-SERV-F02:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT SIBAS-SERVICE-F  (DIALOG-SYS)SIBAS-SERV-F02` | yes: made a reentrant subsystem by that line | P45 | - |
| SIBINTER-F00:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | SYSTEM/HENT-MODE.MODE on HDD/HD00_imaged.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT SIBINTER-F       (DIALOG-SYS)SIBINTER-F00` | yes: made a reentrant subsystem by that line | P45 | - |
| UNIQ-CONV-C06:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | - | not known | P89 | - |
| UNIQ-IN-S5-C06:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | - | not known | P89 | - |
| XTRA-IN-S5-C06:PROG | 3 | DIALOG-SYS | no L disc holds it; SINTRAN K disc(s): DIALOG-SYS on 5; versions seen: DIALOG-SYS(K) | - | not known | P89 | - |
| ID-MS-500-B03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: DOMAIN-USER(K) | - | not known | P89 | - |
| DS-SUBSTITUTE:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: ND-OPERATIONS(K), NOTIS(K) | - | not known | P68 | - |
| ID-SERVICE-B03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: DOMAIN-USER(K), ND-OPERATIONS(K), NOTIS(K) | - | not known | P89 | - |
| DS-BS-500-D03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-DS-500-D03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| TF-LIB-COMPRESS:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K), SYSTEM(L) | - | not known | P29 | - |
| BG-PR0-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 110 PREN0C = (SYSTEM)BG-PR0-EN-C04 | not known | P55 | - |
| BG-PR1-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 111 PREN1C = (SYSTEM)BG-PR1-EN-C04 | not known | P55 | - |
| BG-PR2-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 112 PREN2C = (SYSTEM)BG-PR2-EN-C04 | not known | P55 | - |
| BG-PR3-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 113 PREN3C = (SYSTEM)BG-PR3-EN-C04 | not known | P55 | - |
| BG-RAST-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 114 BGRASTC = (SYSTEM)BG-RAST-C04 | not known | P55 | - |
| BG-UI0-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 107 BGEN0C = (SYSTEM)BG-UI0-EN-C04 | not known | P55 | - |
| BG-UI1-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 108 BGEN1C = (SYSTEM)BG-UI1-EN-C04 | not known | P55 | - |
| BG-UI2-EN-C04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 109 BGEN2C = (SYSTEM)BG-UI2-EN-C04 | not known | P55 | - |
| DS-BACKUP-NO-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 123 BAMAIN = (SYSTEM)DS-BACKUP-NO-D04 | not known | P89 | - |
| DS-BACKUP-SW-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/DS-LOAD-SW-D04.MODE on HDD/MacDisk.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT DS-BACKUP (notis)DS-BACKUP-sw-d04 BAMAIN` | yes: made a reentrant subsystem by that line | P89 | - |
| DS-BDSEG-D04:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-BSSEG-D04:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-DDSEG-D04:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-DSSEG-D04:BPUN | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-SEG1-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/DS-LOAD-SW-D04.MODE on HDD/MacDisk.img (SINTRAN K): `@LOAD-REENTRANT-SEGMENT (notis)DS-SEG1-d04 DS1D`; sintranx SEGMENTS.JSON 119 DS1D = (SYSTEM)DS-SEG1-D04 | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | - |
| DS-SEG2-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/DS-LOAD-SW-D04.MODE on HDD/MacDisk.img (SINTRAN K): `@LOAD-REENTRANT-SEGMENT (notis)DS-SEG2-d04 DS2D`; sintranx SEGMENTS.JSON 120 DS2D = (SYSTEM)DS-SEG2-D04 | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | - |
| DS-SERVICE-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-SUPPORT-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| DS-XCOM-A06:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P89 | - |
| ID-SETLNG-1-B03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| ID-TSSERVER-B03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| ID-USSERVER-B03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| ID-UTIL-B04N:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 125 ID2B = (SYSTEM)ID-UTIL-B04N | not known | P89 | - |
| INST-TABLES-G02:PROG | 3 | DDBTABLES | SINTRAN L disc(s): DDBTABLES on 1; versions seen: DDBTABLES(L) | - | not known | P89 | round 2 had SYSTEM |
| INST-WP-100-M04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P29 | - |
| INSTALL-WP-100-L:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P89 | - |
| IR-DB-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-EDIT-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-MAIN-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-SERO-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-SERVICE-B:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P89 | - |
| IR-SERVICE-SW-G3:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-SPADOK-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-START-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| IR-UPDATE-B:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P89 | - |
| IR-UPDATE-SW-G03:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P89 | - |
| ISAM-INTER-K01:PROG | 3 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P44 | - |
| ISAM-SERVICE-K02:PROG | 3 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P44 | - |
| NOTIS-BG-SW-B02:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | - | not known | P55 | - |
| NOTIS-CALC-B00:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: SYSTEM(L) | - | not known | P65 | - |
| NOTIS-DS-NO-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 121 DSD = (SYSTEM)NOTIS-DS-NO-D04 | not known | P65 | - |
| NOTIS-DS-SW-D04:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/DS-LOAD-SW-D04.MODE on HDD/MacDisk.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT NOTIS-DS (notis)NOTIS-DS-sw-d04 DSD` | yes: made a reentrant subsystem by that line | P89 | - |
| NOTIS-ID-B06N:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 124 ID1B = (SYSTEM)NOTIS-ID-B06N | not known | P89 | - |
| NOTIS-TF-EN-M05:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 92 TFENM = (SYSTEM)NOTIS-TF-EN-M05 | not known | P62 | - |
| NOTIS-TF-NO-M08:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 91 TFNOM = (SYSTEM)NOTIS-TF-NO-M08 | not known | P89 | - |
| NOTIS-TF-NO-MM06:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: SYSTEM(L) | - | not known | P89 | - |
| NOTS-SERVICE-C01:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| SIB2-DATA-F02:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P45 | round 2 had SYSTEM |
| SIB2-DBM-100-F02:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P45 | round 2 had SYSTEM |
| SIB2-DBM-D:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P37 | round 2 had SYSTEM |
| SIB2-DRL-A-F02:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P45 | round 2 had SYSTEM |
| SIB2-DRL-B-F02:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P45 | round 2 had SYSTEM |
| SIB2-DRL-D:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P37 | round 2 had SYSTEM |
| SIB2-PROG-F02:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P45 | round 2 had SYSTEM |
| SIB2-SCHEMAS-D:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P37 | round 2 had SYSTEM |
| SIBAS-SERV-MH-D:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P37 | round 2 had SYSTEM |
| SIBINTER-MH:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P37 | round 2 had SYSTEM |
| SIBTEST-MAINT:PROG | 3 | SIBAS-TEST | no L disc holds it; SINTRAN K disc(s): SIBAS-TEST on 5; versions seen: SIBAS-TEST(K) | - | not known | P89 | round 2 had SYSTEM |
| TEXT-CONVERT:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TEXT-SYS-IN:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P56 | round 2 had SYSTEM |
| TF-MAIN-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 106 TFMAINN = (SYSTEM)TF-MAIN-N09 | not known | P89 | - |
| TF-UTIL-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 104 TFUTILN = (SYSTEM)TF-UTIL-N09 | not known | P89 | - |
| UNIQ-IN-S1-C06:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| VTM-COMPOUND-A-C:PROG | 3 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P64 | - |
| VTM-COMPOUND-D-C:PROG | 3 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P64 | - |
| VTM-SEGMENT-E-D:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| VTM-SEGMENT-N-D:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| VTM-SEGMENT:BPUN | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| WP-CMD-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 100 WPCMDN = (SYSTEM)WP-CMD-N09 | not known | P89 | - |
| WP-EDITOR-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 99 WPEDITN = (SYSTEM)WP-EDITOR-N09 | not known | P89 | - |
| WP-HYPH-M08:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 94 WPHYPHM = (SYSTEM)WP-HYPH-M08 | not known | P89 | - |
| WP-INST-100-N08:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | - | not known | P28 | - |
| WP-IO-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 102 WPION = (SYSTEM)WP-IO-N09 | not known | P89 | - |
| WP-MAIN-EN-M05:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 90 WPENM = (SYSTEM)WP-MAIN-EN-M05 | not known | P62 | - |
| WP-MAIN-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 105 WPMAINN = (SYSTEM)WP-MAIN-N09 | not known | P89 | - |
| WP-MAIN-NO-M08:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 143 WPNOM = (SYSTEM)WP-MAIN-NO-M08 | not known | P65 | - |
| WP-N-TO-M-N05:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: SYSTEM(K) | - | not known | P89 | - |
| WP-OUT-TO-S-N05:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: SYSTEM(K) | - | not known | P89 | - |
| WP-PRINT-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 98 WPPRINN = (SYSTEM)WP-PRINT-N09 | not known | P89 | - |
| WP-PRM-M08:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 93 WPPRMM = (SYSTEM)WP-PRM-M08 | not known | P89 | - |
| WP-RES-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 101 WPRESN = (SYSTEM)WP-RES-N09 | not known | P89 | - |
| WP-SPOL-N09:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 103 WPSPOLN = (SYSTEM)WP-SPOL-N09 | not known | P89 | - |
| WP-UTIL-M08:PROG | 3 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set) | sintranx SEGMENTS.JSON 95 WPUTILM = (SYSTEM)WP-UTIL-M08 | not known | P89 | - |
| XTRA-IN-S1-C06:PROG | 3 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| INSTALL-TABLES:PROG | 3 | VTM-COMPOUND | SINTRAN L disc(s): VTM-COMPOUND on 1; versions seen: VTM-COMPOUND(L) | - | not known | P51 | - |
| VTM-COMPOUND-G03:PROG | 3 | VTM-COMPOUND | SINTRAN L disc(s): VTM-COMPOUND on 1; versions seen: VTM-COMPOUND(L) | - | not known | P88 | - |
| ADVENTURE-RAW:PROG | 4 | ADV-ENG | SINTRAN L disc(s): ADV-ENG on 1; versions seen: ADV-ENG(L) | - | not known | P89 | round 2 had GAMES |
| ADVENTURE:PROG | 4 | ADV-ENG | SINTRAN L disc(s): ADV-ENG on 1; versions seen: ADV-ENG(L) | - | not known | P14 | round 2 had GAMES |
| BACKGAMMON:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| BONDESJAKK:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| BREAKOUT:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| CASTLE:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| DIGGER-32-NO:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| DIGGER-48-NO:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| DUNGEON:PROG | 4 | GAMES | only on images with no SINTRAN segment table: GAMES on 2, NILS-M-NILSSEN on 1 | - | not known | P89 | - |
| FIDO-32-NO:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| FIDO-48-NO:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| FYR-LAUS:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| KALENDER:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| LABYRINT:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| LIST-RANKING:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| MACMAN-32-NO:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| MACMAN-48-NO:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| MASTERMIND-32-NO:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| MASTERMIND-48-NO:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| ORM:PROG | 4 | NO-GA | SINTRAN L disc(s): NO-GA on 2; versions seen: GAMES(K), NO-GA(L), NO-GA(M) | - | not known | P89 | round 2 had GAMES |
| SKATTEJAKT:PROG | 4 | GAMES | SINTRAN L disc(s): ADV-ENG on 1, GAMES on 1; versions seen: ADV-ENG(L), GAMES(L) | - | not known | P89 | L discs differ: ADV-ENG, GAMES |
| SPILL-32:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| SVHA-ADVENTURE:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| TERRANOVA-32-NO:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| TRON-32-NO:PROG | 4 | GAMES | no L disc holds it; SINTRAN K disc(s): GAMES on 5; versions seen: GAMES(K) | - | not known | P89 | - |
| XKATTEJAKT:PROG | 4 | GAMES | SINTRAN L disc(s): GAMES on 1; versions seen: GAMES(L) | - | not known | P89 | - |
| TPE-MON-100-B01:BPUN | 5 | TPE-USER | owner 2026-12-13; versions seen: CVS(L) | - | not known | P78 | round 2 had BPUN-FILES |
| KERMIT:PROG | 5 | KERMIT | SINTRAN L disc(s): KERMIT on 2, KERMIT8 on 1; versions seen: KERMIT(K), KERMIT(L), KERMIT(M), KERMIT8(L) | - | not known | P85 | L discs differ: KERMIT, KERMIT8 |
| MINTAN:PROG | 5 | MAG-TAPE | no L disc holds it; SINTRAN K disc(s): MAG-TAPE on 5, N500-USER-TEST on 5; versions seen: MAG-TAPE(K), N500-USER-TEST(K) | - | not known | P89 | K discs differ: MAG-TAPE, N500-USER-TEST |
| OE-REGIST-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEA-AREAS-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | ND-OPERATIONS/OE-LOAD-NO.MODE on HDD/HD00_imaged.img (SINTRAN K): `@dump-program-reentrant OEa-areas-A (nd-operations)OEa-areas-A00`; ND-OPERATIONS/OE-LOAD.MODE on HDD/MacDisk.img (SINTRAN K): `@dump-program-reentrant OEa-areas-A (nd-operations)OEa-areas-A00` | yes: made a reentrant subsystem by that line | P89 | - |
| OEB-BCKUP-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEC-EDIT-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEC-MAIN-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEC-SERVER-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEF-FUNCT-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEP-PERFO-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OES-MAIN-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OES-NEXT-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| OEV-VERIF-A00:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 14; versions seen: ND-OPERATIONS(K) | - | not known | P89 | - |
| START-OSEBERG:PROG | 5 | RT | SINTRAN L disc(s): RT on 12; versions seen: RT(K), RT(L), RT(M) | - | not known | P89 | - |
| 100-ERRCOR-2339B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| 1158-SIMPL-2219A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| 210636C00-IN-EN:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P52 | round 2 had SYSTEM |
| 210733C00-IN:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P54 | round 2 had SYSTEM |
| ACC-CONV-203904A:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| ACC-S-32-203900A:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| ACC-S-48-203899B:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| AD-PROD-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| AIM:PROG | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| BA-SEG1-D04:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/DS-LOAD-SW-D04.MODE on HDD/MacDisk.img (SINTRAN K): `@LOAD-REENTRANT-SEGMENT (notis)BA-SEG1-d04 BA1D`; sintranx SEGMENTS.JSON 122 BA1D = (SYSTEM)BA-SEG1-D04 | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | - |
| BEREGNING:PROG | 5 | BRF | no L disc holds it; SINTRAN K disc(s): BRF on 5, PILOT on 5; versions seen: BRF(K), PILOT(K) | - | not known | P23 | K discs differ: BRF, PILOT; round 2 had SYSTEM |
| BIG-RAND-1876C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| BIGFUNC-1824I:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| BIMS-1871C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| CACHE-2063D:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| CARDR-1642A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| CAT:PROG | 5 | RONNY | SINTRAN L disc(s): RONNY on 1; versions seen: RONNY(L), RONNY(M) | - | not known | P43 | round 2 had SYSTEM |
| CHATA-1832A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| CLEAR-DEVICE:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P78 | round 2 had SYSTEM |
| CODPRO:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| CONFI-INV-1672N:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| CONFIGURATIO-C08:BPUN | 5 | RONNY | SINTRAN L disc(s): BPUN-FILES on 1, EMULATOR on 1, RONNY on 1; versions seen: BPUN-FILES(L), EMULATOR(L), RONNY(L), RONNY(M) | - | not known | P89 | L discs differ: BPUN-FILES, EMULATOR, RONNY; round 2 had SYSTEM |
| CONO:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P89 | round 2 had SYSTEM |
| CPU-TYPE:PROG | 5 | SYSTEM | only on images with no SINTRAN segment table: SYSTEM on 2 | - | not known | P23 | - |
| CVS:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| DACBM:PROG | 5 | CVS | SINTRAN L disc(s): CVS on 11; versions seen: CVS(L) | - | not known | P89 | round 2 had SYSTEM |
| DATABASE-GENERAT:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| DB-GRAFS:BPUN | 5 | LASSE | only on images with no SINTRAN segment table: LASSE on 1 | - | not known | P89 | round 2 had SYSTEM |
| DB-SEGMENT-D:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| DCON:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P89 | round 2 had SYSTEM |
| DESCRIBE-PG-K03:PROG | 5 | MAINTENANCE-NTX | only on images with no SINTRAN segment table: MAINTENANCE-NTX on 1 | - | not known | P89 | round 2 had SYSTEM |
| DEVTEST:PROG | 5 | NT-NETADM | SINTRAN L disc(s): NT-NETADM on 11; versions seen: NT-NETADM(L) | - | not known | P89 | round 2 had SYSTEM |
| DIMS-1453F:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| DISC-TEMA-E:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| DRAW-PDRIVER-B04:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: SYSTEM(K) | - | not known | P57 | - |
| DRAW0-B04:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 115 NDR0B = (SYSTEM)DRAW0-B04 | not known | P57 | - |
| DRAW1-B04:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 116 NDR1B = (SYSTEM)DRAW1-B04 | not known | P57 | - |
| DRAW2-B04:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 117 NDR2B = (SYSTEM)DRAW2-B04 | not known | P57 | - |
| DRAW3-B04:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | sintranx SEGMENTS.JSON 118 NDR3B = (SYSTEM)DRAW3-B04 | not known | P57 | - |
| DRUMS-1297A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| DS1172-2282C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| DSERV-1395A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| ECCTEST-2224B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| ECHOMA:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 1; versions seen: SYSTEM(M) | - | not known | P89 | - |
| ECHOPL:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 1; versions seen: SYSTEM(M) | - | not known | P86 | - |
| ECHOUD:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 1; versions seen: SYSTEM(M) | - | not known | P89 | - |
| ER-S3WD-LOG-D01:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 5; versions seen: SYSTEM(M) | - | not known | P86 | - |
| ER-S3WD-MANA-D01:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 5; versions seen: SYSTEM(M) | - | not known | P86 | - |
| ERRCOR-2112A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| ES-PICT-2216A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| EXTEN-ONE-1519B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| FILE-COMPARE:DOM | 5 | SYSTEM | product document writes (SYSTEM)FILE-COMPARE: Installation/Software/ND-FILE-COMPARE/TOOLCHAIN.md | - | not known | P13 | - |
| FILE-EXTRACT:PROG | 5 | CVS | SINTRAN L disc(s): CVS on 11, SYSTEM on 1; versions seen: CVS(L), SYSTEM(L) | - | not known | P89 | L discs differ: CVS, SYSTEM; round 2 had SYSTEM |
| FILE-HANDLER-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P38 | round 2 had SYSTEM |
| FILE-PATCHER:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN K disc(s): SYSTEM on 9; versions seen: SYSTEM(K) | - | not known | P89 | - |
| FILE-TEST-32:PROG | 5 | SYSTEM | only on images with no SINTRAN segment table: SYSTEM on 1 | - | not known | P89 | - |
| FILE-TEST-48:PROG | 5 | SYSTEM | only on images with no SINTRAN segment table: SYSTEM on 1 | - | not known | P89 | - |
| FILE-TEST-H:PROG | 5 | SYSTEM | only on images with no SINTRAN segment table: SYSTEM on 2 | - | not known | P89 | - |
| FIND-FILE:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 3; versions seen: SYSTEM(K), SYSTEM(L) | - | not known | P89 | - |
| FINGER:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 1; versions seen: SYSTEM(M) | - | not known | P77 | - |
| FL-LOOPS-1996A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| FLOATING-1529D:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| FLOTE:PROG | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| FONTLOAD:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN K disc(s): SYSTEM on 9; versions seen: SYSTEM(K) | - | not known | P89 | - |
| FOUR-CH-1418E:BPUN | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| FS:BPUN | 5 | RONNY | SINTRAN L disc(s): BPUN-FILES on 1, RONNY on 1; versions seen: BPUN-FILES(L), RONNY(L), RONNY(M) | - | not known | P9 | L discs differ: BPUN-FILES, RONNY; round 2 had SYSTEM |
| GRAFS:BPUN | 5 | LASSE | only on images with no SINTRAN segment table: LASSE on 1 | LASSE/DUMP-GRAFS.MODE on Frode/GRAFS Norsk versjon/GRAFS-1, Norsk versjon, 5-5-81.img (SINTRAN None): `@RT-LOADER GRAFS` | no: RT program (RT-LOADER line) | P89 | round 2 had SYSTEM |
| GREMS-2231G:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| GREP:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN K disc(s): SYSTEM on 3; versions seen: SYSTEM(K) | - | not known | P17 | - |
| HDLC-2-2370A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| HDLC-MEGALINK-B:BPUN | 5 | RONNY | no L disc holds it; SINTRAN M disc(s): RONNY on 2; versions seen: RONNY(M) | - | not known | P89 | round 2 had SYSTEM |
| HPMAG-1523C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| IDB-SIMULATOR:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| IDB-XREF:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| IN-CONV-XX-A03:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| IN-HUFFMAN-D00:PROG | 5 | NFS | no L disc holds it; SINTRAN M disc(s): NFS on 1; versions seen: NFS(M) | - | not known | P89 | round 2 had SYSTEM |
| IN-LINK-XX-B01:PROG | 5 | FLOPPY-USER | product document writes (FLOPPY-USER)IN-LINK-XX-B01: Installation/Software/ND-211224/TOOLCHAIN.md | - | not known | P59 | round 2 had SYSTEM |
| IN-NLL-XX-H02:PROG | 5 | SYSTEM | product document writes (SYSTEM)IN-NLL-XX-H02: Installation/INSTALL-ND-LINKAGE-LOADER-AND-BACKUP-SYSTEM.md | - | not known | P59 | - |
| INDX:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P89 | round 2 had SYSTEM |
| INIT-DATA:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P79 | round 2 had SYSTEM |
| INST-BASY-I05:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P49 | round 2 had SYSTEM |
| INST-BG-500-C02:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P66 | round 2 had SYSTEM |
| INST-ENCRYPT-A01:PROG | 5 | IMAGES | SINTRAN L disc(s): IMAGES on 1; versions seen: IMAGES(L) | - | not known | P65 | round 2 had SYSTEM |
| INSTALL-DS-D:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P68 | round 2 had SYSTEM |
| INSTALL-FH-C01:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P38 | round 2 had SYSTEM |
| INSTALL-GAMES-NO:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| INSTALL-TLX-B01:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P41 | round 2 had SYSTEM |
| INSTALL-UNIQ:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P53 | round 2 had SYSTEM |
| INSTRUCTION-B:BPUN | 5 | EMULATOR | SINTRAN L disc(s): BPUN-FILES on 1, EMULATOR on 1; versions seen: BPUN-FILES(L), EMULATOR(L) | - | not known | P89 | L discs differ: BPUN-FILES, EMULATOR; round 2 had SYSTEM |
| INTER-T-2233A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| INVADERS:PROG | 5 | GAMES | only on images with no SINTRAN segment table: GAMES on 1 | - | not known | P89 | round 2 had SYSTEM |
| J:PROG | 5 | CVS | SINTRAN L disc(s): CVS on 11; versions seen: CVS(L) | - | not known | P27 | round 2 had SYSTEM |
| JEC-B00:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P85 | - |
| K2:PROG | 5 | KERMIT | no L disc holds it; SINTRAN K disc(s): KERMIT on 1; versions seen: KERMIT(K) | - | not known | P24 | round 2 had SYSTEM |
| LIMERICKS:PROG | 5 | GAMES | only on images with no SINTRAN segment table: GAMES on 1, NILS-M-NILSSEN on 1 | - | not known | P89 | round 2 had SYSTEM |
| LINKAGE-LOAD-H02:DOM | 5 | DOMAIN-USER | product document writes (DOMAIN-USER)LINKAGE-LOAD-H02: Installation/INSTALL-ND-LINKAGE-LOADER-AND-BACKUP-SYSTEM.md | - | not known | P19 | round 2 had SYSTEM |
| LIST-ALL-FILES:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 13; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| LOOK-AT-IDB:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| LP-TEST-1878D:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| MAIN-GRAFS:BPUN | 5 | LASSE | only on images with no SINTRAN segment table: LASSE on 1 | - | not known | P89 | round 2 had SYSTEM |
| MAIN-SEGMENT-D:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| MAKE-DUNGEON:PROG | 5 | NILS-M-NILSSEN | only on images with no SINTRAN segment table: NILS-M-NILSSEN on 1 | - | not known | P89 | round 2 had SYSTEM |
| MAKEDRL-F02:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P45 | round 2 had SYSTEM |
| MATCH-IDB:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| MELD-CONF-BITMSK:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| MELD-LINKER:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| MEMORY-C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| MEMTOF-2326A:BPUN | 5 | BPUN | SINTRAN L disc(s): BPUN on 1; versions seen: BPUN(L) | - | not known | P89 | round 2 had SYSTEM |
| MEMTOF:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P80 | round 2 had SYSTEM |
| MERO:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P89 | round 2 had SYSTEM |
| MINI-LOAD-H00:BPUN | 5 | UTILITY | SINTRAN L disc(s): UTIL-2 on 1, UTILITY on 12; versions seen: UTIL-2(L), UTILITY(K), UTILITY(L), UTILITY(M) | - | not known | P89 | L discs differ: UTIL-2, UTILITY; round 2 had SYSTEM |
| MON321:PROG | 5 | CVS | SINTRAN L disc(s): CVS on 11; versions seen: CVS(L) | - | not known | P89 | round 2 had SYSTEM |
| MOVER-1863C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| MTXT:PROG | 5 | GRAFS-USER | only on images with no SINTRAN segment table: GRAFS-USER on 1 | - | not known | P89 | round 2 had SYSTEM |
| MULTI-1820P:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| MULTI-FUNCTION:PROG | 5 | SYSTEM | only on images with no SINTRAN segment table: SYSTEM on 4 | - | not known | P20 | - |
| NCALC-S1-SW-D03:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/NCALC-DMP-SW-D03.MODE on HDD/MacDisk.img (SINTRAN K): `@DUMP-PROGRAM-REENTRANT NOTIS-CALC-SW-D03 (NOTIS)NCALC-S1-SW-D03:PROG NC1SWD` | yes: made a reentrant subsystem by that line | P89 | - |
| NCALC-S2-SW-D03:PROG | 5 | NOTIS (waits for owner) | NOTIS: one release and one language to be chosen by the owner (no complete English set); versions seen: NOTIS(K) | NOTIS/NCALC-DMP-SW-D03.MODE on HDD/MacDisk.img (SINTRAN K): `@LOAD-REENTRANT-SEGMENT (NOTIS)NCALC-S2-SW-D03:PROG NC2SWD` | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | - |
| ND500-MONITOR:BPUN | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 10; versions seen: SYSTEM(M) | - | not known | P89 | - |
| NEW-SYSTEM:PROG | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P86 | round 2 had SYSTEM |
| NEW-USER-F05:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN K disc(s): SYSTEM on 5; versions seen: SYSTEM(K) | - | not known | P89 | - |
| NEW:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 13; versions seen: SYSTEM(K), SYSTEM(L) | - | not known | P29 | - |
| NFS-FSTAD-A00:PROG | 5 | NFS | no L disc holds it; SINTRAN M disc(s): NFS on 1; versions seen: NFS(M) | - | not known | P89 | round 2 had SYSTEM |
| NFS-PLACE-FS-A00:PROG | 5 | NFS | no L disc holds it; SINTRAN M disc(s): NFS on 1; versions seen: NFS(M) | - | not known | P89 | round 2 had SYSTEM |
| NFS-PLACE-PC-A00:PROG | 5 | NFS | no L disc holds it; SINTRAN M disc(s): NFS on 1; versions seen: NFS(M) | - | not known | P89 | round 2 had SYSTEM |
| NFS-PLACE-PM-A00:PROG | 5 | NFS | no L disc holds it; SINTRAN M disc(s): NFS on 1; versions seen: NFS(M) | - | not known | P89 | round 2 had SYSTEM |
| NMN-INSTALL:PROG | 5 | NILS-M-NILSSEN | only on images with no SINTRAN segment table: NILS-M-NILSSEN on 1 | - | not known | P89 | round 2 had SYSTEM |
| NORA-FRANZ-LINK:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| NORA-LINKER:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| ONE-CHECK-1192A:BPUN | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| OR-ADUTILITY-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P52 | round 2 had SYSTEM |
| OR-COMMAND-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| OR-DISPLAY-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| OR-EDITOR-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P52 | round 2 had SYSTEM |
| OR-INVEDIT-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P54 | round 2 had SYSTEM |
| OR-JULIE-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| OR-MAIN-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P54 | round 2 had SYSTEM |
| OR-MAIN-EN-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P52 | round 2 had SYSTEM |
| OR-UTILITY-C00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P52 | round 2 had SYSTEM |
| P-BACKUP-25I:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| P-BACKUP-SERV-I:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| PAGING-B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| PARAL-BYTE-1942C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| PASCAN-2226A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| PC-LINK:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P64 | - |
| PFAIL-12-1940B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| PFAIL-1355G:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| PG-BATCH-1-K66:PROG | 5 | RELEASE-NTX | only on images with no SINTRAN segment table: RELEASE-NTX on 1 | sintranx SEGMENTS.JSON 128 PGBATC1 = (SYSTEM)PG-BATCH-1-K66 | not known | P89 | round 2 had SYSTEM |
| PG-BATCH-2-K66:PROG | 5 | RELEASE-NTX | only on images with no SINTRAN segment table: RELEASE-NTX on 1 | sintranx SEGMENTS.JSON 129 PGBATC2 = (SYSTEM)PG-BATCH-2-K66 | not known | P89 | round 2 had SYSTEM |
| PG-BATCH-3-K66:PROG | 5 | RELEASE-NTX | only on images with no SINTRAN segment table: RELEASE-NTX on 1 | sintranx SEGMENTS.JSON 130 PGBATC3 = (SYSTEM)PG-BATCH-3-K66 | not known | P89 | round 2 had SYSTEM |
| PG-EDITOR-K66:PROG | 5 | RELEASE-NTX | product document writes (RELEASE-NTX)PG-EDITOR-K66: Installation/Software/ND-210260/README.md | sintranx SEGMENTS.JSON 131 PGEDITO = (SYSTEM)PG-EDITOR-K66 | not known | P47 | round 2 had SYSTEM |
| PG-JULIE-K66:PROG | 5 | RELEASE-NTX | only on images with no SINTRAN segment table: RELEASE-NTX on 1 | sintranx SEGMENTS.JSON 133 PGJULIE = (SYSTEM)PG-JULIE-K66 | not known | P89 | round 2 had SYSTEM |
| PG-MAIN-NO-K66:PROG | 5 | RELEASE-NTX | product document writes (RELEASE-NTX)PG-MAIN-NO-K66: Installation/Software/ND-210260/README.md | - | not known | P47 | round 2 had SYSTEM |
| PG-PAGINATE-K66:PROG | 5 | RELEASE-NTX | product document writes (RELEASE-NTX)PG-PAGINATE-K66: Installation/Software/ND-210260/README.md | sintranx SEGMENTS.JSON 134 PGPAGIN = (SYSTEM)PG-PAGINATE-K66 | not known | P47 | round 2 had SYSTEM |
| PG-UTILITY-K66:PROG | 5 | RELEASE-NTX | only on images with no SINTRAN segment table: RELEASE-NTX on 1 | sintranx SEGMENTS.JSON 132 PGUTILI = (SYSTEM)PG-UTILITY-K66 | not known | P89 | round 2 had SYSTEM |
| PICASSO-COMPILER:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P74 | round 2 had SYSTEM |
| PICASSO-LINKER:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-01:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-02:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-03:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-04:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-05:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-06:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-07:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-08:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-09:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-11:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-12:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PICDISP-22:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| PREP2B:PROG | 5 | CVS | SINTRAN L disc(s): CVS on 11; versions seen: CVS(L) | - | not known | P89 | round 2 had SYSTEM |
| PROCES-PAN-1865A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| REGISTER-PG-K01:PROG | 5 | MAINTENANCE-NTX | only on images with no SINTRAN segment table: MAINTENANCE-NTX on 1 | - | not known | P89 | round 2 had SYSTEM |
| RGCHK-1543D:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| RONNY:BPUN | 5 | SYSTEM | no L disc holds it; SINTRAN M disc(s): SYSTEM on 1; versions seen: SYSTEM(M) | - | not known | P50 | - |
| RTC-12-1902B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| RTC:BPUN | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P61 | round 2 had SYSTEM |
| S1172-2235C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| S3CFG-COPY:PROG | 5 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P89 | round 2 had SYSTEM |
| SCREEN-COPY-K:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P25 | round 2 had SYSTEM |
| SERVER-ADM:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| SERVICE-PICDISP:PROG | 5 | OTS-PICASSO | SINTRAN L disc(s): OTS-PICASSO on 11; versions seen: OTS-PICASSO(L) | - | not known | P89 | round 2 had SYSTEM |
| SIMPLE-MAIN:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P89 | - |
| SMALL-RAND-2448A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| SNPCAL:PROG | 5 | FLOPPY-USER | SINTRAN L disc(s): FLOPPY-USER on 1; versions seen: FLOPPY-USER(L) | - | not known | P89 | round 2 had SYSTEM |
| SORT-MERGE:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(L) | - | not known | P83 | - |
| SPILL-48:PROG | 5 | NO-GA | SINTRAN L disc(s): NO-GA on 1; versions seen: NO-GA(L) | - | not known | P89 | round 2 had SYSTEM |
| SSY-MAIN-A05:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 9; versions seen: ND-OPERATIONS(K) | ND-OPERATIONS/SPRINT-LOAD.MODE on HDD/MacDisk.img (SINTRAN K): `@dump-program-reentrant SPRINT-ssy,(ND-OPERATIONS)ssy-main-A05,ssymain` | yes: made a reentrant subsystem by that line | P89 | round 2 had SYSTEM |
| SSY-PSHA-A05:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 9; versions seen: ND-OPERATIONS(K) | ND-OPERATIONS/SPRINT-LOAD.MODE on HDD/MacDisk.img (SINTRAN K): `@load-reentrant-segment (ND-OPERATIONS)ssy-psha-A05,ssy1prm` | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | round 2 had SYSTEM |
| SSY-SECO-A05:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 9; versions seen: ND-OPERATIONS(K) | ND-OPERATIONS/SPRINT-LOAD.MODE on HDD/MacDisk.img (SINTRAN K): `@load-reentrant-segment (ND-OPERATIONS)ssy-seco-A05:prog,ssyseco` | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | round 2 had SYSTEM |
| SSY-SERVER-A05:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 9; versions seen: ND-OPERATIONS(K) | - | not known | P89 | round 2 had SYSTEM |
| STAR-TREK:PROG | 5 | NILS-M-NILSSEN | only on images with no SINTRAN segment table: NILS-M-NILSSEN on 1 | - | not known | P89 | round 2 had SYSTEM |
| STC-RUNNER-2410B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| STC-TEST-2411E:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| STIN-CONFIG:PROG | 5 | NT-START | SINTRAN L disc(s): NT-START on 11; versions seen: NT-START(L) | - | not known | P89 | round 2 had SYSTEM |
| STOP-OSEBERG:PROG | 5 | RT | SINTRAN L disc(s): RT on 12; versions seen: RT(K), RT(L), RT(M) | - | not known | P89 | round 2 had SYSTEM |
| SUPER-RAND-2222C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P63 | round 2 had SYSTEM |
| SYNC-MODEM-A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| SYSTEM-CONFIG:PROG | 5 | EXTRA-SYSTEM | product document writes (EXTRA-SYSTEM)SYSTEM-CONFIG: Installation/Installation-Description/ND-895496-1-EN.md; versions seen: N500-USER-TEST(K) | - | not known | P82 | round 2 had SYSTEM |
| T-32B-FLOA-1860B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TANB-MAG-1559H:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TCCOM:PROG | 5 | CT3 | SINTRAN L disc(s): CT3 on 11; versions seen: CT3(L) | - | not known | P12 | round 2 had SYSTEM |
| TCODR-1299A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TECOD-1451E:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TELEFIX-A-RECE-C:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12, TELEFIX on 1; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M), TELEFIX(L) | - | not known | P89 | L discs differ: SYSTEM, TELEFIX |
| TELEFIX-A-TRAN-C:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P89 | - |
| TELEX-EN-LOC-B01:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TERMBUF-1751A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TERMINAL-ASYNC-C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TERRANOVA-48-NO:PROG | 5 | NO-GA | SINTRAN L disc(s): NO-GA on 1; versions seen: NO-GA(L) | - | not known | P89 | round 2 had SYSTEM |
| TEST-REAL:DOM | 5 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P89 | round 2 had SYSTEM |
| TESTMONO-1534A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TET2200-A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| THREE-CH-1528D:BPUN | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| TLINE-1541B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TLX-RP0-B00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | sintranx SEGMENTS.JSON 135 TLXRP0 = (SYSTEM)TLX-RP0-B00 | not known | P89 | round 2 had SYSTEM |
| TLX-RP1-B00:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | sintranx SEGMENTS.JSON 136 TLXRP1 = (SYSTEM)TLX-RP1-B00 | not known | P89 | round 2 had SYSTEM |
| TLX-SERVICE-B01:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TNCT-2039B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TPE-MON-100-B00:PROG | 5 | TPE-USER | owner 2026-12-13; versions seen: MICRO(L), ND5000-SEMICS(K) | - | not known | P67 | round 2 had SYSTEM |
| TRAP2:DOM | 5 | user not known | not on any system disc, no document names its user (not in the round-2 index) | - | not known | P89 | round 2 had SYSTEM |
| TREAL-1399B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TREPU-1269C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TRGEN:PROG | 5 | PROBAS | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11, OTS-PICASSO on 11, PROBAS on 11; versions seen: OTS-CRS-SOURC-1(L), OTS-PICASSO(L), PROBAS(L) | - | not known | P89 | L discs differ: OTS-CRS-SOURC-1, OTS-PICASSO, PROBAS; round 2 had SYSTEM |
| TRON-48-NO:PROG | 5 | NO-GA | SINTRAN L disc(s): NO-GA on 1; versions seen: NO-GA(L) | - | not known | P89 | round 2 had SYSTEM |
| TRUE-TRMH-OE-A00:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 1; versions seen: SYSTEM(K), SYSTEM(L) | - | not known | P89 | - |
| TSTAD-1870B:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TTEST-1206A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| TWO-CHECK-1190A:BPUN | 5 | EMULATOR | SINTRAN L disc(s): EMULATOR on 1; versions seen: EMULATOR(L) | - | not known | P89 | round 2 had SYSTEM |
| UE-FUNC-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | - | not known | P89 | round 2 had SYSTEM |
| UE-FUNC-NO-B01:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | - | not known | P89 | round 2 had SYSTEM |
| UE-INST-C07:PROG | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| UE-INSTALL-C:PROG | 5 | SYSTEM | SINTRAN L disc(s): FLOPPY-USER on 1, SYSTEM on 1; versions seen: FLOPPY-USER(L), SYSTEM(L) | - | not known | P89 | L discs differ: FLOPPY-USER, SYSTEM |
| UE-LOGIN-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | - | not known | P89 | round 2 had SYSTEM |
| UE-LOGIN-NO-B00:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | - | not known | P89 | round 2 had SYSTEM |
| UE-MCONV-NO-B00:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | - | not known | P89 | round 2 had SYSTEM |
| UE-MEMAIN-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | sintranx SEGMENTS.JSON 142 UEMEMA = (SYSTEM)UE-MEMAIN-C03 | not known | P89 | round 2 had SYSTEM |
| UE-MEMAIN-NO-B01:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | sintranx SEGMENTS.JSON 138 UEMENO = (SYSTEM)UE-MEMAIN-NO-B01 | not known | P89 | round 2 had SYSTEM |
| UE-MEUTIL-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | sintranx SEGMENTS.JSON 141 UEMEUT = (SYSTEM)UE-MEUTIL-C03 | not known | P89 | round 2 had SYSTEM |
| UE-MEUTIL-NO-B01:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | sintranx SEGMENTS.JSON 137 UEMUNO = (SYSTEM)UE-MEUTIL-NO-B01 | not known | P89 | round 2 had SYSTEM |
| UE-PMAN-EXT-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | sintranx SEGMENTS.JSON 139 UEPMEX = (SYSTEM)UE-PMAN-EXT-C03 | not known | P89 | round 2 had SYSTEM |
| UE-PMAN-MAIN-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | sintranx SEGMENTS.JSON 140 UEPMMA = (SYSTEM)UE-PMAN-MAIN-C03 | not known | P89 | round 2 had SYSTEM |
| UE-PMAN-NO-B00:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | - | not known | P89 | round 2 had SYSTEM |
| UE-PSERVER-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | - | not known | P89 | round 2 had SYSTEM |
| UE-RENAME-A01:PROG | 5 | SYSTEM | this version on no system disc; other version UE-RENAME-A00:PROG (round-2 grouping) on SINTRAN L disc(s): SYSTEM (UE-RENAME-A00:PROG) on 13 | - | not known | P68 | - |
| UE-RUN-C03:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 9; versions seen: USER-ENVIRONMENT(K) | - | not known | P81 | round 2 had SYSTEM |
| UE-RUN-NO-B02:PROG | 5 | USER-ENVIRONMENT | SINTRAN L disc(s): USER-ENVIRONMENT on 13; versions seen: USER-ENVIRONMENT(K), USER-ENVIRONMENT(L) | - | not known | P89 | round 2 had SYSTEM |
| UEER-RENAME-D00:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN K disc(s): SYSTEM on 5; versions seen: SYSTEM(K) | - | not known | P69 | - |
| UTBILDNING:PROG | 5 | SYSTEM | no L disc holds it; SINTRAN K disc(s): SYSTEM on 9; versions seen: SYSTEM(K) | - | not known | P89 | - |
| UUU:BPUN | 5 | CVS | SINTRAN L disc(s): CVS on 11; versions seen: CVS(L) | - | not known | P89 | round 2 had SYSTEM |
| VALLEY:PROG | 5 | GAMES | only on images with no SINTRAN segment table: GAMES on 1, NILS-M-NILSSEN on 1 | - | not known | P89 | round 2 had SYSTEM |
| VERSATEST-2297A:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| VERSATEST-C:BPUN | 5 | user not known | not on any system disc, no document names its user (only FLOPPY-USER of distribution images) | - | not known | P89 | round 2 had SYSTEM |
| VISI-SERVER-A05:PROG | 5 | ND-OPERATIONS | no L disc holds it; SINTRAN K disc(s): ND-OPERATIONS on 9; versions seen: ND-OPERATIONS(K) | - | not known | P89 | round 2 had SYSTEM |
| WERRA-TEXT-PROC:PROG | 5 | OTS-CRS-SOURC-1 | SINTRAN L disc(s): OTS-CRS-SOURC-1 on 11; versions seen: OTS-CRS-SOURC-1(L) | - | not known | P89 | round 2 had SYSTEM |
| X-TEST:PROG | 5 | N500-USER-TEST | no L disc holds it; SINTRAN K disc(s): N500-USER-TEST on 5; versions seen: N500-USER-TEST(K) | - | not known | P89 | round 2 had SYSTEM |
| XCOM-L02:PROG | 5 | SYSTEM | this version on no system disc; other version XCOM:PROG (round-2 grouping) on SINTRAN L disc(s): SYSTEM (XCOM:PROG) on 2 | - | not known | P89 | - |
| YATZY:PROG | 5 | NO-GA | SINTRAN L disc(s): NO-GA on 1; versions seen: NO-GA(L) | - | not known | P89 | round 2 had SYSTEM |
| Z:PROG | 5 | SYSTEM | SINTRAN L disc(s): SYSTEM on 12; versions seen: SYSTEM(K), SYSTEM(L), SYSTEM(M) | - | not known | P27 | - |
| NDP-COMPILER-E:PROG | 5 | USER-ENVIRONMENT | product document writes (USER-ENVIRONMENT)NDP-COMPILER-E: Installation/Software/ND-NDP/TOOLCHAIN.md; versions seen: USER-ENVIRONMENT(K) | - | not known | P84 | - |
| UE-MENU-C00:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 14; versions seen: USER-ENVIRONMENT(K) | - | not known | P89 | - |
| UE-ST-LAMU-C01:PROG | 5 | USER-ENVIRONMENT | no L disc holds it; SINTRAN K disc(s): USER-ENVIRONMENT on 14; versions seen: USER-ENVIRONMENT(K) | - | not known | P89 | - |
| ERFAR-S:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| KBS-PAD-GATE-A00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P87 | - |
| OEB-FIRE1-A00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | UTILITY/DUMP-FIRE-EN-A00.MODE on Frode2/Studio-54/adventure/nd100x/SMD0.IMG (SINTRAN L): `@dump-program-reentrant FILE-RESTORE-A,(UTILITY)OEB-FIRE1-A00:PROG,FIRMAI`; sintranx SEGMENTS.JSON 126 FIRMAI = (SYSTEM)OEB-FIRE1-A00 | yes: made a reentrant subsystem by that line | P89 | - |
| OEB-FIRE2-EN-A00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | sintranx SEGMENTS.JSON 127 FIRSUB = (SYSTEM)OEB-FIRE2-EN-A00 | not known | P89 | - |
| OWS-MAIN-B00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | UTILITY/OWS-LOAD-B00.MODE on Frode2/Studio-54/adventure/nd100x/SMD0.IMG (SINTRAN L): `@dump-program-reentrant ows-line-B00 (UTIL)ows-main-B00 linmain` | yes: made a reentrant subsystem by that line | P89 | - |
| OWS-UTIL-B00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | UTILITY/OWS-LOAD-B00.MODE on Frode2/Studio-54/adventure/nd100x/SMD0.IMG (SINTRAN L): `@load-reentrant-segment                (UTIL)ows-util-B00 linutil` | a segment of a reentrant subsystem (LOAD-REENTRANT-SEGMENT line) | P89 | - |
| PC-FT-B00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: SYSTEM(K), UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| REMOTE2-B02:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| SNA-3270-SW-C032:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: RONNY(M), UTILITY(K), UTILITY(L) | - | not known | P16 | - |
| TO-B06:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| XBU0001R:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| XCL001FD:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P87 | document says SYSTEM |
| XDA0002:BPUN | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P87 | - |
| XIN0001U-A00:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| ZSB0001:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P89 | - |
| ZST0001B:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | - | not known | P87 | - |
| ZX-ALL:PROG | 5 | UTILITY | SINTRAN L disc(s): UTILITY on 4; versions seen: UTILITY(K), UTILITY(L) | SUPERVISOR/DUMP-REENTRANT.MODE on HDD/MacDisk.img (SINTRAN K): `@dump-program-reentrant zx (utility)zx-all:prog` | yes: made a reentrant subsystem by that line | P89 | - |

### Round 3: the root moved, and the moved programs tested again

Root backup first: `root-backup-20261213-p1r3`; no sintranx was running from ~/sintranx-test. USERS.JSON: users TPE-USER (14), NOTIS (15), NOTIS-DS (16), BACKUP-MANAGER (17), USER-ENVIRONMENT (18), EMULATOR (19), BPUN (20) added; the moved files' numbers taken out of their old users (list in `ARCHIVE/ROUND3-2026-12-13/USERS-JSON-removed-indexes.txt`). Moved by this section's user column (list in `ARCHIVE/ROUND3-2026-12-13/moves.txt`): BACKUP-H06 and ENCOSE0-DUMP SYSTEM -> UTILITY; COS-COSP-VSX-E02, COS-FA-SERV-E04, COS-FAU-VSX-E03, COS-FILE-TRA-E02, COS-FS-ADMIN-E02, COS-FSART-E02, COS-SPOO-SER-E02, COS-XFTRA-E02 COSMOS-BASIC -> UTILITY (their :MODE files stay in COSMOS-BASIC); BM-FILERE-B02 -> BACKUP-MANAGER; FILE-MAN-PRI-B00 -> USER-ENVIRONMENT; FLOPPY-FU-1986F -> EMULATOR; MCOPY-HP-1650G -> BPUN; FLOPP-TO-WIN-E00, FLOPPY-MON-H01, MCOPY-TANB-P03, WINCH-TO-FLO-E00 -> FLOPPY-USER; TELNET-SERV-B05 -> TCP-IP; PED-ENG-J:BPUN BPUN-FILES -> SYSTEM. User not known, moved to `ARCHIVE/ROUND3-2026-12-13/`: COS-LIB-IN-B02, CPU-STAT, DIR-BACKUP-D01, ENNS0-LNK, FLOPP-FORM-1990B, FLOPPY-RAN-1988B. Nothing of NOTIS moved.

Test: build-20261213-1130, headless, on a copy of the root with the XMSG link taken out (no D100), as SYSTEM, each by its full name, HELP typed when it waited for input, then ESCAPE. All 20 are found by the full name in their new user.

| Program | Result |
|---|---|
| (UTILITY)BACKUP-H06:PROG | RED: `NO SUCH FILE NAME`, `USER BREAK AT 177076B` |
| (BACKUP-MANAGER)BM-FILERE-B02:DOM | RED: `BM-FILERE-B02.DOM: "BM-FILERE-XX-B02:SEG"`, `FREE SEGMENT NOT FOUND` |
| (UTILITY)COS-COSP-VSX-E02:BPUN | RED (S98): `Could not load the :BPUN file - not running.` |
| (UTILITY)COS-FA-SERV-E04:PROG | RED: `USER BREAK AT 47B` at once (an earlier run gave 21704B) |
| (UTILITY)COS-FAU-VSX-E03:BPUN | RED (S98): `a :BPUN that does not start by itself (action 30614)` |
| (UTILITY)COS-FILE-TRA-E02:PROG | RED: banner, `Hello SYSTEM`, at HELP `[STOP] UEAdministrator (321B) with T other than 0 and 1 ... was not measured` |
| (UTILITY)COS-FS-ADMIN-E02:PROG | GREEN: banner `COSMOS File Server Administrator - Version: E02`, HELP asks `COMMAND:` |
| (UTILITY)COS-FSART-E02:BPUN | RED: `USER BREAK AT 176054B` |
| (UTILITY)COS-SPOO-SER-E02:PROG | GREEN: banner `COSMOS Spooling Service program - Version E02`, HELP asks `Command-name?` |
| (UTILITY)COS-XFTRA-E02:PROG | RED: `[STOP] 200B XMSGFunction: function XFSND ... is not built` |
| (UTILITY)ENCOSE0-DUMP:BPUN | RED (S98): `The :BPUN file gives no start address (empty preamble), not running.` |
| (USER-ENVIRONMENT)FILE-MAN-PRI-B00:PROG | RED: prints nothing before the break |
| (FLOPPY-USER)FLOPP-TO-WIN-E00:BPUN | RED: `USER BREAK AT 15B` |
| (EMULATOR)FLOPPY-FU-1986F:BPUN | RED: `ERROR 24 AT 5073; PRIVILEGED INSTRUCTION` |
| (FLOPPY-USER)FLOPPY-MON-H01:BPUN | RED: `ERROR 24 AT 3; PRIVILEGED INSTRUCTION` |
| (BPUN)MCOPY-HP-1650G:BPUN | RED: `ERROR 24 AT 5725; PRIVILEGED INSTRUCTION` |
| (FLOPPY-USER)MCOPY-TANB-P03:BPUN | GREEN: banner `MAG-TAPE - DISK COPY - Version: P03`, `>` prompt |
| PED-ENG-J:BPUN | RED (S98): `a :BPUN that does not start by itself (action 4616)` |
| (TCP-IP)TELNET-SERV-B05:PROG | RED: `[STOP] LAMUFunction (315B) ... function 12B ... is not built` |
| (FLOPPY-USER)WINCH-TO-FLO-E00:BPUN | RED: `ERROR 24 AT 54214; PRIVILEGED INSTRUCTION` |

Not compared with lane 2 in this round.

## Left out

| File | Why |
|---|---|
| SYSTEM/EEE.PROG | empty file (0 bytes) |
| SYSTEM/ER-S3WD-LOG-D.PROG | empty file (0 bytes) |
| SYSTEM/ER-S3WD-MANA-D.PROG | empty file (0 bytes) |
| SYSTEM/IN-NFS-XX-A00.PROG | empty file (0 bytes) |
| SYSTEM/WP-MAIN-SWE-K.PROG | empty file (0 bytes) |
| SYSTEM/PERFORM-G00.PROG | CUT SHORT: 61440 bytes, ND image archive 110.2/HD00_imaged.img has 270336 |
| SYSTEM/LIST-ALL-FILES.PROG | CUT SHORT: 14932 bytes, ND image archive HDD/1325.img has 16384 |
| SYSTEM/TRGEN.PROG | CUT SHORT: 174592 bytes, ND image archive HDD/1325.img has 196608 |
| SYSTEM/TRUE-TRMH-OE-A00.PROG | CUT SHORT: 8192 bytes, ND image archive 110.2/HD00_imaged.img has 135168 |

## Moved to ARCHIVE (222 other versions and same-byte copies)

| File | Why |
|---|---|
| COSMOS-BASIC/COS-BAS-IN-E04.PROG | other version of IN-COS-BAS-F03.PROG |
| SYSTEM/ACCRT-203074C.BPUN | other version of ACCRT-F00.BPUN |
| SYSTEM/BA-SEG1-D03.PROG | other version of BA-SEG1-D04.PROG |
| SYSTEM/BACKUP-H02.PROG | other version of BACKUP-H06.PROG |
| SYSTEM/BACKUP-SERV-H01.PROG | other version of BACKUP-SERV-I05.PROG |
| SYSTEM/BACKUP-SERV-H04.PROG | other version of BACKUP-SERV-I05.PROG |
| SYSTEM/BACKUP-SERV-I02.PROG | other version of BACKUP-SERV-I05.PROG |
| SYSTEM/BACKUP-SYS-I02.PROG | other version of BACKUP-SYS-I05.PROG |
| SYSTEM/BACKUP-SYSTEM-C.BPUN | other version of BACKUP-SYSTEM-B.BPUN |
| SYSTEM/BRF-EDITOR-1858E.BPUN | other version of BRF-EDITOR-1858F.BPUN |
| SYSTEM/BRF-EDITOR-1858F.PROG | other version of BRF-EDITOR.PROG |
| SYSTEM/BRF-LINKER-B00.PROG | other version of BRF-LINKER-C01.PROG |
| SYSTEM/BRF-LINKER.PROG | other version of BRF-LINKER-C01.PROG |
| SYSTEM/CONFI-INV-1672M.BPUN | other version of CONFI-INV-1672N.BPUN |
| SYSTEM/CONNECT-TO-F03.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/CONNECT-TO.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COP-VERIFY-2035D.BPUN | other version of COP-VERIFY-H00.BPUN |
| SYSTEM/COP-VERIFY-2035E.BPUN | other version of COP-VERIFY-H00.BPUN |
| SYSTEM/COP-VERIFY-J01.BPUN | other version of COP-VERIFY-H00.BPUN |
| SYSTEM/COS-BAS-IN-E04.PROG | other version of IN-COS-BAS-F03.PROG |
| SYSTEM/COS-CONN-TO-D00.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-CONN-TO-E02.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-CONN-TO-F03.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-CONNECT-TO.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-COSP-VSX-D00.BPUN | other version of COS-COSP-VSX-E02.BPUN |
| SYSTEM/COS-COSP-VSX-E02.BPUN | other version of COS-COSP-VSX-E02.BPUN |
| SYSTEM/COS-COSPO-C01.BPUN | other version of COS-COSP-VSX-E02.BPUN |
| SYSTEM/COS-FA-SERV-D00.PROG | other version of COS-FA-SERV-E04.PROG |
| SYSTEM/COS-FA-SERV-E04.PROG | other version of COS-FA-SERV-E04.PROG |
| SYSTEM/COS-FA-SERV-F03.PROG | other version of COS-FA-SERV-E04.PROG |
| SYSTEM/COS-FAU-VSE1-D00.BPUN | other version of COS-FAU-VSE1-E03.BPUN |
| SYSTEM/COS-FAU-VSE1-E03.BPUN | other version of COS-FAU-VSE1-E03.BPUN |
| SYSTEM/COS-FAU-VSE2-D00.BPUN | other version of COS-FAU-VSE2-E03.BPUN |
| SYSTEM/COS-FAU-VSE2-E03.BPUN | other version of COS-FAU-VSE2-E03.BPUN |
| SYSTEM/COS-FAU-VSX-D00.BPUN | other version of COS-FAU-VSX-E03.BPUN |
| SYSTEM/COS-FAU-VSX-E03.BPUN | other version of COS-FAU-VSX-E03.BPUN |
| SYSTEM/COS-FILE-TRA-D00.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FILE-TRA-E02.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FILE-TRA-F03.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FILE-TRANS.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FS-ADMIN-D00.PROG | other version of COS-FS-ADMIN-E02.PROG |
| SYSTEM/COS-FS-ADMIN-E02.PROG | other version of COS-FS-ADMIN-E02.PROG |
| SYSTEM/COS-FS-ADMIN-F03.PROG | other version of COS-FS-ADMIN-E02.PROG |
| SYSTEM/COS-FSART-D00.BPUN | other version of COS-FSART-E02.BPUN |
| SYSTEM/COS-FSART-E02.BPUN | other version of COS-FSART-E02.BPUN |
| SYSTEM/COS-FSART-F03.BPUN | other version of COS-FSART-E02.BPUN |
| SYSTEM/COS-SPOO-SER-D00.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-SPOO-SER-E02.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-SPOO-SER-F03.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-SPOOL-SERVIC.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-XFTRA-D00.PROG | other version of COS-XFTRA-E02.PROG |
| SYSTEM/COS-XFTRA-E02.PROG | other version of COS-XFTRA-E02.PROG |
| SYSTEM/COS-XFTRA-F03.PROG | other version of COS-XFTRA-E02.PROG |
| SYSTEM/D2.BPUN | same bytes as DMAC-1915G.BPUN |
| SYSTEM/DEBUGGER.BPUN | other version of DEBUGGER-F01.BPUN |
| SYSTEM/DISC-TEMA-D.BPUN | other version of DISC-TEMA-E.BPUN |
| SYSTEM/DITAP-1880D.PROG | other version of DITAP.PROG |
| SYSTEM/DMAC-1915.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DMAC-1915D.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DMAC-1915E.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DMAC-1915F.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DS-BACKUP-NO-D03.PROG | other version of DS-BACKUP-NO-D04.PROG |
| SYSTEM/DS-BDSEG-D03.BPUN | other version of DS-BDSEG-D04.BPUN |
| SYSTEM/DS-BSSEG-D03.BPUN | other version of DS-BSSEG-D04.BPUN |
| SYSTEM/DS-DDSEG-D03.BPUN | other version of DS-DDSEG-D04.BPUN |
| SYSTEM/DS-DSSEG-D03.BPUN | other version of DS-DSSEG-D04.BPUN |
| SYSTEM/DS-SEG1-D03.PROG | other version of DS-SEG1-D04.PROG |
| SYSTEM/DS-SEG2-D03.PROG | other version of DS-SEG2-D04.PROG |
| SYSTEM/DS-SERVICE-C02.PROG | other version of DS-SERVICE-D04.PROG |
| SYSTEM/DS-SERVICE-D03.PROG | other version of DS-SERVICE-D04.PROG |
| SYSTEM/DS-SUPPORT-D03.PROG | other version of DS-SUPPORT-D04.PROG |
| SYSTEM/DUMPFL.BPUN | other version of DUMPFL-2327A.BPUN |
| SYSTEM/DUNGEON.PROG | other version of DUNGEON.PROG |
| SYSTEM/ER-S3WD-LOG-C03.PROG | other version of ER-S3WD-LOG-D01.PROG |
| SYSTEM/ER-S3WD-LOG-D.PROG | other version of ER-S3WD-LOG-D01.PROG |
| SYSTEM/ER-S3WD-MANA-D.PROG | other version of ER-S3WD-MANA-D01.PROG |
| SYSTEM/F32-FMAC-1920B.BPUN | other version of F32-FMAC-1920C.BPUN |
| SYSTEM/F48MAC-1408D.PROG | other version of F48-FMAC-1408D.PROG |
| SYSTEM/FILE-MAN-ENG-A.PROG | other version of FILE-MAN-EN-C00.PROG |
| SYSTEM/FILE-MAN-NO-B00.PROG | other version of FILE-MAN-NO-C00.PROG |
| SYSTEM/FILE-MAN-NO.PROG | other version of FILE-MAN-NO-C00.PROG |
| SYSTEM/FILE-MAN-PRI-A.PROG | other version of FILE-MAN-PRI-B00.PROG |
| SYSTEM/FILE-MANAGER.PROG | other version of FILE-MAN-EN-C00.PROG |
| SYSTEM/FILE-TEST.PROG | other version of FILE-TEST-H.PROG |
| SYSTEM/FILESYS-INV-J.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FILESYS-INV-K.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FILSYS-INV-O01.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FILSYS-INV-Q03.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FLOPP-TO-WINCH-A.BPUN | other version of FLOPP-TO-WIN-E00.BPUN |
| SYSTEM/FLOPP-TO-WINCH-B.BPUN | other version of FLOPP-TO-WIN-E00.BPUN |
| SYSTEM/FLOPP-TO-WINCH-D.BPUN | other version of FLOPP-TO-WIN-E00.BPUN |
| SYSTEM/FLOPPY-MON-2010F.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FLOPPY-MON-2010G.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FLOPPY-MON-G01.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FLOPPY-MON-H00.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FM-SIN-EN-C00.PROG | other version of FM-SIN-EN-C01.PROG |
| SYSTEM/FMAC-1408C.BPUN | other version of FMAC-1408D.BPUN |
| SYSTEM/FMAC.PROG | same bytes as F32-FMAC-1920C.PROG |
| SYSTEM/FORTRAN-100-E00.PROG | other version of FORTRAN-100-F02.PROG |
| SYSTEM/FTN-2090H.BPUN | other version of FTN.BPUN |
| SYSTEM/FTN-2090I.BPUN | other version of FTN.BPUN |
| SYSTEM/FTN.PROG | other version of FTN-2090I.PROG |
| SYSTEM/FTP-SERVER-B05.PROG | other version of FTP-SERVER-C07.PROG |
| SYSTEM/FTPRT-B05.PROG | other version of FTPRT-D02.PROG |
| SYSTEM/HDLC-MEGALINK-A.BPUN | other version of HDLC-MEGALINK-B.BPUN |
| SYSTEM/INST-BASY-H00.PROG | other version of INST-BASY-I05.PROG |
| SYSTEM/INST-BASY-I04.PROG | other version of INST-BASY-I05.PROG |
| SYSTEM/INST-WP-100-M02.PROG | other version of INST-WP-100-M04.PROG |
| SYSTEM/INST-WP-100-M03.PROG | other version of INST-WP-100-M04.PROG |
| SYSTEM/ISAM-SERVICE-K.PROG | other version of ISAM-SERVICE-K02.PROG |
| SYSTEM/ISAM-SERVICE-K01.PROG | other version of ISAM-SERVICE-K02.PROG |
| SYSTEM/JEC.PROG | other version of JEC-B00.PROG |
| SYSTEM/LOOK-FILE-2244D.BPUN | other version of LOOK-FILE-2244E.BPUN |
| SYSTEM/LOOK-FILE.PROG | same bytes as LOOK-FILE-2244E.PROG |
| SYSTEM/LP-TEST-1878A.BPUN | other version of LP-TEST-1878D.BPUN |
| SYSTEM/LP-TEST-1878C.BPUN | other version of LP-TEST-1878D.BPUN |
| SYSTEM/MAC.PROG | same bytes as MAC-1628C.PROG |
| SYSTEM/MACM-1718K.BPUN | other version of MACM-1718L.BPUN |
| SYSTEM/MCOPY-TANB-1649I.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MCOPY-TANB-1649K.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MCOPY-TANB-1649L.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MCOPY-TANB-O01.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MEMORY-B.BPUN | other version of MEMORY-C.BPUN |
| SYSTEM/MINI-LOAD.BPUN | other version of MINI-LOAD-H00.BPUN |
| SYSTEM/ND-500-MON-J04.PROG | other version of ND-500-MON-J.PROG |
| SYSTEM/ND-500-MONITOR.PROG | other version of ND-500-MON-J.PROG |
| SYSTEM/NDP-COMPILER-D.PROG | other version of NDP-COMPILER-E.PROG |
| SYSTEM/NOTIS-DS-NO-D03.PROG | other version of NOTIS-DS-NO-D04.PROG |
| SYSTEM/NOTIS-TF-NO-M05.PROG | other version of NOTIS-TF-NO-M08.PROG |
| SYSTEM/NOTIS-TF-NO-M07.PROG | other version of NOTIS-TF-NO-M08.PROG |
| SYSTEM/NOTS-SERVICE-C00.PROG | other version of NOTS-SERVICE-C01.PROG |
| SYSTEM/NPL.PROG | same bytes as NPL-1896D.PROG |
| SYSTEM/NRL-1935J.BPUN | other version of NRL-1935I.BPUN |
| SYSTEM/NRL-1935J.PROG | other version of NRL-1935L.PROG |
| SYSTEM/NRL.PROG | other version of NRL-1935L.PROG |
| SYSTEM/OWS-MAIN-A01.PROG | other version of OWS-MAIN-B00.PROG |
| SYSTEM/OWS-UTIL-A01.PROG | other version of OWS-UTIL-B00.PROG |
| SYSTEM/PED.PROG | other version of PED-ENG-J.PROG |
| SYSTEM/PERFORM-2412D.BPUN | other version of PERFORM-2412F.BPUN |
| SYSTEM/PERFORM-E.BPUN | other version of PERFORM-2412F.BPUN |
| SYSTEM/PLANC-100-F00.PROG | other version of PLANC-100-C.PROG |
| SYSTEM/PO-PWRFAIL-A00.PROG | other version of PO-PWRFAIL-D02.PROG |
| SYSTEM/PO-PWRFAIL-B05.PROG | other version of PO-PWRFAIL-D02.PROG |
| SYSTEM/PO-STOP-B05.PROG | other version of PO-STOP-D02.PROG |
| SYSTEM/QED.PROG | same bytes as QED-1644L.PROG |
| SYSTEM/S3-CONFIG-C00.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/S3-CONFIG-D00.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/S3-CONFIG.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/S3-CONFIGURATION.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/SSY-MAIN-A04.PROG | other version of SSY-MAIN-A05.PROG |
| SYSTEM/SSY-PSHA-A04.PROG | other version of SSY-PSHA-A05.PROG |
| SYSTEM/SSY-SECO-A04.PROG | other version of SSY-SECO-A05.PROG |
| SYSTEM/SSY-SERVER-A04.PROG | other version of SSY-SERVER-A05.PROG |
| SYSTEM/TANB-MAG-1559G.BPUN | other version of TANB-MAG-1559H.BPUN |
| SYSTEM/TCP-SER-B0-B05.BPUN | other version of TCP-SER-B0-D02.BPUN |
| SYSTEM/TCP-SER-B1-B05.BPUN | other version of TCP-SER-B1-D02.BPUN |
| SYSTEM/TCP-SER-B2-B05.BPUN | other version of TCP-SER-B2-D02.BPUN |
| SYSTEM/TCP-SER-B3-B05.BPUN | other version of TCP-SER-B3-D02.BPUN |
| SYSTEM/TELNET-CLIEN-B05.PROG | other version of TELNET-CLIEN-D01.PROG |
| SYSTEM/TERMINAL-ASYNC-B.BPUN | other version of TERMINAL-ASYNC-C.BPUN |
| SYSTEM/TPE-MON-100-A01.BPUN | other version of TPE-MON-100-B01.BPUN |
| SYSTEM/TPE-MON-100-A02.BPUN | other version of TPE-MON-100-B01.BPUN |
| SYSTEM/TPE-MON-100-B00.BPUN | other version of TPE-MON-100-B01.BPUN |
| SYSTEM/UE-FUNC-C02.PROG | other version of UE-FUNC-C03.PROG |
| SYSTEM/UE-LOGIN-C02.PROG | other version of UE-LOGIN-C03.PROG |
| SYSTEM/UE-MEMAIN-C02.PROG | other version of UE-MEMAIN-C03.PROG |
| SYSTEM/UE-MENU-B00.PROG | other version of UE-MENU-C00.PROG |
| SYSTEM/UE-MEUTIL-C02.PROG | other version of UE-MEUTIL-C03.PROG |
| SYSTEM/UE-PMAN-EXT-C02.PROG | other version of UE-PMAN-EXT-C03.PROG |
| SYSTEM/UE-PMAN-MAIN-C02.PROG | other version of UE-PMAN-MAIN-C03.PROG |
| SYSTEM/UE-PSERVER-B00.PROG | other version of UE-PSERVER-C03.PROG |
| SYSTEM/UE-PSERVER-C02.PROG | other version of UE-PSERVER-C03.PROG |
| SYSTEM/UE-RENAME-A00.PROG | other version of UE-RENAME-A01.PROG |
| SYSTEM/UE-RUN-C02.PROG | other version of UE-RUN-C03.PROG |
| SYSTEM/VISI-SERVER-A04.PROG | other version of VISI-SERVER-A05.PROG |
| SYSTEM/VTM-COMPOUND-E08.PROG | other version of VTM-COMPOUND-G03.PROG |
| SYSTEM/VTM-COMPOUND-G02.PROG | other version of VTM-COMPOUND-G03.PROG |
| SYSTEM/VTM-COMPOUND.PROG | other version of VTM-COMPOUND-G03.PROG |
| SYSTEM/WINCH-TO-FLOPP-A.BPUN | other version of WINCH-TO-FLO-E00.BPUN |
| SYSTEM/WINCH-TO-FLOPP-B.BPUN | other version of WINCH-TO-FLO-E00.BPUN |
| SYSTEM/WINCH-TO-FLOPP-D.BPUN | other version of WINCH-TO-FLO-E00.BPUN |
| SYSTEM/WP-CMD-M05.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-M06.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-M07.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-M08.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-N05.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-EDITOR-L00.BPUN | other version of WP-EDITOR-K.BPUN |
| SYSTEM/WP-EDITOR-M05.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-EDITOR-M06.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-EDITOR-M07.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-EDITOR-M08.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-HYPH-M07.PROG | other version of WP-HYPH-M08.PROG |
| SYSTEM/WP-MAIN-NO-M05.PROG | other version of WP-MAIN-NO-M08.PROG |
| SYSTEM/WP-MAIN-NO-M07.PROG | other version of WP-MAIN-NO-M08.PROG |
| SYSTEM/WP-PRINT-L00.BPUN | other version of WP-PRINT-K.BPUN |
| SYSTEM/WP-PRM-M05.PROG | other version of WP-PRM-M08.PROG |
| SYSTEM/WP-PRM-M06.PROG | other version of WP-PRM-M08.PROG |
| SYSTEM/WP-PRM-M07.PROG | other version of WP-PRM-M08.PROG |
| SYSTEM/WP-UTIL-M05.PROG | other version of WP-UTIL-M08.PROG |
| SYSTEM/WP-UTIL-M06.PROG | other version of WP-UTIL-M08.PROG |
| SYSTEM/WP-UTIL-M07.PROG | other version of WP-UTIL-M08.PROG |
| SYSTEM/XCOM-L01.PROG | other version of XCOM-L02.PROG |
| SYSTEM/XCOM.PROG | other version of XCOM-L02.PROG |
| SYSTEM/XMSG-COMMAND-J00.PROG | other version of XMSG-COMMAND.PROG |
| SYSTEM/XMSG-COMMAND-L03.PROG | other version of XMSG-COMMAND.PROG |
| SYSTEM/XMSG-HDLC-TEST-J.PROG | other version of XMSG-HDLC-TEST-L.PROG |
| SYSTEM/XMSG-HDLC-TEST-K.PROG | other version of XMSG-HDLC-TEST-L.PROG |
| SYSTEM/XMSG-IN-K01.PROG | other version of XMSG-IN-L03.PROG |
| SYSTEM/XMSG-KE-S-CX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KE-S-NX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-CX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-CX-L03.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-NX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-NX-L03.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERNEL-K.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-XR-S-CX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XR-S-NX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-CX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-CX-L03.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-NX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-NX-L03.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROUT-K.BPUN | other version of XMSG-XROUT-L03.BPUN |

## Not programs (kept or moved per phase)

USERS.JSON, SEGMENTS.JSON, SEGMENTS/, SINTRANX/ (sintranx settings and services), SCRATCH/ and MON-LOG/ stay where they are: sintranx reads them. In SYSTEM the side files listed with their program (MODE, HELP, INIT, VTM tables, error texts) move with it; the old .DUMP files go to ARCHIVE.
