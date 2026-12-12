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

- The manual's text is not copied here. Every rule is our own short statement of what the
  manual says, with the manual's line number. Read the manual itself for its wording and
  examples. A rule is **manual, not measured** unless it, or the D- row it points to, says
  "Settled" or "Partly measured" with a probe name; a settled probe result is the rule.
- "printed" means how the scanned text shows a symbol, damage included.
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
| P-2 | Operators of the same priority are worked out from left to right. (Measured for halves of an expression: D-15.) | 6119 |
| P-3 | Parentheses make a part of an expression be worked out on its own, as one operand. | 6121, 6387 |
| P-4 | A user routine call counts as an operator with priority 11. | 7828, 7995 |
| P-5 | A routine whose name is the same as a predefined operator or standard routine (the manual names `+`, `*`, `ABS`) gets the priority of that operator. | 7830, 7995 |
| P-6 | Standard routines also have priorities. They are in the table at RM 8888-8992. | 8601 |
| P-7 | The store and change operators have TWO priorities: 1 on the left side, 12 on the right side. | 6146, 6154-6159 |
| P-8 | The compiler works out an expression at compile time if it can (for example when it holds literals only). | 6097 |
| P-9 | The stated order only explains the meaning. The real order is not fixed as long as the result is the same, and part of an expression may not be worked out at all. | 6450 |

P-2 and P-9 pull in different directions. See D-15 and D-16.

### 1.2 The operator table

"Binding": every binary operator binds to the left (P-2; the UG says the same at UG 6361). A unary operator stands in
front of its operand in every example in the manual.

"Integer" below always means INTEGER with any RANGE modification. "Real" means REAL with any
PRECISION modification.

| Symbol as printed | Taken as | Priority | Binding | Operand types | Result type | What it does | RM |
|---|---|---|---|---|---|---|---|
| `=` (table RM 6156), `=:` (RM 5679, 14341) | `=:` | 1 on the left, 12 on the right | left | all simple, composite and predefined types. Both sides the same type. Integer ranges may differ. Real precisions may differ. | Value: the same value as just before the store (RM 6163). Type: not stated. | **Store.** Puts the value on its left into the data-element on its right. | 6146-6163 |
| `:=` (table RM 6158), `:=:` (RM 14341) | `:=:` | 1 on the left, 12 on the right | left | simple types only. Both sides the same type. | Value: what the right-hand data-element held BEFORE the store (RM 6221). Type: not stated. | **Change.** Stores exactly as `=:` does, but the expression carries on with the old value of the target. | 6158, 6219-6248 |
| `OR` | `OR` | 2 | left | integer, Boolean, set. Both the same kind. Integer ranges may differ. | Same type as the operands. For two integer ranges: the larger range. | Inclusive or. Integer: on every bit. Set: union. | 6439, 6444-6446, 6495-6497, 5710 |
| `XOR` | `XOR` | 2 | left | as `OR` | as `OR` | Exclusive or. Integer: on every bit. Set: members that are in exactly one of the two sets. | 6440, 5711 |
| `AND` | `AND` | 3 | left | as `OR` | as `OR` | Logical and. Integer: on every bit. Set: intersection. | 6438, 5709 |
| `NOT` | `NOT` | 4 | unary, in front | integer, Boolean, set | Same type as the operand | Logical negation. Integer: every bit turned. Set: all possible members that are not in the operand. | 6441, 5712 |
| `IN` | `IN` | 5 | left | Left: integer, enumeration or pointer. Right: either a LIST of values of the same type as the left side, or a SET whose base type the left side fits. | Boolean | Membership test. | 6565, 6578, 5643-5645 |
| `=` | `=` | 6 | left | integer, real, set, enumeration, pointer, bytes, record. Both the same type. Integer ranges may be mixed. Real precisions may be mixed. | Boolean | Equal. Sets: same members. | 6559, 6567, 6580, 5637 |
| `><` | `><` | 6 | left | as `=` | Boolean | Not equal. Sets: some member of one set is missing from the other. | 6560, 5638 |
| `>=` | `>=` | 6 | left | integer, real, set, enumeration, pointer, bytes (NOT record) | Boolean | Greater than or equal. Sets: right side is a subset of the left side. | 6561, 5639 |
| `<=` | `<=` | 6 | left | as `>=` | Boolean | Less than or equal. Sets: left side is a subset of the right side. | 6562, 5640 |
| `>` | `>` | 6 | left | as `>=` | Boolean | Greater than. Sets: right side is a true subset of the left side. | 6563, 5641 |
| `<` | `<` | 6 | left | as `>=` | Boolean | Less than. Sets: left side is a true subset of the right side. | 6564, 5642 |
| `+` | `+` | 8 | left | integer, real. Both integer or both real. Ranges may be mixed. Precisions may be mixed. | Same kind as the operands. For mixed sizes: the larger range or the larger precision. | Addition. | 6264, 6258, 6276-6278 |
| `-` (binary) | `-` | 8 | left | as `+` | as `+` | Subtraction. | 6265 |
| `SHIFT` | `SHIFT` | 8 | left | integer only, both sides | integer (which size: not stated) | Shifts the bits of the left operand. Right operand positive: to the left. Negative: to the right. Signed left operand: the sign bit is kept on a left shift and copied in on a right shift (measured: D-32). Unsigned (non-negative range): zeros come in at both ends. | 6272, 6302-6304 |
| `*` | `*` | 9 | left | as `+` | as `+` | Multiplication. | 6267 |
| `/` | `/` | 9 | left | as `+` | as `+` | Division. Integer division gives no remainder; use `MOD`. | 6268, 6288 |
| `-` (unary) | `-` | 10 | unary, in front | integer, real | same as the operand | Negation. | 6266 |
| `++` | `++` | 10 | unary, in front | integer, real, simple pointer | not stated in the table; the example gives it the effect of adding one and storing (RM 6377) | Adds one to the variable AND gives the new value. | 6273, 6377-6380 |
| `--` | `--` | 10 | unary, in front | integer, real, simple pointer | as `++` | Subtracts one from the variable AND gives the new value. | 6274, 6382-6385 |
| `**` | `**` | 11 | left | Left: integer or real. Right: integer ONLY. | The table lists integer and real. Which one for which operands: not stated in the RM. UG 6555: integer for an integer left side, real for a real left side. | Exponentiation. | 6269, 6300 |
| `ABS` (number) | `ABS` | 11 | unary, in front | integer, real | same as the operand | Absolute value. | 6270, 6276 |
| `ABS` (set) | `ABS` | 11 | unary, in front | set | integer | The manual: the largest number of members the set's type allows, NOT the number of members now in the set. The example gives 8 for a set over an 8-value enumeration that holds 4 members. | 6442, 6448, 6537-6538 |
| `MOD` | `MOD` | 11 | left | integer only, both sides | integer (which size: not stated) | The remainder of dividing the first operand by the second (sign: D-29). | 6271, 6302, 6314 |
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

### 1.3 The store operator `=:`

What the manual says, in our words (RM 6146-6163, table at RM 6154-6159):

- The store has two priorities: 1 on its left side, 12 on its right side (RM 6154-6159). The
  low left priority makes everything to its left finished before the store happens (RM 6146).
- The value worked out just to the left of the store goes into the data-element just to its
  right (RM 6161).
- The store does not change the value the expression carries on with (RM 6163; but see D-06:
  the measured value is the cut-down one).
- The manual never says in words what the right-side priority 12 means; it only shows
  examples (RM 6177-6203).
- Store works on all simple, composite and predefined types; change (`:=:`) on simple types
  only (RM 6154-6159).

Types (RM 6148-6150):

- The two operands have one data type.
- If both are integers of different ranges, or reals of different precisions, the value is
  converted first. If the target is too small the value is cut off with no run-time error.
- With composite operands the whole data-element is moved (a whole array, a whole record).
- More than one store may stand in one expression (RM 6144).

The manual's examples (RM 6177-6203, operator printed damaged) show: a literal stored; `+`
done before the store; a stored value used by a second store in the same expression; and,
in the example at RM 6193-6195, a store followed by `+` and another store, where only the
single name after `=:` is the target and the `+` that follows works on the stored value.
Other places that show the same: a store in the middle of an IF condition (RM 6454), a dot
inside the target (RM 8231), IND inside the target (RM 5973), a store inside an actual
parameter (RM 8354), and the index of a target worked out when the store is reached
(RM 6244-6248).

Our reading (settled by probes, see D-04): `=:` and `:=:` are a binary operator that binds on
its left with strength 1 and takes a right operand with strength 12. In a precedence-climbing
parser: `lbp = 1`, parse the right operand with `rbp = 12`. Only things stronger than 12 go
into the target: indexing, `.` (13 in the UG), `ADDR` and `IND` (14). Then the store, as a
whole, is the left operand of whatever follows.

