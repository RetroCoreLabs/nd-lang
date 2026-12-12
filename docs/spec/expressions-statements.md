# PLANC expressions and statements - rule table

For the person who writes the parser and the type checker.

Sources, cited by line number of the scanned Markdown text:

- **RM** = "PLANC Reference Manual", ND-60.117.5 EN. Chapter 5 (RM 6093-6821) and chapter 6
  (RM 6829-7620) were read line by line. Also read, because chapters 5 and 6 point at them:
  2.3-2.5, 2.8, 2.13, 3.7-3.9, 4.1.3-4.1.6, 4.2.3-4.2.4, 4.3, 4.5, 4.6, 7.1 (end), 7.2-7.5,
  7.9, 7.10, appendix F (BNF) and appendix G (restrictions).
- **UG** = "PLANC - User Guide and Reference Manual", ND-860117-6 EN. Used only where the RM is
  unclear. The UG describes a LATER compiler (it names an "I-version", UG 6315). A thing that is
  only in the UG may not exist in PLANC-500 G. Every such thing is marked "UG only".
- **Measured** = `docs/measurements/lexer-2026-10-11.md` in this repository.

How to read this file:

- "printed" means the exact characters in the scanned text, damage included.
- "taken as" is the reading used here. It is given only where the prose around the example, the
  BNF, or a measurement settles it. Where nothing settles it, the row says so and the case is
  in section 5.
- "not stated" means the manual does not say. Nothing is filled in by guessing.

The scan is damaged around the store operators. In chapters 5 to 7 the store operator `=:` is
printed as `=`, `:=`, `=::`, `::`, `::=`, `∶=` and, sometimes, correctly as `=:`. The change
operator `:=:` is printed as `:=`, `∶:=` and `∶:`. The spelling `=:` and `:=:` is fixed by the
BNF (RM 14341), by the prose at RM 5679, and by the measured token list.

---

## 1. Operators

### 1.1 How priority works

| Rule | Text | RM |
|---|---|---|
| P-1 | Each operator has a priority. The highest priority operators are worked out first. Their results replace the operator and its operands. | 6119 |
| P-2 | "For operators of the same priority, evaluation is from left to right." | 6119 |
| P-3 | Parentheses make a part of an expression be worked out on its own, as one operand. | 6121, 6387 |
| P-4 | A user routine call counts as an operator with priority 11. | 7828, 7995 |
| P-5 | A routine whose name is the same as a predefined operator or standard routine (the manual names `+`, `*`, `ABS`) gets the priority of that operator. | 7830, 7995 |
| P-6 | Standard routines also have priorities. They are in the table at RM 8888-8992. | 8601 |
| P-7 | The store and change operators have TWO priorities: 1 on the left side, 12 on the right side. | 6146, 6154-6159 |
| P-8 | The compiler works out an expression at compile time if it can (for example when it holds literals only). | 6097 |
| P-9 | The stated order is "for explanatory purposes". The real order is not fixed as long as the result is the same, and part of an expression may not be worked out at all. | 6450 |

P-2 and P-9 pull in different directions. See D-15 and D-16.

### 1.2 The operator table

"Binding": every binary operator binds to the left (P-2; the UG says the same at UG 6361:
"all binary operators and standard routines are left associative"). A unary operator stands in
front of its operand in every example in the manual.

"Integer" below always means INTEGER with any RANGE modification. "Real" means REAL with any
PRECISION modification.

| Symbol as printed | Taken as | Priority | Binding | Operand types | Result type | What it does | RM |
|---|---|---|---|---|---|---|---|
| `=` (table RM 6156), `=:` (RM 5679, 14341) | `=:` | 1 on the left, 12 on the right | left | "all simple, composite and predefined". Both sides the same type. Integer ranges may differ. Real precisions may differ. | Value: the same value as just before the store (RM 6163). Type: not stated. | **Store.** Puts the value on its left into the data-element on its right. | 6146-6163 |
| `:=` (table RM 6158), `:=:` (RM 14341) | `:=:` | 1 on the left, 12 on the right | left | "all simple". Both sides the same type. | Value: what the right-hand data-element held BEFORE the store (RM 6221). Type: not stated. | **Change.** Stores exactly as `=:` does, but the expression carries on with the old value of the target. | 6158, 6219-6248 |
| `OR` | `OR` | 2 | left | integer, Boolean, set. Both the same kind. Integer ranges may differ. | Same type as the operands. For two integer ranges: the larger range. | Inclusive or. Integer: on every bit. Set: union. | 6439, 6444-6446, 6495-6497, 5710 |
| `XOR` | `XOR` | 2 | left | as `OR` | as `OR` | Exclusive or. Integer: on every bit. Set: members that are in exactly one of the two sets. | 6440, 5711 |
| `AND` | `AND` | 3 | left | as `OR` | as `OR` | Logical and. Integer: on every bit. Set: intersection. | 6438, 5709 |
| `NOT` | `NOT` | 4 | unary, in front | integer, Boolean, set | Same type as the operand | Logical negation. Integer: every bit turned. Set: all possible members that are not in the operand. | 6441, 5712 |
| `IN` | `IN` | 5 | left | Left: integer, enumeration or pointer. Right: either a LIST of values of the same type as the left side, or a SET whose base type the left side fits. | Boolean | Membership test. | 6565, 6578, 5643-5645 |
| `=` | `=` | 6 | left | integer, real, set, enumeration, pointer, bytes, record. Both the same type. Integer ranges may be mixed. Real precisions may be mixed. | Boolean | Equal. Sets: same members. | 6559, 6567, 6580, 5637 |
| `><` | `><` | 6 | left | as `=` | Boolean | Not equal. Sets: at least one member of one set is not in the other. | 6560, 5638 |
| `>=` | `>=` | 6 | left | integer, real, set, enumeration, pointer, bytes (NOT record) | Boolean | Greater than or equal. Sets: right side is a subset of the left side. | 6561, 5639 |
| `<=` | `<=` | 6 | left | as `>=` | Boolean | Less than or equal. Sets: left side is a subset of the right side. | 6562, 5640 |
| `>` | `>` | 6 | left | as `>=` | Boolean | Greater than. Sets: right side is a true subset of the left side. | 6563, 5641 |
| `<` | `<` | 6 | left | as `>=` | Boolean | Less than. Sets: left side is a true subset of the right side. | 6564, 5642 |
| `+` | `+` | 8 | left | integer, real. Both integer or both real. Ranges may be mixed. Precisions may be mixed. | Same kind as the operands. For mixed sizes: the larger range or the larger precision. | Addition. | 6264, 6258, 6276-6278 |
| `-` (binary) | `-` | 8 | left | as `+` | as `+` | Subtraction. | 6265 |
| `SHIFT` | `SHIFT` | 8 | left | integer only, both sides | integer (which size: not stated) | Shifts the bits of the left operand. Right operand positive: to the left. Negative: to the right. Signed left operand: "the sign bit is not affected by left shifts and it is extended for right shifts". Unsigned (non-negative range): zeros come in at both ends. | 6272, 6302-6304 |
| `*` | `*` | 9 | left | as `+` | as `+` | Multiplication. | 6267 |
| `/` | `/` | 9 | left | as `+` | as `+` | Division. Integer division gives no remainder; use `MOD`. | 6268, 6288 |
| `-` (unary) | `-` | 10 | unary, in front | integer, real | same as the operand | Negation. | 6266 |
| `++` | `++` | 10 | unary, in front | integer, real, simple pointer | not stated in the table; the example says `++i` "has the same effect as i+1 =: i" | Adds one to the variable AND gives the new value. | 6273, 6377-6380 |
| `--` | `--` | 10 | unary, in front | integer, real, simple pointer | as `++` | Subtracts one from the variable AND gives the new value. | 6274, 6382-6385 |
| `**` | `**` | 11 | left | Left: integer or real. Right: integer ONLY. | Table says "integer, real". Which one for which operands: not stated in the RM. UG 6555: integer for an integer left side, real for a real left side. | Exponentiation. | 6269, 6300 |
| `ABS` (number) | `ABS` | 11 | unary, in front | integer, real | same as the operand | Absolute value. | 6270, 6276 |
| `ABS` (set) | `ABS` | 11 | unary, in front | set | integer | "the maximum number of members declared for the operand set". NOT the number of members now in the set. The example gives 8 for a set over an 8-value enumeration that holds 4 members. | 6442, 6448, 6537-6538 |
| `MOD` | `MOD` | 11 | left | integer only, both sides | integer (which size: not stated) | "the remainder after dividing the first operand value by the second operand value". | 6271, 6302, 6314 |
| user routine name | - | 11 (or P-5) | see E-020 to E-026 | as the routine is declared | the declared out-value | Calls the routine. | 7828, 8197 |
| `CONVERT` | `CONVERT` | 11 | left operand is the value; right operand is a TYPE, not a value | Left: integer or real. Right: an integer or real data type. | the type named on the right | Converts between the integer and real data types. | 6639, 6647, 8913 |
| `FORCE` | `FORCE` | 11 | as `CONVERT` | Left: a data-element of any type. Right: any data type of EXACTLY the same size. | the type named on the right | Takes the stored value as it is and treats it as the other type. | 6640, 6653, 6683, 6698, 8916 |
| `ADDR` | `ADDR` | 14 | routine with no in-value, one parameter | an identifier of any data type (simple, composite, predefined, user defined, a routine, a subarray) | an address (pointer) | Gives the address of the data-element. | 8603-8607, 8890, 5006 |
| `IND` | `IND` | 14 | routine with no in-value, one parameter | a pointer | the type the pointer is qualified for | Gives the data-element the pointer points at. Can also call a routine through a routine pointer. | 8685-8687, 8917, 7834-7854 |

Rows that are in the UG only (the RM has no priority for them):

| Symbol | Priority | What the UG says | UG |
|---|---|---|---|
| `.` | 13 | record component access is a binary operator with priority 13 | 2901, 6685 |
| `:` (range) | 7 | range designator | 2888, 6026, 6803 |
| `,` (list) | 6 | list item separator, a binary operator with no out-value | 6019, 6608 |
| `RETURN`, `ERRETURN` | 1 | both are operators with priority 1 | 2882, 6074, 6125, 8033, 10063 |
| `//` | 8 | string concatenation of BYTES. Not in the RM at all. | 2889, 6025, 6726 |

Other standard routines and their priorities, from the RM table (RM 8888-8992). A parser needs
them because they are written like operators:

- priority 5: `APPEND`, `INSERT`, `REMOVE` (in-value on the left, list or set on the right; RM 5999, 5800, 5824)
- priority 14: `INISTACK`
- priority 11: `BIT`, `BIT_POSITION`, `BIT_SIZE`, `BLOCKSIZE`, `CLOSE`, `DISPOSE`, `FILESIZE`,
  `INPUT`, `MAXINDEX`, `MININDEX`, `MONITOR_CALL`, `NEW`, `OPEN`, `OUTPUT`, `PRED`, `SIZE`,
  `SUCC`, `TYPEOF`

Measured: `MOD ABS IN AND SIZE OUTPUT` are names in the outermost scope, not reserved words.
A program may declare them again and gets only a warning.

### 1.3 The store operator `=:` - exactly what the manual says

The table, as printed (RM 6154-6159):

```
| Operator | Priority      | Operation | Data types                  |
| =        | 1, left-side  | Store     | all simple, composite and   |
|          | 12, right-side|           | predefined                  |
| :=       | 1, left-side  | Change    | all simple                  |
|          | 12, right-side|           |                             |
```

The two sides, in the manual's words:

- RM 6146: "The assignment operators have a priority associated with each side of the operator.
  The left-side priority is the lowest possible priority, to ensure that the entire expression
  to the left of the operator has been evaluated before evaluation of the assignment operator."
