/*
 * planc.h - public interface of the PLANC front-end library (libplancfe).
 *
 * One library is used by the compiler driver, the linter and the language server.
 * Design: docs/frontend-design.md. Token rules: docs/measurements/lexer-2026-10-11.md
 * (every rule there was measured on the real PLANC-500 G compiler) and chapter 2 of the
 * PLANC Reference Manual ND-60.117.5 (cited below as "RM <line>", the line number in the
 * Markdown copy of the manual).
 *
 * No global state. Everything a planc_result hands out is owned by that result and is
 * freed by planc_free().
 */
#ifndef PLANC_H
#define PLANC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

/* ---- source ------------------------------------------------------------------------ */

typedef struct planc_source planc_source;

/**
     * @brief Makes a source from a text in memory.
     *
     * Copies the text. The parity bit (bit 7) of every byte is ignored when reading, because
     * SINTRAN text files carry it. Line ends may be CR LF, LF or CR.
     *
     * @param name Name of the source, copied; used in messages.
     * @param text The bytes of the text, copied; they need not end in a NUL.
     * @param len  Number of bytes in text.
     * @return The source, to be freed with planc_source_free() or handed to the library
     *         (the include callback of planc_options). Never NULL: when memory runs out the
     *         library ends the program.
     */
planc_source *planc_source_from_buffer(const char *name, const char *text, size_t len);

/**
     * @brief Frees a source made by planc_source_from_buffer().
     *
     * @param src The source, or NULL (then nothing happens).
     */
void planc_source_free(planc_source *src);

/**
     * @brief Gives the name a source was made with.
     *
     * @param src The source.
     * @return The name; owned by the source.
     */
const char *planc_source_name(const planc_source *src);

/* ---- $INCLUDE: from a SINTRAN file name to a file on the host ------------------------ */

/* ONE mapping for everyone who gives the front end an include function - the compiler
 * driver, the linter, the language server and the tests (BUGS.md A12, closed 2026-10-12:
 * there were three copies and they differed).
 *
 * A name as written after $INCLUDE is "(USER)NAME:TYPE"; "(USER)" and ":TYPE" may be left
 * out (RM 10695: the default type is SYMB). planc_include_split gives the two parts in
 * upper case, as SINTRAN has them:
 *     (TCP-IP)SLIB:IMPT   ->  user "TCP-IP", file "SLIB.IMPT"
 *     XMP-B02:DEFS        ->  user "",       file "XMP-B02.DEFS"
 *     screen              ->  user "",       file "SCREEN.SYMB"
 * A "(" that is never closed is part of the name ("(UNCLOSED.SYMB"). Returns 0 when a
 * part does not fit its buffer: a name is never cut short.
 * Not handled, though SINTRAN takes both: a version after the type (";1") and a name cut
 * short. */
/**
     * @brief Splits a name as written after $INCLUDE into user and file, in upper case.
     *
     * @param written  The name as written, for example "(TCP-IP)SLIB:IMPT".
     * @param user     Out: the user part without brackets, "" when there is none.
     * @param user_cap Size of the buffer user.
     * @param file     Out: the file name, ":TYPE" turned into ".TYPE" and ".SYMB" added when
     *                 no type was written.
     * @param file_cap Size of the buffer file (at least 6).
     * @return 1 on success; 0 when a part does not fit its buffer (nothing is cut short).
     */
int planc_include_split(const char *written, char *user, size_t user_cap, char *file,
                        size_t file_cap);

/* Reads a host file: the bytes (malloc, the caller of the callback frees them) and their
 * number, or NULL when there is no such file. */
typedef char *(*planc_read_file_fn)(void *ctx, const char *path, size_t *len);

/* Looks for the file in the directories given, in this order, and returns it as a source
 * named by the host path it was found under (also copied to found_path when that is not
 * NULL), or NULL:
 *   a name WITH "(USER)":   DIR/USER/FILE in every directory, then DIR/FILE in every one;
 *   a name without:         DIR/FILE in every directory, then DIR/SYSTEM/FILE.
 * DIR/USER/FILE is how a SINTRAN root lies on the host (one directory per user, as the
 * nd500x emulator and the oracle harness have it), and "own directory first, then
 * SYSTEM" is where SINTRAN itself looks. DIR/FILE is a plain directory of include
 * files. So the user is part of the look-up: with one directory per user "(A)X" and
 * "(B)X" are two files. In a plain directory there is no user to tell them apart and
 * the one file X is taken for both - that fall-back is what tests/corpus/include and the
 * chat sources are built with. */
/**
     * @brief Looks for an $INCLUDE file in a list of directories (rules in the text above).
     *
     * @param written    The name as written after $INCLUDE.
     * @param dirs       The directories to look in, in order.
     * @param ndirs      Number of directories.
     * @param read       Reads a host file; must not be NULL.
     * @param ctx        Handed to read unchanged.
     * @param found_path Out, may be NULL: the host path the file was found under.
     * @param found_cap  Size of the buffer found_path.
     * @return The source, named by its host path and owned by the caller; NULL when the
     *         name is not valid, read is NULL or no directory has the file.
     */
planc_source *planc_include_find(const char *written, const char *const *dirs, size_t ndirs,
                                 planc_read_file_fn read, void *ctx, char *found_path,
                                 size_t found_cap);

/* ---- tokens ------------------------------------------------------------------------ */

typedef enum
{
    PLANC_TOK_EOF = 0,
    PLANC_TOK_EOS,       /* end of statement: sub is '\n', ';' or '$' (measured: a '$' in
                             the middle of a line ends the statement)                     */
    PLANC_TOK_IDENT,     /* text = upper-cased name                                      */
    PLANC_TOK_KEYWORD,   /* sub = planc_keyword; text = upper-cased word                 */
    PLANC_TOK_INT,       /* ivalue = value modulo 2^32; sub = 8 for octal, 10 for decimal*/
    PLANC_TOK_REAL,      /* text = the literal as written, upper-cased. NOT converted
                             to a host double here: the ND real formats are not the
                             host's, the back end converts from the text                  */
    PLANC_TOK_CHAR,      /* ivalue = the character after '#'                             */
    PLANC_TOK_STRING,    /* text = the value (doubling resolved), text_len its length    */
    PLANC_TOK_OP,        /* sub = planc_op; text = the run of punctuation as written     */
    PLANC_TOK_PUNCT,     /* sub = one of ( ) , . " @                                     */
    PLANC_TOK_DIRECTIVE, /* a '$' compiler command; sub = planc_cmd. For the commands that
                             take the rest of their line (LIST, INCLUDE, $* ...) text is
                             that rest; for the ones that are followed by PLANC text
                             (IF, CONSTANT, TARGET-MACHINE ...) text is the command name
                             and the following tokens are lexed as usual                  */
    PLANC_TOK_COMMENT,   /* '%' to end of line. Kept for the editor; the parser skips it */
    PLANC_TOK_ERROR      /* text = the offending source text; a diagnostic was recorded  */
} planc_tok_kind;

