# FMAC-1408D - MAC assembler for files (MACF)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** MAC Interactive Assembly and Debugging System User's Guide, ND-60.096.01. MACF is
described in its section "MACF (MAC-File)" and Appendix C; the `)9ASSM` command in its own
section.

**What it is for:** assembling ND-100 assembly source (MAC) from a file into a BRF object file,
which a linker such as [BRF-LINKER-C01](BRF-LINKER-C01.md) can load. The manual: "Absolute assembly
goes to a memory image-file."

**Status in sintranx:** it assembles a 218-line source file with no errors and writes the BRF
file. The object was not linked or run here. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)FMAC-1408D:PROG` in the test root.

## Assemble a file

The source is `tools/image/nd100-probes/MSCL.MAC` from this repository, with the line `)9BEG`
before it and the three lines `)9END`, `)9EOF` and `)LINE` after it, put in as the SINTRAN text
file `MSCL:MAC`.

```
@FMAC-1408D
- MACF -
IMAGE-FILE : "M10MACIMG:DATA"
)9ASSM MSCL:MAC,,"MSCL:BRF"
 **** 000000 DIAGNOSTICS ****
)9TSS
@
```

- `IMAGE-FILE :` asks for the memory image file; the quotes make a new file.
- `)9ASSM source,list,object` assembles. The list is left out here; the quotes make the object file
  new. The manual: "If a file name is included in double quotes the file is created before it is
  opened."
- `)9TSS` goes back to SINTRAN.

Afterwards `MSCL:BRF` is 1643 bytes. The image file is empty.

## What does not work yet

- Nothing known to be wrong. Linking and running the object were not tried on this page.
