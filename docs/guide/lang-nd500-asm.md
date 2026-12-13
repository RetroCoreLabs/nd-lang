# ND-500 assembly (nd500-as) - user guide

`planc` writes ND-500 code as assembly text for `nd500-as`, the assembler of the pcc-nd500 tool chain (a sibling
repository, not this one). `nd500-as` makes an a.out object; [ndlink](tool-ndlink.md) links it into a SINTRAN
`:DOM` domain; `nd500x` runs the domain. The same text is what VS Code shows in "PLANC: show ND-500 assembly beside";
files `.nd500.s` and `.s500` get the ND-500 colouring and the errors of `nd500-as` while you type
([editor-features.md](../editor-features.md)).

This is not the syntax of Norsk Data's own ND-500 Assembler (ASSEMBLER-500, which writes NRF); that one runs only on the
oracle lane ([oracle](tool-oracle.md), `asm500-oracle.sh`).

## An example

`planc hello.PLNC -o hello.s` for the hello program of the [PLANC guide](lang-planc.md), run 2026-12-12 (the start):

```text
# ND-500 code for PLANC module HELLO - made by the new PLANC compiler
        .data
d_STACK:
planc_sto0_d:
        .space 1204
...
        .text
        .globl planc_start
planc_start:
p_MAIN:
        init d_STACK,$20:w,$1204:h
        r := b.8
        w set1 r.20
        by bmove vd_0,r.24,$12
        by bmove vd_1,r.36,$12
        call ndlib_UTBY,$0
        if k ret
        call 0xf8000000,$0
```

The instructions the real PLANC-500 G writes, with their bytes, are listed in
[be-nd500/code-patterns.md](../be-nd500/code-patterns.md); this guide does not describe the `nd500-as` syntax rule by
rule (there is no such reference in this repository).

## Assemble, link, run - by hand

Run 2026-12-12, the steps `planc-run --on 500` does:

```bash
nd500-as -L -o hello.o hello.s
ndlink -o HELLO.DOM hello.o -l ~/npc-oracle-root/SYSTEM/PLANC-LIB.NRF
mkdir -p root/GUEST
ln -s ~/npc-oracle-root/SYSTEM root/SYSTEM
cp HELLO.DOM root/GUEST/
printf 'HELLO\nEXIT\n' | nd500x --monitor --user GUEST --sintran-root root
```

The emulator printed:

```text
SINTRAN III (nd500x) - user GUEST. Type HELP for commands.
@HELLO
-- HELLO placed (domain 1, start 0x08000004) --
Hello, world!
-- program exited (431 instructions) --
@EXIT
```

`nd500x --monitor` is a shell with no SINTRAN under it: ndmonlib answers the monitor calls. A domain's name typed at
the `@` prompt runs it.

## Things to know

- **Always give `-L`.** Without it `nd500-as` drops every symbol that starts with a capital L, a global one too
  (BUGS.md C6; the comment in `src/planc/run/planc_run.c` step 2). `nd500-as` prints no usage text of its own.
- `nd500-as` rounds text and data to an even length (BUGS.md C5), and has crashed now and then on programs that
  assemble at other times (BUGS.md C21).
- An `nd500-as` object counts as PLANC to `ndlink` unless `--language` says otherwise.
- Link MON-CALL-LIB-A00 before PLANC-LIB when the program makes monitor calls ([ndlink](tool-ndlink.md)).
- The bytes our code makes, against the real compiler's: [be-nd500/byte-differences.md](../be-nd500/byte-differences.md).
