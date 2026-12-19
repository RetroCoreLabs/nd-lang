# PLANC message codes

<!-- Made by tools/gen_message_codes.py from src/planc/fe/messages.c. Do not edit by hand:
     change the table and run the script again. -->

Every message of the PLANC front end has a fixed code. The compiler, the linter and the
language server take the texts of a message from one table, `src/planc/fe/messages.c`:
the real compiler's text and the modern text with its help. The language server sends
the shown code (C004) in the `code` field of each diagnostic, and with
`messages: "nd"` the PLANCnnn code as before. A code is never given to another
message; PLANC031 is retired.

- **Real text** is the text the real compiler (PLANC-500 G) prints. `<...>` stands for a
  name or a word that is put in. A text in brackets means the real compiler has no text
  for the case and the message is ours.
- **ND-100 text** is given where PLANC-100 F prints another text.
- **Shown** is the code a message is shown with: `error[C004]: ...` in the modern messages,
  the `[C004]` of `planc --lint --messages nd`, and what `planc --explain` takes (the
  PLANCnnn code works there too). It is C and three digits for a message with the real
  compiler's text, F and four digits for one of ours; a message the front end marks as
  not from the compiler is shown with F and the same number.
- **Modern text** is what the compiler, the linter and the language server print by
  default; `<...>` is the word taken from the real text. When that word is empty the
  **Empty word** text is printed instead. **Help** is the help line (none when empty).
- **Long help** is what `planc --explain CODE` prints below the modern text.

## The two forms

By default (`--messages modern`):

```
ASSIGN.PLNC:3:3: error[C004]: 'B' is not declared
 3 |   B := 1
   |   ^
help: declare it before it is used, for example 'INTEGER : B'
```

With `--messages nd` (the compiler, `planc --lint`) or the language server setting
`initializationOptions.messages = "nd"` (VS Code: `planc.messages`), every message
with the real compiler's text, as before: `ASSIGN.PLNC:3: NOT PREVIOUSLY DECLARED "B"`.
Every comparison with the real compilers uses this form.

A few words of a syntax message have a text and help of their own, because they are
operators PLANC does not have: `:=` ("PLANC assigns with 'value =: name'", and the
help `write '1 =: B'` made from a source line of the form `name := value`), `<>` and
`=<`; and the word END OF STATEMENT ("the statement ends before it is complete").

## Knock-on messages

The real compiler often gives several messages for one mistake. The modern form leaves
out the ones that only follow from an earlier message; `--messages nd` keeps them all.
The rules (`planc_messages_knock_on`, src/planc/fe/messages.c), with "earlier" in the
order the compiler gives the messages:

1. **One statement, one error.** A statement is a source line, or a part of a line between
   `;` (`1 =: a ; 2 =: b`). When a statement has an error, only its first error is shown,
   and the warnings and later errors of the statement are left out: after the first error
   the parser reads the rest of the statement as something else (`B := 1` with B not
   declared: B is read as the type of a declaration, so EXPECTS ":" and IDENTIFIER
   ALREADY SPECIFIED/DECLARED ":=" follow). Kept beside the first error: one message
   about an operator PLANC does not have (`:=`, `<>`, `=<`), because the operator is a
   mistake of its own and the first error can come from it (`IF n <> 5`: the test is
   read as `n` alone, which is no BOOLEAN).
2. **INISTACK INVOCATION MISSING once.** The compiler gives it on every statement of the
   main program before INISTACK and again on its ENDROUTINE (parse.c, the note above the
   INISTACK check). Only the first is shown. It takes no part in rule 1: it is about the
   main program, not the statement it stands on.
3. **MISPLACED STATEMENT "ENDMODULE" after a broken module.** The compiler gives it at
   ENDMODULE when the main program ended without INISTACK or the module's name was taken
   (module_broken in parse.c); after one of those errors it is left out.

A left-out error still counts: the exit status and `planc --counts` are the same in both
forms. Limits: a `;` inside `'...'` is not counted as a statement end, and other comment
or string forms are not looked at; in the compiler, a message in an included file is
taken as part 0 of its line.

92 codes.