### 1.4 The change operator `:=:`

What the manual says, in our words:

- A change stores exactly as `=:` does (RM 6219).
- Its value is different: the expression carries on with what the target held just BEFORE the
  store (RM 6221).
- Allowed types: simple types only (RM 6158).

The manual's three examples (RM 6226-6248, printed damaged, see D-03) show: the value after a
change is the old content of the target; a change followed by a store swaps two variables
(RM 6236); and the index of a later target is worked out after an earlier change has altered
it (RM 6244-6248).

So one `:=:` alone does NOT swap two variables. `x :=: y` copies `x` into `y` and leaves the
old `y` as the value of the expression. A swap needs the second operator: `i :=: j =: i`
(measured, D-09).

**The measurement fits.** With a = 3 and b = 4, `a:=:b` left a = 3 and b = 3. By RM 6219 the 3
goes into `b`. By RM 6221 the value of the expression is then 4, the old `b`. Nothing stores
that 4, so `a` keeps its 3. The measured result is what the manual describes.

The UG calls the same operator "swap" (UG 2868, 6846) and describes it the same way (UG 6864,
UG 2939).

### 1.5 `++` and `--`

- Present in the RM table (RM 6273-6274) and in the measured token list.
- They are unary operators, priority 10, for integer, real and simple pointer (RM table).
- RM 6377-6385: `++i` has the effect of adding one to i and storing it, and its value is the
  new value; `--i` the same with subtracting. The example text names a variable that is not in
  the printed statement (characters lost).
- So they change the variable and the value is the NEW value. Both examples put the operator in
  front. A form with the operator after the operand is not shown.
- UG 6597-6602: `++` takes an integer or a pointer; on a pointer it adds the size of the thing
  pointed at. The UG does not list real. See D-28 (measured).

### 1.6 Type rules: no automatic conversion

Rules in our words; manual, not measured unless a D- row says so.

| Rule | Text | RM |
|---|---|---|
| T-1 | In general there is no automatic conversion of operands. All operands of an expression must be of one data type, or parts of it must give a result of the type needed next. | 6099 |
| T-2 | **Mixing integer sizes.** Integers of different ranges may be mixed in binary `+ - * /`, in `AND OR XOR`, and in the relations. The arithmetic and logical ones give an integer big enough for the larger of the two ranges. | 6276-6278, 6444-6446, 6567 |
| T-3 | **Mixing real precisions.** Reals of different precision may be mixed the same way. The result has the larger precision. | 6276-6286 |
| T-4 | **Mixing integer and real is not allowed.** Both operands of a binary operator must be real or both integer. To mix them, `CONVERT` one side. (Measured: D-17.) | 6258, 6639 |
| T-5 | The one exception in the text: `**` takes an integer or real left operand and an integer right operand. (Measured: D-31.) | 6300 |
| T-6 | `MOD` and `SHIFT` take integers only and give an integer. | 6302 |
| T-7 | Store and change: same data type on both sides; integer ranges and real precisions are converted; a value that does not fit is cut off without any runtime error. (Measured: D-06.) | 6148 |
| T-8 | Every relation gives a Boolean. All relations except `IN` need both operands of the same data type. | 6567, 6580 |
| T-9 | Pointers used with relations are compared as unsigned integers. | 4265 |
| T-10 | An actual parameter of the same base type but another size than the formal parameter is accepted; precision may be lost. | 7983 |
| T-11 | An expression before `RETURN` must have the type of the declared out-value. This is checked at compile time. | 7912, 8413 |
| T-12 | The expression before `ERRETURN` must be INTEGER. | 8421 |

`CONVERT` (RM 6631-6681), in our words:

- Form: `call-expr "CONVERT" type` (section 4, `power`; RM 6647; the manual's form names an identifier on the left,
  the examples use expressions, see D-40).
- Converts between the integer and real types (RM 6639).
- The result is a temporary value meant to be stored (RM 6642), but it is also used inside
  expressions, with or without brackets round it (RM 6677-6680, RM 7493).
- How a real is turned into an integer is not stated by the manual. Measured: toward zero
  (D-40).

`FORCE` (RM 6640, 6683-6709), in our words:

- Form: `call-expr "FORCE" type` (section 4, `power`; RM 6653; the manual's form names a data-element on the left).
- Any mix of types is allowed (RM 6683); the target type must be exactly the size of the
  source (RM 6698).
- The manual's examples force an integer to a real pointer and to an enumeration (RM 6692,
  6695).
- A wrong size gives unpredictable results and a compile-time message (RM 6703-6707).
  Measured: a warning (D-41).

---

## 2. Expression forms

| Id | Rule | RM |
|---|---|---|
| E-001 | An expression is made of operators and operands. Operands are literals, identifiers or routine invocations. | 6095, 6099 |
| E-002 | PLANC has no assignment statement. A statement that works something out IS an expression, and the stores are operators inside it. One expression may store several values, or none. | 6097, 6144 |
| E-003 | An expression that only calls a routine with no out-value has no value and stores nothing. | 6097 |
| E-004 | A data-element is a literal, or an identifier, or an identifier with indexes, or an identifier with record components. | 14332-14333 |
| E-005 | **Parentheses.** A part in parentheses is worked out as a whole and then used as one operand. | 6121, 6387 |
| E-006 | **Array element.** `identifier "(" expression { "," expression } ")"`. Each index is an expression of integer or enumeration type, matching the index set. The number of indexes must be the number of index sets. | 4847-4856 |
| E-007 | **BYTES arrays of two or more dimensions:** the last index can be dropped. The reference is then the whole string. | 4874-4882 |
| E-008 | **Subarray.** An index may be a range `low:high`. Each range must lie inside the declared index set. A subarray is used as one thing. | 4993-5004, 14198 |
| E-009 | **Implied subarray.** For an array of two or more dimensions the last one or more indexes may be left out. An element of it is reached by a second index list. | 5008-5018 |
| E-010 | **Whole array.** An array name alone stands for the whole array. `=:` between two arrays copies all of it; both must be declared alike. A single value stored into an array name is put in EVERY element. | 4912-4946 |
| E-011 | **Dot notation.** `identifier "." identifier`. If the component is itself a record, another dot and component follow. | 5338, 5355 |
| E-012 | The name in front of the dot may be a record OR a pointer to a record. The manual gives three forms that reach the same data-element. | 5343-5349 |
| E-013 | **Whole record.** `=:` between two records of the same record type copies the record. | 5401 |
| E-014 | **In-value name.** Inside a routine with an in-value, `@` stands for the in-value and has its type. For a composite in-value `@` goes in front of the normal component reference. In nested routines `@` is the in-value of the innermost routine. | 7867, 7876, 7900 |
| E-015 | **`IND`.** `IND(pointer)` is the data-element pointed at. It can be read, stored into, indexed. | 8687, 5957, 5973 |
| E-016 | **`ADDR`.** `ADDR(identifier)` gives the address. If the parameter is a routine, it must NOT be in parentheses, and the result is the address of the routine even if the routine has an out-value. `ADDR(ADDR(array))` does not work. | 8603-8607, 14595-14597, 14703 |
| E-017 | **`NIL`** is the pointer value that points at nothing. It may be stored into a pointer anywhere. | 4230 |
| E-018 | **Implied range** `a:b`. Three forms: two literal values, two expressions worked out at run time (integer or enumeration), or two pointer names for a linked list. If the second value is below the first, the list is empty. What the range means depends on the statement it stands in. | 3854-3878 |
| E-019 | **Pointer implied range** `head:link`. The part before the colon is a pointer to the first record. The part after the colon is the NAME OF THE COMPONENT in the record that holds the link. The list ends at a NIL link. | 3332, 4279-4281 |
| E-020 | **Routine call, no in-value, no out-value.** The statement holds nothing but the routine name and its actual parameters. Nothing may stand in front of it and it must end the expression. | 8086 |
| E-021 | **Routine call, no in-value, with out-value.** Name plus parameter list acts like an identifier with a value. | 8122 |
| E-022 | **Routine call with in-value, no out-value.** The in-value stands in front of the name. The call must end the expression. | 8146 |
| E-023 | **Routine call with in-value and out-value** (`invalue rtn(params)`). The in-value stands in front, the parameters behind in parentheses, and the out-value is used in the rest of the expression. | 7953, 7997, 8197 |
| E-024 | The in-value is what binds to the routine at priority 11. To use a longer expression as in-value, put it in parentheses. | 7995 |
| E-025 | **Parameters.** Actual parameters are expressions or identifiers, separated by commas, in parentheses, right after the routine name. There must be one for each formal parameter. If the routine has exactly ONE formal parameter the parentheses may be left out. | 7953, 7993 |
| E-026 | A WRITE-only formal parameter needs a data-element as actual parameter. An expression is not allowed there. For READ WRITE the manual shows a store inside the parameter as valid and a plain sum as invalid. | 8295, 8351-8357 |
| E-027 | A call through a routine pointer is made with `IND`. Only routines at the outer level of a module can be called this way. `IND` cannot take a pointer to a routine that has an in-value. | 7834, 14593 |
| E-028 | **`CONVERT`** and **`FORCE`**: value on the left, a data TYPE on the right. | 6647, 6653 |
| E-029 | **Set constructor** (unnamed set with a constant group of members). General form `set-type-name "(" [ member { "," member } ] ")"` (section 4, `set-constructor`). The members are literals or literal expressions, each at most once; ranges are allowed. An empty list gives the empty set. The examples print braces, not parentheses. | 5753-5784 |
| E-030 | A set constructor may open a routine only when the whole statement stands in round brackets. (Measured: D-35, declarations.md X-65.) | 5787 |
| E-031 | A bare member list without the set type in front is a compile error in an executable statement. | 5689-5695 |
| E-032 | **`INSERT` / `REMOVE` on sets.** `member INSERT set` and `member REMOVE set`. The member may be an expression worked out at run time. | 5800-5843 |
| E-033 | **`INSERT` / `APPEND` / `REMOVE` on linked lists.** `identifier "INSERT" identifier ":" identifier`. | 5996-6006 |
| E-034 | **`IN` with a list.** The right side is a list of literals, constant names, names, run-time expressions or implied ranges, all of the type of the left side. | 6578 |
| E-035 | **`IN` with a set.** The right side is a set; the left side must be a possible member value, and may be a run-time expression. | 6578 |
| E-036 | **`NEW`.** `"NEW" type [ "IN" identifier ]` gives a pointer to a new data-element. For arrays the index sets follow the type. | 5862-5882 |
| E-037 | **`ERRCODE`** is a system variable of integer type. It may be read in an expression. | 8429, 3395 |
| E-038 | **`BIT`.** `"BIT" "(" identifier "," ( integer-literal \| identifier ) ")"` reads or stores one bit as a Boolean. The bit number must be an integer literal or constant. | 8625-8634, 8892-8893 |
| E-039 | **`MININDEX` / `MAXINDEX`.** `"MAXINDEX" "(" identifier "," integer-literal ")"`. The dimension number must be an integer literal, not a name and not an expression. | 8715-8743 |
| E-040 | **Order of side effects.** A routine call inside an expression may change a data-element that is used later in the same expression. | 6099 |
| E-041 | **A store between two routine names.** With an in-value/out-value routine written between two stores, the second target gets the value of the first store, not the routine's out-value. (Measured: D-05.) | 7999-8005 |
| E-042 | **Operands may be skipped.** When the left side of an OR already decides the result, the right side, and a store in it, may not be worked out. (Measured: D-16.) | 6452-6456 |
| E-043 | **Sub-expressions in either order.** The two bracketed halves of a division, and the terms of a sum, may be worked out in either order. Use parentheses to force an order. (Measured: D-15.) | 6406, 6411-6421 |
| E-044 | **Literal expressions** (compile-time). Integer: `+ - * / ** MOD ABS SHIFT NOT AND OR XOR MININDEX MAXINDEX SIZE`. Real: `+ - * / ABS`. Boolean: `NOT AND OR XOR`, and the relations with integer operands only. Parentheses may be used. | 3642-3745 |
| E-045 | A user routine with an out-value may be called without storing the out-value. The compiler gives no message. | 14649 |
| E-046 | A data-element declared WRITE-only can be read in an expression without a compile error; the result is unpredictable. | 14647 |