/* The reserved words exactly as listed in RM 3389-3407 ("Keywords"). */
typedef enum
{
    PLANC_KW_NONE = 0,
    PLANC_KW_ALIAS,
    PLANC_KW_ARRAY,
    PLANC_KW_ASSERT,
    PLANC_KW_ASSERTFALSE,
    PLANC_KW_BITS,
    PLANC_KW_BOOLEAN,
    PLANC_KW_BYTE,
    PLANC_KW_BYTES,
    PLANC_KW_CASE,
    PLANC_KW_CONSTANT,
    PLANC_KW_DO,
    PLANC_KW_ELSE,
    PLANC_KW_ELSIF,
    PLANC_KW_ENDCASE,
    PLANC_KW_ENDDO,
    PLANC_KW_ENDFOR,
    PLANC_KW_ENDIF,
    PLANC_KW_ENDMODULE,
    PLANC_KW_ENDON,
    PLANC_KW_ENDRECORD,
    PLANC_KW_ENDROUTINE,
    PLANC_KW_ENUMERATION,
    PLANC_KW_ERRCODE,
    PLANC_KW_ERRETURN,
    PLANC_KW_EXITFOR,
    PLANC_KW_EXITWHILE,
    PLANC_KW_EXPORT,
    PLANC_KW_FALSE,
    PLANC_KW_FOR,
    PLANC_KW_GO,
    PLANC_KW_IF,
    PLANC_KW_IMPORT,
    PLANC_KW_INCASE,
    PLANC_KW_INTEGER,
    PLANC_KW_INTEGER1,
    PLANC_KW_INTEGER2,
    PLANC_KW_INTEGER4,
    PLANC_KW_LABEL,
    PLANC_KW_MODULE,
    PLANC_KW_NIL,
    PLANC_KW_ON,
    PLANC_KW_OVERFLOW,
    PLANC_KW_PACKED,
    PLANC_KW_POINTER,
    PLANC_KW_POINTERERROR,
    PLANC_KW_PRECISION,
    PLANC_KW_PROGRAM,
    PLANC_KW_RANGE,
    PLANC_KW_RANGEERROR,
    PLANC_KW_READ,
    PLANC_KW_REAL,
    PLANC_KW_REAL8,
    PLANC_KW_RECORD,
    PLANC_KW_RETURN,
    PLANC_KW_REVERSE,
    PLANC_KW_ROUTINE,
    PLANC_KW_ROUTINEERROR,
    PLANC_KW_SET,
    PLANC_KW_STACKERROR,
    PLANC_KW_THEN,
    PLANC_KW_TRUE,
    PLANC_KW_TYPE,
    PLANC_KW_VOID,
    PLANC_KW_WHILE,
    PLANC_KW_WRITE,
    PLANC_KW_COUNT
} planc_keyword;

/* Operators. The lexer returns the word operators (ABS MOD ... IN) as PLANC_TOK_IDENT: they
 * are predeclared names, not reserved words - the real compiler lets a program declare its
 * own MOD, ABS, IN or AND with only a warning (measured, probe LEX58). The binder owns their
 * meaning. The punctuation ones are the runs measured as valid; the word ones are from
 * the operator table RM 3421-3446. */
typedef enum
{
    PLANC_OP_UNKNOWN = 0, /* a run the compiler rejects with ILLEGAL SYNTAX "<run>" */
    PLANC_OP_PLUS,        /* +   */
    PLANC_OP_MINUS,       /* -   */
    PLANC_OP_STAR,        /* *   */
    PLANC_OP_SLASH,       /* /   */
    PLANC_OP_POWER,       /* **  */
    PLANC_OP_EQ,          /* =   */
    PLANC_OP_NE,          /* ><  */
    PLANC_OP_GT,          /* >   */
    PLANC_OP_LT,          /* <   */
    PLANC_OP_GE,          /* >=  */
    PLANC_OP_LE,          /* <=  */
    PLANC_OP_STORE,       /* =:  */
    PLANC_OP_CHANGE,      /* :=: */
    PLANC_OP_PLUSPLUS,    /* ++  */
    PLANC_OP_MINUSMINUS,  /* --  */
    PLANC_OP_COLON,       /* :   */
    PLANC_OP_INIT,        /* :=  */
    PLANC_OP_QUESTION,    /* ?   */
    PLANC_OP_ABS,
    PLANC_OP_MOD,
    PLANC_OP_SHIFT,
    PLANC_OP_AND,
    PLANC_OP_OR,
    PLANC_OP_XOR,
    PLANC_OP_NOT,
    PLANC_OP_IN,
    PLANC_OP_COUNT
} planc_op;

/* Compiler commands. In a source file they are written with a '$' in front (RM 10557).
 * The set is what PLANC-500 G lists with HELP plus the source-only commands of RM App. A.
 * A name may be cut short, each part between dashes on its own (RM 10555). */
typedef enum
{
    PLANC_CMD_UNKNOWN = 0,
    PLANC_CMD_ASM, /* $*  inline assembly, text = the rest of the line */
    /* followed by PLANC text */
    PLANC_CMD_IF,
    PLANC_CMD_ELSIF,
    PLANC_CMD_ELSE,
    PLANC_CMD_ENDIF,
    PLANC_CMD_THEN,
    PLANC_CMD_CONSTANT,
    PLANC_CMD_KILL,
    PLANC_CMD_TARGET_MACHINE,
    PLANC_CMD_DATE,
    PLANC_CMD_EOF,
    /* take the rest of their line */
    PLANC_CMD_INCLUDE,
    PLANC_CMD_MACRO,
    PLANC_CMD_ENDMACRO,
    PLANC_CMD_LIST,
    PLANC_CMD_OPTION,
    PLANC_CMD_EJECT,
    PLANC_CMD_LINE_BIAS,
    PLANC_CMD_CALL_HIERARCHY,
    PLANC_CMD_CROSS_REFERENCE,
    PLANC_CMD_LINKAGE_REFERENCE,
    PLANC_CMD_DEBUG_MODE,
    PLANC_CMD_LIBRARY_MODE,
    PLANC_CMD_MODULE_LIBRARY_MODE,
    PLANC_CMD_MESSAGE_TO_TERMINAL,
    PLANC_CMD_CPU_EXTENSION,
    PLANC_CMD_REAL_PRECISION,
    PLANC_CMD_SEPARATE_DATA,
    PLANC_CMD_ND100_EXTENDED,
    /* commands of the compiler's own prompt; in a source file see lexer.c, `commands` */
    PLANC_CMD_COMPILE,
    PLANC_CMD_EXIT,
    PLANC_CMD_HELP,
    /* rows of the real command tables read 2026-12-12 (lexer.c, `commands`; BUGS.md B26) */
    PLANC_CMD_NOLIST,
    PLANC_CMD_OBLIST,
    PLANC_CMD_DEFINE,    /* PLANC-100 F only */
    PLANC_CMD_LINK_TO,   /* PLANC-100 F only */
    PLANC_CMD_LOAD,      /* PLANC-100 F only */
    PLANC_CMD_OVERLAY,   /* PLANC-100 F only */
    PLANC_CMD_PROG_FILE, /* PLANC-100 F only */
    PLANC_CMD_AMBIGUOUS, /* a short name that fits several commands: the real
                                   compiler's AMBIGUOUS COMMAND (probe CMD17) */
    PLANC_CMD_COUNT
} planc_cmd;

/* Only this many characters of an identifier count (RM 3801; measured, probe LEX06). */
#define PLANC_IDENT_SIGNIFICANT 10

typedef struct
{
    planc_tok_kind kind;
    int sub;          /* see planc_tok_kind */
    uint32_t offset;  /* byte offset of the first character in the source */
    uint32_t length;  /* bytes of source covered */
    uint32_t line;    /* 1-based, in its own file */
    uint32_t column;  /* 1-based, in bytes */
    const char *text; /* see planc_tok_kind; NUL-terminated, may contain NULs for strings */
    uint32_t text_len;
    uint32_t ivalue;
    uint32_t global_line; /* the line number the real compiler prints: it counts every
                                  line read, through all $INCLUDE files (probe PRE02)     */
    uint16_t file;        /* 0 = the source given to planc_analyse, 1.. = included files */
} planc_token;

/* ---- diagnostics ------------------------------------------------------------------- */

typedef enum
{
    PLANC_SEV_WARNING = 1,
    PLANC_SEV_ERROR = 2
} planc_severity;

