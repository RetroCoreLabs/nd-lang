# 221B CreateFile with a page count: the checks and their order (2026-12-02)

Why: `tests/moncall` M221 cases 05 and 06 (-1 pages 067B, 7777777B pages 075B) differed on lane 3b
because ndmonlib kept no page count per user (BUGS.md P10, ndmonlib BUGS.md M23).

## 1. The carved code

SINTRAN III VSX/500 L, segment 006-S3FS (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/006-S3FS/006-S3FS.asm`). MON 221B
reaches CRALF 105562B (NDInsight mon-analysis `221B-CreateFile/README.md`, the corrected dispatch).
With a start address of 0 CRALF calls MCRFI 115430B (pointer 106033B). In MCRFI:

| Address | What the bytes do |
|---|---|
| 115463B-115626B | the name is read and the object entry made (CROBJ 63726B through 115671B): the quoted-name and file-exists errors come from here |
| 115630B-115634B | both words of the page count 0: the page work is skipped (an indexed file) |
| 115637B-115642B | `LDD` the count, `JAP`: a negative high word gives `SAA 67` (067B) |
| 115643B | `JPL I` 115676B = CUSED 55206B, the change of the owner's used pages; an error goes to 116116B |
| 115677B-115770B | the page run (through 116034B, 116035B); none gives an error and goes to 116044B |
| 116044B-116056B | the error path gives the pages back through CUSED (116122B) with the negative count |
| 116060B-116124B | the object entry is deleted again (DLOBJ 64146B through 116123B): no file is left |

CUSED 55206B: reads the user entry (RUSER 53246B), adds the change to the used double word
(entry bytes 32-35), takes that from the reserved double word (bytes 28-31); `JAP` 55235B: not
negative stores the new count (`STD ,X 45`, WUSER 53410B); negative gives `SAA 75` (075B).
So used + count equal to the quota is taken (read from the code, not measured).

## 2. Measured on lane 2

Lane 2: SINTRAN III VSX/500 L on nd100x, ND-100, `tools/image/lane2-nd100.sh` (FMAC-1408D,
BRF-LINKER C01), user SYSTEM, private copies of ND5000.IMG (MD5 7fa5fbba0c905ca2b828267d0d7e5fd8).
Probes `tools/image/nd100-probes/ALC1.MAC` and `ALC2.MAC` (the M221 probe form, MON 221B with X the
name, A D 0, T the address of the page count). One run each. Used pages read back with `ndtool -u`
on the run's pack copy. Base pack: SYSTEM Reserved 24750, Used 17091; 38400 pages, 20836 free.

ALC1 (the base pack):

| Case | Name, pages | Answer |
|---|---|---|
| 01 | ALC-A, -1 | 067B |
| 02 | ALC-A, 0 | made (01 left no file) |
| 03 | ALC-A, -1 | 076B (the name before the count) |
| 04 | "ALC-Q", -1 | 021B (the name before the count) |
| 05 | ALC-B, 7777777B | 075B |
| 06 | ALC-B, 0 | made (05 left no file) |
| 07 | ALC-C, 7000 | made |
| 08 | ALC-D, 3000 | 075B (07 used the quota up) |
| 09 | ALC-E, 1000 | 075B |
| 10 | ALC-F, 20000000000B | 067B (high bit set) |
| 11 | ALC-G, 10 | made |
| 12 | ALC-H, 1 | made |

After the run: SYSTEM Used 24113, Free 637; ALC-C:DATA 7000 pages, ALC-G 10, ALC-H 1, ALC-A and
ALC-B 0 pages, all 0 bytes; no ALC-D, ALC-E, ALC-F.

ALC2 (a pack copy with SYSTEM's quota raised by 6400 pages with `ndtool --quotaadd SYSTEM 6400`,
so the quota, 14059 free, is more than the pack can give in one run):

| Case | Name, pages | Answer |
|---|---|---|
| 01 | ALC-S, 14000 | 067B (inside the quota, no room) |
| 02 | ALC-S, 0 | made (01 left no file) |
| 03 | ALC-U, 12000 | 067B |
| 04 | ALC-V, 10000 | made |
| 05 | ALC-W, 8000 | 075B |

After the run: SYSTEM Used 27100 = 17091 + 10000 + the probe's own files: the 14000 and 12000
pages of 01 and 03 were not kept.

## 3. The rule

021B (quotes) and 076B (the file is there) first; 0 pages an indexed file, nothing charged; a
negative count (32-bit) 067B; the owner's used + count over the reserved pages 075B; no run of that
many free pages on the pack 067B, the charge given back. A refused create leaves no file and no
charge. A made contiguous file adds its count to the owner's used pages.

Not measured: deleting a contiguous file (that its pages go back is inference), the ND-500 (cases
05 and 06 of M221 gave the same codes there), a start address other than 0.

ndmonlib 1955c9f does this (`mon_file_create_pages`, ndmonlib BUGS.md M23).
