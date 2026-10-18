# 6. Choices

## What you will learn

- `IF ... THEN ... ELSE ... FI`;
- `AND` and `OR` in a condition;
- a condition with an empty side (`IF A=4 OR =6`);
- testing one bit;
- what the compiler says if you forget the `FI`.

## IF, THEN, FI

<!-- file: ch06/T0601.npl -->
```text
SUBR S
IF A=0 THEN A:=1 FI
RBUS
```

<!-- file: ch06/T0601.mac -->
```text
JAF           ,0001
SAA           1
              ,0001=*
)FILL
)KILL ,0001
```

`IF A=0 THEN A:=1 FI` is a test and a body that ends with `FI`. The MAC text shows how it works. The
compiler wrote a **jump** that goes past the body when the condition is false (`JAF ,0001`), then the body
(`SAA 1`), then the place the jump goes to (`,0001=*`). `JAF` is the jump for "A against zero"; the
compiler picks the instruction that fits the test.

The names that start with a comma, like `,0001`, are labels the compiler makes up for itself. They are
numbered in the order they are used, and they are removed at the end of the routine (`)KILL ,0001`).

## ELSE

<!-- file: ch06/T0602.npl -->
```text
SUBR S
INTEGER V
IF A=V THEN
  A:=1
ELSE
  A:=2
FI
RBUS
```

<!-- file: ch06/T0602.mac -->
```text
V=*;0
LDT           V
SKP   ST  DA  EQL
JMP           ,0001
SAA           1
JMP           ,0002
              ,0001=*
SAA           2
              ,0002=*
)FILL
)KILL V
)KILL ,0001 ,0002
```

When the test is not against zero, the compiler loads the other value into `T` (`LDT V`) and writes a
compare-and-skip instruction: `SKP ST DA EQL` skips the next instruction if `T` equals `A`. The next
instruction is the jump to the `ELSE` part. So when the values are equal the jump is skipped and the `THEN`
part runs. At the end of the `THEN` part comes a jump over the `ELSE` part (`JMP ,0002`).

## The relations

| Written | Means |
|---|---|
| `=` `><` | equal, not equal |
| `<` `>` `<=` `>=` | less, greater, less or equal, greater or equal |
| `<<` `>>` `<<=` `>>=` | the same, absolute (manual 3.2.5: by subtraction and carry) |

The left side goes into `A` and the right side into `T`. A real number can only be compared with 0 (manual
3.2.5).

## AND and OR

Conditions are read from left to right and stop as soon as the answer is known (a "short cut"):

<!-- file: ch06/T0603.npl -->
```text
SUBR S
INTEGER V
IF A>5 AND V=0 THEN A:=1 FI
IF A=3 OR V=3 THEN A:=2 FI
RBUS
```

<!-- file: ch06/T0603.mac -->
```text
V=*;0
SAT           5
SKP   SA  DT  LST
JMP           ,0001
LDA           V
JAF           ,0001
SAA           1
              ,0001=*
SAT           3
SKP   ST  DA  UEQ
JMP           ,0002
LDA           V
SAT           3
SKP   ST  DA  EQL
JMP           ,0003
              ,0002=*
SAA           2
              ,0003=*
)FILL
)KILL V
)KILL ,0001 ,0002 ,0003
```

For the `AND` in the first `IF`, each test jumps out to the end (`,0001`) when it fails. For the `OR` in the
second, a first test that succeeds jumps straight to the body (`,0002`); only when it fails does the second
test run.

## A condition with an empty side

If a relation has nothing on its left side, it uses what is already in `A`:

<!-- file: ch06/T0604.npl -->
```text
SUBR S
IF A=4 OR =6 OR =7 THEN A:=1 FI
RBUS
```

<!-- file: ch06/T0604.mac -->
```text
SAT           4
SKP   ST  DA  UEQ
JMP           ,0001
SAT           6
SKP   ST  DA  UEQ
JMP           ,0001
SAT           7
SKP   ST  DA  EQL
JMP           ,0002
              ,0001=*
SAA           1
              ,0002=*
)FILL
)KILL ,0001 ,0002
```

`IF A=4 OR =6 OR =7` means "A is 4, or 6, or 7". `A` is not loaded again between the tests.

## Testing a bit

`BIT n` tests whether bit `n` of a register is 1, and `NBIT n` whether it is 0:

<!-- file: ch06/T0605.npl -->
```text
SUBR S
IF T BIT 7 THEN A:=1 FI
RBUS
```

<!-- file: ch06/T0605.mac -->
```text
BSKP  ONE DT  70
JMP           ,0001
SAA           1
              ,0001=*
)FILL
)KILL ,0001
```

`BSKP` is a bit test that skips. The bit number is again times 8 in octal: bit 7 is `70`.

## What if you forget FI?

<!-- file: ch06/T0606.npl -->
```text
SUBR S
IF A=0 THEN A:=1
RBUS
```

<!-- file: ch06/T0606.diag -->
```text
4 IN S ERROR, NO FI/OD

- END OF COMPILATION
1 ERRORS DETECTED
```

`NO FI/OD` says that a `FI` or an `OD` is missing. The compiler still writes the MAC text it had until then.
Every `IF` needs its `FI`, and every `DO` and `FOR` its `OD`.

## Try it

Write an `IF` inside an `IF` and look at the labels: `,0001`, `,0002`, and so on. Where is each one placed?
