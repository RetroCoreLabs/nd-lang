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
#include <string.h>

static const planc_message table[] = {
    {PLANC_D_ILLEGAL_CHARACTER, "PLANC001", "ILLEGAL CHARACTER",
     "A character the language does not have, or a malformed number."},
    {PLANC_D_ILLEGAL_SYNTAX, "PLANC002", "ILLEGAL SYNTAX \"<text>\"",
     "The compiler cannot use this word here."},
    {PLANC_D_EXPECTS, "PLANC003", "EXPECTS \"<x>\" ILLEGAL SYNTAX \"<text>\"",
     "A word was needed here (<x>) and another stands in its place."},
    {PLANC_D_NOT_DECLARED, "PLANC004", "NOT PREVIOUSLY DECLARED \"<name>\"",
     "The name is used before it is declared."},
    {PLANC_D_ALREADY_DECLARED, "PLANC005", "IDENTIFIER ALREADY SPECIFIED/DECLARED \"<name>\"",
     "The name already means something in this place."},
    {PLANC_D_MISPLACED, "PLANC006", "MISPLACED STATEMENT \"<text>\"",
     "This kind of statement may not stand at this place in the module or the routine."},
    {PLANC_D_NO_STORE, "PLANC007", "EXPRESSION DOES NOT STORE A VALUE",
     "The statement computes a value and puts it nowhere."},
    {PLANC_D_MISSING_END, "PLANC008", "MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON",
     "A construct is still open where the routine ends."},
    {PLANC_D_MODULE_END, "PLANC009", "ILLEGAL MODULE TERMINATION",
     "The module or the included file ends in a wrong way."},
    {PLANC_D_ILLEGAL_DATA_TYPE, "PLANC010", "ILLEGAL DATA TYPE \"<text>\"",
     "A value or a name has a type that does not fit where it is used."},
    {PLANC_D_ILLEGAL_STORE_OPERAND, "PLANC011", "ILLEGAL OPERAND FOR STORE OPERATOR \"<name>\"",
     "The target of =: is not something a value can be stored into."},
    {PLANC_D_MON_NAMES_NOT_FOUND, "PLANC012", "THE MON-CALL-NAMES FILE WAS NOT FOUND",
     "A monitor call is written with its name and the file that gives the names their numbers is "
     "missing."},
    {PLANC_D_INVALID_MON_NAME, "PLANC013", "INVALID MONITOR CALL NAME",
     "The monitor call name is not in the monitor call names file."},
    {PLANC_D_ARRAY_BOUNDS_MISSING, "PLANC014", "ARRAY BOUNDS MISSING \"<name>\"",
     "An array is declared without bounds where bounds are needed."},
    {PLANC_D_MACRO_FORMAL, "PLANC015", "ILLEGAL FORMAL PARAMETER IN MACRO",
     "A formal parameter of a macro is not written in a form the compiler takes."},
    {PLANC_D_MACRO_REFERENCE, "PLANC016", "ILLEGAL PARAMETER REFERENCE IN MACRO BODY",
     "The body of a macro refers to a parameter in a way the compiler does not take."},
    {PLANC_D_MACRO_NESTED_DEFINITION, "PLANC017", "ILLEGAL NESTED MACRO DEFINITION",
     "A macro is defined inside the text of another macro call."},
    {PLANC_D_INVALID_PARAMETER_LIST, "PLANC018", "INVALID PARAMETER LIST \"<name>\"",
     "The number or the kinds of the parameters do not fit the routine, the macro or the standard "
     "routine."},
    {PLANC_D_EXPORT_NOT_DECLARED, "PLANC019",
     "IDENTIFIER IN EXPORT, BUT NO DECLARATION \"<name>\"",
     "A name is exported from the module but the module never declares it."},
    {PLANC_D_MISPLACED_ENDMACRO, "PLANC020", "MISPLACED ENDMACRO COMMAND",
     "$ENDMACRO with no $MACRO open."},
    {PLANC_D_TOO_MANY_NESTED, "PLANC021", "TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS",
     "Includes and macro calls are nested deeper than the compiler allows."},
    {PLANC_D_USING_NOT_RECORD, "PLANC022", "MUST BE A RECORD OR RECORD POINTER \"<type>\"",
     "USING needs a record or a pointer to a record."},
    {PLANC_D_USING_NESTING, "PLANC023", "ILLEGAL USING-ENDUSING NESTING",
     "USING and ENDUSING do not close each other in order."},
    {PLANC_D_OUT_OF_RANGE, "PLANC024", "OUT OF RANGE",
     "The values of this type or selector do not fit the 0 to 255 range the compiler uses for sets "
     "and CASE."},
    {PLANC_D_SET_MEMBER_OVERLAP, "PLANC025", "SET MEMBER OVERLAP",
     "A set member is written twice, or lies outside 0 to 255."},
    {PLANC_D_INCASE_INVALID, "PLANC026", "INCASE CONTAINS INVALID VALUE",
     "An INCASE value is repeated, or is above what the selector can hold."},
    {PLANC_D_QUALIFIER_REQUIRED, "PLANC027",
     "QUALIFIER REQUIRED FOR THIS RECORD COMPONENT \"<name>\"",
     "A record component is named without the record in front of it."},
    {PLANC_D_ILLEGAL_CONVERT, "PLANC028", "ILLEGAL DATA-ELEMENT TO BE CONVERTED",
     "FORCE or CONVERT is used between types it cannot take."},
    {PLANC_D_INVALID_KEYWORD_USE, "PLANC029", "INVALID USE OF KEYWORD \"<word>\"",
     "A reserved word is used as a name."},
    {PLANC_D_RETURN_REQUIRED, "PLANC030", "ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN",
     "A routine that gives a value has no RETURN."},
    {PLANC_D_TYPE_NOT_SPECIFIED, "PLANC032", "DATA TYPE NOT PREVIOUSLY SPECIFIED \"<name>\"",
     "A type is named only as the target of a pointer and never declared."},
    {PLANC_D_INISTACK_MISSING, "PLANC033", "INISTACK INVOCATION MISSING",
     "The main program starts without INISTACK."},
    {PLANC_D_NEGATIVE_BOUND, "PLANC034", "NEGATIVE BOUND ILLEGAL \"<name>\"",
     "An array of bytes or bits has a negative lowest index (PLANC-100 only)."},
    {PLANC_D_INISTACK_ARRAY, "PLANC035", "INVALID ARRAY FOR INISTACK INVOCATION \"<name>\"",
     "The array given to INISTACK is not a stack the compiler can use."},
    {PLANC_D_INVALID_COMMAND, "PLANC036", "INVALID COMMAND",
     "A $ word that is no command of this compiler."},
    {PLANC_D_AMBIGUOUS_COMMAND, "PLANC037", "AMBIGUOUS COMMAND",
     "A short command name that fits more than one command."},
    {PLANC_D_IF_CONSTRUCTION, "PLANC038", "ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND",
     "$ELSE, $ELSIF, $ENDIF or $THEN with no $IF open."},
    {PLANC_D_INITIAL_ILLEGAL, "PLANC039", "INITIAL VALUE ILLEGAL HERE \"<name>\"",
     "A start value is given where the language does not take one."},
    {PLANC_D_NOT_IMPLEMENTED, "PLANC040", "NOT IMPLEMENTED",
     "The compiler does not do this (for example FOR over a set in reverse)."},
    {PLANC_D_RECORD_SPEC, "PLANC041", "- IN RECORD SPECIFICATION",
     "A mistake inside a record declaration."},
    {PLANC_D_ILLEGAL_NUMBER_BASE, "PLANC042", "Illegal number base",
     "A based number with a base outside 2 to 36 (PLANC-500)."},
    {PLANC_D_EXPONENT_TOO_LARGE, "PLANC043", "Exponent is too large",
     "A real number with an exponent above 76."},
    {PLANC_D_LINE_TOO_LONG, "PLANC044", "LINE IS TOO LONG",
     "A source line is too long (256 characters on PLANC-500, 150 on PLANC-100)."},
    {PLANC_D_BUFFER_SPACE, "PLANC045", "INSUFFICIENT BUFFER SPACE FOR COMPILER",
     "A string of more than 140 characters."},
    {PLANC_D_UNTERMINATED_STRING, "PLANC046", "(none: the real compiler says nothing)",
     "A string is not closed before the end of the file."},
    {PLANC_D_CONTROL_CHARACTER, "PLANC047", "(not given any more)",
     "A control character in the source."},
    {PLANC_D_CHAR_LITERAL_AT_LINE_END, "PLANC048", "(not measured)",
     "A # at the very end of the file."},
    {PLANC_D_INCLUDE_NOT_FOUND, "PLANC049", "(a SINTRAN error on the real compiler)",
     "A file named in $INCLUDE cannot be found."},
    {PLANC_D_NOT_SUPPORTED_YET, "PLANC050", "(ours)",
     "This part of the language is not built in this compiler yet."},
    {PLANC_D_ORDER_SHADOW, "PLANC051", "(ours)",
     "The statement order check and the parser disagree (planc --order-shadow)."},
    {PLANC_D_UNABLE_TO_EVALUATE, "PLANC052", "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME",
     "A compiler command needs a constant and the name given is none."},
    {PLANC_D_MORE_SUBSCRIPTS, "PLANC053", "MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION",
     "An array is indexed with more indexes than it has dimensions."},
    {PLANC_D_DOT_NOT_RECORD, "PLANC054",
     "IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD \"<name>\"",
     "A name with a dot behind it is not a record."},
    {PLANC_D_REQUIRE_ELSE, "PLANC055", "REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS",
     "A CASE has no ELSE and not every value has its INCASE."},
    {PLANC_D_INVALID_CONDITION, "PLANC056", "INVALID CONDITIONAL EXPRESSION \"<name>\"",
     "The test of an IF or a loop is not a BOOLEAN."},
    {PLANC_D_ACTUAL_NOT_WRITE, "PLANC057",
     "INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE",
     "A value that cannot be written to is given for a parameter that is written."},
    {PLANC_D_ILL_REFERENCE, "PLANC058", "ILL. REFERENCE(S)",
     "A line of inline assembly names something the assembler does not know."},
    {PLANC_D_ILL_CHARACTER, "PLANC059", "ILL. CHARACTER",
     "A line of inline assembly has a character or a digit the assembler does not take."},
    {PLANC_D_ILL_INSTRUCTION, "PLANC060", "ILL. INSTRUCTION/EXPRESSION",
     "A line of inline assembly has an operand that does not fit the instruction."},
    {PLANC_D_ILLEGAL_REFERENCE, "PLANC061", "ILLEGAL REFERENCE(S)",
     "A line of inline assembly (ND-500) names something that is not declared."},
    {PLANC_D_OPERATION_WRONG_TYPE, "PLANC062", "OPERATION   UPON WRONG DATA TYPE",
     "A line of inline assembly (ND-500) adds a number to a data-element or takes one away."},
    {PLANC_D_ILLEGAL_GO_DESTINATION, "PLANC063", "ILLEGAL GO DESTINATION",
     "A GO in a line of inline assembly (ND-500) names a number, not a label."},
    {PLANC_D_OPERATION_NOT_RECOGNIZED, "PLANC064", "OPERATION   NOT RECOGNIZED",
     "A line of inline assembly (ND-500) has a word that is no instruction, or a word that the "
     "register or type in front of it does not take."},
    {PLANC_D_ILLEGAL_EXPRESSION, "PLANC065", "ILLEGAL EXPRESSION",
     "The expression of an operand of a line of inline assembly (ND-500) lacks an operand."},
    {PLANC_D_BAD_OPERAND, "PLANC066", "BAD OPERAND",
     "Something follows a complete operand in a line of inline assembly (ND-500)."},
    {PLANC_D_BAD_NUMBER, "PLANC067", "BAD NUMBER",
     "A number of a line of inline assembly (ND-500) has a digit its base does not have."},
    {PLANC_D_DIVIDE_BY_ZERO, "PLANC068", "ATTEMPT TO DIVIDE BY ZERO",
     "A number expression of a line of inline assembly (ND-500) divides by zero."},
    {PLANC_D_TOO_MANY_OPERANDS, "PLANC069", "TOO MANY OPERANDS",
     "An instruction of a line of inline assembly (ND-500) has more operands than it takes."},
    {PLANC_D_MISSING_OPERANDS, "PLANC070", "MISSING OPERAND(S)",
     "An instruction of a line of inline assembly (ND-500) has fewer operands than it needs."},
    {PLANC_D_FOR_MAX_ONE, "PLANC071", "FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION",
     "The FOR loop runs at most once: a range whose first bound is not below the last, or a "
     "single value (PLANC-100)."},
    {PLANC_D_NOT_PERMITTED_IN_MODULE, "PLANC072", "COMMAND NOT PERMITTED WITHIN MODULES",
     "A compiler command that may stand only between modules ($REAL-PRECISION) is given inside "
     "a module (PLANC-500)."},
    {PLANC_D_WRONG_REGISTER_TYPE, "PLANC073", "WRONG REGISTER TYPE",
     "A line of inline assembly (ND-500) gives a register of another kind than the instruction's "
     "register: F1 * D2, W1 := F2."},
    {PLANC_D_SYNTAX_GENERAL_OPERAND, "PLANC074", "SYNTAX ERROR IN GENERAL OPERAND",
     "An operand of a line of inline assembly (ND-500) is an element of an array or of a "
     "BYTES: a(2), a(i), txt(1)."},
    {PLANC_D_INCOMPATIBLE_TYPES, "PLANC075", "INCOMPATIBLE DATA TYPES \"<text>\"",
     "A value of one type stands where a value of another type is wanted; here: a type word "
     "with POINTER at the start of a statement, followed by a word that is not a value."},
    {PLANC_D_WHILE_NOT_IN_LOOP, "PLANC076", "WHILE NOT INSIDE LOOP",
     "A WHILE stands where no DO or FOR loop is open (PLANC-500)."},
    {PLANC_D_INIT_OVERFLOW, "PLANC077", "INITIALIZATION VALUES OVERFLOW DECLARED SIZE \"<name>\"",
     "The start value has more values (or characters) than the declared bounds have room "
     "for (PLANC-500)."},
    {PLANC_D_INVALID_PARAM_TYPE, "PLANC078",
     "INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ \"<text>\"",
     "A routine type stands as the in-value, the out-value or a parameter of a routine type; "
     "a pointer to a routine may stand there (PLANC-500)."},
    {PLANC_D_DOT_NOT_COMPONENT, "PLANC079",
     "IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT \"<name>\"",
     "The name behind the dot is a constant, not a component of the record (PLANC-100)."},
    {PLANC_D_INCONSISTENT_DIMENSIONS, "PLANC080", "INCONSISTENT DIMENSIONS \"<name>\"",
     "The start value of an array of arrays has a value where a list in brackets is due, "
     "above the last level of the array, or the dimension of MININDEX or MAXINDEX is below 1 "
     "or above the number of dimensions of the array."},
    {PLANC_D_NO_LOCAL_SPACE, "PLANC081", "NO MORE SPACE FOR LOCAL DATA-ELEMENTS",
     "A value needs a work place and there is no room for local data here: at the outer "
     "level of a module, before any routine, a comparison has none (PLANC-500)."},
    {PLANC_D_EXITFOR_PRESENT, "PLANC082", "EXITFOR ALREADY PRESENT WITHIN THE LOOP",
     "A FOR has a second EXITFOR group; only one is allowed."},
    {PLANC_D_EXITWHILE_PRESENT, "PLANC083", "EXITWHILE ALREADY PRESENT WITHIN THE LOOP",
     "A FOR has a second EXITWHILE group; only one is allowed."},
    {PLANC_D_MULTIDIM_ARRAY, "PLANC084", "MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE \"<name>\"",
     "The right side of IN is an array of arrays; IN takes an array of one dimension."},
    {PLANC_D_UNABLE_TO_EVALUATE_NAMED, "PLANC085",
     "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME \"<name>\"",
     "The dimension written in MININDEX or MAXINDEX is not a constant."},
    {PLANC_D_EXPORT_ILLEGAL, "PLANC086", "ILLEGAL TO EXPORT THIS IDENTIFIER \"<name>\"",
     "An EXPORT names a type, a constant or an imported name; only data-elements and routines "
     "declared in the module can be exported."},
    {PLANC_D_IMPORT_ILLEGAL, "PLANC087", "ILLEGAL TO IMPORT THIS IDENTIFIER \"<name>\"",
     "An inner module imports a name that no module around it declares."},
    {PLANC_D_EXPORT_IMPORTED_OUTER, "PLANC088",
     "EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE \"<name>\"",
     "An inner module exports a name that a module around it imports."},
    {PLANC_D_INDEX_OUT_OF_RANGE, "PLANC089", "ARRAY INDEX OUT OF RANGE",
     "With $OPTION ARRAY-INDEX-CHECK ON, a constant index lies outside the bounds of its "
     "array."},
    {PLANC_D_IMPORT_CONFLICT, "PLANC090",
     "CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT \"<name>\"",
     "An inner module imports a name that the module around it has with another type, or as "
     "something that is no data-element."},
    {PLANC_D_COMMAND_IN_DEBUG_MODE, "PLANC091", "ILLEGAL COMMAND IN DEBUG-MODE",
     "$MODULE-LIBRARY-MODE after $DEBUG-MODE ON: PLANC-500 G does not carry the command "
     "out."},
    {PLANC_D_ILLEGAL_INLINE_INVOCATION, "PLANC092", "ILLEGAL INLINE INVOCATION",
     "An INLINE routine is invoked inside the body of an INLINE routine; the body of an "
     "INLINE routine may not invoke one."},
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
