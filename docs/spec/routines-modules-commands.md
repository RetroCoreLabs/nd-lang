# Routines, program structure and compiler commands - rule table

Source: the scanned manual "ND-60.117.5 EN PLANC Reference Manual" (cited as `RM <line>`, line
numbers of the Markdown file made from the scan). Where that manual is unclear the later manual
"ND-860117-6-EN PLANC - User Guide and Reference Manual" is used (cited as `UG <line>`). The UG
describes a later compiler (versions I and J, more CPUs), so a UG-only fact is marked as such.

Parts of the RM covered: chapter 7 ROUTINES (RM 7636-8996), chapter 8 PROGRAM STRUCTURE
(RM 9006-9723), Appendix A COMPILER COMMANDS (RM 10457-11227), Appendix G IMPLEMENTATION
RESTRICTIONS (RM 14568-14756). Also read because chapter 7 points at them: RM 2.11, 3.11.3,
3.14, 3.16, 3.17, 4.5, 4.6, 5.5, Appendix B (messages), Appendix D 0.7, Appendix F (BNF).

How to read the tables:

- "Exact syntax" and "Example" are quoted **as the manual prints them**. The scan is damaged in
  known ways: the store operator `=:` is often printed `:=`, `::` or `=`; `:=:` is printed `:=`;
  `#` is printed `£`; round brackets are printed as `[ ]` or `{ }`. These are **not** fixed here.
  A quote that shows such damage is marked **(as printed)** and listed again in section 6.
- "not stated" means the manual text I read does not say. Nothing in this file is a guess; where
  two passages disagree both are given and the item is in section 6.
- Nothing here was checked on the real compiler. Section 6 lists what must be measured.

---

## 1. Routines

### 1.1 Declaration, heading, modifiers

| Id | Rule | Exact syntax | RM | Example from the manual |
|----|------|--------------|----|-------------------------|
| R-001 | A routine is a composite data type. Declaring one builds a data-element that holds all memory the routine uses, except data made at run time. | - | 7638, 7644, 4669 | - |
| R-002 | A routine declaration is a header, a body, and `ENDROUTINE`. | `ROUTINE - rest of routine header` / `routine body` / `ENDROUTINE` | 7674-7680 | see R-003 |
| R-003 | The header gives modifiers, in-value type, out-value type, parameter types, the name, the parameter names (or `?`), and an optional ALIAS. | `ROUTINE [option[ option]...] in-data-type,out-data-type` `[(p-data-types)] : rout-ident [(p-ident-list) / ?]` `[ALIAS 'a-rout-ident']` | 7684-7700 | `ROUTINE VOID,INTEGER (INTEGER,INTEGER) : simple(in1,in2)` (RM 7770) |
| R-004 | Header = the first six listed items (options, in/out types, parameter types, name, parameter names or `?`, ALIAS). Body = local declarations and executable statements. A predeclaration has no body. | - | 7646-7672 | - |
| R-005 | `option` is one of `STANDARD`, `REFERENCE`, `SPECIAL`, `INLINE`. The header form allows more than one. The BNF prints them in the fixed order INLINE, STANDARD, REFERENCE, SPECIAL. Which mixes are legal: not stated. | `ROUTINE [INLINE] [STANDARD] [REFERENCE] [SPECIAL]` (BNF) | 7685, 7694, 14446 | - |
| R-006 | The in-value and the out-value may be of any valid type: simple, composite, predefined or user-defined. `VOID` marks one as absent. | `VOID` | 7734, 7865 | `ROUTINE VOID,VOID (INTEGER,INTEGER,INTEGER WRITE) : &` (RM 7749) |
| R-007 | The type of an in-value, out-value or parameter must not be a routine. A pointer to a routine may be used. Message: `INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER`. | - | 11454-11455 | - |
| R-008 | A routine may have any number of formal parameters. The types go in parentheses before the colon; the names go in parentheses after the routine name. | `(p-data-types) : rout-ident (p-ident-list)` | 7736, 7697-7699 | `ROUTINE INTEGER,VOID (REAL,INTEGER WRITE) : artn(fp1,fp2)` (RM 7969) |
| R-009 | The number of formal parameter names must match the number of declared types. Message: `INVALID PARAMETER LIST`. | - | 11451-11452 | - |
| R-010 | Each parameter type may carry an access mode `READ` or `WRITE`. The default for a formal parameter is `READ`. (For every other declaration the default is READ and WRITE.) | `data-type [READ] [WRITE]` | 7736, 8293, 4426 | `ROUTINE VOID,VOID (INTEGER READ WRITE) : twice (param1)` (RM 8335) |
| R-011 | A routine name follows the normal identifier rules, or it is made **only** of these special characters: `! " $ * + - . / : < = > ? † \ [ ]`. | as printed, RM 7722 | 7720-7724 | `ROUTINE INTEGER,INTEGER : +++` (RM 9285) |
| R-012 | For a special-character name: `$` cannot be the first character; `.` can only be the first character; a space must come before the name when it starts with one of these characters. | - | 7726-7730 | `cpx1 +! cpx2 =: cpx3 % result is 4+6i` (RM 8267) |
| R-013 | Only the first ten characters of a routine name count. This holds for special-character names too. | - | 7708, 7724, 3801, 14715 | - |
| R-014 | Several routines may have the same name (a "family"). The compiler accepts them only if they differ in the type of the in-value or of the parameters. | - | 7732, 9272 | `ROUTINE REAL,REAL : +++` beside `ROUTINE INTEGER,INTEGER : +++` (RM 9285-9289) |
| R-015 | Family members must differ in parameter **type**. The same type with a different access mode is not enough; the compiler gives an error. | - | 14613-14631 | `ROUTINE VOID, VOID(INTEGER   ) : RUT?` / `ROUTINE VOID, VOID(INTEGER WRITE) : RUT?` (RM 14627-14628) |
| R-016 | A call to a family member is matched by an exact match of the in-value type and the parameter types. With no exact match the compiler gives an error, unless the parameters match apart from a type modification (range or precision); then accuracy may be lost. | - | 9272 | `5 +++ =:int  % result is 6` (RM 9304) |
| R-017 | `ALIAS 'text'` gives the routine a second name for the loader. The text may hold characters that are not legal in a PLANC identifier. | `[ALIAS 'a-rout-ident']` | 7687, 7700, 7786-7800 | `ROUTINE INTEGER,INTEGER : +++ ALIAS 'intplus'` (RM 9340) |
| R-018 | Up to the first 29 characters of an ALIAS name are passed to the loaders. | - | 14721 | - |
| R-019 | A list of ALIAS names (`'a' OR 'b'`) is not allowed on a routine declaration. It is allowed only on EXPORT (see M-021). | - | 11077 | - |
| R-020 | Routine declarations may be nested inside another routine to any number of levels. | - | 7804, 14485-14487 | `ROUTINE VOID, INTEGER (INTEGER) : myroutine (intparam)` inside `PROGRAM : myprogram` (RM 9092-9100) |
| R-021 | `INLINE`: no object code is made for the routine itself; its whole body is put in at every call. | `ROUTINE INLINE ...` | 7808 | - |
| R-022 | An INLINE routine cannot be declared or called inside another INLINE routine. Message: `ILLEGAL INLINE INVOCATION`. | - | 7808, 11372-11373 | - |
| R-023 | A statement that holds an INLINE routine call may be ended by a semicolon, but no other statement may follow the semicolon. | - | 14591 | - |
| R-024 | `SPECIAL`: no routine entry or exit sequence at all is made (no register save, no stack set-up). | `ROUTINE SPECIAL ...` | 7810 | - |
| R-025 | A SPECIAL routine that uses stack space gets the warning `LOCAL/TEMPORARY VARIABLES REQUIRE STACK SPACE IN` followed by its name. | - | 11463-11464 | - |
| R-026 | `STANDARD`: the calling sequence and parameter transfer are the ones FORTRAN and COBOL use. In-values are not allowed. | `ROUTINE STANDARD ...` | 7812, 8395 | - |
| R-027 | In a STANDARD routine `MININDEX` and `MAXINDEX` on array parameters, and `ERRRETURN` (as printed), are not available. The compiler does not detect misuse of MININDEX/MAXINDEX/IN on a formal parameter there. | - | 7812, 14599 | - |
| R-028 | `REFERENCE`: every parameter is passed by address, also simple types. The calling sequence is not the STANDARD one. | `ROUTINE REFERENCE ...` | 7814-7826 | - |
| R-029 | An array passed to a REFERENCE or STANDARD routine should have lower bound zero in every dimension, or its elements are reached wrongly. | - | 8297 | - |
| R-030 | A user may define a type from a routine type. It holds the modifiers, the in/out types and the parameter types - that is, part of the header. | `TYPE type-ident = ROUTINE [options] in-type,out-type [(p-data-types)]` | 8447-8463, 14442-14447 | `TYPE rtnfamily = ROUTINE REAL, VOID (INTEGER WRITE)` (RM 8463) |
| R-031 | A routine is then declared with the type name in place of the `ROUTINE ...` part; name, parameter names, body and `ENDROUTINE` follow as usual. | `type-ident : rout-ident [(p-ident-list)]` ... `ENDROUTINE` | 8475-8491, 14466-14470, 7839-7843 | `stackrtn : push (inrec)` (RM 8483) |
| R-032 | A predeclaration has the form of the header with `?` after the routine name and no body. The real declaration must come later in the module. | `routine-type-specifier : rout-ident ?` ; BNF: `<routine type specifier>:<routine name>? [,<routine name>?...]` | 7656, 7699, 7832, 4572-4609, 14478-14480 | `ROUTINE VOID,VOID : rt2?` (RM 4594) |
| R-033 | A predeclaration must come before the statement that uses the name. | - | 4572 | see RM 4592-4609 |
| R-034 | `ILLEGAL PREDECLARATION` is given when the name was already predeclared, or when predeclaration is not allowed in that place. | - | 11392-11393 | - |
| R-035 | A name that was predeclared must not later be the name in a `PROGRAM` statement. The compiler does not detect this. | - | 14637 | - |
| R-036 | An inner (nested) routine that is predeclared is not executed correctly. | - | 14695 | - |
| R-037 | Local names made in a routine are in scope in the whole routine. A local name may not be the same as a name whose scope includes this routine (no re-use of an outer name in a nested routine). | - | 8593-8595 | - |
| R-038 | An INLINE routine may use local names that are the same as names in scope at the place of the call. | - | 8595 | - |

### 1.2 In-value, out-value, exit

| Id | Rule | Exact syntax | RM | Example from the manual |
|----|------|--------------|----|-------------------------|
| R-039 | Inside a routine that has an in-value, `@` names the in-value. It acts as an identifier of the in-value's type. | `@` | 7867, 3093, 14040 | `2.0*@ RETURN` (RM 7936) |
| R-040 | If the in-value is a composite type, `@` comes before the normal way of naming a component. | `@.component` | 7876 | `@.realpart+follow.realpart=:local.realpart` (RM 8231) |
| R-041 | In nested routines `@` is the in-value of the innermost routine around the place where `@` is written. | - | 7900 | - |
| R-042 | The out-value is set by the expression in front of `RETURN`. Its type must match the declared out-value type; this is checked at compile time. | `[expression] RETURN` | 7912, 8407-8413 | `local RETURN` (RM 7782) |
| R-043 | In-values and out-values of composite types are passed by reference (an address, not the whole data-element). | - | 7939 | - |
| R-044 | A routine exits at `RETURN`, `ERRETURN` or `ENDROUTINE`. Any number of RETURN and ERRETURN statements may appear. | - | 8405 | - |
| R-045 | `RETURN`: the expression must be there if the routine has an out-value. | `[expression] RETURN` | 8409-8413, 14419 | `number*factorial(number-1) RETURN` (RM 8505) |
| R-046 | `ERRETURN`: the expression must be INTEGER. Its value is put in the system variable `ERRCODE` (INTEGER). | `expression ERRETURN` | 8415-8421, 8429 | - |
| R-047 | A routine with an out-value must exit by RETURN or ERRETURN, not by running into ENDROUTINE. The compiler checks only that at least one RETURN is present. Message: `ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN`. | - | 8423, 11512-11513 | - |
| R-048 | After ERRETURN, control goes to the `ON ROUTINEERROR` handler that stands before the call in the calling routine. With none there, it goes up one caller at a time; at the top the program ends with a run-time message. | - | 8427, 11565 | - |
| R-049 | When the handler ends at `ENDON`, it is as if the failed call had done a RETURN; its out-value and WRITE parameters hold unpredictable values. The handler may also leave by `GO`, `RETURN` or `ERRETURN`. | - | 8431-8445 | - |
| R-050 | `ON ROUTINEERROR` does not work correctly in a routine declared INLINE. | - | 14635 | - |

### 1.3 Invocation

| Id | Rule | Exact syntax | RM | Example from the manual |
|----|------|--------------|----|-------------------------|
| R-051 | A routine is called by writing its name. The in-value is what stands directly before the name. Actual parameters follow the name, in parentheses, separated by commas. | `[in-value] rout-ident [(actual[,actual]...)]` | 7953 | `invalue artn (p1actual,p2actual)` (RM 7963) |
| R-052 | An actual parameter may be an expression or an identifier. There must be one actual parameter for each formal parameter, of the formal parameter's type; otherwise the compiler gives an error. | - | 7953, 8289 | `(int-9) artn (2.0*plactual,p2actual)+3=:localint` (RM 8053) |
| R-053 | If the actual parameter has the same base type but a different modification (example given: INTEGER4 actual, INTEGER1 formal), it is accepted and precision may be lost at run time. | - | 7983 | - |
| R-054 | If the routine has exactly one formal parameter, the parentheses may be left out in any call. | `rout-ident actual` | 7993 | `INISTACK stack` (RM 8175); `cpx1 *! cpx2 =: cpx3 % result is -5+10i` (RM 8269) |
| R-055 | A call is treated as an operator with priority 11. | - | 7828, 7995, 8197 | `2+invalue artn (p1actual,p2actual)+3=:localint` gives 2+1+3 (RM 8019-8020) |
| R-056 | If the routine has the same name as an operator or a standard routine, the call has that operator's or standard routine's priority instead of 11. | - | 7830, 7995 | - |
| R-057 | The value of an expression can be the in-value by putting the expression in parentheses. | `(expression) rout-ident ...` | 7995 | `(int1+int2*int3) inentry` (RM 8176) |
| R-058 | If the routine has an out-value and the call is inside an expression, the out-value is used for the rest of the expression. | - | 7997 | `5+twice(3)+4=:int % result is 5+6+4=15` (RM 8135) |
| R-059 | With a store operator directly before and directly after a call to a routine that has both in-value and out-value, the value of the first target is the value stored in the last target, not the out-value. | `... i =: rtn =: j` | 7999-8005 | `... i =: rtn =: j` (RM 8002) |
| R-060 | No in-value, no out-value: the call is a statement with nothing but the name and the actual parameters. It must end an expression and nothing may stand before it in the expression. | `rout-ident [(actuals)]` | 8086 | `add(first,second,total) % total = 12.0` (RM 8106) |
| R-061 | No in-value, out-value present: the name plus parameter list acts like an identifier with a value inside an expression. | `rout-ident [(actuals)]` | 8122 | `twice(5)=:int1      % result is 10` (RM 8324) |
| R-062 | In-value present, no out-value ("store-into subroutine"): may be used in an expression but must end it. | `value rout-ident [(actuals)]` | 8146-8148 | `rec1 simplertn (outparam)` (RM 7898) |
| R-063 | In-value and out-value both present ("store-into function"): with one parameter it acts as a binary operator. | `value rout-ident actual` | 8197-8199 | `cpx1 +! cpx2 =: cpx3 % result is 4+6i` (RM 8267) |
| R-064 | It is legal not to store the out-value of a user routine. The compiler gives no warning or error. | - | 14649 | - |
| R-065 | A routine may be called from another routine in the same module or from a routine in another module (through EXPORT/IMPORT). | - | 7640, 9123 | - |