typedef enum
{
    /* Texts of the real compiler (PLANC-500 G). `from_compiler` is 1 for these. */
    PLANC_D_ILLEGAL_CHARACTER = 1, /* "ILLEGAL CHARACTER" */
    PLANC_D_ILLEGAL_SYNTAX,        /* "ILLEGAL SYNTAX \"<text>\"" */
    PLANC_D_EXPECTS,               /* "EXPECTS \"<x>\" ILLEGAL SYNTAX \"<text>\"" */
    PLANC_D_NOT_DECLARED,          /* "NOT PREVIOUSLY DECLARED \"<name>\"" */
    PLANC_D_ALREADY_DECLARED,      /* warning "IDENTIFIER ALREADY SPECIFIED/DECLARED \"<name>\"" */
    PLANC_D_MISPLACED,             /* "MISPLACED STATEMENT \"<text>\"" */
    PLANC_D_NO_STORE,              /* warning "EXPRESSION DOES NOT STORE A VALUE" */
    PLANC_D_MISSING_END,           /* "MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON" */
    PLANC_D_MODULE_END,            /* "ILLEGAL MODULE TERMINATION" */
    PLANC_D_ILLEGAL_DATA_TYPE,     /* "ILLEGAL DATA TYPE \"<text>\"" */
    PLANC_D_ILLEGAL_STORE_OPERAND, /* "ILLEGAL OPERAND FOR STORE OPERATOR \"<name>\"" */
    PLANC_D_MON_NAMES_NOT_FOUND,   /* "THE MON-CALL-NAMES FILE WAS NOT FOUND": MONITOR_CALL
                                        with the name of a monitor call, and the file that
                                        gives the names their numbers is not there */
    PLANC_D_INVALID_MON_NAME,      /* "INVALID MONITOR CALL NAME" */
    PLANC_D_ARRAY_BOUNDS_MISSING,  /* "ARRAY BOUNDS MISSING \"<name>\"": an array in IMPORT
                                        without bounds (probe BE34) or at the outer level
                                        of a module (DCL66). Given unless target_machine
                                        is 100: the corpus program SPLITB was written for
                                        PLANC-100 and has such an IMPORT. For the ND-500
                                        the error IS the right result for SPLITB and the
                                        corpus test expects exactly it (tests/corpus/
                                        README.md; parse.c, parse_declaration). Do not
                                        turn it into a warning to make SPLITB compile. */
    /* macros: docs/measurements/macros-using-2026-10-12.md section 1 */
    PLANC_D_MACRO_FORMAL,            /* warning "ILLEGAL FORMAL PARAMETER IN MACRO" */
    PLANC_D_MACRO_REFERENCE,         /* warning "ILLEGAL PARAMETER REFERENCE IN MACRO BODY" */
    PLANC_D_MACRO_NESTED_DEFINITION, /* "ILLEGAL NESTED MACRO DEFINITION" */
    PLANC_D_INVALID_PARAMETER_LIST,  /* warning "INVALID PARAMETER LIST" */
    PLANC_D_EXPORT_NOT_DECLARED,     /* warning "IDENTIFIER IN EXPORT, BUT NO DECLARATION" */
    PLANC_D_UNABLE_TO_EVALUATE,      /* "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME": a $KILL or
                                       $CONSTANT name that is no constant */
    PLANC_D_MORE_SUBSCRIPTS,         /* "MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION" */
    PLANC_D_DOT_NOT_RECORD,          /* "IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD" */
    PLANC_D_REQUIRE_ELSE,            /* "REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS"
                                        (an error on PLANC-100 F, a warning on PLANC-500 G) */
    PLANC_D_INVALID_CONDITION,  /* "INVALID CONDITIONAL EXPRESSION \"<name>\"": the test of an IF
                                        is no BOOLEAN */
    PLANC_D_ACTUAL_NOT_WRITE,   /* "INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS
                                     WRITE" */
    PLANC_D_MISPLACED_ENDMACRO, /* "MISPLACED ENDMACRO COMMAND" */
    PLANC_D_TOO_MANY_NESTED,    /* "TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS" */
    /* USING: docs/measurements/macros-using-2026-10-12.md section 2 */
    PLANC_D_USING_NOT_RECORD, /* warning "MUST BE A RECORD OR RECORD POINTER \"<type>\"" */
    PLANC_D_USING_NESTING,    /* warning "ILLEGAL USING-ENDUSING NESTING" */
    /* names, ranges and types: docs/measurements/types-2026-10-12.md */
    PLANC_D_OUT_OF_RANGE,        /* warning "OUT OF RANGE": a set type or a CASE selector
                                        whose values are not 0 or 1 up to at most 255 */
    PLANC_D_SET_MEMBER_OVERLAP,  /* warning "SET MEMBER OVERLAP": a member written twice,
                                        or a member below 0 or above 255 */
    PLANC_D_INCASE_INVALID,      /* "INCASE CONTAINS INVALID VALUE" */
    PLANC_D_QUALIFIER_REQUIRED,  /* "QUALIFIER REQUIRED FOR THIS RECORD COMPONENT \"<name>\"" */
    PLANC_D_ILLEGAL_CONVERT,     /* warning "ILLEGAL DATA-ELEMENT TO BE CONVERTED": FORCE
                                        between types of different sizes */
    PLANC_D_INVALID_KEYWORD_USE, /* "INVALID USE OF KEYWORD \"<word>\"" */
    PLANC_D_RETURN_REQUIRED,     /* warning "ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN" */
    /* docs/measurements/frontend-2026-10-12.md */
    PLANC_D_TYPE_NOT_SPECIFIED, /* warning "DATA TYPE NOT PREVIOUSLY SPECIFIED \"<name>\"":
                                        a type named only as the target of a pointer and
                                        never declared (probes TYN08, FWD01-FWD14) */
    PLANC_D_INISTACK_MISSING,   /* "INISTACK INVOCATION MISSING": a statement of the
                                        main program before its INISTACK (probes INI01-09) */
    PLANC_D_NEGATIVE_BOUND,     /* warning "NEGATIVE BOUND ILLEGAL \"<name>\"": BYTES with a
                                        negative lowest index, PLANC-100 F only (probes NB1 to NB3
                                        of tests/oracle100) */
    PLANC_D_INISTACK_ARRAY,     /* "INVALID ARRAY FOR INISTACK INVOCATION \"<name>\"": an
                                        array declared in a routine (probe EN2 of tests/oracle100;
                                        the same text from PLANC-500 G) */
    /* compiler commands: docs/measurements/commands-2026-10-12.md */
    PLANC_D_INVALID_COMMAND,   /* "INVALID COMMAND": '$' and a word that is no command
                                        of this compiler (probes CMD02, CMD16) */
    PLANC_D_AMBIGUOUS_COMMAND, /* "AMBIGUOUS COMMAND" (probe CMD17) */
    PLANC_D_IF_CONSTRUCTION,   /* "ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND": $ELSE,
                                        $ELSIF, $ENDIF or $THEN with no $IF open (probes
                                        CMD22, CMD23, CMD26, CMD34) */
    PLANC_D_INITIAL_ILLEGAL,   /* "INITIAL VALUE ILLEGAL HERE \"<name>\"": a data-element of
                                        a routine with a start value (probe MS08, BUGS.md B8) */
    PLANC_D_NOT_IMPLEMENTED,   /* warning "NOT IMPLEMENTED": FOR over a set IN REVERSE -
                                        the real compiler then writes the loop forward (probe
                                        FS02) */
    PLANC_D_RECORD_SPEC,       /* warning "- IN RECORD SPECIFICATION": behind ILLEGAL
                                        SYNTAX for a component on the line of RECORD (probes
                                        RC01, RC03; BUGS.md B9) */
    /* The scanner's own messages (nd500/planc-500-g00.asm; probes LEX81-LEX84). They are
         * given in the case the text says and then the rest of the line is dropped, as for
         * ILLEGAL CHARACTER. */
    PLANC_D_ILLEGAL_NUMBER_BASE, /* "Illegal number base": base#digits# with a base outside
                                        2-36 */
    PLANC_D_EXPONENT_TOO_LARGE,  /* "Exponent is too large": an exponent above 76 */
    PLANC_D_LINE_TOO_LONG,       /* "LINE IS TOO LONG": a line of 256 characters or more */
    PLANC_D_BUFFER_SPACE,        /* "INSUFFICIENT BUFFER SPACE FOR COMPILER": a string of more
                                        than 140 characters */
    /* Ours: situations where the real compiler prints nothing useful. */
    PLANC_D_UNTERMINATED_STRING = 1000, /* the real compiler silently eats the rest of the file */
    PLANC_D_CONTROL_CHARACTER,          /* not given any more: control characters are dropped
                                           silently since 2026-10-15, as the real compiler does
                                           (lexer.c, rd; probes LEX74, LEX75) */
    PLANC_D_CHAR_LITERAL_AT_LINE_END,   /* '#' as the very last character of the file: not
                                           measured (at the end of a line its value is 13,
                                           probe LEX85) */
    PLANC_D_INCLUDE_NOT_FOUND,          /* PLANC-500 stops with a SINTRAN error (probe PRE05) */
    PLANC_D_NOT_SUPPORTED_YET,          /* a part of the language this front end does not
                                           handle yet; never silently accepted            */
    PLANC_D_ORDER_SHADOW, /* the order check and the parser disagree (opt.order_shadow) */
    /* The inline assembler of PLANC-100 F (a "$*" line; tests/oracle100 I.. probes,
     * docs/measurements/inline-asm100-2026-10-18.md). One of them per line, the first
     * error of the line. */
    PLANC_D_ILL_REFERENCE,  /* "ILL. REFERENCE(S)": a word that is no instruction and no
                                declared name, a number with a letter behind it ("5B") */
    PLANC_D_ILL_CHARACTER,  /* "ILL. CHARACTER": 8 or 9 in a number, "." "(" "^" and quotes */
    PLANC_D_ILL_INSTRUCTION, /* "ILL. INSTRUCTION/EXPRESSION": a number that does not fit
                                -200B to 177B, a name that stands twice, a blank after "," */
    /* The inline assembler of PLANC-500 G (a "$*" line; tests/oracle/pre ASM4, ASM6 to ASM64,
     * docs/measurements/inline-asm500-2026-10-19.md). One of them per line. */
    PLANC_D_ILLEGAL_REFERENCE,    /* "ILLEGAL REFERENCE(S)": a name the line uses that is not
                                     declared (ASM17, ASM52) */
    PLANC_D_OPERATION_WRONG_TYPE, /* "OPERATION   UPON WRONG DATA TYPE": a data-element with
                                     a number added or taken away (ASM8, ASM42) */
    PLANC_D_ILLEGAL_GO_DESTINATION, /* "ILLEGAL GO DESTINATION": GO or IF .. GO with a number
                                     (ASM15) */
    PLANC_D_OPERATION_NOT_RECOGNIZED, /* "OPERATION   NOT RECOGNIZED": the first words of the
                                     instruction are in none of the assembler's tables (ASM4,
                                     ASM21, ASM49 to ASM51, ASM57, ASM60) */
    PLANC_D_ILLEGAL_EXPRESSION,       /* "ILLEGAL EXPRESSION": an operand is missing in the
                                         expression of an operand (asm500_expr.inc) */
    PLANC_D_BAD_OPERAND,              /* "BAD OPERAND": something follows a complete operand */
    PLANC_D_BAD_NUMBER,               /* "BAD NUMBER": "8B" */
    PLANC_D_DIVIDE_BY_ZERO,           /* "ATTEMPT TO DIVIDE BY ZERO": in a number expression */
    PLANC_D_TOO_MANY_OPERANDS,        /* "TOO MANY OPERANDS": more operands than the instruction
                                         takes */
    PLANC_D_MISSING_OPERANDS,         /* "MISSING OPERAND(S)": fewer than it needs */
    /* PLANC-100 F only (PLANC-500 G gives nothing for the same source: tests/oracle/be BE09,
     * tests/tutorial/ch21/T2105). docs/measurements/for-max-one-2026-11-22.md */
    PLANC_D_FOR_MAX_ONE /* warning "FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION": a range of
                           two constants whose first is not below the second, or a FOR
                           over one single value */,
    /* PLANC-500 G: a compiler command that may stand only between modules, given inside
     * one ($REAL-PRECISION: probes RD58, RD60) */
    PLANC_D_NOT_PERMITTED_IN_MODULE /* "COMMAND NOT PERMITTED WITHIN MODULES" */,
    /* PLANC-500 G, inline assembly: an F or D register with a register of another letter
     * (F1 * D2, F1 := W2, D1 + F2, W1 := F2: probe tests/oracle/pre ASP21) */
    PLANC_D_WRONG_REGISTER_TYPE /* "WRONG REGISTER TYPE" */,
    /* PLANC-500 G, inline assembly: an operand that is an element, "a(2)" or "txt(1)"
     * (probe tests/oracle/pre ASP29; a BYTES data-element alone takes no message there) */
    PLANC_D_SYNTAX_GENERAL_OPERAND /* "SYNTAX ERROR IN GENERAL OPERAND" */,
    /* both compilers: a type word with POINTER that starts a statement, followed by ":" or ","
     * (probes FIB18, FIB30, FIB31; the reader of a pointer value, 080091EB in PLANC-500 G) */
    PLANC_D_INCOMPATIBLE_TYPES /* "INCOMPATIBLE DATA TYPES \"<text>\"" */,
    /* PLANC-500 G: WHILE with no DO or FOR loop open, given by the WHILE handler (08009D1F,
     * loop word 08008E8C zero); before the module a refused WHILE reaches it (probe pre/CSX27) */
    PLANC_D_WHILE_NOT_IN_LOOP /* "WHILE NOT INSIDE LOOP" */,
    /* PLANC-500 G: a start value with more values than the declaration has room for, from
     * the start-value reader 08008F46 (descriptor 08009EE8); probe dcl/QD44 */
    PLANC_D_INIT_OVERFLOW /* "INITIALIZATION VALUES OVERFLOW DECLARED SIZE \"<name>\"" */,
    /* PLANC-500 G: a routine type as the in-type, out-type or a parameter type of a routine
     * type, from the routine type reader 08008897 (descriptors 08009E38, 08009E44, text at
     * 08009DB4); probe exp/QF24 */
    PLANC_D_INVALID_PARAM_TYPE /* "INVALID TYPE FOR IN-VALUE/OUT-VALUE/PARAMETER/ \"<text>\"" */,
    /* PLANC-100 F: "v.k1" where k1 is a CONSTANT that a component of the record was named
     * like (the component was dropped); probe tests/oracle100-fe FDKQ02 */
    /* "IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD COMPONENT \"<name>\"" */
    PLANC_D_DOT_NOT_COMPONENT,
    /* PLANC-500 G and PLANC-100 F: a level of a start value list below the last that does not
     * start with "(", from the start-value reader 08008F46 (08008FF6, descriptor 08009EA4);
     * probes dcl/QL02 and BUGS.md P6; also the dimension of MININDEX or MAXINDEX below 1 or
     * above the array's dimension count, the reader 0800E9F0 (0800EAB8-0800EACC, descriptor
     * 0800A514); probes dcl/K4P167, K4P168, K4P171-K4P174, K4P178 */
    PLANC_D_INCONSISTENT_DIMENSIONS /* "INCONSISTENT DIMENSIONS \"<name>\"" */,
    /* PLANC-500 G: the allocator of a local data element 08009570 finds the next local
     * address 08008E48 below 14H or above 7FFFFFFH outside a record (080095D6-080095E8,
     * descriptor 08009F40, through 0800500A); at the outer level of a module before any
     * routine 08008E48 is 0. Probes dcl/K4P109-K4P111 */
    PLANC_D_NO_LOCAL_SPACE /* "NO MORE SPACE FOR LOCAL DATA-ELEMENTS" */,
    /* PLANC-500 G and PLANC-100 F: a second EXITFOR (or EXITWHILE) group in one FOR, the G
     * FOR reader 08009B27 (flags b.20 and b.24 of its frame, descriptors 08009FE4 and
     * 0800A01C, through 0800500A); probes dcl/K4P154-K4P157, K4P159, K4P160 */
    PLANC_D_EXITFOR_PRESENT /* "EXITFOR ALREADY PRESENT WITHIN THE LOOP" */,
    PLANC_D_EXITWHILE_PRESENT /* "EXITWHILE ALREADY PRESENT WITHIN THE LOOP" */,
    /* PLANC-500 G and PLANC-100 F: an array of arrays as the right operand of IN, or an operand of a
     * "," list there, from the IN routine 08011249 (class 9 with +28 not 1 at 080113D6-080113ED,
     * descriptor 0800AE6C, through 0800500A); probes dcl/K4P161, K4P163, K4P164, K4P166 */
    PLANC_D_MULTIDIM_ARRAY /* "MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE \"<name>\"" */,
    /* PLANC-500 G and PLANC-100 F: the dimension of MININDEX or MAXINDEX is no constant, from the
     * reader 0800E9F0 (node class at +4 bits 0-6 not 2, 0800EA91-0800EA98, descriptor 0800A508,
     * through 0800500A with the node's name); probes dcl/K4P169, K4P175, K4P177, K4P179, K4P180 */
    PLANC_D_UNABLE_TO_EVALUATE_NAMED /* "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME \"<name>\"" */,
    /* PLANC-500 G and PLANC-100 F, warnings at ENDMODULE (080053FF): an EXPORT name whose entry
     * is no data-element or routine declared in the module (08005502-08005525, descriptor
     * 080098A0); probes dcl/K4P181-K4P183, K4P191, K4P202 */
    PLANC_D_EXPORT_ILLEGAL /* "ILLEGAL TO EXPORT THIS IDENTIFIER \"<name>\"" */,
    /* an IMPORT name of an inner module never declared, at the ENDMODULE of the outermost
     * module (08005671-080056A0, descriptor 08009910); probes dcl/K4P185, K4P189, K4P190 */
    PLANC_D_IMPORT_ILLEGAL /* "ILLEGAL TO IMPORT THIS IDENTIFIER \"<name>\"" */,
    /* the head of an inner module ends and its EXPORT names an IMPORT name of the module
     * around it (08004A4B, 08004BB3-08004BC8, descriptor 08009674); probes dcl/K4P199-K4P204 */
    PLANC_D_EXPORT_IMPORTED_OUTER /* "EXPORTED IDENTIFIER IMPORTED IN AN OUTER MODULE \"<name>\"" */,
    /* $OPTION ARRAY-INDEX-CHECK ON and a constant index outside the bounds of its array, from
     * the index reader 08010075 (08010536-08010569, descriptor 0800A98C); probes dcl/K4P192,
     * K4P196, K4P198 */
    PLANC_D_INDEX_OUT_OF_RANGE /* "ARRAY INDEX OUT OF RANGE" */,
    /* the head of an inner module ends and one of its own IMPORT names is in the table of the
     * module around it with another kind or type (08004A4B first loop, 08005819, descriptor
     * 0800991C); probes dcl/K4P209, K4P213, K4P224, K4P225, K4P229 */
    PLANC_D_IMPORT_CONFLICT /* "CONFLICTING DATA TYPES IN CORRESPONDING IMPORT/EXPORT \"<name>\"" */,
    /* $MODULE-LIBRARY-MODE after $DEBUG-MODE ON, PLANC-500 G only (08002F2E, descriptor
     * 0800865C); probe dcl/K4P285 */
    PLANC_D_COMMAND_IN_DEBUG_MODE /* "ILLEGAL COMMAND IN DEBUG-MODE" */,
    /* an INLINE routine invoked while the body of an INLINE routine is read for its
     * expansion (G 08007DB2: the source kind word 080073C4 is 1, descriptor 08009D20);
     * probes dcl/K4P222, K4P361, K4P362, K4P365, K4P366 */
    PLANC_D_ILLEGAL_INLINE_INVOCATION /* "ILLEGAL INLINE INVOCATION" */,
    /* Ours, a warning (PLANC-500 G gives none): a range with a negative bound in a RECORD
     * PACKED that gets the bits PLANC-500 G gives it, too few for all its values - (-1:1)
     * one bit (BUGS.md A19; probes dcl/PKW01, PKW02, PKR02, PKD01). ND-500 layout only. */
    PLANC_D_PACKED_RANGE_SHORT
} planc_diag_id;

