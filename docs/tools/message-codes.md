# PLANC message codes

<!-- Made by tools/gen_message_codes.py from src/planc/fe/messages.c. Do not edit by hand:
     change the table and run the script again. -->

Every message of the PLANC front end has a fixed code. The compiler, the linter and the
language server take the text of a message from one table, `src/planc/fe/messages.c`, and the
language server sends the code in the `code` field of each diagnostic. A code is never
given to another message; PLANC031 is retired.

- **Real text** is the text the real compiler (PLANC-500 G) prints. `<...>` stands for a
  name or a word that is put in. A text in brackets means the real compiler has no text
  for the case and the message is ours.
- **ND-100 text** is given where PLANC-100 F prints another text.
- **Meaning** is a plain sentence about the message.

91 codes.

| Code | Real text | ND-100 text | Meaning |
|---|---|---|---|
| PLANC001 | `ILLEGAL CHARACTER` |  | A character the language does not have, or a malformed number. |
| PLANC002 | `ILLEGAL SYNTAX "<text>"` |  | The compiler cannot use this word here. |
| PLANC003 | `EXPECTS "<x>" ILLEGAL SYNTAX "<text>"` |  | A word was needed here (&lt;x&gt;) and another stands in its place. |
| PLANC004 | `NOT PREVIOUSLY DECLARED "<name>"` |  | The name is used before it is declared. |
| PLANC005 | `IDENTIFIER ALREADY SPECIFIED/DECLARED "<name>"` |  | The name already means something in this place. |
| PLANC006 | `MISPLACED STATEMENT "<text>"` |  | This kind of statement may not stand at this place in the module or the routine. |
| PLANC007 | `EXPRESSION DOES NOT STORE A VALUE` |  | The statement computes a value and puts it nowhere. |
| PLANC008 | `MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON` |  | A construct is still open where the routine ends. |
| PLANC009 | `ILLEGAL MODULE TERMINATION` |  | The module or the included file ends in a wrong way. |
| PLANC010 | `ILLEGAL DATA TYPE "<text>"` |  | A value or a name has a type that does not fit where it is used. |
| PLANC011 | `ILLEGAL OPERAND FOR STORE OPERATOR "<name>"` |  | The target of =: is not something a value can be stored into. |
| PLANC012 | `THE MON-CALL-NAMES FILE WAS NOT FOUND` |  | A monitor call is written with its name and the file that gives the names their numbers is missing. |
| PLANC013 | `INVALID MONITOR CALL NAME` |  | The monitor call name is not in the monitor call names file. |
| PLANC014 | `ARRAY BOUNDS MISSING "<name>"` |  | An array is declared without bounds where bounds are needed. |
| PLANC015 | `ILLEGAL FORMAL PARAMETER IN MACRO` |  | A formal parameter of a macro is not written in a form the compiler takes. |
| PLANC016 | `ILLEGAL PARAMETER REFERENCE IN MACRO BODY` |  | The body of a macro refers to a parameter in a way the compiler does not take. |
| PLANC017 | `ILLEGAL NESTED MACRO DEFINITION` |  | A macro is defined inside the text of another macro call. |
| PLANC018 | `INVALID PARAMETER LIST "<name>"` |  | The number or the kinds of the parameters do not fit the routine, the macro or the standard routine. |
| PLANC019 | `IDENTIFIER IN EXPORT, BUT NO DECLARATION "<name>"` |  | A name is exported from the module but the module never declares it. |
| PLANC020 | `MISPLACED ENDMACRO COMMAND` |  | $ENDMACRO with no $MACRO open. |
| PLANC021 | `TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS` |  | Includes and macro calls are nested deeper than the compiler allows. |
| PLANC022 | `MUST BE A RECORD OR RECORD POINTER "<type>"` |  | USING needs a record or a pointer to a record. |
| PLANC023 | `ILLEGAL USING-ENDUSING NESTING` |  | USING and ENDUSING do not close each other in order. |
| PLANC024 | `OUT OF RANGE` |  | The values of this type or selector do not fit the 0 to 255 range the compiler uses for sets and CASE. |
| PLANC025 | `SET MEMBER OVERLAP` |  | A set member is written twice, or lies outside 0 to 255. |
| PLANC026 | `INCASE CONTAINS INVALID VALUE` |  | An INCASE value is repeated, or is above what the selector can hold. |
| PLANC027 | `QUALIFIER REQUIRED FOR THIS RECORD COMPONENT "<name>"` |  | A record component is named without the record in front of it. |
| PLANC028 | `ILLEGAL DATA-ELEMENT TO BE CONVERTED` |  | FORCE or CONVERT is used between types it cannot take. |
| PLANC029 | `INVALID USE OF KEYWORD "<word>"` |  | A reserved word is used as a name. |
| PLANC030 | `ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN` |  | A routine that gives a value has no RETURN. |
| PLANC032 | `DATA TYPE NOT PREVIOUSLY SPECIFIED "<name>"` |  | A type is named only as the target of a pointer and never declared. |
| PLANC033 | `INISTACK INVOCATION MISSING` |  | The main program starts without INISTACK. |
| PLANC034 | `NEGATIVE BOUND ILLEGAL "<name>"` |  | An array of bytes or bits has a negative lowest index (PLANC-100 only). |
| PLANC035 | `INVALID ARRAY FOR INISTACK INVOCATION "<name>"` |  | The array given to INISTACK is not a stack the compiler can use. |
| PLANC036 | `INVALID COMMAND` |  | A $ word that is no command of this compiler. |
| PLANC037 | `AMBIGUOUS COMMAND` |  | A short command name that fits more than one command. |
| PLANC038 | `ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND` |  | $ELSE, $ELSIF, $ENDIF or $THEN with no $IF open. |
| PLANC039 | `INITIAL VALUE ILLEGAL HERE "<name>"` |  | A start value is given where the language does not take one. |
| PLANC040 | `NOT IMPLEMENTED` |  | The compiler does not do this (for example FOR over a set in reverse). |
| PLANC041 | `- IN RECORD SPECIFICATION` |  | A mistake inside a record declaration. |
| PLANC042 | `Illegal number base` |  | A based number with a base outside 2 to 36 (PLANC-500). |
| PLANC043 | `Exponent is too large` | `EXPONENT IS TOO LARGE` | A real number with an exponent above 76. |
| PLANC044 | `LINE IS TOO LONG` |  | A source line is too long (256 characters on PLANC-500, 150 on PLANC-100). |
| PLANC045 | `INSUFFICIENT BUFFER SPACE FOR COMPILER` |  | A string of more than 140 characters. |
| PLANC046 | `(none: the real compiler says nothing)` |  | A string is not closed before the end of the file. |
| PLANC047 | `(not given any more)` |  | A control character in the source. |
| PLANC048 | `(not measured)` |  | A # at the very end of the file. |
| PLANC049 | `(a SINTRAN error on the real compiler)` |  | A file named in $INCLUDE cannot be found. |
| PLANC050 | `(ours)` |  | This part of the language is not built in this compiler yet. |
| PLANC051 | `(ours)` |  | The statement order check and the parser disagree (planc --order-shadow). |
| PLANC052 | `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME` |  | A compiler command needs a constant and the name given is none. |
| PLANC053 | `MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION` |  | An array is indexed with more indexes than it has dimensions. |
| PLANC054 | `IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD "<name>"` |  | A name with a dot behind it is not a record. |
| PLANC055 | `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS` |  | A CASE has no ELSE and not every value has its INCASE. |
| PLANC056 | `INVALID CONDITIONAL EXPRESSION "<name>"` |  | The test of an IF or a loop is not a BOOLEAN. |
| PLANC057 | `INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE` |  | A value that cannot be written to is given for a parameter that is written. |
| PLANC058 | `ILL. REFERENCE(S)` |  | A line of inline assembly names something the assembler does not know. |
| PLANC059 | `ILL. CHARACTER` |  | A line of inline assembly has a character or a digit the assembler does not take. |
| PLANC060 | `ILL. INSTRUCTION/EXPRESSION` |  | A line of inline assembly has an operand that does not fit the instruction. |
| PLANC061 | `ILLEGAL REFERENCE(S)` |  | A line of inline assembly (ND-500) names something that is not declared. |
| PLANC062 | `OPERATION   UPON WRONG DATA TYPE` |  | A line of inline assembly (ND-500) adds a number to a data-element or takes one away. |
| PLANC063 | `ILLEGAL GO DESTINATION` |  | A GO in a line of inline assembly (ND-500) names a number, not a label. |
| PLANC064 | `OPERATION   NOT RECOGNIZED` |  | A line of inline assembly (ND-500) has a word that is no instruction, or a word that the register or type in front of it does not take. |
| PLANC065 | `ILLEGAL EXPRESSION` |  | The expression of an operand of a line of inline assembly (ND-500) lacks an operand. |
| PLANC066 | `BAD OPERAND` |  | Something follows a complete operand in a line of inline assembly (ND-500). |
| PLANC067 | `BAD NUMBER` |  | A number of a line of inline assembly (ND-500) has a digit its base does not have. |
| PLANC068 | `ATTEMPT TO DIVIDE BY ZERO` |  | A number expression of a line of inline assembly (ND-500) divides by zero. |
| PLANC069 | `TOO MANY OPERANDS` |  | An instruction of a line of inline assembly (ND-500) has more operands than it takes. |
| PLANC070 | `MISSING OPERAND(S)` |  | An instruction of a line of inline assembly (ND-500) has fewer operands than it needs. |
| PLANC071 | `FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION` |  | The FOR loop runs at most once: a range whose first bound is not below the last, or a single value (PLANC-100). |
| PLANC072 | `COMMAND NOT PERMITTED WITHIN MODULES` |  | A compiler command that may stand only between modules ($REAL-PRECISION) is given inside a module (PLANC-500). |
| PLANC073 | `WRONG REGISTER TYPE` |  | A line of inline assembly (ND-500) gives a register of another kind than the instruction's register: F1 * D2, W1 := F2. |
| PLANC074 | `SYNTAX ERROR IN GENERAL OPERAND` |  | An operand of a line of inline assembly (ND-500) is an element of an array or of a BYTES: a(2), a(i), txt(1). |
| PLANC075 | `INCOMPATIBLE DATA TYPES "<text>"` |  | A value of one type stands where a value of another type is wanted; here: a type word with POINTER at the start of a statement, followed by a word that is not a value. |
| PLANC076 | `WHILE NOT INSIDE LOOP` |  | A WHILE stands where no DO or FOR loop is open (PLANC-500). |
| PLANC077 | `INITIALIZATION VALUES OVERFLOW DECLARED SIZE "<name>"` |  | The start value has more values (or characters) than the declared bounds have room for (PLANC-500). |
| PLANC078 | `INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ "<text>"` |  | A routine type stands as the in-value, the out-value or a parameter of a routine type; a pointer to a routine may stand there (PLANC-500). |
| PLANC079 | `IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT "<name>"` |  | The name behind the dot is a constant, not a component of the record (PLANC-100). |
| PLANC080 | `INCONSISTENT DIMENSIONS "<name>"` |  | The start value of an array of arrays has a value where a list in brackets is due, above the last level of the array, or the dimension of MININDEX or MAXINDEX is below 1 or above the number of dimensions of the array. |
| PLANC081 | `NO MORE SPACE FOR LOCAL DATA-ELEMENTS` |  | A value needs a work place and there is no room for local data here: at the outer level of a module, before any routine, a comparison has none (PLANC-500). |
| PLANC082 | `EXITFOR ALREADY PRESENT WITHIN THE LOOP` |  | A FOR has a second EXITFOR group; only one is allowed. |
| PLANC083 | `EXITWHILE ALREADY PRESENT WITHIN THE LOOP` |  | A FOR has a second EXITWHILE group; only one is allowed. |
| PLANC084 | `MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE "<name>"` |  | The right side of IN is an array of arrays; IN takes an array of one dimension. |
| PLANC085 | `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME "<name>"` |  | The dimension written in MININDEX or MAXINDEX is not a constant. |
| PLANC086 | `ILLEGAL TO EXPORT THIS IDENTIFIER "<name>"` |  | An EXPORT names a type, a constant or an imported name; only data-elements and routines declared in the module can be exported. |
| PLANC087 | `ILLEGAL TO IMPORT THIS IDENTIFIER "<name>"` |  | An inner module imports a name that no module around it declares. |
| PLANC088 | `EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE "<name>"` |  | An inner module exports a name that a module around it imports. |
| PLANC089 | `ARRAY INDEX OUT OF RANGE` |  | With $OPTION ARRAY-INDEX-CHECK ON, a constant index lies outside the bounds of its array. |
| PLANC090 | `CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT "<name>"` |  | An inner module imports a name that the module around it has with another type, or as something that is no data-element. |
| PLANC091 | `ILLEGAL COMMAND IN DEBUG-MODE` |  | $MODULE-LIBRARY-MODE after $DEBUG-MODE ON: PLANC-500 G does not carry the command out. |
| PLANC092 | `ILLEGAL INLINE INVOCATION` |  | An INLINE routine is invoked inside the body of an INLINE routine; the body of an INLINE routine may not invoke one. |
