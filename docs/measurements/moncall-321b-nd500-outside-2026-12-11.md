# MON 321B UEAdministrator from an ND-500 program, a function outside 1 to 8, as a direct call (2026-12-11)

Question (sintranx PLAN.md H14, ndmonlib BUGS M33): what SINTRAN III does with 321B from an ND-500 program
when the function is outside 1 to 8. Probe G321F (2026-12-01) saw ERRCODE -2, but it went through PLANC's
MONITOR_CALL, and the Monitor Call Package refuses every 321B itself with -2 (G321G, G321H). A direct call
was never made for this case.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x and its emulated ND-5000, a private copy of
the base pack ND5000.IMG; no real ND hardware), user LANE2, with

```
LANE2_LINK_ALL=1 LANE2_LINK_PRE='DEFINE-ENTRY UE 37000000321B P' \
  tools/image/lane2-probes.sh OUT tools/image/nd500-probes/G321N.PLNC
```

DEFINE-ENTRY makes the imported STANDARD routine UE the monitor call 321B itself (as G513A did for 513B), so
no library stands between the program and SINTRAN. Three INTEGER READ WRITE arguments: the function, the
user (0), and a third preset to 333 decimal (515B). Printed per case: the case, N (normal return) or R (the
ROUTINEERROR exit), ERRCODE, the routine value (W1), then the three arguments after the call, all octal.

```
ND G321N
  1 N            0          174           11            0          515
  2 N            0          153            0            0          515
  3 N            0          174  37777777777            0          515
  4 N            0          174           12            0          515
  5 N            0          174          144            0          515
  6 N            0          174         1750            0          515
END
```

Cases: function 9, 0, -1, 10, 100, 1000 (decimal).

What it shows:

- Functions 9, 10, 100, 1000 and -1: the normal return (no error exit, ERRCODE 0), 174B as the value in W1,
  none of the three arguments written. The ND-100 form gives 201B in A for the same case (probe MONQH).
- Function 0: the normal return with 153B in W1. Here the third argument is a plain integer where functions 1
  and 2 take a descriptor; 153B is also what function 1 gave with the area in place of a descriptor (G321L),
  so the third argument may decide this answer. Not measured with a descriptor.
- The -2 of G321F was the Monitor Call Package's, as M42 found; SINTRAN III itself does not give it.

Built in ndmonlib 2634e42 (functions above 8; function 0 still stops by name); YAML NDInsight 423abbd7.
