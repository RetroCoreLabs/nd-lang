/*
 * stmt.c - the statement table of PLANC-500 G (nd500/planc-500-g00.asm 08009344), see stmt.h.
 * Every row is a line of docs/measurements/frontend-map-2026-10-15.md part 1 section 1.
 */
#include "stmt.h"
#include "order.h"
#include "planc.h"

#include <string.h>

/* size exemption: opcode table - one switch over the statement kind, each case two or three
 * lines, one case per row of the table in the measurement file */
fe_route fe_statement_route(int kind)
{
    fe_route r = {FE_ROUTE_ILLEGAL_SYNTAX, 0};

    switch (kind)
    {
    case 0x01:
    case 0x03:
    case 0x0F:
    case 0x10:
    case 0x12:
        r.route = FE_ROUTE_EXPR_OR_DECL; /* 0800469A */
        break;
    case 0x02:
    case 0x04:
    case 0x07:
    case 0x30:
    case 0x36:
    case 0x3C:
    case 0x3E:
    case 0x3F:
    case 0x42:
    case 0x43:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x54:
    case 0x55:
        r.route = FE_ROUTE_EXPRESSION; /* 080046D2 */
        break;
    case 0x11:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08007B95;
        break; /* INISTACK */
    case 0x13:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08005F2E;
        break; /* TYPE */
    case 0x14:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x0800614B;
        break; /* CONSTANT */
    case 0x15:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08005B13;
        break; /* IMPORT */
    case 0x16:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08005D6C;
        break; /* EXPORT */
    case 0x17:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x0800960E;
        break; /* IF */
    case 0x1C:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009752;
        break; /* CASE */
    case 0x1F:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009B27;
        break; /* FOR */
    case 0x20:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009C66;
        break; /* DO */
    case 0x25:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009D1F;
        break; /* WHILE */
    case 0x26:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009FCA;
        break; /* GO */
    case 0x27:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x0800A029;
        break; /* ASSERT */
    case 0x28:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x0800A060;
        break; /* ON */
    case FE_KIND_MODULE:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08005169;
        break;
    case FE_KIND_ENDMODULE:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x080053FF;
        break;
    case FE_KIND_ENDRECORD:
        r.route = FE_ROUTE_RETURN;
        break;
    case FE_KIND_ENDROUTINE:
        r.route = FE_ROUTE_TARGET_RETURN;
        r.target = 0x08007863;
        break;
    case 0x2F:
        r.route = FE_ROUTE_GO_ON; /* the `;` */
        break;
    case 0x37:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x0801C462;
        break;
    case 0x56:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009D5C;
        break; /* USING */
    case 0x57:
        r.route = FE_ROUTE_TARGET;
        r.target = 0x08009F28;
        break; /* ENDUSING */
    default:
        break; /* ILLEGAL SYNTAX, 08004848 */
    }
    return r;
}

/* The table at 080094E4, word by word (nd500/planc-500-g00.dom). After a statement the list
 * reads symbols while they are `;` (08004A24 to 08004A37), puts the next one back and goes
 * round again (08004A47 to 080048B7). */
/* size exemption: opcode table - one switch over the statement kind, one case per word */
fe_inner fe_inner_route(int kind)
{
    fe_inner r = {FE_INNER_END, 0}; /* 080049F2: every kind not named below */
    fe_route outer;

    switch (kind)
    {
    case 0x01:
    case 0x02:
    case 0x03:
    case 0x04:
    case 0x07:
    case 0x10:
    case 0x30:
    case 0x36:
    case 0x3C:
    case 0x3E:
    case 0x3F:
    case 0x42:
    case 0x43:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x54:
    case 0x55:
        r.route = FE_INNER_EXPRESSION;
        break;
    case 0x2F:
        r.route = FE_INNER_GO_ON;
        break;
    case FE_KIND_ENDROUTINE:
        r.route = FE_INNER_ENDROUTINE;
        break;
    case 0x17: /* IF, stub 080048F6 */
    case 0x1C: /* CASE, 08004907 */
    case 0x1F: /* FOR, 08004918 */
    case 0x20: /* DO, 08004929 */
    case 0x25: /* WHILE, 0800493A */
    case 0x26: /* GO, 0800494B */
    case 0x27: /* ASSERT, 0800495C */
    case 0x28: /* ON, 0800496D */
    case 0x37: /* 0800497E */
    case 0x56: /* USING, 08004994 */
    case 0x57: /* ENDUSING, 080049A5 */
        outer = fe_statement_route(kind);
        r.route = FE_INNER_TARGET;
        r.target = outer.target;
        break;
    default:
        break;
    }
    return r;
}

/* The operand-start table at 0800A55C, word by word (nd500/planc-500-g00.dom). */
/* size exemption: opcode table - one switch over the symbol kind, one case per word */
unsigned fe_operand_start(int kind)
{
    switch (kind)
    {
    case 0x02:
    case 0x03:
    case 0x04:
    case 0x07:
    case 0x10:
    case 0x36:
    case 0x3C:
    case 0x3F:
        return 0x0800E63B; /* the general operand */
    case 0x30:
        return 0x0800E475; /* "(" */
    case 0x3E:
        return 0x0800E8EB; /* ADDR */
    case 0x42:
    case 0x43:
        return 0x0800E9F0; /* MININDEX, MAXINDEX */
    case 0x47:
    case 0x48:
        return 0x0800EC68; /* SIZE, BIT_SIZE */
    case 0x49:
        return 0x0800EB0E; /* BIT_POSITION */
    case 0x4A:
        return 0x0800EF74; /* NEW */
    case 0x54:
    case 0x55:
        return 0x0800E4A4; /* "++", "--" */
    default:
        return FE_OPERAND_ILLEGAL_SYNTAX;
    }
}