### 1.4 Parameter transfer

| Id | Rule | Exact syntax | RM | Example from the manual |
|----|------|--------------|----|-------------------------|
| R-066 | Parameters of simple types are passed by value: the value is copied into a local temporary before the routine starts, and the routine works on the temporary. | - | 8291-8293 | `2*param1 RETURN` (RM 8312) |
| R-067 | With `WRITE` or `READ WRITE` the temporary is copied back to the actual parameter after a normal exit. It is not copied back after an abnormal exit (ERRETURN). | `type WRITE` / `type READ WRITE` | 8293, 3006 | `2*param1=:param1` (RM 8339) |
| R-068 | With `WRITE` only, the temporary has an undefined value when the routine starts. | `type WRITE` | 8295 | `3*@ =: param1` (RM 8374) |
| R-069 | An actual parameter for a WRITE (the message text also says READ WRITE) formal must be a real data-element, not a bare expression. Message: `INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE`. An expression that ends in a store to a data-element is accepted. | - | 8295, 8353-8357, 11436-11437 | valid: `twice(3=:int)` (RM 8354); invalid: `twice(3+2*5)` (RM 8357) |
| R-070 | Reading a data-element that has WRITE access only gives no compile error; the result is unpredictable. | - | 14647 | - |
| R-071 | Parameters of composite types are passed by reference: the routine works straight on the actual data-element. | - | 8393 | `ROUTINE VOID,VOID (REAL ARRAY READ WRITE) : sort(vector)` (RM 3023) |
| R-072 | ND-100 only: a REAL8 formal with WRITE or READ WRITE and a REAL4 actual is converted, but the value is not stored back correctly. | - | 14671 | - |
| R-073 | STANDARD and REFERENCE parameters pass addresses (as if by ADDR), so a component of a PACKED record or array that is not an addressable unit may cause nearby memory to be overwritten. | - | 14673-14675 | - |

### 1.5 Nested routines, pointers, recursion

| Id | Rule | Exact syntax | RM | Example from the manual |
|----|------|--------------|----|-------------------------|
| R-074 | A pointer may point at a routine. The routine is then called with `IND`. | `routine-type POINTER : ptr` ; `ADDR rout =: ptr` ; `IND ptr` | 7834-7854 | `myroutine POINTER : mypointer` / `ADDR myfirst =: mypointer` / `IND mypointer` (RM 7846-7854) |
| R-075 | `IND` may only call routines declared at the outer level of a module. An inner routine called through IND is not executed correctly. | - | 7834, 8007, 14695 | - |
| R-076 | `IND` cannot take a pointer to a routine that has an in-value. | - | 14593 | - |
| R-077 | `ADDR` of a routine: the routine name must not be in parentheses. If the routine has an out-value, the result is still the routine's address, not the out-value. | `ADDR rout-ident` | 8607, 14595-14597 | `ADDR myfirst =: mypointer` (RM 7852) |
| R-078 | `ADDR` of a name shared by several routines in one module gives the address of the first one declared in the module. | - | 8607 | - |
| R-079 | Direct recursion is allowed only for a routine declared at the outermost level of a module (also of a nested module). A routine nested in another routine must not call itself. | - | 8496, 8531-8562, 14693 | `number*factorial(number-1) RETURN` (RM 8505) |
| R-080 | Indirect recursion is allowed at any nesting level, as long as the chain of calls goes through the routine at the outer level of the module that holds the nested routine. | - | 8496, 8564-8583 | see RM 8567-8583 |
| R-081 | A SPECIAL or INLINE routine cannot call itself. | - | 8519 | - |
| R-082 | When an inner routine is called with another inner routine as an actual parameter, the parameter is passed correctly only if it is the first parameter. | - | 14697 | - |
| R-083 | Inner routines declared STANDARD, REFERENCE or SPECIAL are not executed correctly. | - | 14699 | - |
| R-084 | Inline assembly that names a routine on another scope level (for example a nested routine) is not compiled correctly. | - | 14641 | - |

### 1.6 Standard routines

General rule (R-085): standard routines are called with the normal routine-call syntax, but the
compiler makes code for them in place instead of a call, as it does for an operator. Each has a
priority (RM 8601, table RM 8888-8992). They must not be mixed up with routines declared with
the `STANDARD` modifier (RM 8601).

The "signature" column gives in-value (i-v), out-value (o-v) and parameters as the RM table in
section 7.10 prints them. That table was flattened by the scan (three lines per cell joined
into one); the split into i-v / o-v / parameters below is as printed.

"Call form" is the form line the manual gives. Where the manual gives no form line and only an
example, the cell says "example only" and the shape is read off that example.

| Id | Name, priority | Signature (i-v, o-v, parameters) | Meaning | Call form | RM | Example from the manual |
|----|----------------|----------------------------------|---------|----------------------|----|-------------------------|
| R-086 | ADDR, 14 | i-v void; o-v any address data-element; 1. any data type | Gives the memory address of a data-element of any type. | examples only: `ADDR myfirst`, `ADDR(r1)`; a routine name must not be in parentheses | 8603-8607, 8890, 14595-14597, 14703 | `myrecord POINTER : listhead:=ADDR(r1)` (RM 4630) |
| R-087 | APPEND, 5 | i-v record (text: pointer to the record); o-v void; 1. address implied range | Adds a record at the end of a linked list. | `rec-pntr APPEND list-pntr-range` | 8619-8621, 8891, 5992-6006 | `backptr APPEND listhead:linkptr` (RM 6046) |
| R-088 | BIT, 11 (store form) | i-v Boolean; o-v void; 1. identifier of a simple type; 2. integer literal or constant | Stores a Boolean into one bit of a data-element. | example only: value, store operator, `BIT(ident,bit-no)` | 8623-8634, 8892 | `TRUE:=BIT(int,3)` **(as printed)** (RM 8630) |
| R-089 | BIT, 11 (fetch form) | i-v void; o-v Boolean; 1. identifier of a simple type; 2. integer literal or constant | Reads one bit of a data-element as a Boolean. | example only: `BIT(ident,bit-no)` | 8623-8634, 8893 | `BIT(int,3):=b11` **(as printed)** (RM 8631) |
| R-090 | BIT_POSITION, 11 | i-v void; o-v integer; 1. record component, optional dot notation | Gives the position of the first bit of a record component inside its record. | not given | 8636-8638, 8894 | none in RM |
| R-091 | BIT_SIZE, 11 | i-v void; o-v integer; 1. record component (optional dot notation) or a simple data type | Gives the number of bits used by the type or record component. | not given | 8640-8642, 8895 | none in RM |
| R-092 | BLOCKSIZE, 11 | i-v integer (blocksize); o-v void; 1. integer (file number) | Sets the block size of a file. Detail in RM section 9.6 (not part of this file). | not given in ch. 7 | 8644-8646, 8911 | - |
| R-093 | CLOSE, 11 | i-v void; o-v void; 1. integer (file number) | Closes a file. Detail in RM 9.5. | not given in ch. 7 | 8648-8650, 8912 | - |
| R-094 | CONVERT, 11 | i-v real/integer; o-v real/integer; 1. REAL/INTEGER (target data type) | Converts between integer and real types. The parameter is a **data type**, not a value. | `identifier CONVERT data-type` | 8652-8654, 8913, 6635-6681 | `int CONVERT REAL =:rl` (RM 6677) |
| R-095 | DISPOSE, 11 | i-v int. pointer (address of the data-element); o-v void; no parameter. Declaration printed: `ROUTINE INTEGER POINTER, VOID : XDISPOSE ALIAS '5DISPOSE' % ALIAS '#DISPOSE' on ND-500` | Frees a data-element made by NEW. | `DISPOSE pointer-ident` | 8662-8675, 8914, 5908-5916 | none beyond the form |
| R-096 | FILESIZE, 11 (set form) | i-v integer4 (size in bytes); o-v void; 1. integer (file number). Printed: `ROUTINE INTEGER4,VOID (INTEGER) : FILESIZE [...]` | Sets the size of a file. | `int FILESIZE (file-number)` | 8677-8679, 8915, 10400-10423 | `int FILESIZE (file-number)` (RM 10400) |
| R-097 | FILESIZE, 11 (read form) | i-v void; o-v integer4; 1. integer (file number). Printed: `ROUTINE VOID,INTEGER4 (INTEGER) : FILESIZE [...]` | Reads the size of a file. | `FILESIZE(file-number)=:int` | 8915, 10426-10440 | `FILESIZE(file-number)=:int` (RM 10429) |
| R-098 | FORCE, 11 | i-v data-element; o-v data-element; 1. any data type | Moves a value to another type without converting it. Source and target should be exactly the same size; a size mismatch gives a compile-time message (`ILLEGAL DATA-ELEMENT TO BE CONVERTED`, RM 11363). | `identifier FORCE data-type` | 8681-8683, 8916, 6640-6709 | `int FORCE REAL POINTER ...` (RM 6692) |
| R-099 | IND, 14 | i-v void; o-v any data type; 1. pointer data type | Gives the data-element a pointer points at. Also used to call a routine through a pointer (R-074). | examples only: `IND mypointer`, `IND( complexpointer )` | 8685-8687, 8917 | `constcomplex =: IND( complexpointer )` (RM 5973) |
| R-100 | INISTACK, 14 | i-v void; o-v void; 1. integer array | Makes a new stack; the array is the current stack until the next INISTACK or until the routine that called INISTACK ends. | `INISTACK int-array` | 8689-8691, 8918, 9681-9691 | `INISTACK stackarray` (RM 9703) |
| R-101 | INPUT, 11 (formatted) | i-v void; o-v integer (chs. transferred); 1. integer (device number); 2. bytes (format descriptor); 3. any data-elem. | Formatted input. Detail in RM chapter 9. | not given in ch. 7 | 8693-8695, 8940-8944 | - |
| R-102 | INPUT, 11 (random unformatted) | i-v void; o-v integer (chs. transferred); 1. integer (file number); 2. integer (block number); 3. bytes (input area) | Random unformatted input. | not given in ch. 7 | 8945-8949 | - |
| R-103 | INSERT, 5 (list form) | i-v record (text: pointer to the record); o-v void; 1. address implied range | Adds a record at the head of a linked list. | `rec-pntr INSERT list-pntr-range` | 8697-8699, 8919, 5990-6006 | `frontptr INSERT listhead:linkptr` (RM 6040) |
| R-104 | INSERT, 5 (set form) | i-v data-element; o-v void; 1. set | Adds a member to a set. | not given in ch. 7 | 8701, 8920 | - |
| R-105 | MAXINDEX, 11 | i-v void; o-v integer; 1. array ident.; 2. integer literal (table: "integer liter. ... or constant") | Gives the declared upper bound of one dimension of an array. Dimensions count from 1. | `MAXINDEX(array-identifier, dimension-number)` | 8713-8727, 8950-8953 | `highest(vector(k : MAXINDEX(vector,1))) :=highval` **(as printed)** (RM 3027) |
| R-106 | MININDEX, 11 | i-v void; o-v integer; 1. array ident.; 2. integer literal (table: "or constant") | Gives the declared lower bound of one dimension of an array. | `MININDEX(array-identifier, dimension-number)` | 8729-8743, 8954-8957 | `0 =: arr(minindex(arr,1))` (RM 8796) |
| R-107 | MONITOR_CALL, 11 | i-v void; o-v void; 1. INTEGER (call number) or a BYTES **constant** (call name); 2... the parameters of that monitor call | Does a SINTRAN III monitor call. The number and types of parameters vary, unlike normal routines. | `MONITOR_CALL(param1, param2, ... )` | 8745-8757, 8958-8961 | `MONITOR_CALL(param1, param2, ... )` (RM 8750) |
| R-108 | NEW, 11 | Table: i-v void; o-v pointer data-element; 1. any data type. Declaration printed: `ROUTINE INTEGER, INTEGER POINTER ( INTEGER ARRAY ) & : XNEW (arr) ALIAS 'SNEW' % ALIAS '#MNEW' on the ND-500` (in-value = size in bytes) | Makes an unnamed data-element on the stack or in an INTEGER array and gives a pointer of the parameter's type. | `NEW data-type [IN int-array-ident]` ; arrays: `NEW ar-type {index-set[,index-set] ...} [as above]` **(as printed)**; the type may be in parentheses | 8765-8824, 8962-8964, 5862-5882 | `NEW REAL IN area =: rp` (RM 8774) |
| R-109 | OPEN, 11 | i-v void; o-v integer (chs. transferred); 1. integer (file number); 2. bytes (file access code); 3. bytes (file name); 4. bytes (file type) | Opens a file. Detail in RM 9.4. | not given in ch. 7 | 8826-8828, 8984 | - |
| R-110 | OUTPUT, 11 (formatted) | i-v void; o-v integer (chs. transferred); 1. integer (device number); 2. bytes (format descriptor); 3. specified type | Formatted output. Detail in RM chapter 9. | not given in ch. 7 | 8830-8832, 8985 | - |
| R-111 | OUTPUT, 11 (random unformatted) | i-v void; o-v integer (chs. transferred); 1. integer (file number); 2. integer (block number); 3. bytes ("input area" as printed) | Random unformatted output. | not given in ch. 7 | 8986 | - |
| R-112 | PRED, 11 | i-v void; o-v enum. value; 1. enum. ident. | Gives the enumeration value before the one in the parameter. PRED of the first value is unpredictable. | example only: `PRED(ident)` | 8834-8845, 8987 | `PRED(moral)::moral % stores the value 'better'` **(as printed)** (RM 8843) |
| R-113 | REMOVE, 5 (list form) | i-v record (text: pointer to the record); o-v void; 1. address | Takes a record out of a linked list, from any place in it. | `rec-pntr REMOVE list-pntr-range` | 8847-8849, 8988, 5994-6057 | `anyrecptr REMOVE listhead:linkptr` (RM 6053) |
| R-114 | REMOVE, 5 (set form) | i-v data-element; o-v void; 1. set | Takes a member out of a set. | not given in ch. 7 | 8851, 8989 | - |
| R-115 | SIZE, 11 | i-v void; o-v integer; 1. identifier or data type | Gives the number of bytes of a data-element or of a type. Any type keyword or user type name may be the parameter. | example only: `SIZE ident` | 8853-8855, 8990, 4639-4651 | `SIZE rl1 =: realsize` (RM 4646) |
| R-116 | SUCC, 11 | i-v void; o-v enum. value; 1. enum. ident. | Gives the enumeration value after the one in the parameter. SUCC of the last value is unpredictable. | example only: `SUCC(ident)` | 8863-8873, 8991 | `SUCC(moral)=:moral  % stores the value 'best'` (RM 8872) |
| R-117 | TYPEOF, 11 | i-v void; o-v any data type; 1. list of identifiers (as printed) | Declares names with the same type as an earlier name. Used in the type position of a declaration. | `TYPEOF p-ident : ident-list` ; BNF: `TYPEOF({identifier})` | 8876-8878, 8992, 4515-4534, 14116-14117 | `TYPEOF int2 : id1,id2` (RM 4531) |
| R-118 | MARKSTACK | not stated | Named only as a standard routine that will be removed; users are told not to use it. | not stated | 14705-14707 | - |