- RM 6161: "the resulting value of the part of the expression, immediately to the left of the
  store operator, will be stored into the data-element associated with the operand immediately
  to the right of the store operator."
- RM 6163: "evaluation of a store operator does not change the resulting value of the expression
  during evaluation."
- The manual never says in words what the right-side priority 12 means. It only shows examples.

Types (RM 6148-6150):

- Both operands must be of the same data type.
- If both are integers of different ranges, or reals of different precisions, the value is
  converted first. If the target is too small the value is cut off and "no runtime error
  indication will be given".
- With composite operands the whole data-element is moved (a whole array, a whole record).
- More than one store may stand in one expression (RM 6144).

The manual's own examples, exactly as printed (RM 6177-6201). The store operator is printed
`=::` in all of them, and the first has a stray `#`:

| # | Printed | What the manual says it does | RM |
|---|---|---|---|
| 1 | `5#=::int` | stores the integer literal in `int` | 6177-6179 |
| 2 | `3+5=::int` | `+` has priority 8, the left side of the store has 1, so `+` is done first; 8 is stored in `int` | 6181-6183 |
| 3 | `intval=::int` | stores the value of `intval` in `int` | 6185-6187 |
| 4 | `2+2=::int1=::int2` | 4 is stored in `int1`; the value is still 4; the second store puts 4 in `int2` | 6189-6191 |
| 5 | `1+2=::int1+4=::int2` | 3 is stored in `int1`; then the second `+` gives 3+4; 7 is stored in `int2` | 6193-6195 |
| 6 | `5*4+1=::int` | 21 is stored | 6197-6199 |
| 6b | `5*(4+1)=::int` | 25 is stored | 6201-6203 |

Example 5 is the one that shows the right side: after `=:` only `int1` is taken as the target.
The `+4` that follows uses the value of the store (3), not `int1+4` as a target.

More verbatim uses outside chapter 5 that show the same thing:

- RM 6454: `IF ( i=1 OR 1.5+i=:r>10.1 ) THEN ...` - the store sits in the middle; `>10.1` is
  applied to the stored value.
- RM 8231: `@.realpart+follow.realpart=:local.realpart` - the dot is inside the target.
- RM 5973: `constcomplex =: IND( complexpointer )` - `IND` is inside the target.
- RM 8354: `twice(3=:int)` - a store inside an actual parameter.
- RM 6244-6248 (change example 3 below): the index of the target `c(b)` is worked out when the
  store is reached, after the change in front of it has already altered `b`.

A reading that fits every one of these (it is a reading, see D-04): treat `=:` and `:=:` as a
binary operator that binds on its left with strength 1 and takes a right operand with strength
12. In a precedence-climbing parser: `lbp = 1`, parse the right operand with `rbp = 12`. Only
things stronger than 12 go into the target: indexing, `.` (13 in the UG), `ADDR` and `IND` (14).
Then the store, as a whole, is the left operand of whatever follows.

### 1.4 The change operator `:=:` - exactly what the manual says

- RM 6219: "When evaluation of an expression reaches a change operator, the resulting value of
  the part of the expression, immediately to the left of the store operator, will be stored into
  the data-element associated with the operand immediately to the right of the store operator.
  This is identical to the store operator."
- RM 6221: "The resulting value, from evaluation of a change operator, is different to that of a
  store operator. The value of the data-element to receive the value to be stored by a change
  operator, immediately prior to evaluation of the change operator, will be the resulting value
  following evaluation of the change operator."
- Allowed types: "all simple" (RM 6158). Composite types are not listed.

The manual's examples, exactly as printed (RM 6226-6242). The scan put a ratio sign `∶` where a
colon or an equals sign stood, and dropped characters:

| # | Printed | Taken as (from the prose under each example) | What the manual says |
|---|---|---|---|
| 1 | `3∶=int` then `4∶:=int` | `3=:int` then `4:=:int` | 4 is stored in `int`; the value of the expression after the change operator is 3 (RM 6229) |
| 2 | `3∶=i`, `4∶=j`, `i∶:=j∶i` with the comment "% exchange the values of i and j" | `3=:i`, `4=:j`, `i:=:j=:i` | 3 goes into `j`; the result of the change is the old `j`, 4; "the second operator in the expression" stores 4 into `i` (RM 6236) |
| 3 | `1∶=a`, `2∶=b`, `0∶=c(1)∶=:c(2)`, `a∶:=b∶:c(b)` | `1=:a`, `2=:b`, `0=:c(1)=:c(2)`, `a:=:b=:c(b)` | 1 is stored in `b`, the value becomes 2 (the old `b`); then 2 is stored in `c(b)`, and `b` is now 1, so `c(1)` gets 2 and `c(2)` stays 0 (RM 6244-6248) |

So one `:=:` alone does NOT swap two variables. `x :=: y` copies `x` into `y` and leaves the
old `y` as the value of the expression. The swap in example 2 needs the second operator:
`i :=: j =: i`.

**The measurement fits.** With a = 3 and b = 4, `a:=:b` left a = 3 and b = 3. By RM 6219 the 3
goes into `b`. By RM 6221 the value of the expression is then 4, the old `b`. Nothing stores
that 4, so `a` keeps its 3. The measured result is what the manual describes.

The UG calls the same operator "swap" (UG 2868, 6846) and describes it the same way: it "swaps
an intermediate result in an expression with the contents of a variable" (UG 6864). UG 2939
gives `i :=: k =: l`: "k becomes three and l becomes nine".

### 1.5 `++` and `--`

- Present in the RM table (RM 6273-6274) and in the measured token list.
- They are unary operators, priority 10, for "integer, real, simple pointer".
- RM 6377-6380, verbatim: "`++i` has the same effect as i+1 =: i. The statement 2*(++i) will
  a) increment the previous value of i by one and store the result in i b) multiply the
  incremented value of i by 2 and store the resulting value in j".
- RM 6382-6385 says the same for `--i` with "decrement".
- So they change the variable and the value is the NEW value. Both examples put the operator in
  front. A form with the operator after the operand is not shown.
- The text talks about `j` but the printed statement `2*(++i)` holds no `j`. Characters are lost.
- UG 6597-6602: `++` takes an integer or a pointer; on a pointer it adds the size of the thing
  pointed at. The UG does not list real. See D-28.

### 1.6 Type rules: no automatic conversion

| Rule | Text | RM |
|---|---|---|
| T-1 | "in general, there is no automatic conversion of the operand data-elements to the data types required by a specific operator." All operands of an expression must be of one data type, or parts of it must give a result of the type needed next. | 6099 |
| T-2 | **Mixing integer sizes.** Integers of different ranges may be mixed in binary `+ - * /`, in `AND OR XOR`, and in the relations. The result of the arithmetic and logical ones is an integer "appropriate to hold the larger" of the two ranges. | 6276-6278, 6444-6446, 6567 |
| T-3 | **Mixing real precisions.** Reals of different precision may be mixed the same way. The result has the larger precision. Example: `REAL PRECISION (15) : r11`, `REAL PRECISION (7) : r12`, `… r11+r12 …` gives a REAL PRECISION (15) value. | 6276-6286 |
| T-4 | **Mixing integer and real is not allowed.** "The operands for a binary operator must both be either real or integer". To mix them, `CONVERT` one side. | 6258, 6639 |
| T-5 | The one exception in the text: `**` takes an integer or real left operand and an integer right operand. | 6300 |
| T-6 | `MOD` and `SHIFT` take integers only and give an integer. | 6302 |
| T-7 | Store and change: same data type on both sides; integer ranges and real precisions are converted; a value that does not fit is cut off without any runtime error. | 6148 |
| T-8 | Every relation gives a Boolean. All relations except `IN` need both operands of the same data type. | 6567, 6580 |
| T-9 | Pointers used with relations are compared as unsigned integers. | 4265 |
| T-10 | An actual parameter of the same base type but another size than the formal parameter is accepted; "precision may be lost". | 7983 |
| T-11 | An expression before `RETURN` must have the type of the declared out-value. This is checked at compile time. | 7912, 8413 |
| T-12 | The expression before `ERRETURN` must be INTEGER. | 8421 |

`CONVERT` (RM 6631-6681):

- General form as printed: `identifier CONVERT data-type` (RM 6647).
- "Convert between the various integer and real data types" (RM 6639).
- The result is a temporary value "which should be stored with one of the assignment operators"
  (RM 6642), but it is also used inside expressions.
- Verbatim (RM 6677-6680):

```
int CONVERT REAL =:rl
% use conversion within expression
3.0+2.0*(int CONVERT REAL)=:rl
% note, parentheses not required, but they help visually
```

- Also used without a store, RM 7493: `WHILE colelement CONVERT REAL < limitsum/4.0`.
- How a real is turned into an integer (rounded or cut) is not stated.

`FORCE` (RM 6640, 6683-6709):

- General form as printed: `identifier FORCE data-type` (RM 6653).
- "may be used with any mixture of simple, composite, predefined or user specified data types"
  (RM 6683).
- The target type "should be exactly the same size as the originating data-element" (RM 6698).
- Verbatim (RM 6692, 6695): `int FORCE REAL POINTER ...` and `int1 FORCE colour ...`.
- Wrong size, verbatim (RM 6703-6707): `INTEGER1 : int` / `int FORCE REAL ...` "will give
  unpredictable results. A compile time message will occur."

---