---

## 3. Statements

"ex-stmts" below means a group of executable statements (the manual's term).

### 3.1 Lines, separators, labels, plain expressions

| Id | Rule | RM |
|---|---|---|
| S-001 | One statement per line is the normal form. The end of the line ends the statement. A statement MAY end with `;`, and `;` lets several statements share a line. | 3473-3475, 3370 |
| S-002 | `&` at the end of a line joins the next line to it. | 3485 |
| S-003 | A statement that holds a MACRO call, an INLINE routine call or `$INCLUDE` may end with `;` but nothing may follow the `;` on that line. | 14591 |
| S-004 | **Expression statement.** An expression on its own is an executable statement. | 6097, 14304 |
| S-005 | **Label.** `label ":" unlabelled` (section 4, `statement`). A label has no data-element. It may stand only at the start of an executable statement. | 4285-4289 |
| S-006 | **Label declaration.** `"LABEL" ":" identifier { "," identifier }`. A label used by a GO must be declared. | 4291-4296 |

### 3.2 GO

| Id | Rule | RM |
|---|---|---|
| S-007 | `GO label-identifier`. Jumps without condition to another statement in the same routine. The label must be declared within the scope of the GO. | 6845-6853 |
| S-008 | A jump INTO a FOR - ENDFOR or DO - WHILE - ENDDO loop has unpredictable results. The manual warns; it does not say the compiler rejects it. | 6857 |
| S-009 | A GO may leave a loop and may leave an exception handler. | 7085, 7100, 7604, 8443 |

### 3.3 IF

| Id | Rule | RM |
|---|---|---|
| S-010 | Form: the grammar in section 4, `if-stmt` (the manual prints it at RM 6882-6888). | 6879-6894 |

| Id | Rule | RM |
|---|---|---|
| S-011 | `expr` must give a Boolean. | 6893 |
| S-012 | If the IF expression is TRUE its group runs, then control goes to the statement after ENDIF. If FALSE, each ELSIF expression is tried in order; the first TRUE one runs its group and control goes after ENDIF. The ELSE group runs only if the IF and every ELSIF gave FALSE. With no ELSIF and no ELSE, control goes after ENDIF. | 6896-6912 |
| S-013 | IF statements may be nested, and any executable statement may stand inside. ENDIF is always needed. | 6879, 2927, 2936 |

### 3.4 CASE

Form: the grammar in section 4, `case-stmt` (the manual prints it at RM 7005-7012).

| Id | Rule | RM |
|---|---|---|
| S-014 | `expr` may have at most 256 different values. It must be a) an enumeration with at most 256 values, or b) an integer in the range 0 to 255. (Measured: D-57.) | 7018 |
| S-015 | `value-list` lists integer or enumeration literals, or is an implied range. All values must be of the type of `expr`. | 7019-7023 |
| S-016 | No value may appear more than once in all the value-lists of one CASE. | 7023 |
| S-017 | Only one group runs. The others are skipped. | 7002 |
| S-018 | The ELSE group runs when the value is valid but in no value-list. If the value-lists do not cover every possible value, an ELSE is required. (Measured: not checked, D-57.) | 7025 |
| S-019 | If the value is invalid (for example outside a defined integer range) the whole CASE is skipped, unless there is an ELSE; then the ELSE group runs. | 7027 |
| S-020 | For an INTEGER RANGE the lower bound must be 0. The manual adds an unclear sentence: the range check uses 0 and the next power of 2 above the upper bound. | 7039 |

### 3.5 DO

| Id | Rule | RM |
|---|---|---|
| S-021 | `DO` ex-stmts `ENDDO`. The group runs again and again. There is no count and no end test of its own. | 7073-7085 |
| S-022 | The loop is left by a GO, or by a WHILE statement inside it (S-036). Without either it never ends. | 7085, 7370 |

### 3.6 FOR

Form: the grammar in section 4, `for-stmt` (the manual prints it at RM 7117-7121).

