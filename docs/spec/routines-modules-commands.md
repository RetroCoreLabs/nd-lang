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

- The manual's text is not copied here. Each rule is our own short statement of what the
  manual says, with the manual's line number. Read the manual itself for its wording and
  examples.
- "Form (grammar shape)" gives the shape of a construct in the notation of section 4 ("Grammar") of `expressions-statements.md`: `{ x }` zero or
  more times, `[ x ]` may be left out, `|` or, `( )` groups, keywords and marks in double quotes.
  The names of that section are used as it defines them (`identifier`, `expression`,
  `const-expr`, `literal`, `type`, `label`, `statement`, `unlabelled`, `index`, `member`,
  `postfix`, `arguments`, `prefix-routine`, `infix-routine`, `set-type-name`, `rel-expr`,
  `in-list`). Names added here: `type-name` (a name made by TYPE), `base-type` (the base of a
  set), `access` (`"READ" | "WRITE"`), `start-value` (a `const-expr`, a string, or a list of
  start values in round brackets), `index-set` (`const-expr ":" const-expr`), `array-decl`
  and `component` (given in the row that uses them), `string-literal`, `integer-literal`,
  `character-literal`. A form has the same meaning as the manual's form; where the real
  compiler takes something else, the form is what the compiler takes and the cell says so.
  Names added in this file: `in-type`, `out-type` (types, `"VOID"` for none), `option`
  (`"STANDARD" | "REFERENCE" | "SPECIAL" | "INLINE"`), `heading-rest` (R-003),
  `routine-type` (a TYPE name of a routine type), `routine-body`, `module-body`,
  `declaration` (a declaration of `declarations.md`). The scan is damaged in known ways
  (store operators, `#`, brackets); a form whose printed shape shows such damage is marked
  **(damaged in the scan)** and the damage is described in section 6.
- "not stated" means the manual text read does not say. Nothing in this file is a guess; where
  two passages disagree both are given and the item is in section 6.
- A rule is **manual, not measured** unless it, or the section 6 row it points to, says
  "Settled" or "Partly measured" with a probe name; a settled probe result is the rule.

---

## 1. Routines

### 1.1 Declaration, heading, modifiers

| Id | Rule | Form (grammar shape) | RM |
|----|------|--------------|----|
| R-001 | A routine is a composite data type. Declaring one builds a data-element that holds all memory the routine uses, except data made at run time. | - | 7638, 7644, 4669 |
| R-002 | A routine declaration is a header, a body, and `ENDROUTINE`. See R-003. | `"ROUTINE" heading-rest routine-body "ENDROUTINE"` | 7674-7680 |
| R-003 | The header gives modifiers, in-value type, out-value type, parameter types, the name, the parameter names (or `?`), and an optional ALIAS. | `"ROUTINE" { option } heading-rest` with `heading-rest = in-type "," out-type [ "(" type { "," type } ")" ] ":" identifier [ "(" identifier { "," identifier } ")" \| "?" ] [ "ALIAS" string-literal ]` | 7684-7700 |
| R-004 | Header = the first six listed items (options, in/out types, parameter types, name, parameter names or `?`, ALIAS). Body = local declarations and executable statements. A predeclaration has no body. | - | 7646-7672 |
| R-005 | `option` is one of `STANDARD`, `REFERENCE`, `SPECIAL`, `INLINE`. The header form allows more than one. The BNF prints them in the fixed order INLINE, STANDARD, REFERENCE, SPECIAL. Which mixes are legal: not stated. | `"ROUTINE" [ "INLINE" ] [ "STANDARD" ] [ "REFERENCE" ] [ "SPECIAL" ]` (BNF) | 7685, 7694, 14446 |
| R-006 | In-value and out-value can have any type - simple or composite, predefined or declared by the user. `VOID` marks one as absent. | `"VOID"` | 7734, 7865 |
| R-007 | No in-value, out-value or parameter can have a routine as its type. A pointer to a routine may be used. Message: `INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER`. | - | 11454-11455 |
| R-008 | A routine may have any number of formal parameters. The types go in parentheses before the colon; the names go in parentheses after the routine name. | `"(" type { "," type } ")" ":" identifier "(" identifier { "," identifier } ")"` | 7736, 7697-7699 |
| R-009 | The number of formal parameter names must match the number of declared types. Message: `INVALID PARAMETER LIST`. | - | 11451-11452 |
| R-010 | Each parameter type may carry an access mode `READ` or `WRITE`. The default for a formal parameter is `READ`. (For every other declaration the default is READ and WRITE.) | `type [ "READ" ] [ "WRITE" ]` | 7736, 8293, 4426 |
| R-011 | A routine name follows the normal identifier rules, or it is made **only** of special characters from a set the manual lists at RM 7722 (one character of the list is unreadable in the scan). Measured: `[`, `]`, `\`, `^`, `!`, `"` are in the set; `&`, `@`, `#` are not (D-04). | - | 7720-7724 |
| R-012 | For a special-character name: `$` cannot be the first character; `.` can only be the first character; a space must come before the name when it starts with one of these characters. | - | 7726-7730 |
| R-013 | Only the first ten characters of a routine name count. This holds for special-character names too. | - | 7708, 7724, 3801, 14715 |
| R-014 | Several routines may have the same name (a "family"). The compiler accepts them only if they differ in the type of the in-value or of the parameters. | - | 7732, 9272 |
| R-015 | Family members must differ in parameter **type**. The same type with a different access mode is not enough; the compiler gives an error. | - | 14613-14631 |
| R-016 | A call to a family member is matched by an exact match of the in-value type and the parameter types. With no exact match the compiler gives an error, unless the parameters match apart from a type modification (range or precision); then accuracy may be lost. | - | 9272 |
| R-017 | `ALIAS 'text'` gives the routine a second name for the loader. The text may hold characters that are not legal in a PLANC identifier. | `[ "ALIAS" string-literal ]` | 7687, 7700, 7786-7800 |
| R-018 | Up to the first 29 characters of an ALIAS name are passed to the loaders. | - | 14721 |
| R-019 | A list of ALIAS names (`'a' OR 'b'`) is not allowed on a routine declaration. It is allowed only on EXPORT (see M-021). | - | 11077 |
| R-020 | Routine declarations may be nested inside another routine to any number of levels. | - | 7804, 14485-14487 |
| R-021 | `INLINE`: no object code is made for the routine itself; its whole body is put in at every call. | `"ROUTINE" "INLINE" heading-rest` | 7808 |
| R-022 | An INLINE routine cannot be declared or called inside another INLINE routine. Message: `ILLEGAL INLINE INVOCATION`. | - | 7808, 11372-11373 |
| R-023 | A statement that holds an INLINE routine call may be ended by a semicolon, but no other statement may follow the semicolon. | - | 14591 |
| R-024 | `SPECIAL`: no routine entry or exit sequence at all is made (no register save, no stack set-up). | `"ROUTINE" "SPECIAL" heading-rest` | 7810 |
| R-025 | A SPECIAL routine that uses stack space gets the warning `LOCAL/TEMPORARY VARIABLES REQUIRE STACK SPACE IN` followed by its name. | - | 11463-11464 |
| R-026 | `STANDARD`: the calling sequence and parameter transfer are the ones FORTRAN and COBOL use. In-values are not allowed. | `"ROUTINE" "STANDARD" heading-rest` | 7812, 8395 |
| R-027 | In a STANDARD routine `MININDEX` and `MAXINDEX` on array parameters, and `ERRETURN` (misspelled in the scan, D-05), are not available. The compiler does not detect misuse of MININDEX/MAXINDEX/IN on a formal parameter there. | - | 7812, 14599 |
| R-028 | `REFERENCE`: every parameter is passed by address, also simple types. The calling sequence is not the STANDARD one. | `"ROUTINE" "REFERENCE" heading-rest` | 7814-7826 |
| R-029 | An array passed to a REFERENCE or STANDARD routine should have lower bound zero in every dimension, or its elements are reached wrongly. | - | 8297 |
| R-030 | A user may define a type from a routine type. It holds the modifiers, the in/out types and the parameter types - that is, part of the header. | `"TYPE" identifier "=" "ROUTINE" { option } in-type "," out-type [ "(" type { "," type } ")" ]` | 8447-8463, 14442-14447 |
| R-031 | A routine is then declared with the type name in place of the `ROUTINE ...` part; name, parameter names, body and `ENDROUTINE` follow as usual. | `type-name ":" identifier [ "(" identifier { "," identifier } ")" ] routine-body "ENDROUTINE"` | 8475-8491, 14466-14470, 7839-7843 |
| R-032 | A predeclaration has the form of the header with `?` after the routine name and no body. The real declaration must come later in the module. | `routine-type ":" identifier "?"` ; BNF: `routine-type ":" identifier "?" { "," identifier "?" }` | 7656, 7699, 7832, 4572-4609, 14478-14480 |
| R-033 | A predeclaration must come before the statement that uses the name. | - | 4572 |
| R-034 | `ILLEGAL PREDECLARATION` is given when the name was already predeclared, or when predeclaration is not allowed in that place. | - | 11392-11393 |
| R-035 | A name that was predeclared must not later be the name in a `PROGRAM` statement. The compiler gives no message for it. | - | 14637 |
| R-036 | An inner (nested) routine that is predeclared is not executed correctly. | - | 14695 |
| R-037 | Local names made in a routine are in scope in the whole routine. A local name may not be the same as a name whose scope includes this routine (no re-use of an outer name in a nested routine). | - | 8593-8595 |
| R-038 | An INLINE routine may use local names that are the same as names in scope at the place of the call. | - | 8595 |

### 1.2 In-value, out-value, exit

| Id | Rule | Form (grammar shape) | RM |
|----|------|--------------|----|
| R-039 | Inside a routine that has an in-value, `@` names the in-value. It acts as an identifier of the in-value's type. | `"@"` | 7867, 3093, 14040 |
| R-040 | If the in-value is a composite type, `@` comes before the normal way of naming a component. | `"@" "." identifier` | 7876 |
| R-041 | In nested routines `@` is the in-value of the innermost routine around the place where `@` is written. | - | 7900 |
| R-042 | The out-value is set by the expression in front of `RETURN`. Its type must match the declared out-value type; this is checked at compile time. | `[ expression ] "RETURN"` | 7912, 8407-8413 |
| R-043 | In-values and out-values of composite types are passed by reference (an address, not the whole data-element). | - | 7939 |
| R-044 | A routine exits at `RETURN`, `ERRETURN` or `ENDROUTINE`. A routine can hold as many RETURN and ERRETURN statements as it likes. | - | 8405 |
| R-045 | `RETURN`: the expression must be there if the routine has an out-value. | `[ expression ] "RETURN"` | 8409-8413, 14419 |
| R-046 | `ERRETURN`: the expression must be INTEGER. Its value is put in the system variable `ERRCODE` (INTEGER). | `expression "ERRETURN"` | 8415-8421, 8429 |
| R-047 | A routine with an out-value must exit by RETURN or ERRETURN, not by running into ENDROUTINE. The compiler checks only that at least one RETURN is present. Message: `ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN`. | - | 8423, 11512-11513 |
| R-048 | After ERRETURN, control goes to the `ON ROUTINEERROR` handler that stands before the call in the calling routine. With none there, it goes up one caller at a time; at the top the program ends with a run-time message. | - | 8427, 11565 |
| R-049 | When the handler ends at `ENDON`, it is as if the failed call had done a RETURN; its out-value and WRITE parameters hold unpredictable values. The handler may also leave by `GO`, `RETURN` or `ERRETURN`. | - | 8431-8445 |
| R-050 | `ON ROUTINEERROR` does not work correctly in a routine declared INLINE. | - | 14635 |

### 1.3 Invocation

