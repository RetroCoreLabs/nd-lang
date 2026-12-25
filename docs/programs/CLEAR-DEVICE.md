# CLEAR-DEVICE - clear a device

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** SINTRAN III Reference Manual, ND-60.128.5, command `@CLEAR-DEVICE`.

**What it is for:** the manual says it does a clear-device operation on a device given by its
logical device number (octal), for example to stop a line printer or a magnetic tape that is
winding off. Only user SYSTEM may use it.

**Status in sintranx:** it starts and asks for the unit. No unit was given. Not compared with real
SINTRAN III.

## Where it is

`(SYSTEM)CLEAR-DEVICE:PROG` in the test root.

## Start it

As SYSTEM, type `CLEAR-DEVICE`. It asks `LOGICAL UNIT NUMBER (OCT):`. ESCAPE leaves it without
doing anything.

## What does not work yet

- No device was cleared. Take care which unit number you type: it acts on a device.