typedef struct
{
    planc_severity severity;
    planc_diag_id id;
    int from_compiler; /* 1: the text is the real compiler's, comparable with the
                                      oracle harness's diagnostics.txt                    */
    uint32_t offset;
    uint32_t length;
    uint32_t line;
    uint32_t column;
    const char *text;
    uint32_t global_line; /* as planc_token.global_line */
    const char *file;     /* name of the source the position is in */
    const char *routine;  /* the routine the line is in, or NULL: the real compiler
                                      prints "<line>/<ROUTINE>" in front of its messages  */
} planc_diag;

/* ---- the table of messages (plan C16, src/planc/fe/messages.c) --------------------------- */

typedef struct
{
    planc_diag_id id;
    const char *code;  /* PLANC001 ...: fixed for good */
    const char *real;  /* the form of the real compiler's text, <...> for a word put in */
    const char *plain; /* a plain sentence; also the long help of `planc --explain` */
    /* The modern messages (the default of the compiler, the linter and the language server;
     * --messages nd gives the real texts instead). docs/tools/message-codes.md lists them. */
    const char *modern; /* the one-line text, <...> for the words of the real text in order */
    const char *bare;   /* the text when a word put in is empty; "" = the entry has no <...> */
    const char *help;   /* how to fix it, <...> as in modern; "" when nothing is known  */
} planc_message;

