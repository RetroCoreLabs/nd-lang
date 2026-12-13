# ND-100 assembly (nd100-as) - user guide

`planc --target 100` writes ND-100 code as assembly text for `nd100-as`, the assembler of the nd100 tool chain (not in
this repository). `nd100-as` makes an a.out object; [aout2brf](tool-brf.md) turns it into a BRF object; the real
BRF-LINKER loads it under SINTRAN III with the real PLANC-1BANK library. Why this way and not straight to BRF:
[be-nd100/design.md](../be-nd100/design.md). The same text is "PLANC: show ND-100 assembly beside" in VS Code; files
`.s`, `.asm` and `.nd100.s` get the ND-100 colouring and the errors of `nd100-as` while you type.

This is not MAC: MAC is the assembler under SINTRAN ([MAC guide](lang-mac.md)), with other syntax.

## An example

`planc --target 100 hello.PLNC -o hello.100.s`, run 2026-12-12 (the start):

```text
# module HELLO: ND-100 code for nd100-as, written by planc
	.text
Lv0:			# STACK
	.space 301
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp0
	.word 0
	.word Lv0
	...
	saa 1
	ldx ,b -126
	sta ,x 6
...
Lp0:	.word _5INIT
Lp3:	.word _5UTBY
```

The patterns the back end writes, each checked against PLANC-100 F, are the files `docs/be-nd100/*-patterns.md`
(start with [code-patterns.md](../be-nd100/code-patterns.md)). There is no rule-by-rule reference of the `nd100-as`
syntax in this repository.

## Assemble and convert - by hand

Run 2026-12-12:

```bash
nd100-as -u -o hello.100.o hello.100.s
aout2brf hello.100.o -o HELLO.BRF -S HELLO.srcmap
brfdump HELLO.BRF
```

`-u` is what `planc-run` passes (`src/planc/run/planc_run.c`); `nd100-as`'s own usage text shows only `-o`. Loading and
running the BRF needs SINTRAN, the BRF-LINKER and PLANC-1BANK from a pack image: `planc-run --on 100` does it through
`tools/oracle/planc100-oracle.sh` ([planc-run](tool-planc-run.md), [oracle](tool-oracle.md)). `ndlink` does not take
BRF objects.

## Things to know

- The ND-100 is not a small ND-500: INTEGER is 16 bits, one-byte types take a word, traps differ
  ([be-nd100/nd100-vs-nd500.md](../be-nd100/nd100-vs-nd500.md)).
- The first unit is loaded at address 0, each next one behind the one before; the debugger's map depends on it, and
  `planc-run` refuses a run where the linker put a unit elsewhere (exit 6;
  `docs/measurements/nd100-two-units-2026-11-23.md`).
- Changes made to `nd100-as` for this work: [be-nd100/nd100-as-changes.md](../be-nd100/nd100-as-changes.md).
- Two exported names equal in their first 7 characters are one name to the BRF loader
  ([real-compiler-faults.md](../real-compiler-faults.md) 2.25).
