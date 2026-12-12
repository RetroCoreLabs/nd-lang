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

- "Syntax form" is what the manual prints. In the manual's own notation `[ ]` means
  "may be left out" and `...` means "may be repeated".
- "Example" is copied from the manual letter for letter, OCR damage and all.
  **Nothing is repaired in the tables.** Where the printed text looks damaged, the row
  says "see X-nn" and the damage is listed in the section "Doubtful".
- "not stated" means the two chapters do not say it.

Not found in chapters 3 and 4 of the RM (so no rules here): `USING`, routines as record
components, `EXPORT`, `UNSIGNED`, `PUBLIC`. `IMPORT` appears once (D-134).

---

## 1. Rule tables

### 1.1 General

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-001 | The simple types are INTEGER, REAL, BOOLEAN, LABEL, VOID, ENUMERATION, POINTER. The composite types are ARRAY, RECORD, SET, ROUTINE. | - | 3941-3966 | - |
| D-002 | Three modifiers exist: RANGE (INTEGER only), PRECISION (REAL only), access (READ / WRITE) for "some simple and composite data types". | - | 3968-3972, 4319-4325 | - |
| D-003 | A declaration names one or more identifiers of one type, sets storage aside, and may give each identifier a start value. | `data-type : ident[:=lit-exp] [,ident[:=lit-exp] ] ...` | 3976-3988 | `INTEGER : int1,int2,int3,int1:=45,int4` (RM 4044, see X-07) |
| D-004 | The manual says a start value is valid only for INTEGER, REAL and BOOLEAN. Later text gives start values to other types as well. See X-01. | - | 3990 | - |
| D-005 | A start value "should normally" be used at the outer level of a module. Inside a routine an identifier with a start value must be declared READ. | - | 3992 | - |

### 1.2 INTEGER, INTEGER1, INTEGER2, INTEGER4

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-006 | INTEGER holds whole numbers. The start value is an integer literal expression. | `INTEGER : ident[ :=lit-exp] [,ident[ :=lit-exp] ] ...` | 4006-4015 | `INTEGER : int1,int2,int3,int1:=45,int4` |
| D-007 | INTEGER1 is stored in an 8-bit field, values -128 to 127. | `INTEGER1 : ...` | 4021-4023 | `INTEGER1 : int8b:= -22` |
| D-008 | INTEGER2 is stored in a 16-bit field, values -32768 to 32767. | `INTEGER2 : ...` | 4025-4027 | `INTEGER2 : int16b` |
| D-009 | INTEGER4 is stored in a 32-bit field, values -2147483648 to 2147483647. | `INTEGER4 : ...` | 4029-4031 | `INTEGER4 : int32b` |
| D-010 | Plain INTEGER is the same as one of the three variants. Which one depends on the machine. | - | 4033 | - |
| D-011 | A start value too big for the type is NOT a compile error. "Some form of truncation will occur." No run-time check beyond what the hardware gives. | - | 4035 | - |

### 1.3 REAL, REAL8

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-012 | REAL holds floating-point values. The start value is a real literal expression. | `REAL : ident[:=lit-exp] [,ident[:=lit-exp] ] ...` | 4052-4063 | `REAL : r1,r2,rinit1:=45.0,rinit2:=2.65E-8,r13` |
| D-013 | REAL8 is stored in a 64-bit field, range 10**-76 to 10**76, 15 significant digits. | `REAL8 : ...` | 4067-4072 | `REAL8 : r164b:= -22.765E24` |
| D-014 | Plain REAL is 32, 48 or 64 bits, by machine and floating-point hardware. | - | 4075 | - |
| D-015 | A start value too big for the type is NOT a compile error; it is cut down in a way the manual does not describe. | - | 4077 | - |

### 1.4 BOOLEAN

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-016 | BOOLEAN holds TRUE or FALSE. The start value is a Boolean literal expression (operators allowed). | `BOOLEAN : ident[ := lit-exp] [, ident[ := lit-exp] ] ...` | 4097-4117 | `BOOLEAN : blinit1 := TRUE, blinit2 := FALSE AND TRUE` |

### 1.5 CONSTANT

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-017 | CONSTANT gives names to values fixed at compile time. No type word and no colon. The value sign is `=`, not `:=`. | `CONSTANT ident[=lit-exp] [, ident=lit-exp] ...` (see X-10) | 4121-4132 | `CONSTANT int1=23, rl1=3.14, bl1=TRUE` |
| D-018 | The type of the constant is the type of its literal expression: integer, real or Boolean. | - | 4132, 4142 | `CONSTANT rl3=rl1*rl2, bl3=bl1 AND bl2` |
| D-019 | With `=value` left out, the constant is an integer one higher than the previous INTEGER value in the same CONSTANT statement. Real and Boolean entries in between are skipped. With no earlier integer in the statement the value is 0. | `CONSTANT ident [, ident] ...` | 4144, 4152-4153 | `CONSTANT zero, rl2=1.1, one, bl2=FALSE, two` |
| D-020 | A constant may be used in the literal expression of a later constant, also inside the same statement. | - | 4155-4161 | `CONSTANT four=4, five, nine=four+five` |
| D-021 | `CONVERT type` in the literal expression forces the size the constant takes when used. | `ident=lit-exp CONVERT type` | 4163-4166 | `CONSTANT c4=1 CONVERT INTEGER4` |

### 1.6 ENUMERATION

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-022 | ENUMERATION holds one value out of a listed set of names. | `ENUMERATION ( en-lit-list ) : ident[:=en-id-val] [,ident[:=en-id-val] ] ...` | 4171-4182 | `ENUMERATION (saturday,sunday) : weekend_days,days` |
| D-023 | Only names from the list of this declaration are valid values. The start value must be one of them. | - | 4182-4184 | `ENUMERATION (ringnes,becks,fosters) : goodbeer:=ringnes` |
| D-024 | The order of the list gives the order used by the relational operators, PRED and SUCC. (From section 2.12.) | - | 3840, 4206 | `red,dark_blue,green,purple` |
| D-025 | An enumeration is "usually" held in integer-size storage, and that size limits how many names the list may have. The number is not given here. | - | 4184, 4194 | - |

### 1.7 POINTER

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-026 | `type POINTER` holds the address of a data-element of that type (the "qualification"). `d-type` is "any valid data type". | `d-type POINTER : ident[:=p-ident] [,ident:=p-ident ...]` (see X-11) | 4216-4228 | `INTEGER POINTER : intptr1,intptr2:=int2` |
| D-027 | `NIL` means "points at nothing". It may be a start value and may be stored at run time. | `:=NIL` | 4230 | `REAL POINTER : rlptr1,rlptr2:=NIL` |
| D-028 | A start value that is a plain identifier means the address of that identifier. It is the same as writing `ADDR(ident)`. | `:=ident` or `:=ADDR(ident)` | 4228, 4242, 4255-4256 | `INTEGER POINTER : ip1:=int  % has the same effect as` / `INTEGER POINTER : ip1:=ADDR(int)` |
| D-029 | ADDR of a literal is allowed as a start value, if the compiler can work the parameter out. The pointer then holds the address of that constant. | `:=ADDR(literal)` | 4242, 4258-4260 | `INTEGER POINTER : ipt10:=ADDR(10)` |
| D-030 | Pointers may be used with all relational operators. They are compared as unsigned integers. | - | 4263-4265 | - |
| D-031 | A pointer implied range `ptr1 : ptr2` names a linked list. Walking it stops at a NIL pointer. | `ptr1 : ptr2` | 3865, 3878, 4279-4281 | `frontptr INSERT listhead:linkptr` (RM 6040) |

### 1.8 LABEL

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-032 | LABEL declares identifiers that have no data-element. A label must be declared if a GO statement refers to it. | `LABEL : ident [,ident] ...` (form taken from the example; no general form printed) | 4285, 4291-4297 | `LABEL : lab1,loop,next` |
| D-033 | A label may only stand at the start of an executable statement, followed by a colon. | `label-ident : executable-statement` | 4285-4289 | - |

### 1.9 VOID

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-034 | VOID marks "no data-element here" where one could stand. Used in routine declarations. | `VOID` | 4301-4307 | `ROUTINE VOID,VOID : rt2?` (RM 4594) |

### 1.10 INTEGER RANGE

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-035 | INTEGER RANGE limits an integer to a lower and an upper bound. Both bounds are integer literal expressions. | `INTEGER RANGE (int-lit-exp : int-lit-exp) : ident[:int-lit-exp] [,ident[:int-lit-exp] ]...` (start value printed with `:`, see X-12) | 4329-4341 | `INTEGER RANGE (0:200) : int1,int2:=148` |
| D-036 | Storage is the smallest number of storage units that holds every value of the range. | - | 4343 | `INTEGER RANGE (-10:990000) : dblint1,dblint2:=999999` (see X-13) |
| D-037 | A start value too big for the storage is NOT a compile error; "some form of truncation will occur". No range check at run time beyond the hardware's. | - | 4355 | - |

### 1.11 REAL PRECISION

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-038 | REAL PRECISION sets the largest number of significant digits. The number is an integer LITERAL (the text does not say literal expression; the BNF says constant expression, see X-14). | `REAL PRECISION (int-lit) : ident[:=real-lit-exp] [,ident[:=real-lit-exp] ] ...` | 4363-4374, 14102-14104 | `REAL PRECISION (4) : r11,r12:=99.99` |
| D-039 | The number must be less than or equal to a limit set by the machine and the floating-point hardware. The limit is not given here. | - | 4372 | - |
| D-040 | Storage is the smallest number of storage units that gives the asked-for digits. A start value that is too big is not a compile error. | - | 4376, 4386 | `REAL PRECISION (8) : r13,r14:=919.99129` |