/**
     * @brief Gives the whole table of messages.
     *
     * @param count Out, may be NULL: the number of entries.
     * @return The first entry; the table is static and is never freed.
     */
const planc_message *planc_messages(size_t *count);

/**
     * @brief Finds the entry of a message id.
     *
     * @param id The message id.
     * @return The entry, or NULL when the table lacks it.
     */
const planc_message *planc_message_of(planc_diag_id id);

/**
     * @brief Gives the words of the real text in front of the name it puts in.
     *
     * The form up to its first quote with a <...> in it (ILLEGAL DATA TYPE "<text>" gives
     * ILLEGAL DATA TYPE). Empty when the entry is missing or its form is a remark in
     * brackets.
     *
     * @param id  The message id.
     * @param buf Out: the text, always ended with a NUL when n is not 0.
     * @param n   Size of buf; a longer text is cut.
     */
void planc_message_head(planc_diag_id id, char *buf, size_t n);

/**
     * @brief Gives the whole real text of an id whose form has no <...> in it.
     *
     * For example ILLEGAL CHARACTER; the form itself for the others.
     *
     * @param id The message id.
     * @return The text, "" when the entry is missing; static, never freed.
     */
const char *planc_message_text(planc_diag_id id);

/**
     * @brief Gives the text of an id for the target machine.
     *
     * @param id      The message id.
     * @param machine 100 for the ND-100: the F form is returned when the entry has one.
     * @return The text, as planc_message_text() when there is no form for the machine.
     */
const char *planc_message_text_for(planc_diag_id id, int machine);

/**
     * @brief Makes the real text of an id with words put in for its <...>.
     *
     * NOT PREVIOUSLY DECLARED "<name>" with w1 "X" gives NOT PREVIOUSLY DECLARED "X". The first
     * <...> of the form takes w1, the second w2 (EXPECTS "<x>" ILLEGAL SYNTAX "<text>"). Empty
     * when the entry is missing or its form is a remark in brackets.
     *
     * @param id  The message id.
     * @param buf Out: the text, always ended with a NUL when n is not 0; a longer text is cut
     *            as snprintf cuts it.
     * @param n   Size of buf.
     * @param cut Each word is cut to this many characters; 0 keeps the whole word.
     * @param w1  The word for the first <...>; NULL leaves the <...> as it stands.
     * @param w2  The word for the second <...>, or NULL.
     */
void planc_message_put(planc_diag_id id, char *buf, size_t n, size_t cut, const char *w1,
                       const char *w2);

/**
     * @brief Gives planc_message_head() as a string, for printf.
     *
     * @param id The message id.
     * @return The text in one of eight buffers used in turn: valid until eight more calls
     *         have been made. Not safe for use from several threads.
     */
const char *planc_message_head_str(planc_diag_id id);

/* ---- modern messages (src/planc/fe/messages.c) ------------------------------------- */

