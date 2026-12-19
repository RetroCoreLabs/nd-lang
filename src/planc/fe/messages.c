/*
 * messages.c - the table of the front end's messages (plan C16).
 *
 * One entry for each planc_diag_id: a fixed code that never changes (PLANC001 ...), the form of
 * the real compiler's text (PLANC-500 G; <...> stands for a name or a word the message puts in),
 * and a plain sentence for a person who does not know the real compiler's wording. The codes are
 * handed out in the order the entries stood in planc.h on 2026-10-18 and are kept for good:
 * a new message gets the next number, an old one is never renumbered. PLANC031 was the catch-all
 * id "another text about types"; it is retired (2026-10-18: every text has an id of its own) and
 * is not handed out again.
 *
 * Every text the front end gives as the real compiler's is made from this table: a form with no
 * <...> through planc_message_text(), the words in front of the first <...> through
 * planc_message_head() (the real compiler prints those bare in some places), and a form with
 * words put in through planc_message_put(). The test `messages.only_the_table_writes_texts`
 * reads the front end's sources and fails on a message call that passes a text in quotes. Texts
 * of our own (the forms in brackets, and fe_diag calls marked not from the compiler) are written
 * where they are made. `messages.every_id_has_one_entry` keeps the table complete.
 */
#include "planc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const planc_message table[] = {
    {PLANC_D_ILLEGAL_CHARACTER, "PLANC001", "ILLEGAL CHARACTER",
     "A character the language does not have, or a malformed number.",
     "this character, or this number, is not PLANC",
     "",
     ""},
    {PLANC_D_ILLEGAL_SYNTAX, "PLANC002", "ILLEGAL SYNTAX \"<text>\"",
     "The compiler cannot use this word here.",
     "'<text>' cannot stand here",
     "the statement cannot be read here",
     ""},
    {PLANC_D_EXPECTS, "PLANC003", "EXPECTS \"<x>\" ILLEGAL SYNTAX \"<text>\"",
     "A word was needed here (<x>) and another stands in its place.",
     "expected '<x>' here, found '<text>'",
     "expected '<x>' here",
     ""},
    {PLANC_D_NOT_DECLARED, "PLANC004", "NOT PREVIOUSLY DECLARED \"<name>\"",
     "The name is used before it is declared.",
     "'<name>' is not declared",
     "a name is used that is not declared",
     "declare it before it is used, for example 'INTEGER : <name>'"},
    {PLANC_D_ALREADY_DECLARED, "PLANC005", "IDENTIFIER ALREADY SPECIFIED/DECLARED \"<name>\"",
     "The name already means something in this place.",
     "'<name>' already means something here",
     "this name already means something here",
     "use another name, or remove one of the declarations"},
    {PLANC_D_MISPLACED, "PLANC006", "MISPLACED STATEMENT \"<text>\"",
     "This kind of statement may not stand at this place in the module or the routine.",
     "'<text>' may not stand at this place",
     "this statement may not stand at this place",
     ""},
    {PLANC_D_NO_STORE, "PLANC007", "EXPRESSION DOES NOT STORE A VALUE",
     "The statement computes a value and puts it nowhere.",
     "the value of this expression is not stored anywhere",
     "",
     "store it with 'expression =: name'"},
    {PLANC_D_MISSING_END, "PLANC008", "MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON",
     "A construct is still open where the routine ends.",
     "a construct is still open where the routine ends",
     "",
     "close it with ENDIF, ENDCASE, ENDFOR, ENDDO or ENDON"},
    {PLANC_D_MODULE_END, "PLANC009", "ILLEGAL MODULE TERMINATION",
     "The module or the included file ends in a wrong way.",
     "the module ends in a wrong way",
     "",
     "end the module with ENDMODULE"},
    {PLANC_D_ILLEGAL_DATA_TYPE, "PLANC010", "ILLEGAL DATA TYPE \"<text>\"",
     "A value or a name has a type that does not fit where it is used.",
     "'<text>' has a type that does not fit here",
     "a value has a type that does not fit here",
     ""},
    {PLANC_D_ILLEGAL_STORE_OPERAND, "PLANC011", "ILLEGAL OPERAND FOR STORE OPERATOR \"<name>\"",
     "The target of =: is not something a value can be stored into.",
     "a value cannot be stored into '<name>'",
     "the target of '=:' cannot be stored into; PLANC stores with 'value =: name'",
     ""},
    {PLANC_D_MON_NAMES_NOT_FOUND, "PLANC012", "THE MON-CALL-NAMES FILE WAS NOT FOUND",
     "A monitor call is written with its name and the file that gives the names their numbers is "
     "missing.",
     "the file that gives monitor call names their numbers was not found",
     "",
     "give the directory of (SYSTEM)MON-CALL-NAMES:DATA with -I"},
    {PLANC_D_INVALID_MON_NAME, "PLANC013", "INVALID MONITOR CALL NAME",
     "The monitor call name is not in the monitor call names file.",
     "this monitor call name is not in the monitor call names file",
     "",
     ""},
    {PLANC_D_ARRAY_BOUNDS_MISSING, "PLANC014", "ARRAY BOUNDS MISSING \"<name>\"",
     "An array is declared without bounds where bounds are needed.",
     "the array '<name>' has no bounds",
     "an array is declared without bounds",
     "give the bounds, for example 'INTEGER ARRAY : <name>(1:10)'"},
    {PLANC_D_MACRO_FORMAL, "PLANC015", "ILLEGAL FORMAL PARAMETER IN MACRO",
     "A formal parameter of a macro is not written in a form the compiler takes.",
     "a formal parameter of this macro is written in a form the compiler does not take",
     "",
     ""},
    {PLANC_D_MACRO_REFERENCE, "PLANC016", "ILLEGAL PARAMETER REFERENCE IN MACRO BODY",
     "The body of a macro refers to a parameter in a way the compiler does not take.",
     "the macro body refers to a parameter in a way the compiler does not take",
     "",
     ""},
    {PLANC_D_MACRO_NESTED_DEFINITION, "PLANC017", "ILLEGAL NESTED MACRO DEFINITION",
     "A macro is defined inside the text of another macro call.",
     "a macro is defined inside the text of another macro call",
     "",
     ""},
    {PLANC_D_INVALID_PARAMETER_LIST, "PLANC018", "INVALID PARAMETER LIST \"<name>\"",
     "The number or the kinds of the parameters do not fit the routine, the macro or the standard "
     "routine.",
     "the parameters do not fit '<name>'",
     "the parameters do not fit the routine",
     "check the number and the kinds of the parameters"},
    {PLANC_D_EXPORT_NOT_DECLARED, "PLANC019",
     "IDENTIFIER IN EXPORT, BUT NO DECLARATION \"<name>\"",
     "A name is exported from the module but the module never declares it.",
     "'<name>' is exported but this module never declares it",
     "a name is exported but this module never declares it",
     "declare it in the module, or take it out of the EXPORT"},
    {PLANC_D_MISPLACED_ENDMACRO, "PLANC020", "MISPLACED ENDMACRO COMMAND",
     "$ENDMACRO with no $MACRO open.",
     "$ENDMACRO with no $MACRO open",
     "",
     ""},
    {PLANC_D_TOO_MANY_NESTED, "PLANC021", "TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS",
     "Includes and macro calls are nested deeper than the compiler allows.",
     "includes and macro calls are nested too deep",
     "",
     ""},
    {PLANC_D_USING_NOT_RECORD, "PLANC022", "MUST BE A RECORD OR RECORD POINTER \"<type>\"",
     "USING needs a record or a pointer to a record.",
     "USING needs a record or a pointer to a record, not '<type>'",
     "USING needs a record or a pointer to a record",
     ""},
    {PLANC_D_USING_NESTING, "PLANC023", "ILLEGAL USING-ENDUSING NESTING",
     "USING and ENDUSING do not close each other in order.",
     "USING and ENDUSING do not close each other in order",
     "",
     ""},
    {PLANC_D_OUT_OF_RANGE, "PLANC024", "OUT OF RANGE",
     "The values of this type or selector do not fit the 0 to 255 range the compiler uses for sets "
     "and CASE.",
     "the values of this type or selector do not fit the range 0 to 255 that sets and CASE use",
     "",
     ""},
    {PLANC_D_SET_MEMBER_OVERLAP, "PLANC025", "SET MEMBER OVERLAP",
     "A set member is written twice, or lies outside 0 to 255.",
     "a set member is written twice, or lies outside 0 to 255",
     "",
     ""},
    {PLANC_D_INCASE_INVALID, "PLANC026", "INCASE CONTAINS INVALID VALUE",
     "An INCASE value is repeated, or is above what the selector can hold.",
     "an INCASE value is repeated, or is above what the selector can hold",
     "",
     ""},
    {PLANC_D_QUALIFIER_REQUIRED, "PLANC027",
     "QUALIFIER REQUIRED FOR THIS RECORD COMPONENT \"<name>\"",
     "A record component is named without the record in front of it.",
     "the record component '<name>' needs its record in front of it",
     "a record component is named without its record",
     "write it as record.<name>"},
    {PLANC_D_ILLEGAL_CONVERT, "PLANC028", "ILLEGAL DATA-ELEMENT TO BE CONVERTED",
     "FORCE or CONVERT is used between types it cannot take.",
     "FORCE or CONVERT cannot be used between these types",
     "",
     ""},
    {PLANC_D_INVALID_KEYWORD_USE, "PLANC029", "INVALID USE OF KEYWORD \"<word>\"",
     "A reserved word is used as a name.",
     "'<word>' is a reserved word and cannot be used as a name",
     "a reserved word is used as a name",
     "choose another name"},
    {PLANC_D_RETURN_REQUIRED, "PLANC030", "ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN",
     "A routine that gives a value has no RETURN.",
     "this routine gives a value but has no RETURN",
     "",
     "add a RETURN to the routine"},
    {PLANC_D_TYPE_NOT_SPECIFIED, "PLANC032", "DATA TYPE NOT PREVIOUSLY SPECIFIED \"<name>\"",
     "A type is named only as the target of a pointer and never declared.",
     "the type '<name>' is named as the target of a pointer but never declared",
     "a type is named as the target of a pointer but never declared",
     "declare the type"},
    {PLANC_D_INISTACK_MISSING, "PLANC033", "INISTACK INVOCATION MISSING",
     "The main program starts without INISTACK.",
     "the main program does not start with INISTACK",
     "",
     "make 'INISTACK stack' the first statement of the main program, with 'INTEGER ARRAY : stack(0:300)' declared in the module"},
    {PLANC_D_NEGATIVE_BOUND, "PLANC034", "NEGATIVE BOUND ILLEGAL \"<name>\"",
     "An array of bytes or bits has a negative lowest index (PLANC-100 only).",
     "the array '<name>' of bytes or bits has a negative lowest index",
     "an array of bytes or bits has a negative lowest index",
     ""},
    {PLANC_D_INISTACK_ARRAY, "PLANC035", "INVALID ARRAY FOR INISTACK INVOCATION \"<name>\"",
     "The array given to INISTACK is not a stack the compiler can use.",
     "'<name>' cannot be the stack of INISTACK",
     "this array cannot be the stack of INISTACK",
     "declare the stack array in the module, not in a routine"},
    {PLANC_D_INVALID_COMMAND, "PLANC036", "INVALID COMMAND",
     "A $ word that is no command of this compiler.",
     "this $ command does not exist",
     "",
     ""},
    {PLANC_D_AMBIGUOUS_COMMAND, "PLANC037", "AMBIGUOUS COMMAND",
     "A short command name that fits more than one command.",
     "this short command name fits more than one command",
     "",
     "write more of the command name"},
    {PLANC_D_IF_CONSTRUCTION, "PLANC038", "ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND",
     "$ELSE, $ELSIF, $ENDIF or $THEN with no $IF open.",
     "$ELSE, $ELSIF, $ENDIF or $THEN with no $IF open",
     "",
     ""},
    {PLANC_D_INITIAL_ILLEGAL, "PLANC039", "INITIAL VALUE ILLEGAL HERE \"<name>\"",
     "A start value is given where the language does not take one.",
     "'<name>' cannot have a start value here",
     "a start value is given where none is taken",
     "store the value with '=:' in the body of the routine instead"},
    {PLANC_D_NOT_IMPLEMENTED, "PLANC040", "NOT IMPLEMENTED",
     "The compiler does not do this (for example FOR over a set in reverse).",
     "the compiler does not do this",
     "",
     ""},
    {PLANC_D_RECORD_SPEC, "PLANC041", "- IN RECORD SPECIFICATION",
     "A mistake inside a record declaration.",
     "there is a mistake inside this record declaration",
     "",
     ""},
    {PLANC_D_ILLEGAL_NUMBER_BASE, "PLANC042", "Illegal number base",
     "A based number with a base outside 2 to 36 (PLANC-500).",
     "the base of this number is outside 2 to 36",
     "",
     ""},
    {PLANC_D_EXPONENT_TOO_LARGE, "PLANC043", "Exponent is too large",
     "A real number with an exponent above 76.",
     "the exponent of this real number is above 76",
     "",
     ""},
    {PLANC_D_LINE_TOO_LONG, "PLANC044", "LINE IS TOO LONG",
     "A source line is too long (256 characters on PLANC-500, 150 on PLANC-100).",
     "this source line is too long",
     "",
     "split the line: PLANC-500 takes lines shorter than 256 characters, PLANC-100 shorter than 150"},
    {PLANC_D_BUFFER_SPACE, "PLANC045", "INSUFFICIENT BUFFER SPACE FOR COMPILER",
     "A string of more than 140 characters.",
     "this string is longer than 140 characters",
     "",
     "split the string"},
    {PLANC_D_UNTERMINATED_STRING, "PLANC046", "(none: the real compiler says nothing)",
     "A string is not closed before the end of the file.",
     "a string is not closed before the end of the file",
     "",
     "close the string with '"},
    {PLANC_D_CONTROL_CHARACTER, "PLANC047", "(not given any more)",
     "A control character in the source.",
     "a control character stands in the source",
     "",
     ""},
    {PLANC_D_CHAR_LITERAL_AT_LINE_END, "PLANC048", "(not measured)",
     "A # at the very end of the file.",
     "a # stands at the very end of the file",
     "",
     ""},
    {PLANC_D_INCLUDE_NOT_FOUND, "PLANC049", "(a SINTRAN error on the real compiler)",
     "A file named in $INCLUDE cannot be found.",
     "the file named in $INCLUDE cannot be found",
     "",
     "give its directory with -I"},
    {PLANC_D_NOT_SUPPORTED_YET, "PLANC050", "(ours)",
     "This part of the language is not built in this compiler yet.",
     "this part of the language is not built in this compiler yet",
     "",
     ""},
    {PLANC_D_ORDER_SHADOW, "PLANC051", "(ours)",
     "The statement order check and the parser disagree (planc --order-shadow).",
     "the statement order check and the parser disagree",
     "",
     ""},
    {PLANC_D_UNABLE_TO_EVALUATE, "PLANC052", "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME",
     "A compiler command needs a constant and the name given is none.",
     "this compiler command needs a constant, and the name given is none",
     "",
     ""},
    {PLANC_D_MORE_SUBSCRIPTS, "PLANC053", "MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION",
     "An array is indexed with more indexes than it has dimensions.",
     "the array is indexed with more indexes than it has dimensions",
     "",
     ""},
    {PLANC_D_DOT_NOT_RECORD, "PLANC054",
     "IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD \"<name>\"",
     "A name with a dot behind it is not a record.",
     "'<name>' has a dot behind it but is not a record",
     "a name with a dot behind it is not a record",
     ""},
    {PLANC_D_REQUIRE_ELSE, "PLANC055", "REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS",
     "A CASE has no ELSE and not every value has its INCASE.",
     "this CASE has no ELSE, and not every value has its INCASE",
     "",
     "add an ELSE part"},
    {PLANC_D_INVALID_CONDITION, "PLANC056", "INVALID CONDITIONAL EXPRESSION \"<name>\"",
     "The test of an IF or a loop is not a BOOLEAN.",
     "the test '<name>' is not a BOOLEAN",
     "the test of this IF or loop is not a BOOLEAN",
     "write a comparison or another BOOLEAN value"},
    {PLANC_D_ACTUAL_NOT_WRITE, "PLANC057",
     "INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE",
     "A value that cannot be written to is given for a parameter that is written.",
     "the routine writes this parameter, and the value given cannot be written to",
     "",
     "pass a variable, not a constant or an expression"},
    {PLANC_D_ILL_REFERENCE, "PLANC058", "ILL. REFERENCE(S)",
     "A line of inline assembly names something the assembler does not know.",
     "this line of inline assembly names something the assembler does not know",
     "",
     ""},
    {PLANC_D_ILL_CHARACTER, "PLANC059", "ILL. CHARACTER",
     "A line of inline assembly has a character or a digit the assembler does not take.",
     "this line of inline assembly has a character or a digit the assembler does not take",
     "",
     ""},
    {PLANC_D_ILL_INSTRUCTION, "PLANC060", "ILL. INSTRUCTION/EXPRESSION",
     "A line of inline assembly has an operand that does not fit the instruction.",
     "an operand of this line of inline assembly does not fit the instruction",
     "",
     ""},
    {PLANC_D_ILLEGAL_REFERENCE, "PLANC061", "ILLEGAL REFERENCE(S)",
     "A line of inline assembly (ND-500) names something that is not declared.",
     "this line of inline assembly names something that is not declared",
     "",
     ""},
    {PLANC_D_OPERATION_WRONG_TYPE, "PLANC062", "OPERATION   UPON WRONG DATA TYPE",
     "A line of inline assembly (ND-500) adds a number to a data-element or takes one away.",
     "this line of inline assembly adds a number to a data-element or takes one away",
     "",
     ""},
    {PLANC_D_ILLEGAL_GO_DESTINATION, "PLANC063", "ILLEGAL GO DESTINATION",
     "A GO in a line of inline assembly (ND-500) names a number, not a label.",
     "a GO in inline assembly names a number, not a label",
     "",
     ""},
    {PLANC_D_OPERATION_NOT_RECOGNIZED, "PLANC064", "OPERATION   NOT RECOGNIZED",
     "A line of inline assembly (ND-500) has a word that is no instruction, or a word that the "
     "register or type in front of it does not take.",
     "this line of inline assembly has a word that is no instruction here",
     "",
     ""},
    {PLANC_D_ILLEGAL_EXPRESSION, "PLANC065", "ILLEGAL EXPRESSION",
     "The expression of an operand of a line of inline assembly (ND-500) lacks an operand.",
     "an operand expression of this line of inline assembly lacks an operand",
     "",
     ""},
    {PLANC_D_BAD_OPERAND, "PLANC066", "BAD OPERAND",
     "Something follows a complete operand in a line of inline assembly (ND-500).",
     "something follows a complete operand in this line of inline assembly",
     "",
     ""},
    {PLANC_D_BAD_NUMBER, "PLANC067", "BAD NUMBER",
     "A number of a line of inline assembly (ND-500) has a digit its base does not have.",
     "a number in this line of inline assembly has a digit its base does not have",
     "",
     ""},
    {PLANC_D_DIVIDE_BY_ZERO, "PLANC068", "ATTEMPT TO DIVIDE BY ZERO",
     "A number expression of a line of inline assembly (ND-500) divides by zero.",
     "a number expression in this line of inline assembly divides by zero",
     "",
     ""},
    {PLANC_D_TOO_MANY_OPERANDS, "PLANC069", "TOO MANY OPERANDS",
     "An instruction of a line of inline assembly (ND-500) has more operands than it takes.",
     "this instruction has more operands than it takes",
     "",
     ""},
    {PLANC_D_MISSING_OPERANDS, "PLANC070", "MISSING OPERAND(S)",
     "An instruction of a line of inline assembly (ND-500) has fewer operands than it needs.",
     "this instruction has fewer operands than it needs",
     "",
     ""},
    {PLANC_D_FOR_MAX_ONE, "PLANC071", "FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION",
     "The FOR loop runs at most once: a range whose first bound is not below the last, or a "
     "single value (PLANC-100).",
     "this FOR loop runs at most once",
     "",
     ""},
    {PLANC_D_NOT_PERMITTED_IN_MODULE, "PLANC072", "COMMAND NOT PERMITTED WITHIN MODULES",
     "A compiler command that may stand only between modules ($REAL-PRECISION) is given inside "
     "a module (PLANC-500).",
     "this compiler command may only stand between modules",
     "",
     "move it in front of MODULE"},
    {PLANC_D_WRONG_REGISTER_TYPE, "PLANC073", "WRONG REGISTER TYPE",
     "A line of inline assembly (ND-500) gives a register of another kind than the instruction's "
     "register: F1 * D2, W1 := F2.",
     "this register is of another kind than the instruction's register",
     "",
     ""},
    {PLANC_D_SYNTAX_GENERAL_OPERAND, "PLANC074", "SYNTAX ERROR IN GENERAL OPERAND",
     "An operand of a line of inline assembly (ND-500) is an element of an array or of a "
     "BYTES: a(2), a(i), txt(1).",
     "an operand of inline assembly cannot be an element of an array or of a BYTES",
     "",
     ""},
    {PLANC_D_INCOMPATIBLE_TYPES, "PLANC075", "INCOMPATIBLE DATA TYPES \"<text>\"",
     "A value of one type stands where a value of another type is wanted; here: a type word "
     "with POINTER at the start of a statement, followed by a word that is not a value.",
     "a value of another type is wanted here: '<text>'",
     "a value of another type is wanted here",
     ""},
    {PLANC_D_WHILE_NOT_IN_LOOP, "PLANC076", "WHILE NOT INSIDE LOOP",
     "A WHILE stands where no DO or FOR loop is open (PLANC-500).",
     "WHILE stands where no DO or FOR loop is open",
     "",
     ""},
    {PLANC_D_INIT_OVERFLOW, "PLANC077", "INITIALIZATION VALUES OVERFLOW DECLARED SIZE \"<name>\"",
     "The start value has more values (or characters) than the declared bounds have room "
     "for (PLANC-500).",
     "the start value of '<name>' has more values than its bounds have room for",
     "the start value has more values than the bounds have room for",
     ""},
    {PLANC_D_INVALID_PARAM_TYPE, "PLANC078",
     "INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ \"<text>\"",
     "A routine type stands as the in-value, the out-value or a parameter of a routine type; "
     "a pointer to a routine may stand there (PLANC-500).",
     "a routine type cannot stand here as an in-value, an out-value or a parameter: '<text>'",
     "a routine type cannot stand here as an in-value, an out-value or a parameter",
     "use a pointer to the routine type"},
    {PLANC_D_DOT_NOT_COMPONENT, "PLANC079",
     "IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT \"<name>\"",
     "The name behind the dot is a constant, not a component of the record (PLANC-100).",
     "'<name>' behind the dot is not a component of the record",
     "the name behind the dot is not a component of the record",
     ""},
    {PLANC_D_INCONSISTENT_DIMENSIONS, "PLANC080", "INCONSISTENT DIMENSIONS \"<name>\"",
     "The start value of an array of arrays has a value where a list in brackets is due, "
     "above the last level of the array, or the dimension of MININDEX or MAXINDEX is below 1 "
     "or above the number of dimensions of the array.",
     "the dimensions of '<name>' do not fit",
     "the dimensions do not fit",
     ""},
    {PLANC_D_NO_LOCAL_SPACE, "PLANC081", "NO MORE SPACE FOR LOCAL DATA-ELEMENTS",
     "A value needs a work place and there is no room for local data here: at the outer "
     "level of a module, before any routine, a comparison has none (PLANC-500).",
     "there is no room for local data here",
     "",
     ""},
    {PLANC_D_EXITFOR_PRESENT, "PLANC082", "EXITFOR ALREADY PRESENT WITHIN THE LOOP",
     "A FOR has a second EXITFOR group; only one is allowed.",
     "this FOR already has an EXITFOR part; only one is allowed",
     "",
     ""},
    {PLANC_D_EXITWHILE_PRESENT, "PLANC083", "EXITWHILE ALREADY PRESENT WITHIN THE LOOP",
     "A FOR has a second EXITWHILE group; only one is allowed.",
     "this FOR already has an EXITWHILE part; only one is allowed",
     "",
     ""},
    {PLANC_D_MULTIDIM_ARRAY, "PLANC084", "MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE \"<name>\"",
     "The right side of IN is an array of arrays; IN takes an array of one dimension.",
     "IN takes an array of one dimension; '<name>' has more",
     "IN takes an array of one dimension",
     ""},
    {PLANC_D_UNABLE_TO_EVALUATE_NAMED, "PLANC085",
     "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME \"<name>\"",
     "The dimension written in MININDEX or MAXINDEX is not a constant.",
     "the dimension given to MININDEX or MAXINDEX is not a constant: '<name>'",
     "the dimension given to MININDEX or MAXINDEX is not a constant",
     ""},
    {PLANC_D_EXPORT_ILLEGAL, "PLANC086", "ILLEGAL TO EXPORT THIS IDENTIFIER \"<name>\"",
     "An EXPORT names a type, a constant or an imported name; only data-elements and routines "
     "declared in the module can be exported.",
     "'<name>' cannot be exported",
     "this name cannot be exported",
     "only data-elements and routines declared in this module can be exported"},
    {PLANC_D_IMPORT_ILLEGAL, "PLANC087", "ILLEGAL TO IMPORT THIS IDENTIFIER \"<name>\"",
     "An inner module imports a name that no module around it declares.",
     "'<name>' is imported, but no module around it declares it",
     "a name is imported, but no module around it declares it",
     ""},
    {PLANC_D_EXPORT_IMPORTED_OUTER, "PLANC088",
     "EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE \"<name>\"",
     "An inner module exports a name that a module around it imports.",
     "'<name>' is exported here, but a module around it imports it",
     "a name is exported here, but a module around it imports it",
     ""},
    {PLANC_D_INDEX_OUT_OF_RANGE, "PLANC089", "ARRAY INDEX OUT OF RANGE",
     "With $OPTION ARRAY-INDEX-CHECK ON, a constant index lies outside the bounds of its "
     "array.",
     "a constant index lies outside the bounds of its array",
     "",
     ""},
    {PLANC_D_IMPORT_CONFLICT, "PLANC090",
     "CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT \"<name>\"",
     "An inner module imports a name that the module around it has with another type, or as "
     "something that is no data-element.",
     "'<name>' has another type, or is no data-element, in the module around it",
     "an imported name has another type in the module around it",
     ""},
    {PLANC_D_COMMAND_IN_DEBUG_MODE, "PLANC091", "ILLEGAL COMMAND IN DEBUG-MODE",
     "$MODULE-LIBRARY-MODE after $DEBUG-MODE ON: PLANC-500 G does not carry the command "
     "out.",
     "$MODULE-LIBRARY-MODE after $DEBUG-MODE ON is not carried out",
     "",
     ""},
    {PLANC_D_ILLEGAL_INLINE_INVOCATION, "PLANC092", "ILLEGAL INLINE INVOCATION",
     "An INLINE routine is invoked inside the body of an INLINE routine; the body of an "
     "INLINE routine may not invoke one.",
     "an INLINE routine cannot be invoked inside the body of an INLINE routine",
     "",
     ""},
    {PLANC_D_PACKED_RANGE_SHORT, "PLANC093", "(ours)",
     "A range with a negative bound in a RECORD PACKED gets the bits the real PLANC-500 "
     "compiler gives it, and those bits cannot hold every value of the range: such a value "
     "reads back as another one.",
     "this range does not fit the bits the real compiler gives it",
     "",
     "use a range the bits can hold, for example (-2:1) in place of (-1:1)"},
};

