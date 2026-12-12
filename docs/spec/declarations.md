# Declarations - rule table

Source: *PLANC Reference Manual*, ND-60.117.5 EN, chapter 3 "Data declaration and simple
data types" and chapter 4 "Data declaration and composite data types" (RM 3922 - RM 6079).
Both chapters were read line by line, in order.

Cited as `RM <line>` = line number in the OCR Markdown of that manual.
`UG <line>` = line number in the OCR Markdown of *PLANC - User Guide and Reference Manual*,
ND-860117-6 EN. The UG was only read at the places named in this file.
RM appendix F (the BNF, RM 14072 - RM 14293) and appendix G item 8 (RM 14605) were read as
well, because they speak about the same forms.

How to read the tables:

- The manual's text is not copied here. Each "Rule" is our own short statement of what the
  manual says, with the manual line in the RM column. Read the manual itself for its wording
  and examples.
- A rule is **manual, not measured** unless its row, or the X- row it points to, says
  "Settled" or "Partly measured" with a probe name. A settled probe result is the rule.
- "Form (grammar shape)" gives the shape of the construct in the notation of section 4 ("Grammar") of `expressions-statements.md`: `{ x }` zero or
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
  Where the printed form looks damaged, the row says "see X-nn" and the damage is described in
  section 3.
- "not stated" means the two chapters do not say it.

Not found in chapters 3 and 4 of the RM (so no rules here): `USING`, routines as record
components, `EXPORT`, `UNSIGNED`, `PUBLIC`. `IMPORT` appears once (D-134).

---

## 1. Rule tables

### 1.1 General

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-001 | The simple types are INTEGER, REAL, BOOLEAN, LABEL, VOID, ENUMERATION, POINTER. The composite types are ARRAY, RECORD, SET, ROUTINE. | - | 3941-3966 |
| D-002 | Three modifiers exist: RANGE (INTEGER only), PRECISION (REAL only), access (READ / WRITE) for some of the simple and composite types (which ones: X-25). | - | 3968-3972, 4319-4325 |
| D-003 | A declaration names one or more identifiers of one type, sets storage aside, and may give each identifier a start value. See X-07. | `type ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` (see X-07, X-42) | 3976-3988 |
| D-004 | The manual says a start value is valid only for INTEGER, REAL and BOOLEAN. Later text gives start values to other types as well. See X-01. | - | 3990 |
| D-005 | Start values are meant for the outer level of a module. Inside a routine an identifier with a start value must be declared READ. | - | 3992 |

### 1.2 INTEGER, INTEGER1, INTEGER2, INTEGER4

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-006 | INTEGER holds whole numbers. The start value is an integer literal expression. | `"INTEGER" ":" identifier [ ":=" const-expr ] { "," identifier [ ":=" const-expr ] }` | 4006-4015 |
| D-007 | INTEGER1 is stored in an 8-bit field, values -128 to 127. | `"INTEGER1" ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` | 4021-4023 |
| D-008 | INTEGER2 is stored in a 16-bit field, values -32768 to 32767. | `"INTEGER2" ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` | 4025-4027 |
| D-009 | INTEGER4 is stored in a 32-bit field, values -2147483648 to 2147483647. | `"INTEGER4" ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` | 4029-4031 |
| D-010 | Plain INTEGER is the same as one of the three variants. Which one depends on the machine. | - | 4033 |
| D-011 | A start value too big for the type is NOT a compile error; the value is cut down in a way not described. No run-time check beyond what the hardware gives. | - | 4035 |

### 1.3 REAL, REAL8

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-012 | REAL holds floating-point values. The start value is a real literal expression. | `"REAL" ":" identifier [ ":=" const-expr ] { "," identifier [ ":=" const-expr ] }` | 4052-4063 |
| D-013 | REAL8 is stored in a 64-bit field, range 10**-76 to 10**76, 15 significant digits. | `"REAL8" ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` | 4067-4072 |
| D-014 | Plain REAL is 32, 48 or 64 bits, by machine and floating-point hardware. | - | 4075 |
| D-015 | A start value too big for the type is NOT a compile error; it is cut down in a way the manual does not describe. | - | 4077 |

### 1.4 BOOLEAN

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-016 | BOOLEAN holds TRUE or FALSE. The start value is a Boolean literal expression (operators allowed). | `"BOOLEAN" ":" identifier [ ":=" const-expr ] { "," identifier [ ":=" const-expr ] }` | 4097-4117 |

### 1.5 CONSTANT

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-017 | CONSTANT gives names to values fixed at compile time. No type word and no colon. The value sign is `=`, not `:=`. | `"CONSTANT" identifier [ "=" const-expr ] { "," identifier [ "=" const-expr ] }` - what the real compiler takes: a value may be left out on any name (X-10, QD47); the manual's form leaves it out only on the first | 4121-4132 |
| D-018 | The type of the constant is the type of its literal expression: integer, real or Boolean. | - | 4132, 4142 |
| D-019 | With `=value` left out, the constant is an integer one higher than the previous INTEGER value in the same CONSTANT statement. Real and Boolean entries in between are skipped. With no earlier integer in the statement the value is 0. | `"CONSTANT" identifier { "," identifier }` | 4144, 4152-4153 |
| D-020 | A constant may be used in the literal expression of a later constant, also inside the same statement. | - | 4155-4161 |
| D-021 | `CONVERT type` in the literal expression forces the size the constant takes when used. | `identifier "=" const-expr "CONVERT" type` | 4163-4166 |

### 1.6 ENUMERATION

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-022 | ENUMERATION holds one value out of a listed set of names. | `"ENUMERATION" "(" identifier { "," identifier } ")" ":" identifier [ ":=" identifier ] { "," identifier [ ":=" identifier ] }` (a start value is a name from the list) | 4171-4182 |
| D-023 | Only names from the list of this declaration are valid values. The start value must be one of them. | - | 4182-4184 |
| D-024 | The order of the list gives the order used by the relational operators, PRED and SUCC. (From section 2.12.) | - | 3840, 4206 |
| D-025 | An enumeration is normally held in integer-size storage, and that size limits how many names the list may have. The number is not given here. | - | 4184, 4194 |