## 2. Expression forms

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| E-001 | An expression is made of operators and operands. Operands are literals, identifiers or routine invocations. | 6095, 6099 | `integ1+integ2` (RM 6103) |
| E-002 | PLANC has no assignment statement. A statement that works something out IS an expression, and the stores are operators inside it. One expression may store several values, or none. | 6097, 6144 | `2+2=::int1=::int2` (RM 6189, printed) |
| E-003 | An expression that only calls a routine with no out-value has no value and stores nothing. | 6097 | `newpage` (RM 6922) |
| E-004 | A data-element is a literal, or an identifier, or an identifier with indexes, or an identifier with record components. | 14332-14333 | `usteam.captain.familyname` (RM 5396) |
| E-005 | **Parentheses.** A part in parentheses is worked out as a whole and then used as one operand. | 6121, 6387 | `(x+y)/(x+z)` (RM 6405) |
| E-006 | **Array element.** `array-ident(index-expr[,index-expr] ...)`. Each index is an expression of integer or enumeration type, matching the index set. The number of indexes must be the number of index sets. | 4847-4856 | `TRUE::bool1(1+1)` (RM 4864, printed; `::` is `=:`) |
| E-007 | **BYTES arrays with more than one dimension:** the last index may be left out. The reference is then the whole string. | 4874-4882 | `b1(1)=:b2` (RM 4881) |
| E-008 | **Subarray.** An index may be a range `low:high`. Each range must lie inside the declared index set. A subarray is used as one thing. | 4993-5004, 14198 | `rvector1(4:8):=rvector2(24:28)` (RM 4999, printed; `:=` is `=:`) |
| E-009 | **Implied subarray.** For an array of two or more dimensions the last one or more indexes may be left out. An element of it is reached by a second index list. | 5008-5018 | `twod(10)::oned` and "the form twod(10) (2)" (RM 5016, 5018; `::` is `=:`) |
| E-010 | **Whole array.** An array name alone stands for the whole array. `=:` between two arrays copies all of it; both must have "identical declaration characteristics". A single value stored into an array name is put in EVERY element. | 4912-4946 | `5+3**2::iarray  % stores 14 in each array element` (RM 4946, printed) |
| E-011 | **Dot notation.** `data-el-ident.comp-ident`. If the component is itself a record, another dot and component follow. | 5338, 5355 | `usteam.captain.familyname= ...` (RM 5396, printed) |
| E-012 | The name in front of the dot may be a record OR a pointer to a record. The manual lists three forms that "all access the same data-element". | 5343-5349 | `rec.element`, `recp.element`, `ADDR rec.element` |
| E-013 | **Whole record.** `=:` between two records of the same record type copies the record. | 5401 | `NDaddress::myaddress` (RM 5420, printed; `::` is `=:`) |
| E-014 | **In-value name.** Inside a routine with an in-value, `@` stands for the in-value and has its type. For a composite in-value `@` goes in front of the normal component reference. In nested routines `@` is the in-value of the innermost routine. | 7867, 7876, 7900 | `@.field1*2:=out` (RM 7889, printed; `:=` is `=:`) and `2.0*@ RETURN` (RM 7936) |
| E-015 | **`IND`.** `IND(pointer)` is the data-element pointed at. It can be read, stored into, indexed. | 8687, 5957, 5973 | `IND (arraypointer) (1,10) =: r1l` (RM 5957) and `constcomplex =: IND( complexpointer )` (RM 5973) |
| E-016 | **`ADDR`.** `ADDR(identifier)` gives the address. If the parameter is a routine, it must NOT be in parentheses, and the result is the address of the routine even if the routine has an out-value. `ADDR(ADDR(array))` does not work. | 8603-8607, 14595-14597, 14703 | `ADDR myfirst =: mypointer` (RM 7852) and `ADDR(r1):=anyrecptr` (RM 6052, printed) |
| E-017 | **`NIL`** is the pointer value that points at nothing. It may be stored into a pointer anywhere. | 4230 | `myrecord : r3:={ NIL,3 }` (RM 7303, printed with braces) |
| E-018 | **Implied range** `a:b`. Three forms: two literal values, two expressions worked out at run time (integer or enumeration), or two pointer names for a linked list. The second value must be greater than or equal to the first, or the list is empty. What the range means depends on the statement it stands in. | 3854-3878 | `2*(3+1) : 10**2` "specifies the list of integer values 8, 9, 10, ... , 99, 100" (RM 3887-3890) |
| E-019 | **Pointer implied range** `head:link`. The part before the colon is a pointer to the first record. The part after the colon is the NAME OF THE COMPONENT in the record that holds the link. The list ends at a NIL link. | 3332, 4279-4281 | `frontptr INSERT listhead:linkptr` (RM 6040) |
| E-020 | **Routine call, no in-value, no out-value.** The statement holds nothing but the routine name and its actual parameters. Nothing may stand in front of it and it must end the expression. | 8086 | `add(first,second,total) % total = 12.0` (RM 8106) |
| E-021 | **Routine call, no in-value, with out-value.** Name plus parameter list acts like an identifier with a value. | 8122 | `5+twice(3)+4=:int % result is 5+6+4=15` (RM 8135) |
| E-022 | **Routine call with in-value, no out-value.** The in-value stands in front of the name. The call must end the expression. | 8146 | `(int1+int2*int3) inentry` (RM 8176) |
| E-023 | **Routine call with in-value and out-value** (`invalue rtn(params)`). The in-value stands in front, the parameters behind in parentheses, and the out-value is used in the rest of the expression. | 7953, 7997, 8197 | `2+invalue artn (p1actual,p2actual)+3=:localint` with the comment `% evaluation becomes 2+1+3, i.e. localint=6` (RM 8019-8020) |
| E-024 | The in-value is what binds to the routine at priority 11. To use a longer expression as in-value, put it in parentheses. | 7995 | `(int-9) artn (2.0*plactual,p2actual)+3=:localint` with `% evaluation becomes (-4) artn (...) +3` (RM 8053-8054) |
| E-025 | **Parameters.** Actual parameters are expressions or identifiers, separated by commas, in parentheses, right after the routine name. There must be one for each formal parameter. If the routine has exactly ONE formal parameter the parentheses may be left out. | 7953, 7993 | `cpx1 +! cpx2 =: cpx3 % result is 4+6i` (RM 8267) |
| E-026 | A WRITE-only formal parameter needs "explicit actual parameter data-elements". An expression is not allowed there. For READ WRITE the manual shows a store inside the parameter as valid and a plain sum as invalid. | 8295, 8351-8357 | `twice(3=:int)` valid; `twice(3+2*5)` "is invalid" (RM 8354-8357) |
| E-027 | A call through a routine pointer is made with `IND`. Only routines at the outer level of a module can be called this way. `IND` cannot take a pointer to a routine that has an in-value. | 7834, 14593 | `IND mypointer` (RM 7854) |
| E-028 | **`CONVERT`** and **`FORCE`**: value on the left, a data TYPE on the right. | 6647, 6653 | `int CONVERT REAL =:rl` (RM 6677) |
| E-029 | **Set constructor** (unnamed set with a constant group of members). General form `set-data-type (memb-list)`. The members are literals or literal expressions, each at most once; ranges are allowed. An empty list gives the empty set. The examples print braces, not parentheses. | 5753-5784 | `tnumbers {1,3,5:10} =: numbers` and `tcolour { } =:luckyset  % no luck at all !` (RM 5778, 5784, printed) |
| E-030 | A set constructor "must not be the first statement of a routine, unless the entire statement is contained within parentheses". | 5787 | - |
| E-031 | A bare member list without the set type in front is a compile error in an executable statement. | 5689-5695 | `{1,3,5,7,9}=::numbers` "will give a compile error" (RM 5692, printed) |
| E-032 | **`INSERT` / `REMOVE` on sets.** `member INSERT set` and `member REMOVE set`. The member may be an expression worked out at run time. | 5800-5843 | `int*2 INSERT numbers` (RM 5819) and `int+5 REMOVE evens` (RM 5843) |
| E-033 | **`INSERT` / `APPEND` / `REMOVE` on linked lists.** `rec-pntr INSERT list-pntr-range`. | 5996-6006 | `backptr APPEND listhead:linkptr` (RM 6046) |
| E-034 | **`IN` with a list.** The right side is a list of literals, constant names, names, run-time expressions or implied ranges, all of the type of the left side. | 6578 | `.. int1-2 IN 1:100,2*int2 .. % resulting value TRUE` (RM 6599) |
| E-035 | **`IN` with a set.** The right side is a set; the left side must be a possible member value, and may be a run-time expression. | 6578 | `.. 1+3 IN odds .. % resulting value FALSE` (RM 6618) |
| E-036 | **`NEW`.** `NEW data-type [IN int-array-ident]` gives a pointer to a new data-element. For arrays the index sets follow the type. | 5862-5882 | `NEW REAL IN store::rlptr` (RM 5902, printed; `::` is `=:`) and `NEW ( doublereal{1:5,0:10} ) =: arraypointer` (RM 5954, printed with braces) |
| E-037 | **`ERRCODE`** is a system variable of integer type. It may be read in an expression. | 8429, 3395 | - (no example in the RM) |
| E-038 | **`BIT`.** `BIT(ident, bitnumber)` reads or stores one bit as a Boolean. The bit number must be an integer literal or constant. | 8625-8634, 8892-8893 | `BIT(int,3):=b11` (RM 8631, printed; `:=` is `=:`) |
| E-039 | **`MININDEX` / `MAXINDEX`.** `MAXINDEX(array-identifier, dimension-number)`. The dimension number must be an integer literal, not a name and not an expression. | 8715-8743 | `FOR rowelement IN 1:MAXINDEX(square,1) DO` (RM 7320) |
| E-040 | **Order of side effects.** A routine call inside an expression may change a data-element that is used later in the same expression. | 6099 | - |
| E-041 | **A store between two routine names.** With an in-value/out-value routine written between two stores, "the value of i will be the value stored in j, not the out-value of the routine invocation". | 7999-8005 | `... i =: rtn =: j` (RM 8002) |
| E-042 | **Operands may be skipped.** In `IF ( i=1 OR 1.5+i=:r>10.1 ) THEN ...`, if `i` is 1 the value is known to be TRUE after the first test and "no value will be stored into r". | 6452-6456 | as quoted |
| E-043 | **Sub-expressions in either order.** In `(x+y)/(x+z)` "either x+y or x+z may be evaluated first". `x+y+z` "may add x to y and then add z, or it may add y to z and then add x". Use parentheses to force an order. | 6406, 6411-6421 | `(x+y)+z` (RM 6420) |
| E-044 | **Literal expressions** (compile-time). Integer: `+ - * / ** MOD ABS SHIFT NOT AND OR XOR MININDEX MAXINDEX SIZE`. Real: `+ - * / ABS`. Boolean: `NOT AND OR XOR`, and the relations with integer operands only. Parentheses may be used. | 3642-3745 | `INTEGER : int3:=1777B AND 17B` (RM 3685) |
| E-045 | A user routine with an out-value may be called without storing the out-value. The compiler gives no message. | 14649 | - |
| E-046 | A data-element declared WRITE-only can be read in an expression without a compile error; the result is unpredictable. | 14647 | - |

---

## 3. Statements

"ex-stmts" below is the manual's word for "a group of executable statements".

### 3.1 Lines, separators, labels, plain expressions

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-001 | One statement per line is the normal form. The end of the line ends the statement. A statement MAY end with `;`, and `;` lets several statements share a line. | 3473-3475, 3370 | `INTEGER : int1,int2 ; REAL : r1l ; BOOLEAN : bool1` (RM 3481) |
| S-002 | `&` at the end of a line joins the next line to it. | 3485 | `matrix[rowelement,colelement]+rowsum[rowelement] &` / `::rowsum[rowelement]` (RM 7486-7487, printed) |
| S-003 | A statement that holds a MACRO call, an INLINE routine call or `$INCLUDE` may end with `;` but nothing may follow the `;` on that line. | 14591 | - |
| S-004 | **Expression statement.** An expression on its own is an executable statement. | 6097, 14304 | `gross - tax(gross)::nett` (RM 6934, printed; `::` is `=:`) |
| S-005 | **Label.** `label-ident : executable-statement`. A label has no data-element. It may stand only at the start of an executable statement. | 4285-4289 | `lab1 : 1:=int1  % any executable statement` (RM 6872, printed; `:=` is `=:`) |
| S-006 | **Label declaration.** `LABEL : name[,name]...`. "Labels must be declared if they are to be referred to by GO statements". | 4291-4296 | `LABEL : lab1,loop,next` (RM 4296) |

### 3.2 GO

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-007 | `GO label-identifier`. Jumps without condition to another statement "within a routine". The label must be declared within the scope of the GO. | 6845-6853 | `GO lab1  % transfer to statement 'lab1'` (RM 6874) |
| S-008 | A jump INTO a FOR - ENDFOR or DO - WHILE - ENDDO loop "may have unpredictable results". The manual warns; it does not say the compiler rejects it. | 6857 | - |
| S-009 | A GO may leave a loop and may leave an exception handler. | 7085, 7100, 7604, 8443 | `GO next` inside `DO ... ENDDO` (RM 7100) |

### 3.3 IF

| Id | Rule | RM |
|---|---|---|
| S-010 | Form, verbatim (RM 6882-6888): | 6879-6894 |

```
IF expr THEN
   ex-stmts
[ELSIF expr THEN
   ex-stmts]...
[ELSE
   ex-stmts]
ENDIF
```

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-011 | `expr` must give a Boolean. | 6893 | `IF currentline+lines > linesperpage THEN` (RM 6920) |
| S-012 | If the IF expression is TRUE its group runs, then control goes to the statement after ENDIF. If FALSE, each ELSIF expression is tried in order; the first TRUE one runs its group and control goes after ENDIF. The ELSE group runs only if the IF and every ELSIF gave FALSE. With no ELSIF and no ELSE, control goes after ENDIF. | 6896-6912 | RM 6945-6955 (IF - ELSIF - ELSE) |
| S-013 | IF statements may be nested, and any executable statement may stand inside. ENDIF is always needed. | 6879, 2927, 2936 | RM 6970-6982 |