Standard names that are not routines but belong with them:

| Id | Name | What it is | RM |
|----|------|-----------|----|
| R-119 | `ERRCODE` | System variable, INTEGER. Holds the value of the last ERRETURN, or a file-system error code after an I/O standard routine fails. | 8429, 9736 |
| R-120 | `FREE_P` | INTEGER ARRAY POINTER to the free memory after the PLANC library. Must be imported: `IMPORT INTEGER ARRAY POINTER : FREE_P`. Used as `NEW ... IN IND{FREE_P}=:ptr` **(as printed)**. | 5918-5941 |
| R-121 | storage inside a NEW array | The first use needs `0 =: arr(minindex(arr,1))`. The array holds a free pointer (1 word), a maximum pointer (1 word) and a 15-word management area; each NEW costs two extra words. A DISPOSEd area is reused only for a request of exactly the same size. | 8779-8799 |
| R-122 | INSERT / APPEND / REMOVE errors | They give no error when the record pointer is NIL, nor (REMOVE) when the list is empty. INSERT or APPEND of a record already in a list overwrites its link field without an error. | 6073 |

---

## 2. Program structure

| Id | Rule | Exact syntax | RM | Example from the manual |
|----|------|--------------|----|-------------------------|
| M-001 | A complete program needs at least one MODULE, and one MODULE must hold a routine of the special type PROGRAM as the main entry point. | - | 9008-9012, 9077 | - |
| M-002 | A MODULE is the smallest part of a program that can be compiled on its own. | - | 9016, 9604 | - |
| M-003 | A module is `MODULE name`, a body, `ENDMODULE`. | `MODULE mod-ident` ... `ENDMODULE` | 9039-9049 | `MODULE mymodule` ... `ENDMODULE` (RM 9055-9064) |
| M-004 | A basic module is made of: its name; EXPORT declarations; IMPORT declarations; declarations and TYPE specifications (these are global to all routines in the module, and include the routine declarations); "executable statements, if any, required for this MODULE". | - | 9020-9030 | - |
| M-005 | Order rule, first wording: EXPORT statements must come before all other declarations, but TYPE specifications and IMPORT statements may come before an EXPORT. | - | 9051 | `TYPE complex = RECORD` ... `ENDRECORD` then `EXPORT +! , *!` (RM 8219-8222) |
| M-006 | Order rule, second wording: "EXPORT statements must be placed immediately following the MODULE statement." (Disagrees with M-005; see section 6.) | - | 9141 | `MODULE exhibit` / `EXPORT bool,vector` (RM 9146-9147) |
| M-007 | BNF: the module header is `MODULE name` followed by header statements: IMPORT, EXPORT, TYPE specification, CONSTANT. Then come the declaration units: data declarations, the main program, routine declarations. | `<module header> ::= MODULE <identifier>[<header statement>]` | 14528-14553 | - |
| M-008 | Only names that are global in the module may be exported. Exporting a name that is not declared in the module gives `IDENTIFIER IN EXPORT, BUT NO DECLARATION`. | - | 9057, 9135, 11339-11340 | `EXPORT myint` / `INTEGER : myint` (RM 9056-9058) |
| M-009 | The main program is a special routine with its own header. It has no in-value, no out-value and no parameters. It ends with `ENDROUTINE` like any routine. | `PROGRAM : routine-name` ... `ENDROUTINE` | 9077-9087, 14520-14526 | `PROGRAM : myprogram` (RM 9092) |
| M-010 | Everything else allowed in a routine is allowed in the main program: declarations, type definitions, nested routines. | - | 9087 | RM 9092-9112 |
| M-011 | The main program's name is the entry point the loader uses to start the program. | - | 9085, 9115 | - |
| M-012 | A PROGRAM routine must hold an INISTACK call. Message: `INISTACK INVOCATION MISSING`. INISTACK must be used at the start of execution to make the current stack. | `INISTACK int-array` | 9681, 11416-11417 | `INISTACK stackarray` (RM 9703) |
| M-013 | The INISTACK array must be an INTEGER ARRAY with one dimension and lower bound zero, and it must be global or imported. Message: `INVALID ARRAY FOR INISTACK INVOCATION`. | - | 9689, 11439-11440 | `INTEGER ARRAY : stackarray (0:1000)` (RM 9698) |
| M-014 | `EXPORT` makes data-elements declared in this module reachable from other modules. Routines are treated like other data-elements here. | `EXPORT [[SYSTEM]] identifier[,identifier]...` **(as printed)** | 9123-9135 | `EXPORT int,rl,bool` (RM 9214) |
| M-015 | The qualifier `(SYSTEM)` on EXPORT makes the name reachable only by an IMPORT that also has `(SYSTEM)`. If EXPORT has it, every matching IMPORT must have it. The loader then treats the name like an ALIAS name. | `EXPORT (SYSTEM) ...` / `IMPORT (SYSTEM) ...` | 9137, 9177, 7802 | none in RM |
| M-016 | It is illegal to export a family of routines whose name is the name of a predefined standard routine or operator. | - | 9139, 9323, 14603 | - |
| M-017 | `IMPORT` names data-elements used in this module that another module exports. Each item is written as the same declaration as in the module that owns it. | `IMPORT [[option]] declaration[,declaration]...` **(as printed)**; option is SYSTEM or COMMON | 9164-9175 | `IMPORT BOOLEAN : bool` (RM 9229) |
| M-018 | When declarations of different types are in one IMPORT statement, each declaration must be in parentheses. | `IMPORT (decl),(decl)...` | 9181-9185 | `IMPORT (INTEGER : i1,i2),(REAL : r1,r2),(BOOLEAN : b1)` (RM 9185) |
| M-019 | An imported routine must be written in parentheses, and without the list of formal parameter names. | `IMPORT ( ROUTINE in,out [(types)] : name [ALIAS 'x'] )` | 9189-9193 | `IMPORT ( ROUTINE VOID,VOID (INTEGER) : doit )` (RM 9193) |
| M-020 | `(COMMON)` on IMPORT: the names may only be used to link to a named FORTRAN COMMON block. | `IMPORT (COMMON) type : name` | 9179, 12885-12905 | `IMPORT (COMMON) comrec:combloc` (RM 12899) |
| M-021 | In `$LIBRARY-MODE`, when an exported name has one or more ALIAS names, an ALIAS must be on the EXPORT statement as well as on each routine declaration. Only there may it be a list. | `EXPORT ... ALIAS 'name' [OR 'name']...` | 11073-11077 | none in RM |
| M-022 | The normal compile-time checks are done on an imported name inside the importing module, using the type in the IMPORT. | - | 9187 | - |
| M-023 | The types of a matching EXPORT/IMPORT pair are compared only when both modules are nested inside another module. For separately compiled modules no such check is done. Message: `CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT`. | - | 9187, 9628, 11301-11302 | - |
| M-024 | A family of routines used only inside its own module needs no ALIAS. | - | 9272 | RM 9277-9311 |
| M-025 | A family of routines called from another module needs an ALIAS on each member, the family must be exported, and each member used must be imported. | `EXPORT name` ; `ROUTINE ... : name ALIAS 'x'` | 9325, 7786, 9195, 9606 | `EXPORT +++` / `ROUTINE REAL,REAL : +++ ALIAS 'realplus'` (RM 9338-9343) |
| M-026 | Import form 1: the declared name plus the ALIAS. Calls use the declared name. | `IMPORT( ROUTINE in,out : name ALIAS 'x' )` | 9351-9369 | `IMPORT( ROUTINE INTEGER,INTEGER : +++ ALIAS 'intplus' )` (RM 9353) |
| M-027 | Import form 2: the ALIAS name written as the identifier, no ALIAS clause. Calls use the ALIAS name. | `IMPORT( ROUTINE in,out : aliasname )` | 9386, 9427-9453 | `IMPORT( ROUTINE INTEGER,INTEGER : intplus )` then `5 intplus =:int  % result is 6` (RM 9431, 9449) |
| M-028 | Import form 3: a new family name plus the ALIAS. Calls use the new name. | `IMPORT( ROUTINE in,out : newname ALIAS 'x' )` | 9473, 9501-9520 | `IMPORT( ROUTINE REAL,REAL : plus1 ALIAS 'realplus' )` (RM 9505) |
| M-029 | Import form 4: a new name for each member plus the ALIAS. | same as M-028 with different names | 9537, 9565-9584 | `IMPORT( ROUTINE INTEGER,INTEGER : int1 ALIAS 'intplus' )` (RM 9568) |
| M-030 | Whichever name the IMPORT uses (declared name or ALIAS name) must be used for all calls in that module. | - | 7786 | - |
| M-031 | A data declaration may also carry an ALIAS, in the declaring module and in the IMPORT. Seen only in a listing example; no rule text. | `integer: two, three, four alias 'quatro'` | 10911, 10918 | `import integer: two, three, four alias 'quatro'` (RM 10918) |
| M-032 | TYPE specifications and CONSTANT statements may stand before all modules in a file. Names made that way are known in every module of the compilation, separate or nested, without IMPORT. They are "treated like compiler commands". | - | 9608, 9723 | - |
| M-033 | Modules may be nested "to any practical number of levels". The limit is the compiler's space; message `TOO MANY LEVELS OF MODULE NESTING`. (UG 9217 gives 16 for the later compiler.) | - | 9610, 11527-11528 | RM 9633-9644 |
| M-034 | An inner module reaches data-elements of an outer module only by the normal EXPORT/IMPORT pair, exactly as if it were compiled on its own. | - | 9610, 9717 | - |
| M-035 | A TYPE or CONSTANT name of an outer module is brought into a nested module by `IMPORT name` - the name only, and with **no** EXPORT in the outer module. | `IMPORT type-or-constant-ident` | 9206, 9614-9616, 9719 | `IMPORT goods` (RM 9637) |
| M-036 | Over several nesting levels, that IMPORT must be repeated at every level between the one that defines the name and the one that uses it. | - | 9614-9616 | RM 9633-9644 |
| M-037 | A name that an outer module got by IMPORT must be imported again, with an identical IMPORT statement, in each nested module that uses it. | - | 9721 | - |
| M-038 | When modules are nested, routines and executable code may only be in the innermost module. Two separate nests inside one outer module may each have routines in their own innermost module. The BNF agrees: a compound module's body is modules only. | `<compound module body> ::= <module>...` | 9647, 14555-14560 | - |
| M-039 | Names made at the outer level of a module by a declaration, a TYPE specification or an IMPORT are known in the whole module. | - | 9715 | - |
| M-040 | Names global in a module are global to all levels of routines in it. | - | 9028 | - |
| M-041 | A module that is not ended correctly by `ENDMODULE` gives `ILLEGAL MODULE TERMINATION`. | - | 11375-11376 | - |
| M-042 | Other import/export messages, given without explanation: `EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE`, `ILLEGAL TO EXPORT THIS IDENTIFIER`, `ILLEGAL TO IMPORT THIS IDENTIFIER`. | - | 11319, 11401-11405 | - |
| M-043 | Modules joined by ALIAS names can be compiled together in one file or apart. The manual says modules that use ALIAS names "cannot be both nested within one module as the loader must complete the links for ALIAS names". | - | 9384, 9460, 9526, 9590 | - |
| M-044 | Exported and imported names: on the ND-100 (BRF) only the first seven characters count. In NRF (ND-500, MC68000) there is no practical limit, but the compiler still uses only ten. | - | 14719 | - |
| M-045 | Static data: globals of a basic module; routine locals with READ-only access; data made by NEW inside a global data-element. Dynamic data (on the stack): routine locals that are not READ-only; data made by NEW in a local data-element or on the stack. | - | 9653-9667 | - |
| M-046 | A static data-element may have an initial value in its declaration, as long as it is not inside a nested routine. Inside a nested routine an initial value is allowed if the data-element is READ only. | `type : ident:=value` | 9679 | `REAL READ : first:=5.3,second:=6.7` (RM 8103) |
| M-047 | When a routine returns, all stack space it took is given back. | - | 9691 | - |
| M-048 | In `$LIBRARY-MODE ON` each outer-level module gets a library mark; the loader loads such a module only when there is an unresolved reference to a name it exports. | - | 11071 | - |
| M-049 | In `$MODULE-LIBRARY-MODE ON` every routine at the first level of a module becomes its own library module and is exported in library mode. | - | 11093 | - |
| M-050 | Compiler commands in the source may only stand between statements, not inside a statement and not between continuation lines of one statement. | - | 10569 | - |
| M-051 | `$SEPARATE-DATA` and `$DEBUG-MODE` must be used outside the outermost module level. Message for a command in the wrong place: `COMMAND NOT PERMITTED WITHIN A MODULE`. | - | 14639, 11298-11299 | - |

### 2.1 What "MISPLACED STATEMENT" covers

All the manual says is: "MISPLACED STATEMENT - It is not legal to have this statement at this
point in the program." (RM 11472-11473). It does **not** say which statements or which points.

The placements below are the ones this part of the manual forbids or rules out. The manual
does not tie the message to any of them; which message the real compiler gives for each one
must be measured (section 6, D-27).

| Placement the manual rules out | RM |
|--------------------------------|----|
| EXPORT after other declarations of the module | 9051, 9141 |
| A statement other than TYPE / CONSTANT (and compiler commands) before the first MODULE | 9608, 9723, 14528-14560 |
| A routine or executable code in a module that also holds nested modules | 9647, 14558 |
| Executable statements at module level outside any routine (the BNF has none; RM 9030 names them) | 9030, 14549-14553 |
| A declaration after the first executable statement of a routine body (BNF: declarations first, then the action sequence) | 14483 |
| IMPORT or EXPORT inside a routine (BNF: header statements only) | 14531-14543 |
| A second `PROGRAM`, or `PROGRAM` nested in a routine | 9012, 9077 (number allowed is unclear) |
| `ENDROUTINE` / `ENDMODULE` with nothing open (a separate message exists for modules: `ILLEGAL MODULE TERMINATION`) | 11375 |
| A compiler command inside a statement | 10569 |
| `$ENDMACRO` in the wrong place has its own message, `MISPLACED $ENDMACRO COMMAND` | 11469 |