| Id | Rule | RM |
|---|---|---|
| S-023 | `control-ident` is an identifier whose type matches the values of the list. `list` is a list of INTEGER, ENUMERATION, ARRAY or POINTER data-elements. The `DO` is part of the form. | 7126-7128, 2898 |
| S-024 | The control identifier takes the values of the list in the order written. It may be used inside the loop. Changing it may upset the loop. (Measured: D-64.) | 7131 |
| S-025 | **List of single values.** Integer, enumeration or pointer values, as literals or as run-time expressions. The expressions are worked out once, when the loop starts. Changing the variables used in them later does not change the loop. | 7147 |
| S-026 | **Implied ranges.** A range of integer or enumeration type may be any item of the list, or the whole list. Bounds that need run-time work are worked out once, when the loop starts. | 7149 |
| S-027 | **Empty range.** If the end value of a range is smaller than its start value the range gives zero passes. This is tested when the loop starts: at compile time if both values are known then, otherwise at run time. | 7171 |
| S-028 | **Where the test is.** The test for the end of the list is at the END of the loop body. Stepping through a range also happens at the end. If the body sets the control identifier to the final value of the range or above, the stepping through that range stops. | 7169 |
| S-029 | **Arrays, integer control.** The list may hold one or more one-dimensional arrays. With an integer control identifier it takes the index values of each array in turn. | 7151 |
| S-030 | **Arrays, pointer control.** The control identifier may be a pointer of the element type of the array. It takes the addresses of the elements. Then only ONE array may be in the list. Not allowed for a PACKED array whose elements are smaller than the smallest addressable unit. | 7153 |
| S-031 | **Pointer implied ranges.** The list may hold one or more `head:link` ranges, to step through the records of a linked list. When the list runs out the control identifier is NIL. | 7155, 7177-7185 |
| S-032 | **REVERSE.** Applies to EACH implied range in the list: the range is run from its last value down to its first. The order of the items of the list is not changed. Ranges must still be written in rising order. REVERSE also applies to arrays in the list: from the upper bound down to the lower bound. REVERSE is not allowed with a pointer implied range (measured: D-67). | 7157-7159 |
| S-033 | **EXITFOR.** If present, its group runs when the list is used up. Then control goes to the statement after ENDFOR. If the loop is left in any other way the EXITFOR group is NOT run. | 7175 |
| S-034 | **After the loop** the control identifier has an unpredictable value. This is already so inside the EXITFOR group. (Pointer implied range: NIL, S-031.) | 7131, 7185 |
| S-035 | DO - ENDDO, IF - ENDIF and inner loops must lie wholly inside the FOR - ENDFOR. Loops may be nested to any depth the compiler's memory allows. | 7173 |

**FOR over a SET:** the RM text of 6.5 does not list SET as a kind of FOR list (RM 7128,
7145-7155). The BNF writes `FOR <identifier> IN <set> DO` (RM 14381) and never defines `<set>`.
The UG has a loop over a set (UG 1403-1407). See D-59 (measured).

### 3.7 WHILE and EXITWHILE

Form: the grammar in section 4, `do-stmt`, `for-stmt`, `while-stmt`, `exit-while` (the manual prints it at RM 7375-7381 and RM 7387-7395).

| Id | Rule | RM |
|---|---|---|
| S-036 | `WHILE expr` is a statement used INSIDE a DO - ENDDO or FOR - ENDFOR loop. `expr` must give a Boolean. Each time it is reached: TRUE - carry on with the next statement. FALSE - leave the loop; control goes to the statement after ENDFOR or ENDDO. | 7370, 7400, 7404 |
| S-037 | A WHILE may stand anywhere among the statements of a loop. Any number of WHILE statements may be in one loop. | 7408 |
| S-038 | **EXITWHILE.** If present, its group runs as soon as a WHILE ends the loop. | 7406 |
| S-039 | If a FOR loop has both EXITWHILE and EXITFOR, leaving through a WHILE runs the EXITWHILE group and NOT the EXITFOR group. | 7406 |
| S-040 | The manual shows a WHILE inside an IF inside the loop. | 7456-7458 |

UG only: a loop has zero or more WHILE statements and ONE optional EXITWHILE, which serves all
of them (UG 1336, 1348-1355). With both EXITWHILE and EXITFOR, EXITWHILE must come first
(UG 1389; measured: either order is taken, D-60).

### 3.8 ASSERT

| Id | Rule | RM |
|---|---|---|
| S-041 | `ASSERT expr`. `expr` must give a Boolean. TRUE: control goes to the next statement. FALSE: an error condition arises (ASSERTFALSE) and control goes where the handling of ASSERT errors says. | 7513-7523 |
| S-042 | An ASSERT that gives FALSE where no `ON ASSERTFALSE` handler is in force calls a runtime system routine. Its declaration: ND-100 `ROUTINE SPECIAL VOID, VOID : assert_handler ALIAS '5FATA'`, ND-500 `ROUTINE SPECIAL VOID, VOID : assert_handler ALIAS '#FATA'`. A user routine loaded before the PLANC library replaces it. | 7612-7618 |

### 3.9 ON ... ENDON (exception handlers)

Form: the grammar in section 4, `on-handler` (the manual prints it at RM 7537-7539).

| Id | Rule | RM |
|---|---|---|
| S-043 | A handler names one or more exception conditions, separated by commas. | 7537, 7549 |
| S-044 | The conditions: `ASSERTFALSE` (an ASSERT gave FALSE); `OVERFLOW` (arithmetic overflow; only hardware checks raise it); `POINTERERROR` (use through a NIL pointer - the manual says not implemented; raised by `NEW ... IN` when the space is too small); `RANGEERROR` (index or range fault - the manual says it is not built); `ROUTINEERROR` (a called routine left by ERRETURN); `STACKERROR` (stack overflow or underflow - not implemented, per the manual). | 7559-7577 |
| S-045 | **Where a handler is in force.** A condition is caught only in the source text that follows the ON ... ENDON group, in the same routine. It is a rule about the ORDER OF THE SOURCE TEXT, inside one routine. | 7549 |
| S-046 | **Which handler is chosen.** With several handlers in a routine, the one nearest before the place of the exception in the source text runs. (Measured: D-71, D-72.) | 7549 |
| S-047 | **Running a handler** is like a routine call; ENDON acts like RETURN and goes back to where the condition happened. (Measured: D-73.) | 7579 |
| S-048 | **Ways out of a handler** that was entered because of an ERRETURN: a) ENDON acts as if the last routine call had done a RETURN - the out-value and the WRITE parameters of that call then hold unpredictable values; b) a GO to a label; c) a RETURN or ERRETURN, which leaves the routine that holds the handler and goes to ITS caller. | 8431-8445 |
| S-049 | A ROUTINEERROR handler cannot set or repair the out-value or the output parameters of the routine that failed. | 7581 |
| S-050 | **No handler for ROUTINEERROR:** the routine is left as if by ERRETURN, and control goes up the call chain. (Measured: D-75.) | 7585 |
| S-051 | Stack overflow from recursive calls never enters a handler. `NEW` raises ROUTINEERROR, error code -1 for space taken in the stack, 0 for space in another area. POINTERERROR is raised only on overflow from `NEW` in an area other than the stack. | 7583 |
| S-052 | `ON OVERFLOW` does not catch overflow of unsigned integers. `ON ROUTINEERROR` does not work correctly in INLINE routines. | 14601, 14635 |
| S-053 | Errors in the input/output and open/close standard routines raise ROUTINEERROR, and `ERRCODE` then holds a value from the file system. | 9736 |

UG only, on the same points: for ASSERTFALSE, OVERFLOW and POINTERERROR the handler must be in
the SAME routine as the statement that raises the condition and stand before it in the text.
For ROUTINEERROR and STACKERROR it may also be in a routine up the call chain. With several
possible handlers the last one in the source before the statement is used (UG 9401-9403). If the
handler does not change the flow, running goes on right after the instruction that raised the
condition (UG 9405).

### 3.10 RETURN, ERRETURN, ERRCODE

| Id | Rule | RM |
|---|---|---|
| S-054 | A routine is left when execution reaches a RETURN, an ERRETURN or the ENDROUTINE. Any number of RETURN and ERRETURN statements may be in one routine. | 8405 |
| S-055 | `[expression] RETURN`. The expression MUST be there if the routine has an out-value, and its value must be of the out-value type. RETURN hands the out-value back to the caller. | 8409-8413, 8425, 7912 |
| S-056 | RETURN or ENDROUTINE both give a normal exit. But a routine with an out-value must be left through a RETURN or an ERRETURN. When the out-value is not VOID the compiler wants to see a RETURN somewhere in the routine. | 8423 |
| S-057 | `expression ERRETURN`. The expression must be INTEGER. | 8415-8421 |
| S-058 | **Which handler an ERRETURN reaches.** Control goes back to the calling routine. If it has an ON ROUTINEERROR before the call, that handler runs. If not, the search goes on up the call chain until a routine with a handler is found; at the outer level the program ends with a run-time error message. (Measured: D-75, D-77.) | 8427 |
| S-059 | **ERRCODE.** An ERRETURN puts the value of its expression in the integer system variable ERRCODE. (Measured: D-76.) | 8429 |
| S-060 | After an abnormal exit the values of WRITE and READ WRITE parameters are NOT copied back to the caller. | 8293 |
| S-061 | `ERRETURN` is not available in routines declared STANDARD. (The manual misspells the word here; see D-80.) | 7812 |

### 3.11 USING ... ENDUSING (RM section 5.6)

Form: the grammar in section 4, `using-stmt` (the manual prints it at RM 6752-6758).

| Id | Rule | RM |
|---|---|---|
| S-062 | USING exists from compiler version G on. Each item of the list is an expression that gives a record or a pointer to a record. Items are separated by commas. | 6723, 6761 |
| S-063 | Inside, the components of the listed records may be named by the component name alone. The statement opens a new scope that holds those component names. | 6763-6765 |
| S-064 | `USING v1, v2, ... vn` is the same as nested USING statements in that order. If `v1` and `v2` both have a component `F`, a plain `F` means the one of `v2`. The one of `v1` must be written `v1.F`. | 6787-6815 |
| S-065 | Each listed item is kept in a temporary pointer made at the USING. If a record pointer named in the list changes inside the block, plain component names still reach the record it pointed at when the block was entered. | 6819 |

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