### 3.4 CASE

Form, verbatim (RM 7005-7012):

```
CASE expr
  INCASE value-list
    ex-stmts
  [INCASE value-list
    ex-stmts]...
  [ELSE
    ex-stmts]
ENDCASE
```

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-014 | `expr` may have at most 256 different values. It must be a) an enumeration with at most 256 values, or b) "integers ranging between 0 and 255". | 7018 | `CASE thisday` (RM 7048) |
| S-015 | `value-list` is "a list of integer or enumeration literal values". It may be an implied range. All values must be of the type of `expr`. | 7019-7023 | `INCASE monday : thursday` (RM 7053) |
| S-016 | No value may appear more than once in all the value-lists of one CASE. | 7023 | - |
| S-017 | Only one group runs. The others are skipped. | 7002 | - |
| S-018 | The ELSE group runs when the value is valid but in no value-list. "If the value-lists do not contain all possible values, an ELSE must be present." | 7025 | `ELSE` / `% control comes here only for the value friday` (RM 7055-7056) |
| S-019 | If the value is invalid (for example outside a defined integer range) the whole CASE is skipped, unless there is an ELSE; then the ELSE group runs. | 7027 | - |
| S-020 | For an INTEGER RANGE the lower bound must be 0. "The values actually checked currently are 0 and the nearest higher power of 2 to the upper bound." | 7039 | - |

### 3.5 DO

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-021 | `DO` ex-stmts `ENDDO`. The group runs again and again. There is no count and no end test of its own. | 7073-7085 | `DO` ... `IF value > limit THEN` / `GO next` / `ENDIF` / `ENDDO` (RM 7094-7102) |
| S-022 | The loop is left by a GO, or by a WHILE statement inside it (S-036). Without either it never ends. | 7085, 7370 | - |

### 3.6 FOR

Form, verbatim (RM 7117-7121):

```
FOR control-ident IN [REVERSE] list DO
   ex-stmts
   [EXITFOR
   ex-stmts]
ENDFOR
```

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-023 | `control-ident` is an identifier whose type matches the values of the list. `list` is "a list of data-elements of INTEGER, ENUMERATION, ARRAY or POINTER data type". The `DO` is part of the form. | 7126-7128, 2898 | `FOR count IN 1:n DO` (RM 2902) |
| S-024 | The control identifier takes the values of the list in the order written. It may be used inside the loop. Changing it "may interfere with orderly control of the loop". | 7131 | - |
| S-025 | **List of single values.** Integer, enumeration or pointer values, as literals or as run-time expressions. The expressions are worked out once, when the loop starts. Changing the variables used in them later does not change the loop. | 7147 | `FOR intcontrol IN 1,5,15,3,17 DO` (RM 7203); `FOR colour IN pink,grey,red,brown DO` (RM 7212); `FOR ptrcontrol IN ptr1,ptr2,ptr3 DO` (RM 7222) |
| S-026 | **Implied ranges.** A range of integer or enumeration type may be any item of the list, or the whole list. Bounds that need run-time work are worked out once, when the loop starts. | 7149 | `FOR intcontrol IN 1:10,21,24,51:60,101 DO` "to be executed 23 times" (RM 7231-7232); `FOR intcontrol IN int1,int2:int3*2 DO` (RM 7251) |
| S-027 | **Empty range.** If the end value of a range is smaller than its start value the range gives zero passes. This is tested when the loop starts: at compile time if both values are known then, otherwise at run time. | 7171 | `FOR colelement IN 1:rowelement-1 DO` (RM 7322) |
| S-028 | **Where the test is.** The test for "all done" is at the END of the loop body. Stepping through a range also happens at the end. If the body sets the control identifier "greater than or equal to the final value of the range", the stepping through that range stops. | 7169 | - |
| S-029 | **Arrays, integer control.** The list may hold one or more one-dimensional arrays. With an integer control identifier it takes the index values of each array in turn. | 7151 | `FOR intcontrol IN arreall,arrealt2 DO` with `% control identifier takes the values 1,2,3,1,2,3,4,5,6,7` (RM 7272-7274) |
| S-030 | **Arrays, pointer control.** The control identifier may be a pointer of the element type of the array. It takes the addresses of the elements. Then only ONE array may be in the list. Not allowed for a PACKED array whose elements are smaller than the smallest addressable unit. | 7153 | `FOR ptrcontrol IN arreall DO` (RM 7283) |
| S-031 | **Pointer implied ranges.** The list may hold one or more `head:link` ranges, to step through the records of a linked list. When the list runs out the control identifier is NIL. | 7155, 7177-7185 | `FOR ptrcontrol IN listhead:linkptr DO` ... `ENDFOR` / `% now the value of ptrcontrol is NIL` (RM 7307-7310) |
| S-032 | **REVERSE.** Applies to EACH implied range in the list: the range is run from its last value down to its first. The order of the items of the list is not changed. Ranges must still be written in rising order. REVERSE also applies to arrays in the list: from the upper bound down to the lower bound. REVERSE "may not be used with a Pointer implied range". | 7157-7159 | `FOR intcontrol IN REVERSE 1:10,21,24,51:60,101 DO` with `% 10,9,...,1,21,24,60,59,...,51,101` (RM 7240-7243) |
| S-033 | **EXITFOR.** If present, its group runs when "all the list values are exhausted". Then control goes to the statement after ENDFOR. If the loop is left in any other way the EXITFOR group is NOT run. | 7175 | RM 7347-7356 (example 11) |
| S-034 | **After the loop** the control identifier has an unpredictable value. This is already so inside the EXITFOR group. (Pointer implied range: NIL, S-031.) | 7131, 7185 | - |
| S-035 | DO - ENDDO, IF - ENDIF and inner loops must lie wholly inside the FOR - ENDFOR. Loops may be nested to any depth the compiler's memory allows. | 7173 | RM 7320-7327 (nested loop) |

**FOR over a SET:** the RM text of 6.5 does not list SET as a kind of FOR list (RM 7128,
7145-7155). The BNF writes `FOR <identifier> IN <set> DO` (RM 14381) and never defines `<set>`.
The UG has a loop over a set (UG 1403-1407): `FOR SingleColour IN Green DO`. See D-59.

### 3.7 WHILE and EXITWHILE

Forms, verbatim (RM 7375-7381 and RM 7387-7395):

```
DO
  ex-stmts
  WHILE expr
    ex-stmts
    [EXITWHILE
      ex-stmts]
ENDDO
```

```
FOR control-ident IN [REVERSE] list DO
  ex-stmts
  WHILE expr
    ex-stmts
    [EXITWHILE
      ex-stmts]
  [EXITFOR
    ex-stmts]
ENDFOR
```

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-036 | `WHILE expr` is a statement used INSIDE a DO - ENDDO or FOR - ENDFOR loop. `expr` must give a Boolean. Each time it is reached: TRUE - carry on with the next statement. FALSE - leave the loop; control goes to the statement after ENDFOR or ENDDO. | 7370, 7400, 7404 | `WHILE NOT endoffile` (RM 7434) |
| S-037 | A WHILE "may be placed anywhere within the group of executable statements of a loop". Any number of WHILE statements may be in one loop. | 7408 | `WHILE rowsum[rowelement] < limitsum` and `WHILE colelement CONVERT REAL < limitsum/4.0` in one loop (RM 7490-7493, printed) |
| S-038 | **EXITWHILE.** If present, its group runs "as soon as the loop exit action begins, as a consequence of the relevant WHILE statement". | 7406 | `EXITWHILE` / `closefile` / `ENDDO` (RM 7441-7444) |
| S-039 | If a FOR loop has both EXITWHILE and EXITFOR, leaving through a WHILE runs the EXITWHILE group and NOT the EXITFOR group. | 7406 | - |
| S-040 | The manual shows a WHILE inside an IF inside the loop. | 7456-7458 | `IF NOT checkvalid THEN` / `WHILE FALSE` / `ENDIF` (RM 7456-7458) |

UG only: a loop has zero or more WHILE statements and ONE optional EXITWHILE, which serves all
of them (UG 1336, 1348-1355). "If both EXITWHILE and EXITFOR are used, then EXITWHILE must come
before EXITFOR" (UG 1389).

### 3.8 ASSERT

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-041 | `ASSERT expr`. `expr` must give a Boolean. TRUE: control goes to the next statement. FALSE: an error condition arises (ASSERTFALSE) and control goes where the handling of ASSERT errors says. | 7513-7523 | `ASSERT int2 < 1 AND red IN mycolours` (RM 7529) |
| S-042 | If an ASSERT is FALSE and the user has no `ON ASSERTFALSE` handler, a routine of the runtime system is called. Its declaration: ND-100 `ROUTINE SPECIAL VOID, VOID : assert_handler ALIAS '5FATA'`, ND-500 `ROUTINE SPECIAL VOID, VOID : assert_handler ALIAS '#FATA'`. A user routine loaded before the PLANC library replaces it. | 7612-7618 | - |

### 3.9 ON ... ENDON (exception handlers)

Form, verbatim (RM 7537-7539):

```
ON exception[,exception]... DO
  ex-stmts
ENDON
```

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-043 | A handler names one or more exception conditions, separated by commas. | 7537, 7549 | `ON STACKERROR, OVERFLOW DO` / `int2 ERRETURN` / `ENDON` (RM 7607-7609) |
| S-044 | The conditions: `ASSERTFALSE` (an ASSERT gave FALSE); `OVERFLOW` (arithmetic overflow; only hardware checks raise it); `POINTERERROR` (use through a NIL pointer - "not implemented"; raised by `NEW ... IN` when the space is too small); `RANGEERROR` (array index or integer range error - "not implemented"); `ROUTINEERROR` (a called routine left by ERRETURN); `STACKERROR` (stack overflow or underflow - "not implemented"). | 7559-7577 | - |
| S-045 | **Where a handler is in force.** "An exception condition will be sensed only in the source code following the ON statement - ENDON statement group of source statements, within a routine." It is a rule about the ORDER OF THE SOURCE TEXT, inside one routine. | 7549 | - |
| S-046 | **Which handler is chosen.** "If more than one ON - ENDON exception handler appears in a routine, then the one immediately preceding the occurrence of an exception, in the source code, will be activated to handle the exception." | 7549 | - |
| S-047 | **Running a handler** "is similar to execution of a routine invocation. The ENDON is in this sense equivalent to the RETURN statement, passing control back to the place where that exception condition occurred." | 7579 | `ON ASSERTFALSE DO` / `0:=int1` / `GO out` / `ENDON` (RM 7602-7605, printed) |
| S-048 | **Ways out of a handler** that was entered because of an ERRETURN: a) ENDON "acts as if the last executed routine call had executed a RETURN" - the out-value and the WRITE parameters of that call then hold unpredictable values; b) a GO to a label; c) a RETURN or ERRETURN, which leaves the routine that holds the handler and goes to ITS caller. | 8431-8445 | - |
| S-049 | A ROUTINEERROR handler cannot set or repair the out-value or the output parameters of the routine that failed. | 7581 | - |
| S-050 | **No handler for ROUTINEERROR:** "an ERRETURN exit from the routine will be simulated. Control will pass back up the invocation hierarchy". | 7585 | - |
| S-051 | Stack overflow from recursive calls never enters a handler. `NEW` raises ROUTINEERROR with error code -1 if the allocation was in the stack and 0 if it was in another area. POINTERERROR is raised only on overflow from `NEW` "in a special area". | 7583 | - |
| S-052 | `ON OVERFLOW` does not catch overflow of unsigned integers. `ON ROUTINEERROR` does not work correctly in INLINE routines. | 14601, 14635 | - |
| S-053 | Errors in the input/output and open/close standard routines raise ROUTINEERROR, and `ERRCODE` then holds a value from the file system. | 9736 | - |