---

## 3. Compiler commands

### 3.1 General rules

| Id | Rule | RM |
|----|------|----|
| C-001 | The compiler is started from SINTRAN with `@PLANC-100` or `@PLANC-MC68` (on the ND-100), `@PLANC-500` (on the ND-500), or `@ND-500 PLANC-500`. It prints its version and then prompts with `*` (command mode). | 10537-10553 |
| C-002 | Command names may be cut short to the fewest letters that are still unique. More letters may be given. A cut that is not unique gives `AMBIGUOUS COMMAND`. UG adds: each part between dashes may be cut on its own (`MOD-LIB`, `MOD--MODE`, `MO`). | 10555, 11289; UG 5264 |
| C-003 | At the terminal, parameters go on the same line, separated from the name by one or more blanks and at most one comma. Missing parameters are prompted for. | 10555 |
| C-004 | In a source file a command has `$` before its name, all its parameters on the same line, and may have blanks before the `$`. It may only stand between statements. | 10557-10569 |
| C-005 | A unit number given in place of a file name must be octal with no trailing `B`. | 10593 |
| C-006 | Unknown command or bad parameter: `INVALID COMMAND`, `INVALID PARAMETER`. | 11442-11449 |
| C-007 | A statement that holds a `$INCLUDE` command or a macro call may be ended by a semicolon, but nothing may follow the semicolon. | 14591 |

### 3.2 Table of commands

"Where" is what the RM table at RM 10486-10533 prints, checked against the text. That table is
damaged by the scan: its mark columns do not line up, and its second half has "Command" and
"Source" joined into one column. Where the text settles it, the text is used; where only the
damaged table speaks, the cell says "table unclear". The manual writes every command with a
`$` in running text, also the ones that are typed at the `*` prompt.

"Abbrev" lists only short forms that the manual itself shows.

| Command | Abbrev shown | Parameters | Where | What it does | Default | RM |
|---------|--------------|------------|-------|--------------|---------|----|
| `COMPILE` | `COM` (RM 10906) | `source list object` | terminal (table: Command yes, Source no) | Compiles `source`. `list` = listing file, 0 or left out = no listing. `object` = relocatable output, 0 = none but full check. The source-file parameter must be separated from the command by at least one space (App. G 10). | source type SYMB then PLNC; list type SYMB; object type BRF (ND-100), NRF (ND-500, MC68000) | 10579-10607, 10490, 14633 |
| `HELP` | - | none | both (table) | Lists all commands with their parameters. | - | 10609-10617, 10489 |
| `EXIT` | - | none | both (table) | Closes all files and returns to SINTRAN. With `$PROG-FILE`, the program is finished (library loaded) at EXIT. | - | 10619-10625, 10657, 10488 |
| `EOF` | - | none | source (text); also ends terminal input for `COMPILE TERMINAL` | Ends reading of the current file. Reading goes on at the next outer INCLUDE level. The end of the source text is end-of-file or `$EOF`. | - | 10627-10633, 10589, 10607, 10523 |
| `PROG-FILE` | - | `file-name` | ND-100 only (text). Table marks unclear. | Names a file that receives an executable program directly from later COMPILE commands. May be given at most once per compiler run. | file type PROG | 10641-10659, 10493 |
| `LOAD` | - | `file-name[,file-name]...` | ND-100 only (text); both (table) | Loads object files or libraries into the program started with PROG-FILE. | file type BRF | 10661-10671, 10492 |
| `DEFINE` | - | `entry-name,value,mode` | ND-100 only (text); terminal (table) | Defines an entry point in the loader table. `*` as name = use the current address as next load address; `?` = print undefined entries; blank = print defined entries. `value` is an octal load address. `mode` is `P` (program) or `D` (data). | - | 10685-10693, 10491 |
| `INCLUDE` | - | `filename` (file name or unit number; cannot be left out) | source | Switches reading to the named file until a `$EOF`; then the file is closed and reading goes on after the `$INCLUDE`. Included files may include others; at most 16 unfinished includes at one time. | file type SYMB | 10695-10711, 10522, 11539 |
| `CONSTANT` | - | `name=value[,name=value]...` (the normal CONSTANT statement) | both (table) | Sets a compile-time constant from outside the source text, before the outermost module, so that `$IF` can test it. | - | 10719-10729, 10526 |
| `KILL` | - | `name[,name]...` | both (table) | Removes constants set with `$CONSTANT`, so they can be set again. | - | 10721-10729, 10525 |
| `IF` ... `$THEN` (table name: IF-THEN) | - | `expression $THEN` | source ("within the source program") | Starts a conditional group. The expression must give TRUE or FALSE. It may hold literals and constant names with any PLANC operator. | - | 10731-10763, 10527 |
| `ELSIF` ... `$THEN` | - | `expression $THEN` | source | Next test of the group. Zero or more allowed. | - | 10738, 10759, 10528 |
| `ELSE` | - | none | source | Taken when all tests are FALSE. May be left out. | - | 10740, 10759, 10529 |
| `ENDIF` | - | none | source | Ends the group. | - | 10742, 10530 |
| `MACRO` | - | `macname [(parameter[,parameter]...)]` | source (table: second half, unclear) | Starts a macro definition. | - | 10790-10822, 10531 |
| `ENDMACRO` | - | none | source | Ends a macro definition. A stray one gives `MISPLACED $ENDMACRO COMMAND`. | - | 10799, 11469, 10532 |
| `CROSS-REFERENCE` | - | `filename` (work file on mass storage) | both (table) | Lists all identifiers with the line numbers where they are used, after the source listing. On a compiler running on an ND-100 only eight characters count in this listing. Must not be used with LINKAGE-REFERENCE in one compile. | file type XREF | 10852-10864, 10944-10956, 14717 |
| `CALL-HIERARCHY` | - | `ON` / `OFF` | both (table) | Lists the routine call hierarchy after the source listing and before the cross-reference. | OFF | 10866-10878 |
| `LINKAGE-REFERENCE` | `link-ref` / `lin-ref` (RM 10906-10907) | `file-name` (work file) | both (table); the example gives it as line 1 of the source | Makes a sorted list of all exported/imported items of the outermost module level. A module that exports the item is marked `*`. Given before COMPILE commands it makes the compiler return to command mode after each compile. | - | 10890-10956 |
| `LIST` | - | `ON` / `OFF` | both (table) | ON: source lines go to the list file. OFF: they do not. | ON | 10958-10968 |
| `EJECT` | - | none | both (table) | Puts a form feed in the list file. | - | 10970-10974 |
| `LINE-BIAS` | - | `line-number` | both (table) | Changes the line numbers printed in the listing: "the number to continue line numbers from". UG: affects the number of the next line in the list file or in the debug information. | - | 10976-10982; UG 8885-8893 |
| `SEPARATE-DATA` | - | `ON` / `OFF` | ND-100 run-time option; must be outside the outermost module (App. G 13) | Code and data are made for separate memory areas (two-bank program). | OFF | 10984-10996, 14639 |
| `ND100-EXTENDED` | - | `ON` / `OFF` | ND-100 run-time option | Lets the compiler use the extra instructions of the ND-100/CE (as printed; UG: ND-100/CXE). UG: same as `$CPU-EXTENSION 2`. | OFF | 10998-11015; UG 9268-9273 |
| `OPTION` | - | `option-name ON` / `option-name OFF` | both (table) | Switches one option on or off. See 3.3. | per option | 11017-11037, 11202-11227 |
| `REAL-PRECISION` | `$REAL 7`, `$REAL 10` (RM 11049) | `number` (significant digits) | both (table) | Changes the number of significant digits of REAL. 7 forces 32-bit floating point code, 10 forces 48-bit. | not stated | 11039-11049 |
| `LIBRARY-MODE` | - | `ON` / `OFF` | both (table) | ON puts a BRF or NRF library mark before each outer-level module. OFF: no marks, the loader loads the module in any case. | OFF | 11051-11081 |
| `MODULE-LIBRARY-MODE` | UG: `MOD-LIB`, `MOD--MODE`, `MO` | `ON` / `OFF` | both (table) | ON: every first-level routine in a module becomes its own library module, exported in library mode. Message `ILLEGAL COMMAND IN MODULE-LIBRARY-MODE` exists with no explanation. | not stated in RM | 11083-11093, 11354; UG 5264 |
| `DEBUG-MODE` | - | `ON` / `OFF` | both (table); must be outside the outermost module (App. G 13) | Makes the compiler put out information for the Symbolic Debugger. Message `ILLEGAL COMMAND IN DEBUG-MODE` exists with no explanation. | OFF | 11095-11119, 14639, 11351 |
| `*` (written `$*`) | - | the rest of the line: assembly instructions, several separated by `;` | source | Inline assembly for the target machine. See 3.5. | - | 11121-11154, 10533 |
| `DATE` | - | none | source, inside a declaration | Gives the compile date as a string `month dd, 19yy`. A blank must come before the `$`. | - | 11166-11178, 10521 |
| `TARGET-MACHINE` | `$Ta-Ma` (RM 11192) | none (the syntax line prints `$TARGET-MACHINE CPU-type`; `CPU-type` is the value given back) | source, inside an expression | Gives an integer for the CPU the compiler makes code for: 100, 500 or 68000. A blank or a special character must come before it and a space must follow it. | - | 11180-11194, 10524 |
| `MESSAGE-TO-TERMINAL` | - | RM: not stated. UG: `message` (the rest of the line, printed as it is) | RM table marks unclear. UG uses it in source. | RM: no description at all, only a row in the table. UG: prints the message on the terminal while compiling. | - | 10507; UG 9097-9103, 5353 |

Commands that are **not in the RM** and come only from the UG (later compiler versions). Listed
so the parser can name them; their rules are not in the RM.

| Command | Parameters (UG) | What the UG says | UG |
|---------|-----------------|------------------|----|
| `CPU-EXTENSION` | `number` | Chooses which CPU of a family to make code for (68000 / 68020; 80186 / 80286 / 80386). With no parameter it lists the CPUs the compiler knows. The heading says "get CPU version". Value 2 on the ND-100 equals `$ND100-EXTENDED`. | 7709-7722, 9273 |
| `EXPAND-MACROS` | `ON` / `OFF` / `++` / `--` | Expands macros on the listing only. | 8067-8076 |
| `GENERATE-IMPORTS` | `file_name` | Writes a file of IMPORT statements that match what the compiled file exports. | 8279-8284 |
| `GET-VALUE` | `command_name` | Gives TRUE if that command is on, else FALSE. Example also uses it to get a CPU number. | 8286-8292 |
| `HINTS` | `ON` / `OFF` / `++` / `--` | Reports unused variables, and gives hints instead of warnings. | 8318-8323 |
| `INCLUDE-PLANC` | `bytes_expression` | Like INCLUDE, but the file name is a BYTES constant expression. | 8552-8584 |
| `LINK-TO` | `link_file_name` | Multi-segment load, ND-100 only. | 8897-8905 |
| `LONG-NAMES` | `ON` / `OFF` / `++` / `--` | Switches between 10 and 16 significant name characters (versions I and J). | 8950-8964 |
| `MESSAGE-PLANC` | `constant_string_expression` | Prints a string built from constants during the compile. | 9088-9095 |
| `OBLIST` | `ON` / `OFF` / `++` / `--` (also an OPTION) | Shows the code and data the compiler puts out, disassembled. | 9342-9353, 9481 |
| `OVERLAY` | `number, routine_names` | Overlay code on the ND-100. | 9571-9580 |
| `PRESENT` | `name` | Gives TRUE if the name is in the compiler's symbol table. Used in `$IF`. | 9756-9761, 5352 |
| `QUERY` | not stated | Named once as another way to get listing data. | 7422 |
| `SELECT` | `routine_list` or `*ALL*` | Recompile only chosen routines (ND-500). | 10265-10314 |
| `SPLIT-CODE` | `maximum_code_size` | 80286 only. | 10413-10422 |
| `THEN` | - | Part of `$IF`. | 10487 |
| `VERSION-INFORMATION` | none | Version J and later. | 10657-10661 |
| `XREF` | `auxiliary_file` | Same as CROSS-REFERENCE. | 10767-10778 |

UG flag values: where the RM takes `ON` or `OFF`, the UG also lists `++` and `--`
(UG 7418, 8930, and others). What `++` and `--` do is not stated in the passages read.

### 3.3 `$OPTION` and its options

Form: `$OPTION option-name ON` and `$OPTION option-name OFF` (RM 11207-11213).

| Option | What it does | Default | CPU | RM |
|--------|--------------|---------|-----|----|
| `HELP` | Listed as an option with no description in the RM. UG: lists the options and their values. | - | not stated | 11218; UG 8311-8316 |
| `SQUEEZE` | The compiler tries to make the code as small (and, RM 11017, as fast) as it can. `SQUEEZE OPTION GENERATES INCORRECT CODE FOR THIS ROUTINE` (ND-100 only) asks for it to be switched off for that routine. | OFF | section title says ND-100 | 11017-11025, 11220-11221, 11518-11519 |
| `ARRAY-INDEX-CHECK` | Every array element access is checked, at compile time or at run time. May be switched on and off at several places in a program. With it on, a subarray with bounds outside the original array gives no warning and wrong checks afterwards (App. G 22). | OFF | section title says ND-100 | 11027-11037, 11223-11224, 14677 |
| `BOOLEAN2-ENUMERATION2` | Makes the ND-500 and MC68000 compilers use two bytes for BOOLEAN and ENUMERATION variables, the same size as on the ND-100. | not stated | ND-500, MC68000 | 11226-11227 |

### 3.4 Conditional compilation and macros