const planc_message *planc_messages(size_t *count)
{
    if (count)
    {
        *count = sizeof table / sizeof table[0];
    }
    return table;
}

const planc_message *planc_message_of(planc_diag_id id)
{
    size_t i;
    for (i = 0; i < sizeof table / sizeof table[0]; i++)
    {
        if (table[i].id == id)
        {
            return &table[i];
        }
    }
    return NULL;
}

void planc_message_head(planc_diag_id id, char *buf, size_t n)
{
    const planc_message *e = planc_message_of(id);
    const char *cut;
    size_t len;
    if (n == 0)
    {
        return;
    }
    buf[0] = 0;
    if (!e || e->real[0] == '(')
    {
        return;
    }
    cut = strstr(e->real, "\"<");
    len = cut ? (size_t)(cut - e->real) : strlen(e->real);
    while (len && e->real[len - 1] == ' ')
    {
        len--;
    }
    if (len >= n)
    {
        len = n - 1;
    }
    memcpy(buf, e->real, len);
    buf[len] = 0;
}

/* Appends at most `max` bytes of `s` (all of it when max is 0) to buf, which holds *len bytes
 * and has room for n - 1; what does not fit is dropped, as snprintf drops it. */
static void put_part(char *buf, size_t n, size_t *len, const char *s, size_t max)
{
    size_t k = strlen(s);
    if (max && k > max)
    {
        k = max;
    }
    if (k > n - 1 - *len)
    {
        k = n - 1 - *len;
    }
    memcpy(buf + *len, s, k);
    *len += k;
    buf[*len] = 0;
}