| Id | Rule | Form (grammar shape) | RM |
|----|------|--------------|----|
| R-051 | A routine is called by writing its name. The in-value is what stands directly before the name. Actual parameters follow the name, in parentheses, separated by commas. | `[ postfix ] identifier [ "(" expression { "," expression } ")" ]` (the in-value is the one operand in front, D-17, QR25) | 7953 |
| R-052 | An actual parameter may be an expression or an identifier. There must be one actual parameter for each formal parameter, of the formal parameter's type; otherwise the compiler gives an error. | - | 7953, 8289 |
| R-053 | If the actual parameter has the same base type but a different modification (example given: INTEGER4 actual, INTEGER1 formal), it is accepted and precision may be lost at run time. | - | 7983 |
| R-054 | If the routine has exactly one formal parameter, the parentheses may be left out in any call. | `identifier postfix` (the parameter is one operand, D-32, QR22) | 7993 |
| R-055 | A call is treated as an operator with priority 11. | - | 7828, 7995, 8197 |
| R-056 | If the routine has the same name as an operator or a standard routine, the call has that operator's or standard routine's priority instead of 11. | - | 7830, 7995 |
| R-057 | The value of an expression can be the in-value by putting the expression in parentheses. | `"(" expression ")" infix-routine [ arguments ]` | 7995 |
| R-058 | If the routine has an out-value and the call is inside an expression, the out-value is used for the rest of the expression. | - | 7997 |
| R-059 | With a store operator directly before and directly after a call to a routine that has both in-value and out-value, the value of the first target is the value stored in the last target, not the out-value. | `expression "=:" identifier infix-routine "=:" identifier` | 7999-8005 |
| R-060 | No in-value, no out-value: the call is a statement with nothing but the name and the actual parameters. It must end an expression and nothing may stand before it in the expression. | `prefix-routine [ arguments ]` | 8086 |
| R-061 | No in-value, out-value present: the name plus parameter list acts like an identifier with a value inside an expression. | `prefix-routine [ arguments ]` | 8122 |
| R-062 | In-value present, no out-value ("store-into subroutine"): may be used in an expression but must end it. | `postfix infix-routine [ arguments ]` | 8146-8148 |
| R-063 | In-value and out-value both present ("store-into function"): with one parameter it acts as a binary operator. | `postfix infix-routine postfix` | 8197-8199 |
| R-064 | It is legal not to store the out-value of a user routine. The compiler gives no warning or error. | - | 14649 |
| R-065 | A routine may be called from another routine in the same module or from a routine in another module (through EXPORT/IMPORT). | - | 7640, 9123 |

### 1.4 Parameter transfer

| Id | Rule | Form (grammar shape) | RM |
|----|------|--------------|----|
| R-066 | Parameters of simple types are passed by value: the value is copied into a local temporary before the routine starts, and the routine works on the temporary. | - | 8291-8293 |
| R-067 | With `WRITE` or `READ WRITE` the temporary is copied back to the actual parameter after a normal exit. It is not copied back after an abnormal exit (ERRETURN). | `type "WRITE"` / `type "READ" "WRITE"` | 8293, 3006 |
| R-068 | With `WRITE` only, the temporary has an undefined value when the routine starts. | `type "WRITE"` | 8295 |
| R-069 | An actual parameter for a WRITE (the message text also says READ WRITE) formal must be a real data-element, not a bare expression. Message: `INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE`. An expression that ends in a store to a data-element is accepted. | - | 8295, 8353-8357, 11436-11437 |
| R-070 | Reading a data-element that has WRITE access only gives no compile error; the result is unpredictable. | - | 14647 |
| R-071 | Parameters of composite types are passed by reference: the routine works straight on the actual data-element. | - | 8393 |
| R-072 | ND-100 only: a REAL8 formal with WRITE or READ WRITE and a REAL4 actual is converted, but the value is not stored back correctly. | - | 14671 |
| R-073 | STANDARD and REFERENCE parameters pass addresses (as if by ADDR), so a component of a PACKED record or array that is not an addressable unit may cause nearby memory to be overwritten. | - | 14673-14675 |

### 1.5 Nested routines, pointers, recursion

| Id | Rule | Form (grammar shape) | RM |
|----|------|--------------|----|
| R-074 | A pointer may point at a routine. The routine is then called with `IND`. | `routine-type "POINTER" ":" identifier` ; `"ADDR" identifier "=:" identifier` ; `"IND" identifier` | 7834-7854 |
| R-075 | `IND` may only call routines declared at the outer level of a module. An inner routine called through IND is not executed correctly. | - | 7834, 8007, 14695 |
| R-076 | `IND` cannot take a pointer to a routine that has an in-value. | - | 14593 |
| R-077 | `ADDR` of a routine: the routine name must not be in parentheses. If the routine has an out-value, the result is still the routine's address, not the out-value. | `"ADDR" identifier` | 8607, 14595-14597 |
| R-078 | `ADDR` of a name shared by several routines in one module gives the address of the first one declared in the module. | - | 8607 |
| R-079 | Direct recursion is allowed only for a routine declared at the outermost level of a module (also of a nested module). A routine nested in another routine must not call itself. | - | 8496, 8531-8562, 14693 |
| R-080 | Indirect recursion is allowed at any nesting level, provided the calls pass through the outer-level routine of the module that holds the nested one. | - | 8496, 8564-8583 |
| R-081 | A SPECIAL or INLINE routine cannot call itself. | - | 8519 |
| R-082 | When an inner routine is called with another inner routine as an actual parameter, the parameter is passed correctly only if it is the first parameter. | - | 14697 |
| R-083 | Inner routines declared STANDARD, REFERENCE or SPECIAL are not executed correctly. | - | 14699 |
| R-084 | Inline assembly that names a routine on another scope level (for example a nested routine) is not compiled correctly. | - | 14641 |

### 1.6 Standard routines

General rule (R-085): standard routines are called with the normal routine-call syntax, but the
compiler makes code for them in place instead of a call, as it does for an operator. Each has a
priority (RM 8601, table RM 8888-8992). They must not be mixed up with routines declared with
the `STANDARD` modifier (RM 8601).

The "signature" column gives in-value (i-v), out-value (o-v) and parameters as the RM table in
section 7.10 prints them. That table was flattened by the scan (three lines per cell joined
into one); the split into i-v / o-v / parameters below follows that table.

"Call form" is the form line the manual gives, written in the notation of the "Form" columns
(see "How to read the tables"). Where the manual gives no form line and only an example, the
cell says "example only" and the shape is read off that example.

| Id | Name, priority | Signature (i-v, o-v, parameters) | Meaning | Call form | RM |
|----|----------------|----------------------------------|---------|----------------------|----|
| R-086 | ADDR, 14 | i-v void; o-v any address data-element; 1. any data type | Gives the memory address of a data-element of any type. | examples only: `"ADDR" identifier`, `"ADDR" "(" identifier ")"`; a routine name must not be in parentheses | 8603-8607, 8890, 14595-14597, 14703 |
| R-087 | APPEND, 5 | i-v record (text: pointer to the record); o-v void; 1. address implied range | Adds a record at the end of a linked list. | `identifier "APPEND" identifier ":" identifier` | 8619-8621, 8891, 5992-6006 |
| R-088 | BIT, 11 (store form) | i-v Boolean; o-v void; 1. identifier of a simple type; 2. integer literal or constant | Stores a Boolean into one bit of a data-element. | example only: `expression "=:" "BIT" "(" identifier "," integer-literal ")"` (a variable as second parameter is taken, D-56, QR11) | 8623-8634, 8892 |
| R-089 | BIT, 11 (fetch form) | i-v void; o-v Boolean; 1. identifier of a simple type; 2. integer literal or constant | Reads one bit of a data-element as a Boolean. | example only: `"BIT" "(" identifier "," integer-literal ")"` (a variable as second parameter is taken, D-56, QR11) | 8623-8634, 8893 |
| R-090 | BIT_POSITION, 11 | i-v void; o-v integer; 1. record component, optional dot notation | Gives the position of the first bit of a record component inside its record. | not given | 8636-8638, 8894 |
| R-091 | BIT_SIZE, 11 | i-v void; o-v integer; 1. record component (optional dot notation) or a simple data type | Gives the number of bits used by the type or record component. | not given | 8640-8642, 8895 |
| R-092 | BLOCKSIZE, 11 | i-v integer (blocksize); o-v void; 1. integer (file number) | Sets the block size of a file. Detail in RM section 9.6 (not part of this file). | not given in ch. 7 | 8644-8646, 8911 |
| R-093 | CLOSE, 11 | i-v void; o-v void; 1. integer (file number) | Closes a file. Detail in RM 9.5. | not given in ch. 7 | 8648-8650, 8912 |
| R-094 | CONVERT, 11 | i-v real/integer; o-v real/integer; 1. REAL/INTEGER (target data type) | Converts between integer and real types. The parameter is a **data type**, not a value. | `identifier "CONVERT" type` | 8652-8654, 8913, 6635-6681 |
| R-095 | DISPOSE, 11 | i-v int. pointer (address of the data-element); o-v void; no parameter. The manual gives the library declaration behind it (RM 8669-8670); loader names measured in D-07. | Frees a data-element made by NEW. | `"DISPOSE" identifier` | 8662-8675, 8914, 5908-5916 |
| R-096 | FILESIZE, 11 (set form) | i-v integer4 (size in bytes); o-v void; 1. integer (file number). Library declaration at RM 10423. | Sets the size of a file. | `expression "FILESIZE" "(" expression ")"` (in-value: the size; parameter: the file number) | 8677-8679, 8915, 10400-10423 |
| R-097 | FILESIZE, 11 (read form) | i-v void; o-v integer4; 1. integer (file number). Library declaration at RM 10440. | Reads the size of a file. | `"FILESIZE" "(" expression ")" "=:" identifier` (parameter: the file number) | 8915, 10426-10440 |
| R-098 | FORCE, 11 | i-v data-element; o-v data-element; 1. any data type | Moves a value to another type without converting it. Source and target should be exactly the same size; a size mismatch gives a compile-time message (`ILLEGAL DATA-ELEMENT TO BE CONVERTED`, RM 11363). | `identifier "FORCE" type` | 8681-8683, 8916, 6640-6709 |
| R-099 | IND, 14 | i-v void; o-v any data type; 1. pointer data type | Gives the data-element a pointer points at. Also used to call a routine through a pointer (R-074). | examples only: `"IND" identifier`, `"IND" "(" expression ")"` | 8685-8687, 8917 |
| R-100 | INISTACK, 14 | i-v void; o-v void; 1. integer array | Makes a new stack; the array is the current stack until the next INISTACK or until the routine that called INISTACK ends. | `"INISTACK" identifier` | 8689-8691, 8918, 9681-9691 |
| R-101 | INPUT, 11 (formatted) | i-v void; o-v integer (chs. transferred); 1. integer (device number); 2. bytes (format descriptor); 3. any data-elem. | Formatted input. Detail in RM chapter 9. | not given in ch. 7 | 8693-8695, 8940-8944 |
| R-102 | INPUT, 11 (random unformatted) | i-v void; o-v integer (chs. transferred); 1. integer (file number); 2. integer (block number); 3. bytes (input area) | Random unformatted input. | not given in ch. 7 | 8945-8949 |
| R-103 | INSERT, 5 (list form) | i-v record (text: pointer to the record); o-v void; 1. address implied range | Adds a record at the head of a linked list. | `identifier "INSERT" identifier ":" identifier` | 8697-8699, 8919, 5990-6006 |
| R-104 | INSERT, 5 (set form) | i-v data-element; o-v void; 1. set | Adds a member to a set. | not given in ch. 7 | 8701, 8920 |
| R-105 | MAXINDEX, 11 | i-v void; o-v integer; 1. array ident.; 2. integer literal (the table also allows a constant; measured: D-20) | Gives the declared upper bound of one dimension of an array. Dimensions count from 1. | `"MAXINDEX" "(" identifier "," integer-literal ")"` (a CONSTANT is taken too, D-20, QR10) | 8713-8727, 8950-8953 |
| R-106 | MININDEX, 11 | i-v void; o-v integer; 1. array ident.; 2. integer literal (table: "or constant") | Gives the declared lower bound of one dimension of an array. | `"MININDEX" "(" identifier "," integer-literal ")"` (a CONSTANT is taken too, D-20, QR10) | 8729-8743, 8954-8957 |
| R-107 | MONITOR_CALL, 11 | i-v void; o-v void; 1. INTEGER (call number) or a BYTES **constant** (call name); 2... the parameters of that monitor call | Does a SINTRAN III monitor call. The number and types of parameters vary, unlike normal routines. | `"MONITOR_CALL" "(" expression { "," expression } ")"` | 8745-8757, 8958-8961 |
| R-108 | NEW, 11 | Table: i-v void; o-v pointer data-element; 1. any data type. The manual gives the library declaration behind it, with the size in bytes as in-value (RM 8814-8815); loader names measured in D-07. | Makes an unnamed data-element on the stack or in an INTEGER array and gives a pointer of the parameter's type. | `"NEW" type [ "IN" identifier ]` ; arrays: the type, then one index set per dimension **(damaged in the scan)**; the type may be in parentheses | 8765-8824, 8962-8964, 5862-5882 |
| R-109 | OPEN, 11 | i-v void; o-v integer (chs. transferred); 1. integer (file number); 2. bytes (file access code); 3. bytes (file name); 4. bytes (file type) | Opens a file. Detail in RM 9.4. | not given in ch. 7 | 8826-8828, 8984 |
| R-110 | OUTPUT, 11 (formatted) | i-v void; o-v integer (chs. transferred); 1. integer (device number); 2. bytes (format descriptor); 3. specified type | Formatted output. Detail in RM chapter 9. | not given in ch. 7 | 8830-8832, 8985 |
| R-111 | OUTPUT, 11 (random unformatted) | i-v void; o-v integer (chs. transferred); 1. integer (file number); 2. integer (block number); 3. bytes (the output area; the table calls it an input area, D-11) | Random unformatted output. | not given in ch. 7 | 8986 |
| R-112 | PRED, 11 | i-v void; o-v enum. value; 1. enum. ident. | Gives the enumeration value before the one in the parameter. PRED of the first value is unpredictable. | example only: `"PRED" "(" identifier ")"` | 8834-8845, 8987 |
| R-113 | REMOVE, 5 (list form) | i-v record (text: pointer to the record); o-v void; 1. address | Takes a record out of a linked list, from any place in it. | `identifier "REMOVE" identifier ":" identifier` | 8847-8849, 8988, 5994-6057 |
| R-114 | REMOVE, 5 (set form) | i-v data-element; o-v void; 1. set | Takes a member out of a set. | not given in ch. 7 | 8851, 8989 |
| R-115 | SIZE, 11 | i-v void; o-v integer; 1. identifier or data type | Gives the number of bytes of a data-element or of a type. Any type keyword or user type name may be the parameter. | example only: `"SIZE" identifier` | 8853-8855, 8990, 4639-4651 |
| R-116 | SUCC, 11 | i-v void; o-v enum. value; 1. enum. ident. | Gives the enumeration value after the one in the parameter. SUCC of the last value is unpredictable. | example only: `"SUCC" "(" identifier ")"` | 8863-8873, 8991 |
| R-117 | TYPEOF, 11 | i-v void; o-v any data type; 1. a list of identifiers (per the table) | Declares names with the same type as an earlier name. Used in the type position of a declaration. | `"TYPEOF" identifier ":" identifier { "," identifier }` ; BNF: `"TYPEOF" "(" identifier ")"` | 8876-8878, 8992, 4515-4534, 14116-14117 |
| R-118 | MARKSTACK | not stated | Named only as a standard routine that will be removed; users are told not to use it. | not stated | 14705-14707 |

