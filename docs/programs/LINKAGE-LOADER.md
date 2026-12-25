# LINKAGE-LOADER - the ND-500 Linkage-Loader, version H02

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not looked up for this page.

**What it is for:** the older ND-500 linker. It links compiled ND-500 programs into domains in the
old `:PSEG`, `:DSEG` and `:LINK` form. The newer ND Linker is [LINKER-B01](LINKER-B01.md);
[CONVERT-DOM-A03](CONVERT-DOM-A03.md) turns old domains into its format.

**Status in sintranx:** it starts and gives its prompt `Nll:`; `EXIT` leaves. Nothing has been
linked. Not compared with real SINTRAN III.

## Where it is

The domain `(DOMAIN-USER)LINKAGE-LOAD-H02` in the test root. It is started by the standard-domain
name `LINKAGE-LOADER`, which must be in the system's list of standard domains. In sintranx that
list is the file `SINTRANX/STANDARD-DOMAINS.json` of the root. Its entry for this program reads:

```
{
    "name": "LINKAGE-LOADER",
    "file": "(DOMAIN-USER)LINKAGE-LOAD-H02",
    "p":    2952793553,
    "tha":  2954056464
}
```

Without that entry, `ND LINKAGE-LOADER` answers `DESCRIPTION FILE ERROR: DESCRIPTION-FILE` and
`NO SUCH FILE NAME`.

## Start it

```
@ND LINKAGE-LOADER
ND-Linkage-Loader -  H.02   3. March      1988 Time: 16:48
Nll entered:               25. December   1996 Time:  7:55
Nll: EXIT
@
```

The second line has the machine's date and time. `HELP` asks `Command:` for the command to
explain; `EXIT` there prints `EXIT` and goes back to `Nll:`.

## What does not work yet

- **The entry cannot be made from SINTRAN yet.** In the ND-500 Monitor,
  `DEFINE-STANDARD-DOMAIN LINKAGE-LOADER (SYSTEM)LINKAGE-LOAD-H02` stops with
  `[STOP] N500M (60B) function 127B with a name not ended within the record's words 0-6: not
  measured`. A shorter name such as `PLANC-500` is defined without trouble. Put the entry in the
  file by hand instead.
- No program has been linked.
