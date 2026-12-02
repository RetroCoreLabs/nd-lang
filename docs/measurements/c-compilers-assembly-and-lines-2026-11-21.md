# The two ND C compilers: assembly text and line information (2026-11-21)

Measured by the nd-lang session, inside WSL, with the C compilers installed in `/usr/local/bin` there:

- ND-100: `nd100-nd-bsd-pcc` (`-v` prints "Portable C Compiler 1.2.0.DEVEL 20231017 for nd100-nd-bsd"); it runs
  `nd100-nd-bsd-cpp` and `nd100-nd-bsd-ccom` from `/usr/local/libexec`.
- ND-500: `nd500-cc` of pcc-nd500 (the `.s` text starts `# pcc2 : Version: 3.4`); the source tree it was built from was at
  commit 4cfc785.

No emulator and no real ND machine took part: these are the host cross compilers only. This is the input of step 1c of
Phase 3b in `docs/TODO.md`; the extension's view (step 1b) does not use the line information yet.

## 1. The flag that stops at assembly text

`nd100-nd-bsd-pcc --help` answers `error: unknown option '--help'`; `nd500-cc --help` tries to link (`ld: /lib/crt0.o:
cannot open`). So the flag was found by trying it: `-S` on both.

| Command (run in folder O, the source in folder C) | Result |
|---|---|
| `nd100-nd-bsd-pcc -S C/k.c` | status 0, writes `O/k.s` |
| `nd100-nd-bsd-pcc -S -o t100.s t.c` | status 0, writes `t100.s` (`-o` works with `-S`) |
| `nd500-cc -S C/k.c` | status 0, writes `O/k.s` (the current folder, not the source folder) |
| `nd500-cc -S -o k500.s k.c` | status 0, writes `k.s`, no `k500.s`: `-o` is ignored with `-S` |

Why the ND-500 one ignores `-o`: its driver (`src/compiler/driver/cc.c` of pcc-nd500, around line 723) names the `.s`
file `setsuf(clist[i], 's')` from the source name when `-S` is given; `-o` only sets the output of the link.

The extension therefore gives neither compiler `-o`: it runs `COMPILER -S FILE.c` in a fresh temporary folder and reads
`FILE.s` from there (`vscode-npl/src/cview.ts`).

## 2. One small C file on each machine

`k.c` (the old function head form; see 4):

```c
int add(a, b)
int a, b;
{
    int c;
    c = a + b;
    return c;
}
```

`nd100-nd-bsd-pcc -S k.c`, the function part of `k.s`:

```
	lda ,b 2		# opltype oreg
	ldt ,b 3		# opltype oreg
	radd st da	# opsimp
	sta ,b -7		# reg-mem int 
	lda ,b -7		# opltype oreg
	sta ,b -8		# reg-mem int 
	jmp i [.word L251 ]
L251:
	lda ,b -8		# opltype oreg
	jmp i [.word cret ]
#ENDFTN
```

`nd500-cc -S k.c`, the whole `k.s`:

```
# pcc2 : Version: 3.4
	.data
LL0:
	.text
	.file	"k.c"
_add:
	ents	$LFU1
	w move $8,b.16	#k1
	w1 := b.20	#q9
	w1 + b.24	#q9
	w1 =: b.28	#k1
	w1 := b.28	#m1
	go	L12
L12:
	ret
	.set LFU1, 32
	.data
	.globl	_add
```

## 3. Line information with -g

Both compilers write line information into the assembly text with `-g`, as stabs. Neither writes `.loc` nor `# line`
comments.

| | ND-100 (`nd100-nd-bsd-pcc -g -S`) | ND-500 (`nd500-cc -g -S`) |
|---|---|---|
| A source line | `.stabn 68,0,LINE,LLn` and the label `LLn:` on the next line | `.stabd 0104,0,LINE` |
| How LINE is written | decimal: `.stabn 68,0,10,LL20` | **octal**, with a leading 0: line 8 is `.stabd 0104,0,010`, line 12 is `014` |
| Where it stands | before the code of that line | before the code of that line |
| Lines with no code | a mark too (blank lines 6, 7, 8 of long.c each have one) | the same |
| The file name | `.stabs "NAME",132,0,0,LLn` (the name as given on the command line), and first a `.stabs "/tmp/ctm.XXXXXX",100,...` that names the preprocessor's temporary file, not the source | `.stabs "k.c",0144,0,0,LL0` (0144 = 100) and `.file "k.c"` |
| Blocks | none seen | `.stabd 0300,0,02` (start of a block) and `.stabd 0340,0,02` (end) |

