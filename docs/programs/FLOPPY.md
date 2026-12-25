# Using a floppy in sintranx

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**What it is for:** reading a Norsk Data floppy image (an NDFS disc image file) from a SINTRAN
program. As on a real machine there are two steps: put the floppy in the drive, then enter its
directory with `ENTER-DIRECTORY`. When you are done, release the directory, then take the floppy
out.

**Status in sintranx:** putting in, entering, releasing and taking out work. Listing the floppy's
files and LOAD-BINARY of a :BPUN file on it do not work yet (see below); a :PROG file on it starts
(NODAL-ND). Not compared with real
SINTRAN III.

## Put the floppy in

Open **Disc drives** from the desktop menu (also in the Control Panel under "Directories &
images"). The window lists `FLOPPY-DISC-1 UNIT 0 : empty` and `FLOPPY-DISC-1 UNIT 1 : empty`.
Choose a unit (or type `FLOPPY-DISC-1` in Device and `0` in Unit), type the path of the image file
in Image, and press **Put in**. The window's own hint says: "Choose a drive, type the image's path,
Put in. RELEASE-DIRECTORY before Take out."

After **Put in** the line at the bottom of the window says
`FLOPPY-DISC-1 unit 0: <path> mounted`, and the list shows the unit as
`FLOPPY-DISC-1 UNIT 0 : <path> : REE-1` (the last part is the floppy's volume name). After
`ENTER-DIRECTORY` the list adds `: ENTERED, DIR INDEX 40`.

The same is done through the sintranx MCP server with the tool `disc_mount` (device
`FLOPPY-DISC-1`, unit `0`, image path). It answers
`FLOPPY-DISC-1 unit 0: <path> mounted`.

## Enter, use and release the directory

The floppy's directory has the floppy's volume name. For the floppy `REE-1`:

```
@ENTER-DIRECTORY ,FLOPPY-DISC-1,0
@
...
@RELEASE-DIRECTORY REE-1
@
```

Files on it are named with the directory and user, for example `(REE-1:SYSTEM)QED-1644H:BPUN`.

## Take it out

Choose the unit and press **Take out** in the Disc drives window, or use the MCP tool `disc_unmount` (answer
`FLOPPY-DISC-1 unit 0: the image is taken out`). Taking out is refused while the directory is
still entered: `the directory REE-1 is entered: RELEASE-DIRECTORY first`.

## What does not work yet

- `LIST-FILES (REE-1:SYSTEM)` asks `OUTPUT FILE:`; RETURN then answers
  `LIST-FILES: not done: LIST-FILES of another directory than the main one`.
- `LIST-DIRECTORIES-ENTERED` answers `not done: ... with other than a directory name and an
  output file: not measured`.
- `LOAD-BINARY (REE-1:SYSTEM)QED-1644H` answers
  `LOAD-BINARY: not done: the :BPUN file is not a plain file on the host`.
- To see what is on a floppy, look it up in the floppy catalogue, or copy the files out of the image
  with the `ndtool` program.