### 1.12 Access modes READ and WRITE

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-041 | READ: the value cannot be changed while the program runs, so the declaration must give a start value. In the printed form `:=lit-exp` is not optional. See X-02. | `data-type READ : ident:=lit-exp[,ident:=lit-exp] ...` | 4405, 4422 | `REAL READ ARRAY : rlarr1(1:2):=(8.0,9.0)` (RM 4906) |
| D-042 | WRITE: values can only be stored into the data-element. The printed form has no start value. | `data-type WRITE : ident[,ident] ...` | 4411, 4424 | none printed in these chapters |
| D-043 | With no access word, access is both READ and WRITE. Formal parameters of routines are the exception (chapter 7). | - | 4426 | - |

### 1.13 BYTE

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-044 | BYTE is a predefined type, the same as `INTEGER RANGE (0:255)`. | `BYTE : declaration-list` | 4444-4446 | `BYTE : ch1,ch2,ch3` |
| D-045 | A BYTE may take a character literal as start value and may be used as an integer with the integer operators. | `BYTE : ident:=#c` | 4448-4457 | `BYTE : chinit:=#z % an initialized byte data-element` |

(BYTES and BITS are in 1.19 and 1.20.)

### 1.14 TYPE

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-046 | TYPE gives a name to a type. The right side is a simple, predefined or modified type, or a type name defined earlier. (Array, record and set forms: D-068, D-092, D-118.) | `TYPE new-type-ident = data-type` | 4479-4486 | `TYPE mychar = INTEGER RANGE (0:127)` followed on the same line by a comment (RM 4492) |
| D-047 | TYPE makes no data-element and sets no storage aside. | - | 4488, 4814, 5181, 5605 | - |
| D-048 | A type name is then used in the place of the type word in a declaration. | `type-ident : ident-list` | 4494-4498 | `mychar : ch1,ch2,ch3` |
| D-049 | `TYPE B=A` where A is a record type is illegal, but the compiler gives no error message. (Appendix G item 8.) | - | 14605-14611 | `TYPE B=A % illegal TYPE declaration.` |

### 1.15 TYPEOF

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-050 | `TYPEOF ident` stands where a type word stands and means "the type of that earlier declared identifier". | `TYPEOF p-ident : ident-list` (the BNF prints it with parentheses, see X-15) | 4515-4534, 14116-14117 | `TYPEOF int2 : id1,id2` |

### 1.16 Equivalence `=`

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-051 | `ident = earlier-ident` in a declaration makes the new data-element start at the same storage location as the earlier one. The types need not match. | `data-type : identifier = previous-identifier` | 4538-4549, 14136 | `REAL    : rl1,rl2=int1` |
| D-052 | The two data-elements need not have the same length. The manual does not say what happens to the storage after the shorter one. | - | 4551, 4568 | - |
| D-053 | Inside a record, when components are made equivalent and start values are given, only the first declaration of the storage may have a start value. | - | 5255 | none printed |

### 1.17 Predeclaration `?`

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-054 | A predeclaration has the form of the real declaration with `?` after the name. It must come before the first use. The real declaration must follow later in the same module. | `data-type : ident?` | 4572-4586, 14138 | `INTEGER : int1?` |
| D-055 | Routines can be predeclared the same way; the predeclaration has no body and no ENDROUTINE. | `ROUTINE in,out : name?` | 4588-4609, 14478-14480 | `ROUTINE VOID,VOID : rt2?` |
| D-056 | Several names can be predeclared in one list. Used to build a static linked list whose records point at each other. | `type : a?,b?,c?` | 4619-4635 | `myrecord : r1?,r2?,r3? \% predeclaration of data-elements` |

### 1.18 SIZE

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-057 | `SIZE ident` gives the number of BYTES of storage of that data-element. Works for composite data-elements as well. | `SIZE ident` | 4639-4649 | `SIZE rl1 =: realsize` |
| D-058 | The parameter may also be a user type name from a TYPE specification, or "any data type keyword". | `SIZE type` | 4651 | none printed |

### 1.19 ARRAY

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-059 | An array declaration is: element type, one or more ARRAY words, colon, then one or more array names each with its own bounds and optional start values. | `data-type ARRAY [ARRAY] ... : array-decl[,array-decl] ...` with array-decl = `ident[low-bnd:up-bnd[,low-bnd:up-bnd]..]:=[value-list]` (see X-03 for the brackets) | 4693-4717 | `REAL ARRAY : vector1(1:11), vector2(-5:5)` |
| D-060 | ARRAY is written once per dimension. There must be one index set (`low:up`) per dimension, in round brackets after the name. | - | 4704, 4719 | `BOOLEAN ARRAY ARRAY : bool2(1:5,1:10)` |
| D-061 | Each bound is a literal expression giving an integer or an enumeration value. Both bounds of one index set must be of the same type. Negative lower bounds are allowed. | `low-bnd:up-bnd` | 4716-4717 | `INTEGER ARRAY : aren2(red:blue):=(2,3,5)` |
| D-062 | The start-value list holds literal values or literal expressions of the element type, in round brackets, split by commas. | `:=(v, v, ...)` | 4730-4734 | `INTEGER ARRAY : ar1(1:5), ar2(1:4):=(-2,4+two,21,-108)` |
| D-063 | Values fill the array with the LAST index changing fastest. A multi-dimension list must have one level of round brackets per dimension. (BYTES is the exception, D-084.) | `:=((..),(..))` | 4738-4740 | `artype : ar1(red:blue,red:pink) &` / `:=( (1,2,3,4,5),(6,7,8,9,10) )` (RM 4830-4831) |
| D-064 | A list with fewer values than elements sets the first elements; the rest are binary zero. With brackets, the first few elements of each inner group can be set. | - | 4742 | `REAL ARRAY : aren1(yellow:white):=(1.0,2.0,3.0)` |
| D-065 | With a start-value list the index sets may be left out. The bounds are then 0 to (number of values - 1), per dimension. | `ident:=(value-list)` | 4744, 4762-4765 | `INTEGER ARRAY : ar3:=(-2,4+two,21,-108)` |
| D-066 | The element type may be a modified type. | `INTEGER RANGE (a:b) ARRAY : ...` | 4767-4768 | `INTEGER RANGE (1:63) ARRAY : modint(1:3):=(2,4,6)` |
| D-067 | The element type may be simple, composite (array, record) or predefined. | - | 4673, 4703 | `person ARRAY : teammembers (1:30)` (RM 5219) |
| D-068 | An array TYPE names the element type and the number of ARRAY words only. Bounds are NOT part of the type; each declaration of the type gives its own index sets (written out or implied by start values), one per ARRAY word. | `TYPE type-ident = data-type ARRAY[ ARRAY] ...` | 4798-4812 | `TYPE ivector = INTEGER RANGE (0:127) ARRAY` / `ivector : ivc1(1:10),ivc2(1:100)` |
| D-069 | An element is named by the array name and one index expression per index set, in round brackets. Each index expression is integer or enumeration, matching the index set. | `array-ident(index-expr[,index-expr] ...)` | 4844-4856 | `TRUE::bool1(1+1)  % is the same as the previous statement` (see X-04) |
| D-070 | An access word BEFORE the ARRAY words applies to each element. `READ` there means no single element can be stored into. | `data-type READ ARRAY : ...` | 4904-4908 | `REAL READ ARRAY : rlarr1(1:2):=(8.0,9.0)` |
| D-071 | A whole array may be copied to another with the store operator only if both have the same element type, the same number of dimensions and the same index sets. | `array =: array` | 4912-4922 | `iarray1:=iarray2 % copy iarray1 into iarray2` (see X-04) |
| D-072 | Storing a single value of the element type into an array name sets every element to that value. | `expr:=array-ident` (as printed, see X-04) | 4924-4946 | `5+3**2::iarray  % stores 14 in each array element` |
| D-073 | An access word AFTER all the ARRAY words applies to whole-array operations only. `ARRAY READ` blocks whole-array stores but single elements can still be stored into. Both places may be used at once. | `data-type [access] ARRAY... [access] : ...` | 4949-4965 | `INTEGER READ ARRAY READ : iar2(1:10)` |
| D-074 | READ / WRITE may not stand between ARRAY words. It must come before all of them or after all of them. | - | 4967 | - |
| D-075 | Every array has a descriptor (number of dimensions, bounds per index set, element type). `MININDEX(array, n)` and `MAXINDEX(array, n)` give the bounds of dimension n at run time. | `MININDEX (array-ident, dimension number)` | 4971-4979 | `MININDEX( IND(FREE_P),1 )` (RM 5926) |
| D-076 | A subarray is named by giving a `low:up` range for each dimension. Each range must lie inside the declared index set. The bounds may be run-time expressions. | `array-ident(e:e[,e:e]...)` | 4993-5004, 14198 | `intar1(0:10,i:k-2):=intar2(1:11,i-3:k-5)` (see X-04) |
| D-077 | ADDR of a subarray builds an array descriptor for it; that can be stored in a pointer qualified for such an array and used through IND. | `ADDR(subarray)` | 5006 | none printed |
| D-078 | For an array of two or more dimensions, leaving out the last one or more indexes names a subarray of the remaining dimensions. | `array-ident(i)` | 5008-5016 | `twod(10)::oned % the explicit subarray twod(10:10,1:100)` |
| D-079 | An element of such an implied subarray may be reached with a second bracket group. The manual says the single-group form is much faster. | `array-ident(i) (j)` | 5018 | `twod(10) (2)` |