| Id | Rule | RM |
|----|------|----|
| C-010 | Form: `$IF expression $THEN` / lines / `$ELSIF expression $THEN` / lines / `$ELSE` / lines / `$ENDIF`. The lines may be PLANC statements or compiler commands. | 10735-10743 |
| C-011 | Only the lines after the first test that is TRUE (or after `$ELSE` when all are FALSE), up to the next command of the group, are compiled. The other lines are listed without line numbers and otherwise ignored. | 10761 |
| C-012 | `$IF` groups may be nested to 11 levels. A wrong group gives `ILLEGAL CONSTRUCTION OF $IF-$ENDIF COMMAND`; a bad test gives `INVALID CONDITIONAL EXPRESSION`; a test that is not constant gives `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME`. | 10763, 11357, 11445, 11543 |
| C-013 | Every group that starts inside included text must end before that include ends. | 10765 |
| C-014 | The test may use names from a normal `CONSTANT` statement, not only from `$CONSTANT`. | 10770-10779 |
| C-015 | When `$ENDIF` is used as a parameter in a macro call, at least one space must follow it. | 14669 |
| C-016 | Macro definition: `$MACRO macname [(parameter[,parameter]...)]`, the body, `$ENDMACRO`. Printed as `$MACRO macname [[parameter[,parameter]... ]]` **(as printed)**. | 10794-10808 |
| C-017 | The macro name and the formal parameter names follow the rules for PLANC identifiers. A parameter name that clashes with an earlier declaration gives `ILLEGAL FORMAL PARAMETER IN MACRO`. | 10810-10812, 11369-11370 |
| C-018 | In the body, a formal parameter is used by writing its name between double quotes: `"param1"`. The double quote may not be used for anything else in the body. A wrong use gives `ILLEGAL PARAMETER REFERENCE IN MACRO BODY`. | 10812, 11389-11390 |
| C-019 | The body is text. It is put out unchanged except for the parameters. It may hold compiler commands (for example `$IF...$ENDIF`); these are carried out when the macro is expanded, before the result is compiled. | 10814 |
| C-020 | A macro definition may not hold another `$MACRO`. Message: `ILLEGAL NESTED MACRO DEFINITION`. | 10814, 11386 |
| C-021 | A macro is called by writing its name in the source, with the actual parameters in parentheses. The wrong number of parameters gives `INVALID PARAMETER LIST`. | 10836-10848, 11451-11452 |
| C-022 | An actual parameter is any text without `,` `)` or `"`. If a comma or a right parenthesis is needed, the whole actual parameter must be put between double quotes. | 10834 |
| C-023 | A macro body may call macros, and a macro may call itself. Too deep nesting gives `TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS`; no room gives `INSUFFICIENT BUFFER SPACE FOR COMPILER`. No depth number is stated. | 10850, 11425, 11539 |
| C-024 | Example: definition `$MACRO exmac (param1,param2)` / `"param1""param2"` / `$ENDMACRO`; calls `exmac(INTEGER,2) : i,j` and `exmac(REAL,4) : r,s` give `INTEGER2 : i,j` and `REAL4 : r,s`. | 10818-10848 |

### 3.5 Inline assembly `$*`

| Id | Rule | RM |
|----|------|----|
| C-030 | An assembly line starts with `$` followed by `*`. Several instructions on one line are separated by `;`. | 11125 |
| C-031 | The inline assemblers are "90 - 95 percent" like MAC (ND-100), the ND-500 assembler and the MC68000 assembler. Differences: a number may be given in place of an instruction mnemonic; the compiler fills in the addressing mode for names declared in the PLANC program. | 11127-11130 |
| C-032 | PLANC variables and labels may be operands. They must be written without base registers or indirection; the compiler adds those. | 11142 |
| C-033 | Record components cannot be reached with dot notation in assembly. | 11132 |
| C-034 | A PLANC name may clash with an assembler mnemonic (example: `I` for indirection on the ND-100). | 11144 |
| C-035 | Examples as printed: `$* LDA 0,X; SAD SHR 20; SAT 4; RDIV ST` (ND-100); `$* W1 DIV4 B.24B:5,4,W2` (ND-500); `$* MOVE 22B(A6),D0; EXT.L D0; DIVS #4B,D0` (MC68000). | 11152-11154 |
| C-036 | Some newer MAC mnemonics are missing from the ND-100 inline assembler; they can be given as CONSTANTs (list in section 4, item 29). | 11146, 14737-14756 |

---

## 4. Restrictions (Appendix G)

Appendix G numbers items 1 to 29 (RM 14589-14756). "CPU" is the machine the manual names for
the item; "all" means the manual names none.

| No. | Restriction | CPU | RM |
|-----|-------------|-----|----|
| 1 | A statement that holds a MACRO call, an INLINE routine call or a `$INCLUDE` command may be ended by a semicolon; no other statement may follow the semicolon. | all | 14591 |
| 2 | IND cannot have as parameter a pointer to a routine that has an in-value. | all | 14593 |
| 3 | If ADDR has a routine as parameter, the parameter must not be in parentheses. | all | 14595 |
| 4 | ADDR of a routine with an out-value gives the address of the routine, not its out-value. | all | 14597 |
| 5 | In a routine declared STANDARD, MININDEX, MAXINDEX and IN cannot take one of the routine's formal parameters. The compiler does not detect this. | all | 14599 |
| 6 | ON OVERFLOW does not detect overflow of unsigned integers. | all | 14601 |
| 7 | It is illegal to export a family of routines named like a predefined standard routine or operator. | all | 14603 |
| 8 | `TYPE A=RECORD ... ENDRECORD` followed by `TYPE B=A` is illegal, but the compiler gives no error. | all | 14605-14611 |
| 9 | Members of a routine family must have parameters of different types; the same type with a different access mode gives a compile error. | all | 14613-14631 |
| 10 | The source-file parameter of `$COMPILE` must be separated from the command by at least one space. | all | 14633 |
| 11 | ON ROUTINEERROR does not work correctly in INLINE routines. | all | 14635 |
| 12 | A predeclared routine name must not later be the name in a PROGRAM statement. Not detected. | all | 14637 |
| 13 | `$SEPARATE-DATA` and `$DEBUG-MODE` must be used outside the outermost module level. | all | 14639 |
| 14 | Assembly code that names a routine on another scope level (such as a nested routine) is compiled wrongly. | all | 14641 |
| 15 | The debugger cannot show a routine's out-value at a break inside the routine. Code on the same line after ELSE, INCASE, EXITFOR or EXITWHILE: a break stops only at the code before the keyword. | all | 14643-14645 |
| 16 | Reading a data-element with WRITE access only gives no compile error; results are unpredictable. | all | 14647 |
| 17 | Not storing the out-value of a user routine is legal and gives no message. | all | 14649 |
| 18 | A POINTER to a type that is not yet defined gets space as for a pointer to a simple type (usually one word). | all | 14661-14667 |
| 19 | `$ENDIF` used as a macro call parameter must be followed by at least one space. | all | 14669 |
| 20 | A REAL8 formal with WRITE or READ WRITE and a REAL4 actual: converted, but the value is not stored back correctly. | ND-100 | 14671 |
| 21 | ADDR of a component of a RECORD PACKED or ARRAY PACKED that is not an addressable unit may overwrite nearby memory when written through. The same holds for STANDARD and REFERENCE parameters. | all | 14673-14675 |
| 22 | With ARRAY-INDEX-CHECK on, a subarray with bounds outside the original array gives no warning and wrong checks afterwards. | all | 14677 |
| 23 i | Inner routines (not at the outermost level) may not call themselves. | all | 14693 |
| 23 ii | An inner routine that is predeclared, or called through IND, is not executed correctly. | all | 14695 |
| 23 iii | An inner routine passed as actual parameter to an inner routine is passed correctly only as the first parameter. | all | 14697 |
| 23 iv | Inner routines declared STANDARD, REFERENCE or SPECIAL are not executed correctly. | all | 14699 |
| 24 | `ADDR(ADDR(an ARRAY data-element))` does not work. Use two statements and an ARRAY POINTER. | all | 14701-14703 |
| 25 | The standard routine MARKSTACK will be removed; do not use it. | all | 14705-14707 |
| 26 | The keyword PACK will be removed; do not use it. | all | 14709-14711 |
| 27 A | An identifier may have any length; only the first ten characters count. | all | 14715 |
| 27 B | In `$CROSS-REFERENCE` output only eight characters count. | compiler running on an ND-100 | 14717 |
| 27 C | Exported and imported names in BRF: only the first seven characters count. In NRF no practical limit, but still ten inside the compiler. | BRF: ND-100; NRF: ND-500, MC68000 | 14719 |
| 27 D | Up to the first 29 characters of an ALIAS name are passed to the loaders. This matters for NRF only. | ND-500, MC68000 | 14721 |
| 28 | READ or WRITE on a RECORD TYPE has no effect, though such a type can be written. | all | 14735 |
| 29 | The ND-100 inline assembler and disassembler lack these mnemonics; the manual gives them as constants (values as printed, see D-44): `ADDD=140120B, SUBD=140121B, COMD=140122B, TSET=140123B`, `UPACK=140125B, SHDE=140126B, RUDS=140127B, BFILL=OB`, `MOVBF=OB, SEFTF=140300B, CLEPT=140301B, CLEPU=140304B`, `LDATX=143300B, LDXTX=143301B, LDDTX=143302B, LBDTX=143303B`, `STZTX=143305B, SDTDX=143306B, LWXS=143500B, OPCOM=150400B`, `REX=150407B, IOTX=150415B, EXAV=150416B, DEPO=150417B`, `CLNREENT=140302B, CHREENTPAGE5=140303B, 1PACK=140124B`, `LEAVE=140136B, ELEAV=140137B, LDENT=143600B, MOVB=OB`, `PAN=OB, PANC=OB, LMP=000002B, CSR=000010B`, `ACTL=OB, UCLI=000012B, PGC=000014B, MOVEM=143100B`, `STATX=143304B, SEX=150406B, LCLI=000011B`. With them one can write `$* LEAVE; TRR LMP`. | ND-100 | 14737-14756 |

Limits stated outside Appendix G that belong here:

| Limit | Value | CPU | RM |
|-------|-------|-----|----|
| Unfinished `$INCLUDE` levels | 16 | all | 10705 |
| `$IF` nesting | 11 levels | all | 10763 |
| `$PROG-FILE` commands per compiler run | 1 | ND-100 | 10659 |
| Module nesting | "any practical number"; limited by compiler space (UG: 16) | all | 9610, 11527; UG 9217 |
| Routine nesting | "any number of levels" | all | 7804 |
| Macro / INLINE expansion nesting | limited by compiler storage; no number | all | 11539-11541 |
| `MAX. NO. OF ARRAY ELEMENTS EXCEEDED`, `NEGATIVE BOUND ILLEGAL`, `NO MORE SPACE FOR LOCAL DATA-ELEMENTS` | messages exist; no number | ND-100 | 11466, 11494-11498 |

---

## 5. Grammar

EBNF made from the header forms in the text (RM 7684-7688, 9041, 9080, 9130, 9168) and the BNF
in Appendix F (RM 14441-14560). Where the two differ the text form is used and the difference is
listed in section 6. `[ x ]` = optional, `{ x }` = zero or more, `|` = or, quoted = literal.

```ebnf
(* ---- compilation ---- *)
compilation      = { global-header } module { { global-header } module } ;
global-header    = type-spec | constant-stmt ;               (* RM 9608, 9723 *)

(* ---- modules ---- *)
module           = basic-module | compound-module ;          (* RM 14560 *)
basic-module     = "MODULE" identifier { header-stmt }
                   { declaration-unit }
                   "ENDMODULE" ;                             (* RM 14528-14553 *)
compound-module  = "MODULE" identifier { header-stmt }
                   module { module }
                   "ENDMODULE" ;                             (* RM 14555-14558 *)
header-stmt      = import-stmt | export-stmt | type-spec | constant-stmt ;
declaration-unit = data-declaration | main-program | routine-declaration ;

export-stmt      = "EXPORT" [ "(" "SYSTEM" ")" ] export-item { "," export-item } ;
export-item      = routine-name [ "ALIAS" string { "OR" string } ] ;
                                                            (* RM 9130, 11075 *)
import-stmt      = "IMPORT" [ "(" ( "SYSTEM" | "COMMON" ) ")" ]
                   import-unit { "," import-unit } ;         (* RM 9168 *)
import-unit      = identifier                                (* a TYPE or CONSTANT name, RM 9719 *)
                 | data-declaration                          (* one type only, RM 9229 *)
                 | "(" data-declaration ")"                  (* RM 9181 *)
                 | "(" routine-import ")" ;                  (* RM 9189 *)
routine-import   = routine-type ":" routine-name [ "ALIAS" string ] ;

(* ---- routines ---- *)
routine-declaration = routine-heading routine-body "ENDROUTINE"
                    | routine-predeclaration ;               (* RM 14461-14463 *)
routine-heading  = routine-type-specifier ":" routine-name
                   [ "(" identifier { "," identifier } ")" ]
                   [ "ALIAS" string ] ;                      (* RM 7684-7688 *)
routine-predeclaration
                 = routine-type-specifier ":" routine-name "?"
                   { "," routine-name "?" } ;                (* RM 14478-14480 *)
routine-type-specifier
                 = type-identifier | routine-type ;          (* RM 14470 *)
routine-type     = "ROUTINE" { modifier } in-type "," out-type
                   [ "(" parameter-type { "," parameter-type } ")" ] ;
modifier         = "INLINE" | "STANDARD" | "REFERENCE" | "SPECIAL" ;
in-type          = type | "VOID" ;
out-type         = type | "VOID" ;
parameter-type   = type [ "READ" ] [ "WRITE" ] ;             (* RM 7736, 8335 *)
routine-name     = identifier | special-name ;
special-name     = special-char { special-char } ;           (* RM 7720-7730; char set doubtful *)
routine-type-spec = "TYPE" type-identifier "=" routine-type ; (* RM 14442-14447 *)

main-program     = "PROGRAM" ":" identifier routine-body "ENDROUTINE" ;
                                                            (* RM 9080, 14520-14526 *)
routine-body     = { local-declaration } action-sequence ;   (* RM 14483 *)
local-declaration = data-declaration | routine-declaration | type-spec ;
                                                            (* RM 14485-14487 *)

(* ---- exit ---- *)
return-stmt      = [ expression ] "RETURN" | expression "ERRETURN" ;
                                                            (* RM 8409, 8417, 14419 *)

(* ---- calls ---- *)
(* A call is an operator of priority 11, or of the priority of the operator /
   standard routine whose name it shares (RM 7828-7830, 7995). *)
call             = [ in-value ] routine-name [ actual-part ] ;
in-value         = operand ;         (* what stands directly before the name; an
                                        expression needs parentheses, RM 7953, 7995 *)
actual-part      = "(" expression { "," expression } ")"
                 | operand ;         (* only when the routine has exactly one
                                        formal parameter, RM 7993 *)
in-value-ref     = "@" ;             (* inside a routine that has an in-value, RM 7867 *)
```

Standard routines do not fit `call` as it stands. Each needs its own form: `CONVERT` and
`FORCE` take a type as parameter; `NEW` takes a type, index sets and `IN array`; `TYPEOF`
stands in the type position of a declaration; `INSERT`/`APPEND`/`REMOVE` take `head:link`;
`SIZE` and `BIT_SIZE` take a name or a type (section 1.6).

---

## 6. Doubtful - must be measured on the real compiler

Each item says what the manual prints and why it cannot be trusted or does not decide the case.

### 6.1 Scan damage seen in these chapters