void planc_message_put(planc_diag_id id, char *buf, size_t n, size_t cut, const char *w1,
                       const char *w2)
{
    const planc_message *e = planc_message_of(id);
    const char *words[2];
    const char *s;
    const char *end;
    size_t used = 0;
    size_t len = 0;
    char one[2];
    if (n == 0)
    {
        return;
    }
    buf[0] = 0;
    if (!e || e->real[0] == '(')
    {
        return;
    }
    words[0] = w1;
    words[1] = w2;
    for (s = e->real; *s; s++)
    {
        end = *s == '<' ? strchr(s, '>') : NULL;
        if (end && used < 2 && words[used])
        {
            put_part(buf, n, &len, words[used], cut);
            used++;
            s = end;
            continue;
        }
        one[0] = *s;
        one[1] = 0;
        put_part(buf, n, &len, one, 0);
    }
}

const char *planc_message_text(planc_diag_id id)
{
    const planc_message *e = planc_message_of(id);
    return e ? e->real : "";
}

const char *planc_message_head_str(planc_diag_id id)
{
    static char ring[8][160];
    static unsigned next;
    char *b = ring[next++ & 7u];
    planc_message_head(id, b, sizeof ring[0]);
    return b;
}

/* Texts PLANC-100 F prints differently from PLANC-500 G (probes FLEX*, tests/oracle100-fe). */
static const struct
{
    planc_diag_id id;
    const char *real;
} f_forms[] = {
    {PLANC_D_EXPONENT_TOO_LARGE, "EXPONENT IS TOO LARGE"},
};