68 = 0104 octal, the stabs type N_SLINE. So the code of source line N is the assembly from the mark of N to the next mark.

`long.c`, used for the table (also kept as `vscode-npl/tests/data/c/long.c`, with the two `.s` files beside it):

```c
int f(a)
int a;
{
    int i;
    i = 0;



    i = a;
    i = i + 1;
    return i;
}
```

`nd500-cc -g -S long.c`, from the function on:

```
_f:
	ents	$LFU1
	.stabd	0104,0,03
	w move $4,b.16	#k1
	.stabd	0104,0,04
	.stabs	"i:1",0x80,0,4,24
	.stabd	0104,0,05
	.stabd	0300,0,02
	w stz b.24	#k1
	.stabd	0104,0,06
	.stabd	0104,0,07
	.stabd	0104,0,010
	.stabd	0104,0,011
	w move b.20,b.24	#k1
	.stabd	0104,0,012
	w incr b.24	#p1
	.stabd	0104,0,013
	w1 := b.24	#m1
	go	L12
	.stabd	0104,0,014
	.stabd	0340,0,02
L12:
	ret
```

`nd100-nd-bsd-pcc -g -S long.c`, from the function on (the empty lines are in the output):

```
_f:
	ldt [.word 020 ]
	copy sl da
	jpl i [.word csav ]
	.word 020
	jmp L250
L250:
	.stabs	"_f:F1",36,0,0,_f

	.stabn 68,0,3,LL12
LL12:

	.stabn 68,0,3,LL13
LL13:

L249:
L253:
	.stabn 68,0,4,LL14
LL14:

	.stabn 68,0,5,LL15
LL15:

	stz ,b -7		# 0->mem int
	.stabn 68,0,6,LL16
LL16:

	.stabn 68,0,7,LL17
LL17:

	.stabn 68,0,8,LL18
LL18:

	.stabn 68,0,9,LL19
LL19:

	lda ,b 2		# opltype oreg
	sta ,b -7		# reg-mem int 
	.stabn 68,0,10,LL20
LL20:

	lda ,b -7		# opltype oreg
	aaa 01
	sta ,b -7		# reg-mem int 
	.stabn 68,0,11,LL21
LL21:

	lda ,b -7		# opltype oreg
	sta ,b -8		# reg-mem int 
	jmp i [.word L251 ]
	.stabn 68,0,12,LL22
LL22:

L251:
	lda ,b -8		# opltype oreg
	jmp i [.word cret ]
#ENDFTN
	.stabs	"",100,0,0,LL23
LL23:
```

Line 3 (the opening brace) has two marks on the ND-100 and one on the ND-500. The ND-100 puts the prologue (`ldt` ...
`jmp L250`) before the first mark, so it belongs to no line; the ND-500 puts its prologue move after the mark of line 3.

Not checked: whether `nd100-as` and `nd500-as` keep these marks in the object file, and what an assembler listing shows
(step 1d).

## 4. The messages, as the extension reads them

Captured verbatim in `vscode-npl/tests/data/c/nd100-errors.txt` and `nd500-errors.txt` (command `COMPILER -S FILE.c`,
run in the folder of the file, standard error and output together):

| Compiler | Form |
|---|---|
| ND-100, the compiler proper | `err.c, line 5: syntax error`, `err2.c, line 6: warning: illegal pointer combination` |
| ND-100, the preprocessor | `inc.c:1: error: cannot find 'nope.h'` |
| ND-100, the driver | `error: /usr/local/libexec/nd100-nd-bsd-ccom terminated with status 1` (no line) |
| ND-500, the compiler proper | `"err.c", line 5: syntax error`, `"err2.c", line 6: warning: illegal pointer combination` |
| ND-500, the preprocessor | `inc.c: 2: Can't find include file nope.h` (for a missing include on line 1 of a one-line file it says line 2) |

The ND-100 compiler stops at the first error ("cannot recover from earlier errors: goodbye!"); the ND-500 one goes on
and reports more.

The ND-500 compiler does not take a function head with types in the brackets: `int add(int a, int b) { ... }` gives
`"t.c", line 1: syntax error` and then `a undefined`, `b undefined`. The ND-100 one takes both forms. One ND-100 case
failed inside the compiler: `int h(int *p){ char c; c = p; return 0; }` gives a warning, then
`compiler error: Cannot generate code, node 0x... op SCONV` (kept in the test data as found; not chased).