UG only, on the same points: for ASSERTFALSE, OVERFLOW and POINTERERROR the handler must be in
the SAME routine as the statement that raises the condition and stand before it in the text.
For ROUTINEERROR and STACKERROR it may also be in a routine up the call chain. With several
possible handlers "the last handler in the source before the triggering statement is used"
(UG 9401-9403). If the handler does not change the flow, "execution continues at the location
immediately following the instruction that triggered the condition" (UG 9405).

### 3.10 RETURN, ERRETURN, ERRCODE

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-054 | A routine is left when execution reaches a RETURN, an ERRETURN or the ENDROUTINE. Any number of RETURN and ERRETURN statements may be in one routine. | 8405 | - |
| S-055 | `[expression] RETURN`. The expression MUST be there if the routine has an out-value, and its value must be of the out-value type. RETURN hands the out-value back to the caller. | 8409-8413, 8425, 7912 | `2*invalue RETURN` (RM 8130); `localreal RETURN` (RM 7920); plain `RETURN` (RM 7979) |
| S-056 | RETURN or ENDROUTINE both give a normal exit. But a routine with an out-value must be left through a RETURN or an ERRETURN. The compiler checks that at least one RETURN is present if the out-value is not VOID. | 8423 | - |
| S-057 | `expression ERRETURN`. The expression must be INTEGER. | 8415-8421 | `int2 ERRETURN` (RM 7608) |
| S-058 | **Which handler an ERRETURN reaches.** Control goes back to the calling routine. "If the invoking routine has a ON ROUTINEERROR statement prior to the routine invocation statement, then control will be transferred to the beginning of that exception handling group of statements. Otherwise, control will be transferred to the next higher level in the routine invocation hierarchy, and so on, until a level is reached containing a routine exception handler, or the outer level is reached where the program execution will terminate ... and a runtime error message will be issued." | 8427 | - |
| S-059 | **ERRCODE.** An ERRETURN makes the value of its expression "available in the system variable, ERRCODE, which has a data-element of the integer data type". | 8429 | - |
| S-060 | After an abnormal exit the values of WRITE and READ WRITE parameters are NOT copied back to the caller. | 8293 | - |
| S-061 | `ERRETURN` is not available in routines declared STANDARD. (The manual prints "ERRRETURN" here.) | 7812 | - |

### 3.11 USING ... ENDUSING (RM section 5.6)

Form, verbatim (RM 6752-6758):

```
USING data-element-list
.
.
statements
.
.
ENDUSING
```

| Id | Rule | RM | Verbatim example |
|---|---|---|---|
| S-062 | "available from version G". Each item of the list is "an expression resulting in a RECORD data-element, or a pointer to a RECORD data-element". Items are separated by commas. | 6723, 6761 | `USING part(1)` / `'Power supply'   =: partname` / `19               =: partnumber` / `49.95            =: partcost` / `ENDUSING` (RM 6780-6784) |
| S-063 | Inside, the components of the listed records may be named by the component name alone. The statement opens a new scope that holds those component names. | 6763-6765 | - |
| S-064 | `USING v1, v2, ... vn` is the same as nested USING statements in that order. If `v1` and `v2` both have a component `F`, a plain `F` means the one of `v2`. The one of `v1` must be written `v1.F`. | 6787-6815 | - |
| S-065 | Each listed item is kept in a temporary pointer made at the USING. If a record pointer named in the list changes inside the block, plain component names still reach the record it pointed at when the block was entered. | 6819 | - |

---

## 4. Grammar

EBNF, built from the general forms in chapters 5 to 7 and checked against appendix F. Appendix F
itself is badly damaged for expressions (see D-74), so the expression part below follows the
priority tables. `{ x }` is zero or more, `[ x ]` is optional. Words in capitals are keywords.
`NL` is the end of a line that is not joined by `&`.

Things marked `(* D-nn *)` rest on a reading that must be measured.

```ebnf
(* ---------- statements ---------- *)

statement-seq   = { statement-line } ;
statement-line  = [ statement { ";" [ statement ] } ] NL ;      (* S-001; empty statements measured *)

statement       = [ label ":" ] unlabelled ;                     (* S-005; D-52 *)
unlabelled      = expression
                | go-stmt | if-stmt | case-stmt | do-stmt | for-stmt
                | while-stmt | assert-stmt | return-stmt | on-handler | using-stmt ;

label           = identifier ;
go-stmt         = "GO" label ;

if-stmt         = "IF" expression "THEN" statement-seq
                  { "ELSIF" expression "THEN" statement-seq }
                  [ "ELSE" statement-seq ]
                  "ENDIF" ;

case-stmt       = "CASE" expression
                  "INCASE" value-list statement-seq
                  { "INCASE" value-list statement-seq }
                  [ "ELSE" statement-seq ]
                  "ENDCASE" ;
value-list      = case-value { "," case-value } ;
case-value      = const-expr [ ":" const-expr ] ;                (* D-57 *)

do-stmt         = "DO" statement-seq [ exit-while ] "ENDDO" ;

for-stmt        = "FOR" identifier "IN" [ "REVERSE" ] for-list "DO"   (* D-58 *)
                  statement-seq
                  [ exit-while ]                                  (* D-60: order of the two *)
                  [ exit-for ]
                  "ENDFOR" ;
for-list        = for-item { "," for-item } ;
for-item        = operand-expr                                    (* one value, or an array name *)
                | operand-expr ":" operand-expr                   (* integer or enumeration range *)
                | operand-expr ":" identifier ;                   (* pointer range: head : link component; D-66 *)

while-stmt      = "WHILE" expression ;        (* only inside a DO or FOR body, at any depth; D-63 *)
exit-while      = "EXITWHILE" statement-seq ;
exit-for        = "EXITFOR" statement-seq ;

assert-stmt     = "ASSERT" expression ;

return-stmt     = [ expression ] "RETURN"
                | expression "ERRETURN" ;

on-handler      = "ON" exception { "," exception } "DO" statement-seq "ENDON" ;
exception       = "ASSERTFALSE" | "OVERFLOW" | "POINTERERROR"
                | "RANGEERROR" | "ROUTINEERROR" | "STACKERROR" ;

using-stmt      = "USING" expression { "," expression } statement-seq "ENDUSING" ;

(* ---------- expressions ---------- *)

(* Binary levels, weakest first. All bind to the left.            *)
(* A store is special: see the note under the grammar.            *)

expression      = or-expr { store-op target { tail } } ;          (* D-04 *)
store-op        = "=:" | ":=:" ;
target          = postfix ;        (* only what binds stronger than 12: name, index, dot, ADDR, IND *)
tail            = (* any binary operator and its right operand, with the store result
                     as the left operand; then again a store-op target, and so on *) ;

or-expr         = and-expr  { ( "OR" | "XOR" ) and-expr } ;                     (* 2 *)
and-expr        = not-expr  { "AND" not-expr } ;                                (* 3 *)
not-expr        = [ "NOT" ] in-expr ;                                           (* 4 *)
in-expr         = rel-expr  [ "IN" in-list ] ;                                  (* 5 *)
in-list         = in-item { "," in-item } ;                                     (* D-27 *)
in-item         = add-expr [ ":" add-expr ] ;
rel-expr        = add-expr  { ( "=" | "><" | ">=" | "<=" | ">" | "<" ) add-expr } ;  (* 6 *)
add-expr        = mul-expr  { ( "+" | "-" | "SHIFT" ) mul-expr } ;              (* 8 *)
mul-expr        = unary     { ( "*" | "/" ) unary } ;                           (* 9 *)
unary           = ( "-" | "++" | "--" ) unary                                   (* 10 *)
                | power ;
power           = call-expr { ( "**" | "MOD" ) call-expr                        (* 11 *)
                            | "CONVERT" type
                            | "FORCE" type } ;
call-expr       = "ABS" call-expr                                               (* 11, prefix *)
                | prefix-routine [ arguments ]          (* routine with no in-value, priority 11 *)
                | postfix { infix-routine [ arguments ] } ;   (* routine with in-value: in-value in front *)
arguments       = "(" [ expression { "," expression } ] ")"
                | postfix ;                             (* one parameter, parentheses left out; E-025 *)

postfix         = primary { "(" index { "," index } ")" | "." identifier } ;
index           = expression [ ":" expression ] ;       (* a range gives a subarray *)
primary         = literal
                | identifier
                | "@"
                | "NIL"
                | "ERRCODE"
                | "(" expression ")"
                | ( "ADDR" | "IND" ) postfix            (* priority 14 *)
                | set-constructor ;
set-constructor = set-type-name "(" [ member { "," member } ] ")" ;   (* printed with { } ; D-35 *)
member          = const-expr [ ":" const-expr ] ;
```

Notes on the grammar:

1. **The store.** `or-expr { store-op target { tail } }` says: everything to the left of the
   store is finished first (left strength 1); the target is one tightly bound thing (right
   strength 12); the result of the store then acts as the first operand of what follows. In a
   precedence-climbing parser this is one binary operator with `lbp = 1` and `rbp = 12`.
   Check: `1+2=:int1+4=:int2` gives `(((1+2) =: int1) + 4) =: int2`, which is RM 6193-6195.
2. **Routine names are not known to the grammar.** Whether a name is a routine, whether it has
   an in-value, and how many parameters it has decide how `a b c` is cut up. The parser needs
   the symbol table here. A routine named like an operator takes that operator's level (P-5).
3. **`NOT`** is at level 4, so `NOT a = b` is `NOT (a = b)`. **Unary `-`** is at level 10 and
   `**` at 11, so `-x**2` is `-(x**2)` (RM 6374-6375).
4. **`MOD` and `**` are at 11, above `*` and `/`.** `a * b MOD c` is `a * (b MOD c)`.
5. **`SHIFT` is at 8, with `+` and `-`.** `a + b SHIFT 2` is `(a + b) SHIFT 2`.
6. Appendix F puts `RETURN` and `ERRETURN` in a statement (RM 14419). The UG treats them as
   operators of priority 1. Both give the same parse: the whole expression in front belongs to
   the RETURN.
7. Names used above and not defined here: `literal`, `identifier` and `type` belong to the
   lexical and declaration parts of the language. `const-expr` is an `or-expr` that the compiler
   can work out at compile time (E-044). `operand-expr` is an `add-expr`. `prefix-routine`,
   `infix-routine` and `set-type-name` are identifiers that the symbol table knows as a routine
   without in-value, a routine with in-value, and a type with a SET base.
8. The lexer facts are measured: the longest run of punctuation is one token, so `a=-1` is an
   error and must be written `a= -1` or `a=(-1)`.

---

## 5. Doubtful - must be measured on the real compiler

Each item says what is wrong or missing and, where it helps, a probe to compile.

### Store and change

- **D-01** The priority table prints the store operator as `=` and the change operator as `:=`
  (RM 6156, 6158). The symbol list does the same (RM 3423-3424). The BNF prints `=:` and `:=:`
  (RM 14341). Measured tokens settle the spelling; the table itself is damaged.
- **D-02** Store examples are printed `=::` and the first one `5#=::int` (RM 6177-6201). The `#`
  is not explained by anything.
- **D-03** Change examples are printed with a ratio sign and lost characters: `4∶:=int`,
  `i∶:=j∶i`, `0∶=c(1)∶=:c(2)`, `a∶:=b∶:c(b)` (RM 6226-6242). The readings in 1.4 come from the
  prose only.