Each item says what is wrong or missing. For a settled item the probe result is the rule;
"Was" says in short, in our words, what the manual left open.

### Store and change

- **D-01** **Settled (QN08, QN10, PLANC-500 G and PLANC-100 F):** `=:` stores and `:=:` changes; both are taken with no message in every example form, results in D-02 and D-03. Was: The priority table and the symbol list print the store and change operators damaged (RM 6156, 6158, 3423-3424); the BNF prints `=:` and `:=:` (RM 14341). Measured tokens settle the spelling; the table itself is damaged.
- **D-02** **Settled (QN08, QN09, PLANC-500 G and PLANC-100 F):** `3+5 =: int` gives 8; `2+2 =: int1 =: int2` gives 4 and 4; `1+2 =: int1+4 =: int2` gives 3 and 7; `5*4+1 =: int` 21; `5*(4+1) =: int` 25 (QN08): the manual's stated results hold. `5# =: int` as printed gives ILLEGAL CHARACTER on PLANC-500 G and only WARNING EXPRESSION DOES NOT STORE A VALUE on PLANC-100 F (QN09): the `#` is not part of the language form. Was: The store examples (RM 6177-6201) print the operator damaged, and the first one has a stray `#` that nothing explains.
- **D-03** **Settled (QN10, PLANC-500 G and PLANC-100 F):** `3 =: int` then `4 :=: int =: k` gives int 4, k 3. `3 =: i; 4 =: j` then `i :=: j =: i` gives i 4, j 3: the two operators swap. `1 =: a; 2 =: b; 0 =: c(1) =: c(2)` then `a :=: b =: c(b)` gives a 1, b 1, c(1) 2, c(2) 0: the index of `c(b)` is read after the change wrote b. Was: The change examples (RM 6226-6242) print a ratio sign in place of colons and lose characters. The readings in 1.4 come from the prose only.
- **D-04** **Settled (EXP01, QE01):** the right side of a store is one operand: `a =: b + 1 =: c`, `x * a =: b + 1 =: c` and `2 + a =: b * 3 =: c` work as read in 1.3 (EXP01); `5 =: r.f`, `6 =: arr(i)` and `7 =: IND(p)` store (QE01). Was: the manual never says in words what the right-side priority 12 means; the reading in 1.3 came from examples.
- **D-05** **Settled (QE30, QF05):** `i =: rtn =: j` with `ROUTINE INTEGER,INTEGER : rtn` is taken with no message; rtn is called (its OUTPUT runs once) and j gets the value of i (3), not the out-value (5). Was: the manual (RM 8002) says j gets the value of i, not the routine's out-value, and does not say what happens to the routine.
- **D-06** **Settled (QE02):** `300 =: by =: iv` with `BYTE : by` gives iv = 44: the rest of the expression sees the cut value (RM 6148). Was: RM 6163 says the value is unchanged by the store, RM 6148 that the stored value is cut off; which one the rest of the expression sees was not stated.
- **D-07** **Settled (QJ09, QK01):** `(n :=: h) =: m` with n INTEGER 70000 and h INTEGER2 1 is taken with no message; m gets 1, h 4464, n 70000 on PLANC-500 G (on PLANC-100 F, where INTEGER is 16 bits, n is 4464 too): the change passes on the value that went into its left operand (QK01). Before: with h INTEGER2 and n INTEGER, `(70000 =: h) =: n` is taken with no message and n gets 4464, the value h holds: the store passes on the target's value, not the left side's (QJ09). Was: the result type of `=:` and `:=:` is not stated.
- **D-08** **Settled (QE03):** `a1 :=: a2` on two INTEGER ARRAYs is ILLEGAL DATA TYPE "A2". Was: change is listed for simple types only (RM 6158); the message for an array or record was not stated.
- **D-09** **Settled (EXP01, QE19):** `i :=: j =: i` swaps (EXP01: 3 and 4 become 4 and 3); `a:=:b=:a` inside an OUTPUT parameter gives the value 3 and swaps 5 and 3 (QE19). Was: the swap was only implied by the manual's example.
- **D-10** **Settled (QN11, PLANC-500 G and PLANC-100 F):** `(3 =: i) * (2 =: j) =: k` gives i 3, j 2, k 6. The UG's 9 for k is wrong. Was: UG 2930-2933: the result the UG gives for its product-of-two-stores example does not match the arithmetic. The UG text is wrong or damaged there.
- **D-11** **Settled (QN08, QN14, PLANC-500 G and PLANC-100 F):** `1+2 =: int1+4 =: int2` gives 3 and 7 (QN08) and `5 =: int1 dbl =: int2` gives 5 and 10 (QN14): the left side of a store takes everything before it, the right side only the name. This is the RM's 1 left, 12 right; the UG's word is the other way round, the behaviour is the same. Was: UG 2922 uses the word "priority" in the opposite sense from the RM when it speaks of the two sides of a store. The RM gives the left side 1 (lowest) and the right side 12.
- **D-12** **Settled (QR12, QR15):** `5 =: @` is ILLEGAL DATA TYPE "@", with a VOID and with an INTEGER in-value. Was: the RM does not say; the UG (7071) says `@` cannot be stored into.
- **D-13** **Settled (QE31):** `9 =: a(2:3)` fills both elements of the subarray (a(1) stays 0). Records not measured here. Was: a single value stored into a whole array fills every element (RM 4924-4946); subarrays and records were not covered.
- **D-14** **Settled (QD42, QE50):** the rule is not checked for subarrays: `a(1:3) =: b(1:2)` (lengths differ) is taken with no message (QD42), and `a(1:2) =: b(3:4)` copies 7, 8 into b(3), b(4) (QE50). Was: array copy needs the same index sets (RM 4912), but the subarray examples copy between different bounds of the same length (RM 4999, 5003-5004).

### Order of evaluation

- **D-15** **Settled (QE04):** `(1 =: i) + (i + 1)` with i = 10 first gives 3: the left half is worked out first. Was: RM 6119 says equal priorities go left to right; RM 6406 and 6416 say parts may be worked out in either order.
- **D-16** **Settled (QE05, QE20):** the right side of OR and AND is not worked out when the left side decides: `TRUE OR (1 =: x) = 1` and `FALSE AND (2 =: x) = 2` leave x at 0 (QE05), and so do `(x = 0) OR (1 =: y) = 1` and `(x = 0) AND (2 =: y) = 2` with a run-time left side (QE20). Was: RM 6450-6456 says part of an expression may not be worked out at all, with an OR example, but not whether this always happens.
- **D-17** **Settled (QE32):** the manual's example `i=1 OR 1.5+i=:r>10.1` is refused: ILLEGAL DATA TYPE "+". The rule (no mixing) wins. Was: that example (RM 6454) mixes integer and real, against T-4.
- **D-18** **Settled (QE21):** `2 =: b =: c(b)` with b = 1 first stores 2 into c(2): the index uses the value b got from the store before it. Was: shown only by change example 3 (RM 6248).
- **D-19** **Settled (QE33):** `f((1 =: i), i + 1)` with i = 10 first passes 1 and 2: parameters are worked out left to right. Was: not stated.

### Priorities