### 1.20 BYTES

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-080 | BYTES is predefined as a packed array of BYTE. One ARRAY word is already inside it, so a plain `BYTES` name takes one index set. | `TYPE bytes = BYTE ARRAY PACKED` | 5034-5040, 4883 | `BYTES : magic(1:100)` |
| D-081 | Each character is an unsigned 8-bit integer. Elements can be used with integer operators. | - | 5034, 5042 | - |
| D-082 | A BYTES start value is a string literal in apostrophes, with no round brackets. With no index set, the bounds are 0 to (string length - 1). | `BYTES : ident:='text'` | 4734, 5053-5058 | `BYTES : string:='i am the greatest'` |
| D-083 | A string literal may be stored into a BYTES subarray. | `'text'=:ident(lo:hi)` | 5051 | `'abracadabra'=:magic(10:20) % store 11 characters` |
| D-084 | `BYTES ARRAY` is an array of strings (two dimensions). Its start-value list has ONE level of round brackets, with a whole string for the last dimension. | `BYTES ARRAY : ident(a:b,c:d) := ('..','..')` | 4738, 5069-5075 | `BYTES ARRAY : bytes2by4(0:1,2:5) := ('abcd','wxyz')` |
| D-085 | For a BYTES array of more than one dimension the last index may be left out; the name then means the whole string. | `ident(i)` | 4874-4883, 4900-4902 | `b1(1)=:b2` |
| D-086 | Because the ARRAY word is hidden inside BYTES, a per-element access word cannot be written with BYTES. Write the type out as BYTE with the access word first. | `BYTE READ ARRAY ARRAY PACKED : ...` | 5080-5104 | `TYPE mybytes = BYTE READ ARRAY ARRAY PACKED` |
| D-087 | The only string operations the compiler has are store and the relational operators. | - | 5042 | - |

### 1.21 BITS

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-088 | BITS is predefined as a packed array of BOOLEAN, one bit per element. One ARRAY word is already inside it. | `TYPE bits = BOOLEAN ARRAY PACKED` | 5117-5121 | `BITS : flags1(1:10)` |
| D-089 | Elements take TRUE and FALSE and work with the Boolean operators. There are no special bit-string operations. | - | 5123 | `TRUE::flags1(1)` (see X-04) |
| D-090 | `BITS ARRAY` is a two-dimension bit array and may have a nested start-value list. | `BITS ARRAY : ident(a:b,c:d):=...` | 5132 | `BITS ARRAY : flags2(1:2,1:2):={(TRUE,FALSE),(TRUE,TRUE)}` (see X-03) |

### 1.22 RECORD

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-091 | A record type MUST be made with a TYPE specification. A record data-element is then declared with that type name. (The UG shows a record written straight into a declaration, see X-16.) | - | 5148 | - |
| D-092 | A record type is RECORD, then component declarations (each "type : name list"), then ENDRECORD. A component may be of any type. | `TYPE rec-type-ident = RECORD` / `comp-data-type : comp-ident-list-1` / `...` / `comp-...-list-n [MOD literal-expr]` / `ENDRECORD` | 5160-5179 | `TYPE partrec = RECORD` / `INTEGER : partnumber` / `BYTES : partname (1:20)` / `REAL : partprice` / `ENDRECORD` (RM 5196-5200) |
| D-093 | Records that are not variants of each other may use the same component names. | - | 5181 | none printed |
| D-094 | A record data-element is declared with the type name, a colon and a name list. | `rec-type-ident : ident[,ident]...` | 5207, 14241-14252 | `partrec : mypart,yourpart` |
| D-095 | A component may be an array (bounds given in the component declaration) or another record or an array of records. | - | 5209-5223 | `person ARRAY : teammembers (1:30)` |
| D-096 | Start values for a record are given in the declaration of the data-element, as a list in round brackets in component order. If any component gets a start value, ALL must. A record component gets its own inner brackets. | `rec-type : ident:=(v,v,...)` | 5237-5253, 5393 | `partrec : psupply:=(123,'power supply',100.2)` |
| D-097 | `MOD literal-expr` after a component forces that component to an offset from the record start that is a multiple of the value. Other alignment follows appendix C. | `comp-type : comp-ident MOD literal-expr` (place of MOD: see X-17) | 5167, 5257; UG 6266-6272 | UG: `INTEGER2 : length MOD 1` (none printed in the RM) |
| D-098 | A variant record type names a base record type and adds components. The variant holds the base components first, then its own. | `TYPE var-rec-ident = base-rec-ident & RECORD ... ENDRECORD` (the `&` in the printed form is the line-continuation mark; the examples have none) | 5267-5290, 14229-14237 | `TYPE bus = vehicle RECORD` / `INTEGER : seats,numbercrew` / `ENDRECORD` |
| D-099 | Variant data-elements are declared like any record. The start-value list gives the base components first, then the variant's, in one flat list. | `var-type : ident:=(...)` | 5290, 5320-5323 | `truck : tiptruck:=( 50.5,8.6,3.2,1.9,45.0,TRUE)` |
| D-100 | A pointer declared for the base record may hold the address of a base record or of any of its variants. | - | 5325 | - |
| D-101 | A routine parameter of base record type accepts any variant. A parameter of a variant type accepts only that variant or variants of it. | - | 5327 | - |
| D-102 | A component is named with a dot. | `data-el-ident.comp-ident` | 5335-5353 | `friend.age= ...` (see X-04) |
| D-103 | The left side of the dot may be a record pointer; the pointer is followed without any extra mark. `rec.element`, `recp.element` and `ADDR rec.element` reach the same data-element. | `recp.comp-ident` | 5343-5349 | `recp.element` |
| D-104 | If the component is itself a record, add another dot and name. | `a.b.c` | 5355, 5396 | `usteam.captain.familyname= ...` |
| D-105 | A whole record may be copied to another with the store operator only if both are of the same record type. | `rec =: rec` | 5401-5420 | `NDaddress::myaddress` (see X-04) |
| D-106 | An access word after RECORD applies to whole-record operations. `RECORD READ` blocks whole-record stores; single components can still be stored into. | `TYPE t = RECORD READ ... ENDRECORD` | 5422-5442 | `TYPE address = RECORD READ % same as previous record` |
| D-107 | An access word on a component declaration applies to that component. | `data-type READ : comp-ident` | 5444-5454 | `INTEGER READ : streetnumber` (no start value, see X-02) |

### 1.23 PACKED

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-108 | PACKED makes arrays and records take the least space. It may be used in a TYPE definition, and for an array also straight in a declaration. | - | 5468 | - |
| D-109 | For an array, PACKED follows the ARRAY words. | `data-type ARRAY [ARRAY]... PACKED : ...` | 5036, 5085, 5473-5489 | `INTEGER1 ARRAY PACKED : minints(1:500)` |
| D-110 | For a record, PACKED follows RECORD. | `TYPE t = RECORD PACKED ... ENDRECORD` | 5494-5498, 14203 | `TYPE myrec = RECORD PACKED` |
| D-111 | Packed data may run slower. The exact packing rules per machine are in appendix C, not in these chapters. | - | 5479, 5501 | - |

### 1.24 SET

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-112 | A set is used only as a whole; members are not indexed. The base type must be INTEGER RANGE, ENUMERATION, or a named type built on one of them. | - | 5514-5521, 5549 | - |
| D-113 | A set declaration is: base type, SET, colon, names, each with an optional member list. | `base-type SET : ident[:=memb-list] [,ident[:=memb-list] ]` (the brackets round the list are not in the printed form, see X-05) | 5541-5555 | `day SET : weekend:=(saturday,sunday)` |
| D-114 | An integer base type may have at most 256 values and the lower bound must be zero: `0:x` with x <= 255. (The UG allows a lower bound above zero, see X-18.) | `INTEGER RANGE(0:x) SET` | 5551 | `INTEGER RANGE(0:255) SET : twenties:=(20:27,28,29)` |
| D-115 | A member list is a list of base-type values, each chosen once only. Literal expressions are allowed. | - | 5555-5557 | `colour SET : bright := (red, green, yellow, pink), anycolour` (RM 5722) |
| D-116 | Part or all of a member list may be an implied range `a:b`, mixed with single values. | `(a:b, c, d)` | 5559, 5581-5585 | `day SET : workdays:=(monday:friday)` |
| D-117 | With no member list the set is empty when the program starts. | - | 5561, 5587-5588 | `INTEGER range(0:255) SET : emptyint` (lower-case `range`, see X-19) |
| D-118 | A set type is made with TYPE. | `TYPE set-type-ident = set-base-type SET` | 5592-5603 | `TYPE houses = colours SET` |
| D-119 | Sets may be compared: `=` same members, `><` differ, `>=` left has right as subset, `<=` left is subset of right, `>` and `<` true subset. Result is Boolean. | `set op set` | 5633-5642 | `weekend <= week` (result table RM 5668-5677, see X-20) |
| D-120 | `IN` tests membership. It is the only relational operator whose left operand is not a set. The left operand has a base type of "INTEGER, RANGE, ENUMERATION or POINTER" (as printed). | `value IN set` | 5643-5645 | `monday IN week` |
| D-121 | The store operator copies all members of one set into another. | `set =: set` | 5679-5686 | `odds=::numbers` (see X-04) |
| D-122 | A bare member list, as used in a declaration, is a compile error in an executable statement. The set type must be written in front (D-124). | - | 5689-5695 | `{1,3,5,7,9}=::numbers` (printed as the error case) |
| D-123 | Logical operators on sets: AND = intersection, OR = union, XOR = members of exactly one of the two, NOT = complement. ABS gives an integer (see X-21 for what it counts). | `set AND set`, `NOT set`, `ABS set` | 5705-5735 | `bright OR pastel =: anycolour` |
| D-124 | An unnamed constant set is written as the set type name followed by the member list. Literal expressions and implied ranges are allowed. | `set-data-type (memb-list)` (examples print curly brackets, see X-03) | 5753-5764 | `tnumbers {1,3,5:10} =: numbers` |
| D-125 | Leaving the list out, with the brackets kept, means the empty set of that type. | `set-data-type ( )` | 5765, 5783-5784 | `tcolour { } =:luckyset  % no luck at all !` |
| D-126 | Such an unnamed constant set must not be the first statement of a routine, unless the whole statement is put in round brackets. | - | 5787 | none printed |
| D-127 | `value INSERT set` adds a member. The value may be a run-time expression. | `set-member-ident INSERT set-ident` | 5798-5819 | `int*2 INSERT numbers` |
| D-128 | `value REMOVE set` removes a member. The value may be a run-time expression. | `set-member-ident REMOVE set-ident` | 5822-5843 | `6 REMOVE evens` |