Standard names that are not routines but belong with them:

| Id | Name | What it is | RM |
|----|------|-----------|----|
| R-119 | `ERRCODE` | System variable, INTEGER. Holds the value of the last ERRETURN, or a file-system error code after an I/O standard routine fails. | 8429, 9736 |
| R-120 | `FREE_P` | INTEGER ARRAY POINTER to the free memory after the PLANC library. Must be imported: `IMPORT INTEGER ARRAY POINTER : FREE_P`. Used as the IN area of NEW through IND (RM 5941, damaged in the scan). | 5918-5941 |
| R-121 | storage inside a NEW array | The first use needs `0 =: arr(minindex(arr,1))`. The array holds a free pointer (1 word), a maximum pointer (1 word) and a 15-word management area; each NEW costs two extra words. A DISPOSEd area is reused only for a request of exactly the same size. | 8779-8799 |
| R-122 | INSERT / APPEND / REMOVE errors | They give no error when the record pointer is NIL, nor (REMOVE) when the list is empty. INSERT or APPEND of a record already in a list overwrites its link field without an error. | 6073 |

---

## 2. Program structure

| Id | Rule | Form (grammar shape) | RM |
|----|------|--------------|----|
| M-001 | A complete program needs at least one MODULE, and one MODULE must hold a routine of the special type PROGRAM as the main entry point. | - | 9008-9012, 9077 |
| M-002 | A MODULE is the smallest part of a program that can be compiled on its own. | - | 9016, 9604 |
| M-003 | A module is `MODULE name`, a body, `ENDMODULE`. | `"MODULE" identifier module-body "ENDMODULE"` | 9039-9049 |
| M-004 | A basic module is made of: its name; EXPORT declarations; IMPORT declarations; declarations and TYPE specifications (these are global to all routines in the module, and include the routine declarations); executable statements, if the module needs any (see D-28: measured, none are allowed outside a routine). | - | 9020-9030 |
| M-005 | Order rule, first wording: EXPORT statements must come before all other declarations, but TYPE specifications and IMPORT statements may come before an EXPORT. | - | 9051 |
| M-006 | Order rule, second wording: EXPORT comes right after the MODULE statement. (Disagrees with M-005; see section 6, D-14.) | - | 9141 |
| M-007 | BNF: the module header is `MODULE name` followed by header statements: IMPORT, EXPORT, TYPE specification, CONSTANT. Then come the declaration units: data declarations, the main program, routine declarations. | `module-header = "MODULE" identifier [ header-statement ]` (BNF) | 14528-14553 |
| M-008 | Only names that are global in the module may be exported. Exporting a name that is not declared in the module gives `IDENTIFIER IN EXPORT, BUT NO DECLARATION`. | - | 9057, 9135, 11339-11340 |
| M-009 | The main program is a special routine with its own header. It has no in-value, no out-value and no parameters. It ends with `ENDROUTINE` like any routine. | `"PROGRAM" ":" identifier routine-body "ENDROUTINE"` | 9077-9087, 14520-14526 |
| M-010 | Everything else allowed in a routine is allowed in the main program: declarations, type definitions, nested routines. | - | 9087 |
| M-011 | The main program's name is the entry point the loader uses to start the program. | - | 9085, 9115 |
| M-012 | A PROGRAM routine must hold an INISTACK call. Message: `INISTACK INVOCATION MISSING`. INISTACK must be used at the start of execution to make the current stack. | `"INISTACK" identifier` | 9681, 11416-11417 |
| M-013 | The INISTACK array must be an INTEGER ARRAY with one dimension and lower bound zero, and it must be global or imported. Message: `INVALID ARRAY FOR INISTACK INVOCATION`. | - | 9689, 11439-11440 |
| M-014 | `EXPORT` makes data-elements declared in this module reachable from other modules. Routines are treated like other data-elements here. | `"EXPORT" [ "(" "SYSTEM" ")" ] identifier { "," identifier }` (brackets damaged in the scan; `(SYSTEM)` taken, D-03, QK18) | 9123-9135 |
| M-015 | The qualifier `(SYSTEM)` on EXPORT makes the name reachable only by an IMPORT that also has `(SYSTEM)`. If EXPORT has it, every matching IMPORT must have it. The loader then treats the name like an ALIAS name. | `"EXPORT" "(" "SYSTEM" ")" identifier { "," identifier }` / `"IMPORT" "(" "SYSTEM" ")" declaration { "," declaration }` | 9137, 9177, 7802 |
| M-016 | A family of routines cannot be exported under the name of a predefined standard routine or operator. | - | 9139, 9323, 14603 |
| M-017 | `IMPORT` names data-elements used in this module that another module exports. Each item is written as the same declaration as in the module that owns it. | `"IMPORT" [ "(" ( "SYSTEM" \| "COMMON" ) ")" ] declaration { "," declaration }` (brackets damaged in the scan, D-03) | 9164-9175 |
| M-018 | When declarations of different types are in one IMPORT statement, each declaration must be in parentheses. | `"IMPORT" "(" declaration ")" { "," "(" declaration ")" }` | 9181-9185 |
| M-019 | An imported routine must be written in parentheses, and without the list of formal parameter names. | `"IMPORT" "(" "ROUTINE" in-type "," out-type [ "(" type { "," type } ")" ] ":" identifier [ "ALIAS" string-literal ] ")"` | 9189-9193 |
| M-020 | `(COMMON)` on IMPORT: the names serve only to link to a named FORTRAN COMMON block. | `"IMPORT" "(" "COMMON" ")" type ":" identifier` | 9179, 12885-12905 |
| M-021 | In `$LIBRARY-MODE`, an exported name with ALIAS names carries the ALIAS both on the EXPORT statement and on each routine declaration. Only there may it be a list. | `"EXPORT" identifier "ALIAS" string-literal { "OR" string-literal }` | 11073-11077 |
| M-022 | The normal compile-time checks are done on an imported name inside the importing module, using the type in the IMPORT. | - | 9187 |
| M-023 | The types of a matching EXPORT/IMPORT pair are compared only when both modules are nested inside another module. For separately compiled modules no such check is done. Message: `CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT`. | - | 9187, 9628, 11301-11302 |
| M-024 | A family of routines used only inside its own module needs no ALIAS. | - | 9272 |
| M-025 | A family of routines called from another module needs an ALIAS on each member, the family must be exported, and each member used must be imported. | `"EXPORT" identifier` ; `"ROUTINE" in-type "," out-type [ "(" type { "," type } ")" ] ":" identifier [ "(" identifier { "," identifier } ")" ] "ALIAS" string-literal` | 9325, 7786, 9195, 9606 |
| M-026 | Import form 1: the declared name plus the ALIAS. Calls use the declared name. | `"IMPORT" "(" "ROUTINE" in-type "," out-type ":" identifier "ALIAS" string-literal ")"` | 9351-9369 |
| M-027 | Import form 2: the ALIAS name written as the identifier, no ALIAS clause. Calls use the ALIAS name. | `"IMPORT" "(" "ROUTINE" in-type "," out-type ":" identifier ")"` (the identifier is the ALIAS name) | 9386, 9427-9453 |
| M-028 | Import form 3: a new family name plus the ALIAS. Calls use the new name. | `"IMPORT" "(" "ROUTINE" in-type "," out-type ":" identifier "ALIAS" string-literal ")"` (the identifier is a new name) | 9473, 9501-9520 |
| M-029 | Import form 4: a new name for each member plus the ALIAS. | same as M-028 with different names | 9537, 9565-9584 |
| M-030 | Whichever name the IMPORT uses (declared name or ALIAS name) must be used for all calls in that module. | - | 7786 |
| M-031 | A data declaration may also carry an ALIAS, in the declaring module and in the IMPORT. Seen only in a listing example; no rule text. | `type ":" identifier { "," identifier } "ALIAS" string-literal` (taken, D-42, QH03) | 10911, 10918 |
| M-032 | TYPE specifications and CONSTANT statements may stand before all modules in a file. Names made that way are known in every module of the compilation, separate or nested, without IMPORT. The manual says they are handled like compiler commands. | - | 9608, 9723 |
| M-033 | Modules may be nested to as many levels as the compiler has room for. The limit is the compiler's space; message `TOO MANY LEVELS OF MODULE NESTING`. (UG 9217 gives 16 for the later compiler.) | - | 9610, 11527-11528 |
| M-034 | An inner module reaches data-elements of an outer module only by the normal EXPORT/IMPORT pair, exactly as if it were compiled on its own. | - | 9610, 9717 |
| M-035 | A TYPE or CONSTANT name of an outer module is brought into a nested module by `IMPORT name` - the name only, and with **no** EXPORT in the outer module. | `"IMPORT" identifier` | 9206, 9614-9616, 9719 |
| M-036 | Over several nesting levels, that IMPORT must be repeated at every level between the one that defines the name and the one that uses it. | - | 9614-9616 |
| M-037 | A name that an outer module got by IMPORT must be imported again, with an identical IMPORT statement, in each nested module that uses it. | - | 9721 |
| M-038 | In nested modules, only the innermost module holds routines and code. Two separate nests inside one outer module may each have routines in their own innermost module. The BNF agrees: a compound module's body is modules only. | `compound-module-body = module { module }` (BNF) | 9647, 14555-14560 |
| M-039 | Names made at the outer level of a module by a declaration, a TYPE specification or an IMPORT are known in the whole module. | - | 9715 |
| M-040 | Names global in a module are global to all levels of routines in it. | - | 9028 |
| M-041 | A module that is not ended correctly by `ENDMODULE` gives `ILLEGAL MODULE TERMINATION`. | - | 11375-11376 |
| M-042 | Other import/export messages, given without explanation: `EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE`, `ILLEGAL TO EXPORT THIS IDENTIFIER`, `ILLEGAL TO IMPORT THIS IDENTIFIER`. | - | 11319, 11401-11405 |
| M-043 | Modules joined by ALIAS names can be compiled together in one file or apart. The manual says modules joined by ALIAS names cannot be nested in one module, because the loader must make those links (measured wrong for PLANC-500 G: D-16). | - | 9384, 9460, 9526, 9590 |
| M-044 | Exported and imported names: on the ND-100 (BRF) only the first seven characters count. In NRF (ND-500, MC68000) there is no practical limit, but the compiler still uses only ten. | - | 14719 |
| M-045 | Static data: globals of a basic module; routine locals with READ-only access; data made by NEW inside a global data-element. Dynamic data (on the stack): routine locals that are not READ-only; data made by NEW in a local data-element or on the stack. | - | 9653-9667 |
| M-046 | A static data-element may have an initial value in its declaration, as long as it is not inside a nested routine. Inside a nested routine an initial value is allowed if the data-element is READ only. | `type ":" identifier ":=" start-value` | 9679 |
| M-047 | When a routine returns, all stack space it took is given back. | - | 9691 |
| M-048 | In `$LIBRARY-MODE ON` each outer-level module gets a library mark; the loader loads such a module only when there is an unresolved reference to a name it exports. | - | 11071 |
| M-049 | In `$MODULE-LIBRARY-MODE ON` every routine at the first level of a module becomes its own library module and is exported in library mode. | - | 11093 |
| M-050 | Compiler commands in the source may only stand between statements, not inside a statement and not between continuation lines of one statement. | - | 10569 |
| M-051 | `$SEPARATE-DATA` and `$DEBUG-MODE` must be used outside the outermost module level. Message for a command in the wrong place: `COMMAND NOT PERMITTED WITHIN A MODULE`. | - | 14639, 11298-11299 |