- **D-04** **Settled (EXP01, QE01):** the right side of a store is one operand: `a =: b + 1 =: c`, `x * a =: b + 1 =: c` and `2 + a =: b * 3 =: c` work as read in 1.3 (EXP01); `5 =: r.f`, `6 =: arr(i)` and `7 =: IND(p)` store (QE01). Was: The manual never says in words what "12, right-side" means. The reading in 1.3 is
  taken from examples. Probes: `1 =: a + 2 =: b` (expect a = 1, b = 3); `2 =: a * 3 =: b`;
  `5 =: r.f`; `5 =: arr(i)`; `5 =: IND(p)`; `1 =: a OR b`.
- **D-05** **Settled (QE30, QF05):** `i =: rtn =: j` with `ROUTINE INTEGER,INTEGER : rtn` is taken with no message; rtn is called (its OUTPUT runs once) and j gets the value of i (3), not the out-value (5). Was: `... i =: rtn =: j` (RM 8002): "the value of i will be the value stored in j, not the
  out-value of the routine invocation". What happens to `rtn` here is not said: is it called, is
  it the target of the first store, is this an error? The priorities (store right side 12,
  routine 11) point at "`rtn` is taken as the target", but the manual does not say so.
- **D-06** **Settled (QE02):** `300 =: by =: iv` with `BYTE : by` gives iv = 44: the rest of the expression sees the cut value (RM 6148). Was: The value of a store when the target is smaller than the value: RM 6163 says the
  value is unchanged, RM 6148 says the stored value is cut off. Which one does the rest of the
  expression see? Probe: `300 =: byteVar =: intVar`.
- **D-07** **Settled (QJ09, QK01):** `(n :=: h) =: m` with n INTEGER 70000 and h INTEGER2 1 is taken with no message; m gets 1, h 4464, n 70000 on PLANC-500 G (on PLANC-100 F, where INTEGER is 16 bits, n is 4464 too): the change passes on the value that went into its left operand (QK01). Before: with h INTEGER2 and n INTEGER, `(70000 =: h) =: n` is taken
  with no message and n gets 4464, the value h holds: the store passes on the target's value, not
  the left side's (QJ09). `:=:` not measured. Was: The result TYPE of `=:` and `:=:` is not stated
  (type of the left side, or of the target).
- **D-08** **Settled (QE03):** `a1 :=: a2` on two INTEGER ARRAYs is ILLEGAL DATA TYPE "A2". Was: `:=:` is listed for "all simple" types only (RM 6158). What the compiler says for an
  array or record operand is not stated.
- **D-09** **Settled (EXP01, QE19):** `i :=: j =: i` swaps (EXP01: 3 and 4 become 4 and 3); `a:=:b=:a` inside an OUTPUT parameter gives the value 3 and swaps 5 and 3 (QE19). Was: `a:=:b` measured as a = 3, b = 3 fits the manual. Still to confirm: `a:=:b=:a` really
  swaps.
- **D-10** UG 2930-2933: after `(3 =: i) * (2 =: j) =: k` the UG says "k the value 9". 3 times 2
  is 6. The UG text is wrong or damaged there.
- **D-11** UG 2922 says "the lefthand side always has higher priority than the righthand side".
  The RM gives the left side 1 (lowest) and the right side 12. The two manuals use the word
  "priority" in opposite senses at this point.
- **D-12** **Settled (QR12, QR15):** `5 =: @` is ILLEGAL DATA TYPE "@", with a VOID and with an INTEGER in-value. Was: May `@` be the target of a store? RM: not stated. UG 7071: it "cannot be stored to".
- **D-13** **Settled (QE31):** `9 =: a(2:3)` fills both elements of the subarray (a(1) stays 0). Records not measured here. Was: A single value stored into a whole array fills every element (RM 4924-4946). The
  type checker must allow "element type =: array". Whether this also holds for subarrays and
  for records is not stated.
- **D-14** **Settled (QD42, QE50):** the rule is not checked for subarrays: `a(1:3) =: b(1:2)` (lengths differ) is taken with no message (QD42), and `a(1:2) =: b(3:4)` copies 7, 8 into b(3), b(4) (QE50). Was: Array copy needs "identical declaration characteristics ... the same index sets"
  (RM 4912), but the subarray examples copy between different bounds of the same length
  (RM 4999, 5003-5004). The exact rule is not stated.

### Order of evaluation

- **D-15** **Settled (QE04):** `(1 =: i) + (i + 1)` with i = 10 first gives 3: the left half is worked out first. Was: RM 6119 says equal priorities go left to right. RM 6416 says `x+y+z` may be added in
  either order. RM 6406 says the two halves of `(x+y)/(x+z)` may be done in either order. With
  stores or `++` inside the halves the order changes the result. Probe: `(1=:i) + (i+1)`.
- **D-16** **Settled (QE05, QE20):** the right side of OR and AND is not worked out when the left side decides: `TRUE OR (1 =: x) = 1` and `FALSE AND (2 =: x) = 2` leave x at 0 (QE05), and so do `(x = 0) OR (1 =: y) = 1` and `(x = 0) AND (2 =: y) = 2` with a run-time left side (QE20). Was: RM 6450-6456: part of an expression "may not be evaluated at all", with an `OR`
  example. Whether `OR` and `AND` on Booleans ALWAYS skip the right side, or only sometimes, is
  not stated. Probe: `IF TRUE OR (1=:x) = 1 THEN`.
- **D-17** **Settled (QE32):** the manual's example `i=1 OR 1.5+i=:r>10.1` is refused: ILLEGAL DATA TYPE "+". The rule (no mixing) wins. Was: The same example, `i=1 OR 1.5+i=:r>10.1` (RM 6454), compares `i` with the integer 1
  and adds `i` to the real 1.5. By T-4 that mix is not allowed. The example and the rule
  disagree.
- **D-18** **Settled (QE21):** `2 =: b =: c(b)` with b = 1 first stores 2 into c(2): the index uses the value b got from the store before it. Was: When is the address of a store target worked out? Change example 3 (RM 6248) shows
  the index `c(b)` using the value `b` got from the operator before it. Probe it.
- **D-19** **Settled (QE33):** `f((1 =: i), i + 1)` with i = 10 first passes 1 and 2: parameters are worked out left to right. Was: Order in which actual parameters are worked out: not stated.

### Priorities

- **D-20** RM 6123: user routines "have a higher priority than all the PLANC defined operators".
  RM 7828 and 7995: routines have priority 11. RM 8197: "higher than most operators". 11 is
  below the right side of the store (12) and below `ADDR`/`IND` (14), and equal to `**`, `ABS`
  and `MOD`. The first sentence is wrong or loose.
- **D-21** RM 6359-6363: "4. `x*y-z` will add x and y and then subtract z" and "5. `x*y/z` will
  multiply x and y before dividing". Example 4 prints `*` where the text says "add". Both point
  to a "note on page 97" that the scan does not carry under that number.
- **D-22** **Partly measured (QK02, QK03, QK36, QK37, QM13):** `r.a(2)` (an array component) stores and reads the element (QK02). IND without brackets takes the name alone, as ADDR does: `IND p.f` with p a record pointer is `(IND p).f` and prints the component (QK03); `IND r.pc` with r a record is ERROR ILLEGAL DATA TYPE "REC" (QK36); `IND ap(2)` with ap a pointer array is ERROR ILLEGAL DATA TYPE "" (QK37). The same on PLANC-500 G and PLANC-100 F. `:` binds weaker than `+` and `*`: with n = 4, `n IN 1:2+2` and `n IN 2*2:9` are both TRUE (QM13, both compilers). The priority of `,` not measured. Was: Priority of `.` (13), `:` (7) and `,` (6) is given only in the UG. The priority of
  array indexing is given nowhere.
- **D-23** **Settled (QE06):** `2 ** 3 ** 2` gives 64: `**` binds to the left. Was: Is `**` left-binding like the others? `2**3**2` would be 64. Not shown.
- **D-24** **Settled (QE07):** `+5 =: a` is ILLEGAL DATA TYPE "+": there is no unary plus. Was: Unary `+` is in no table. Whether `+5` is accepted is not stated.
- **D-25** **Settled (QE08, QE17, QE18, EXP02):** `a*-1` is WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX "*-" (QE17); `a * -1` with blanks is taken (QE08); `a MOD -2` with a = 3 gives 1 (QE18). Was: A unary `-` right after another operator: the manual writes `27 MOD -5` (RM 6331).
  Measured: a run such as `*-` or `=-` is one unknown token. So `a*-1` fails, `a MOD -1` should
  work. To confirm.
- **D-26** **Settled (QE48):** `NOT a IN s` with a = 3 and s empty is TRUE, so it is `NOT (a IN s)`. Was: `NOT` at priority 4 lies below the relations (6) and `IN` (5): `NOT a IN s` is
  `NOT (a IN s)`. The manual gives no example that shows it.
- **D-27** **Settled (QE25):** `i IN 1,3,5 =: a` reads the list up to `=:` and the BOOLEAN goes into INTEGER a: ILLEGAL DATA TYPE "A". Was: The `IN` list. Where does the comma list end? `int1-1 IN 1,3,5,int2` (RM 6598) has
  commas inside an expression. In `f(a IN 1,2, b)` or `FOR x IN ...` or `ASSERT a IN 1,2 AND c`
  the parser must decide. The UG lists `IN` only with ONE range or a set, no comma list
  (UG 8510-8513). `IN` with a pointer implied range is named (RM 4281) but never shown.
  Appendix G item 5 calls `IN` a "standard routine" (RM 14599).

### Single operators

- **D-28** **Settled (QE22, QE23):** `++ i` and `-- i` on an INTEGER step by one (5, 6, 4); `++ r` on a REAL is taken with no message. Was: `++` and `--`: only the form in front of the operand is shown. The RM table allows
  real; the UG lists integer and pointer only (UG 6597-6598), and UG 5914 adds enumerations. On
  a pointer the RM says "add one", the UG says "the size of the variable the pointer points to".
  The text at RM 6378-6385 names a `j` that is not in the printed statement.
- **D-29** **Settled (QE09):** with x = -27: `x MOD 5`, `x MOD -5` and `(-27) MOD 5` all give -2: the sign follows the first operand. Was: `MOD` sign rule. The examples are `27 MOD 5` = 2, `-27 MOD 5` = -2, `27 MOD -5` = 2,
  `-27 MOD -5` = -2 (RM 6319-6340). But unary `-` (10) is weaker than `MOD` (11), so `-27 MOD 5`
  is `-(27 MOD 5)`, and measured: a leading `-` is never part of a number. So NO example has a
  truly negative first operand. Probe: `(-27) MOD 5` and `x MOD 5` with x = -27.
- **D-30** **Settled (QE10, QE29):** integer `/` rounds toward zero: -7/2 and 7/-2 give -3. Division by zero gives no trap; the printed value fills the field with `*` (QE29). Was: Integer `/` with a negative operand: which way it rounds is not stated. Division by
  zero: the UG says OVERFLOW (UG 9413); the RM does not say.
- **D-31** **Settled (QE51, QF06, QF32, QG01):** on INTEGERs `2 ** -1` gives 0 and `2 ** 3` gives 8 (QE51). REAL ** INTEGER is taken: with r = 2.0, `r ** 3` gives 8.0 and `r ** -1` gives 0.5 (QF32). INTEGER ** REAL and REAL ** REAL are ILLEGAL DATA TYPE "**" (QF06). Overflow gives no message and the result wraps: with i = 2, `i ** 40` gives 0 and `i ** 31` gives -2147483648 (QG01). Was: `**`: result type for each operand mix, a negative integer exponent, and overflow are
  not stated in the RM.
- **D-32** **Settled (QE28):** `-8 SHIFT -1` gives -4 and `-8 SHIFT 1` gives -16: the right shift keeps the sign. Was: `SHIFT`: "the sign bit is not affected by left shifts" (RM 6304) - whether the sign
  bit is kept apart or simply shifted out is not clear. A count larger than the word size and
  the size of the result are not stated.
