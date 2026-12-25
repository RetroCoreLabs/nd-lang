# PICASSO-COMPILER - the PICASSO picture compiler, version 2

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. NDInsight's PICASSO page (Installation/Software/ND-PICASSO) says no manual
is known.

**What it is for:** its banner says "PICASSO picture compiler". What it compiles and what the
result is used for is **NOT VALIDATED**.

**Status in sintranx:** it starts and lists its commands. No source has been compiled.
**Not compared with real SINTRAN yet.**

## Where it is

`(SYSTEM)PICASSO-COMPILER:PROG` in the test root, beside `PICASSO-LINKER:PROG`.

## Start it

```
@PICASSO-COMPILER
** PICASSO picture compiler V.2 **
=>
```

| You type | You see |
|---|---|
| `HELP`, then RETURN at `COMMAND:` | 13 commands: CC, HELP, EXIT, EDIT, COMPILE `<inp,list,obj.>`, RESET, VISUAL-OUTPUT, SUPPRESS-WARNINGS, DEBUG, INHIBIT-SEEK-TABLE, CONDITIONAL-COMPILING, DEFINE-COMPONENT-FILE, SET-BASE |
| `EXIT` | the `@` prompt |