### 2.1 What "MISPLACED STATEMENT" covers

The manual says only that the statement is not legal at that point (RM 11472-11473). It does
**not** say which statements or which points. Measured row by row: D-27.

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
| C-003 | At the terminal, parameters go on the same line, after the name, with blanks and no more than one comma between. Missing parameters are prompted for. | 10555 |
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
| `COMPILE` | `COM` (RM 10906) | `source list object` | terminal (table: Command yes, Source no) | Compiles `source`. `list` = listing file, 0 or left out = no listing. `object` = relocatable output, 0 = none but full check. A space, or more, is needed between the command and the source-file parameter (App. G 10). | source type SYMB then PLNC; list type SYMB; object type BRF (ND-100), NRF (ND-500, MC68000) | 10579-10607, 10490, 14633 |
| `HELP` | - | none | both (table) | Lists all commands with their parameters. | - | 10609-10617, 10489 |
| `EXIT` | - | none | both (table) | Closes all files and returns to SINTRAN. With `$PROG-FILE`, the program is finished (library loaded) at EXIT. | - | 10619-10625, 10657, 10488 |
| `EOF` | - | none | source (text); also ends terminal input for `COMPILE TERMINAL` | Ends reading of the current file. Reading goes on at the next outer INCLUDE level. The end of the source text is end-of-file or `$EOF`. | - | 10627-10633, 10589, 10607, 10523 |
| `PROG-FILE` | - | `file-name` | ND-100 only (text). Table marks unclear. | Names a file that receives an executable program directly from later COMPILE commands. May be given at most once per compiler run. | file type PROG | 10641-10659, 10493 |
| `LOAD` | - | `file-name { "," file-name }` | ND-100 only (text); both (table) | Loads object files or libraries into the program started with PROG-FILE. | file type BRF | 10661-10671, 10492 |
| `DEFINE` | - | `entry-name,value,mode` | ND-100 only (text); terminal (table) | Defines an entry point in the loader table. `*` as name = use the current address as next load address; `?` = print undefined entries; blank = print defined entries. `value` is an octal load address. `mode` is `P` (program) or `D` (data). | - | 10685-10693, 10491 |
| `INCLUDE` | - | `filename` (file name or unit number; cannot be left out) | source | Switches reading to the named file until a `$EOF`; then the file is closed and reading goes on after the `$INCLUDE`. Included files may include others; at most 16 unfinished includes at one time. | file type SYMB | 10695-10711, 10522, 11539 |
| `CONSTANT` | - | `identifier "=" const-expr { "," identifier "=" const-expr }` (the normal CONSTANT statement) | both (table) | Sets a compile-time constant from outside the source text, before the outermost module, so that `$IF` can test it. | - | 10719-10729, 10526 |
| `KILL` | - | `identifier { "," identifier }` | both (table) | Removes constants set with `$CONSTANT`, so they can be set again. | - | 10721-10729, 10525 |
| `IF` ... `$THEN` (table name: IF-THEN) | - | `expression "$THEN"` | source | Starts a conditional group. The expression must give TRUE or FALSE. It may hold literals and constant names with any PLANC operator. | - | 10731-10763, 10527 |
| `ELSIF` ... `$THEN` | - | `expression "$THEN"` | source | Next test of the group. Zero or more allowed. | - | 10738, 10759, 10528 |
| `ELSE` | - | none | source | Taken when all tests are FALSE. May be left out. | - | 10740, 10759, 10529 |
| `ENDIF` | - | none | source | Ends the group. | - | 10742, 10530 |
| `MACRO` | - | `identifier [ "(" identifier { "," identifier } ")" ]` | source (table: second half, unclear) | Starts a macro definition. | - | 10790-10822, 10531 |
| `ENDMACRO` | - | none | source | Ends a macro definition. A stray one gives `MISPLACED $ENDMACRO COMMAND`. | - | 10799, 11469, 10532 |
| `CROSS-REFERENCE` | - | `filename` (work file on mass storage) | both (table) | Lists all identifiers with the line numbers where they are used, after the source listing. On a compiler running on an ND-100 only eight characters count in this listing. Must not be used with LINKAGE-REFERENCE in one compile. | file type XREF | 10852-10864, 10944-10956, 14717 |
| `CALL-HIERARCHY` | - | `ON` / `OFF` | both (table) | Lists the routine call hierarchy after the source listing and before the cross-reference. | OFF | 10866-10878 |
| `LINKAGE-REFERENCE` | `link-ref` / `lin-ref` (RM 10906-10907) | `file-name` (work file) | both (table); the example gives it as line 1 of the source | Makes a sorted list of all exported/imported items of the outermost module level. A module that exports the item is marked `*`. Given before COMPILE commands it makes the compiler return to command mode after each compile. | - | 10890-10956 |
| `LIST` | - | `ON` / `OFF` | both (table) | ON: source lines go to the list file. OFF: they do not. | ON | 10958-10968 |
| `EJECT` | - | none | both (table) | Puts a form feed in the list file. | - | 10970-10974 |
| `LINE-BIAS` | - | `line-number` | both (table) | Changes the line numbers printed in the listing: the number to go on counting from (measured: D-49). UG: affects the number of the next line in the list file or in the debug information. | - | 10976-10982; UG 8885-8893 |
| `SEPARATE-DATA` | - | `ON` / `OFF` | ND-100 run-time option; must be outside the outermost module (App. G 13) | Code and data are made for separate memory areas (two-bank program). | OFF | 10984-10996, 14639 |
| `ND100-EXTENDED` | - | `ON` / `OFF` | ND-100 run-time option | Lets the compiler use the extra instructions of the ND-100/CE (the RM's name; UG: ND-100/CXE). UG: same as `$CPU-EXTENSION 2`. | OFF | 10998-11015; UG 9268-9273 |
| `OPTION` | - | `option-name ON` / `option-name OFF` | both (table) | Switches one option on or off. See 3.3. | per option | 11017-11037, 11202-11227 |
| `REAL-PRECISION` | `$REAL 7`, `$REAL 10` (RM 11049) | `number` (significant digits) | both (table) | Changes the number of significant digits of REAL. 7 forces 32-bit floating point code, 10 forces 48-bit. | not stated | 11039-11049 |
| `LIBRARY-MODE` | - | `ON` / `OFF` | both (table) | ON puts a BRF or NRF library mark before each outer-level module. OFF: no marks, the loader loads the module in any case. | OFF | 11051-11081 |
| `MODULE-LIBRARY-MODE` | UG: `MOD-LIB`, `MOD--MODE`, `MO` | `ON` / `OFF` | both (table) | ON: every first-level routine in a module becomes its own library module, exported in library mode. Message `ILLEGAL COMMAND IN MODULE-LIBRARY-MODE` exists with no explanation. | not stated in RM | 11083-11093, 11354; UG 5264 |
| `DEBUG-MODE` | - | `ON` / `OFF` | both (table); must be outside the outermost module (App. G 13) | Makes the compiler put out information for the Symbolic Debugger. Message `ILLEGAL COMMAND IN DEBUG-MODE` exists with no explanation. | OFF | 11095-11119, 14639, 11351 |
| `*` (written `$*`) | - | the rest of the line: assembly instructions, several separated by `;` | source | Inline assembly for the target machine. See 3.5. | - | 11121-11154, 10533 |
| `DATE` | - | none | source, inside a declaration | Gives the compile date as a string `month dd, 19yy`. A blank must come before the `$`. | - | 11166-11178, 10521 |
| `TARGET-MACHINE` | `$Ta-Ma` (RM 11192) | none (the syntax line prints `$TARGET-MACHINE CPU-type`; `CPU-type` is the value given back) | source, inside an expression | Gives an integer for the CPU the compiler makes code for: 100, 500 or 68000. It needs a blank or a special character in front and a space after. | - | 11180-11194, 10524 |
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

Form: `"$OPTION" option-name ( "ON" | "OFF" )` (RM 11207-11213).

| Option | What it does | Default | CPU | RM |
|--------|--------------|---------|-----|----|
| `HELP` | Listed as an option with no description in the RM. UG: lists the options and their values. | - | not stated | 11218; UG 8311-8316 |
| `SQUEEZE` | The compiler tries to make the code as small (and, RM 11017, as fast) as it can. `SQUEEZE OPTION GENERATES INCORRECT CODE FOR THIS ROUTINE` (ND-100 only) asks for it to be switched off for that routine. | OFF | section title says ND-100 | 11017-11025, 11220-11221, 11518-11519 |
| `ARRAY-INDEX-CHECK` | Every array element access is checked, at compile time or at run time. May be switched on and off at several places in a program. With it on, a subarray with bounds outside the original array gives no warning and wrong checks afterwards (App. G 22). | OFF | section title says ND-100 | 11027-11037, 11223-11224, 14677 |
| `BOOLEAN2-ENUMERATION2` | Makes the ND-500 and MC68000 compilers use two bytes for BOOLEAN and ENUMERATION variables, the same size as on the ND-100. | not stated | ND-500, MC68000 | 11226-11227 |

### 3.4 Conditional compilation and macros

| Id | Rule | RM |
|----|------|----|
| C-010 | Form: `"$IF" expression "$THEN" { line } { "$ELSIF" expression "$THEN" { line } } [ "$ELSE" { line } ] "$ENDIF"`. The lines may be PLANC statements or compiler commands. | 10735-10743 |
| C-011 | Only the lines after the first test that is TRUE (or after `$ELSE` when all are FALSE), up to the next command of the group, are compiled. The other lines are listed without line numbers and otherwise ignored. | 10761 |
| C-012 | `$IF` groups may be nested to 11 levels. A wrong group gives `ILLEGAL CONSTRUCTION OF $IF-$ENDIF COMMAND`; a bad test gives `INVALID CONDITIONAL EXPRESSION`; a test that is not constant gives `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME`. | 10763, 11357, 11445, 11543 |
| C-013 | Every group that starts inside included text must end before that include ends. | 10765 |
| C-014 | The test may use names from a normal `CONSTANT` statement, not only from `$CONSTANT`. | 10770-10779 |
| C-015 | `$ENDIF` given as a macro call parameter needs a space, or more, after it. | 14669 |
| C-016 | Macro definition: `"$MACRO" identifier [ "(" identifier { "," identifier } ")" ] macro-body "$ENDMACRO"`. The syntax line at RM 10797 has damaged brackets (D-03). | 10794-10808 |
| C-017 | The macro name and the formal parameter names follow the rules for PLANC identifiers. A parameter name that clashes with an earlier declaration gives `ILLEGAL FORMAL PARAMETER IN MACRO`. | 10810-10812, 11369-11370 |
| C-018 | In the body, a formal parameter is used by writing its name between double quotes: `"param1"`. The double quote may not be used for anything else in the body. A wrong use gives `ILLEGAL PARAMETER REFERENCE IN MACRO BODY`. | 10812, 11389-11390 |
| C-019 | The body is text. It is put out unchanged except for the parameters. It may hold compiler commands (for example `$IF...$ENDIF`); these are carried out when the macro is expanded, before the result is compiled. | 10814 |
| C-020 | A macro definition may not hold another `$MACRO`. Message: `ILLEGAL NESTED MACRO DEFINITION`. | 10814, 11386 |
| C-021 | A macro is called by writing its name in the source, with the actual parameters in parentheses. The wrong number of parameters gives `INVALID PARAMETER LIST`. | 10836-10848, 11451-11452 |
| C-022 | An actual parameter is any text without `,` `)` or `"`. If a comma or a right parenthesis is needed, the whole actual parameter must be put between double quotes. | 10834 |
| C-023 | A macro body may call macros, and a macro may call itself. Too deep nesting gives `TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS`; no room gives `INSUFFICIENT BUFFER SPACE FOR COMPILER`. No depth number is stated. | 10850, 11425, 11539 |
| C-024 | The manual's example (RM 10818-10848) shows a two-parameter macro whose body joins its two parameters with no space, so that the calls build the type words of declarations. | 10818-10848 |

### 3.5 Inline assembly `$*`

| Id | Rule | RM |
|----|------|----|
| C-030 | An assembly line starts with `$` followed by `*`. Several instructions on one line are separated by `;`. | 11125 |
| C-031 | The inline assemblers are mostly (the manual says 90 to 95 percent) like MAC (ND-100), the ND-500 assembler and the MC68000 assembler. Differences: a number may be given in place of an instruction mnemonic; the compiler fills in the addressing mode for names declared in the PLANC program. | 11127-11130 |
| C-032 | PLANC variables and labels may be operands. They must be written without base registers or indirection; the compiler adds those. | 11142 |
| C-033 | Record components cannot be reached with dot notation in assembly. | 11132 |
| C-034 | A PLANC name may clash with an assembler mnemonic (example: `I` for indirection on the ND-100). | 11144 |
| C-035 | The manual gives one example line for each of ND-100, ND-500 and MC68000. | 11152-11154 |
| C-036 | Some newer MAC mnemonics are missing from the ND-100 inline assembler; they can be given as CONSTANTs (list in section 4, item 29). | 11146, 14737-14756 |

---

## 4. Restrictions (Appendix G)

Appendix G numbers items 1 to 29 (RM 14589-14756). "CPU" is the machine the manual names for
the item; "all" means the manual names none.

| No. | Restriction | CPU | RM |
|-----|-------------|-----|----|
| 1 | A semicolon may end a statement with a MACRO call, an INLINE routine call or a `$INCLUDE` command; nothing else may come after that semicolon. | all | 14591 |
| 2 | IND cannot have as parameter a pointer to a routine that has an in-value. | all | 14593 |
| 3 | If ADDR has a routine as parameter, the parameter must not be in parentheses. | all | 14595 |
| 4 | ADDR of a routine with an out-value gives the address of the routine, not its out-value. | all | 14597 |
| 5 | In a routine declared STANDARD, MININDEX, MAXINDEX and IN cannot take one of the routine's formal parameters. The compiler does not detect this. | all | 14599 |
| 6 | ON OVERFLOW does not detect overflow of unsigned integers. | all | 14601 |
| 7 | A family of routines cannot be exported under the name of a predefined standard routine or operator. | all | 14603 |
| 8 | `TYPE A=RECORD ... ENDRECORD` followed by `TYPE B=A` is illegal, but the compiler gives no error. | all | 14605-14611 |
| 9 | Members of a routine family must have parameters of different types; the same type with a different access mode gives a compile error. | all | 14613-14631 |
| 10 | `$COMPILE` needs a space, or more, before its source-file parameter. | all | 14633 |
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
| 29 | The ND-100 inline assembler and disassembler lack these mnemonics; the manual gives them as a list of CONSTANT values to use instead (some values damaged in the scan, see D-44). The opcode values themselves are in the ND-100 instruction set, not taken from here. | ND-100 | 14737-14756 |

Limits stated outside Appendix G that belong here:

| Limit | Value | CPU | RM |
|-------|-------|-----|----|
| Unfinished `$INCLUDE` levels | 16 | all | 10705 |
| `$IF` nesting | 11 levels | all | 10763 |
| `$PROG-FILE` commands per compiler run | 1 | ND-100 | 10659 |
| Module nesting | limited by compiler space (UG: 16) | all | 9610, 11527; UG 9217 |
| Routine nesting | no limit stated | all | 7804 |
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

Each item says, in our words, what the manual shows and why it cannot be trusted or does not
decide the case. For a settled item the probe result is the rule; "Was" says in short what
the manual left open.

### 6.1 Scan damage seen in these chapters

| Id | What | Where |
|----|------|-------|
| D-01 | **Settled (probe) (QM26, PLANC-500 G and PLANC-100 F):** `5 :: a` and `10 := b` as statements each give WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX "::" / ":=": only `=:` stores, so every damaged form is printing damage for `=:`. Was: the store operator is printed as `::`, `:=` or `:` in many examples (RM 7757, 7759, 7762, 7873, 7889, 8018, 8028, 8097, 8630-8631, 8842-8843, 8871, 9108, 5899, 5902, 6052, 6675, 6694, 2999, 3116, 3117). `:=` is also the real start-value sign in declarations (RM 8103), so the manual cannot be used to tell the two apart. |
| D-02 | **Settled (probe) (QE13, QM27, PLANC-500 G and PLANC-100 F):** `4 =: a[2]` is ILLEGAL SYNTAX "[" (QE13); `4 =: v{2}` is ILLEGAL SYNTAX, the message printing "[" (QM27). Only round brackets are taken; the damaged forms are printing damage. Was: round brackets are printed as square or curly ones in many places (RM 8229, 8241, 8259, 9228, 9242, 9252, 8025, 10423, 5941, 5954, 4631, 5876). |
| D-03 | **Settled (QJ05, QK17, QK18, QK19):** `IMPORT (SYSTEM) INTEGER : ss` is taken with no message and links (QK17); `EXPORT (SYSTEM) xs` is taken and the program runs (QK18); `EXPORT (COMMON) xs` is refused: ERROR ILLEGAL SYNTAX ")", NOT PREVIOUSLY DECLARED "XS" and five more (QK19). `IMPORT (COMMON)` is taken (QJ05). So round brackets, and EXPORT has SYSTEM only. The same on both compilers. Ours differs on QK19: BUGS.md B12. Was: the syntax lines for EXPORT, IMPORT and $MACRO (RM 9130, 9168, 10797) print brackets that cannot be told apart from the "may be left out" mark; the text uses round brackets (9137, 9177-9179); the only real example is an IMPORT (COMMON) (12899); the BNF gives both SYSTEM and COMMON to both statements (14540-14543); no `(SYSTEM)` example exists in the RM. |
| D-04 | **Settled (QK20-QK26):** with `ROUTINE INTEGER,INTEGER : <name>` and `5 <name> =: n`: `^^` (QK22), `\` (QK23), `[]` (QK24) and `!"` (QK26) are names and the program prints 6; `&&` gives ERROR ILLEGAL CHARACTER at the heading and the call (QK20); `@@` (QK21) and `##` (QK25) give IDENTIFIER ALREADY SPECIFIED/DECLARED ":" and more. So `[ ]` are real, and `&`, `@`, `#` are not in the set. The same on both compilers. Which character the unreadable one in the list stands for not found. Ours differs on QK20, QK21, QK25: BUGS.md B12. Was: the list of special characters for routine names (RM 7722) holds one character that is not ASCII, and square brackets that may be damage. |
| D-05 | **Settled (probe) (QK05, QK06, QK07, QK08, QL07):** `INITSTACK`, `INSTACK` (QK06, QK07; no summary line), `ENDROUTIN` (ILLEGAL SYNTAX "ENDROUTIN", MISPLACED STATEMENT "ENDMODULE", no summary line, QK08) and `ERRRETURN` (QK05) are not words. With a blank, `BIT POSITION(r.b) =: n` gives EXPECTS "(" ILLEGAL SYNTAX "POSITION" and ILLEGAL SYNTAX "POSITION", and `MONITOR CALL(2B, 1, 65)` gives ILLEGAL SYNTAX "MONITOR" (QL07, PLANC-500 G and PLANC-100 F): only the underscore forms are words. Was: examples and running text misspell keywords (RM 9363, 9446, 9514, 2980, 9370, 7812), and three headings drop the underscore (8636, 8640, 8745). |
| D-06 | **Settled (scan damage, QM31, PLANC-500 G and PLANC-100 F):** `fp1 > 0.O` gives ILLEGAL CHARACTER and EXPECTS "THEN" ILLEGAL SYNTAX "END OF STATEMENT"; `OB =: n` gives ILLEGAL SYNTAX "OB": `0.0` and `0B` were meant. The name mix-ups (`l`/`1`, `rl`/`r1`) are text only. Was: digit and letter mix-ups in examples and in the mnemonic list (RM 8028, 8064, 8027, 14745-14753, 8049-8053, 9300-9306). |
| D-07 | **Settled (probe) (QM10, QH17):** the loader names the compilers write, read from the objects: on PLANC-500 G `NEW (INTEGER) IN heap` calls `#NEW` (QH17), `NEW (INTEGER)` with no IN calls `#DEMAND` and DISPOSE calls `#DISPOSE` (QM10, NRF); on PLANC-100 F the same three are `5NEW`, `5DEMAND` and `5DISPOS` (BRF REF entries, seven characters). Both programs link against the real libraries and run (print 7); PLANC-LIB.NRF holds the strings `#NEW` and `#DISPOSE`. So the manual's DISPOSE names are right (the ND-100 one cut to seven characters by BRF), and its NEW names are damage for `5NEW` and `#NEW`. Was: the ALIAS names of NEW and DISPOSE printed in the manual (RM 8670, 8815) look damaged. |
| D-08 | **Settled (scan damage, QR25, QN17):** an arrow stands in front of two example calls of `triple` (RM 8387-8389); it is no part of the language: the in-value form `2 triple` is the one measured in D-17 (QR25), and the call `triple(3+5)` of the same example is ERROR INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE (QN17, D-50 of section 5). |
| D-09 | **Settled (probe) (QM28, QO07, CMD02):** `$SEPARATE-DATA ON` before the MODULE is taken by PLANC-500 G with no message and the program runs (prints 1, QM28). `$LOAD` alone on the first line: PLANC-500 G gives ERROR INVALID COMMAND (QO07); PLANC-100 F answers NO SUCH FILE NAME on the terminal and stops after 2 lines with 0 diagnostics (QO07, compile log). `$ND100-EXTENDED ON` is INVALID COMMAND on G and taken on F (CMD02, docs/measurements/commands-2026-10-12.md). So the table's marks for ND-500 are wrong for LOAD and ND100-EXTENDED; the text is right. Ours on F differs for QO07: BUGS.md B19. Was: the command table (RM 10486-10533) cannot be trusted column by column: it marks ND-100-only commands as valid everywhere (against 10643, 10984), shifts marks, and joins two columns in its second half. |
| D-10 | **Settled (scan damage, text only):** pages lost in the scan; no probe can bring them back. The messages the real compilers print are collected from the probes in docs/real-compiler-faults.md and the message table instead. Was: RM page 243 (10451) and page 331 (14019) could not be read, and the first page of Appendix B (RM 11241-11277) holds text that is not from the manual; the messages on that page are lost. |
| D-11 | **Settled (probe) (QM29, QO08, FI03):** with `ENUMERATION (red, blue, green)` and c = blue, `SUCC(c) = green` is TRUE and `SUCC(c) = red` is not (prints 1): SUCC gives the next value; the table's wording is a slip (QM29, both compilers). OPEN gives no value: `OPEN(f,'W','QO08X','DATA') =: n` is ERROR ILLEGAL DATA TYPE "OPEN" on PLANC-500 G and PLANC-100 F (QO08), so the table's INTEGER out-value is wrong. `FILESIZE(f) =: fsize` into an INTEGER4 is taken with no message (FI03). The random OUTPUT "input area" is a word slip in the text, nothing to measure. Ours takes QO08 with no message: BUGS.md B20. Was: the standard-routine table (RM 8888-8992) has flattened cells and slips: SUCC described as the value before (8991), random OUTPUT's area called an input area (8986), OPEN's out-value differs from the UG (8984; UG 9432-9437), FILESIZE's type differs from the UG (10423; UG 8130). |
| D-12 | **Settled (QN14, PLANC-500 G and PLANC-100 F):** the example of RM 8326 run as written: `twice(3*2*4)` gives 48, so the 22 printed beside it is wrong (D-50 of section 5). |
| D-13 | **Settled (probe) (QM30, PLANC-500 G and PLANC-100 F):** `PROGRAM main` without the colon gives ERROR EXPECTS ":" ILLEGAL SYNTAX "MAIN": the colon is needed, 9699 is damage. The routines with no ENDROUTINE are text only. Was: some example routines lack ENDROUTINE or body lines (RM 8127-8130), and one PROGRAM heading lacks the colon (9699) that the form has (9080). |

### 6.2 Passages that disagree

| Id | What | Where |
|----|------|-------|
| D-14 | **Settled (QR26, QR27, QR20, QF22, QF23, QF33):** TYPE then EXPORT before any data declaration is taken (QR26); IMPORT then EXPORT is taken (QF23); two EXPORT statements in a row are taken (QF33). EXPORT after a data declaration is MISPLACED STATEMENT "EXPORT" (QR27, QR20); EXPORT after a routine is MISPLACED STATEMENT "EXPORT" and ILLEGAL SYNTAX "R1" (QF22). Was: **Where EXPORT may stand.** RM 9051 lets TYPE and IMPORT come before EXPORT; RM 9141 wants EXPORT right after MODULE; examples have TYPE and IMPORT first (8219-8222, 10909-10910); the UG allows any order of header statements (UG 9147-9154). |
| D-15 | **Settled (QR17):** a nested MODULE after a routine of the outer module is MISPLACED STATEMENT "MODULE", followed by seven more messages. Was: **Routines in a module that has nested modules.** RM 9647 and the BNF (14558) allow routines only in the innermost module; the manual's own example (8216-8272) has routines before a nested module. |
| D-16 | **Settled (probe) (QL20, QL21):** two modules nested in one, the first exporting `ROUTINE VOID,VOID : r1 ALIAS 'XRONE'` and the second importing and calling it, compile with no message, link and run (prints 7). Two nested modules each with their own routine under the SAME ALIAS 'XSAME' also compile, link with no linker message and each call reaches its own routine (prints 7 8). So nesting with ALIAS is allowed; 9460 is wrong for PLANC-500 G. A nested module after a data declaration of the outer one gives MISPLACED STATEMENT "MODULE" (QL18, QL19). Was: **ALIAS and nesting.** RM 9384 says nesting makes ALIAS names unneeded; RM 9460, 9526, 9590 say modules joined by ALIAS cannot be nested. |
| D-17 | **Settled (QR25):** `2 + 5 inc + 3` gives 11 for `inc` = `@ + 1`: the in-value is the one operand before the name, as for a priority-11 operator. Was: **What the in-value is.** RM 7953 says an identifier; examples use literals (9304-9308) and a bracketed expression (7995); another example (8019-8020) fits the priority-11 operator rule. |
| D-18 | **Settled (QR01):** two PROGRAM routines in one module are taken with no message. Was: **Number of PROGRAM routines.** RM 9012 asks for at least one, RM 9077 for one; the UG for exactly one per loaded program (UG 9209). |
| D-19 | **Settled (QF24):** a routine type as a parameter, `ROUTINE VOID,VOID (ROUTINE VOID,VOID) : r(f)`, is INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ "", then ILLEGAL SYNTAX "(" and ILLEGAL SYNTAX "F" on the same line, and ILLEGAL DATA TYPE "R" at the call. Was: **Routine as parameter.** The message list forbids it (RM 11454-11455); Appendix G 23 iii speaks of passing an inner routine as a parameter (14697). |
| D-20 | **Settled (QR10):** a CONSTANT as the second parameter of MAXINDEX and MININDEX is taken (prints 7 and 2 for `a1(2:7)`). Was: the text asks for an integer literal only (RM 8727, 8743); the table also allows a constant (8953, 8957); the UG makes it optional for one dimension (UG 9074-9082). |
| D-21 | **Settled (BE19, QH04, QH17):** the source forms are `DISPOSE q` (BE19 runs it) and `NEW type IN area =: q`; `NEW (INTEGER) IN heap =: q` with the type in brackets is taken too and the program prints the stored 7 (QH17). `q DISPOSE` is refused: ERROR ILLEGAL SYNTAX "END OF STATEMENT" on that line (QH04). Ours differs on QH04: BUGS.md B12. Was: **DISPOSE and NEW shape.** The library declarations the manual gives (RM 8669, 8814) do not match the source forms it shows (5911, 8774) or the table (8962): they describe the library routines behind the source forms. |
| D-22 | **Settled (QD09, QD10):** both `TYPEOF i2 : a1, a2` and `TYPEOF(i2) : a1` are taken (declarations.md X-15). Was: the text form has no brackets (RM 4518, 4531), the BNF has them (14117), the table calls the parameter a list (8992). |
| D-23 | **Settled (QR32, QK13, QK14):** a full parameter type with two access words, `(INTEGER ARRAY READ WRITE)`, is taken and the routine stores into the caller's array. ALIAS in a routine heading is taken with no message and the routine runs: `ROUTINE VOID,VOID : r1 ALIAS 'XR1'` (QK13) and after the parameter list, `ROUTINE VOID,VOID (INTEGER) : r2(v) ALIAS 'XR2'` (QK14). Was: the BNF allows only type names and one access word in a routine type (RM 14450-14459) and no ALIAS (14467); the text and examples use full types, two access words (8669, 3023) and ALIAS (7687). |
| D-24 | **Settled (QG17, QG18, QH05, QH06, QH10):** `ROUTINE STANDARD REFERENCE VOID,INTEGER (INTEGER) : f(x)` and the same with `REFERENCE STANDARD` are both taken with no message, and `f(4)` gives 5 in both (QG17, QG18). `INLINE STANDARD` and `STANDARD INLINE` are both taken with no message (QH05, QH06); the program then stops in nd500x with an MMU trap at address 4, so what it prints is not measured. `INLINE SPECIAL` gives WARNING TEMPORARY STACK SPACE REQUIRED on the line of the call `f(4) =: n` (QH10). So the order of the words does not matter and these mixes are taken. Ours differs on QH10: BUGS.md B12. Was: **Modifiers.** The header form allows several (RM 7685), the BNF one fixed order (14446); which mixes are legal is not stated. |
| D-25 | **Settled (QR28, QE14):** an unused out-value of a user routine (`rv` alone) gives no message (QR28); EXPRESSION DOES NOT STORE A VALUE is a warning given for an expression that stores and calls nothing, such as `a + b` (QE14). Was: Appendix G 17 says no warning (RM 14649); the message exists with no explanation (11322). |
| D-26 | **Settled (QR18):** lines skipped by `$IF` are counted: an error on source line 10 after a skipped block is reported as line 10. Was: the RM says skipped lines are listed without numbers (10761); the UG says the numbers go on counting (UG 7543). |
| D-27 | **Settled (probe) (QR27, QR17, QR30, QR01, QM01-QM09; PLANC-500 G and PLANC-100 F unless named):** each row of 2.1: EXPORT after a data declaration: MISPLACED STATEMENT "EXPORT" (QR27). A data declaration before the first MODULE: PLANC-100 F gives MISPLACED STATEMENT "MODULE" on the MODULE line; PLANC-500 G ends with no message and no summary line, nd500x showing an MMU trap at address 0 (QM01). A routine before a nested module: MISPLACED STATEMENT "MODULE" (QR17). A statement at module level: MISPLACED STATEMENT "" (QR30). A declaration after the first statement: NOT this message - ILLEGAL SYNTAX ":", then ILLEGAL OPERAND FOR STORE OPERATOR "Y" and ILLEGAL SYNTAX "Y" at the later uses (QM02). IMPORT and EXPORT inside the PROGRAM routine: MISPLACED STATEMENT "IMPORT" / "EXPORT" (QM03, QM04). Two PROGRAM routines: no message (QR01). A PROGRAM inside a routine: G gives WARNING ILLEGAL SYNTAX "INNER" at the heading, both give MISPLACED STATEMENT "INISTACK" on the next line (QM05). ENDROUTINE with no routine open: MISPLACED STATEMENT "ENDROUTINE" (QM06). ENDMODULE with no module open: MISPLACED STATEMENT "ENDMODULE", then no summary line (QM07). A `$CONSTANT` line inside an OUTPUT call that spans lines: not this message - the line end ends the statement, ILLEGAL SYNTAX "END OF STATEMENT" on the first line, WARNING EXPRESSION DOES NOT STORE A VALUE and ILLEGAL SYNTAX ")" on the `a)` line (QM08). `$ENDMACRO` with no macro open: MISPLACED ENDMACRO COMMAND (QM09). Was: **`MISPLACED STATEMENT`.** The manual never says what triggers it (RM 11472-11473). |
| D-28 | **Settled (QR30):** an executable statement at the module level (`1 =: a` before PROGRAM) is MISPLACED STATEMENT "": the BNF is right, a module holds no statements outside a routine. Was: RM 9030 lists executable statements as a part of a basic module; the BNF's module body has declaration units only (14549-14553). |
| D-29 | **Settled (PRE03, QF25, QK30):** `$TARGET-MACHINE =: a`, `$TA-MA` inside an OUTPUT call and `$IF $TARGET-MACHINE = 500` are taken (PRE03); `BYTES READ : d := $DATE` is taken and d has bounds 0 to 16 (QF25). `$ENDIF` as a macro parameter, `mm($ENDIF)`, gives WARNING INVALID PARAMETER LIST and ERROR ILLEGAL CHARACTER (PLANC-100 F adds ILLEGAL SYNTAX "END OF STATEMENT"), QK30. Ours differs: BUGS.md B12. Was: RM 10569 allows commands only between statements, while `$DATE` and `$TARGET-MACHINE` are shown inside expressions (11174, 11192) and `$ENDIF` as a macro parameter (14669). |
| D-30 | **Settled (probe) (PRE07, PRE09, PRE11, QO09, QO16):** an included file that ends without `$EOF` ends the whole source: what follows the `$INCLUDE` line in the including file is not compiled (PRE09, PRE11). If the module is not complete there, PLANC-500 G says ILLEGAL MODULE TERMINATION, not as a `*** ERROR` line, and gives no summary line (PRE07, QO09; in QO09 the listing still shows the next line of the including file, but ENDROUTINE and ENDMODULE are never read). PLANC-100 F waits for terminal input at that point (QO09). With `$EOF` as the last line of the included file, reading goes back to the including file (QO16, prints 1 2, both compilers). Ours: the same (QO16 equal on both; QO09 ILLEGAL MODULE TERMINATION). docs/measurements/frontend-2026-10-12.md section 7. Was: RM 10705 says reading goes on until `$EOF`; RM 10607 says end of file or `$EOF` ends the source. Whether an include file without `$EOF` is accepted is not settled by the RM (the UG says end of file is enough, UG 8550). Manual, not measured. |
| D-31 | **Settled (QL04, QL05, QL09-QL12, QM16, QM17, QO10, QP02-QP10, QP17, QP18; PLANC-500 G and PLANC-100 F):** `$mac` and `$MA` open a macro and `$endm` closes one (small letters and cut names taken). `$EN-MA` does NOT close a macro: like a `$MACRO` with no `$ENDMACRO` at all (QL09) the compiler then ends with no message and no summary line (QL05, QL11). `$CONS kk = 3` is `$CONSTANT` (prints 3, QM16); `$C kk = 3` is ERROR AMBIGUOUS COMMAND (QM17). `$KI kk` and `$K kk` are `$KILL` (QO10, QP04: prints 4). `$EO` is `$EOF` (ILLEGAL MODULE TERMINATION where it stands inside the module, QP02); `$E` is AMBIGUOUS COMMAND (QP03). `$INC` and `$IN` are `$INCLUDE` (QP08, QP09: print 1 2), and so is `$I`: `$I FALSE $THEN` looks for a file FALSE and the compile does not end (QP06). The `$IF` words are not cut: `$TH` (QP10), `$ENDI` and `$ELS` after a TRUE `$IF` (QP17, QP18) give ERROR INVALID COMMAND; inside a FALSE `$IF` a cut word is passed over with no message, so `$ENDI` there leaves the `$IF` open: G ends with no summary line, F does not come back (QP05), and `$ELS` is no `$ELSE` (QP07 prints only 3). Not measured: the listing and load commands (LIST, EJECT, LINE-BIAS, CROSS-REFERENCE and the like), whose effect is not in a probe's messages or output, and the commands typed to the compiler (COMPILE, EXIT, HELP, DEFINE), which the oracle scripts type in full. Ours differs in QP02, QP06, QP10, QP17, QP18 (BUGS.md B22). Was: the RM's examples cut command names and use small letters (RM 10906-10907, 11049, 11192), but the shortest unique form of each command is nowhere listed. |

### 6.3 Things the manual does not say but a parser or checker must decide

| Id | Question | Nearest text |
|----|----------|--------------|
| D-32 | **Settled (QR22):** `f 4 + 1` gives 41 for `f(x) = x*10`: the single parameter is one operand, `4`. Was: how far a single parameter without brackets reaches is not stated (an example at RM 8267 fits one operand). | 7993 |
| D-33 | **Settled (QR23, QR24):** `4 rv` with a VOID in-value is ILLEGAL DATA TYPE "RV" (QR23); `a =: rtn` with an INTEGER in-value is taken and leaves a unchanged (QR24). Was: the manual describes a store before a call only for a routine with in-value and out-value (RM 7999); the BNF hints that a call with no in-value may follow a store (14324). | 7999-8005, 14320-14324 |
| D-34 | **Settled (QH11, QH12, QJ08, QK16):** with `ROUTINE INTEGER,INTEGER : +++`, `5 +++ =:n` gives 6 (QH12), but `5 +++=:n` reads `+++=:` as one name: WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "+++=:" (QH11). So a blank must follow a name of special characters when a special character comes next. `ROUTINE INTEGER,INTEGER : +++?` reads `+++?` as one name: the next lines are listed under the routine `+++?`, `PROGRAM : main` there is WARNING ILLEGAL SYNTAX "MAIN", and the compile ends with no summary line (QJ08). `EXPORT +! , *!` before the two routines is taken; `5 +! =: n` gives 6, `5 *! =: n` gives 10 (QK16). Was: the special-character set holds characters that also make up `?`, store operators and the macro-parameter mark (10812); the manual asks for a blank before such a name, not after. | 7720-7730 |
| D-35 | **Settled (QR19):** a routine predeclared `VOID,VOID` and declared later `VOID,INTEGER` gives no message for the heading; `1 RETURN` in it is ILLEGAL DATA TYPE "RETURN", so the predeclared types are kept. Was: whether the real declaration must repeat the types, whether a predeclaration may carry ALIAS or parameter names, and whether a PROGRAM may be predeclared (UG 9830 says yes) are not stated; the BNF allows a list (14480). | 7656, 14478-14480 |
| D-36 | **Settled (QR03):** a declaration after an executable statement is refused: ILLEGAL SYNTAX ":" on it and ILLEGAL OPERAND FOR STORE OPERATOR "K" on the next use. Was: the BNF puts declarations first (RM 14483); an example puts a nested routine before local data (9097-9104). | 14483 |
| D-37 | **Settled (QR04, QR05):** a local with the name of a module global is WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "G"; two sibling routines may use the same local name. Was: RM 8593 forbids a local name that repeats a name in scope; which names that covers and the message are not stated. | 8593, 11336 |
| D-38 | **Settled (QR12, QR13, QR15):** `5 =: @` is ILLEGAL DATA TYPE "@"; `5 =: v` into a default (READ) parameter is ILLEGAL DATA TYPE "V". Was: the RM does not say whether `@` may be a store target, nor what a store to a READ parameter gives. | 7867, 8293 |
| D-39 | **Settled (QR06, QR07):** `5 RETURN` in a VOID-out routine and a bare `RETURN` in an INTEGER-out routine are both ILLEGAL DATA TYPE "RETURN". Was: messages not stated; only "at least one RETURN" is checked (RM 8423). | 8409-8423 |
| D-40 | **Settled (probe) (BE17, QH14, QH15, QJ03, QJ04, QJ05, QM18, QO11):** `IMPORT (INTEGER : xg), (ROUTINE ...)`, several in one statement, routines and data mixed, is taken (BE17). `IMPORT INTEGER : xg` with no brackets is taken with no message (QH14). `IMPORT xg` with xg declared nowhere gives ERROR NOT PREVIOUSLY DECLARED, with no name in the message (QH15). The name only, for a TYPE of the same module (`TYPE t = INTEGER`, `IMPORT t`), is read as a declaration of type t: EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT", then ILLEGAL SYNTAX "INTEGER" on the next line (QJ03). For a CONSTANT of the same module (`CONSTANT k = 4`, `IMPORT k`): ERROR NOT PREVIOUSLY DECLARED "K" (QJ04). `IMPORT (COMMON) INTEGER : cc` is taken with no message and the program links and runs (QJ05). `IMPORT (SYSTEM) INTEGER : ss` is taken and links (QK17). A TYPE of the outer module brought into a nested module by `IMPORT goods` (the name only, no EXPORT) is taken and used (prints 5, QM18, both compilers). A CONSTANT of the outer module brought into a nested module by `IMPORT k` is taken too and prints 4 (QO11, both compilers). Ours differs on QJ03 (BUGS.md B12) and on QO11 (BUGS.md B21). Was: the manual shows several IMPORT shapes (one type without brackets, bracketed lists, a name only, routines) but gives no rule for telling an option in brackets from a bracketed declaration, or for mixing routines and data. | 9168-9193 |
| D-41 | **Settled (QR20):** `EXPORT t1` of a TYPE name gives WARNING ILLEGAL TO EXPORT THIS IDENTIFIER "T1" on the ENDMODULE line (the probe's EXPORT also stands after a data declaration and is MISPLACED STATEMENT "EXPORT"). Was: RM 9719 says TYPE and CONSTANT names need no EXPORT; whether writing one is an error is not stated (the UG exports type names, UG 5295). | 9719, 11401 |
| D-42 | **Settled (probe) (QG21, QH03, QJ10, QK15, QM19):** `PROGRAM : main ALIAS 'XMAIN'` is taken with no message, and the program links and runs (QG21). `INTEGER : two, three, four ALIAS 'QUATRO'` is taken with no message and the program prints 2 3 4 (QH03); with the three names exported (QM19), the NRF holds TWO, THREE and FOUR and no QUATRO at all: PLANC-500 G drops the ALIAS of a data declaration. `ROUTINE VOID,VOID : r1? ALIAS 'XR1'` (a predeclaration) is taken with no message; the routine declared later runs (QJ10, prints 7). ALIAS on a routine made from a TYPE name, `rt : r3(v) ALIAS 'XR3'`, is taken and the routine runs (QK15). Ours differs on QJ10: BUGS.md B12. Was: ALIAS on data is seen only in a listing (RM 10911); which name it applies to, and ALIAS on a predeclaration, a PROGRAM or a routine made from a TYPE, are not stated. | 10911-10918 |
| D-43 | **Settled (EXS04, QH01, QH02):** outside `$LIBRARY-MODE` `EXPORT first ALIAS 'ABCDEFG1'` is taken (EXS04). `EXPORT r1 ALIAS 'XR1' OR 'YR1'` is taken with no message and the program links and runs (QH01). `EXPORT r1 ALIAS 'XR1', r2 ALIAS 'XR2'` is taken: one ALIAS per name, in one statement (QH02). Was: the form is given once (RM 11075) without saying one ALIAS per name or per statement, or whether it is accepted outside $LIBRARY-MODE. | 11073-11077 |
| D-44 | **Settled (scan damage, QM31, QP16; PLANC-500 G and PLANC-100 F):** `OB` is not a number (ILLEGAL SYNTAX "OB") and `INTEGER : 1PACK` (standing after a statement) gives ILLEGAL SYNTAX ":" and ILLEGAL CHARACTER, so `1PACK` is not a name; which number each `OB` stood for cannot be read from a probe. The ND-100 inline assembler of PLANC-100 F does not know the words the cut values belong to: `$* BFILL`, `MOVBF`, `MOVB`, `PAN`, `PANC` and `ACTL` each give ERROR ILL. REFERENCE(S) (QP16), while `$* LDA n; AAA 1; STA m` is taken (CH11); that is why the appendix gives them as CONSTANTs, and no probe can show their values. Ours gives the message on the first of the six lines only (BUGS.md B25). Was: several Appendix G 29 values are printed as letter O plus B, and one name starts with a digit. | 14744-14754 |
| D-45 | **Settled (QF31, QG22, QG23, QG24, QG25, QK31, QK32):** `$THEN` on the line after `$IF` is taken, and a statement after `$ENDIF` on the same line runs (`$ENDIF 2 =: a` gives a = 2). A statement after `$THEN` and after `$ELSE` on the same line is taken: `$IF 1 = 2 $THEN 1 =: a`, `$ELSE 2 =: a`, `$ENDIF` gives a = 2 (QG22). In a skipped part a stray `$ENDMACRO` (QG24) and a line `@@ ##` (QG25) are passed over with no message; a line `'open string` (an apostrophe never closed) makes the compile end with no summary line (QG23). `$MACRO two` in a skipped part is not defined: a later `two =: a` is ERROR ILLEGAL SYNTAX "TWO" (QK31); `$INCLUDE NOSUCHFILE` in a skipped part gives no message (QK32). The same on both compilers. Was: the line shape of `$IF` and what skipped lines may hold are not stated. | 10735-10765 |
| D-46 | **Settled (QF30, QG09, QJ06, QP11):** `$CONSTANT cc = 1` and then `$CONSTANT cc = 2` with no `$KILL` give ERROR IDENTIFIER ALREADY SPECIFIED/DECLARED "CC" and ERROR MISPLACED STATEMENT "CC" on the second line, and WARNING EXPRESSION DOES NOT STORE A VALUE on the next line. `CONSTANT k=1`, `$KILL k`, `CONSTANT k=2` is taken with no message and k is 2: `$KILL` removes a plain CONSTANT (QG09). `$KILL t` of a TYPE does not remove it: `TYPE t = INTEGER`, `$KILL t`, `TYPE t = REAL` gives on the `$KILL` line ERROR UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME, EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT" and WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT", and on the next line IDENTIFIER ALREADY SPECIFIED/DECLARED "T" and three more (QJ06). A `$CONSTANT` lives on into the next COMPILE in the same start of the compiler: `$CONSTANT cc = 7` in the first file (QP11A), `OUTPUT(1,'I4',cc)` in the second (QP11) is taken with no message and prints 7 (PLANC-500 G, `ORACLE_FIRST` of planc500-oracle.sh). PLANC-100 F not measured: its oracle script starts the compiler once for each file. Ours compiles one file per run (BUGS.md B24). Was: the RM lets the normal CONSTANT statement be a command (10721) but gives no lifetime and no KILL rules (the UG says `$CONSTANT` lasts over later COMPILE commands, UG 7659, 7676). | 10719-10729 |
| D-47 | **Settled (QG14, QJ15, QJ16, QK33, QM20, QM21, QO12, MAC21, QP12-QP15, QP19-QP23):** `MACRO mm` without `$` (then a body line and `ENDMACRO`) is not a macro: NOT PREVIOUSLY DECLARED "MACRO", EXPECTS ":" ILLEGAL SYNTAX "MM" and six more messages (QG14). A `$MACRO two` (body `2`) defined inside the PROGRAM routine and then used as `two =: n` gives WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "=:" (QJ15). A macro name inside a string is not replaced: `OUTPUT(1,'A','two')` prints two (QJ16). A blank between the macro name and `(` is allowed: `show (5)` prints 5 (QK33). A macro named `output` (a standard routine) gives IDENTIFIER ALREADY SPECIFIED/DECLARED "OUTPUT", MISPLACED STATEMENT "OUTPUT" and seven more (QM20). A body of two lines used as `two` gives two statements (prints 1 2 3, QM21). A macro used inside a macro, three deep, is taken and expands in order (prints 3 2 1, QO12). Depth: 15 macros each using the one before are taken (QP23, no depth message); 20 and 100 give ERROR TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS on the line of the call (QP13, QP14), and so does a macro that uses itself (QP15); MAC21 as well. (In QP13-QP23 the body `m4 + 1` on its own line also gives EXPRESSION DOES NOT STORE A VALUE and ILLEGAL DATA TYPE "+": a body line ends a statement, as in QM21.) Lifetime: a macro defined in one file lives on into the next COMPILE in the same start of the compiler (QP12A, QP12: prints 7, PLANC-500 G; F not measured, see D-46); inside a routine it ends with the routine (MAC15). Both compilers except where named. Ours differs in QP13-QP15 (BUGS.md B23) and QP12 (B24). Was: many macro details are not stated (the bare MACRO word, calls without parameters, blanks, line ends, strings and comments, place and lifetime, keyword names, depth). | 10790-10850 |
| D-48 | **Settled (QJ13, QJ14, ASC01, QK34, QK35):** `$* hello % comment` at the outer level of the module gives ERROR MISPLACED STATEMENT "" and ERROR OPERATION   NOT RECOGNIZED (QJ13; hello is no instruction, so whether the `%` comment is allowed is still open). `$ * hello` with a blank gives MISPLACED STATEMENT "*" and ILLEGAL SYNTAX "HELLO" (QJ14). A `%` comment after an instruction ends the line (ASC01 in tests/oracle/pre). `$*` after a statement on the same line is taken: `0 =: m $* W1 := n; W1 =: m` gives m = 20 (QK34). `&` at the end of a `$*` line carries the line on: `$* W1 := n &` and then `; W1 =: m` gives m = 20 (QK35). Both PLANC-500 G; on PLANC-100 F these instructions are not ND-100 ones. Ours differs on QJ13, QJ14 and QK35: BUGS.md B12. Was: comments, continuation, place and a blank in `$*` lines are not stated (RM 11152-11154 shows comments only in a table column); the operand text is not PLANC tokens and must be handed on raw. | 11121-11154 |
| D-49 | **Settled (QR21):** `$LINE-BIAS 100` makes the next line number 100, in decimal: an error on source line 6 (three lines below) is printed `LINE:    100    102/MAIN  *** ERROR ...`. Was: meaning, radix and effect on diagnostics not stated. | 10976-10982 |
| D-50 | **Settled (PRE03, QF26, QG10):** `$TARGET-MACHINE` is 500 on PLANC-500 G (PRE03). `$CPU-EXTENSION =: a` gives WARNING EXPRESSION DOES NOT STORE A VALUE and a stays 0, so its value is not read that way (QF26). `CONSTANT c := $TARGET-MACHINE` is not taken: ERROR ILLEGAL SYNTAX ":=" twice, ERROR MISPLACED STATEMENT "" and WARNING EXPRESSION DOES NOT STORE A VALUE, all on that line (QG10); the form is `=`. Ours gives the same (QG10 in the MANIFEST). Was: the RM gives three values (11186) and no `$CPU-EXTENSION`; the UG gives only value 2 on the ND-100 (UG 9273, 7709-7722); one RM example uses `:=` in a CONSTANT (11194). |
| D-51 | **Settled (QF27, QF28, QG11, QG12, QH07):** BOOLEAN2-ENUMERATION2 is off at the start: SIZE of a BOOLEAN is 4 (QF28). `$OPTION BOOLEAN2-ENUMERATION2 ON, OBLIST ON` (two options on one line) is taken with no message and SIZE of a BOOLEAN is then 2 (QF27). `$OPTION SQUEEZE ON` (QG11) and `$OPTION ARRAY-INDEX-CHECK ON` (QG12) before the module are taken with no message. `$OPTION HELP` before the module is taken with no message and writes three lines into the listing under it: `HELP`, `ARRAY-INDEX-CHECK <ON/OFF>`, `BOOLEAN2-ENUMERATION2 <ON/OFF>` (QH07). Was: start value, ND-500 support of the ND-100 options (RM 10984), several options per line (UG 9463-9467) and what HELP does are not stated. | 11017-11037, 11202-11227 |
| D-52 | **Settled (QG13, QG15, QG16):** inside a module `$LIBRARY-MODE` (QG13) and `$MODULE-LIBRARY-MODE` (QG15) are taken with no message; `$REAL-PRECISION 7` is ERROR COMMAND NOT PERMITTED WITHIN MODULES (QG16). Was: only `$SEPARATE-DATA` and `$DEBUG-MODE` are named (RM 14639); the message text speaks of some commands without a list (11298). | 11298, 14639 |
| D-53 | **Settled (probe) (QF29, QM22, QO14):** `$MESSAGE-TO-TERMINAL 'hello'` before the declarations is taken by PLANC-500 G with no message; the word hello does not appear in the compile log (QF29). Inside the module after a declaration it is also taken with no message and the word does not appear either (QM22): G does nothing with it. PLANC-100 F takes the same line (QO14) and writes the string, quotes and all (`'HELLOXQ'`), on the terminal during the compile, before the summary line. That fits the table, which marks the command for ND-100 and not ND-500. Ours takes it with no message on both and writes nothing (BUGS.md B19). Was: a table row and no text in the RM; its form is known only from the UG. | 10507 |
| D-54 | **Settled (QH08, QH09, QH17):** `IND (ap) (2)` with `ap` an INTEGER ARRAY POINTER takes the index list behind the call and gives the element, 5 (QH08). `IND ip + 1` gives 7 for a pointer to 6, and `SIZE n + 1` gives 5 for an INTEGER: IND and SIZE take only the name behind them (QH09). `NEW (INTEGER) IN heap` is taken (QH17). Was: the manual shows the standard routines with and without brackets (RM 5957, 8603-8687) without saying how much of what follows is the parameter. | 8603-8687, 8888-8992 |
| D-55 | **Settled (QR09):** `INTEGER : SIZE` is WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "SIZE", and `1 =: SIZE` is still ILLEGAL OPERAND FOR STORE OPERATOR "SIZE". Was: the RM lets a user routine share a name with an operator or standard routine (7830, 7995) but not be exported (9139); redeclaring standard names is not covered. | 7830, 9139 |
| D-56 | **Settled (QR11, QR14):** BIT takes a variable as its second parameter with no message (QR11); bit 3 of 8 is TRUE, so bits are counted from 0 at the right on the ND-500 (QR14). Was: the table asks for a literal or constant (RM 8892); the text describes the same bit two different ways (8634). | 8623-8634 |
| D-57 | **Settled (QL06, QL08, QM23, QO13, QP24; PLANC-500 G, also PLANC-100 F for the messages):** `MONITOR_CALL(11B, tm) =: g` is taken with no message (g printed 0 on the ND-500), so the VOID of the table is not checked. `MONITOR_CALL(2B, 1)` (a parameter short), `MONITOR_CALL(2B, 1, x)` with x REAL and `MONITOR_CALL(2B, 1, 66, 67)` (one too many) are all taken with no message; the run prints only B. `MONITOR_CALL(1B, 77) =: c` (INBT on a file not open) with an ON ROUTINEERROR handler: the handler runs with ERRCODE 84, then running goes on after the call and stores into c what the handler left in register W1 (QM23, QO13: 4). Where it comes from, read in the instruction trace of QO13 (nd500x, TRACEF): after the handler's `JUMPG` back, the next instruction is `W1 =: c`, and W1 holds what the last call of the handler gave back, the OUTPUT routine `#UTI4`, which gives the width written: 4 for `'I4'`. With `'I6'` in the handler c is 6 (QP24, prints 84 6). PLANC-100 F compiles QO13 with no message; it did not load (5MON_P undefined), so F's value was not measured. Was: the table gives no out-value (RM 8959); results, error return and parameter types are left to another manual. | 8745-8757 |
| D-58 | **Settled (QR02):** `ENDROUTINE main` is MISPLACED STATEMENT "MAIN". Was: the UG allows the name after ENDROUTINE (UG 9825, 10106); the RM never shows it. | 7679 |
| D-59 | **Settled (QH13):** with `ROUTINE VOID,INTEGER (INTEGER) : ff(x)` and `ROUTINE VOID,INTEGER (INTEGER2) : ff(x)` both declared, `ff(b)` with an INTEGER1 b calls the INTEGER2 member (prints 2), with no message (QH13). Was: which member a call with a differently modified type picks is not stated (RM 9272). | 9272 |
| D-60 | **Settled (QR08):** `INTEGER : k := 3` in a first-level routine is INITIAL VALUE ILLEGAL HERE "K". Was: RM 9679 allows start values on static data outside nested routines and on READ data inside them; a non-READ local of a first-level routine is not covered outright (message at 11419). | 9655-9679 |