/* Which texts the tools print: the modern ones (default) or the real compiler's own. */
typedef enum
{
    PLANC_MESSAGES_MODERN = 0,
    PLANC_MESSAGES_ND = 1
} planc_message_style;

/**
 * @brief Reads "modern" or "nd" (the value of --messages and of the language server setting).
 *
 * @param s   The word.
 * @param out Out: the style.
 * @return 1 when the word is one of the two; 0 otherwise.
 */
int planc_message_style_of(const char *s, planc_message_style *out);

/**
 * @brief Gives the code a message is shown with: C and three digits for an id with the real
 * compiler's text, F and four digits for one of ours, as planc --lint has always printed it.
 *
 * @param id            The message id.
 * @param from_compiler planc_diag.from_compiler.
 * @param buf           Out: the code; at least 12 bytes.
 * @param n             Size of buf.
 */
void planc_message_code(planc_diag_id id, int from_compiler, char *buf, size_t n);

/**
 * @brief Finds the entry for a code as the user types it: C004, F1003 or PLANC004.
 *
 * @param code The code.
 * @return The entry, or NULL.
 */
const planc_message *planc_message_by_code(const char *code);

/**
 * @brief Makes the modern one-line text of a message from its real text.
 *
 * The words the real text puts in are read back from it against the entry's form and put
 * into the modern text. A real text that does not fit the form (a text of ours, or a
 * message whose form is a remark in brackets) is given unchanged.
 *
 * @param id   The message id.
 * @param text The real text (planc_diag.text).
 * @param buf  Out: the text, ended with a NUL.
 * @param n    Size of buf.
 */
void planc_message_modern(planc_diag_id id, const char *text, char *buf, size_t n);

/**
 * @brief Makes the help line of a message ("" when none is known).
 *
 * @param id       The message id.
 * @param text     The real text.
 * @param line     The source line the message is on, or NULL.
 * @param line_len Its length in bytes.
 * @param buf      Out: the help, ended with a NUL; "" when there is none.
 * @param n        Size of buf.
 */
void planc_message_help(planc_diag_id id, const char *text, const char *line, size_t line_len,
                        char *buf, size_t n);

/* One message as the knock-on filter sees it. */
typedef struct
{
    const char *file;
    uint32_t line;
    planc_severity severity;
    planc_diag_id id;
    const char *text; /* the real text */
    int front_end;    /* 0: a lint rule of ours, never dropped */
    uint32_t part;    /* planc_line_part(): which statement of the line; 0 without the source */
    uint32_t seq;     /* the order the compiler gave the message in ("first" and "earlier"
                         below mean this order, not the order of v) */
} planc_msg_ref;

/**
 * @brief Which statement of a source line a column is in: the number of ";" in front of it
 * (statements on one line are parted by ";", as in "1 =: a ; 2 =: b", probe LEX08). A ";"
 * inside '...' is not counted.
 *
 * @param line   The source line, or NULL (gives 0).
 * @param len    Its length.
 * @param column The column, 1-based.
 * @return The number of the statement, 0 for the first.
 */
uint32_t planc_line_part(const char *line, size_t len, uint32_t column);

/**
 * @brief Marks the messages the modern mode does not show, because an earlier message of
 * the same mistake is shown (the rules: docs/tools/message-codes.md, "Knock-on messages").
 *
 * @param v    The messages, in the order they are printed.
 * @param n    Their number.
 * @param drop Out: n bytes, 1 for a message that is not shown.
 */
void planc_messages_knock_on(const planc_msg_ref *v, size_t n, unsigned char *drop);

/* ---- analysis ---------------------------------------------------------------------- */

typedef struct planc_result planc_result;

typedef struct
{
    int keep_comments;  /* 1: PLANC_TOK_COMMENT tokens are put in the token list */
    int lexer_only;     /* 1: stop after the lexer (tokens for colouring, lexer tests) */
    int target_machine; /* what $TARGET-MACHINE gives: 100, 500 or 68000; 0 means 500 */
    int data_layout;    /* the machine whose sizes data is laid out with: 500 or 100; 0
                            means 500. Apart from target_machine on purpose: a tool that
                            only wants to see what a source written for the ND-100 says
                            (the linter, the corpus test) sets target_machine alone and
                            keeps the ND-500 sizes it always had. The compiler driver sets
                            both for --target 100. The table is in layout.inc. */
    /* Called for $INCLUDE with the file name as written (for example "(TCP-IP)SLIB:IMPT"
     * or "SCREEN"; the default file type is SYMB, RM 10695). Returns a source made with
     * planc_source_from_buffer, which the library then owns, or NULL if there is no such
     * file. May be NULL: every $INCLUDE is then an error. */
    planc_source *(*include)(void *user, const char *name);
    void *include_user;
    /* 0: every message is reported. Any other value: nothing more is reported - no
     * error, no warning - from where PLANC-500 G leaves the compile, which is when an
     * error chain after malformed tokens goes past the module's error catcher (in a
     * routine body the fourth ILLEGAL CHARACTER in a row, probes LEX48, LEX65, LEX66; at
     * module level it never happens, LEX71; with good statements between the errors
     * nothing is cut, LEX69; docs/measurements/recovery-2026-10-15.md). A switch, not a
     * count: the name is older than the reading of the real compiler. The compiler driver
     * sets it; a linter or an editor leaves it 0. With lexer_only it does nothing. */
    int max_chained_illegal_characters;
    /* Internal, for plan K3: run the real compiler's statement order check (src/planc/fe/order.c)
     * beside the parser at every module-level and routine-body statement and report each place
     * where it and the parser disagree about "MISPLACED STATEMENT" as a message of ours
     * (PLANC_D_ORDER_SHADOW). It changes nothing else. planc --order-shadow sets it. */
    int order_shadow;
} planc_options;

/**
     * @brief Runs every phase that exists so far on the source.
     *
     * Today: reader, lexer, parser and binder. Never stops early on errors.
     *
     * @param src The source; it must stay alive until planc_free() of the result.
     * @param opt The options, or NULL for all defaults.
     * @return The result, to be freed with planc_free(). Never NULL: when memory runs out
     *         the library ends the program.
     */
planc_result *planc_analyse(const planc_source *src, const planc_options *opt);

/**
     * @brief Gives the tokens of the source, with those of $INCLUDE files and macro calls.
     *
     * @param res   The result of planc_analyse().
     * @param count Out, may be NULL: the number of tokens.
     * @return The first token; owned by the result.
     */
const planc_token *planc_tokens(const planc_result *res, size_t *count);

/* The name of a file of the analysis, by its number as in planc_token.file: 0 the source
 * given to planc_analyse, 1.. each $INCLUDE file under the name the include function gave
 * it (the host path, for tool_include in src/planc/lint/tool_files.c). The text of a macro
 * call has a number of its own too but is no file: NULL for it, and for a number that is
 * not used. The same $INCLUDE file read twice has two numbers and the same name. */
/**
     * @brief Gives the name of a file of the analysis (rules in the text above).
     *
     * @param res  The result of planc_analyse().
     * @param file File number, as in planc_token.
     * @return The name, owned by the result; NULL for macro text or an unused number.
     */
const char *planc_file_name(const planc_result *res, uint16_t file);

/**
     * @brief Gives the messages of the analysis, in the order the real compiler prints them.
     *
     * @param res   The result of planc_analyse().
     * @param count Out, may be NULL: the number of messages.
     * @return The first message; owned by the result.
     */
const planc_diag *planc_diagnostics(const planc_result *res, size_t *count);

/**
     * @brief Frees a result and everything it handed out.
     *
     * @param res The result, or NULL (then nothing happens).
     */
void planc_free(planc_result *res);

/* ---- the syntax tree ---------------------------------------------------------------- */

/* THE SYNTAX TREE the parser builds (docs/frontend-design.md 7, planc_root; what each node
 * holds and which parser routine makes it: docs/algorithms.md section 5). An abstract
 * syntax tree: no node for a bracket, a comma, THEN or ENDIF; those stay in the token list.
 * A node is owned by the result and freed by planc_free(). A file with errors gives a tree
 * too: where the parser met a fault it put a PLANC_NODE_ERROR node, or left the part out.
 * The kinds are in the same order as node_kind in fe_internal.h (checked there). */