| Code | Shown | Real text | ND-100 text | Modern text | Empty word | Help | Long help |
|---|---|---|---|---|---|---|---|
| PLANC001 | C001 | `ILLEGAL CHARACTER` |  | this character, or this number, is not PLANC |  |  | A character the language does not have, or a malformed number. |
| PLANC002 | C002 | `ILLEGAL SYNTAX "<text>"` |  | '&lt;text&gt;' cannot stand here | the statement cannot be read here |  | The compiler cannot use this word here. |
| PLANC003 | C003 | `EXPECTS "<x>" ILLEGAL SYNTAX "<text>"` |  | expected '&lt;x&gt;' here, found '&lt;text&gt;' | expected '&lt;x&gt;' here |  | A word was needed here (&lt;x&gt;) and another stands in its place. |
| PLANC004 | C004 | `NOT PREVIOUSLY DECLARED "<name>"` |  | '&lt;name&gt;' is not declared | a name is used that is not declared | declare it before it is used, for example 'INTEGER : &lt;name&gt;' | The name is used before it is declared. |
| PLANC005 | C005 | `IDENTIFIER ALREADY SPECIFIED/DECLARED "<name>"` |  | '&lt;name&gt;' already means something here | this name already means something here | use another name, or remove one of the declarations | The name already means something in this place. |
| PLANC006 | C006 | `MISPLACED STATEMENT "<text>"` |  | '&lt;text&gt;' may not stand at this place | this statement may not stand at this place |  | This kind of statement may not stand at this place in the module or the routine. |
| PLANC007 | C007 | `EXPRESSION DOES NOT STORE A VALUE` |  | the value of this expression is not stored anywhere |  | store it with 'expression =: name' | The statement computes a value and puts it nowhere. |
| PLANC008 | C008 | `MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON` |  | a construct is still open where the routine ends |  | close it with ENDIF, ENDCASE, ENDFOR, ENDDO or ENDON | A construct is still open where the routine ends. |
| PLANC009 | C009 | `ILLEGAL MODULE TERMINATION` |  | the module ends in a wrong way |  | end the module with ENDMODULE | The module or the included file ends in a wrong way. |
| PLANC010 | C010 | `ILLEGAL DATA TYPE "<text>"` |  | '&lt;text&gt;' has a type that does not fit here | a value has a type that does not fit here |  | A value or a name has a type that does not fit where it is used. |
| PLANC011 | C011 | `ILLEGAL OPERAND FOR STORE OPERATOR "<name>"` |  | a value cannot be stored into '&lt;name&gt;' | the target of '=:' cannot be stored into; PLANC stores with 'value =: name' |  | The target of =: is not something a value can be stored into. |
| PLANC012 | C012 | `THE MON-CALL-NAMES FILE WAS NOT FOUND` |  | the file that gives monitor call names their numbers was not found |  | give the directory of (SYSTEM)MON-CALL-NAMES:DATA with -I | A monitor call is written with its name and the file that gives the names their numbers is missing. |
| PLANC013 | C013 | `INVALID MONITOR CALL NAME` |  | this monitor call name is not in the monitor call names file |  |  | The monitor call name is not in the monitor call names file. |
| PLANC014 | C014 | `ARRAY BOUNDS MISSING "<name>"` |  | the array '&lt;name&gt;' has no bounds | an array is declared without bounds | give the bounds, for example 'INTEGER ARRAY : &lt;name&gt;(1:10)' | An array is declared without bounds where bounds are needed. |
| PLANC015 | C015 | `ILLEGAL FORMAL PARAMETER IN MACRO` |  | a formal parameter of this macro is written in a form the compiler does not take |  |  | A formal parameter of a macro is not written in a form the compiler takes. |
| PLANC016 | C016 | `ILLEGAL PARAMETER REFERENCE IN MACRO BODY` |  | the macro body refers to a parameter in a way the compiler does not take |  |  | The body of a macro refers to a parameter in a way the compiler does not take. |
| PLANC017 | C017 | `ILLEGAL NESTED MACRO DEFINITION` |  | a macro is defined inside the text of another macro call |  |  | A macro is defined inside the text of another macro call. |
| PLANC018 | C018 | `INVALID PARAMETER LIST "<name>"` |  | the parameters do not fit '&lt;name&gt;' | the parameters do not fit the routine | check the number and the kinds of the parameters | The number or the kinds of the parameters do not fit the routine, the macro or the standard routine. |
| PLANC019 | C019 | `IDENTIFIER IN EXPORT, BUT NO DECLARATION "<name>"` |  | '&lt;name&gt;' is exported but this module never declares it | a name is exported but this module never declares it | declare it in the module, or take it out of the EXPORT | A name is exported from the module but the module never declares it. |
| PLANC020 | C026 | `MISPLACED ENDMACRO COMMAND` |  | $ENDMACRO with no $MACRO open |  |  | $ENDMACRO with no $MACRO open. |
| PLANC021 | C027 | `TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS` |  | includes and macro calls are nested too deep |  |  | Includes and macro calls are nested deeper than the compiler allows. |
| PLANC022 | C028 | `MUST BE A RECORD OR RECORD POINTER "<type>"` |  | USING needs a record or a pointer to a record, not '&lt;type&gt;' | USING needs a record or a pointer to a record |  | USING needs a record or a pointer to a record. |
| PLANC023 | C029 | `ILLEGAL USING-ENDUSING NESTING` |  | USING and ENDUSING do not close each other in order |  |  | USING and ENDUSING do not close each other in order. |
| PLANC024 | C030 | `OUT OF RANGE` |  | the values of this type or selector do not fit the range 0 to 255 that sets and CASE use |  |  | The values of this type or selector do not fit the 0 to 255 range the compiler uses for sets and CASE. |
| PLANC025 | C031 | `SET MEMBER OVERLAP` |  | a set member is written twice, or lies outside 0 to 255 |  |  | A set member is written twice, or lies outside 0 to 255. |
| PLANC026 | C032 | `INCASE CONTAINS INVALID VALUE` |  | an INCASE value is repeated, or is above what the selector can hold |  |  | An INCASE value is repeated, or is above what the selector can hold. |
| PLANC027 | C033 | `QUALIFIER REQUIRED FOR THIS RECORD COMPONENT "<name>"` |  | the record component '&lt;name&gt;' needs its record in front of it | a record component is named without its record | write it as record.&lt;name&gt; | A record component is named without the record in front of it. |
| PLANC028 | C034 | `ILLEGAL DATA-ELEMENT TO BE CONVERTED` |  | FORCE or CONVERT cannot be used between these types |  |  | FORCE or CONVERT is used between types it cannot take. |
| PLANC029 | C035 | `INVALID USE OF KEYWORD "<word>"` |  | '&lt;word&gt;' is a reserved word and cannot be used as a name | a reserved word is used as a name | choose another name | A reserved word is used as a name. |
| PLANC030 | C036 | `ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN` |  | this routine gives a value but has no RETURN |  | add a RETURN to the routine | A routine that gives a value has no RETURN. |
| PLANC032 | C037 | `DATA TYPE NOT PREVIOUSLY SPECIFIED "<name>"` |  | the type '&lt;name&gt;' is named as the target of a pointer but never declared | a type is named as the target of a pointer but never declared | declare the type | A type is named only as the target of a pointer and never declared. |
| PLANC033 | C038 | `INISTACK INVOCATION MISSING` |  | the main program does not start with INISTACK |  | make 'INISTACK stack' the first statement of the main program, with 'INTEGER ARRAY : stack(0:300)' declared in the module | The main program starts without INISTACK. |
| PLANC034 | C039 | `NEGATIVE BOUND ILLEGAL "<name>"` |  | the array '&lt;name&gt;' of bytes or bits has a negative lowest index | an array of bytes or bits has a negative lowest index |  | An array of bytes or bits has a negative lowest index (PLANC-100 only). |
| PLANC035 | C040 | `INVALID ARRAY FOR INISTACK INVOCATION "<name>"` |  | '&lt;name&gt;' cannot be the stack of INISTACK | this array cannot be the stack of INISTACK | declare the stack array in the module, not in a routine | The array given to INISTACK is not a stack the compiler can use. |
| PLANC036 | C041 | `INVALID COMMAND` |  | this $ command does not exist |  |  | A $ word that is no command of this compiler. |
| PLANC037 | C042 | `AMBIGUOUS COMMAND` |  | this short command name fits more than one command |  | write more of the command name | A short command name that fits more than one command. |
| PLANC038 | C043 | `ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND` |  | $ELSE, $ELSIF, $ENDIF or $THEN with no $IF open |  |  | $ELSE, $ELSIF, $ENDIF or $THEN with no $IF open. |
| PLANC039 | C044 | `INITIAL VALUE ILLEGAL HERE "<name>"` |  | '&lt;name&gt;' cannot have a start value here | a start value is given where none is taken | store the value with '=:' in the body of the routine instead | A start value is given where the language does not take one. |
| PLANC040 | C045 | `NOT IMPLEMENTED` |  | the compiler does not do this |  |  | The compiler does not do this (for example FOR over a set in reverse). |
| PLANC041 | C046 | `- IN RECORD SPECIFICATION` |  | there is a mistake inside this record declaration |  |  | A mistake inside a record declaration. |
| PLANC042 | C047 | `Illegal number base` |  | the base of this number is outside 2 to 36 |  |  | A based number with a base outside 2 to 36 (PLANC-500). |
| PLANC043 | C048 | `Exponent is too large` | `EXPONENT IS TOO LARGE` | the exponent of this real number is above 76 |  |  | A real number with an exponent above 76. |
| PLANC044 | C049 | `LINE IS TOO LONG` |  | this source line is too long |  | split the line: PLANC-500 takes lines shorter than 256 characters, PLANC-100 shorter than 150 | A source line is too long (256 characters on PLANC-500, 150 on PLANC-100). |
| PLANC045 | C050 | `INSUFFICIENT BUFFER SPACE FOR COMPILER` |  | this string is longer than 140 characters |  | split the string | A string of more than 140 characters. |
| PLANC046 | F1000 | `(none: the real compiler says nothing)` |  | a string is not closed before the end of the file |  | close the string with ' | A string is not closed before the end of the file. |
| PLANC047 | F1001 | `(not given any more)` |  | a control character stands in the source |  |  | A control character in the source. |
| PLANC048 | F1002 | `(not measured)` |  | a # stands at the very end of the file |  |  | A # at the very end of the file. |
| PLANC049 | F1003 | `(a SINTRAN error on the real compiler)` |  | the file named in $INCLUDE cannot be found |  | give its directory with -I | A file named in $INCLUDE cannot be found. |
| PLANC050 | F1004 | `(ours)` |  | this part of the language is not built in this compiler yet |  |  | This part of the language is not built in this compiler yet. |
| PLANC051 | F1005 | `(ours)` |  | the statement order check and the parser disagree |  |  | The statement order check and the parser disagree (planc --order-shadow). |
| PLANC052 | C020 | `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME` |  | this compiler command needs a constant, and the name given is none |  |  | A compiler command needs a constant and the name given is none. |
| PLANC053 | C021 | `MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION` |  | the array is indexed with more indexes than it has dimensions |  |  | An array is indexed with more indexes than it has dimensions. |
| PLANC054 | C022 | `IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD "<name>"` |  | '&lt;name&gt;' has a dot behind it but is not a record | a name with a dot behind it is not a record |  | A name with a dot behind it is not a record. |
| PLANC055 | C023 | `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS` |  | this CASE has no ELSE, and not every value has its INCASE |  | add an ELSE part | A CASE has no ELSE and not every value has its INCASE. |
| PLANC056 | C024 | `INVALID CONDITIONAL EXPRESSION "<name>"` |  | the test '&lt;name&gt;' is not a BOOLEAN | the test of this IF or loop is not a BOOLEAN | write a comparison or another BOOLEAN value | The test of an IF or a loop is not a BOOLEAN. |
| PLANC057 | C025 | `INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE` |  | the routine writes this parameter, and the value given cannot be written to |  | pass a variable, not a constant or an expression | A value that cannot be written to is given for a parameter that is written. |
| PLANC058 | C1006 | `ILL. REFERENCE(S)` |  | this line of inline assembly names something the assembler does not know |  |  | A line of inline assembly names something the assembler does not know. |
| PLANC059 | C1007 | `ILL. CHARACTER` |  | this line of inline assembly has a character or a digit the assembler does not take |  |  | A line of inline assembly has a character or a digit the assembler does not take. |
| PLANC060 | C1008 | `ILL. INSTRUCTION/EXPRESSION` |  | an operand of this line of inline assembly does not fit the instruction |  |  | A line of inline assembly has an operand that does not fit the instruction. |
| PLANC061 | C1009 | `ILLEGAL REFERENCE(S)` |  | this line of inline assembly names something that is not declared |  |  | A line of inline assembly (ND-500) names something that is not declared. |
| PLANC062 | C1010 | `OPERATION   UPON WRONG DATA TYPE` |  | this line of inline assembly adds a number to a data-element or takes one away |  |  | A line of inline assembly (ND-500) adds a number to a data-element or takes one away. |
| PLANC063 | C1011 | `ILLEGAL GO DESTINATION` |  | a GO in inline assembly names a number, not a label |  |  | A GO in a line of inline assembly (ND-500) names a number, not a label. |
| PLANC064 | C1012 | `OPERATION   NOT RECOGNIZED` |  | this line of inline assembly has a word that is no instruction here |  |  | A line of inline assembly (ND-500) has a word that is no instruction, or a word that the register or type in front of it does not take. |
| PLANC065 | C1013 | `ILLEGAL EXPRESSION` |  | an operand expression of this line of inline assembly lacks an operand |  |  | The expression of an operand of a line of inline assembly (ND-500) lacks an operand. |
| PLANC066 | C1014 | `BAD OPERAND` |  | something follows a complete operand in this line of inline assembly |  |  | Something follows a complete operand in a line of inline assembly (ND-500). |
| PLANC067 | C1015 | `BAD NUMBER` |  | a number in this line of inline assembly has a digit its base does not have |  |  | A number of a line of inline assembly (ND-500) has a digit its base does not have. |
| PLANC068 | C1016 | `ATTEMPT TO DIVIDE BY ZERO` |  | a number expression in this line of inline assembly divides by zero |  |  | A number expression of a line of inline assembly (ND-500) divides by zero. |
| PLANC069 | C1017 | `TOO MANY OPERANDS` |  | this instruction has more operands than it takes |  |  | An instruction of a line of inline assembly (ND-500) has more operands than it takes. |
| PLANC070 | C1018 | `MISSING OPERAND(S)` |  | this instruction has fewer operands than it needs |  |  | An instruction of a line of inline assembly (ND-500) has fewer operands than it needs. |
| PLANC071 | C1019 | `FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION` |  | this FOR loop runs at most once |  |  | The FOR loop runs at most once: a range whose first bound is not below the last, or a single value (PLANC-100). |
| PLANC072 | C1020 | `COMMAND NOT PERMITTED WITHIN MODULES` |  | this compiler command may only stand between modules |  | move it in front of MODULE | A compiler command that may stand only between modules ($REAL-PRECISION) is given inside a module (PLANC-500). |
| PLANC073 | C1021 | `WRONG REGISTER TYPE` |  | this register is of another kind than the instruction's register |  |  | A line of inline assembly (ND-500) gives a register of another kind than the instruction's register: F1 * D2, W1 := F2. |
| PLANC074 | C1022 | `SYNTAX ERROR IN GENERAL OPERAND` |  | an operand of inline assembly cannot be an element of an array or of a BYTES |  |  | An operand of a line of inline assembly (ND-500) is an element of an array or of a BYTES: a(2), a(i), txt(1). |
| PLANC075 | C1023 | `INCOMPATIBLE DATA TYPES "<text>"` |  | a value of another type is wanted here: '&lt;text&gt;' | a value of another type is wanted here |  | A value of one type stands where a value of another type is wanted; here: a type word with POINTER at the start of a statement, followed by a word that is not a value. |
| PLANC076 | C1024 | `WHILE NOT INSIDE LOOP` |  | WHILE stands where no DO or FOR loop is open |  |  | A WHILE stands where no DO or FOR loop is open (PLANC-500). |
| PLANC077 | C1025 | `INITIALIZATION VALUES OVERFLOW DECLARED SIZE "<name>"` |  | the start value of '&lt;name&gt;' has more values than its bounds have room for | the start value has more values than the bounds have room for |  | The start value has more values (or characters) than the declared bounds have room for (PLANC-500). |
| PLANC078 | C1026 | `INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ "<text>"` |  | a routine type cannot stand here as an in-value, an out-value or a parameter: '&lt;text&gt;' | a routine type cannot stand here as an in-value, an out-value or a parameter | use a pointer to the routine type | A routine type stands as the in-value, the out-value or a parameter of a routine type; a pointer to a routine may stand there (PLANC-500). |
| PLANC079 | C1027 | `IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT "<name>"` |  | '&lt;name&gt;' behind the dot is not a component of the record | the name behind the dot is not a component of the record |  | The name behind the dot is a constant, not a component of the record (PLANC-100). |
| PLANC080 | C1028 | `INCONSISTENT DIMENSIONS "<name>"` |  | the dimensions of '&lt;name&gt;' do not fit | the dimensions do not fit |  | The start value of an array of arrays has a value where a list in brackets is due, above the last level of the array, or the dimension of MININDEX or MAXINDEX is below 1 or above the number of dimensions of the array. |
| PLANC081 | C1029 | `NO MORE SPACE FOR LOCAL DATA-ELEMENTS` |  | there is no room for local data here |  |  | A value needs a work place and there is no room for local data here: at the outer level of a module, before any routine, a comparison has none (PLANC-500). |
| PLANC082 | C1030 | `EXITFOR ALREADY PRESENT WITHIN THE LOOP` |  | this FOR already has an EXITFOR part; only one is allowed |  |  | A FOR has a second EXITFOR group; only one is allowed. |
| PLANC083 | C1031 | `EXITWHILE ALREADY PRESENT WITHIN THE LOOP` |  | this FOR already has an EXITWHILE part; only one is allowed |  |  | A FOR has a second EXITWHILE group; only one is allowed. |
| PLANC084 | C1032 | `MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE "<name>"` |  | IN takes an array of one dimension; '&lt;name&gt;' has more | IN takes an array of one dimension |  | The right side of IN is an array of arrays; IN takes an array of one dimension. |
| PLANC085 | C1033 | `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME "<name>"` |  | the dimension given to MININDEX or MAXINDEX is not a constant: '&lt;name&gt;' | the dimension given to MININDEX or MAXINDEX is not a constant |  | The dimension written in MININDEX or MAXINDEX is not a constant. |
| PLANC086 | C1034 | `ILLEGAL TO EXPORT THIS IDENTIFIER "<name>"` |  | '&lt;name&gt;' cannot be exported | this name cannot be exported | only data-elements and routines declared in this module can be exported | An EXPORT names a type, a constant or an imported name; only data-elements and routines declared in the module can be exported. |
| PLANC087 | C1035 | `ILLEGAL TO IMPORT THIS IDENTIFIER "<name>"` |  | '&lt;name&gt;' is imported, but no module around it declares it | a name is imported, but no module around it declares it |  | An inner module imports a name that no module around it declares. |
| PLANC088 | C1036 | `EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE "<name>"` |  | '&lt;name&gt;' is exported here, but a module around it imports it | a name is exported here, but a module around it imports it |  | An inner module exports a name that a module around it imports. |
| PLANC089 | C1037 | `ARRAY INDEX OUT OF RANGE` |  | a constant index lies outside the bounds of its array |  |  | With $OPTION ARRAY-INDEX-CHECK ON, a constant index lies outside the bounds of its array. |
| PLANC090 | C1038 | `CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT "<name>"` |  | '&lt;name&gt;' has another type, or is no data-element, in the module around it | an imported name has another type in the module around it |  | An inner module imports a name that the module around it has with another type, or as something that is no data-element. |
| PLANC091 | C1039 | `ILLEGAL COMMAND IN DEBUG-MODE` |  | $MODULE-LIBRARY-MODE after $DEBUG-MODE ON is not carried out |  |  | $MODULE-LIBRARY-MODE after $DEBUG-MODE ON: PLANC-500 G does not carry the command out. |
| PLANC092 | C1040 | `ILLEGAL INLINE INVOCATION` |  | an INLINE routine cannot be invoked inside the body of an INLINE routine |  |  | An INLINE routine is invoked inside the body of an INLINE routine; the body of an INLINE routine may not invoke one. |
| PLANC093 | F1041 | `(ours)` |  | this range does not fit the bits the real compiler gives it |  | use a range the bits can hold, for example (-2:1) in place of (-1:1) | A range with a negative bound in a RECORD PACKED gets the bits the real PLANC-500 compiler gives it, and those bits cannot hold every value of the range: such a value reads back as another one. |