### 1.25 ROUTINE as a type

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-129 | ROUTINE is a composite data type. One routine name may stand for a family of routines that differ in parameter types (and perhaps return types). Syntax is in chapter 7, not here. | - | 5854-5856 | - |

### 1.26 NEW, DISPOSE, FREE_P

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-130 | `NEW type` makes an unnamed data-element at run time and gives a pointer to it. Storage is the program stack, or an INTEGER array named after `IN`. The type may be any type except an array. | `NEW data-type [IN int-array-ident]` | 5862-5872, 5899-5903 | `NEW REAL IN store::rlptr` (see X-04) |
| D-131 | For an array type, NEW takes the type and one index set per dimension. The type "optionally can be enclosed in parentheses". | `NEW ar-type {index-set[,index-set] ...} [as above]` (curly brackets as printed, see X-03) | 5874-5882, 5954 | `NEW ( doublereal{1:5,0:10} ) =: arraypointer` |
| D-132 | Data made with NEW lives in the local data area of the routine and is lost on exit from the routine, unless an INTEGER ARRAY from an outer level is named with IN. | - | 5906 | - |
| D-133 | `DISPOSE pointer` frees a data-element that was made with `NEW ... IN array`. | `DISPOSE pointer-ident` | 5908-5916 | none printed |
| D-134 | An INTEGER ARRAY POINTER called `FREE_P` points at the free memory after the PLANC library. To use it the module must import it. | `IMPORT INTEGER ARRAY POINTER : FREE_P` | 5918-5942 | `IMPORT INTEGER ARRAY POINTER : FREE_P` |

### 1.27 Linked lists of records

| Id | Rule | Syntax form | RM | Example (verbatim) |
|---|---|---|---|---|
| D-135 | A record type may have a component that is a pointer to its own type. The type name is used inside its own RECORD body. | `TYPE t = RECORD` / `t POINTER : link` / `...` | 4624-4627, 6022-6025 | `myrecord POINTER : linkptr` |
| D-136 | INSERT (front), APPEND (end) and REMOVE work on a linked list named by a pointer implied range: the head pointer, a colon, the link component name. | `rec-pntr INSERT list-pntr-range` | 5988-6006, 6040-6053 | `backptr APPEND listhead:linkptr` |
| D-137 | INSERT, APPEND and REMOVE give no error when the record pointer is NIL; REMOVE gives none on an empty list. INSERT or APPEND of a record already in a list overwrites its link field without error. (The UG says Remove raises POINTERERROR when the record is not in the list, UG 10061.) | - | 6073 | - |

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
                   | type-expr "POINTER" ;                                   (* F RM 4219; E RM 5923 "INTEGER ARRAY POINTER" *)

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
  manual's own examples mix them in one declaration (`REAL : rl1,rl2=int1` RM 4565;
  `myrecord : r1?,r2?,r3?` RM 4629).
- The order "PACKED then access" after ARRAY is a guess of the grammar writer. The chapters
  never show both after the ARRAY words. See X-22.
- `type-expr "POINTER"` allows more than the chapters show. Shown are: simple type POINTER
  (RM 4236), type-ident POINTER (RM 4625, 5950), `INTEGER ARRAY POINTER` (RM 5923). See X-23.
- A declaration that starts with a type name (`mychar : ch1`) and a labelled statement
  (`loop : ...`) both begin `ident ":"`. The parser has to know whether the first name is a
  type. See X-24.

---

## 3. Doubtful - must be measured on the real compiler

Each item: what the manual prints, why it is in doubt, where.

### 3.1 Two passages disagree

