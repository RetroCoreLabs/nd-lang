# JEC-B00 - show the job completion codes

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** it prints two numbers, "the value of completion code" and "the value of SSI
code", each in decimal and in octal. What sets these codes, and what SSI stands for, is not known.

**Status in sintranx:** runs, prints its report and ends. Not compared with real SINTRAN III.

## Where it is

In the test root as `(SYSTEM)JEC-B00:PROG`.

## Run it

```
@(SYSTEM)JEC-B00
== Jec ==================================================================
== Jec ==   The value of completion code is:     0       0B
== Jec ==   The value of SSI code is       :     0       0B
== Jec ==================================================================
@
```

The program asks nothing and goes back to `@` by itself. Both codes were 0 in the one run seen, in a
fresh window; whether another program can leave a different value behind was not tried.