### 1.7 POINTER

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-026 | `type POINTER` holds the address of a data-element of that type (the type is the pointer's qualification). `d-type` may be any type (X-23). | `type "POINTER" ":" identifier [ ":=" identifier ] { "," identifier [ ":=" identifier ] }` - what the real compiler takes: the start value may be left out on every name (X-11, QD06); the manual's form needs it on the second and later names | 4216-4228 |
| D-027 | `NIL` means the pointer points at nothing. It may be a start value and may be stored at run time. | `":=" "NIL"` | 4230 |
| D-028 | A start value that is a plain identifier means the address of that identifier. It is the same as writing `ADDR(ident)`. | `":=" identifier` or `":=" "ADDR" "(" identifier ")"` | 4228, 4242, 4255-4256 |
| D-029 | ADDR of a literal is allowed as a start value, if the compiler can work the parameter out. The pointer then holds the address of that constant. | `":=" "ADDR" "(" literal ")"` | 4242, 4258-4260 |
| D-030 | Pointers may be used with all relational operators. They are compared as unsigned integers. | - | 4263-4265 |
| D-031 | A pointer implied range `ptr1 : ptr2` names a linked list. Walking it stops at a NIL pointer. | `identifier ":" identifier` | 3865, 3878, 4279-4281 |

### 1.8 LABEL

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-032 | LABEL declares identifiers that have no data-element. A label must be declared if a GO statement refers to it. | `"LABEL" ":" identifier { "," identifier }` (form taken from the example; no general form printed) | 4285, 4291-4297 |
| D-033 | A label may only stand at the start of an executable statement, followed by a colon. | `label ":" unlabelled` (section 4 of expressions-statements.md, `statement`) | 4285-4289 |

### 1.9 VOID

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-034 | VOID marks "no data-element here" where one could stand. Used in routine declarations. | `"VOID"` | 4301-4307 |

### 1.10 INTEGER RANGE

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-035 | INTEGER RANGE limits an integer to a lower and an upper bound. Both bounds are integer literal expressions. | `"INTEGER" "RANGE" "(" const-expr ":" const-expr ")" ":" identifier [ ":=" const-expr ] { "," identifier [ ":=" const-expr ] }` - what the real compiler takes: only `":="` gives a start value, a single `":"` is refused (X-12, QD07); the manual's form prints a single colon | 4329-4341 |
| D-036 | Storage is the smallest number of storage units that holds every value of the range. See X-13. | - | 4343 |
| D-037 | A start value too big for the storage is NOT a compile error; the value is cut down. No range check at run time beyond the hardware's. | - | 4355 |

### 1.11 REAL PRECISION

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-038 | REAL PRECISION sets the largest number of significant digits. The number is an integer LITERAL (the text does not say literal expression; the BNF says constant expression, see X-14). | `"REAL" "PRECISION" "(" const-expr ")" ":" identifier [ ":=" const-expr ] { "," identifier [ ":=" const-expr ] }` - what the real compiler takes: a constant expression in the brackets (X-14, QD08); the text asks for an integer literal | 4363-4374, 14102-14104 |
| D-039 | The number must be less than or equal to a limit set by the machine and the floating-point hardware. The limit is not given here. | - | 4372 |
| D-040 | Storage is the smallest number of storage units that gives the asked-for digits. A start value that is too big is not a compile error. | - | 4376, 4386 |

### 1.12 Access modes READ and WRITE

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-041 | READ: the value cannot be changed while the program runs, so the declaration must give a start value. In the printed form `:=lit-exp` is not optional. See X-02. | `type "READ" ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` - what the real compiler takes: the start value may be left out (X-02, QD02); the manual's form needs `":=" const-expr` on every name | 4405, 4422 |
| D-042 | WRITE: values can only be stored into the data-element. The printed form has no start value. | `type "WRITE" ":" identifier { "," identifier }` | 4411, 4424 |
| D-043 | With no access word, access is both READ and WRITE. Formal parameters of routines are the exception (chapter 7). | - | 4426 |

### 1.13 BYTE

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-044 | BYTE is a predefined type, the same as `INTEGER RANGE (0:255)`. | `"BYTE" ":" identifier [ ":=" start-value ] { "," identifier [ ":=" start-value ] }` | 4444-4446 |
| D-045 | A BYTE may take a character literal as start value and may be used as an integer with the integer operators. | `"BYTE" ":" identifier ":=" character-literal` | 4448-4457 |

(BYTES and BITS are in 1.19 and 1.20.)

### 1.14 TYPE

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-046 | TYPE gives a name to a type. The right side is a simple, predefined or modified type, or a type name defined earlier. (Array, record and set forms: D-068, D-092, D-118.) | `"TYPE" identifier "=" type` | 4479-4486 |
| D-047 | TYPE makes no data-element and sets no storage aside. | - | 4488, 4814, 5181, 5605 |
| D-048 | A type name is then used in the place of the type word in a declaration. | `type-name ":" identifier { "," identifier }` | 4494-4498 |
| D-049 | `TYPE B=A` where A is a record type is illegal, but the compiler gives no error message. (Appendix G item 8.) | - | 14605-14611 |

### 1.15 TYPEOF

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-050 | `TYPEOF ident` stands where a type word stands and means the type of that earlier declared identifier. | `"TYPEOF" identifier ":" identifier { "," identifier }` - what the real compiler takes: also `"TYPEOF" "(" identifier ")"`, and ARRAY words after it (X-15, QD09-QD11) | 4515-4534, 14116-14117 |

### 1.16 Equivalence `=`

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-051 | `ident = earlier-ident` in a declaration makes the new data-element start at the same storage location as the earlier one. The types need not match. | `type ":" identifier "=" identifier` | 4538-4549, 14136 |
| D-052 | The two data-elements need not have the same length. The manual does not say what happens to the storage after the shorter one. | - | 4551, 4568 |
| D-053 | Inside a record, when components are made equivalent and start values are given, only the first declaration of the storage may have a start value. | - | 5255 |

### 1.17 Predeclaration `?`

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-054 | A predeclaration has the form of the real declaration with `?` after the name. It must come before the first use. The real declaration must follow later in the same module. | `type ":" identifier "?"` | 4572-4586, 14138 |
| D-055 | Routines can be predeclared the same way; the predeclaration has no body and no ENDROUTINE. | `"ROUTINE" in-type "," out-type ":" identifier "?"` | 4588-4609, 14478-14480 |
| D-056 | Several names can be predeclared in one list. Used to build a static linked list whose records point at each other. | `type ":" identifier "?" { "," identifier "?" }` | 4619-4635 |

### 1.18 SIZE

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-057 | `SIZE ident` gives the number of BYTES of storage of that data-element. Works for composite data-elements as well. | `"SIZE" identifier` (also in round brackets, X-60, QD49) | 4639-4649 |
| D-058 | The parameter may also be a user type name from a TYPE specification, or any data type keyword. | `"SIZE" type` | 4651 |

### 1.19 ARRAY

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-059 | An array declaration is: element type, one or more ARRAY words, colon, then one or more array names each with its own bounds and optional start values. | `type "ARRAY" { "ARRAY" } ":" array-decl { "," array-decl }` with `array-decl = identifier [ "(" index-set { "," index-set } ")" ] [ ":=" start-value ]`; index sets only in round brackets (X-03, QD27, QD31) | 4693-4717 |
| D-060 | ARRAY is written once per dimension. There must be one index set (`low:up`) per dimension, in round brackets after the name. | - | 4704, 4719 |
| D-061 | Each bound is a literal expression giving an integer or an enumeration value. Both bounds of one index set must be of the same type. Negative lower bounds are allowed. | `index-set = const-expr ":" const-expr` | 4716-4717 |
| D-062 | The start-value list holds literal values or literal expressions of the element type, in round brackets, split by commas. | `":=" "(" const-expr { "," const-expr } ")"` | 4730-4734 |
| D-063 | Values fill the array with the LAST index changing fastest. A multi-dimension list must have one level of round brackets per dimension. (BYTES is the exception, D-084.) | `":=" "(" start-value { "," start-value } ")"`, each start-value of an inner dimension itself a list in round brackets | 4738-4740 |
| D-064 | A list with fewer values than elements sets the first elements; the rest are binary zero. With brackets, the first few elements of each inner group can be set. | - | 4742 |
| D-065 | With a start-value list the index sets may be left out. The bounds are then 0 to (number of values - 1), per dimension. | `identifier ":=" "(" const-expr { "," const-expr } ")"` | 4744, 4762-4765 |
| D-066 | The element type may be a modified type. | `"INTEGER" "RANGE" "(" const-expr ":" const-expr ")" "ARRAY" ":" array-decl { "," array-decl }` | 4767-4768 |
| D-067 | The element type may be simple, composite (array, record) or predefined. | - | 4673, 4703 |
| D-068 | An array TYPE names the element type and the number of ARRAY words only. Bounds are NOT part of the type; each declaration of the type gives its own index sets (written out or implied by start values), one per ARRAY word. | `"TYPE" identifier "=" type "ARRAY" { "ARRAY" }` | 4798-4812 |
| D-069 | An element is named by the array name and one index expression per index set, in round brackets. Each index expression is integer or enumeration, matching the index set. See X-04. | `identifier "(" expression { "," expression } ")"` | 4844-4856 |
| D-070 | An access word BEFORE the ARRAY words applies to each element. `READ` there means no single element can be stored into. | `type "READ" "ARRAY" { "ARRAY" } ":" array-decl { "," array-decl }` | 4904-4908 |
| D-071 | A whole array may be copied to another with the store operator only if element type, number of dimensions and every index set are equal. See X-04. | `identifier "=:" identifier` (two array names) | 4912-4922 |
| D-072 | Storing a single value of the element type into an array name sets every element to that value. | `expression "=:" identifier` (the store operator is printed damaged in the scan; only `"=:"` is taken, X-04, QD57) | 4924-4946 |
| D-073 | An access word AFTER all the ARRAY words applies to whole-array operations only. `ARRAY READ` blocks whole-array stores but single elements can still be stored into. Both places may be used at once. | `type [ access ] "ARRAY" { "ARRAY" } [ access ] ":" array-decl { "," array-decl }` | 4949-4965 |
| D-074 | READ / WRITE may not stand between ARRAY words. It must come before all of them or after all of them. | - | 4967 |
| D-075 | Every array has a descriptor (number of dimensions, bounds per index set, element type). `MININDEX(array, n)` and `MAXINDEX(array, n)` give the bounds of dimension n at run time. | `"MININDEX" "(" identifier "," integer-literal ")"` (a CONSTANT name is taken too, routines-modules-commands.md D-20, QR10) | 4971-4979 |
| D-076 | A subarray is named by giving a `low:up` range for each dimension. Each range must lie inside the declared index set. The bounds may be run-time expressions. See X-04. | `identifier "(" expression ":" expression { "," expression ":" expression } ")"` | 4993-5004, 14198 |
| D-077 | ADDR of a subarray builds an array descriptor for it; that can be stored in a pointer qualified for such an array and used through IND. | `"ADDR" "(" identifier "(" index { "," index } ")" ")"` | 5006 |
| D-078 | For an array of two or more dimensions, leaving out the last one or more indexes names a subarray of the remaining dimensions. | `identifier "(" expression { "," expression } ")"` (fewer indexes than dimensions) | 5008-5016 |
| D-079 | An element of such an implied subarray may be reached with a second bracket group. The manual says the single-group form is much faster. | `identifier "(" expression { "," expression } ")" "(" expression { "," expression } ")"` | 5018 |

### 1.20 BYTES

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-080 | BYTES is predefined as a packed array of BYTE. One ARRAY word is already inside it, so a plain `BYTES` name takes one index set. | `"TYPE" "BYTES" "=" "BYTE" "ARRAY" "PACKED"` | 5034-5040, 4883 |
| D-081 | Each character is an unsigned 8-bit integer. Elements can be used with integer operators. | - | 5034, 5042 |
| D-082 | A BYTES start value is a string literal in apostrophes, with no round brackets. With no index set, the bounds are 0 to (string length - 1). | `"BYTES" ":" identifier ":=" string-literal` | 4734, 5053-5058 |
| D-083 | A string literal may be stored into a BYTES subarray. | `string-literal "=:" identifier "(" expression ":" expression ")"` | 5051 |
| D-084 | `BYTES ARRAY` is an array of strings (two dimensions). Its start-value list has ONE level of round brackets, with a whole string for the last dimension. | `"BYTES" "ARRAY" ":" identifier "(" index-set "," index-set ")" ":=" "(" string-literal { "," string-literal } ")"` | 4738, 5069-5075 |
| D-085 | For a BYTES array of more than one dimension the last index may be left out; the name then means the whole string. | `identifier "(" expression ")"` | 4874-4883, 4900-4902 |
| D-086 | Because the ARRAY word is hidden inside BYTES, a per-element access word cannot be written with BYTES. Write the type out as BYTE with the access word first. | `"BYTE" "READ" "ARRAY" "ARRAY" "PACKED" ":" array-decl { "," array-decl }` | 5080-5104 |
| D-087 | The only string operations the compiler has are store and the relational operators. | - | 5042 |

### 1.21 BITS

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-088 | BITS is predefined as a packed array of BOOLEAN, one bit per element. One ARRAY word is already inside it. | `"TYPE" "BITS" "=" "BOOLEAN" "ARRAY" "PACKED"` | 5117-5121 |
| D-089 | Elements take TRUE and FALSE and work with the Boolean operators. There are no special bit-string operations. See X-04. | - | 5123 |
| D-090 | `BITS ARRAY` is a two-dimension bit array and may have a nested start-value list. See X-03. | `"BITS" "ARRAY" ":" identifier "(" index-set "," index-set ")" ":=" start-value` | 5132 |

### 1.22 RECORD

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-091 | A record type MUST be made with a TYPE specification. A record data-element is then declared with that type name. (The UG shows a record written straight into a declaration, see X-16.) | - | 5148 |
| D-092 | A record type is RECORD, then component declarations (each "type : name list"), then ENDRECORD. A component may be of any type. | `"TYPE" identifier "=" "RECORD" component { component } "ENDRECORD"` with `component = type ":" identifier [ "MOD" const-expr ] { "," identifier [ "MOD" const-expr ] }` - what the real compiler takes: MOD after any name, each name its own (X-17, QF04); the manual's form shows MOD once, after the last component list | 5160-5179 |
| D-093 | Records that are not variants of each other may use the same component names. | - | 5181 |
| D-094 | A record data-element is declared with the type name, a colon and a name list. | `type-name ":" identifier { "," identifier }` | 5207, 14241-14252 |
| D-095 | A component may be an array (bounds given in the component declaration) or another record or an array of records. | - | 5209-5223 |
| D-096 | Start values for a record are given in the declaration of the data-element, as a list in round brackets in component order. If any component gets a start value, ALL must. A record component gets its own inner brackets. | `type-name ":" identifier ":=" "(" start-value { "," start-value } ")"` | 5237-5253, 5393 |
| D-097 | `MOD literal-expr` after a component forces that component to an offset from the record start that is a multiple of the value. Other alignment follows appendix C. | `type ":" identifier "MOD" const-expr` (place of MOD: X-17, settled by QF04) | 5167, 5257; UG 6266-6272 |
| D-098 | A variant record type names a base record type and adds components. The variant holds the base components first, then its own. | `"TYPE" identifier "=" type-name "RECORD" { component } "ENDRECORD"` (the manual's form prints the line-continuation mark `&` before RECORD; the examples have none) | 5267-5290, 14229-14237 |
| D-099 | Variant data-elements are declared like any record. The start-value list gives the base components first, then the variant's, in one flat list. | `type-name ":" identifier ":=" "(" start-value { "," start-value } ")"` | 5290, 5320-5323 |
| D-100 | A pointer declared for the base record may hold the address of a base record or of any of its variants. | - | 5325 |
| D-101 | A routine parameter of base record type accepts any variant. A parameter of a variant type accepts only that variant or variants of it. | - | 5327 |
| D-102 | A component is named with a dot. See X-04. | `identifier "." identifier` | 5335-5353 |
| D-103 | The left side of the dot may be a record pointer; the pointer is followed without any extra mark. `rec.element`, `recp.element` and `ADDR rec.element` reach the same data-element. | `identifier "." identifier` (the name in front of the dot a record pointer) | 5343-5349 |
| D-104 | If the component is itself a record, add another dot and name. | `identifier "." identifier "." identifier` | 5355, 5396 |
| D-105 | A whole record may be copied to another with the store operator only if both are of the same record type. See X-04. | `identifier "=:" identifier` (two record names) | 5401-5420 |
| D-106 | An access word after RECORD applies to whole-record operations. `RECORD READ` blocks whole-record stores; single components can still be stored into. | `"TYPE" identifier "=" "RECORD" "READ" { component } "ENDRECORD"` | 5422-5442 |
| D-107 | An access word on a component declaration applies to that component. See X-02. | `type "READ" ":" identifier` | 5444-5454 |

### 1.23 PACKED

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-108 | PACKED makes arrays and records take the least space. It may be used in a TYPE definition, and for an array also straight in a declaration. | - | 5468 |
| D-109 | For an array, PACKED follows the ARRAY words. | `type "ARRAY" { "ARRAY" } "PACKED" ":" array-decl { "," array-decl }` | 5036, 5085, 5473-5489 |
| D-110 | For a record, PACKED follows RECORD. | `"TYPE" identifier "=" "RECORD" "PACKED" { component } "ENDRECORD"` | 5494-5498, 14203 |
| D-111 | Packed data may run slower. The exact packing rules per machine are in appendix C, not in these chapters. | - | 5479, 5501 |

### 1.24 SET

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-112 | A set is used only as a whole; members are not indexed. The base type must be INTEGER RANGE, ENUMERATION, or a named type built on one of them. | - | 5514-5521, 5549 |
| D-113 | A set declaration is: base type, SET, colon, names, each with an optional member list. | `base-type "SET" ":" identifier [ ":=" "(" member { "," member } ")" ] { "," identifier [ ":=" "(" member { "," member } ")" ] }` - what the real compiler takes: the member list in round brackets (X-05, QD05); the manual's general form shows no brackets | 5541-5555 |
| D-114 | An integer base type starts at zero and holds 256 values or fewer: `0:x` with x <= 255. (The UG allows a lower bound above zero, see X-18.) | `"INTEGER" "RANGE" "(" "0" ":" const-expr ")" "SET"` (a lower bound above 0 is taken too, X-18, QD32) | 5551 |
| D-115 | A member list is a list of base-type values, each chosen once only. Literal expressions are allowed. | - | 5555-5557 |
| D-116 | Part or all of a member list may be an implied range `a:b`, mixed with single values. | `"(" member { "," member } ")"` | 5559, 5581-5585 |
| D-117 | With no member list the set is empty when the program starts. See X-19. | - | 5561, 5587-5588 |
| D-118 | A set type is made with TYPE. | `"TYPE" identifier "=" base-type "SET"` | 5592-5603 |
| D-119 | Sets may be compared: `=` same members, `><` differ, `>=` left has right as subset, `<=` left is subset of right, `>` and `<` true subset. Result is Boolean. See X-20. | `expression ( "=" \| "><" \| ">=" \| "<=" \| ">" \| "<" ) expression` (two sets) | 5633-5642 |
| D-120 | `IN` tests membership. It is the only relational operator whose left operand is not a set. The left operand is an integer range, enumeration or pointer value (the printed list is damaged, see X-36). | `rel-expr "IN" in-list` (section 4 `in-expr`, a set on the right) | 5643-5645 |
| D-121 | The store operator copies all members of one set into another. See X-04. | `identifier "=:" identifier` (two set names) | 5679-5686 |
| D-122 | A bare member list, as used in a declaration, is a compile error in an executable statement. The set type must be written in front (D-124). | - | 5689-5695 |
| D-123 | Logical operators on sets: AND = intersection, OR = union, XOR = members of exactly one of the two, NOT = complement. ABS gives an integer (see X-21 for what it counts). | `expression "AND" expression`, `"NOT" expression`, `"ABS" expression` | 5705-5735 |
| D-124 | An unnamed constant set is written as the set type name followed by the member list. Literal expressions and implied ranges are allowed. | `set-type-name "(" [ member { "," member } ] ")"` (examples print curly brackets, see X-03) | 5753-5764 |
| D-125 | Leaving the list out, with the brackets kept, means the empty set of that type. | `set-type-name "(" ")"` | 5765, 5783-5784 |
| D-126 | Such an unnamed constant set may open a routine only when the whole statement stands in round brackets. | - | 5787 |
| D-127 | `value INSERT set` adds a member. The value may be a run-time expression. | `identifier "INSERT" identifier` | 5798-5819 |
| D-128 | `value REMOVE set` removes a member. The value may be a run-time expression. | `identifier "REMOVE" identifier` | 5822-5843 |

### 1.25 ROUTINE as a type

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-129 | ROUTINE is a composite data type. One routine name may stand for a family of routines that differ in parameter types (and perhaps return types). Syntax is in chapter 7, not here. | - | 5854-5856 |

### 1.26 NEW, DISPOSE, FREE_P

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-130 | `NEW type` makes an unnamed data-element at run time and gives a pointer to it. Storage is the program stack, or an INTEGER array named after `IN`. The type may be any type except an array. See X-04. | `"NEW" type [ "IN" identifier ]` | 5862-5872, 5899-5903 |
| D-131 | For an array type, NEW takes the type and one index set per dimension. The type may be put in round brackets. | `"NEW" type-name "(" index-set { "," index-set } ")" [ "IN" identifier ]` (the scan prints curly brackets, see X-03) | 5874-5882, 5954 |
| D-132 | Data made with NEW sits in the routine's own data area and goes when the routine returns - except when IN names an INTEGER ARRAY of an outer level. | - | 5906 |
| D-133 | `DISPOSE pointer` frees a data-element that was made with `NEW ... IN array`. | `"DISPOSE" identifier` | 5908-5916 |
| D-134 | An INTEGER ARRAY POINTER called `FREE_P` points at the free memory after the PLANC library. To use it the module must import it. | `"IMPORT" "INTEGER" "ARRAY" "POINTER" ":" "FREE_P"` | 5918-5942 |

### 1.27 Linked lists of records

| Id | Rule | Form (grammar shape) | RM |
|---|---|---|---|
| D-135 | A record type may have a component that is a pointer to its own type. The type name is used inside its own RECORD body. | `"TYPE" identifier "=" "RECORD" { component } type-name "POINTER" ":" identifier { component } "ENDRECORD"` (type-name is the type being made) | 4624-4627, 6022-6025 |
| D-136 | INSERT (front), APPEND (end) and REMOVE work on a linked list named by a pointer implied range: the head pointer, a colon, the link component name. | `identifier "INSERT" identifier ":" identifier` | 5988-6006, 6040-6053 |
| D-137 | INSERT, APPEND and REMOVE give no error when the record pointer is NIL; REMOVE gives none on an empty list. INSERT or APPEND of a record already in a list overwrites its link field without error. (The UG says Remove raises POINTERERROR when the record is not in the list, UG 10061.) | - | 6073 |

---

## 2. Grammar

EBNF. `[ x ]` = may be left out, `{ x }` = zero or more times, `|` = or, words in capitals and
text in quotes are written as shown.

Every rule names where it comes from: **F** = a general form printed in chapters 3-4,
**E** = seen only in an example, **B** = appendix F (the manual's own BNF). Where these
disagree the grammar follows the general form and the examples, and the clash is in
section 3. This grammar is what the text supports. It is not proven against the compiler.

```ebnf
(* ---- declarations in general ---- *)

declaration        = type-expr ":" decl-item { "," decl-item } ;             (* F RM 3979; B RM 14112 *)

decl-item          = ident [ index-part ] [ ":=" init-value ]                (* F RM 3979, 4708 *)
                   | ident [ index-part ] "=" ident                          (* F RM 4541; B RM 14136. index-part with "=": E UG 6233 only *)
                   | ident "?" ;                                             (* F RM 4574; B RM 14138 *)

index-part         = "(" index-set { "," index-set } ")" ;                   (* E RM 4756; B RM 14166 *)
index-set          = lit-expr ":" lit-expr ;                                 (* F RM 4716-4719 *)

init-value         = lit-expr                                                (* F RM 3979 *)
                   | "NIL" | ident | "ADDR" "(" ( ident | literal ) ")"      (* pointers: F RM 4219, 4230; E RM 4256-4258 *)
                   | string-literal                                          (* BYTES: E RM 5053 *)
                   | "(" [ init-value { "," init-value } ] ")"               (* arrays, records: E RM 4760, 5252; B RM 14172-14176, 14256 *)
                   | "(" member { "," member } ")" ;                         (* sets: E RM 5578; B RM 14284 *)

member             = lit-expr [ ":" lit-expr ] ;                             (* F RM 5559; B RM 14292 *)

(* ---- type expressions ---- *)

type-expr          = element-type [ access ]                                 (* F RM 4405, 4411 *)
                     { "ARRAY" } [ "PACKED" ] [ access ]                     (* F RM 4696, 4949, 4967; E RM 5085, 5095 *)
                   | base-type "SET"                                         (* F RM 5544 *)
                   | type-expr "POINTER" ;                                   (* F RM 4219; E RM 5923 *)

element-type       = "INTEGER" | "INTEGER1" | "INTEGER2" | "INTEGER4"        (* RM 4019-4031 *)
                   | "INTEGER" "RANGE" "(" lit-expr ":" lit-expr ")"         (* F RM 4332 *)
                   | "REAL" | "REAL8"                                        (* RM 4055, 4070 *)
                   | "REAL" "PRECISION" "(" integer-literal ")"              (* F RM 4365 *)
                   | "BOOLEAN" | "LABEL" | "VOID"                            (* RM 4100, 4296, 4304 *)
                   | "BYTE" | "BYTES" | "BITS"                               (* RM 4436-4440 *)
                   | "ENUMERATION" "(" ident { "," ident } ")"               (* F RM 4174; B RM 14084 *)
                   | type-ident                                              (* F RM 4495 *)
                   | "TYPEOF" ident ;                                        (* F RM 4518; B RM 14117 prints TYPEOF(ident) *)

base-type          = "INTEGER" "RANGE" "(" lit-expr ":" lit-expr ")"
                   | "ENUMERATION" "(" ident { "," ident } ")"
                   | type-ident ;                                            (* F RM 5549; B RM 14279 *)

access             = "READ" | "WRITE" ;                                      (* F RM 4405-4411; B RM 14108 *)

(* ---- TYPE ---- *)

type-spec          = "TYPE" ident "=" type-expr                              (* F RM 4481, 4801, 5595 *)
                   | "TYPE" ident "=" [ type-ident ] record-body ;           (* F RM 5163, 5272 *)

record-body        = "RECORD" { "PACKED" | access }                          (* F RM 5422; E RM 5494; B RM 14203 *)
                     { component }
                     "ENDRECORD" ;

component          = type-expr ":" comp-item { "," comp-item } ;             (* F RM 5164 *)
comp-item          = ident [ index-part ] [ "=" ident ] [ "MOD" lit-expr ] ; (* F RM 5167, 5255; E RM 5198; place of MOD from UG 6269 *)

(* ---- CONSTANT ---- *)

constant-decl      = "CONSTANT" const-item { "," const-item } ;              (* F RM 4124 *)
const-item         = ident [ "=" lit-expr ] ;                                (* F RM 4124; E RM 4152 *)

(* ---- labels ---- *)

label-decl         = "LABEL" ":" ident { "," ident } ;                       (* E RM 4296 *)
labelled-statement = ident ":" executable-statement ;                        (* F RM 4288 *)

(* ---- import of a data-element ---- *)

import-decl        = "IMPORT" declaration ;                                  (* E RM 5923 only; full form is outside these chapters *)

(* ---- forms used in statements but defined in these chapters ---- *)

element-ref        = ident "(" sub-index { "," sub-index } ")"
                     { "(" sub-index { "," sub-index } ")" } ;               (* F RM 4847; E RM 5018 *)
sub-index          = expr [ ":" expr ] ;                                     (* E RM 5003; B RM 14198 *)
component-ref      = ( ident | element-ref ) "." ident { "." ident } ;       (* F RM 5338, 5355 *)
set-constant       = type-ident "(" [ member { "," member } ] ")" ;          (* F RM 5755; examples print "{" "}" *)
pointer-range      = ident ":" ident ;                                       (* F RM 3865; E RM 6040 *)
new-call           = "NEW" type-expr [ "IN" ident ]                          (* F RM 5866 *)
                   | "NEW" [ "(" ] type-expr "(" index-set { "," index-set } ")" [ ")" ]
                     [ "IN" ident ] ;                                        (* F RM 5876; E RM 5954 *)
dispose-call       = "DISPOSE" ident ;                                       (* F RM 5911 *)
size-call          = "SIZE" ( ident | type-expr ) ;                          (* E RM 4646; RM 4651 *)
```

Notes on the grammar:

- `decl-item` puts `ident ?`, `ident = ident` and `ident := value` in one list because the
  manual's own examples mix them in one declaration (RM 4565, RM 4629).
- The order "PACKED then access" after ARRAY is a guess of the grammar writer. The chapters
  never show both after the ARRAY words. See X-22.
- `type-expr "POINTER"` allows more than the chapters show. Shown are: simple type POINTER
  (RM 4236), type-ident POINTER (RM 4625, 5950), an INTEGER ARRAY POINTER (RM 5923). See X-23.
- A declaration that starts with a type name and a labelled statement both begin
  `ident ":"`. The parser has to know whether the first name is a
  type. See X-24.

---

## 3. Doubtful - must be measured on the real compiler

Each item: what the manual says (in our words), why it is in doubt, where. For a settled item
the probe result is the rule; "Was" says in short what the manual left open.

### 3.1 Two passages disagree

| Id | What | RM |
|---|---|---|
| X-01 | **Settled (QD01):** PLANC-500 G takes a start value on ENUMERATION, POINTER (NIL), BYTE, INTEGER ARRAY, BYTES, RECORD and SET declarations, with no message. Was: RM 3990 limits start values to INTEGER, REAL and BOOLEAN, while the same chapters give start values to ENUMERATION (4200), POINTER (4236), BYTE (4453), arrays (4760), BYTES (5053), records (5252) and sets (5578). | 3990 |
| X-02 | **Settled (QD02, QD03, QD04):** a READ declaration without `:=` is taken with no message: `INTEGER READ : r1`, `INTEGER ARRAY READ : a1(1:10)`, `INTEGER READ ARRAY READ : a2(1:10)`. Was: the READ form and RM 4422 require a start value, but examples at 4954, 4962 and the record component at 5449 have none. | 4405, 4422, 4954, 4962, 5449 |
| X-05 | **Settled (QD05):** `day SET : w1 := (mo,tu)` with round brackets is taken with no message. Was: the general set form (5544) shows no brackets round the member list; the examples and appendix F (14284) use brackets, some printed damaged. | 5544, 5578, 5612, 5659, 14284 |
| X-10 | **Settled (QD47):** `CONSTANT c4 = 1 CONVERT INTEGER4, c5, c6 = -5, c7` is taken: a value may be left out on any later name. Was: the general CONSTANT form makes only the first value optional; rule 2 (4144) and the example at 4152 leave later values out too. | 4124, 4144, 4152 |
| X-11 | **Settled (QD06):** `REAL POINTER : p1, p2 := NIL, p3` is taken: the start value is optional on every name. Was: the general POINTER form makes the start value required on the second and later names; the examples (4237, 6029) leave it out. | 4219, 4237, 6029 |
| X-12 | **Settled (QD07):** a single colon is refused: `INTEGER RANGE (0:10) : r1:5` gives ILLEGAL SYNTAX ":", MISPLACED STATEMENT "" and the warning EXPRESSION DOES NOT STORE A VALUE, all on that line. Only `:=` is the start-value sign. Was: the general INTEGER RANGE form shows the start value after a single colon; both examples use `:=` (4348, 4351). | 4333 |
| X-14 | **Settled (QD08):** `REAL PRECISION (two*2)` with `CONSTANT two = 2` is taken with no message. Was: the text asks for an integer literal (4365, 4372); appendix F allows a constant expression (14104). | 4365, 14104 |
| X-15 | **Settled (QD09, QD10, QD11):** `TYPEOF i2 : a1, a2`, `TYPEOF(i2) : a1` and `TYPEOF i2 ARRAY : a1(0:3)` are all taken with no message. Was: chapter 3 writes TYPEOF without brackets, appendix F (14117) with brackets, and the UG (10542) follows it with ARRAY. | 4518, 14117; UG 10542 |
| X-16 | **Settled (QD12):** `RECORD` / `INTEGER : f1` / `ENDRECORD : d1` written straight into a declaration is taken with no message. Was: RM 5148 requires a record type to be made with TYPE; the UG (10543-10545) writes one straight into a declaration. | 5148; UG 10543 |
| X-17 | **Settled (QF04):** MOD binds to the name just before it, and each name may have its own. In a record `INTEGER1 : c` then `INTEGER2 : a, b MOD 4` has SIZE 6, and `INTEGER2 : a MOD 4, b MOD 4` has SIZE 10: a starts at byte 4 and b at byte 8, so the MOD value counts bytes. No message in either case. Was: the RM form shows MOD once, after the last component list (5167), the text speaks of one component (5257), the UG puts it after one name (6269); the unit was given as bytes by the UG only. | 5167, 5257; UG 6269-6272 |
| X-18 | **Settled (QD32):** `INTEGER RANGE (1:10) SET : s1` (lower bound 1) is taken with no message. Was: the RM requires lower bound 0 and at most 256 values (5551); the UG allows a lower bound above 0, also BYTE and unsigned INTEGER1 as base, and gives a limit one lower (UG 10353-10356). | 5551; UG 10353-10356 |
| X-21 | **Settled (QD33):** `ABS s1` on a set makes PLANC-500 G stop with no summary line (the compile never finishes; nd500x shows the compiler exiting). What ABS counts cannot be measured on this compiler. Was: the operator table (5713) and its example (5720-5735) read as ABS giving the size of the base type, not the number of members now in the set. | 5713, 5734 |
| X-25 | **Settled (QD20, QD34, QD67, QG04):** READ is taken on a POINTER (`INTEGER POINTER READ`), a LABEL inside a routine (`LABEL READ`) and a SET (`INTEGER RANGE (0:7) SET READ`); `VOID READ : v` at module level is taken with no message (QG04). Was: the text first allows access words on some types (3972), then on all simple types (4325), then on simple types only (4418), and the examples use them on arrays and records (4954, 5436). | 3972, 4325, 4418 |
| X-26 | **Settled (probe) (QL01, QL13; PLANC-500 G and PLANC-100 F):** a store into a READ component of a record, `7 =: a1.sn` with `INTEGER READ : sn`, gives ERROR ILLEGAL DATA TYPE "SN"; the other component takes its store. A record with a READ component may have no start value (it reads 0), and a whole-record store `a2 =: a1` is taken and sets the READ component too (prints 3). So the rule is the one of 5449 (the component made READ cannot be stored into); the component named in 5454 is the slip. Was: the text at 5454 names a different component from the one the example above it makes READ (5449). | 5449, 5454 |
| X-27 | **Settled (probe) (QL02, QL03, QL14):** for `INTEGER ARRAY ARRAY ARRAY : c(1:2,1:2,1:3)`, `c(2,1)` (last 1 of 3 left out) is a subarray of one dimension, `c(2,1) =: v` gives v = 7 8 9; `c(2)` (last 2 left out) has two dimensions, `c(2) =: w` with w (1:2,1:3) gives 7 ... 12; `c(2) =: v` with v of one dimension gives ERROR ILLEGAL DATA TYPE "V" (QL03, also on PLANC-100 F). So d dimensions with k left out give d-k. The same arrays' start value as one flat list gives ILLEGAL SYNTAX "" and INCONSISTENT DIMENSIONS "C" (QL02, BUGS.md P6). Was: the rule at 5008 mixes two letters for the number of dimensions. | 5008 |
| X-28 | **Settled (QD36):** `b1 =: b2` with `BYTES : b1(1:4)`, `b2(1:3)` is taken with no message. Was: the example at 4879-4881 copies a 4-element BYTES row into a 3-element array, against the same-index-sets rule of 4912. | 4879-4881, 4912 |
| X-29 | **Settled (QD37, QD58):** the flat list `(1,2,3,4)` for a record of an INTEGER and a 3-element array is refused (ILLEGAL SYNTAX "", EXPECTS ")" ILLEGAL SYNTAX "", MISPLACED STATEMENT "", the warning EXPRESSION DOES NOT STORE A VALUE, ILLEGAL SYNTAX ")"); the bracketed `(1,(2,3,4))` is taken and the program prints 4 for `r1.f2(3)`. Was: the example at 5393 gives an array component of a record its values flat in the outer list, against the one-bracket-level-per-dimension rule of 4738. | 5393, 4738 |
| X-30 | **Settled (probe) (QM24, PLANC-500 G and PLANC-100 F):** with `bright := (ash, yellow)`, `NOT bright =: dark` holds blue and not yellow (prints 0 1). Was: the NOT example (5732) lists a member in the result that is in the operand; a slip in the manual, no effect on syntax. | 5722, 5732 |
| X-31 | **Settled (scan damage, QH13, QM25):** the compiler takes INTEGER2 (QH13), BYTE (QM25), INTEGER1, BYTES and the other types missing from the BNF in many probes; the BNF list is short, not the language. Was: appendix F lists only five standard types (14082) and names a rule by a different name from the one it defines (14113, 14130). The BNF cannot be used as the authority. | 14082, 14113 |
| X-32 | **Settled (QD38):** `INTEGER2 : h1 >= i1` is refused: MISPLACED STATEMENT ">=" and ILLEGAL DATA TYPE ">=". PLANC-500 G has no `>=` equivalence. Was: the UG (6289-6291) describes how an equivalence lines up bits in packed and unpacked records and a second equivalence operator `>=`; the RM knows only `=`. | 4541; UG 6289-6291 |

### 3.2 Printing damage in the manual's scan

The manual's OCR text has damaged characters in many examples. The rows say where, not what
is printed.

| Id | What | RM |
|---|---|---|
| X-03 | **Settled (QD27, QD31):** `INTEGER ARRAY : a1[1:5]` and `a1{1:5}` are both ERROR ARRAY BOUNDS MISSING "A1" (and the later use WARNING NOT PREVIOUSLY DECLARED); only round brackets give bounds. Was: the general array form (4708) uses square brackets that cannot be told apart from the manual's "may be left out" mark; many examples print square or curly brackets where round ones belong (4782, 4785, 5056-5058, 5132, 4631-4633 against 6030-6032, 5612-5618, 5684, 5777-5784, 5840, 5876, 5954, 5941). The set-constant form itself uses round brackets (5755). | as listed |
| X-04 | **Settled (QD57):** `1 :: a` gives WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "::": `::` is not a store operator. Was: the store operator `=:` is printed damaged in many ways - as `::` (4457, 4863-4864, 4946, 5016, 5129-5130, 5420, 5902), as `:=` (4456, 4922, 4926, 4999-5004, 5135, 5899, 6052), as `=` (4871, 5381, 5396), as `=::` (5686, 5692) and as `::=` (5777). Printed right at 4881, 4646, 5051. | as listed |
| X-06 | **Settled (probe) (QN01, QN02, QN16, PLANC-500 G and PLANC-100 F):** a set start value is written `:= (saturday, sunday)`; `sunday IN weekend` is TRUE, `monday IN weekend` FALSE (QN16). `weekend::(saturday, sunday)` as printed gives NOT PREVIOUSLY DECLARED "::" and five more messages (QN02). On PLANC-500 G, QN01 and QN02 end with no summary line because of `ABS` inside `OUTPUT` (real-compiler-faults.md, round 11). Was: The declaration sign `:=` is printed as `::` in set declarations. | 5659-5662, 5684 |
| X-08 | **Settled (probe) (QN03, QN04, PLANC-500 G and PLANC-100 F):** the colon form `address : nd := (20, 10), mine` is taken, and `nd =: mine` copies the whole record (prints 20 10, QN04). `address = nd := (20, 10)` as printed gives 8 messages, the first EXPECTS ":" ILLEGAL SYNTAX "=" (QN03). Ours differs on QN03: BUGS.md B15. Was: The colon after the type is printed as `:=` or `=` in record declarations; one of them reads like an equivalence if taken as printed. | 5393, 5416, 5417 |
| X-09 | **Settled (probe) (QN05, QN06, PLANC-500 G and PLANC-100 F):** a declaration line ending in `&` goes on on the next line (`INTEGER ARRAY : &` then `cube(0:3) := (1, 2, 3, 4)`, prints 4, QN05). Ending it in `6` as printed gives ARRAY BOUNDS MISSING and 11 more messages (QN06): the `6` is the `&` misread. Was: An array declaration line ends in a digit where the continuation mark `&` is expected (4784-4785). Most likely the `&` misread. Not proven. | 4784 |
| X-20 | **Settled (probe) (QN07, QN18, PLANC-500 G and PLANC-100 F):** with the manual's week, weekend and workdays: `week = workdays` FALSE, `weekend >< workdays` TRUE, `weekend < workdays` FALSE, `week >= workdays` TRUE, `week > workdays` TRUE, `weekend <= week` TRUE, `weekend < week` TRUE, `monday IN weekend` FALSE, `monday IN week` TRUE (QN07). So `<` on sets is "a part of, and not equal"; the row the table prints as `<` with TRUE fits `><`. `ABS` of a set of a 7-name ENUMERATION gives 7, the number of possible members, whatever the set holds (QN18). Was: **Relational operators in the set result table** (5668-5677): one operator reads as `<` where `><` gives the stated result, and two carry stray backslashes. Do not take operator spellings from this table. | 5668-5677 |
| X-33 | **Settled (scan damage, QE52 and the QM probes):** `%` starts a comment in every probe (the QM probes carry one on line 2); `//` is ILLEGAL SYNTAX "//" (QE52). So the other marks the scan shows (`\%`, `½`, `//`) are printing damage for `%`. | 4381, 4384, 4623-4649, 5656, 5685 |
| X-34 | **Settled (probe) (QM25, PLANC-500 G and PLANC-100 F):** `#z =: c` with c a BYTE is taken and prints 122, the code of z: `#` is the mark. The pound sign of appendix F cannot be typed in 7-bit ASCII and was not tried. Was: chapter 3 uses `#` (4453, 4456), appendix F a pound sign (14060). | 4453, 14060 |
| X-35 | **Settled (scan damage, text only):** the word `where` that starts the list of terms below stands at the end of the ENUMERATION form (RM 4174). A compiler reads no such word, so no probe can show it; the form itself is measured by the ENUMERATION probes (QD56, QM24, QM29). | 4174 |
| X-36 | **Settled (QG19):** a pointer on the left of IN with a pointer implied range on the right is taken: with head pointing at n1, n1.link at n2 and n2.link NIL, `q IN head:link` with q = ADDR n2 is TRUE (QG19). Was: the IN note (5645) has a stray comma in "INTEGER RANGE" and names POINTER, though no set of pointers exists (D-112). | 5645 |
| X-37 | **Settled (QD39):** three values for a record of two REALs are refused: EXPECTS ")" ILLEGAL SYNTAX ",", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "", ILLEGAL SYNTAX ")". Was: the vehicle example (5321-5322) gives seven values for a record of six components, most likely decimal points read as commas. | 5321-5322 |
| X-38 | **Settled (QD56):** a name twice in one ENUMERATION list is refused (ILLEGAL SYNTAX "BLUE" and eight more messages on the line), and PLANC-500 G then never finishes (no summary line, stopped by the time limit). Was: the example at 4825 lists one name twice, while the text below needs five different names. Damage or slip. | 4825-4832 |
| X-39 | **Settled (scan damage, text only):** the pointer to the section on Boolean literals prints the section number as `26` (RM 4110). It is a cross reference in the text; nothing a compiler does depends on it, so no probe can show it. | 4110 |
| X-40 | **Settled (scan damage, text only):** pages lost in the scan; no probe can bring them back. Manual page 81, the page just before chapter 3 (RM 3914-3916), holds no manual text in the OCR file; manual page 135 (RM 6081-6087) is empty. | 3914-3916, 6081 |
| X-41 | **Settled (scan damage, text only):** letter `l` and digit `1` are mixed in example names (4083-4084, 4380-4383, 5951, 4900); no probe can settle which was meant, and none is needed - the probes use their own names. Do not copy names from the examples into tests without checking. | as listed |

### 3.3 The manual is silent - the parser or checker must still decide

| Id | What | RM |
|---|---|---|
| X-07 | **Settled (QD21):** `INTEGER : i1, i2, i1` gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "I1" (a warning, not an error). Was: an example (4044) declares one name twice in one list; damage or allowed? | 4044 |
| X-13 | **Settled (QD22):** `INTEGER RANGE (-10:990000) : d1 := 999999` is taken with no message: a start value outside the range is not checked. Was: an example (4348) has a start value outside its range; RM 4355 speaks only of values too big for the storage. | 4348, 4355 |
| X-19 | **Settled (QD13, QD14, QD15):** keywords are case-blind (`integer : a1`, `INTEGER range(0:5) : b1` taken), and so are names: `INTEGER : Abc` then `INTEGER : ABC` gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "ABC". Was: the manual writes some keywords in lower or mixed case (5588; UG 10362, 10542) and gives no rule. | 5588 |
| X-22 | **Settled (QD16, QD17):** `INTEGER ARRAY PACKED READ` and `INTEGER ARRAY READ PACKED` are both taken with no message. Was: the order of PACKED and an access word after ARRAY is never shown; for RECORD, appendix F (14203) and the UG (9899) allow any order. | 4949, 5085, 14203 |
| X-23 | **Settled (QD18, QD19, QD20):** `INTEGER POINTER POINTER : pp`, `INTEGER READ POINTER : p1` and `INTEGER POINTER READ : p1 := NIL` are all taken with no message. Was: the text allows any type before POINTER (4226) but shows only simple types, type names and an INTEGER ARRAY POINTER; a pointer to an array carries no bounds (5923, 5950). | 4226, 5923, 5950 |
| X-24 | **Settled (QD55):** an undeclared name followed by `:` at the start of a statement in a routine (`foo : 1 =: a`) gives ERROR NOT PREVIOUSLY DECLARED "FOO", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "" and ERROR ILLEGAL SYNTAX "=:". Was: a name and a colon start both a declaration by type name (4495) and a labelled statement (4288); the manual gives no rule but what the name was declared as. | 4288, 4495 |
| X-42 | **Settled (QD29):** a start value on an equivalence, `INTEGER : i2 = i1 := 3`, is refused: ILLEGAL SYNTAX ":=", MISPLACED STATEMENT "", WARNING EXPRESSION DOES NOT STORE A VALUE. Was: the equivalence sign is the same character as the CONSTANT value sign and the equal operator; start values with equivalence are touched only for records (5255); what the right side may be is not stated. | 4541, 5255 |
| X-43 | **Settled (QD40, QD41, QD59):** a later declaration of another type (`INTEGER : x?`, then `INTEGER2 : x`) is WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "X"; a predeclaration never declared is WARNING NOT PREVIOUSLY DECLARED "Y" on the ENDMODULE line; `INTEGER ARRAY : a1(1:10)?` with bounds, then the same declaration, is taken. A declaration in another module not measured. Was: the manual does not say whether the real declaration must repeat the type, whether bounds may stand in the `?` form, or what happens when the real declaration never comes. | 4572-4586 |
| X-44 | **Settled (QD24):** the same enumeration name in two lists is refused at the second (ILLEGAL SYNTAX "RINGNES" and eight more messages), and PLANC-500 G then never finishes (no summary line, stopped by the time limit). Was: examples reuse names across ENUMERATION lists (4200-4201); the largest number of names is left to appendix C (4194). | 4194, 4200-4201 |
| X-45 | **Settled (QD60):** two RECORD types with the same body are different types: `a =: b` is ILLEGAL DATA TYPE "B" (name equality). Two ENUMERATION lists with the same names cannot be written at all (X-44). Was: the manual (4497-4503) does not say whether types are equal by name or by structure. | 4497-4503 |
| X-46 | **Settled (QD42):** `a(1:3) =: b(1:2)` (lengths 3 and 2) is taken with no message. Was: whole-array copy needs the same index sets (4912), but the subarray example (4999) copies equal lengths with different bounds; different lengths are not covered. | 4912, 4999 |
| X-47 | **Settled (QE50):** the left side is the source: `a(1:2) =: b(3:4)` copies a(1), a(2) into b(3), b(4). Was: the subarray copy example (4999) is printed with a damaged operator, so its direction could not be read; the UG (7172) prints `=:`. | 4999; UG 7172 |
| X-48 | **Settled (QD43, QD44):** a short string fills the rest with binary zero (`BYTES : b1(1:4) := 'ab'`: b1(3) and b1(4) are 0); a too-long one, `BYTES : b1(1:2) := 'abcd'`, is ERROR INITIALIZATION VALUES OVERFLOW DECLARED SIZE "B1". Was: examples (5252, 5379) put short strings into longer BYTES without saying what fills the rest; RM 4742 says binary zero for short array lists in general. | 5252, 5379, 4742 |
| X-49 | **Settled (QF03, QF34, QF36, QF37):** ragged lists are refused. `INTEGER ARRAY ARRAY : a := ((1,2),(3,4,5))` and `BYTES ARRAY : ba := ('ab','cde')` give ERROR INITIALIZATION VALUES OVERFLOW DECLARED SIZE "A" ("BA") on the declaration and MISPLACED STATEMENT on the first statement of the program (QF03, QF34). With lists of equal length, `((1,2),(3,4))` and `('ab','cd')`, there is no message and the bounds are 0 to 1 (MAXINDEX gives 1; QF36, QF37). Was: implied bounds for ragged lists are not stated. | 4744 |
| X-50 | **Settled (QD26):** `INTEGER ARRAY : a1 (1:5)` with a space is taken with no message. Was: examples print a space between a name and its index brackets in some places and not in others (5047, 5085, 5198, 5018). | 5018, 5085, 5198 |
| X-51 | **Settled (QD61):** `TYPE day = ENUMERATION (mo, tu,` with `we, th)` on the next line and no `&` is taken: an open bracket lets the line run on. Was: one example uses the continuation mark (4830), others break a bracketed list over lines without it (4916-4920, 5657-5663). | 4830, 4916-4920, 5657-5663 |
| X-52 | **Settled (QD28):** a comment behind a TYPE on its line and a comment line inside a RECORD body are taken with no message. Was: shown in examples (4492, 5448, 5450), not stated. | 4492, 5448 |
| X-53 | **Settled (QD62, QD63):** a CONSTANT and a TYPE inside a RECORD body are taken with no message. Routines in a record not measured. Was: chapters 3-4 show only data declarations in a record body; appendix F allows data declarations in the base form (14204) and any declaration in the variant form (14232); the UG has routines and a PUBLIC list in records (UG 9834-9849, 9986-10007). | 5163, 14204, 14232 |
| X-54 | **Settled (probe) (QG05, QG06, QJ07, QM11):** a variant component with the name of a base component gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "A" at the component (QG05). A variant of a variant is taken: base a, variant b, variant of that c, start values `(1,2,3)` in one flat list, SIZE 12, components 1, 2, 3 (QG06). `TYPE var1 = base RECORD PACKED` is taken: start values `(1,2)`, SIZE 8, components 1, 2 (QJ07). With BOOLEAN components (QM11): base of four BOOLEANs SIZE 16, the PACKED variant adding one BOOLEAN SIZE 17, a PACKED record of the five BOOLEANs SIZE 1 on PLANC-500 G (PLANC-100 F: 8, 10, 2): PACKED on a variant packs only the variant's own part, not the base part, as UG 10021 says. Was: the RM chapters do not say whether a variant may reuse a base component name (5181 hints not), be made of a variant, or pack its base part; the UG (10021) answers the last two. | 5181, 5267; UG 10021 |
| X-55 | **Settled (QD45):** two values for a record of three INTEGERs are refused: ILLEGAL SYNTAX ")" twice. Was: records need a value for every component (5237) while short array lists are allowed (4742); whether the count is checked was not stated. See X-37. | 5237, 4742 |
| X-56 | **Settled (QD46, QD47):** CONSTANT in a routine body is taken; after `c4 = 1 CONVERT INTEGER4` the next unvalued constant is 2, after `c6 = -5` it is -4. Was: chapter 3 does not give the scope or place of CONSTANT, allows only integer, real and Boolean values (4132), and does not say what follows a CONVERT or negative value. | 4132, 4144 |
| X-57 | **Settled (QD64):** `INTEGER ARRAY : a1(0:SIZE INTEGER)` is taken; MAXINDEX gives 4. Was: operators in bounds are shown (3887); standard routines in bounds are not stated. | 3887, 4716 |
| X-58 | **Settled (QF01, QF02):** `INTEGER RANGE (0:200)` takes 1 byte (SIZE 1) and holds 200 (prints 200), so a range from 0 up is stored unsigned; `(0:127)` takes 1 byte, `(-10:990000)` 4 (QF01). `INTEGER RANGE (5:1)` (lower above upper) gives no message and the variable holds 3 (QF02). Was: the manual's size remarks (4352, 4767, 4819-4821) suggest unsigned storage and bit counts that fit only packed data; a reversed range is not covered. | 4343, 4352, 4767 |
| X-59 | **Settled (QG07, QG08):** no limit message at these values: `REAL PRECISION (20)` is taken with no message and its SIZE is 8 (QG07); `INTEGER RANGE (0:5000000000)` is taken with no message and its SIZE is 4 (QG08). Was: both limits are left to appendix C (4372). | 4343, 4372 |
| X-60 | **Settled (QD49):** `SIZE rl1` and `SIZE(rl1)` both give 4 for a REAL; `SIZE INTEGER2` gives 2. Was: only SIZE of a name without brackets is shown (4646). | 4646, 4651 |
| X-61 | **Settled (QD50):** `ADDR r1.f2 =: p` is ILLEGAL DATA TYPE "P": ADDR binds first, so the value is `(ADDR r1).f2`, an INTEGER. Was: one example (5349) writes ADDR of a component without brackets; which binds first was not stated. | 5349 |
| X-62 | **Settled (QD65):** `5 =: IND(p).f` (a dot on IND) stores into the record. Was: a dot on a pointer to a pointer or on IND is not stated; an array element through a pointer is shown with a space (5957). | 5343, 5957 |
| X-63 | **Settled (QD30, QD34, QD35):** `LABEL READ : l1` inside a routine is taken with no message; any LABEL declaration at the module level is MISPLACED STATEMENT "LABEL"; a LABEL declared and never placed gives WARNING NOT PREVIOUSLY DECLARED "L1" on the ENDROUTINE line. Was: the manual (4291) requires a declaration only for labels used by GO, and says nothing of other parts on a LABEL declaration. | 4291 |
| X-64 | **Settled (QD23):** `VOID : v1` is taken with no message. Was: the VOID form (4304) is the bare word; a declaration with names was not stated. | 4301-4304 |
| X-65 | **Settled (QD66):** `ts(1,3) =: s` as the first statement of a routine is read as a declaration: EXPECTS ":" ILLEGAL SYNTAX "(", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "(", the warning EXPRESSION DOES NOT STORE A VALUE, ILLEGAL SYNTAX ")". In round brackets it is taken (expressions-statements.md D-35, QE47). Was: the manual (5787) forbids an unnamed set constant as the first statement of a routine unless bracketed, with no reason given (it is the X-24 clash). | 5787 |
| X-66 | **Settled (QD51):** `days : s1 := days(mo,tu)` (the set type in front of the list) is refused: ILLEGAL SYNTAX "". Was: declarations use a bare list and statements the type in front (5689-5695); the second form as a start value was not stated. | 5689 |
| X-67 | **Settled (QD52):** `BYTE : b1 := 65` and `INTEGER : i1 := #A` are both taken; both print 65. Was: not shown. | 4453 |
| X-68 | **Settled (QD53):** `INTEGER : a1 ; REAL : r1` on one line is taken with no message. Was: what ends a declaration is a chapter 2 matter; chapters 3-4 show one per line. | - |
| X-69 | **Settled (probe) (QH16, QH17, QM12, QO01):** `ADDR n =: q` with n a data element of the module, then `DISPOSE q`, is taken with no message (QH16); the program then stops in nd500x with an MMU trap at address 4. `NEW (INTEGER) IN heap =: q` is taken and the stored value reads back (QH17). Two `NEW (INTEGER) IN heap` into `INTEGER ARRAY : heap(0:99)`, all zero before: heap(0) and heap(1) then hold 134219032 and 134219332 (two numbers 300 apart), the first INTEGER lies at heap(20) and the second at heap(23) (QM12, PLANC-500 G). The same two NEWs into `heap(0:9)` stop the program in nd500x with an MMU trap at address 4 and nothing printed. NEW takes no start value: `NEW (INTEGER := 7) IN heap` gives EXPECTS ")" ILLEGAL SYNTAX ":=" and ILLEGAL SYNTAX ":=" on PLANC-500 G and PLANC-100 F (QO01; ours the same). Was: the manual does not say how NEW uses up the INTEGER array (5902), whether NEW takes a start value, or whether DISPOSE works on data made on the stack (5908). | 5902, 5908 |
| X-70 | **Settled (QD54):** a name with underscores (`week_end_x`) is taken. Was: names with underscores appear in examples (4199, 5085, 5923); allowed characters are a chapter 2 matter. | 4199 |

---

## 4. Machine-dependent

What chapters 3 and 4 (and the UG places named) say, in our words. The full tables are in RM
appendix C, which is not part of this file. "All" means the text names no CPU. Nothing in
this table is measured unless it says so; for measured sizes see X-58, X-59 and X-54.

| Item | What the manual says | CPU | Source |
|---|---|---|---|
| INTEGER1 | 8-bit field, -128..127 | all | RM 4021-4023 |
| INTEGER2 | 16-bit field, -32768..32767 | all | RM 4025-4027 |
| INTEGER4 | 32-bit field, -2147483648..2147483647 | all | RM 4029-4031 |
| INTEGER (plain) | the same as one of the three sizes, chosen by the machine; which one per CPU is in appendix C | each differs | RM 4033 |
| REAL8 | 64-bit field, 10**-76..10**76, 15 significant digits | all | RM 4070-4072; UG 9944-9958 |
| REAL (plain) | 32, 48 or 64 bits, by machine and floating-point hardware | each differs | RM 4075 |
| REAL (plain), UG | 32 bits on MC680x0, Intel 80x86 and ND-500(0). On ND-1x0 either 32 or 48 bits. | MC68000, ND-500, ND-100 | UG 9922 |
| 48-bit real | ND-1x0 only | ND-100 | UG 9938 |
| REAL PRECISION (4) | needs a 32-bit real | not stated | RM 4380-4381 |
| REAL PRECISION (8) | needs a 48-bit real (which exists on ND-100 only, per UG 9938) | not stated; by the UG it can only be ND-100 | RM 4383-4384 |
| Largest PRECISION number | set by machine and floating-point hardware; number not given | each differs | RM 4372 |
| INTEGER RANGE storage | the fewest storage units that hold every value of the range | all | RM 4343 |
| INTEGER RANGE (-10:990000) | needs a 32-bit integer (measured SIZE 4, X-58) | not stated | RM 4348-4349 |
| INTEGER RANGE (0:200) | needs at least 8 bits (measured SIZE 1, X-58) | not stated | RM 4351-4352 |
| BYTE | the same as INTEGER RANGE (0:255); in BYTES each character is an unsigned 8-bit integer | all | RM 4446, 5034 |
| ENUMERATION | normally held in integer-size storage, which sets the largest number of names | each differs (appendix C) | RM 4184-4194 |
| ENUMERATION of 4 names, unpacked array | 16 bits per element | ND-100 | RM 5484-5487 |
| ENUMERATION of 4 names, PACKED array | 8 bits per element, 5 words for 10 elements | ND-100 | RM 5488-5489 |
| ENUMERATION of 4 names in RECORD PACKED | 2 bits in place of 16 | ND-100 | RM 5495 |
| BYTE in RECORD PACKED | 8 bits in place of 16 | ND-100 | RM 5496 |
| BOOLEAN in RECORD PACKED | 1 bit in place of 16 | ND-100 | RM 5497 |
| INTEGER1 ARRAY PACKED (1:500) | 250 words | ND-100 | RM 5473-5474 |
| INTEGER1 ARRAY (1:500), not packed | 500 words, half of each word used | ND-100 | RM 5475-5476 |
| BITS | one bit per element, elements in successive bits | all | RM 5117 |
| PACKED rules in full | in appendix C for ND-100, ND-500 and MC68000, not here | ND-100, ND-500, MC68000 | RM 5501 |
| Packed record layout | Fields are given space from bit 31 down to bit 0. A component that does not fit in what is left of the 32-bit word starts a new word at the next byte boundary. At most 7 bits are left unused per component. | ND-500 | UG 9602-9607 |
| Packed array lower bound | No index range of a PACKED array of two-byte integer subtypes may start below zero. The first element of a packed integer array has to fall on an odd byte; with several dimensions, choose the last dimension's lower bound and its count of index values as whole multiples of the elements that fit in one word. | ND-100 | UG 7179-7181 |
| Last dimension of a BYTES ARRAY | limits set by the ND-100 hardware, described on manual page 235 (outside these chapters) | ND-100 | RM 4886, 5351 |
| Packed layout in general | differs from CPU to CPU, with no simple rule | each differs | UG 9600, 6258 |
| Equivalence in records | Unpacked: lined up on the most significant bit. Packed: lined up on the least significant bits. | not stated | UG 6289 |
| Equivalence of different-size data | result depends on the storage layout of the machine | each differs (appendix C) | RM 4551 |
| Pointer size | depends on the type pointed at; per machine in appendix C | each differs | RM 4240 |
| Pointer comparison | pointers are compared as unsigned integers; their size is per machine | each differs | RM 4263-4265 |
| Record alignment | as appendix C; MOD overrides (measured in bytes, X-17) | each differs | RM 5257 |
| Set over integers | at most 256 values, 0..255 (lower bound above 0 is taken, X-18) | all | RM 5551 |
| Set storage | one mark per possible member; real size in appendix C | each differs | RM 5563 |
| Array element order | last index changes fastest (as Pascal, unlike FORTRAN) | all | RM 4738-4740 |
| Array storage | one element's storage times the number of elements | all | RM 4736 |
| Unset array elements | binary zero | all | RM 4742 |
| SIZE | counts in bytes | all | RM 4639 |
| Start value too large | no compile error, the value is cut down; at run time only the hardware's own checks | all | RM 4035, 4077, 4355, 4386 |
| FREE_P | points just after the loaded PLANC library routines; the library must be loaded last | not stated | RM 5918 |