const char *planc_message_text_for(planc_diag_id id, int machine)
{
    size_t i;
    if (machine == 100)
    {
        for (i = 0; i < sizeof f_forms / sizeof f_forms[0]; i++)
        {
            if (f_forms[i].id == id)
            {
                return f_forms[i].real;
            }
        }
    }
    return planc_message_text(id);
}

/* ---- modern messages ----------------------------------------------------------------- */

int planc_message_style_of(const char *s, planc_message_style *out)
{
    if (s != NULL && strcmp(s, "modern") == 0)
    {
        *out = PLANC_MESSAGES_MODERN;
        return 1;
    }
    if (s != NULL && strcmp(s, "nd") == 0)
    {
        *out = PLANC_MESSAGES_ND;
        return 1;
    }
    return 0;
}

void planc_message_code(planc_diag_id id, int from_compiler, char *buf, size_t n)
{
    /* the same rule as the lint id (src/planc/lint/lint.c, add_compiler_findings) */
    snprintf(buf, n, from_compiler ? "C%03d" : "F%04d", (int)id % 10000);
}

const planc_message *planc_message_by_code(const char *code)
{
    size_t i;
    long v;
    char *end = NULL;
    if (code == NULL)
    {
        return NULL;
    }
    for (i = 0; i < sizeof table / sizeof table[0]; i++)
    {
        if (strcmp(table[i].code, code) == 0)
        {
            return &table[i];
        }
    }
    if ((code[0] != 'C' && code[0] != 'F' && code[0] != 'c' && code[0] != 'f') ||
        code[1] < '0' || code[1] > '9')
    {
        return NULL;
    }
    v = strtol(code + 1, &end, 10);
    if (end == NULL || *end != 0 || v <= 0)
    {
        return NULL;
    }
    return planc_message_of((planc_diag_id)v);
}

