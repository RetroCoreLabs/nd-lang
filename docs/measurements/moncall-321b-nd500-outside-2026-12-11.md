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

Built in ndmonlib 2634e42 (functions above 8); YAML NDInsight 423abbd7.

## 2. Function 0 with a descriptor (probe G321P)

The same run form, probe `tools/image/nd500-probes/G321P.PLNC`: the third argument a descriptor
[count:4][address:4] of a 16-word area filled with 055132B halfwords. Printed: the case, N or R, ERRCODE, W1,
the function and user after the call, then the 16 words of the area. Cases: 1 function 0 count 48; 2 function
0 count 0; 3 function 1 count 48 (the control).

```
ND G321P
  1 N            0          201            0            0
 13226455132 (16 times)
  2 N            0          201            0            0
 13226455132 (16 times)
  3 N            0            0            1            0
           0           0  1300007700           0           0           0           0           0           0           0           0           0 13226455132 13226455132 13226455132 13226455132
END
```

(The 16 equal words of cases 1 and 2 are written once here; the console printed all 16.)

- Function 0 with a descriptor: the normal return, 201B in W1, the area not written - the same 201B the ND-100
  worker gives for a function outside 1 to 8.
- So the 153B of section 1 belongs to the plain integer in place of the descriptor (the ILLEGAL ADDRESS
  REFERENCE answer G321L saw), not to function 0.
- Function 1 read 48 bytes of the record into the area, as G321K.

Built in ndmonlib 561c039 (function 0 with a descriptor; M33 closed); YAML NDInsight c037c9df.