typedef enum
{
    PLANC_NODE_ERROR,
    PLANC_NODE_FILE,
    PLANC_NODE_MODULE,
    PLANC_NODE_ROUTINE,
    PLANC_NODE_PROGRAM,
    PLANC_NODE_DECL,
    PLANC_NODE_TYPEDEF,
    PLANC_NODE_CONSTDEF,
    PLANC_NODE_IMPORT,
    PLANC_NODE_EXPORT,
    PLANC_NODE_DIRECTIVE,
    PLANC_NODE_IF,
    PLANC_NODE_CASE,
    PLANC_NODE_INCASE,
    PLANC_NODE_FOR,
    PLANC_NODE_DO,
    PLANC_NODE_WHILE,
    PLANC_NODE_ON,
    PLANC_NODE_GO,
    PLANC_NODE_ASSERT,
    PLANC_NODE_RETURN,
    PLANC_NODE_ERRETURN,
    PLANC_NODE_LABELLED,
    PLANC_NODE_USING,
    PLANC_NODE_BLOCK,
    PLANC_NODE_EXPR,
    PLANC_NODE_INT,
    PLANC_NODE_REAL,
    PLANC_NODE_CHAR,
    PLANC_NODE_STRING,
    PLANC_NODE_BOOL,
    PLANC_NODE_NIL,
    PLANC_NODE_NAME,
    PLANC_NODE_INVALUE,
    PLANC_NODE_ERRCODE,
    PLANC_NODE_BINARY,
    PLANC_NODE_UNARY,
    PLANC_NODE_STORE,
    PLANC_NODE_CHANGE,
    PLANC_NODE_CALL,
    PLANC_NODE_INDEX,
    PLANC_NODE_FIELD,
    PLANC_NODE_TYPE,
    PLANC_NODE_RANGE,
    PLANC_NODE_LIST,
    PLANC_NODE_KIND_COUNT
} planc_node_kind;

typedef struct planc_node planc_node;

/**
     * @brief Gives the top of the syntax tree: a PLANC_NODE_FILE node.
     *
     * @param res The result of planc_analyse().
     * @return The node; NULL with planc_options.lexer_only (no parser ran).
     */
const planc_node *planc_root(const planc_result *res);

/**
     * @brief Gives the kind of a node.
     *
     * @param n The node.
     * @return Its kind.
     */
planc_node_kind planc_node_get_kind(const planc_node *n);

/**
     * @brief Gives the name of a node kind ("FILE", "BINARY", ...).
     *
     * @param kind The kind.
     * @return The name; "" for an unknown value. Static, never freed.
     */
const char *planc_node_kind_name(planc_node_kind kind);

/**
     * @brief Gives the token a node starts at, an index into planc_tokens().
     *
     * @param n The node.
     * @return The index; below the count planc_tokens() gives.
     */
uint32_t planc_node_token(const planc_node *n);

/**
     * @brief Gives the operator of a PLANC_NODE_BINARY or PLANC_NODE_UNARY node.
     *
     * @param n The node.
     * @return The operator; 0 for any other kind of node.
     */
planc_op planc_node_op(const planc_node *n);

/**
     * @brief Gives how many child nodes a node has.
     *
     * @param n The node.
     * @return The number of children.
     */
size_t planc_node_kid_count(const planc_node *n);

/**
     * @brief Gives one child node, in the order the parser hung them on.
     *
     * @param n     The node.
     * @param index From 0.
     * @return The child; NULL when index is not below planc_node_kid_count(). Never NULL
     *         otherwise.
     */
const planc_node *planc_node_kid(const planc_node *n, size_t index);

/* What the walk callback returns. */
typedef enum
{
    PLANC_WALK_ON,        /* go on, into the children of this node */
    PLANC_WALK_SKIP_KIDS, /* go on, but not into the children of this node */
    PLANC_WALK_STOP       /* end the walk now */
} planc_walk_answer;

/* Called once for every node the walk reaches. `depth` is 0 for the root. */
typedef planc_walk_answer (*planc_walk_fn)(const planc_node *n, uint32_t depth, void *ctx);

/**
     * @brief Walks the syntax tree depth first, a node before its children, children in order.
     *
     * The walk keeps its own stack on the heap, so a deep tree does not use up the C stack.
     *
     * @param res The result of planc_analyse().
     * @param fn  Called for every node reached.
     * @param ctx Handed to fn.
     * @return The number of nodes fn was called for; 0 when there is no tree.
     */
size_t planc_walk(const planc_result *res, planc_walk_fn fn, void *ctx);

/* Where the data-elements declared at the outer level of the modules lie, for the ND-500
 * (sizes and alignment as measured from PLANC-500 G, docs/be-nd500/code-patterns.md
 * section 1). In declaration order. */
typedef struct
{
    const char *name; /* upper case */
    uint32_t offset;  /* from the start of the module's data area */
    uint32_t size;    /* bytes */
} planc_data_info;

/**
     * @brief Counts the data-elements declared at the outer level of the modules.
     *
     * @param res The result of planc_analyse().
     * @return The number of data-elements.
     */
size_t planc_data_count(const planc_result *res);

/**
     * @brief Gives one data-element of the outer level.
     *
     * @param res   The result of planc_analyse().
     * @param index Position in declaration order, below planc_data_count().
     * @param out   Out: name, offset and size.
     * @return 1 on success; 0 when index is out of range.
     */
int planc_data_get(const planc_result *res, size_t index, planc_data_info *out);

/* FOR TESTS OF THE LAYOUT (tests/unit/test_layout.c): where ONE COMPONENT of a record
 * lies, and where one element of a row of bits lies. Nothing else uses them.
 *
 * planc_component_get: `data` is the name of a data-element of the outer level whose
 * type is a record, `component` the name of a component of that record (both upper
 * case). Returns 0 if there is no such data-element or component.
 *   placed      0: the front end gave the component no place (an equivalence the real
 *               compiler itself places wrongly, BUGS.md A18); the other fields are then
 *               not to be read
 *   bit_width   0: the component is whole bytes - `size` bytes at `offset` from the
 *               start of the record.
 *               else: it is `bit_width` bits of the PACK WORD that starts at `offset`
 *               (4 bytes on the ND-500, 2 on the ND-100); `bit_first` is the number of
 *               its LOWEST bit counted from the bottom bit of that word - the numbers
 *               the ND-500 instructions GETBF and PUTBF take (src/planc/fe/layout.inc,
 *               layout_record).
 *
 * planc_bit_element_get: `data` is a BOOLEAN ARRAY PACKED (BITS) of the outer level.
 * Gives the byte element `index` lies in, counted from the start of the array, and its
 * bit counted from the TOP of that byte (0 to 7). Returns 0 if there is no such array or
 * the index is outside its bounds. */
typedef struct
{
    int placed;
    uint32_t offset;
    uint32_t size;
    unsigned bit_width;
    unsigned bit_first;
} planc_component_info;

/**
     * @brief Gives where one component of a record lies (for tests of the layout).
     *
     * @param res       The result of planc_analyse().
     * @param data      Name of an outer-level data-element of record type, upper case.
     * @param component Name of a component of that record, upper case.
     * @param out       Out: the place, see the text above.
     * @return 1 on success; 0 when there is no such data-element or component.
     */
int planc_component_get(const planc_result *res, const char *data, const char *component,
                        planc_component_info *out);

/**
     * @brief Gives where one element of a BOOLEAN ARRAY PACKED lies (for tests of the layout).
     *
     * @param res   The result of planc_analyse().
     * @param data  Name of an outer-level BOOLEAN ARRAY PACKED (BITS), upper case.
     * @param index Index of the element.
     * @param byte  Out: the byte the element lies in, counted from the start of the array.
     * @param bit   Out: the bit counted from the top of that byte, 0 to 7.
     * @return 1 on success; 0 when there is no such array or the index is outside its bounds.
     */
int planc_bit_element_get(const planc_result *res, const char *data, int32_t index, uint32_t *byte,
                          unsigned *bit);