/* Reads the words a real text put into the form `form`: up to two, each into its own
 * buffer of `cap` bytes. Returns the number of <...> of the form, or -1 when the text does
 * not fit the form. A word between two literal parts ends at the first place the next
 * literal part stands; the last word ends where the text's last literal part begins. */
static int words_of(const char *form, const char *text, char w[2][160], size_t cap)
{
    const char *f = form;
    const char *t = text;
    int nw = 0;
    w[0][0] = 0;
    w[1][0] = 0;
    while (*f)
    {
        if (*f == '<' && strchr(f, '>') != NULL)
        {
            const char *lit = strchr(f, '>') + 1;
            const char *lit_end = strchr(lit, '<');
            size_t llen = lit_end ? (size_t)(lit_end - lit) : strlen(lit);
            const char *at;
            size_t k;
            if (nw == 2)
            {
                return -1;
            }
            if (lit_end == NULL)
            {
                /* the last word: the rest of the text in front of the closing literal part */
                size_t tl = strlen(t);
                if (tl < llen || strncmp(t + tl - llen, lit, llen) != 0)
                {
                    return -1;
                }
                at = t + tl - llen;
            }
            else
            {
                char part[64];
                if (llen == 0 || llen >= sizeof part)
                {
                    return -1;
                }
                memcpy(part, lit, llen);
                part[llen] = 0;
                at = strstr(t, part);
                if (at == NULL)
                {
                    return -1;
                }
            }
            k = (size_t)(at - t);
            if (k >= cap)
            {
                k = cap - 1;
            }
            memcpy(w[nw], t, k);
            w[nw][k] = 0;
            nw++;
            t = at + llen;
            f = lit + llen;
            continue;
        }
        if (*t != *f)
        {
            return -1;
        }
        t++;
        f++;
    }
    return *t == 0 ? nw : -1;
}