/* The entries read: the kind word of the symbol entry, low byte the kind.
 * PLANC-500 G (nd500/planc-500-g00.dom, entry address of the kind word, name 6 bytes after it):
 *   TYPEOF 0x00001910 at 080141A0, USING 0x00001956 at 080145EC, ENDUSING 0x00001957 at 0801461E.
 * PLANC-100 F (nd100/PLANC-100-F00.PROG, byte offset in the file of the kind word):
 *   TYPEOF 0x1110 at 163340 (kind 10 as in G). F has no entry for USING or ENDUSING: they are
 *   plain names there (probes FUSE01-FUSE06, FKW38, FKW39 in tests/oracle100-fe). */
int fe_predeclared_kind(const char *name, int target_machine)
{
    if (strcmp(name, "TYPEOF") == 0)
    {
        return FE_KIND_TYPEOF;
    }
    if (target_machine == 100)
    {
        return 0;
    }
    if (strcmp(name, "USING") == 0)
    {
        return FE_KIND_USING;
    }
    if (strcmp(name, "ENDUSING") == 0)
    {
        return FE_KIND_ENDUSING;
    }
    return 0;
}

/* The operator entries of PLANC-500 G (nd500/planc-500-g00.dom), kind word and address of the
 * first entry with the spelling, low byte the kind, top nibble the class:
 *   ":" 0xB0001833 at 08014934, ":=" 0x00001938 at 08014994, "=:" 0xB0001839 at 080149C6,
 *   ":=:" 0xB000183A at 080149F6, "++" 0xB0001854 at 08014CC6, "--" 0xB0001855 at 08014CF6,
 *   "?" 0x00001932 at 08014902, "=" 0xB000183B at 08015D46 (a kind 04 entry follows at
 *   08015E06; the store finds the first one: probe dcl/STQ09).
 *   Kind 04 class B (operator words, one entry per operand type): "**" 08014E76, "+" 08014F36,
 *   "-" 08015026, "*" 08015116, "/" 08015206, MOD 080152F6, ABS 08015386, AND 080154A6,
 *   OR 08015596, XOR 08015686, NOT 08015776, SHIFT 08015866, ">" 080159E6, "<" 08015B96,
 *   ">=" 08015F26, "<=" 080160D6, "><" 08016286, IN 08016466.
 * A run that is no operator ("[") is kind 01, as an unknown name (shadow_kind in parse.c). */
/* size exemption: opcode table - one switch over the operator, one case per entry read */
int fe_operator_kind(int op)
{
    switch (op)
    {
    case PLANC_OP_UNKNOWN:
        return 0x01;
    case PLANC_OP_QUESTION:
        return 0x32;
    case PLANC_OP_COLON:
        return 0x33;
    case PLANC_OP_INIT:
        return 0x38;
    case PLANC_OP_STORE:
        return 0x39;
    case PLANC_OP_CHANGE:
        return 0x3A;
    case PLANC_OP_EQ:
        return 0x3B;
    case PLANC_OP_PLUSPLUS:
        return 0x54;
    case PLANC_OP_MINUSMINUS:
        return 0x55;
    case PLANC_OP_PLUS:
    case PLANC_OP_MINUS:
    case PLANC_OP_STAR:
    case PLANC_OP_SLASH:
    case PLANC_OP_POWER:
    case PLANC_OP_NE:
    case PLANC_OP_GT:
    case PLANC_OP_LT:
    case PLANC_OP_GE:
    case PLANC_OP_LE:
    case PLANC_OP_ABS:
    case PLANC_OP_MOD:
    case PLANC_OP_SHIFT:
    case PLANC_OP_AND:
    case PLANC_OP_OR:
    case PLANC_OP_XOR:
    case PLANC_OP_NOT:
    case PLANC_OP_IN:
        return 0x04;
    default:
        return 0;
    }
}

/* The words of the operator entries listed above fe_operator_kind (kind 04 class B in
 * PLANC-500 G: MOD 080152F6, ABS 08015386, AND 080154A6, OR 08015596, XOR 08015686,
 * NOT 08015776, SHIFT 08015866, IN 08016466). The lexer gives them to the parser as names
 * (probe LEX58) and the parser enters them as predeclared words (predeclare, parse.c); this
 * gives the operator back for such a word. PLANC-100 F: its entries are not read; the store
 * probes dcl/K4P32-K4P37 give the same messages there as on G. */
int fe_word_operator(const char *key)
{
    int op;
    for (op = PLANC_OP_ABS; op <= PLANC_OP_IN; op++)
    {
        if (strcmp(key, planc_op_name((planc_op)op)) == 0)
        {
            return op;
        }
    }
    return 0;
}