- **D-33** **Settled (QE11):** 12B XOR 14B is 6 (00110), AND is 8, OR is 14: the manual's XOR line is wrong. Was: The integer logic example (RM 6509-6517) has `int1:=12B, int2:=14B`. Printed results:
  NOT `10101`, AND `01000`, OR `01110`, XOR `10110`. Worked by hand: 12B is 01010 and 14B is
  01100, so XOR is 00110, not 10110. The NOT line shows five bits of a full word. The XOR line
  is wrong or damaged.
- **D-34** `NOT bright` over the same two sets: RM 6535 says "blue, ash, white, black", RM 5732
  says "ash, yellow, white, black". `bright` holds yellow, so RM 5732 is wrong.
- **D-35** **Settled (QE34, QE35, QE47):** `(ts(1,3) =: s)` with round brackets is taken and fills the set (QE47); `ts[1,3]` is ILLEGAL SYNTAX "[", EXPECTS ")" ILLEGAL SYNTAX "END OF STATEMENT" and the warning EXPRESSION DOES NOT STORE A VALUE (QE35). QE34 adds `ABS s` and never finishes (see declarations.md X-21). Was: Set constructor brackets. The general form has parentheses (RM 5755). Every example
  prints braces: `tnumbers {1,3,5,7} ::=numbers` (RM 5777), `{1,3,5,7,9}=::numbers` (RM 5692).
  Measured: `{` is folded to `[` by the compiler, so braces in a source file become square
  brackets. Which bracket the compiler wants is to be measured. Also to measure: the rule
  "must not be the first statement of a routine" (RM 5787).
- **D-36** **Settled (QD33):** cannot be measured: `ABS` of a set makes PLANC-500 G stop with no summary line (declarations.md X-21). Was: `ABS` of a set is called "cardinal number" in the table (RM 6442) but the text and
  the example say it is the declared size of the base type, not the count of members
  (RM 6448, 6537).
- **D-37** **Settled (QE12):** `b1 = b2 =: b3` on BOOLEANs is taken with no message. Was: Relations and BOOLEAN: the type lists (RM 6553, 6559-6564) do not name Boolean. Is
  `bool1 = bool2` legal? The opening sentence (RM 6553) also leaves out bytes and record, which
  the table has. How two BYTES of different length compare is only in the UG (UG 6922-6926).
- **D-38** RM 6604 prints `.. r11 𐩑 r12 .. % resulting value TRUE`. The operator is lost
  (values 1.5 and 3.7; `<`, `<=` and `><` all fit).
- **D-39** **Settled (LEX11, LEX15, EXP08):** `a <> b` and `a =< b` are ILLEGAL SYNTAX "<>" / "=<" with WARNING EXPRESSION DOES NOT STORE A VALUE; `><` and `>=` are taken and work (EXP08). Was: Not equal: the RM prints `><`. The UG table prints `<>` (UG 6051) and its priority
  list prints `=>` (UG 2887). Measured: `><` and `>=` are valid, `<>` and `=<` are errors.
- **D-40** **Settled (QE26):** `r CONVERT INTEGER` rounds toward zero: 2.7 gives 2, -2.7 gives -2. Was: `CONVERT`: the form says "identifier" on the left (RM 6647), the examples use an
  expression in parentheses and a loop variable. Whether any expression is allowed, how
  real-to-integer rounds, and what happens on overflow are not stated. How far the TYPE on the
  right reaches (`int FORCE REAL POINTER ...`, RM 6692) must be decided by the parser.
- **D-41** **Settled (DCL36, QG03):** FORCE between simple types of different size is WARNING ILLEGAL DATA-ELEMENT TO BE CONVERTED (a warning, three cases). A record of two INTEGERs FORCE INTEGER gives the same warning (QG03; ours gives no message, BUGS.md B12). Was: `FORCE` with a wrong size: "A compile time message will occur" (RM 6707). Error or
  warning? The UG shows a warning text, "Illegal data-element to be converted" (UG 6326). The RM
  allows any types (RM 6683); the UG allows simple types only (UG 8263).
- **D-42** **Partly measured (QE52, QF07):** `'ab' // 'cd' =: b` is WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX "//": PLANC-500 G has no `//` (QE52). `1 (% inside %) =: a` is ILLEGAL SYNTAX "END OF STATEMENT": there is no `(% ... %)` comment (QF07). PRIORITY not measured: its form is given only in the UG, which was not at hand in round 10 (no probe). Was: `//` (string concatenation), the `PRIORITY` clause and `(% ... %)` comments are in the
  UG only. Whether PLANC-500 G has them is not known.

### Expression forms

- **D-43** **Settled (QE13):** `4 =: a[2]` is ILLEGAL SYNTAX "[": square brackets are not taken. Was: Square brackets where parentheses are meant: `TRUE AND [2=3]` (RM 3743),
  `vector[intcontrol]` (RM 7348), `matrix[rowelement,colelement]` (RM 7486), `stack[0:1000]`
  (RM 8259), `+![follow]` (RM 8229), `INTEGER RANGE [0:200)` (RM 6586). Taken as scan damage,
  but whether the compiler accepts `[` `]` at all is to be measured.
- **D-44** **Settled (QE37):** `f (4) =: a` with a blank before `(` is a call (prints 5). Was: Routine calls by placing names side by side. `x f y` can only be cut up with the
  symbol table. Not stated: a blank between name and `(`; `f (a)*b` for a one-parameter routine;
  a routine with no in-value written after a value. RM 7953 says the in-value is "the identifier
  immediately preceding", RM 7995 allows a whole expression "by the use of parentheses".
- **D-45** **Settled (QF08):** a routine declared with the name `+!` (`ROUTINE INTEGER,INTEGER (INTEGER) : +!(y)`) is taken, and `3 +! 4 =: a` calls it (a = 7). Was: Routine names made of operator characters: `+!` and `*!` (RM 8222-8269). The rule for
  such names is not in the chapters read. Measured so far: the runs `!!` and `!+` were reported
  as `ILLEGAL SYNTAX` in the lexer probes. Whether declaring a routine of that name changes
  that has not been measured.
- **D-46** **Settled (QE53, QF09):** `ADDR k =: p` and `IND p =: j` without brackets work (j = 6; QE53). `ADDR (a + 1) =: p` is taken with no message and `IND p` then gives the value of the expression (1 with a = 0; QF09). `ADDR rec.element`: declarations.md X-61. Was: `ADDR` and `IND` without parentheses: `ADDR myfirst` (RM 7852), `IND mypointer`
  (RM 7854), `ADDR rec.element` (RM 5349). With `ADDR` at 14 and `.` at 13 the last one is
  `(ADDR rec).element`, which fits the text. To confirm. `ADDR(10)` takes the address of a
  constant (RM 4258); `ADDR` of a general expression is not stated.
- **D-47** **Settled (QF10):** both are taken and index: `t(2) (3)` on a two-dimension array gives t(2,3) (23), and `IND (ap) (2)` on an INTEGER ARRAY POINTER gives element 2 of the array it points at (8). Was: `IND (arraypointer) (1,10)` and `twod(10) (2)`: two parenthesised lists in a row. How
  the parser tells an index list from a parameter list from a parenthesised operand is not
  stated.
- **D-48** **Settled (QE38):** `TRUE =: BIT(i,3)` is the storing form: i becomes 8. Was: `BIT` as a store target is printed `TRUE:=BIT(int,3)` (RM 8630). The table says the
  storing form has a Boolean in-value (RM 8892). So is it `TRUE =: BIT(int,3)` or
  `TRUE BIT(int,3)`? Not settled by the text.
- **D-49** **Settled (QE14):** `a + b` alone is WARNING EXPRESSION DOES NOT STORE A VALUE. Was: An expression that stores nothing and calls nothing, for example `a + b` alone. The
  measured compiler prints `EXPRESSION DOES NOT STORE A VALUE`. When exactly, and whether it is
  an error or a warning, is not in the manual. RM 14649 says an unused out-value of a user
  routine gives no message.
- **D-50** RM 8326 prints `twice(3*2*4)=:int1  % result is 22`. Twice 24 is 48. Damaged.
  RM 8387 and 8389 print `→ triple (int)` and `→ triple (3+5)`: the in-value is lost.
- **D-51** **Settled (QE39):** `(1,2) =: r1` into a record is ILLEGAL SYNTAX ",". Was: A record value written as a list in an executable store is mentioned only in the UG
  (UG 6616).

### Statements

- **D-52** **Settled (QD55):** see declarations.md X-24: an undeclared name followed by `:` gives NOT PREVIOUSLY DECLARED, IDENTIFIER ALREADY SPECIFIED/DECLARED "" and ILLEGAL SYNTAX "=:". Was: `name :` at the start of a statement can be a label (`lab1 : 1=:int1`, RM 6872), a
  declaration with a user type (`days : thisday`, RM 7046) or the start of a range. The parser
  must look the name up. What happens when the name is not declared is to be measured.
- **D-53** **Settled (QE40):** a GO forward to a label placed later, with LABEL declared in the routine body, works. Was: Labels: must the `LABEL` declaration come before the label is placed and before the
  GO? May a GO jump forward to a label placed later (the examples do, RM 7100-7103)? May a GO
  reach a label of an outer routine? RM 4291 sends the reader to section 7.8 for this, and 7.8
  (RM 8591-8595) says nothing about labels. A label that is declared but never placed, and a
  label placed twice, are not covered.
- **D-54** **Settled (QE16, QE27):** `IF a = 1 THEN 2 =: b ENDIF` and `IF a = 1 THEN 2 =: b ELSE 3 =: b ENDIF` on one line need no `;`. Was: Statements on one line with keywords. Appendix G item 15 (RM 14645) speaks of code
  that follows ELSE, INCASE, EXITFOR, EXITWHILE "on the same line", and the UG says the line
  break after DO is not needed (UG 7865). Whether `IF c THEN x ENDIF` on one line needs `;` is
  not stated.
- **D-55** **Settled (QE15):** `5 =: a, 6 =: b` is ILLEGAL SYNTAX ",": scan damage, not a form. Was: A comma between two statements: `5=:int, 5.5=:plactual` (RM 8052), where the twin
  example has `;` (RM 8018). The BNF also writes `<action>[,<action>...]` (RM 14310). Scan
  damage or a real form? To measure.
- **D-56** **Settled (QE41):** two ELSIF parts in one IF are taken and the right one runs. Was: IF in the BNF has ELSIF without repeat marks (RM 14365). The text allows any number
  (RM 6884-6885).
- **D-57** **Settled (QE42, QE43):** CASE on a plain INTEGER is WARNING OUT OF RANGE on the CASE line; a CASE with no ELSE gets the same warning only, so "ELSE must be present" is not checked. Was: CASE: may `expr` be a plain INTEGER, or must it be INTEGER RANGE(0:x)? May the values
  be CONSTANT names or literal expressions ("literal values", RM 7019; the BNF uses
  `<member list>` with expressions, RM 14373)? Is "ELSE must be present" (RM 7025) checked by
  the compiler? The sentence at RM 7039 about "the nearest higher power of 2" is unclear. An
  INCASE with no statements, and a CASE with no INCASE, are not covered.
- **D-58** **Settled (QE44):** `FOR i IN 1:3` with no DO is EXPECTS "DO" ILLEGAL SYNTAX "END OF STATEMENT". Was: FOR without DO: the note at RM 7180 prints `FOR x IN listhead:listpointer` with no
  DO. The general form and RM 2898 say DO is required.
- **D-59** **Settled (QE45):** `FOR i IN s DO` over an INTEGER RANGE SET is taken and goes through the members (2, 5). Was: FOR over a SET: not in the RM text, `<set>` in the BNF is undefined (RM 14381), the UG
  has it (UG 1405). To measure on PLANC-500 G.