/* Puts words into a modern form (the <...> in order). */
static void fill(const char *form, char w[2][160], char *buf, size_t n)
{
    const char *s;
    size_t len = 0;
    int used = 0;
    char one[2];
    buf[0] = 0;
    for (s = form; *s; s++)
    {
        const char *end = *s == '<' ? strchr(s, '>') : NULL;
        if (end != NULL && used < 2)
        {
            put_part(buf, n, &len, w[used++], 0);
            s = end;
            continue;
        }
        one[0] = *s;
        one[1] = 0;
        put_part(buf, n, &len, one, 0);
    }
}

/* The word of a syntax message that names what stands in the wrong place: the only word of
 * ILLEGAL SYNTAX, the second of EXPECTS. NULL for other messages or a text not of the form. */
static const char *found_word(planc_diag_id id, const char *text, char w[2][160])
{
    const planc_message *e = planc_message_of(id);
    int nw;
    if (e == NULL || (id != PLANC_D_ILLEGAL_SYNTAX && id != PLANC_D_EXPECTS))
    {
        return NULL;
    }
    nw = words_of(e->real, text, w, sizeof w[0]);
    if (nw < 1)
    {
        return NULL;
    }
    return id == PLANC_D_EXPECTS ? (nw == 2 ? w[1] : NULL) : w[0];
}