| Id | What | RM |
|---|---|---|
| X-01 | **Settled (QD01):** PLANC-500 G takes a start value on ENUMERATION, POINTER (NIL), BYTE, INTEGER ARRAY, BYTES, RECORD and SET declarations, with no message. Was: "Initial value is valid only for INTEGER, REAL, BOOLEAN types" (RM 3990). The same chapters give start values to ENUMERATION (4200), POINTER (4236), BYTE (4453), arrays (4760), BYTES (5053), records (5252) and sets (5578). Which types really take `:=` in a declaration? | 3990 |
| X-02 | **Settled (QD02, QD03, QD04):** a READ declaration without `:=` is taken with no message: `INTEGER READ : r1`, `INTEGER ARRAY READ : a1(1:10)`, `INTEGER READ ARRAY READ : a2(1:10)`. Was: READ needs a start value: the printed form has `ident:=lit-exp` with no option brackets, and RM 4422 says "it is necessary to initialize". But `INTEGER ARRAY READ : iar1(1:10)` (4954), `INTEGER READ ARRAY READ : iar2(1:10)` (4962) and the record component `INTEGER READ : streetnumber` (5449) have none. Is a READ declaration without `:=` an error, a warning, or fine? Is it different for the "whole array" access word? | 4405, 4422, 4954, 4962, 5449 |
| X-05 | **Settled (QD05):** `day SET : w1 := (mo,tu)` with round brackets is taken with no message. Was: Set declaration general form: `ident[:=memb-list]` - no brackets round the list (5544). Examples print `:=(saturday,sunday)` (5578), `:={10,20,...}` (5612), `::(monday, ...)` (5659). Appendix F prints `:= (member list)` (14284). Round brackets are the best-supported reading; not proven. | 5544, 5578, 5612, 5659, 14284 |
| X-10 | **Settled (QD47):** `CONSTANT c4 = 1 CONVERT INTEGER4, c5, c6 = -5, c7` is taken: a value may be left out on any later name. Was: CONSTANT general form: `CONSTANT ident[=lit-exp] [, ident=lit-exp] ...` - only the FIRST value is optional as printed. Rule 2 (4144) and the example `CONSTANT zero, rl2=1.1, one, bl2=FALSE, two` (4152) leave out later values too. | 4124, 4144, 4152 |
| X-11 | **Settled (QD06):** `REAL POINTER : p1, p2 := NIL, p3` is taken: the start value is optional on every name. Was: POINTER general form: `d-type POINTER : ident[:=p-ident] [,ident:=p-ident ...]` - start value not optional for the second and later names as printed. Example `REAL POINTER : rlptr1,rlptr2:=NIL` and `myrecord POINTER : listhead:=ADDR(r1), anyrecptr` (6029) show it is optional everywhere. | 4219, 4237, 6029 |
| X-12 | **Settled (QD07):** a single colon is refused: `INTEGER RANGE (0:10) : r1:5` gives ILLEGAL SYNTAX ":", MISPLACED STATEMENT "" and the warning EXPRESSION DOES NOT STORE A VALUE, all on that line. Only `:=` is the start-value sign. Was: INTEGER RANGE general form prints the start value as `ident[:int-lit-exp]` - a single colon. Both examples print `:=` (4348, 4351). | 4333 |
| X-14 | **Settled (QD08):** `REAL PRECISION (two*2)` with `CONSTANT two = 2` is taken with no message. Was: REAL PRECISION takes `int-lit`, "an integer literal" (4365, 4372). Appendix F says `<precision> ::= <constant expression>` (14104). Is `REAL PRECISION (two*2)` accepted? | 4365, 14104 |
| X-15 | **Settled (QD09, QD10, QD11):** `TYPEOF i2 : a1, a2`, `TYPEOF(i2) : a1` and `TYPEOF i2 ARRAY : a1(0:3)` are all taken with no message. Was: TYPEOF: chapter 3 prints `TYPEOF p-ident : ident-list` and `TYPEOF int2 : id1,id2` (no brackets). Appendix F prints `TYPEOF({identifier})` (14117). The UG prints `Typeof i2u array : i2ua(0:3)` (UG 10542) - no brackets, mixed case, and followed by ARRAY. Are brackets allowed, needed, or wrong? May TYPEOF be followed by ARRAY / POINTER / SET? | 4518, 14117; UG 10542 |
| X-16 | **Settled (QD12):** `RECORD` / `INTEGER : f1` / `ENDRECORD : d1` written straight into a declaration is taken with no message. Was: RM 5148: a RECORD "must be declared in a TYPE specification". The UG example writes `RECORD ... ENDRECORD : DoublInt` straight into a declaration (UG 10543-10545). Different compiler versions, or was it always allowed? | 5148; UG 10543 |
| X-17 | **Settled (QF04):** MOD binds to the name just before it, and each name may have its own. In a record `INTEGER1 : c` then `INTEGER2 : a, b MOD 4` has SIZE 6, and `INTEGER2 : a MOD 4, b MOD 4` has SIZE 10: a starts at byte 4 and b at byte 8, so the MOD value counts bytes. No message in either case. Was: Place of MOD. The RM form prints it once, after the last component list: `comp-...-list-n [MOD literal-expr]` (5167). RM 5257 says it "forces the data-element" (one component). The UG prints `INTEGER2 : length MOD 1` (UG 6269). With a list `INTEGER : a,b MOD 2` - does MOD bind to `b` only or to both? May each name have its own MOD? Unit of the MOD value: the UG says bytes ("next byte"); the RM says "a multiple of the resulting value" with no unit. | 5167, 5257; UG 6269-6272 |
| X-18 | **Settled (QD32):** `INTEGER RANGE (1:10) SET : s1` (lower bound 1) is taken with no message. Was: Set over an integer range: RM says "the lower bound must be zero", 0:x with x <= 255, "maximum of 256 values" (5551). UG says `0 <= lower_limit <= upper_limit <= 255` and also allows BYTE and INTEGER1 UNSIGNED as base (UG 10353), then says "up to 255 different elements" (UG 10356). | 5551; UG 10353-10356 |
| X-21 | **Settled (QD33):** `ABS s1` on a set makes PLANC-500 G stop with no summary line (the compile never finishes; nd500x shows the compiler exiting). What ABS counts cannot be measured on this compiler. Was: ABS of a set. The table says "integer value of the maximum possible number of members of the operand set" (5713). The example says `ABS bright` "result is 8" where `bright` has 4 members and the enumeration has 8 names (5720-5735). So as printed ABS gives the size of the base type, not the number of members now in the set. "Cardinal number" normally means the second. Measure. | 5713, 5734 |
| X-25 | **Settled (QD20, QD34, QD67, QG04):** READ is taken on a POINTER (`INTEGER POINTER READ`), a LABEL inside a routine (`LABEL READ`) and a SET (`INTEGER RANGE (0:7) SET READ`); `VOID READ : v` at module level is taken with no message (QG04). Was: Access modification is described "for some simple and composite data types" (3972), then "all simple data types" (4325), and the form says `data-type` "is a simple data type" (4418). It is used on arrays and records (4954, 5436). Which types may NOT take READ / WRITE (LABEL? VOID? POINTER? SET?) is not stated. | 3972, 4325, 4418 |
| X-26 | **Settled (probe) (QL01, QL13; PLANC-500 G and PLANC-100 F):** a store into a READ component of a record, `7 =: a1.sn` with `INTEGER READ : sn`, gives ERROR ILLEGAL DATA TYPE "SN"; the other component takes its store. A record with a READ component may have no start value (it reads 0), and a whole-record store `a2 =: a1` is taken and sets the READ component too (prints 3). So the rule is the one of 5449 (the component made READ cannot be stored into); "name" in 5454 is the slip. Was: RM 5454: "it is not allowable to store into the name component of the address record" - but the example above it makes `streetnumber` READ (5449), not `name`. One of the two is a slip. | 5449, 5454 |
| X-27 | **Settled (probe) (QL02, QL03, QL14):** for `INTEGER ARRAY ARRAY ARRAY : c(1:2,1:2,1:3)`, `c(2,1)` (last 1 of 3 left out) is a subarray of one dimension, `c(2,1) =: v` gives v = 7 8 9; `c(2)` (last 2 left out) has two dimensions, `c(2) =: w` with w (1:2,1:3) gives 7 ... 12; `c(2) =: v` with v of one dimension gives ERROR ILLEGAL DATA TYPE "V" (QL03, also on PLANC-100 F). So d dimensions with k left out give d-k. The same arrays' start value as one flat list gives ILLEGAL SYNTAX "" and INCONSISTENT DIMENSIONS "C" (QL02, BUGS.md P6). Was: Subarray by leaving out dimensions: "If the array is declared with d dimensions, and the subarray has the last k dimensions omitted ( k<n ), then the subarray will have n-k dimensions" - `d` and `n` are mixed. | 5008 |
| X-28 | **Settled (QD36):** `b1 =: b2` with `BYTES : b1(1:4)`, `b2(1:3)` is taken with no message. Was: `BYTES ARRAY : b1(1:2,0:3):=('abc','xyz')` puts 3-character strings into 4-character rows, then `BYTES : b2(1:3)` and `b1(1)=:b2` stores a 4-element row into a 3-element array (4879-4881). RM 4912 says whole-array copy needs "the same index sets". Is the rule looser for BYTES? | 4879-4881, 4912 |
| X-29 | **Settled (QD37, QD58):** the flat list `(1,2,3,4)` for a record of an INTEGER and a 3-element array is refused (ILLEGAL SYNTAX "", EXPECTS ")" ILLEGAL SYNTAX "", MISPLACED STATEMENT "", the warning EXPRESSION DOES NOT STORE A VALUE, ILLEGAL SYNTAX ")"); the bracketed `(1,(2,3,4))` is taken and the program prints 4 for `r1.f2(3)`. Was: Record start values with an array component: `team := usteam:=(('Ronald','Raygun',79,141),1,3,5,7,9)` (5393). The record component `captain` has its own brackets, but the 5-element array component `teamnumbers` does NOT - its five values lie flat in the outer list. RM 4738 asks for one bracket level per array dimension. Is an array inside a record start-value list flat, bracketed, or either? | 5393, 4738 |
| X-30 | **Settled (probe) (QM24, PLANC-500 G and PLANC-100 F):** with `bright := (ash, yellow)`, `NOT bright =: dark` holds blue and not yellow (prints 0 1). The manual's list is a slip. Was: NOT example: `NOT bright` "result will have ash, yellow, white, black" (5732). `bright` holds yellow, so the complement should hold blue, not yellow. Slip in the manual; no effect on syntax. | 5722, 5732 |
| X-31 | **Scan damage (evidence):** the compiler takes INTEGER2 (QH13), BYTE (QM25), INTEGER1, BYTES and the other types missing from the BNF in many probes; the BNF list is short, not the language. Was: Appendix F `<standard data type>` lists only INTEGER, REAL, BOOLEAN, LABEL, VOID (14082). INTEGER1/2/4, REAL8, BYTE, BYTES, BITS are missing from the BNF. `<simple type declaration statement>` uses `{identifier clause}` while the rule defined is `<identification clause>` (14113, 14130). The BNF cannot be used as the authority. | 14082, 14113 |
| X-32 | **Settled (QD38):** `INTEGER2 : h1 >= i1` is refused: MISPLACED STATEMENT ">=" and ILLEGAL DATA TYPE ">=". PLANC-500 G has no `>=` equivalence. Was: Equivalence in packed records lines up the LEAST significant bits, in unpacked records the MOST significant; a second operator `>=` is said to line up on the most significant bit in both (UG 6289-6291). The RM chapters know only `=`. Is `>=` in the compiler being matched? | 4541; UG 6289-6291 |

### 3.2 OCR damage (quoted as printed, not repaired)