- **D-20** **Settled (QN14, PLANC-500 G and PLANC-100 F):** with `ROUTINE INTEGER,INTEGER : dbl` (`@ * 2`), `1 + 3 dbl` gives 7: the routine binds more strongly than `+`. `5 =: int1 dbl =: int2` gives int1 5, int2 10: the right side of a store binds more strongly than the routine, as priority 11 below 12 says. `1 + twice(3) * 2` gives 13. So RM 6123 ("higher than all operators") is loose. Not measured: a routine next to `**`, `ABS`, `MOD`. Was: RM 6123 says user routines bind more strongly than all operators; RM 7828 and 7995 give them priority 11; RM 8197 says higher than most operators. 11 is below the right side of the store (12) and below `ADDR`/`IND` (14), and equal to `**`, `ABS` and `MOD`. The first sentence is wrong or loose.
- **D-21** **Settled (QN12, PLANC-500 G and PLANC-100 F):** with x 7, y 6, z 4: `x*y-z` 38, `x*y/z` 10, `x/y*z` 4, `x-y*z` -17. `*` and `/` work left to right and before `-`; the manual's "add x and y" beside `x*y-z` is a slip. Was: RM 6359-6363: two priority examples whose printed operators do not match the words beside them; both point to a page note the scan does not carry under that number.
- **D-22** **Settled (probe) (QK02, QK03, QK36, QK37, QM13, QO02):** `r.a(2)` (an array component) stores and reads the element (QK02). IND without brackets takes the name alone, as ADDR does: `IND p.f` with p a record pointer is `(IND p).f` and prints the component (QK03); `IND r.pc` with r a record is ERROR ILLEGAL DATA TYPE "REC" (QK36); `IND ap(2)` with ap a pointer array is ERROR ILLEGAL DATA TYPE "" (QK37). The same on PLANC-500 G and PLANC-100 F. `:` binds weaker than `+` and `*`: with n = 4, `n IN 1:2+2` and `n IN 2*2:9` are both TRUE (QM13, both compilers). `,` binds weaker than `:` and `+`: with n = 5, `n IN 1:2, 5`, `n IN 1, 3+2` and `n IN 9, 4:6` are all TRUE, no message (QO02, both compilers). Ours refuses the list after IN: BUGS.md B17. Was: the priorities of `.`, `:` and `,` are given only in the UG; that of indexing nowhere.
- **D-23** **Settled (QE06):** `2 ** 3 ** 2` gives 64: `**` binds to the left. Was: not shown.
- **D-24** **Settled (QE07):** `+5 =: a` is ILLEGAL DATA TYPE "+": there is no unary plus. Was: unary `+` is in no table.
- **D-25** **Settled (QE08, QE17, QE18, EXP02):** `a*-1` is WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX "*-" (QE17); `a * -1` with blanks is taken (QE08); `a MOD -2` with a = 3 gives 1 (QE18). Was: the manual writes a unary minus right after MOD (RM 6331); the lexer joins a run of punctuation into one token.
- **D-26** **Settled (QE48):** `NOT a IN s` with a = 3 and s empty is TRUE, so it is `NOT (a IN s)`. Was: follows from the priorities, never shown.
- **D-27** **Settled (QE25):** `i IN 1,3,5 =: a` reads the list up to `=:` and the BOOLEAN goes into INTEGER a: ILLEGAL DATA TYPE "A". Was: the manual shows IN with a comma list inside an expression (RM 6598) but not where the list ends; the UG shows IN with one range or a set only (UG 8510-8513); IN with a pointer implied range is named (RM 4281) but never shown; appendix G item 5 calls IN a standard routine (RM 14599).

### Single operators

- **D-28** **Settled (QE22, QE23):** `++ i` and `-- i` on an INTEGER step by one (5, 6, 4); `++ r` on a REAL is taken with no message. Was: only the prefix form is shown; the RM allows real, the UG integer and pointer only (UG 6597-6598) and enumerations (UG 5914); on a pointer the RM and UG differ on the step size.
- **D-29** **Settled (QE09):** with x = -27: `x MOD 5`, `x MOD -5` and `(-27) MOD 5` all give -2: the sign follows the first operand. Was: the manual's MOD examples (RM 6319-6340) never have a truly negative first operand, since unary `-` binds more weakly than MOD and a leading `-` is never part of a number.
- **D-30** **Settled (QE10, QE29):** integer `/` rounds toward zero: -7/2 and 7/-2 give -3. Division by zero gives no trap; the printed value fills the field with `*` (QE29). Was: rounding not stated; for division by zero the UG says OVERFLOW (UG 9413), the RM nothing.
- **D-31** **Settled (QE51, QF06, QF32, QG01):** on INTEGERs `2 ** -1` gives 0 and `2 ** 3` gives 8 (QE51). REAL ** INTEGER is taken: with r = 2.0, `r ** 3` gives 8.0 and `r ** -1` gives 0.5 (QF32). INTEGER ** REAL and REAL ** REAL are ILLEGAL DATA TYPE "**" (QF06). Overflow gives no message and the result wraps: with i = 2, `i ** 40` gives 0 and `i ** 31` gives -2147483648 (QG01). Was: result type, negative exponent and overflow not stated in the RM.
- **D-32** **Settled (QE28):** `-8 SHIFT -1` gives -4 and `-8 SHIFT 1` gives -16: the right shift keeps the sign. Was: the RM text on the sign bit (RM 6304) is unclear; a count larger than the word and the result size are not stated.
- **D-33** **Settled (QE11):** 12B XOR 14B is 6 (00110), AND is 8, OR is 14: the manual's XOR line is wrong. Was: the integer logic example (RM 6509-6517) prints an XOR result that does not match the bits.
- **D-34** **Settled (QM24, PLANC-500 G and PLANC-100 F):** see declarations.md X-30: NOT gives the members not in the operand; the RM 5732 list is the wrong one. Was: The two NOT examples over the same sets (RM 6535 and RM 5732) give different results; RM 5732 lists a member that is in the operand, so it is wrong (measured: declarations.md X-30).
- **D-35** **Settled (QE34, QE35, QE47):** `(ts(1,3) =: s)` with round brackets is taken and fills the set (QE47); `ts[1,3]` is ILLEGAL SYNTAX "[", EXPECTS ")" ILLEGAL SYNTAX "END OF STATEMENT" and the warning EXPRESSION DOES NOT STORE A VALUE (QE35). QE34 adds `ABS s` and never finishes (see declarations.md X-21). Was: the general form uses round brackets (RM 5755) but every example prints braces (RM 5777, 5692); the compiler folds `{` to `[`.
- **D-36** **Settled (QD33):** cannot be measured: `ABS` of a set makes PLANC-500 G stop with no summary line (declarations.md X-21). Was: the table calls it the number of members (RM 6442), the text and example the declared size of the base type (RM 6448, 6537).
- **D-37** **Settled (QE12):** `b1 = b2 =: b3` on BOOLEANs is taken with no message. Was: the relation type lists (RM 6553, 6559-6564) do not name Boolean; how two BYTES of different length compare is only in the UG (UG 6922-6926).
- **D-38** **Settled (scan damage, QN13, PLANC-500 G and PLANC-100 F):** with 1.5 and 3.7 (REAL and REAL PRECISION (9)), `<`, `<=` and `><` give TRUE, `=`, `>` and `>=` FALSE. Three operators fit the stated result, so no probe can say which one was printed; every REAL relation works across two precisions. Was: RM 6604: the operator in a REAL comparison example is lost in the scan (several operators fit the stated result).
- **D-39** **Settled (LEX11, LEX15, EXP08):** `a <> b` and `a =< b` are ILLEGAL SYNTAX "<>" / "=<" with WARNING EXPRESSION DOES NOT STORE A VALUE; `><` and `>=` are taken and work (EXP08). Was: the RM uses `><`; the UG table and priority list use other spellings (UG 6051, 2887).
- **D-40** **Settled (QE26):** `r CONVERT INTEGER` rounds toward zero: 2.7 gives 2, -2.7 gives -2. Was: the form names an identifier on the left (RM 6647), the examples use expressions; rounding and overflow are not stated; how far the type on the right reaches (RM 6692) is left to the parser.
- **D-41** **Settled (DCL36, QG03):** FORCE between simple types of different size is WARNING ILLEGAL DATA-ELEMENT TO BE CONVERTED (a warning, three cases). A record of two INTEGERs FORCE INTEGER gives the same warning (QG03; ours gives no message, BUGS.md B12). Was: the RM says a compile-time message (RM 6707) without saying error or warning; the UG shows a warning (UG 6326); the RM allows any types (RM 6683), the UG simple types only (UG 8263).
- **D-42** **Settled (probe) (QE52, QF07, QO03):** `'ab' // 'cd' =: b` is WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX "//": PLANC-500 G has no `//` (QE52). `1 (% inside %) =: a` is ILLEGAL SYNTAX "END OF STATEMENT": there is no `(% ... %)` comment (QF07). Neither compiler has the PRIORITY clause: `ROUTINE INTEGER,INTEGER : dblp PRIORITY +` gives ILLEGAL SYNTAX "PRIORITY", NOT PREVIOUSLY DECLARED "PRIORITY", EXPECTS ":" ILLEGAL SYNTAX "+" and WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "+" on that line, and ILLEGAL DATA TYPE "+" at each later use of `+` (QO03, PLANC-500 G and PLANC-100 F alike). Ours is equal on F; on G it leaves out the first message: BUGS.md B18. Was: `//`, the PRIORITY clause and `(% ... %)` comments are in the UG only.

### Expression forms