- **D-60** **Settled (GEN18, QF11):** both orders are taken with no message: EXITFOR then EXITWHILE (GEN18) and EXITWHILE then EXITFOR (QF11). When the loop ends through its WHILE, the EXITWHILE part runs and the EXITFOR part does not (QF11 prints 1). Was: Order of EXITWHILE and EXITFOR. RM general form: EXITWHILE first (RM 7391-7394). BNF:
  EXITFOR first (RM 14403-14404). UG: EXITWHILE must come first (UG 1389).
- **D-61** **Settled (GEN17, QF12):** one EXITWHILE serves two WHILE in one loop (GEN17, no message). A second EXITWHILE in the same loop is EXPECTS "ENDDO" ILLEGAL SYNTAX "EXITWHILE", ILLEGAL SYNTAX "EXITWHILE" and ILLEGAL SYNTAX "ENDDO" (QF12). Was: Which WHILE an EXITWHILE belongs to. The RM says "the relevant WHILE" (RM 7406) and
  shows two WHILE statements with one EXITWHILE (RM 7490-7496). The UG says one EXITWHILE per
  loop serves all (UG 1336). Two EXITWHILE in one loop: not covered.
- **D-62** **Settled (QF13):** a pass that reaches the word EXITWHILE ends there and the loop goes on; the EXITWHILE part runs once, when the WHILE is FALSE (a = 4, the body before EXITWHILE ran 3 times, the part after it once). Was: When a pass reaches the word EXITWHILE or EXITFOR in normal running (condition still
  TRUE, list not used up) the pass must end there and the loop go on. The manual implies this
  and never says it.
- **D-63** **Settled (QF14, QF35, GEN17):** a WHILE in no loop is MISPLACED STATEMENT "WHILE" (QF14). A WHILE inside an IF is taken (GEN17), and inside an IF of an inner loop it leaves the inner loop only (QF35 prints 3 3 2). Was: WHILE nested in an IF (RM 7456-7458). Then the EXITWHILE stands outside that IF. A
  WHILE that is in no loop at all, and which loop a WHILE in an inner IF of nested loops leaves
  (taken: the innermost), are not stated.
- **D-64** **Settled (QE46):** changing the control variable in the body counts: `FOR i IN 1:5` with `i + 1 =: i` in the body runs for 1, 3, 5. Was: The end test of a FOR is "at the end of the loop" (RM 7169). For a list of single
  values the effect of changing the control identifier in the body is not stated. Under REVERSE
  the rule "greater than or equal to the final value ... will terminate" is not restated for the
  downward direction.
- **D-65** **Settled (QE55):** `FOR a(1) IN 1:2 DO` is ERROR ILLEGAL CONTROL IDENTIFIER: the control must be a plain name. Was: The FOR control identifier: must it be a plain variable name? An array element or a
  record component is not covered ("identifier", RM 7126).
- **D-66** **Settled (QG20):** the first part may be an expression: `FOR cur IN n1.link:link DO` over n1 -> n2 -> n3 runs for n2 and n3 (prints 2 3), and the second name is the component `link` (QG20). Was: In a pointer implied range `listhead:linkptr` the second name is a record COMPONENT
  (RM 3332). It must not be looked up as a variable. RM 7180 prints `listhead:listpointer`,
  which reads like a variable name. May the first part be an expression? Not stated.
- **D-67** **Settled (QG02):** `FOR cur IN REVERSE head:link DO` gives WARNING NOT IMPLEMENTED at the FOR line (QG02). Was: REVERSE with a pointer control identifier over an array (RM 7159) is allowed; REVERSE
  with a pointer implied range is not (RM 7157). What the compiler says for the second is not
  stated.
- **D-68** FOR example 11 (RM 7347-7356) leaves the loop with `IF sum < limit THEN GO next` and
  sets `FALSE:=sumflag` in the EXITFOR part after starting it as FALSE. The logic looks
  damaged; it does not affect the grammar.
- **D-69** **Settled (QF15):** the comma is needed: `ON OVERFLOW ROUTINEERROR DO` is EXPECTS "DO" ILLEGAL SYNTAX "ROUTINEERR", EXPECTS "ENDON" ILLEGAL SYNTAX "ROUTINEERR", ILLEGAL SYNTAX "ROUTINEERR" and ILLEGAL SYNTAX "ENDON" on the ENDON line (the name is cut to 10 characters in the message). `ON RANGEERROR DO` is taken. Was: ON: the general form has commas between conditions (RM 7537), the BNF has none
  (RM 14421). RANGEERROR is in the RM list (RM 7570) and missing from the UG syntax (UG 9371-9376).
- **D-70** **Settled (QF16):** ON ... ENDON inside an IF is taken; normal running skips the handler body, and the handler is in force for a later call in the text after the IF (ERRCODE 7 reaches it). Was: Where may an ON ... ENDON stand? Anywhere among the statements, inside an IF or a
  loop, before the first executable statement? Not stated. Is the handler body skipped when
  normal running reaches the ON? Implied, never said.
- **D-71** **Settled (QF17):** with an ON ROUTINEERROR and then an ON ASSERTFALSE before the call, a routine error goes to the ROUTINEERROR handler, the earlier one for the right condition (as the UG says), and does not go up to the caller. Was: Which handler: the RM says "the one immediately preceding the occurrence" (RM 7549).
  If the nearest handler before the statement is for ANOTHER condition, is an earlier handler
  for the right condition used? The UG says the last handler for that condition (UG 9403). The
  RM does not say.
- **D-72** **Settled (QF18):** text order counts. A call that stands above the handler in the text, reached by a GO back to a label above it after the ON was passed, does not use that handler: the routine is left and the caller's handler runs. Was: "Following ... in the source code" (RM 7549) is about text order. After a GO backwards
  to a point above the handler, is the handler in force? By the text: no. To measure.
- **D-73** **Partly measured (QJ11, QK09, QK11, QM14):** after an ON ROUTINEERROR handler, running goes on after the call that failed (QJ11, QK09). After an ON ASSERTFALSE handler it goes on at the statement after the ASSERT: `ASSERT a = 5` with a = 0, the handler prints 1, then the next statement prints 2 (QK11). OVERFLOW in the middle of an expression: with an ON OVERFLOW handler, `a * 4 + 1` with a = 2000000000 does not run the handler and the program goes on (prints only 2, QM14, PLANC-500 G): no trap is on by default (docs/measurements/nd500-traps-2026-10-11.md), so where running goes on after an OVERFLOW handler is still not measured. Was: Where running goes on after ENDON. RM 7579: "back to the place where that exception
  condition occurred". UG 9405 and 1155: at the instruction, or the statement, right after the
  one that raised it. For ROUTINEERROR the RM is exact: as if the call had done a RETURN
  (RM 8441), so the rest of that expression runs with an unpredictable out-value. For
  ASSERTFALSE and OVERFLOW in the middle of an expression nothing exact is said.
- **D-74** Appendix F for expressions is damaged beyond use (RM 14312-14341): brackets do not
  pair, `<operator>` lacks `-`, `**`, `++`, `--`, prints `AB‘S` and `{IN`, and `<void expr>` is
  never tied to `<void expression>`. The grammar in section 4 does not rest on it.
- **D-75** **Partly measured (QK09, QK10, QM15):** r1 has an ON ROUTINEERROR handler and calls r2, which has none and calls a routine that does ERRETURN: r1's handler runs, the rest of r2 does not, and r1 goes on after its call of r2 (QK09, prints 7 2 3). An ERRETURN inside a handler goes to the handler of the caller: the rest of the handler and of r1 do not run (QK10, prints 7 18 3). The same on both compilers. A routine r2 nested in r1, with no handler, doing `5 ERRETURN`: r1's handler runs (ERRCODE 5), the rest of r2 does not, r1 goes on after its call (QM15, prints 5 2 3, both compilers). Here r1 is both the enclosing routine and the caller; a case where the two differ was not built. Was: ROUTINEERROR search up the call chain (RM 8427). In a routine higher up, is the
  handler the one that stands before the call that is in progress there? The RM says only "a
  level is reached containing a routine exception handler". Handlers of an enclosing routine
  for the text of a nested routine: not stated. An exception raised inside a handler: not
  stated.
- **D-76** **Settled (QE56, QF19, QJ11):** `5 =: ERRCODE` is taken with no message (QE56). Before any ERRETURN ERRCODE is 0 (QF19). ERRCODE is per routine: routine r1 calls a routine that does `v ERRETURN` with 7; r1's handler and r1 after the call print 7, and the PROGRAM routine after the call of r1 prints 0 (QJ11). Was: ERRCODE: can a program store into it? What does it hold before any ERRETURN? Is it
  per routine or one for the program (appendix C speaks of an "ERRCODE position in the invoker's
  stack element", RM 12243)? Not stated in chapters 5 to 7.
- **D-77** **Settled (QE57, QF20):** a bare `ERRETURN` in a routine is ILLEGAL DATA TYPE "ERRETURN" (QE57). `5 ERRETURN` in the PROGRAM routine compiles with no message; when run under nd500x it prints the OUTPUT before it and then stops with nd500x's line `protection violation: at program address 1 53B, data address 0 10B, not handled by the program` and no PLANC message (QF20). Was: ERRETURN with no expression: the form requires one (RM 8417). An ERRETURN in the
  PROGRAM routine ends the program with a runtime error message (RM 8427); the text of the
  message is not given.
- **D-78** **Settled (QR06):** `5 RETURN` in a routine with a VOID out-value is ILLEGAL DATA TYPE "RETURN" (routines-modules-commands.md D-39). Was: RETURN with an expression in a routine whose out-value is VOID: not covered by the
  RM. The UG says RETURN then has no in-value (UG 10077). A routine with an out-value that can
  run into its ENDROUTINE: the compiler only checks "at least one RETURN" (RM 8423).
- **D-79** **Settled (QF21, QJ12, QK12):** a local `INTEGER : f` in the PROGRAM routine, where a global record has a component f, gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "F"; linked anyway, `1 =: f`, then `USING v1` with `5 =: f`, prints 5 for f and 5 for v1.f. A GO out of a USING to a label after ENDUSING is taken with no message, and the statement after the GO is not run (QJ12, prints 5). A GO into a USING from outside to a label inside it is taken with no message on PLANC-500 G, and `f + 10 =: f` there leaves v1.f at 1 (QK12, prints 1: the record is not set up when the block is entered that way). PLANC-100 F gives ERROR ILLEGAL SYNTAX "USING" and QUALIFIER REQUIRED for f on that probe. Ours differs on QK12 (the program stops): BUGS.md B12. Was: USING: a GO into or out of the block is not covered. RM 8593 says a name may not be
  declared twice in nested routines, yet a USING scope hides names (RM 6815). Whether a
  component name may hide a local variable is to be measured.
- **D-80** **Settled (QK04, QK05, QK06, QK07):** only `ERRETURN` and `INISTACK` are words: `v ERRORRETURN` gives WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "ERRORRETUR" (the name cut to 10 letters, QK04), `v ERRRETURN` the same with "ERRRETURN" (QK05); `INITSTACK stack` and `INSTACK stack` give NOT PREVIOUSLY DECLARED and EXPECTS ":" and the compile ends with no summary line (QK06, QK07). The same on both compilers. Was: RM 7812 prints "ERRRETURN"; UG 10263 and 9405 print "ERRRETURN" and "ERRORRETURN";
  RM 2980 prints "INITSTACK" for `INISTACK`. The keyword list has `ERRETURN` (RM 3396).
- **D-81** RM 7583: "The ALIAS name must be 5STCO, or 5STCO." The same name is printed twice;
  the ND-500 name (with `#`) is lost.