| Id | What | RM |
|---|---|---|
| X-03 | **Settled (QD27, QD31):** `INTEGER ARRAY : a1[1:5]` and `a1{1:5}` are both ERROR ARRAY BOUNDS MISSING "A1" (and the later use WARNING NOT PREVIOUSLY DECLARED); only round brackets give bounds. Was: **Brackets.** The array general form is printed `ident[low-bnd:up-bnd[,low-bnd:up-bnd]..]:=[value-list]` (4708). The outer `[` `]` cannot be told apart from the manual's own "may be left out" brackets, and `:=[value-list]` puts the option bracket on the wrong side of `:=`. Every worked example uses round brackets. Square and curly brackets printed where round ones are expected: `% cube[0:2,0:1,0:1]` (4782); `cube:=([(1,3),(2,4)], [(0,0),(0,2)], [(-1,1),(1,-1)])` (4785); `% string[0]` (5056-5058); `:={(TRUE,FALSE),(TRUE,TRUE)}` (5132); `r1:={ ADDR(r2),1 }` (4631-4633, the same lines are printed with `( )` at 6030-6032); `tensset:={10,20,...}` (5612-5618); `INTEGER RANGE [0:10] SET` (5684); `tnumbers {1,3,5,7}` (5777-5784); `evens:={0,2,4,6,8,10}` (5840); `NEW ar-type {index-set...}` (5876); `doublereal{1:5,0:10}` (5954); `IND{FREE_P}` (5941). The set-constant general form itself prints round brackets: `set-data-type (memb-list)` (5755). Measure whether `[ ]` or `{ }` are accepted at all. | as listed |
| X-04 | **Settled (QD57):** `1 :: a` gives WARNING EXPRESSION DOES NOT STORE A VALUE and ERROR ILLEGAL SYNTAX "::": `::` is not a store operator. Was: **Store operator.** `=:` is printed many ways. As `::` : `ch1+chinit::ch3` (4457), `TRUE::bool1(2)` (4863-4864), `5+3**2::iarray` (4946), `twod(10)::oned` (5016), `TRUE::flags1(1)` (5129-5130), `NDaddress::myaddress` (5420), `NEW REAL IN store::rlptr` (5902). As `:=` : `#x:=ch1` (4456), `iarray1:=iarray2` (4922), `expr:=array-ident` (4926), `rvector1(4:8):=rvector2(24:28)` (4999-5004), `flags2(2,2):=bl1` (5135), `NEW REAL:=rlptr` (5899), `ADDR(r1):=anyrecptr` (6052). As `=` : `2=iar1(blue,blue)` (4871), `friend.age= ...` (5381), `usteam.captain.familyname= ...` (5396). As `=::` : `odds=::numbers` (5686), `{1,3,5,7,9}=::numbers` (5692). As `::=` : `tnumbers {1,3,5,7} ::=numbers` (5777). Printed right: `b1(1)=:b2` (4881), `SIZE rl1 =: realsize` (4646), `'abracadabra'=:magic(10:20)` (5051). | as listed |
| X-06 | **`:=` in declarations printed as `::`** : `day SET : week::(monday, ...)` (5659-5662), `INTEGER RANGE [0:10] SET : odds::(1,3,5,7,9),numbers` (5684). | 5659-5662, 5684 |
| X-08 | **Colon after the type printed as `:=` or `=`** : `team := usteam:=(...)` (5393), `address = NDaddress:=(...)` (5416), `address := myaddress` (5417). The second one reads like an equivalence if taken as printed. | 5393, 5416, 5417 |
| X-09 | `INTEGER ARRAY ARRAY ARRAY : 6` then `cube:=(...)` on the next line (4784-4785). The `6` is most likely the continuation mark `&` misread. Not proven. | 4784 |
| X-20 | **Relational operators in the set result table** (5668-5677): `weekend \< workdays  true` - as printed this is `<` (true subset), which would be false for these sets; `><` gives true. `week \>= workdays`, `week \> workdays` carry stray backslashes. Do not take operator spellings from this table. | 5668-5677 |
| X-33 | **Scan damage (evidence):** `%` starts a comment in every probe (the QM probes carry one on line 2); `//` is ILLEGAL SYNTAX "//" (QE52). So `\%`, `½` and `//` are printing damage for `%`. Was: Comment mark `%` printed as `½` (4381, 4384), as `\%` (4623-4649), and as `//` (5656, 5685). | as listed |
| X-34 | **Settled (probe) (QM25, PLANC-500 G and PLANC-100 F):** `#z =: c` with c a BYTE is taken and prints 122, the code of z: `#` is the mark. The `£` of appendix F cannot be typed in 7-bit ASCII and was not tried. Was: Character-literal mark: chapter 3 prints `#z`, `#x` (4453, 4456); appendix F prints `£ <character>` (14060). Same character, two printings. | 4453, 14060 |
| X-35 | **Scan damage:** text only, no probe can settle it; the word "where" belongs to the sentence after the form. Was: `ENUMERATION ( en-lit-list ) : ident[:=en-id-val] [,ident[:=en-id-val] ] ... where` - the word "where" has run into the form (4174-4175). | 4174 |
| X-36 | **Settled (QG19):** a pointer on the left of IN with a pointer implied range on the right is taken: with head pointing at n1, n1.link at n2 and n2.link NIL, `q IN head:link` with q = ADDR n2 is TRUE (QG19). Was: `IN` operand note prints "INTEGER, RANGE, ENUMERATION or POINTER" (5645) - most likely "INTEGER RANGE" with a stray comma. It also names POINTER, but D-112 allows no set of pointers; a pointer on the left of IN presumably goes with a pointer implied range on the right (RM 4281). Not stated here. | 5645 |
| X-37 | **Settled (QD39):** three values for a record of two REALs are refused: EXPECTS ")" ILLEGAL SYNTAX ",", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "", ILLEGAL SYNTAX ")". Was: Vehicle start values: `bus : localbus:=(100.0,10.1,3,4.2,1,44,1)` and `bus : toursbus:=(150.0,11.3,3,4.2,1,35,3)` (5321-5322). `bus` has 4 REAL + 2 INTEGER = 6 components; 7 values are printed. Most likely `3.4,2.1` with dots read as commas. If it is NOT damage, a too-long list or integer values for REAL components would be accepted. | 5321-5322 |
| X-38 | **Settled (QD56):** a name twice in one ENUMERATION list is refused (ILLEGAL SYNTAX "BLUE" and eight more messages on the line), and PLANC-500 G then never finishes (no summary line, stopped by the time limit). Was: `ENUMERATION (red,blue,green,blue,pink) : colour` (4825) - `blue` twice. The array `ar1(red:blue,red:pink)` below is called "2*5", which needs five different names. Damage or slip. | 4825-4832 |
| X-39 | **Scan damage:** a lost section number in the text; no probe can settle it. Was: "see section 26" (4110) - should be a section number such as 2.7.3. | 4110 |
| X-40 | **Scan damage:** pages lost in the scan; no probe can bring them back. Was: Manual page 81, the page just before chapter 3 (RM 3914-3916): the OCR text is one sentence that is not from the manual ("I'm sorry, I can't help with that."). Whatever was on that page is lost. Manual page 135 (RM 6081-6087) is empty. | 3914-3916, 6081 |
| X-41 | **Scan damage:** names in the examples only; no probe can settle which was meant, and none is needed - the probes use their own names. Was: Letter `l` and digit `1` are mixed in names: `r164bit`, `r164b` (4083-4084), `r11`, `r12`, `r13`, `r14` (4380-4383), `r1l` (5951), and "the array bl, bl(1)" for `b1` (4900). Do not copy names from the examples into tests without checking. | as listed |

### 3.3 The manual is silent - the parser or checker must still decide