/* ---- symbols ----------------------------------------------------------------------- */

/* What the declarations of a source are, for an editor: the outline, hover, go to
 * definition. Specified in docs/tools/needed-from-front-end.md. Everything handed out is
 * owned by the result and freed by planc_free. With lexer_only there are no symbols. */
typedef enum
{
    PLANC_SYM_MODULE,
    PLANC_SYM_ROUTINE,
    PLANC_SYM_PROGRAM,
    PLANC_SYM_DATA,
    PLANC_SYM_CONSTANT,
    PLANC_SYM_TYPE,
    PLANC_SYM_PARAMETER,
    PLANC_SYM_FIELD,
    PLANC_SYM_LABEL,
    PLANC_SYM_ENUM_VALUE,
    PLANC_SYM_MACRO
} planc_symbol_kind;

typedef struct
{
    planc_symbol_kind kind;
    const char *name;      /* as written in the declaration: not upper-cased, not cut
                                to ten characters. A MACRO: upper case, cut to ten (the
                                name is read out of the $MACRO line, not from a token)   */
    const char *alias;     /* the ALIAS text - of the declaration, or of the EXPORT that
                                names it - or NULL                                       */
    const char *type_text; /* the declaration without its body, as source text on one
                                line, for hover: "ROUTINE VOID,INTEGER (INTEGER) : f(n)",
                                "INTEGER ARRAY : stack(0:200)". A parameter and an
                                enumeration value: the heading or the TYPE statement
                                they stand in                                            */
    const char *file_name; /* name of the source the declaration is in (as
                                planc_diag.file)                                         */
    uint16_t file;         /* as planc_token.file                                      */
    /* The name inside its declaration. A MACRO: the $MACRO command. */
    uint32_t name_offset;
    uint32_t name_length;
    uint32_t name_line;
    uint32_t name_column;
    /* The whole declaration: the statement it stands in. For a module, routine or
     * program with a body: from the first token of the heading to the end of ENDMODULE /
     * ENDROUTINE; length is 0 if the end is missing. A parameter and an enumeration
     * value: the name alone. */
    uint32_t decl_offset;
    uint32_t decl_length;
    uint32_t decl_line;
    uint32_t decl_column;
    int32_t parent;  /* index of the module, routine or TYPE it is declared in
                                (a component of a record type that has a name, a value
                                of an enumeration type that has a name: that TYPE), or
                                -1 at the outer level                                    */
    int predeclared; /* 1: this entry is a "?" predeclaration                    */
    int imported;    /* 1: declared by IMPORT                                    */
    int exported;    /* 1: named in an EXPORT of its module                      */
    int from_macro;  /* 1: the declaration was made by the text of a macro call.
                                `file` is then no source file; file_name is the name of
                                the file the call stands in, the lines and columns are
                                those of the CALL, and the offsets are places in the
                                text the call stands for, not in a source file           */
} planc_symbol_info;

/* Every declaration that was compiled (not the ones in text skipped by $IF), in the
 * order the compiler read them. */
/**
     * @brief Counts the declarations that were compiled.
     *
     * @param res The result of planc_analyse().
     * @return The number of declarations.
     */
size_t planc_symbol_count(const planc_result *res);

/**
     * @brief Gives one declaration.
     *
     * @param res   The result of planc_analyse().
     * @param index Position in reading order, below planc_symbol_count().
     * @param out   Out: a copy of the declaration; the strings in it are owned by the result.
     * @return 1 on success; 0 when index is out of range.
     */
int planc_symbol_get(const planc_result *res, size_t index, planc_symbol_info *out);

/* The declaration the name at this place is bound to: the index for planc_symbol_get,
 * or -1 if there is no name there or it is bound to nothing that has a declaration in
 * the source (a standard routine, a name that is not declared). `file` and `offset` are
 * as in planc_token. At the name inside a declaration the answer is that declaration; a
 * name that was predeclared with "?" gives its real declaration once that has come. */
/**
     * @brief Finds the declaration the name at a place is bound to (rules in the text above).
     *
     * @param res    The result of planc_analyse().
     * @param file   File number, as in planc_token.
     * @param offset Byte offset in that file, as in planc_token.
     * @return The index for planc_symbol_get(); -1 when there is no name at the place or it
     *         is bound to nothing that has a declaration in the source.
     */
int32_t planc_symbol_at(const planc_result *res, uint16_t file, uint32_t offset);

/* RECORD COMPONENTS, for completion in an editor. A record type is RECORD, component
 * declarations, ENDRECORD (RM 5160-5179); a component is named behind the record and "."
 * (RM 5343), "a.b.c" when it is itself a record (RM 5355, 5396), and the left side may be
 * a record pointer, followed without a mark (RM 5343-5349). Inside USING ... ENDUSING the
 * components of each item are named alone (RM 6723-6819).
 *
 * planc_record_components: `index` is a declaration (planc_symbol_get) - a data-element,
 * parameter, component, constant or TYPE. If its type is a record, or a pointer to one,
 * or an array of them (through any number of POINTER and ARRAY steps), gives the
 * components of that record as indexes for planc_symbol_get, in the order of the record
 * (a variant: the base record's first, RM 5267-5290). 0 for anything else.
 *
 * planc_using_components: the components that can be named alone at this place because
 * of the USING blocks around it (between the end of the item list and the word that
 * closes the block), for every item that is a record or a record pointer. The outer
 * USING comes first, the items of one USING in the order written, so where two have a
 * component of the same name the LATER entry is the one a plain name means (RM 6787-6815).
 * `file` and `offset` are as in planc_token.
 *
 * Both give the number of indexes there are and write at most `cap` of them to `out`
 * (`out` may be NULL when `cap` is 0). */
/**
     * @brief Gives the components of the record a declaration's type is (rules above).
     *
     * @param res   The result of planc_analyse().
     * @param index Index of the declaration, below planc_symbol_count().
     * @param out   Out: indexes for planc_symbol_get(), at most cap of them.
     * @param cap   Room in out.
     * @return The number of components; 0 when the type is no record.
     */
size_t planc_record_components(const planc_result *res, size_t index, int32_t *out, size_t cap);

/**
     * @brief Gives the components named alone at a place because of USING (rules above).
     *
     * @param res    The result of planc_analyse().
     * @param file   File number, as in planc_token.
     * @param offset Byte offset in that file, as in planc_token.
     * @param out    Out: indexes for planc_symbol_get(), at most cap of them.
     * @param cap    Room in out.
     * @return The number of components; 0 when no USING holds the place.
     */
size_t planc_using_components(const planc_result *res, uint16_t file, uint32_t offset, int32_t *out,
                              size_t cap);

/**
     * @brief Gives the spelling of a reserved word.
     *
     * @param kw The keyword.
     * @return The word in upper case; "" for an unknown value. Static, never freed.
     */
const char *planc_keyword_name(planc_keyword kw);

/**
     * @brief Gives the spelling of an operator.
     *
     * @param op The operator.
     * @return The spelling; "" for an unknown value. Static, never freed.
     */
const char *planc_op_name(planc_op op);

/**
     * @brief Gives a compiler command of the lexer's table ($IF, $INCLUDE, ...).
     *
     * @param index   Position in the table, from 0.
     * @param not_on  Out, may be NULL: the target machine the command is not known on (100 or
     *                500), or 0.
     * @return The command in full and without the "$"; NULL past the end of the table.
     *         Static, never freed.
     */
const char *planc_command_name(size_t index, int *not_on);

/**
     * @brief Gives the words of the language as JSON.
     *
     * Made from the tables the front end itself uses: the reserved words, the operators
     * (punctuation and words) and the compiler commands (src/planc/fe/grammar.c). The output of
     * "planc --grammar"; the colouring grammar of the editor is generated from it
     * (vscode/scripts/gen-grammar.js).
     *
     * @return The text, to be freed with free() by the caller; NULL when memory runs out.
     */
char *planc_grammar_json(void);

#ifdef __cplusplus
}
#endif
#endif /* PLANC_H */