/* Words of a syntax message that are a known mistake with a text of their own. The
 * operators: PLANC stores with "=:", tests "not equal" with "><" and has "<=" (the planc
 * skill's language reference, ND-60.117.5; tests/tutorial ch03/T0312, ch05/T0503). */
static const struct
{
    const char *word;
    const char *modern;
    const char *help;
} known_words[] = {
    {":=", "PLANC assigns with 'value =: name', not with ':='", "write the value first: 'value =: name'"},
    {"<>", "'<>' is not a PLANC operator", "PLANC writes 'not equal' as '><'"},
    {"=<", "'=<' is not a PLANC operator", "write 'less than or equal' as '<='"},
    {"END OF STATEMENT", "the statement ends before it is complete", ""},
};

static int known_word(const char *w)
{
    size_t i;
    for (i = 0; w != NULL && i < sizeof known_words / sizeof known_words[0]; i++)
    {
        if (strcmp(known_words[i].word, w) == 0)
        {
            return (int)i;
        }
    }
    return -1;
}

void planc_message_modern(planc_diag_id id, const char *text, char *buf, size_t n)
{
    const planc_message *e = planc_message_of(id);
    char w[2][160];
    int nw;
    int k;
    if (n == 0)
    {
        return;
    }
    snprintf(buf, n, "%s", text ? text : "");
    if (e == NULL || text == NULL || e->real[0] == '(')
    {
        return; /* a text of ours: it is plain already */
    }
    k = known_word(found_word(id, text, w));
    if (k >= 0 && id == PLANC_D_EXPECTS && strcmp(known_words[k].word, "END OF STATEMENT") == 0)
    {
        snprintf(buf, n, "expected '%s' here, but the statement ends", w[0]);
        return;
    }
    if (k >= 0)
    {
        snprintf(buf, n, "%s", known_words[k].modern);
        return;
    }
    if (strchr(e->real, '<') == NULL)
    {
        snprintf(buf, n, "%s", e->modern);
        return;
    }
    nw = words_of(e->real, text, w, sizeof w[0]);
    if (nw < 0)
    {
        return; /* the text is not of the form: given as it is */
    }
    if ((nw >= 1 && w[0][0] == 0) || (nw == 2 && w[1][0] == 0))
    {
        fill(e->bare[0] ? e->bare : e->modern, w, buf, n);
        return;
    }
    fill(e->modern, w, buf, n);
}

static int name_char(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '(' || c == ')' || c == '.' || c == ',' || c == ' ';
}

/* The help for ":=" made from the source line "name := value": "write 'value =: name'".
 * Only for a line that is exactly that (one ":=", nothing but a name, an index or a field
 * in front of it); 0 when the line is of another shape. */
static int assign_help(const char *line, size_t len, char *buf, size_t n)
{
    size_t i;
    size_t a = 0;
    size_t b;
    size_t at = len;
    size_t c;
    size_t d = len;
    for (i = 0; i + 1 < len; i++)
    {
        if (line[i] == ':' && line[i + 1] == '=')
        {
            if (at != len)
            {
                return 0;
            }
            at = i;
        }
    }
    if (at == len || memchr(line, ';', len) != NULL)
    {
        return 0;
    }
    while (a < at && (line[a] == ' ' || line[a] == '\t'))
    {
        a++;
    }
    b = at;
    while (b > a && line[b - 1] == ' ')
    {
        b--;
    }
    if (b == a)
    {
        return 0;
    }
    for (i = a; i < b; i++)
    {
        if (!name_char(line[i]))
        {
            return 0;
        }
    }
    c = at + 2;
    while (c < len && line[c] == ' ')
    {
        c++;
    }
    while (d > c && (line[d - 1] == ' ' || line[d - 1] == '\r' || line[d - 1] == '\n' ||
                     line[d - 1] == '\t'))
    {
        d--;
    }
    if (d == c)
    {
        return 0;
    }
    snprintf(buf, n, "write '%.*s =: %.*s'", (int)(d - c), line + c, (int)(b - a), line + a);
    return 1;
}