| Id | What | RM |
|---|---|---|
| X-07 | **Settled (QD21):** `INTEGER : i1, i2, i1` gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "I1" (a warning, not an error). Was: `INTEGER : int1,int2,int3,int1:=45,int4` (4044) declares `int1` twice in one list. Damage (for example `init1`), or is a second declaration of the same name accepted? What does the compiler do on a real double declaration? | 4044 |
| X-13 | **Settled (QD22):** `INTEGER RANGE (-10:990000) : d1 := 999999` is taken with no message: a start value outside the range is not checked. Was: `INTEGER RANGE (-10:990000) : dblint1,dblint2:=999999` - the start value 999999 is outside the range 990000. RM 4355 says only that a value too big for the STORAGE is not an error. Is a start value outside the declared range, but inside the storage, checked at all? | 4348, 4355 |
| X-19 | **Settled (QD13, QD14, QD15):** keywords are case-blind (`integer : a1`, `INTEGER range(0:5) : b1` taken), and so are names: `INTEGER : Abc` then `INTEGER : ABC` gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "ABC". Was: Keyword case: `INTEGER range(0:255) SET` (5588) has `range` in lower case; the UG writes `Typeof`, `Byte` (UG 10362, 10542). Are keywords case-blind? Are identifiers? | 5588 |
| X-22 | **Settled (QD16, QD17):** `INTEGER ARRAY PACKED READ` and `INTEGER ARRAY READ PACKED` are both taken with no message. Was: Order of the words after ARRAY when both PACKED and an access word are wanted (`ARRAY PACKED READ` or `ARRAY READ PACKED`). Never shown. For RECORD, appendix F allows any order and any number (`RECORD [<mode specification>]...`, 14203) and the UG says both READ and WRITE after RECORD "is of no consequence" (UG 9899). | 4949, 5085, 14203 |
| X-23 | **Settled (QD18, QD19, QD20):** `INTEGER POINTER POINTER : pp`, `INTEGER READ POINTER : p1` and `INTEGER POINTER READ : p1 := NIL` are all taken with no message. Was: What may stand before POINTER. "d-type is any valid data type" (4226). Shown: simple types, type names, `INTEGER ARRAY POINTER`. Not shown: pointer to pointer, pointer to SET, access word with POINTER (`INTEGER POINTER READ`? `INTEGER READ POINTER`?), `x POINTER ARRAY` versus `x ARRAY POINTER`. A pointer to an array carries no bounds in its declaration (5923, 5950). | 4226, 5923, 5950 |
| X-24 | **Settled (QD55):** an undeclared name followed by `:` at the start of a statement in a routine (`foo : 1 =: a`) gives ERROR NOT PREVIOUSLY DECLARED "FOO", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "" and ERROR ILLEGAL SYNTAX "=:". Was: `ident ":"` starts both a declaration by type name (`mychar : ch1,ch2,ch3`, 4495) and a labelled statement (`label-ident : executable-statement`, 4288). The manual gives no rule for telling them apart other than what the name was declared as. | 4288, 4495 |
| X-42 | **Settled (QD29):** a start value on an equivalence, `INTEGER : i2 = i1 := 3`, is refused: ILLEGAL SYNTAX ":=", MISPLACED STATEMENT "", WARNING EXPRESSION DOES NOT STORE A VALUE. Was: The equivalence sign `=` (4541) is the same character as the CONSTANT value sign (4124) and the "equal" operator. In `REAL : rl1,rl2=int1` nothing but position tells them apart. May an equivalence item also have a start value (`a = b := 3`)? May the right side be an array element, a record component, or an offset? Not stated. Start value with equivalence is touched only for records (5255). | 4541, 5255 |
| X-43 | **Settled (QD40, QD41, QD59):** a later declaration of another type (`INTEGER : x?`, then `INTEGER2 : x`) is WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "X"; a predeclaration never declared is WARNING NOT PREVIOUSLY DECLARED "Y" on the ENDMODULE line; `INTEGER ARRAY : a1(1:10)?` with bounds, then the same declaration, is taken. A declaration in another module not measured. Was: Predeclaration: must the later real declaration repeat the type exactly? May a predeclared array give bounds in the `?` form (`INTEGER ARRAY : a(1:10)?` or `a?`)? May the real declaration be in an inner or other module? What if it never comes? Not stated. | 4572-4586 |
| X-44 | **Settled (QD24):** the same enumeration name in two lists is refused at the second (ILLEGAL SYNTAX "RINGNES" and eight more messages), and PLANC-500 G then never finishes (no summary line, stopped by the time limit). Was: Enumeration names reused: `ringnes` and `fosters` appear in two ENUMERATION declarations side by side (4200-4201); `red`, `blue` appear in many. Each "example" may be a separate program. Whether one scope may hold the same enumeration name in two lists is not stated. Also not stated: the largest number of names in a list (4194 points at appendix C). | 4194, 4200-4201 |
| X-45 | **Settled (QD60):** two RECORD types with the same body are different types: `a =: b` is ILLEGAL DATA TYPE "B" (name equality). Two ENUMERATION lists with the same names cannot be written at all (X-44). Was: Two ENUMERATION declarations with the same list, or `TYPE colour = ENUMERATION(...)` against a bare `ENUMERATION (...) : cl1` with the same list (4497-4503): the manual says "a similar effect". Are the two types the same for type checking? The general question - name equality or structure equality of types - is not answered in these chapters. | 4497-4503 |
| X-46 | **Settled (QD42):** `a(1:3) =: b(1:2)` (lengths 3 and 2) is taken with no message. Was: Whole-array copy needs "the same index sets" (4912). The subarray example copies `rvector1(4:8)` and `rvector2(24:28)` - same length, different bounds (4999). So for subarrays the rule is length, not bounds. What happens when the lengths differ is not stated. | 4912, 4999 |
| X-47 | **Settled (QE50):** the left side is the source: `a(1:2) =: b(3:4)` copies a(1), a(2) into b(3), b(4). Was: Direction of the damaged store examples: `rvector1(4:8):=rvector2(24:28)` "copy one subarray to another" (4999). If the operator is `=:` the left side is the source. The UG prints `r1(4:8) =: r2(24:28)` (UG 7172). | 4999; UG 7172 |
| X-48 | **Settled (QD43, QD44):** a short string fills the rest with binary zero (`BYTES : b1(1:4) := 'ab'`: b1(3) and b1(4) are 0); a too-long one, `BYTES : b1(1:2) := 'abcd'`, is ERROR INITIALIZATION VALUES OVERFLOW DECLARED SIZE "B1". Was: Short string into a longer BYTES: `'power supply'` (12 characters) into `partname (1:20)` (5244-5252); `'Fred'` into `givenname (1:15)` (5379). What fills the rest (zero, space, nothing) is not stated for strings; RM 4742 says binary zero for short array lists in general. What a too-LONG string does is not stated. | 5252, 5379, 4742 |
| X-49 | **Settled (QF03, QF34, QF36, QF37):** ragged lists are refused. `INTEGER ARRAY ARRAY : a := ((1,2),(3,4,5))` and `BYTES ARRAY : ba := ('ab','cde')` give ERROR INITIALIZATION VALUES OVERFLOW DECLARED SIZE "A" ("BA") on the declaration and MISPLACED STATEMENT on the first statement of the program (QF03, QF34). With lists of equal length, `((1,2),(3,4))` and `('ab','cd')`, there is no message and the bounds are 0 to 1 (MAXINDEX gives 1; QF36, QF37). Was: Implicit bounds for a multi-dimension array with ragged inner lists, and for `BYTES ARRAY` with strings of different lengths, are not stated. | 4744 |
| X-50 | **Settled (QD26):** `INTEGER ARRAY : a1 (1:5)` with a space is taken with no message. Was: Space between an array name and its `(`: printed both ways - `magic(1:100)` (5047) and `partname (1:20)` (5198), `safe_els (0:9,0:9)` (5085). And `twod(10) (2)` (5018) has a space between two index groups. Presumably free; not stated. | 5018, 5085, 5198 |
| X-51 | **Settled (QD61):** `TYPE day = ENUMERATION (mo, tu,` with `we, th)` on the next line and no `&` is taken: an open bracket lets the line run on. Was: Long lists over several lines: `artype : ar1(red:blue,red:pink) &` uses the continuation mark (4830), but `TYPE day = ENUMERATION (monday, tuesday, wednesday,` / `thursday, ...)` (5657-5663) and the `iarray1` start-value list (4916-4920) break lines with no `&`. Either the OCR dropped the marks or an open bracket lets a line run on. | 4830, 4916-4920, 5657-5663 |
| X-52 | **Settled (QD28):** a comment behind a TYPE on its line and a comment line inside a RECORD body are taken with no message. Was: A comment on the same line as a TYPE: `TYPE mychar = INTEGER RANGE (0:127) % i.e. 7 bit characters` (4492) and comment lines inside a RECORD body (5448, 5450). Presumably fine; inside RECORD it is only shown, not stated. | 4492, 5448 |
| X-53 | **Settled (QD62, QD63):** a CONSTANT and a TYPE inside a RECORD body are taken with no message. Routines in a record not measured. Was: What a record body may hold besides data declarations: nested TYPE, CONSTANT, routines, an inner RECORD written in place, a predeclaration. Chapters 3-4 show data declarations only. Appendix F says `[<data declaration statement>]...` for the base form (14204) and `[<declaration statement>]...` for the variant form (14232). The UG has routines in records and a `PUBLIC` list (UG 9834-9849, 9986-10007). | 5163, 14204, 14232 |
| X-54 | **Settled (probe) (QG05, QG06, QJ07, QM11):** a variant component with the name of a base component gives WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "A" at the component (QG05). A variant of a variant is taken: base a, variant b, variant of that c, start values `(1,2,3)` in one flat list, SIZE 12, components 1, 2, 3 (QG06). `TYPE var1 = base RECORD PACKED` is taken: start values `(1,2)`, SIZE 8, components 1, 2 (QJ07). With BOOLEAN components (QM11): base of four BOOLEANs SIZE 16, the PACKED variant adding one BOOLEAN SIZE 17, a PACKED record of the five BOOLEANs SIZE 1 on PLANC-500 G (PLANC-100 F: 8, 10, 2): PACKED on a variant packs only the variant's own part, not the base part, as UG 10021 says. Was: Variant records: may a variant reuse a component name of its base? (RM 5181 hints not: "not variants, may use the same identifier".) May a variant be made of a variant? (UG 10021 says yes.) Does `RECORD PACKED` on a variant pack the base part? (UG 10021 says no.) Not in the RM chapters. | 5181, 5267; UG 10021 |
| X-55 | **Settled (QD45):** two values for a record of three INTEGERs are refused: ILLEGAL SYNTAX ")" twice. Was: Record start values: is a partly filled list an error ("all components ... must be given an initial value", 5237) while a partly filled array list is fine (4742)? Is the count checked? See X-37. | 5237, 4742 |
| X-56 | **Settled (QD46, QD47):** CONSTANT in a routine body is taken; after `c4 = 1 CONVERT INTEGER4` the next unvalued constant is 2, after `c6 = -5` it is -4. Was: CONSTANT: scope and place (module head, routine body) are not in chapter 3. May a constant be of enumeration, string or character type? The form says integer, real or Boolean only (4132). After `CONSTANT four=4, five` the next value follows the previous INTEGER value; what follows an integer made with `CONVERT INTEGER4` or a negative one is not stated. | 4132, 4144 |
| X-57 | **Settled (QD64):** `INTEGER ARRAY : a1(0:SIZE INTEGER)` is taken; MAXINDEX gives 4. Was: Constants and enumeration bounds: `2*(3+1) : 10**2` shows operators in bounds (3887). Whether a bound may call a standard routine (SIZE, MININDEX) is not stated. | 3887, 4716 |
| X-58 | **Settled (QF01, QF02):** `INTEGER RANGE (0:200)` takes 1 byte (SIZE 1) and holds 200 (prints 200), so a range from 0 up is stored unsigned; `(0:127)` takes 1 byte, `(-10:990000)` 4 (QF01). `INTEGER RANGE (5:1)` (lower above upper) gives no message and the variable holds 3 (QF02). Was: INTEGER RANGE: is the stored form signed or unsigned when the lower bound is 0 or above? "(0:200) will require data-elements of at least 8 bits" (4352) needs unsigned; "(1:63) ... 6 bit integers" (4767) and "(0:127) ... 7 bit" (4819-4821) speak of bit counts that only make sense when packed. Is a range with lower > upper an error? | 4343, 4352, 4767 |
| X-59 | **Settled (QG07, QG08):** no limit message at these values: `REAL PRECISION (20)` is taken with no message and its SIZE is 8 (QG07); `INTEGER RANGE (0:5000000000)` is taken with no message and its SIZE is 4 (QG08). Was: Size limit of INTEGER RANGE and the largest PRECISION number are pushed to appendix C (4372). Not in these chapters. | 4343, 4372 |
| X-60 | **Settled (QD49):** `SIZE rl1` and `SIZE(rl1)` both give 4 for a REAL; `SIZE INTEGER2` gives 2. Was: SIZE with brackets: only `SIZE rl1` is shown (4646). `SIZE(rl1)`, `SIZE INTEGER ARRAY`, SIZE of an array type with no bounds - not stated. | 4646, 4651 |
| X-61 | **Settled (QD50):** `ADDR r1.f2 =: p` is ILLEGAL DATA TYPE "P": ADDR binds first, so the value is `(ADDR r1).f2`, an INTEGER. Was: `ADDR rec.element` (5349) is written with no brackets, while every other ADDR has them. Which binds first, ADDR or the dot? | 5349 |
| X-62 | **Settled (QD65):** `5 =: IND(p).f` (a dot on IND) stores into the record. Was: Dot on a pointer to a pointer, and dot on `IND(p)`, are not stated. Element of an array reached through a pointer is shown as `IND (arraypointer) (1,10)` (5957) - with a space. | 5343, 5957 |
| X-63 | **Settled (QD30, QD34, QD35):** `LABEL READ : l1` inside a routine is taken with no message; any LABEL declaration at the module level is MISPLACED STATEMENT "LABEL"; a LABEL declared and never placed gives WARNING NOT PREVIOUSLY DECLARED "L1" on the ENDROUTINE line. Was: LABEL: may a LABEL declaration carry anything else (start value, access, array)? Is a label that is used only as a mark, never by GO, allowed undeclared? (4291 says declaration is needed "if they are to be referred to by GO".) | 4291 |
| X-64 | **Settled (QD23):** `VOID : v1` is taken with no message. Was: VOID: "The general form of a void declaration is: VOID" (4304). May `VOID : x` be written? Not stated. | 4301-4304 |
| X-65 | **Settled (QD66):** `ts(1,3) =: s` as the first statement of a routine is read as a declaration: EXPECTS ":" ILLEGAL SYNTAX "(", WARNING IDENTIFIER ALREADY SPECIFIED/DECLARED "(", the warning EXPRESSION DOES NOT STORE A VALUE, ILLEGAL SYNTAX ")". In round brackets it is taken (expressions-statements.md D-35, QE47). Was: Unnamed set constant "must not be the first statement of a routine, unless the entire statement is contained within parentheses" (5787). The reason is not given; it looks like the X-24 clash (a type name at the start of a statement reads as a declaration). Does the same hold at other places where declarations may still come? | 5787 |
| X-66 | **Settled (QD51):** `days : s1 := days(mo,tu)` (the set type in front of the list) is refused: ILLEGAL SYNTAX "". Was: Set start values use a bare list in a declaration, but statements need the type in front (5689-5695). Whether `type(list)` is ALSO accepted as a start value in a declaration is not stated. | 5689 |
| X-67 | **Settled (QD52):** `BYTE : b1 := 65` and `INTEGER : i1 := #A` are both taken; both print 65. Was: BYTE with a start value that is a number rather than a character, and character literals as INTEGER start values, are not shown. | 4453 |
| X-68 | **Settled (QD53):** `INTEGER : a1 ; REAL : r1` on one line is taken with no message. Was: Several declarations on one line, and what ends a declaration (end of line, `;`), are chapter 2 matters; chapters 3-4 always show one per line. | - |
| X-69 | **Partly measured (QH16, QH17, QM12):** `ADDR n =: q` with n a data element of the module, then `DISPOSE q`, is taken with no message (QH16); the program then stops in nd500x with an MMU trap at address 4, so what DISPOSE does with it is not measured. `NEW (INTEGER) IN heap =: q` is taken and the stored value reads back (QH17). Two `NEW (INTEGER) IN heap` into `INTEGER ARRAY : heap(0:99)`, all zero before: heap(0) and heap(1) then hold 134219032 and 134219332 (two numbers 300 apart), the first INTEGER lies at heap(20) and the second at heap(23) (QM12, PLANC-500 G). The same two NEWs into `heap(0:9)` stop the program in nd500x with an MMU trap at address 4 and nothing printed. A start value on NEW not measured. Was: `NEW REAL IN store` (5902): how the INTEGER array is used up, and whether NEW takes a start value, are not stated. "DISPOSE ... created by use of the NEW data type IN array" (5908) - whether DISPOSE works on stack-made data is not stated. | 5902, 5908 |
| X-70 | **Settled (QD54):** a name with underscores (`week_end_x`) is taken. Was: Identifier with an underscore: `weekend_days` (4199), `safe_els` (5085), `FREE_P` (5923). Allowed characters are a chapter 2 matter; flagged because the lexer must take `_`. | 4199 |