| Id | What | Where |
|----|------|-------|
| D-01 | **Settled (probe) (QM26, PLANC-500 G and PLANC-100 F):** `5 :: a` and `10 := b` as statements each give WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX "::" / ":=": only `=:` stores, so every form listed is printing damage for `=:`. Was: Store operator `=:` printed as `::`, `:=` or `:`. Seen: `in2::local` (RM 7757), `in1::local` (7759), `local::outval` (7762), `@:=giveitback` (7873), `@.field1*2:=out` (7889), `5:=invalue ; 5.5:=p1actual` (8018), `l:=fp2` (8028), `add1+add2:=sum` (8097), `TRUE:=BIT(int,3)` and `BIT(int,3):=b11` (8630-8631), `best::moral`, `PRED(moral)::moral` (8842-8843), `better::moral` (8871), `10 := int` (9108), `NEW REAL:=rlptr`, `NEW REAL IN store::rlptr` (5899, 5902), `ADDR(r1):=anyrecptr` (6052), `12:=int` (6675, 6694), `int:=intpara` (2999), `IF @:0 THEN` (3116), `1 := p2` (3117). `:=` is also the real initial-value sign in declarations (`first:=5.3`, RM 8103), so the parser needs both and cannot use the manual to tell them apart. |
| D-02 | **Settled (probe) (QE13, QM27, PLANC-500 G and PLANC-100 F):** `4 =: a[2]` is ILLEGAL SYNTAX "[" (QE13); `4 =: v{2}` is ILLEGAL SYNTAX, the message printing "[" (QM27). Only round brackets are taken; the forms listed are printing damage. Was: Round brackets printed as `[ ]` or `{ }`: `+![follow]` and `*![follow]` (RM 8229, 8241), `stack[0:1000]` (8259), `IMPORT { INTEGER : int }, ( REAL : rl }` (9228), `useful {param}` (9242), `IMPORT { ROUTINE VOID,INTEGER (INTEGER) : useful }` (9252), `not{in-value and ...}` (8025), `FILESIZE [...]` (10423), `NEW ... IN IND{FREE_P}=:ptr` (5941), `NEW ( doublereal{1:5,0:10} )` (5954), `r1:={ ADDR(r2),1 }` (4631), `NEW ar-type {index-set...}` (5876). |
| D-03 | **Settled (QJ05, QK17, QK18, QK19):** `IMPORT (SYSTEM) INTEGER : ss` is taken with no message and links (QK17); `EXPORT (SYSTEM) xs` is taken and the program runs (QK18); `EXPORT (COMMON) xs` is refused: ERROR ILLEGAL SYNTAX ")", NOT PREVIOUSLY DECLARED "XS" and five more (QK19). `IMPORT (COMMON)` is taken (QJ05). So round brackets, and EXPORT has SYSTEM only. The same on both compilers. Ours differs on QK19: BUGS.md B12. Was: The same damage in syntax lines makes optional-part brackets and literal parentheses look alike: `EXPORT [[SYSTEM]] identifier` (RM 9130), `IMPORT [[option]] declaration` (9168), `$MACRO macname [[parameter[,parameter]... ]]` (10797). The text speaks of "(SYSTEM)" and "(COMMON)" with round brackets (9137, 9177-9179) and the only real example is `IMPORT (COMMON) comrec:combloc` (12899). The BNF prints `IMPORT [SYSTEM] [COMMON]` and also `EXPORT [SYSTEM] [COMMON]` (14540-14543), while the text gives EXPORT only SYSTEM. There is **no** example of `(SYSTEM)` anywhere in the RM. |
| D-04 | **Settled (QK20-QK26):** with `ROUTINE INTEGER,INTEGER : <name>` and `5 <name> =: n`: `^^` (QK22), `\` (QK23), `[]` (QK24) and `!"` (QK26) are names and the program prints 6; `&&` gives ERROR ILLEGAL CHARACTER at the heading and the call (QK20); `@@` (QK21) and `##` (QK25) give IDENTIFIER ALREADY SPECIFIED/DECLARED ":" and more. So `[ ]` are real, and `&`, `@`, `#` are not in the set. The same on both compilers. Which character the `†` stands for not found. Ours differs on QK20, QK21, QK25: BUGS.md B12. Was: The list of special characters for routine names is printed `! " $ * + - . / : < = > ? † \ [ ]` (RM 7722). `†` is not an ASCII character, so one character of the set is unknown. `[ ]` may be damaged `( )` or may be real. `@`, `&`, `%`, `#`, `'`, `^` are not in the printed list. |
| D-05 | **Settled (probe) (QK05, QK06, QK07, QK08, QL07):** `INITSTACK`, `INSTACK` (QK06, QK07; no summary line), `ENDROUTIN` (ILLEGAL SYNTAX "ENDROUTIN", MISPLACED STATEMENT "ENDMODULE", no summary line, QK08) and `ERRRETURN` (QK05) are not words. With a blank, `BIT POSITION(r.b) =: n` gives EXPECTS "(" ILLEGAL SYNTAX "POSITION" and ILLEGAL SYNTAX "POSITION", and `MONITOR CALL(2B, 1, 65)` gives ILLEGAL SYNTAX "MONITOR" (QL07, PLANC-500 G and PLANC-100 F): only the underscore forms are words. Was: Misspelled keywords in examples: `INITSTACK stack` (RM 9363, 9446), `INSTACK stack` (9514), `INITSTACK` in running text (2980), `ENDROUTIN` (9370), `ERRRETURN` (7812). The headings `BIT POSITION`, `BIT SIZE`, `MONITOR CALL` (8636, 8640, 8745) lack the underscore that the text under them has. |
| D-06 | **Scan damage (QM31, PLANC-500 G and PLANC-100 F):** `fp1 > 0.O` gives ILLEGAL CHARACTER and EXPECTS "THEN" ILLEGAL SYNTAX "END OF STATEMENT"; `OB =: n` gives ILLEGAL SYNTAX "OB": `0.0` and `0B` were meant. The name mix-ups (`l`/`1`, `rl`/`r1`) are text only. Was: Digit / letter mix-ups: `l:=fp2`, `l=:fp2` for `1` (RM 8028, 8064); `fp1>0.O` (8027); `OB` for `0B` and `1PACK` in the mnemonic list (14745-14753); `plactual` / `p1actual` (8049-8053); `rl` / `r1` (9300-9306). |
| D-07 | **Settled (probe) (QM10, QH17):** the loader names the compilers write, read from the objects: on PLANC-500 G `NEW (INTEGER) IN heap` calls `#NEW` (QH17), `NEW (INTEGER)` with no IN calls `#DEMAND` and DISPOSE calls `#DISPOSE` (QM10, NRF); on PLANC-100 F the same three are `5NEW`, `5DEMAND` and `5DISPOS` (BRF REF entries, seven characters). Both programs link against the real libraries and run (print 7); PLANC-LIB.NRF holds the strings `#NEW` and `#DISPOSE`. So '5DISPOSE' and '#DISPOSE' are right (the ND-100 one cut to seven characters by BRF), and 'SNEW' and '#MNEW' are damage for `5NEW` and `#NEW`. Was: ALIAS strings of the standard routines are damaged: `ALIAS '5DISPOSE' % ALIAS '#DISPOSE' on ND-500` (RM 8670), `ALIAS 'SNEW' % ALIAS '#MNEW' on the ND-500` (8815). The real loader names of NEW and DISPOSE on each CPU must be read from the run-time libraries. |
| D-08 | **Scan damage:** the arrow stands for the in-value; the in-value form `2 triple` is the one measured in D-17 (QR25). No probe needed. Was: The example at RM 8387-8389 prints `→ triple (int)` and `→ triple (3+5)`. The routine has an INTEGER in-value and the comment says the result is 6, so an in-value (2) stood where the arrow is. |
| D-09 | **Partly measured (QM28):** `$SEPARATE-DATA ON` before the MODULE is taken by PLANC-500 G with no message and the program runs (prints 1), so G does not refuse it; what it does there was not looked at. LOAD and ND100-EXTENDED not tried; the column damage itself is text only. Was: The command table (RM 10486-10533) cannot be trusted column by column. It shows LOAD, SEPARATE-DATA and ND100-EXTENDED as valid on all three machines although the text says ND-100 only (10643, 10984); PROG-FILE has its marks shifted; the second half has one "Command Source" column for two. |
| D-10 | **Scan damage:** pages lost in the scan; no probe can bring them back. The messages the real compilers print are collected from the probes in docs/real-compiler-faults.md and the message table instead. Was: Whole pages are missing or replaced by text that is not from the manual: RM page 243 (10451) and page 331 (14019) say the scan could not be read; RM 11241-11277 (first page of Appendix B) is made-up text about "BLISS" and "Syntax Directed Translation", not a list of messages. Messages that stood on that page are lost. |
| D-11 | **Partly measured (QM29, PLANC-500 G and PLANC-100 F):** with `ENUMERATION (red, blue, green)` and c = blue, `SUCC(c) = green` is TRUE and `SUCC(c) = red` is not (prints 1): SUCC gives the next value, "prior" is a slip. The other cells (OPEN, FILESIZE, random OUTPUT) not probed. Was: The standard-routine table (RM 8888-8992) has its cells flattened. Known errors in it: SUCC is described as "Get the immediately prior enumeration value" (8991); random OUTPUT's third parameter is "input area" (8986); OPEN's out-value is "integer / chs. transferred" (8984) while the UG gives OPEN a VOID out-value and a READ WRITE file number (UG 9432-9437); FILESIZE is INTEGER4 in the RM (10423) and INTEGER in the UG (UG 8130). |
| D-12 | **Scan damage:** a slip in the example's comment; the arithmetic of `*` and `+` is measured elsewhere (QE probes). No probe needed. Was: The arithmetic in one example is wrong: `twice(3*2*4)=:int1  % result is 22` (RM 8326). 22 fits `3+2*4`. |
| D-13 | **Settled (probe) (QM30, PLANC-500 G and PLANC-100 F):** `PROGRAM main` without the colon gives ERROR EXPECTS ":" ILLEGAL SYNTAX "MAIN": the colon is needed, 9699 is damage. The routines with no ENDROUTINE are text only. Was: Several example routines have no `ENDROUTINE` (RM 8127-8130) or no body lines; `PROGRAM main` is printed without the colon (9699) while the form is `PROGRAM : routine-name` (9080). |

### 6.2 Passages that disagree

