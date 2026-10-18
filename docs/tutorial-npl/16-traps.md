# 16. The traps in one place

Every item here is explained in an earlier chapter. This page is the one to read twice. Each trap shows the
real compiler's own output.

## 1. A statement that starts with a variable loads it first (chapter 4)

`V:=A` does not store into `V`. It loads `V` into `A` and does nothing with the `:=A`:

<!-- file: ch04/T0404.npl -->
```text
SUBR S
INTEGER V
V:=A
RBUS
```

<!-- file: ch04/T0404.mac -->
```text
V=*;0
LDA           V
)FILL
)KILL V
```

Store with the register first and the arrow `=:`: `A=:V`, `T=:V`, `5=:V`, `0=:V`. The compiler says nothing when
you get it wrong.

The same rule is in `FOR V:=0 TO 5` when `V` is a variable (chapter 15): nothing stores 0 into `V`.

## 2. EXIT leaves the routine, not the loop (chapter 7)

<!-- file: ch07/T0701.npl -->
```text
SUBR S
INTEGER V
DO
  A:=V
  IF A=0 THEN EXIT FI
  MIN V
OD
RBUS
```

<!-- file: ch07/T0701.mac -->
```text
V=*;0
              ,0001=*
LDA           V
JAF           ,0003
EXIT
              ,0003=*
MIN           V
JMP           ,0001
              ,0002=*
)FILL
)KILL V
)KILL ,0001 ,0002 ,0003
```

To leave a loop, use `WHILE` or `GO`.

## 3. Names are cut at five characters (chapter 2)

<!-- file: ch02/T0205.npl -->
```text
SUBR S
INTEGER LONGNAME
A:=LONGNAME
RBUS
```

<!-- file: ch02/T0205.mac -->
```text
LONGN=*;0
LDA           LONGN
)FILL
)KILL LONGN
```

`LONGNAME` and `LONGNOTHER` are one name.

## 4. Numbers are octal unless you say otherwise (chapter 2)

<!-- file: ch02/T0202.npl -->
```text
SUBR S
A:=10
@DEC
A:=10
@OCT
A:=10
A:=&10
RBUS
```

<!-- file: ch02/T0202.mac -->
```text
SAA           10
SAA           12
SAA           10
SAA           10
)FILL
```

`A:=10` is eight. `@DEC` makes it ten. The MAC text is always octal, so decimal ten shows as `12`.

## 5. A bare 0 is a register (chapter 3)

<!-- file: ch03/T0304.npl -->
```text
SUBR S
0=:T
"0"=:T
RBUS
```

<!-- file: ch03/T0304.mac -->
```text
COPY  DT
SAA           0
COPY  DT  SA
)FILL
```

For the number zero write `"0"`.

## 6. Operators have no priority (chapter 5)

<!-- file: ch05/T0502.npl -->
```text
SUBR S
INTEGER V,W
A:=V+5*W
RBUS
```

<!-- file: ch05/T0502.mac -->
```text
V=*;0
W=*;0
LDA           V
AAA           5
MPY           W
)FILL
)KILL V W
```

`V+5*W` is `(V+5)*W`.

## 7. An array size is a number like any other, and there are no bounds checks (chapter 9)

<!-- file: ch09/T0901.mac -->
```text
AR=*
*10/
,I=*;0
LDX           ,I
LDA ,X I     (AR
SAX           3
STA ,X I     (AR
)FILL
)KILL AR ,I
```

`AR(10)` reserved `*10/` words: ten in octal, which is eight. No instruction checks an index.

## 8. An unknown name is "ILL. OPERATION" (chapter 13)

<!-- file: ch13/T1304.diag -->
```text
3 IN S ERROR, ILL. OPERATION  -UNDEF-

- END OF COMPILATION
1 ERRORS DETECTED
```

There is no message that says "undefined" for a name in an expression. The message line number is one more than
the source line.

## 9. A quoted name is an address (chapter 11)

<!-- file: ch11/T1101.mac -->
```text
V=*;0
LDA           V
LDA          (V
)FILL
)KILL V
```

`A:=V` loads the word, `A:="V"` loads the address of the word.