---

## 4. Machine-dependent

Only what chapters 3 and 4 (and the UG places named) say. The full tables are in RM
appendix C, which is not part of this file. "All" means the text names no CPU.

| Item | What the text says | CPU | Source |
|---|---|---|---|
| INTEGER1 | 8-bit field, -128..127 | all | RM 4021-4023 |
| INTEGER2 | 16-bit field, -32768..32767 | all | RM 4025-4027 |
| INTEGER4 | 32-bit field, -2147483648..2147483647 | all | RM 4029-4031 |
| INTEGER (plain) | "will default to one of the variants depending on the machine implementation". Which one per CPU: not stated here (appendix C). | each differs | RM 4033 |
| REAL8 | 64-bit field, 10**-76..10**76, 15 significant digits | all | RM 4070-4072; UG 9944-9958 |
| REAL (plain) | "32, 48 or 64 bit format depending on the machine implementation and the floating-point hardware" | each differs | RM 4075 |
| REAL (plain), UG | 32 bits on MC680x0, Intel 80x86 and ND-500(0). On ND-1x0 either 32 or 48 bits. | MC68000, ND-500, ND-100 | UG 9922 |
| 48-bit real | "available on the ND-1x0 CPUs only" | ND-100 | UG 9938 |
| REAL PRECISION (4) | "will require 32 bit real data-elements" | not stated | RM 4380-4381 |
| REAL PRECISION (8) | "will require 48 bit real data-elements" (a 48-bit real exists on ND-100 only, per UG 9938) | not stated; by the UG it can only be ND-100 | RM 4383-4384 |
| Largest PRECISION number | "determined by the machine and the floating-point hardware"; number not given | each differs | RM 4372 |
| INTEGER RANGE storage | "smallest number of storage units able to hold all values of the range" | all | RM 4343 |
| INTEGER RANGE (-10:990000) | "will require 32 bit integer data-elements" | not stated | RM 4348-4349 |
| INTEGER RANGE (0:200) | "will require data-elements of at least 8 bits" | not stated | RM 4351-4352 |
| BYTE | same as INTEGER RANGE (0:255); in BYTES "each character is held as an unsigned 8 bit integer" | all | RM 4446, 5034 |
| ENUMERATION | "usually be held in an integer size storage location", which sets the largest number of names | each differs (appendix C) | RM 4184-4194 |
| ENUMERATION of 4 names, unpacked array | "a 16 bit word per array element" | ND-100 | RM 5484-5487 |
| ENUMERATION of 4 names, PACKED array | "an 8 bit field per array element, i.e. 5 words" for 10 elements | ND-100 | RM 5488-5489 |
| ENUMERATION of 4 names in RECORD PACKED | "2 bit instead of 16 bit field" | ND-100 | RM 5495 |
| BYTE in RECORD PACKED | "8 bit instead of 16 bit field" | ND-100 | RM 5496 |
| BOOLEAN in RECORD PACKED | "1 bit instead of 16 bit field" | ND-100 | RM 5497 |
| INTEGER1 ARRAY PACKED (1:500) | "will require 250 words" | ND-100 | RM 5473-5474 |
| INTEGER1 ARRAY (1:500), not packed | "will require 500 words and use only half of each word" | ND-100 | RM 5475-5476 |
| BITS | each element is one bit, "compressed into successive bits of storage" | all | RM 5117 |
| PACKED rules in full | "on both the ND-100, the ND-500 and the MC68000, are described in Appendix C" - not given here | ND-100, ND-500, MC68000 | RM 5501 |
| Packed record layout | Fields are given space from bit 31 down to bit 0. A component that does not fit in what is left of the 32-bit word starts a new word at the next byte boundary. At most 7 bits are left unused per component. | ND-500 | UG 9602-9607 |
| Packed array lower bound | A PACKED array of two-byte integer subtypes must not have a negative lower bound in any index range. The first element of a packed integer array must land on an odd byte; for more than one dimension, make the lower bound of the last dimension and the number of values in the index set a multiple of the number of elements per word. | ND-100 | UG 7179-7181 |
| Last dimension of a BYTES ARRAY | "certain restrictions on the ND-100 concerning the last dimension. It is imposed by hardware", described on manual page 235 (outside these chapters) | ND-100 | RM 4886, 5351 |
| Packed layout in general | "packed structures may differ from one CPU to another"; "no simple rule" | each differs | UG 9600, 6258 |
| Equivalence in records | Unpacked: lined up on the most significant bit. Packed: lined up on the least significant bits. | not stated | UG 6289 |
| Equivalence of different-size data | result depends on the storage layout of the machine | each differs (appendix C) | RM 4551 |
| Pointer size | depends on the type pointed at; per machine in appendix C | each differs | RM 4240 |
| Pointer comparison | pointers are compared as unsigned integers; their size is per machine | each differs | RM 4263-4265 |
| Record alignment | "according to the descriptions in Appendix C"; MOD overrides | each differs | RM 5257 |
| Set over integers | at most 256 values, 0..255 | all | RM 5551 |
| Set storage | one "indicator" per possible member; real size in appendix C | each differs | RM 5563 |
| Array element order | last index changes fastest (as Pascal, unlike FORTRAN) | all | RM 4738-4740 |
| Array storage | one element's storage times the number of elements | all | RM 4736 |
| Unset array elements | binary zero | all | RM 4742 |
| SIZE | counts in bytes | all | RM 4639 |
| Start value too large | no compile error, "some form of truncation"; at run time only the hardware's own checks | all | RM 4035, 4077, 4355, 4386 |
| FREE_P | points just after the loaded PLANC library routines; the library must be loaded last | not stated | RM 5918 |