| Id | What | Where |
|----|------|-------|
| D-14 | **Settled (QR26, QR27, QR20, QF22, QF23, QF33):** TYPE then EXPORT before any data declaration is taken (QR26); IMPORT then EXPORT is taken (QF23); two EXPORT statements in a row are taken (QF33). EXPORT after a data declaration is MISPLACED STATEMENT "EXPORT" (QR27, QR20); EXPORT after a routine is MISPLACED STATEMENT "EXPORT" and ILLEGAL SYNTAX "R1" (QF22). Was: **Where EXPORT may stand.** "must precede all other declarations. However, TYPE specifications and IMPORT statements may precede an EXPORT" (RM 9051) against "must be placed immediately following the MODULE statement" (9141). Examples have TYPE before EXPORT (8219-8222) and IMPORT before EXPORT (10909-10910). The UG lets header statements come in any order (UG 9147-9154). Measure: EXPORT after a data declaration, after a routine, after TYPE, after IMPORT, and two EXPORT statements apart. |
| D-15 | **Settled (QR17):** a nested MODULE after a routine of the outer module is MISPLACED STATEMENT "MODULE", followed by seven more messages. Was: **Routines in a module that has nested modules.** "routines and executable code may only be within the innermost module" (RM 9647) and the BNF (14558) against the manual's own example, where `MODULE complexoperators` holds two routines and then the nested `MODULE usecomplex` (8216-8272). |
| D-16 | **Settled (probe) (QL20, QL21):** two modules nested in one, the first exporting `ROUTINE VOID,VOID : r1 ALIAS 'XRONE'` and the second importing and calling it, compile with no message, link and run (prints 7). Two nested modules each with their own routine under the SAME ALIAS 'XSAME' also compile, link with no linker message and each call reaches its own routine (prints 7 8). So nesting with ALIAS is allowed; 9460 is wrong for PLANC-500 G. A nested module after a data declaration of the outer one gives MISPLACED STATEMENT "MODULE" (QL18, QL19). Was: **ALIAS and nesting.** "if these modules were nested within another module, then the ALIAS names would not be necessary" (RM 9384) against "These modules cannot be both nested within one module as the loader must complete the links for ALIAS names" (9460, 9526, 9590). |
| D-17 | **Settled (QR25):** `2 + 5 inc + 3` gives 11 for `inc` = `@ + 1`: the in-value is the one operand before the name, as for a priority-11 operator. Was: **What the in-value is.** "the identifier immediately preceding the routine invocation" (RM 7953) against literals as in-values (`5 +++`, `3.51 +++`, `TRUE +++`, RM 9304-9308) and an expression in parentheses (7995). In `2+invalue artn (p1actual,p2actual)+3` only `invalue` is the in-value (8019-8020), which fits a priority-11 operator rule, not an "identifier" rule. |
| D-18 | **Settled (QR01):** two PROGRAM routines in one module are taken with no message. Was: **Number of PROGRAM routines.** "at least one routine, of the special type PROGRAM" (RM 9012) against "There must be one main PROGRAM routine in a program" (9077). UG: "one and only one" per loaded program (UG 9209). What the compiler does with two in one module or one compilation is not stated. |
| D-19 | **Settled (QF24):** a routine type as a parameter, `ROUTINE VOID,VOID (ROUTINE VOID,VOID) : r(f)`, is INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ "", then ILLEGAL SYNTAX "(" and ILLEGAL SYNTAX "F" on the same line, and ILLEGAL DATA TYPE "R" at the call. Was: **Routine as parameter.** `INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER` says a parameter must not be a routine (RM 11454-11455); Appendix G 23 iii speaks of passing an inner routine as an actual parameter (14697). |
| D-20 | **Settled (QR10):** a CONSTANT as the second parameter of MAXINDEX and MININDEX is taken (prints 7 and 2 for `a1(2:7)`). Was: **MAXINDEX / MININDEX second parameter.** "must be an integer literal, it cannot be an identifier or an expression" (RM 8727, 8743) against the table's "integer liter. ... or constant" (8953, 8957). The UG makes it optional for one-dimension arrays (UG 9074-9082). |
| D-21 | **Settled (BE19, QH04, QH17):** the source forms are `DISPOSE q` (BE19 runs it) and `NEW type IN area =: q`; `NEW (INTEGER) IN heap =: q` with the type in brackets is taken too and the program prints the stored 7 (QH17). `q DISPOSE` is refused: ERROR ILLEGAL SYNTAX "END OF STATEMENT" on that line (QH04). Ours differs on QH04: BUGS.md B12. Was: **DISPOSE and NEW shape.** DISPOSE is declared with an in-value and no parameter (`ROUTINE INTEGER POINTER, VOID : XDISPOSE`, RM 8669), which by the call rule would be `ptr DISPOSE`; the form given is `DISPOSE pointer-ident` (5911). NEW is declared `ROUTINE INTEGER, INTEGER POINTER ( INTEGER ARRAY )` with the size as in-value (8814), but is written `NEW REAL IN area =: rp` (8774), and the table says "i-v void" (8962). So the printed declarations are those of the library routines behind them, not of the source form. |
| D-22 | **Settled (QD09, QD10):** both `TYPEOF i2 : a1, a2` and `TYPEOF(i2) : a1` are taken (declarations.md X-15). Was: **TYPEOF form.** `TYPEOF p-ident : ident-list` with no parentheses (RM 4518, 4531) against the BNF `TYPEOF({identifier})` (14117) and the table's parameter "list of identifiers" (8992). |
| D-23 | **Settled (QR32, QK13, QK14):** a full parameter type with two access words, `(INTEGER ARRAY READ WRITE)`, is taken and the routine stores into the caller's array. ALIAS in a routine heading is taken with no message and the routine runs: `ROUTINE VOID,VOID : r1 ALIAS 'XR1'` (QK13) and after the parameter list, `ROUTINE VOID,VOID (INTEGER) : r2(v) ALIAS 'XR2'` (QK14). Was: **BNF against text for routine types.** The BNF allows only `<type identifier>` for in-type, out-type and parameter types and one access word (RM 14450-14459); the text and examples use full types (`INTEGER POINTER`, `REAL ARRAY READ WRITE`, RM 8669, 3023) and `READ WRITE`. The BNF heading has no ALIAS (14467); the text has it (7687). |
| D-24 | **Settled (QG17, QG18, QH05, QH06, QH10):** `ROUTINE STANDARD REFERENCE VOID,INTEGER (INTEGER) : f(x)` and the same with `REFERENCE STANDARD` are both taken with no message, and `f(4)` gives 5 in both (QG17, QG18). `INLINE STANDARD` and `STANDARD INLINE` are both taken with no message (QH05, QH06); the program then stops in nd500x with an MMU trap at address 4, so what it prints is not measured. `INLINE SPECIAL` gives WARNING TEMPORARY STACK SPACE REQUIRED on the line of the call `f(4) =: n` (QH10). So the order of the words does not matter and these mixes are taken. Ours differs on QH10: BUGS.md B12. Was: **Modifiers.** The header form allows several (`[option[ option]...]`, RM 7685); the BNF gives one fixed order (14446). No rule says which mixes are legal (STANDARD with REFERENCE? INLINE with SPECIAL?), and no example has more than one. |
| D-25 | **Settled (QR28, QE14):** an unused out-value of a user routine (`rv` alone) gives no message (QR28); EXPRESSION DOES NOT STORE A VALUE is a warning given for an expression that stores and calls nothing, such as `a + b` (QE14). Was: **Out-value not stored.** Appendix G 17 says no warning is given (RM 14649); a message `EXPRESSION DOES NOT STORE A VALUE` exists with "No further explanation" (11322). When that message appears is not stated. |
| D-26 | **Settled (QR18):** lines skipped by `$IF` are counted: an error on source line 10 after a skipped block is reported as line 10. Was: **Lines skipped by `$IF`.** RM: "listed, without line numbers" (10761). UG: "Line numbers are incremented through $IF ... $ENDIF" (UG 7543). This changes every line number in diagnostics after a skipped block. |
| D-27 | **Settled (probe) (QR27, QR17, QR30, QR01, QM01-QM09; PLANC-500 G and PLANC-100 F unless named):** each row of 2.1: EXPORT after a data declaration: MISPLACED STATEMENT "EXPORT" (QR27). A data declaration before the first MODULE: PLANC-100 F gives MISPLACED STATEMENT "MODULE" on the MODULE line; PLANC-500 G ends with no message and no summary line, nd500x showing an MMU trap at address 0 (QM01). A routine before a nested module: MISPLACED STATEMENT "MODULE" (QR17). A statement at module level: MISPLACED STATEMENT "" (QR30). A declaration after the first statement: NOT this message - ILLEGAL SYNTAX ":", then ILLEGAL OPERAND FOR STORE OPERATOR "Y" and ILLEGAL SYNTAX "Y" at the later uses (QM02). IMPORT and EXPORT inside the PROGRAM routine: MISPLACED STATEMENT "IMPORT" / "EXPORT" (QM03, QM04). Two PROGRAM routines: no message (QR01). A PROGRAM inside a routine: G gives WARNING ILLEGAL SYNTAX "INNER" at the heading, both give MISPLACED STATEMENT "INISTACK" on the next line (QM05). ENDROUTINE with no routine open: MISPLACED STATEMENT "ENDROUTINE" (QM06). ENDMODULE with no module open: MISPLACED STATEMENT "ENDMODULE", then no summary line (QM07). A `$CONSTANT` line inside an OUTPUT call that spans lines: not this message - the line end ends the statement, ILLEGAL SYNTAX "END OF STATEMENT" on the first line, WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX ")" on the `a)` line (QM08). `$ENDMACRO` with no macro open: MISPLACED ENDMACRO COMMAND (QM09). Was: **`MISPLACED STATEMENT`.** The manual never says what triggers it (RM 11472-11473). Every row of the table in 2.1 must be tried on the real compiler to see whether it gives this message, `ILLEGAL SYNTAX`, another message, or none. |
| D-28 | **Settled (QR30):** an executable statement at the module level (`1 =: a` before PROGRAM) is MISPLACED STATEMENT "": the BNF is right, a module holds no statements outside a routine. Was: **Executable statements in a module.** RM 9030 lists "Executable statements, if any, required for this MODULE" as a part of a basic module; the BNF's module body has declaration units only (14549-14553) and no example has a statement outside a routine. |
| D-29 | **Settled (PRE03, QF25, QK30):** `$TARGET-MACHINE =: a`, `$TA-MA` inside an OUTPUT call and `$IF $TARGET-MACHINE = 500` are taken (PRE03); `BYTES READ : d := $DATE` is taken and d has bounds 0 to 16 (QF25). `$ENDIF` as a macro parameter, `mm($ENDIF)`, gives WARNING INVALID PARAMETER LIST and ERROR ILLEGAL CHARACTER (PLANC-100 F adds ILLEGAL SYNTAX "END OF STATEMENT"), QK30. Ours differs: BUGS.md B12. Was: **Commands "only between statements"** (RM 10569) against `$DATE` and `$TARGET-MACHINE` used inside an expression (`BYTES READ : date:= $DATE`, 11174; `Constant Ex100=($Ta-Ma =100)`, 11192) and `$ENDIF` passed as a macro parameter (14669). |
| D-30 | **End of an included file.** "continues until a $EOF command is encountered" (RM 10705) against "The end of the source text is the end-of-file or a $EOF" (10607). Whether an include file without `$EOF` is accepted is not settled by the RM (the UG says end of file is enough, UG 8550). |
| D-31 | **Partly measured (QL04, QL05, QL09-QL12, QM16, QM17; PLANC-500 G, QL04, QL09, QL10, QL12 also PLANC-100 F):** `$mac` and `$MA` open a macro and `$endm` closes one (small letters and cut names taken). `$EN-MA` does NOT close a macro: like a `$MACRO` with no `$ENDMACRO` at all (QL09) the compiler then ends with no message and no summary line (QL05, QL11). `$CONS kk = 3` is `$CONSTANT` (prints 3, QM16); `$C kk = 3` is ERROR AMBIGUOUS COMMAND, then ILLEGAL SYNTAX "KK" where kk is used (QM17), both compilers. The shortest form of the other commands not measured. Was: **Shortened command names in the RM's own examples** show that case does not matter and that parts may be cut (`$link-ref`, `*COM lin-ref,1,100`, `$Ta-Ma`, `$REAL 7`), but `$link-ref` and `lin-ref` in one listing (RM 10906-10907) name a command and a file; the least unique form of each command is nowhere listed. |

### 6.3 Things the manual does not say but a parser or checker must decide