- **D-43** **Settled (QE13):** `4 =: a[2]` is ILLEGAL SYNTAX "[": square brackets are not taken. Was: many examples print square brackets where round ones are meant (RM 3743, 7348, 7486, 8259, 8229, 6586).
- **D-44** **Settled (QE37):** `f (4) =: a` with a blank before `(` is a call (prints 5). Was: calls by placing names side by side need the symbol table; a blank before `(`, a one-parameter call followed by an operator, and a routine without in-value after a value are not stated. RM 7953 takes the name just before as in-value; RM 7995 allows a bracketed expression.
- **D-45** **Settled (QF08):** a routine declared with the name `+!` (`ROUTINE INTEGER,INTEGER (INTEGER) : +!(y)`) is taken, and `3 +! 4 =: a` calls it (a = 7). Was: routine names made of operator characters appear in examples (RM 8222-8269) with no rule given; the lexer probes reported `!!` and `!+` as ILLEGAL SYNTAX.
- **D-46** **Settled (QE53, QF09):** `ADDR k =: p` and `IND p =: j` without brackets work (j = 6; QE53). `ADDR (a + 1) =: p` is taken with no message and `IND p` then gives the value of the expression (1 with a = 0; QF09). `ADDR rec.element`: declarations.md X-61. Was: ADDR and IND appear without brackets in examples (RM 7852, 7854, 5349); ADDR of a constant is allowed (RM 4258); ADDR of an expression is not stated.
- **D-47** **Settled (QF10):** both are taken and index: `t(2) (3)` on a two-dimension array gives t(2,3) (23), and `IND (ap) (2)` on an INTEGER ARRAY POINTER gives element 2 of the array it points at (8). Was: two bracket groups in a row appear in examples; how to tell an index list from a parameter list or a bracketed operand is not stated.
- **D-48** **Settled (QE38):** `TRUE =: BIT(i,3)` is the storing form: i becomes 8. Was: the BIT example prints the store damaged (RM 8630) and the table gives the storing form a Boolean in-value (RM 8892).
- **D-49** **Settled (QE14):** `a + b` alone is WARNING EXPRESSION DOES NOT STORE A VALUE. Was: not in the manual; RM 14649 says an unused out-value of a user routine gives no message.
- **D-50** **Settled (QN14, QN17, PLANC-500 G and PLANC-100 F):** `twice(5)` gives 10, `twice(3*2*4)` 48 (the manual's 22 is wrong), `twice(int1)` with int1 2 gives 4 and leaves int1 2 (QN14). An expression given for a WRITE parameter, `triple(3+5)`, is ERROR INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE (QN17). Was: RM 8326: the stated result of a routine example does not match its arithmetic (damaged). RM 8387 and 8389: the in-value of two calls is lost in the scan.
- **D-51** **Settled (QE39):** `(1,2) =: r1` into a record is ILLEGAL SYNTAX ",". Was: a record value written as a list in a store is mentioned only in the UG (UG 6616).

### Statements

- **D-52** **Settled (QD55):** see declarations.md X-24: an undeclared name followed by `:` gives NOT PREVIOUSLY DECLARED, IDENTIFIER ALREADY SPECIFIED/DECLARED "" and ILLEGAL SYNTAX "=:". Was: a name and a colon at the start of a statement can be a label (RM 6872), a declaration with a user type (RM 7046) or the start of a range; the parser must look the name up.
- **D-53** **Settled (QE40):** a GO forward to a label placed later, with LABEL declared in the routine body, works. Was: where the LABEL declaration must stand, forward jumps (shown, RM 7100-7103), jumps to an outer routine's label, labels declared but never placed or placed twice - not covered; RM 4291 points to section 7.8, which says nothing on labels (RM 8591-8595).
- **D-54** **Settled (QE16, QE27):** `IF a = 1 THEN 2 =: b ENDIF` and `IF a = 1 THEN 2 =: b ELSE 3 =: b ENDIF` on one line need no `;`. Was: appendix G item 15 (RM 14645) and the UG (7865) touch code on the same line as keywords; not stated for IF.
- **D-55** **Settled (QE15):** `5 =: a, 6 =: b` is ILLEGAL SYNTAX ",": scan damage, not a form. Was: one example separates two statements by a comma (RM 8052) where its twin uses `;` (RM 8018); the BNF also shows a comma list (RM 14310).
- **D-56** **Settled (QE41):** two ELSIF parts in one IF are taken and the right one runs. Was: the BNF has ELSIF without repeat marks (RM 14365); the text allows any number (RM 6884-6885).
- **D-57** **Settled (QE42, QE43):** CASE on a plain INTEGER is WARNING OUT OF RANGE on the CASE line; a CASE with no ELSE gets the same warning only, so "ELSE must be present" is not checked. Was: whether a plain INTEGER, constant names or literal expressions are allowed (RM 7019; BNF RM 14373), whether the ELSE rule (RM 7025) is checked, the unclear power-of-2 sentence (RM 7039), and empty INCASE or CASE parts were not covered.
- **D-58** **Settled (QE44):** `FOR i IN 1:3` with no DO is EXPECTS "DO" ILLEGAL SYNTAX "END OF STATEMENT". Was: one note (RM 7180) shows FOR with no DO; the general form and RM 2898 require it.
- **D-59** **Settled (QE45):** `FOR i IN s DO` over an INTEGER RANGE SET is taken and goes through the members (2, 5). Was: not in the RM text, undefined in the BNF (RM 14381), shown in the UG (UG 1405).
- **D-60** **Settled (GEN18, QF11):** both orders are taken with no message: EXITFOR then EXITWHILE (GEN18) and EXITWHILE then EXITFOR (QF11). When the loop ends through its WHILE, the EXITWHILE part runs and the EXITFOR part does not (QF11 prints 1). Was: the RM form puts EXITWHILE first (RM 7391-7394), the BNF EXITFOR first (RM 14403-14404), the UG requires EXITWHILE first (UG 1389).
- **D-61** **Settled (GEN17, QF12):** one EXITWHILE serves two WHILE in one loop (GEN17, no message). A second EXITWHILE in the same loop is EXPECTS "ENDDO" ILLEGAL SYNTAX "EXITWHILE", ILLEGAL SYNTAX "EXITWHILE" and ILLEGAL SYNTAX "ENDDO" (QF12). Was: the RM ties EXITWHILE to the WHILE that ended the loop (RM 7406) and shows two WHILE with one EXITWHILE (RM 7490-7496); the UG says one EXITWHILE serves all (UG 1336).
- **D-62** **Settled (QF13):** a pass that reaches the word EXITWHILE ends there and the loop goes on; the EXITWHILE part runs once, when the WHILE is FALSE (a = 4, the body before EXITWHILE ran 3 times, the part after it once). Was: implied by the manual, never said.
- **D-63** **Settled (QF14, QF35, GEN17):** a WHILE in no loop is MISPLACED STATEMENT "WHILE" (QF14). A WHILE inside an IF is taken (GEN17), and inside an IF of an inner loop it leaves the inner loop only (QF35 prints 3 3 2). Was: a WHILE in an IF is shown (RM 7456-7458); a WHILE in no loop and nested loops are not covered.
- **D-64** **Settled (QE46):** changing the control variable in the body counts: `FOR i IN 1:5` with `i + 1 =: i` in the body runs for 1, 3, 5. Was: the end test is at the end of the loop (RM 7169); the effect for single values and under REVERSE is not stated.
- **D-65** **Settled (QE55):** `FOR a(1) IN 1:2 DO` is ERROR ILLEGAL CONTROL IDENTIFIER: the control must be a plain name. Was: the form says only "identifier" (RM 7126).
- **D-66** **Settled (QG20):** the first part may be an expression: `FOR cur IN n1.link:link DO` over n1 -> n2 -> n3 runs for n2 and n3 (prints 2 3), and the second name is the component `link` (QG20). Was: the second name is a record component (RM 3332), though one note writes it like a variable (RM 7180); an expression as first part is not stated.
- **D-67** **Settled (QG02):** `FOR cur IN REVERSE head:link DO` gives WARNING NOT IMPLEMENTED at the FOR line (QG02). Was: REVERSE with a pointer control over an array is allowed (RM 7159), with a pointer implied range not (RM 7157); the message is not stated.
- **D-68** **Settled (QN15, PLANC-500 G and PLANC-100 F):** the example with `LABEL : next` declared in the routine, `GO next` inside the FOR and `EXITFOR` between the body and the exit part compiles and prints 100 (the GO leaves at the first element). With no `LABEL : next`, `GO next` gives ILLEGAL SYNTAX "NEXT" and ILLEGAL DATA TYPE "GO" with 10 more messages; `LABEL : next` before PROGRAM, at module level, gives MISPLACED STATEMENT "LABEL" (the first runs of QN15 this round, not kept). The example leaves out the LABEL declaration. Was: FOR example 11 (RM 7347-7356): its loop exit and flag logic look damaged; it does not affect the grammar.
- **D-69** **Settled (QF15):** the comma is needed: `ON OVERFLOW ROUTINEERROR DO` is EXPECTS "DO" ILLEGAL SYNTAX "ROUTINEERR", EXPECTS "ENDON" ILLEGAL SYNTAX "ROUTINEERR", ILLEGAL SYNTAX "ROUTINEERR" and ILLEGAL SYNTAX "ENDON" on the ENDON line (the name is cut to 10 characters in the message). `ON RANGEERROR DO` is taken. Was: the form has commas (RM 7537), the BNF none (RM 14421); RANGEERROR is in the RM list (RM 7570) and missing from the UG syntax (UG 9371-9376).
- **D-70** **Settled (QF16):** ON ... ENDON inside an IF is taken; normal running skips the handler body, and the handler is in force for a later call in the text after the IF (ERRCODE 7 reaches it). Was: where an ON may stand and whether normal running skips its body are not stated.
- **D-71** **Settled (QF17):** with an ON ROUTINEERROR and then an ON ASSERTFALSE before the call, a routine error goes to the ROUTINEERROR handler, the earlier one for the right condition (as the UG says), and does not go up to the caller. Was: the RM picks the handler nearest before the statement (RM 7549) without saying what happens when that one is for another condition; the UG picks the last one for that condition (UG 9403).
- **D-72** **Settled (QF18):** text order counts. A call that stands above the handler in the text, reached by a GO back to a label above it after the ON was passed, does not use that handler: the routine is left and the caller's handler runs. Was: the RM rule is about text order (RM 7549); a backward GO was not covered.
- **D-73** **Settled (QJ11, QK09, QK11, QM14, QO04, QP25, QP26):** after an ON ROUTINEERROR handler, running goes on after the call that failed (QJ11, QK09). After an ON ASSERTFALSE handler it goes on at the statement after the ASSERT: `ASSERT a = 5` with a = 0, the handler prints 1, then the next statement prints 2 (QK11). OVERFLOW on PLANC-100 F: the code tests the overflow bit after every add (`BSKP ZRO SSQ`, then a jump to the handler; listing of QP25), so with the 16-bit INTEGER `32767 =: a`, `a + 1 + 1 =: b` runs the handler once (prints 9) and running goes on inside the expression, at the instruction after the test: the second `+ 1` and the store run, but on the value the handler left in the A register, the width of its own OUTPUT: b is 5 with `'I4'` in the handler (QP25), 7 with `'I6'` (QP26). OVERFLOW on PLANC-500 G cannot be reached: the handler body is placed in the code and jumped over (`GO`), and no instruction, address or object record refers to it (listing of QM14; docs/measurements/nd500-traps-2026-10-11.md), and no trap is on in a default link, so `a * 4 + 1` and `a + 1 + 1` run on with no handler (QM14 prints 2, QP25 prints 2 and 32769). F on `a * 4 + 1` with a = 2000000000 (QO04) does not run it either (prints 2). Was: the RM says control goes back to where the condition happened (RM 7579); the UG says to the instruction or statement after it (UG 9405, 1155); for ROUTINEERROR the RM says it is as if the call had returned (RM 8441); for the others nothing exact.
- **D-74** **Settled (scan damage, text only):** the appendix text cannot be repaired by a probe. The operators it misses are each measured in their own rows (D-01 to D-03, D-21, D-31 to D-33, X-20); the grammar in section 4 rests on those, not on the appendix. Was: Appendix F for expressions is damaged beyond use (RM 14312-14341): brackets do not pair, the operator list misses several operators and has damaged entries, and two rule names are never tied together. The grammar in section 4 does not rest on it.
- **D-75** **Settled (probe) (QK09, QK10, QM15, QO05):** r1 has an ON ROUTINEERROR handler and calls r2, which has none and calls a routine that does ERRETURN: r1's handler runs, the rest of r2 does not, and r1 goes on after its call of r2 (QK09, prints 7 2 3). An ERRETURN inside a handler goes to the handler of the caller: the rest of the handler and of r1 do not run (QK10, prints 7 18 3). A routine r2 nested in r1, with no handler, doing `5 ERRETURN`: r1's handler runs (ERRCODE 5), the rest of r2 does not, r1 goes on after its call (QM15, prints 5 2 3). Where the caller and the enclosing routine differ (`outer` with a handler holds `inner`, which does `5 ERRETURN`, and `caller`, which has its own handler and calls `inner`): the handler of `caller` runs, not the one of `outer`; the rest of `inner` does not run, `caller` goes on after its call, then `outer` and the main program go on (QO05, prints 25 2 3 4). So the search follows the calls, not the nesting. The same on both compilers. Ours refuses QO05 by name (ON inside a nested routine not compiled). Was: the RM search up the call chain (RM 8427) does not say which handler in a higher routine is used, whether an enclosing routine's handlers count, or what an exception inside a handler does.
- **D-76** **Settled (QE56, QF19, QJ11):** `5 =: ERRCODE` is taken with no message (QE56). Before any ERRETURN ERRCODE is 0 (QF19). ERRCODE is per routine: routine r1 calls a routine that does `v ERRETURN` with 7; r1's handler and r1 after the call print 7, and the PROGRAM routine after the call of r1 prints 0 (QJ11). Was: storing into ERRCODE, its start value and whether it is per routine (appendix C hints per routine, RM 12243) are not stated in chapters 5 to 7.
- **D-77** **Settled (QE57, QF20):** a bare `ERRETURN` in a routine is ILLEGAL DATA TYPE "ERRETURN" (QE57). `5 ERRETURN` in the PROGRAM routine compiles with no message; when run under nd500x it prints the OUTPUT before it and then stops with nd500x's line `protection violation: at program address 1 53B, data address 0 10B, not handled by the program` and no PLANC message (QF20). Was: the form requires an expression (RM 8417); an ERRETURN in the PROGRAM routine ends the program with a run-time message whose text is not given (RM 8427).
- **D-78** **Settled (QR06):** `5 RETURN` in a routine with a VOID out-value is ILLEGAL DATA TYPE "RETURN" (routines-modules-commands.md D-39). Was: not covered by the RM; the UG says RETURN then has no in-value (UG 10077); the compiler checks only for at least one RETURN (RM 8423).
- **D-79** **Settled (QF21, QJ12, QK12):** a local `INTEGER : f` in the PROGRAM routine, where a global record has a component f, gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "F"; linked anyway, `1 =: f`, then `USING v1` with `5 =: f`, prints 5 for f and 5 for v1.f. A GO out of a USING to a label after ENDUSING is taken with no message, and the statement after the GO is not run (QJ12, prints 5). A GO into a USING from outside to a label inside it is taken with no message on PLANC-500 G, and `f + 10 =: f` there leaves v1.f at 1 (QK12, prints 1: the record is not set up when the block is entered that way). PLANC-100 F gives ERROR ILLEGAL SYNTAX "USING" and QUALIFIER REQUIRED for f on that probe. Ours differs on QK12 (the program stops): BUGS.md B12. Was: a GO into or out of a USING is not covered; RM 8593 forbids declaring a name twice in nested routines, yet USING hides names (RM 6815).
- **D-80** **Settled (QK04, QK05, QK06, QK07):** only `ERRETURN` and `INISTACK` are words: `v ERRORRETURN` gives WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "ERRORRETUR" (the name cut to 10 letters, QK04), `v ERRRETURN` the same with "ERRRETURN" (QK05); `INITSTACK stack` and `INSTACK stack` give NOT PREVIOUSLY DECLARED and EXPECTS ":" and the compile ends with no summary line (QK06, QK07). The same on both compilers. Was: the RM and UG misspell these keywords in places (RM 7812, 2980; UG 10263, 9405); the keyword list has `ERRETURN` (RM 3396).
- **D-81** **Settled as far as the machines allow (QO06, QO15, QP01; file search):** the ND-100 name is `5STCO`: the routine `down` of QP01 calls `5ENTR` at its entry on PLANC-100 F (listing), and with a routine of the program named `5STCO` by ALIAS and exported (QP01) the loader takes that one (the map lists `5STCO` at 76, in the program), the ` - STACK OVERFLOW AT` line of QO06 is no longer printed, and the program never ends (stopped by the time limit after printing 1). The ND-500 name cannot be measured: PLANC-500 G does not check the stack (QO06 and QP01 print 1 50 with a 61-word stack; 20000 deep calls stop nd500x with a page fault, QO15), so no code of G calls a stack-overflow routine. File search: the four letters `STCO` stand once in PLANC-500-G00.DOM (byte 239178), in a list of words beside INSE, MOVE, CALL, QUIT; the ND-500 libraries PLANC-LIB, PLANC-LIB-B and PLANC-LIB-F00 hold no name with `STCO`, `STKOFLW` or `STACOH` as plain text. Both compiler files hold the six condition words ROUTINEERR(OR), OVERFLOW, ASSERTFALS(E), RANGEERROR, POINTERERR(OR), STACKERROR, none with STCO. Was: RM 7583: the ALIAS sentence prints the ND-100 name twice; the ND-500 name is lost in the scan.
