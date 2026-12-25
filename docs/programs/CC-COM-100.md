# CC-COM-100 - the compiler pass of the ND-100 C compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** CC-100 and CC-500 C-Compiler User Manual, ND-60.214.01.

**What it is for:** it is the compiling pass that the driver [CC-100-A](CC-100-A.md) runs. Its
banner is `ND-100 C-Compiler Version A` and `(c) Copyright IAR Systems 1984`.

**Status in sintranx:** through `CC-100-A`, compiling, linking and running work. Started on its own,
it waits for C source typed at the terminal. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)CC-COM-100:PROG` in the test root.

## Run it through the driver

Normally you do not start it yourself. Put this program in `HELLOC:C`:

```
main()
{
    int a, b;
    a = 12;
    b = 34;
    printf("S=%d P=%d\n", a + b, a * b);
}
```

```
@CC-100-A HELLOC:C
      ND-100 C-Compiler Version A
     (c) Copyright IAR Systems 1984
          Errors:   none
          Code:      26w
          Data:      11w
          Chks:  100137
@NRL-1935L
RELOCATING LOADER LDR-1935J
*PROG-FILE "HELLOC"
*LOAD CC-2HEADER-A,HELLOC,CC-2BANK-A,CC-2TRAILER-A
FREE: 011737-177777 .... FREE DATA AREA: 005056-177777
*EXIT
@HELLOC
S=46 P=408
@
```

The loader is [NRL-1935L](NRL-1935L.md).

## Start it on its own

```
@CC-COM-100
```

It prints no prompt and waits for input. ESCAPE gives `USER BREAK AT 154020B` and `@`. What it
does with source typed this way was not tried.

**Test 115. The C compiler pass.** Type `CC-COM-100`: nothing is printed. Press ESCAPE: you should
see `USER BREAK AT 154020B` and `@`. The compile through `CC-100-A` is test 16.