| Id | Question | Nearest text |
|----|----------|--------------|
| D-32 | **Settled (QR22):** `f 4 + 1` gives 41 for `f(x) = x*10`: the single parameter is one operand, `4`. Was: **One parameter without parentheses: how far does the parameter reach?** In `rtn a + b`, is the parameter `a` or `a + b`? In `x op y =: z` it is `y` (RM 8267). Not stated; priority 11 on both sides is implied but never said. Also: may the single parameter be left without parentheses when it is itself a call or a parenthesised expression? | 7993 |
| D-33 | **Settled (QR23, QR24):** `4 rv` with a VOID in-value is ILLEGAL DATA TYPE "RV" (QR23); `a =: rtn` with an INTEGER in-value is taken and leaves a unchanged (QR24). Was: **A routine with no in-value written after a value.** `... i =: rtn =: j` is described only for a routine with in-value and out-value (RM 7999). What `a rtn` does when `rtn` has VOID in-value, and whether `a =: rtn` then stores or passes, is not stated. The BNF has `<value expr>[<assignment op>]<subroutine call>` (14324), which hints that a void-in call may follow a store. | 7999-8005, 14320-14324 |
| D-34 | **Settled (QH11, QH12, QJ08, QK16):** with `ROUTINE INTEGER,INTEGER : +++`, `5 +++ =:n` gives 6 (QH12), but `5 +++=:n` reads `+++=:` as one name: WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "+++=:" (QH11). So a blank must follow a name of special characters when a special character comes next. `ROUTINE INTEGER,INTEGER : +++?` reads `+++?` as one name: the next lines are listed under the routine `+++?`, `PROGRAM : main` there is WARNING ILLEGAL SYNTAX "MAIN", and the compile ends with no summary line (QJ08). `EXPORT +! , *!` before the two routines is taken; `5 +! =: n` gives 6, `5 *! =: n` gives 10 (QK16). Was: **How the lexer splits special-character names.** The name set holds `:` `=` `?` `.` `"` `<` `>` `/` `*`. So `: +++?` (predeclare an operator), `x +++=:y`, `EXPORT +! , *!` (8222) and a name next to a store operator are all open. Note 3 asks for a space before the name; whether a space must follow is not stated. `"` is also the macro-parameter mark (10812). | 7720-7730 |
| D-35 | **Settled (QR19):** a routine predeclared `VOID,VOID` and declared later `VOID,INTEGER` gives no message for the heading; `1 RETURN` in it is ILLEGAL DATA TYPE "RETURN", so the predeclared types are kept. Was: **Predeclaration details.** Must the later real declaration repeat the same types exactly? May the predeclaration carry ALIAS or parameter names? May a `PROGRAM` be predeclared (the UG says yes, UG 9830)? The BNF allows a list `name?, name?` (14480); no example uses it for routines. | 7656, 14478-14480 |
| D-36 | **Settled (QR03):** a declaration after an executable statement is refused: ILLEGAL SYNTAX ":" on it and ILLEGAL OPERAND FOR STORE OPERATOR "K" on the next use. Was: **Order inside a routine body.** The BNF says declarations first, then statements (RM 14483). The example puts a nested routine before the local data declarations (9097-9104). Whether a declaration may follow an executable statement is not stated. | 14483 |
| D-37 | **Settled (QR04, QR05):** a local with the name of a module global is WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "G"; two sibling routines may use the same local name. Was: **Shadowing.** "may not have an identifier name which is identical to an identifier whose scope includes this routine" (RM 8593). Does this also forbid a local with the name of a module global, of an imported name, or of a formal parameter of an outer routine? May two sibling routines use the same local name? What is the message (`IDENTIFIER ALREADY SPECIFIED/DECLARED`?). | 8593, 11336 |
| D-38 | **Settled (QR12, QR13, QR15):** `5 =: @` is ILLEGAL DATA TYPE "@"; `5 =: v` into a default (READ) parameter is ILLEGAL DATA TYPE "V". Was: **Storing into `@` and into a READ parameter.** The RM does not say whether `@` may be a store target, nor what message a store to a default-READ parameter gives. (The UG is cited for this in the front-end design note.) | 7867, 8293 |
| D-39 | **Settled (QR06, QR07):** `5 RETURN` in a VOID-out routine and a bare `RETURN` in an INTEGER-out routine are both ILLEGAL DATA TYPE "RETURN". Was: **`expression RETURN` in a routine with VOID out-value**, and bare `RETURN` in a routine with an out-value: message not stated. Also whether a path that reaches `ENDROUTINE` in an out-value routine is detected (only "at least one RETURN" is checked, RM 8423). | 8409-8423 |
| D-40 | **Partly measured (BE17, QH14, QH15, QJ03, QJ04, QJ05, QM18):** `IMPORT (INTEGER : xg), (ROUTINE ...)`, several in one statement, routines and data mixed, is taken (BE17). `IMPORT INTEGER : xg` with no brackets is taken with no message (QH14). `IMPORT xg` with xg declared nowhere gives ERROR NOT PREVIOUSLY DECLARED, with no name in the message (QH15). The name only, for a TYPE of the same module (`TYPE t = INTEGER`, `IMPORT t`), is read as a declaration of type t: EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT", then ILLEGAL SYNTAX "INTEGER" on the next line (QJ03). For a CONSTANT of the same module (`CONSTANT k = 4`, `IMPORT k`): ERROR NOT PREVIOUSLY DECLARED "K" (QJ04). `IMPORT (COMMON) INTEGER : cc` is taken with no message and the program links and runs (QJ05). `IMPORT (SYSTEM) INTEGER : ss` is taken and links (QK17). A TYPE of the outer module brought into a nested module by `IMPORT goods` (the name only, no EXPORT) is taken and used (prints 5, QM18, both compilers). A CONSTANT of an outer module not measured. Ours differs on QJ03: BUGS.md B12. Was: **IMPORT forms.** `IMPORT BOOLEAN : bool` (no parentheses, one type), `IMPORT (INTEGER : i1,i2),(REAL : r1,r2)`, `IMPORT goods` (name only), `IMPORT complex`, `IMPORT( ROUTINE ...)`. With `(SYSTEM)` / `(COMMON)` also starting with `(`, the parser must tell an option from a parenthesised declaration; the manual gives no rule. May several routines be in one IMPORT? May a routine import and a data import be mixed? Not shown. | 9168-9193 |
| D-41 | **Settled (QR20):** `EXPORT t1` of a TYPE name gives WARNING ILLEGAL TO EXPORT THIS IDENTIFIER "T1" on the ENDMODULE line (the probe's EXPORT also stands after a data declaration and is MISPLACED STATEMENT "EXPORT"). Was: **EXPORT of TYPE and CONSTANT names.** RM 9719 says no EXPORT is used for them. Whether writing one is an error (`ILLEGAL TO EXPORT THIS IDENTIFIER`?) is not stated. (The UG example exports type names, UG 5295.) | 9719, 11401 |
| D-42 | **Settled (probe) (QG21, QH03, QJ10, QK15, QM19):** `PROGRAM : main ALIAS 'XMAIN'` is taken with no message, and the program links and runs (QG21). `INTEGER : two, three, four ALIAS 'QUATRO'` is taken with no message and the program prints 2 3 4 (QH03); with the three names exported (QM19), the NRF holds TWO, THREE and FOUR and no QUATRO at all: PLANC-500 G drops the ALIAS of a data declaration. `ROUTINE VOID,VOID : r1? ALIAS 'XR1'` (a predeclaration) is taken with no message; the routine declared later runs (QJ10, prints 7). ALIAS on a routine made from a TYPE name, `rt : r3(v) ALIAS 'XR3'`, is taken and the routine runs (QK15). Ours differs on QJ10: BUGS.md B12. Was: **ALIAS on data.** Seen only in a listing (`integer: two, three, four alias 'quatro'`, RM 10911): does the ALIAS apply to the last name or to all names on the line? Is ALIAS allowed on a predeclaration, on a PROGRAM, on a routine made from a TYPE name? | 10911-10918 |
| D-43 | **Settled (EXS04, QH01, QH02):** outside `$LIBRARY-MODE` `EXPORT first ALIAS 'ABCDEFG1'` is taken (EXS04). `EXPORT r1 ALIAS 'XR1' OR 'YR1'` is taken with no message and the program links and runs (QH01). `EXPORT r1 ALIAS 'XR1', r2 ALIAS 'XR2'` is taken: one ALIAS per name, in one statement (QH02). Was: **`EXPORT ... ALIAS 'a' OR 'b'`.** The form is given once (RM 11075) with `...` for the name part: one ALIAS per name or one per statement is not stated. Outside `$LIBRARY-MODE`, whether an ALIAS on EXPORT is accepted is not stated. | 11073-11077 |
| D-44 | **Scan damage (QM31, PLANC-500 G and PLANC-100 F):** `OB` is not a number (ILLEGAL SYNTAX "OB") and `INTEGER : 1PACK` (standing after a statement) gives ILLEGAL SYNTAX ":" and ILLEGAL CHARACTER, so `1PACK` is not a name; which number each `OB` stood for cannot be read from a probe. Was: **Appendix G 29 values.** Several constants are printed as `OB` (BFILL, MOVBF, MOVB, PAN, PANC, ACTL). Whether that is `0B` (no opcode given) or a lost number cannot be told from the scan. `1PACK` is not a legal identifier. | 14744-14754 |
| D-45 | **Settled (QF31, QG22, QG23, QG24, QG25, QK31, QK32):** `$THEN` on the line after `$IF` is taken, and a statement after `$ENDIF` on the same line runs (`$ENDIF 2 =: a` gives a = 2). A statement after `$THEN` and after `$ELSE` on the same line is taken: `$IF 1 = 2 $THEN 1 =: a`, `$ELSE 2 =: a`, `$ENDIF` gives a = 2 (QG22). In a skipped part a stray `$ENDMACRO` (QG24) and a line `@@ ##` (QG25) are passed over with no message; a line `'open string` (an apostrophe never closed) makes the compile end with no summary line (QG23). `$MACRO two` in a skipped part is not defined: a later `two =: a` is ERROR ILLEGAL SYNTAX "TWO" (QK31); `$INCLUDE NOSUCHFILE` in a skipped part gives no message (QK32). The same on both compilers. Was: **`$IF` line shape.** Must `$THEN` be on the same line as `$IF`? May text follow `$THEN`, `$ELSE` or `$ENDIF` on the line? Must skipped lines still be valid tokens (an open string, a stray `$ENDMACRO`)? Are `$INCLUDE` and `$MACRO` in a skipped part ignored? Not stated. | 10735-10765 |
| D-46 | **Partly measured (QF30, QG09, QJ06):** `$CONSTANT cc = 1` and then `$CONSTANT cc = 2` with no `$KILL` give ERROR IDENTIFIER ALREADY SPECIFIED/DECLARED "CC" and ERROR MISPLACED STATEMENT "CC" on the second line, and WARNING EXPRESSION DOES NOT STORE A VALUE on the next line. `CONSTANT k=1`, `$KILL k`, `CONSTANT k=2` is taken with no message and k is 2: `$KILL` removes a plain CONSTANT (QG09). `$KILL t` of a TYPE does not remove it: `TYPE t = INTEGER`, `$KILL t`, `TYPE t = REAL` gives on the `$KILL` line ERROR UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME, EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT" and WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT", and on the next line IDENTIFIER ALREADY SPECIFIED/DECLARED "T" and three more (QJ06). Lifetime over later COMPILE commands not measured: the oracle scripts run one COMPILE per run, so no probe was made in round 10. Was: **`$CONSTANT` against `CONSTANT`.** The RM says the normal statement "may be used as a compiler command" (10721). Lifetime (one compile or the whole session), whether `$KILL` can remove a plain CONSTANT or a TYPE, and whether setting an existing constant again without `$KILL` is an error are not stated in the RM. (UG 7659, 7676: `$CONSTANT` lasts over later COMPILE commands.) | 10719-10729 |
| D-47 | **Partly measured (QG14, QM20, QM21):** `MACRO mm` without `$` (then a body line and `ENDMACRO`) is not a macro: NOT PREVIOUSLY DECLARED "MACRO", EXPECTS ":" ILLEGAL SYNTAX "MM" and six more messages (QG14). A `$MACRO two` (body `2`) defined inside the PROGRAM routine and then used as `two =: n` gives WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "=:" (QJ15). A macro name inside a string is not replaced: `OUTPUT(1,'A','two')` prints two (QJ16). A blank between the macro name and `(` is allowed: `show (5)` prints 5 (QK33). A macro named `output` (a standard routine) gives IDENTIFIER ALREADY SPECIFIED/DECLARED "OUTPUT", MISPLACED STATEMENT "OUTPUT" and seven more (QM20). A body of two lines used as `two` gives two statements (prints 1 2 3, QM21). Both compilers. The depth limit and how long a macro lives not measured. Was: **Macros.** Not stated: whether `MACRO` without `$` is accepted (the table lists the bare name, the text always shows `$MACRO`); how a macro with no parameters is called; whether blanks may stand between the name and `(`; whether the body keeps its line ends and leading blanks; whether a macro name is replaced inside strings and comments; whether a macro may be defined inside a routine or module and how long it lives; whether a macro name may be the same as a keyword; the depth limit. | 10790-10850 |
| D-48 | **Settled (QJ13, QJ14, ASC01, QK34, QK35):** `$* hello % comment` at the outer level of the module gives ERROR MISPLACED STATEMENT "" and ERROR OPERATION   NOT RECOGNIZED (QJ13; hello is no instruction, so whether the `%` comment is allowed is still open). `$ * hello` with a blank gives MISPLACED STATEMENT "*" and ILLEGAL SYNTAX "HELLO" (QJ14). A `%` comment after an instruction ends the line (ASC01 in tests/oracle/pre). `$*` after a statement on the same line is taken: `0 =: m $* W1 := n; W1 =: m` gives m = 20 (QK34). `&` at the end of a `$*` line carries the line on: `$* W1 := n &` and then `; W1 =: m` gives m = 20 (QK35). Both PLANC-500 G; on PLANC-100 F these instructions are not ND-100 ones. Ours differs on QJ13, QJ14 and QK35: BUGS.md B12. Was: **`$*` lines.** Not stated: whether a `%` comment may follow on the line (the examples show one, but in a table column, RM 11152-11154); whether `&` continues the line; whether `$*` may come after a statement on the same line; whether `$ *` with a blank is accepted. The operand text uses `#`, `;`, `:`, `(`, `.` in ways that are not PLANC tokens, so the line must be handed on raw. | 11121-11154 |
| D-49 | **Settled (QR21):** `$LINE-BIAS 100` makes the next line number 100, in decimal: an error on source line 6 (three lines below) is printed `LINE:    100    102/MAIN  *** ERROR ...`. Was: **`$LINE-BIAS`.** Is the number the next line's number, or an amount added? Decimal or octal? Does it change the line numbers in diagnostics? | 10976-10982 |
| D-50 | **Settled (PRE03, QF26, QG10):** `$TARGET-MACHINE` is 500 on PLANC-500 G (PRE03). `$CPU-EXTENSION =: a` gives WARNING EXPRESSION DOES NOT STORE A VALUE and a stays 0, so its value is not read that way (QF26). `CONSTANT c := $TARGET-MACHINE` is not taken: ERROR ILLEGAL SYNTAX ":=" twice, ERROR MISPLACED STATEMENT "" and WARNING EXPRESSION DOES NOT STORE A VALUE, all on that line (QG10); the form is `=`. Ours gives the same (QG10 in the MANIFEST). Was: **`$TARGET-MACHINE` and `$CPU-EXTENSION`.** The RM gives three values, 100, 500, 68000 (11186) and no `$CPU-EXTENSION` at all. The UG gives no list of `$CPU-EXTENSION` values other than 2 on the ND-100 (UG 9273) and calls it both "get CPU version" and a way to choose the CPU (UG 7709-7722). What each returns on PLANC-500 G must be measured. The RM example `Constant ExMc68:= $Ta-Ma` (11194) uses `:=` in a CONSTANT; the other two lines use `=`. |
| D-51 | **Settled (QF27, QF28, QG11, QG12, QH07):** BOOLEAN2-ENUMERATION2 is off at the start: SIZE of a BOOLEAN is 4 (QF28). `$OPTION BOOLEAN2-ENUMERATION2 ON, OBLIST ON` (two options on one line) is taken with no message and SIZE of a BOOLEAN is then 2 (QF27). `$OPTION SQUEEZE ON` (QG11) and `$OPTION ARRAY-INDEX-CHECK ON` (QG12) before the module are taken with no message. `$OPTION HELP` before the module is taken with no message and writes three lines into the listing under it: `HELP`, `ARRAY-INDEX-CHECK <ON/OFF>`, `BOOLEAN2-ENUMERATION2 <ON/OFF>` (QH07). Was: **`$OPTION`.** Start value of BOOLEAN2-ENUMERATION2 not stated. Whether SQUEEZE and ARRAY-INDEX-CHECK exist on the ND-500 (they stand under "Runtime Options for the ND-100", RM 10984, but are listed for all in 0.22). Whether several options may be on one line (the UG says yes, UG 9463-9467). What `$OPTION HELP` takes. | 11017-11037, 11202-11227 |
| D-52 | **Settled (QG13, QG15, QG16):** inside a module `$LIBRARY-MODE` (QG13) and `$MODULE-LIBRARY-MODE` (QG15) are taken with no message; `$REAL-PRECISION 7` is ERROR COMMAND NOT PERMITTED WITHIN MODULES (QG16). Was: **Which commands are refused inside a module.** Only `$SEPARATE-DATA` and `$DEBUG-MODE` are named (RM 14639). `COMMAND NOT PERMITTED WITHIN A MODULE` says "certain compiler commands" (11298). `$LIBRARY-MODE`, `$MODULE-LIBRARY-MODE`, `$REAL-PRECISION` are not placed by the text. | 11298, 14639 |
| D-53 | **Partly measured (QF29, QM22):** `$MESSAGE-TO-TERMINAL 'hello'` before the declarations is taken with no message; the word hello does not appear in the compile log. Inside the module after a declaration it is also taken with no message and the word does not appear in the compile log either (QM22). What it does not measured. Was: **`$MESSAGE-TO-TERMINAL`** has a table row and no text in the RM. Its parameter form is known only from the UG. | 10507 |
| D-54 | **Settled (QH08, QH09, QH17):** `IND (ap) (2)` with `ap` an INTEGER ARRAY POINTER takes the index list behind the call and gives the element, 5 (QH08). `IND ip + 1` gives 7 for a pointer to 6, and `SIZE n + 1` gives 5 for an INTEGER: IND and SIZE take only the name behind them (QH09). `NEW (INTEGER) IN heap` is taken (QH17). Was: **Standard routine call forms.** `ADDR myfirst`, `ADDR(r1)`, `IND mypointer`, `IND( complexpointer )`, `IND (arraypointer) (1,10)` (RM 5957), `SIZE rl1`, `NEW (complex)`, `NEW ( doublereal{1:5,0:10} )`: with priority 14 for ADDR, IND and INISTACK and 11 for the rest, how much of what follows is the parameter is not stated. `IND (arraypointer) (1,10)` puts an index list after the call. | 8603-8687, 8888-8992 |
| D-55 | **Settled (QR09):** `INTEGER : SIZE` is WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "SIZE", and `1 =: SIZE` is still ILLEGAL OPERAND FOR STORE OPERATOR "SIZE". Was: **Standard names are not said to be reserved.** The RM says a user routine may share a name with an operator or standard routine (7830, 7995) but that such a family cannot be exported (9139). Whether redeclaring `SIZE`, `ADDR` and so on is allowed and what warning is given is not stated here. | 7830, 9139 |
| D-56 | **Settled (QR11, QR14):** BIT takes a variable as its second parameter with no message (QR11); bit 3 of 8 is TRUE, so bits are counted from 0 at the right on the ND-500 (QR14). Was: **BIT.** The second parameter is "integer liter. or constant" in the table (RM 8892); whether an expression is refused is not stated. The text says "bit 3 (the fourth bit from the right)" and then "The third bit of `int` is retrieved" for the same call (8634). Bit numbering per CPU must be measured. | 8623-8634 |
| D-57 | **Partly measured (QL06, QL08, QM23; PLANC-500 G, also PLANC-100 F for the messages):** `MONITOR_CALL(11B, tm) =: g` is taken with no message (g printed 0 on the ND-500), so the VOID of the table is not checked. `MONITOR_CALL(2B, 1)` (a parameter short), `MONITOR_CALL(2B, 1, x)` with x REAL and `MONITOR_CALL(2B, 1, 66, 67)` (one too many) are all taken with no message; the run prints only B. `MONITOR_CALL(1B, 77) =: c` (INBT on a file not open) with an ON ROUTINEERROR handler: the handler runs with ERRCODE 84, then running goes on after the call and c prints 4, not the -5 it held (QM23, PLANC-500 G, prints 84 4 2). So the error return reaches ON ROUTINEERROR; where the 4 comes from not measured. Was: **MONITOR_CALL.** Out-value is "void" in the table (RM 8959). How results and the error return of a monitor call come back, and the type rules for the later parameters, are left to another manual. | 8745-8757 |
| D-58 | **Settled (QR02):** `ENDROUTINE main` is MISPLACED STATEMENT "MAIN". Was: **`ENDROUTINE name`.** The UG allows the routine name after ENDROUTINE (UG 9825, 10106). The RM never shows it. Whether the G compiler accepts it is not stated. | 7679 |
| D-59 | **Settled (QH13):** with `ROUTINE VOID,INTEGER (INTEGER) : ff(x)` and `ROUTINE VOID,INTEGER (INTEGER2) : ff(x)` both declared, `ff(b)` with an INTEGER1 b calls the INTEGER2 member (prints 2), with no message (QH13). Was: **Family resolution across modification.** "unless there are corresponding parameters with some data type modifications" (RM 9272): with `INTEGER` and `INTEGER2` members both declared, which one a call with an `INTEGER1` value picks is not stated. | 9272 |
| D-60 | **Settled (QR08):** `INTEGER : k := 3` in a first-level routine is INITIAL VALUE ILLEGAL HERE "K". Was: **Initial values in routines.** RM 9679: a static data-element may be initialised "provided that it is not within a nested routine"; inside a nested routine only if READ only. Whether a non-READ local with an initial value in a first-level routine is an error (`INITIAL VALUE ILLEGAL HERE`, 11419) is not stated outright. | 9655-9679 |
