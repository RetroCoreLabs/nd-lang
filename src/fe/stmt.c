/*
 * stmt.c - the statement table of PLANC-500 G (nd500/planc-500-g00.asm 08009344), see stmt.h.
 * Every row is a line of docs/measurements/frontend-map-2026-10-15.md part 1 section 1.
 */
#include "stmt.h"
#include "order.h"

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