void planc_message_help(planc_diag_id id, const char *text, const char *line, size_t line_len,
                        char *buf, size_t n)
{
    const planc_message *e = planc_message_of(id);
    char w[2][160];
    int nw;
    int k;
    if (n == 0)
    {
        return;
    }
    buf[0] = 0;
    if (e == NULL || text == NULL)
    {
        return;
    }
    k = known_word(found_word(id, text, w));
    if (k >= 0)
    {
        if (strcmp(known_words[k].word, ":=") == 0 && line != NULL &&
            assign_help(line, line_len, buf, n))
        {
            return;
        }
        snprintf(buf, n, "%s", known_words[k].help);
        return;
    }
    if (strchr(e->help, '<') == NULL)
    {
        snprintf(buf, n, "%s", e->help);
        return;
    }
    nw = words_of(e->real, text, w, sizeof w[0]);
    if (nw < 1 || w[0][0] == 0 || (nw == 2 && w[1][0] == 0))
    {
        return; /* the help needs the word, and there is none */
    }
    fill(e->help, w, buf, n);
}

/* The word a syntax message names is an operator PLANC does not have (":=", "<>", "=<";
 * known_words): such a message is kept beside the first error of its statement, because the
 * operator is a mistake of its own, and the first error may come from it (ch05/T0503: in
 * "IF n <> 5" the test is read as "n" alone, which is no BOOLEAN). */
static int is_assign_message(const planc_msg_ref *m)
{
    char w[2][160];
    const char *f = found_word(m->id, m->text ? m->text : "", w);
    return f != NULL &&
           (strcmp(f, ":=") == 0 || strcmp(f, "<>") == 0 || strcmp(f, "=<") == 0);
}

static int same_place(const planc_msg_ref *a, const planc_msg_ref *b)
{
    const char *fa = a->file ? a->file : "";
    const char *fb = b->file ? b->file : "";
    return a->line == b->line && a->part == b->part && strcmp(fa, fb) == 0;
}

uint32_t planc_line_part(const char *line, size_t len, uint32_t column)
{
    size_t i;
    uint32_t part = 0;
    int in_string = 0;
    if (line == NULL)
    {
        return 0;
    }
    for (i = 0; i < len && i + 1 < (size_t)column; i++)
    {
        if (line[i] == '\'')
        {
            in_string = !in_string;
        }
        else if (line[i] == ';' && !in_string)
        {
            part++;
        }
    }
    return part;
}

static int same_file(const planc_msg_ref *a, const planc_msg_ref *b)
{
    const char *fa = a->file ? a->file : "";
    const char *fb = b->file ? b->file : "";
    return strcmp(fa, fb) == 0;
}

/* Rule 1 for message i: in a statement (a line, or a part of a line between ";") with an error only the first error is shown, and a ":="
 * message after it; the other messages of the line come from the same misread statement.
 * INISTACK INVOCATION MISSING takes no part in it: it is about the main program, not the
 * statement it stands on, and is given before the statement is read (parse.c, the INISTACK
 * check); rule 2 takes it. Returns 1 when message i is dropped. */
static int rule_same_line(const planc_msg_ref *v, size_t n, size_t i)
{
    const planc_msg_ref *m = &v[i];
    size_t first = n;
    size_t j;
    if (m->id == PLANC_D_INISTACK_MISSING)
    {
        return 0;
    }
    for (j = 0; j < n; j++)
    {
        if (v[j].front_end && v[j].severity == PLANC_SEV_ERROR &&
            v[j].id != PLANC_D_INISTACK_MISSING && same_place(&v[j], m) &&
            (first == n || v[j].seq < v[first].seq))
        {
            first = j;
        }
    }
    if (first == n || first == i)
    {
        return 0; /* no error on the line, or this is the first */
    }
    if (v[first].seq > m->seq || m->severity != PLANC_SEV_ERROR || !is_assign_message(m))
    {
        return 1;
    }
    for (j = 0; j < n; j++)
    {
        if (j != i && v[j].front_end && same_place(&v[j], m) && v[j].seq >= v[first].seq &&
            v[j].seq < m->seq && is_assign_message(&v[j]))
        {
            return 1; /* a message about the operator is shown already */
        }
    }
    return 0;
}

void planc_messages_knock_on(const planc_msg_ref *v, size_t n, unsigned char *drop)
{
    size_t i;
    size_t j;
    for (i = 0; i < n; i++)
    {
        const planc_msg_ref *m = &v[i];
        drop[i] = 0;
        if (!m->front_end)
        {
            continue;
        }
        if (rule_same_line(v, n, i))
        {
            drop[i] = 1;
            continue;
        }
        /* Rule 2: INISTACK INVOCATION MISSING is given on every statement of the main program
         * before the INISTACK and again on its ENDROUTINE (parse.c, the note above the INISTACK
         * check; probes INI01-INI09): the first one is shown. */
        if (m->id == PLANC_D_INISTACK_MISSING)
        {
            for (j = 0; j < n; j++)
            {
                if (v[j].seq < m->seq && v[j].id == PLANC_D_INISTACK_MISSING && v[j].front_end &&
                    same_file(&v[j], m))
                {
                    drop[i] = 1;
                    break;
                }
            }
            continue;
        }
        /* Rule 3: MISPLACED STATEMENT "ENDMODULE" comes after the main program ended without
         * INISTACK or after the module's name was taken (module_broken in parse.c); it says
         * nothing new. */
        if (m->id == PLANC_D_MISPLACED && m->text != NULL &&
            strcmp(m->text, "MISPLACED STATEMENT \"ENDMODULE\"") == 0)
        {
            for (j = 0; j < n; j++)
            {
                if (v[j].seq < m->seq && v[j].front_end && same_file(&v[j], m) &&
                    v[j].severity == PLANC_SEV_ERROR &&
                    (v[j].id == PLANC_D_INISTACK_MISSING || v[j].id == PLANC_D_ALREADY_DECLARED))
                {
                    drop[i] = 1;
                    break;
                }
            }
        }
    }
}
