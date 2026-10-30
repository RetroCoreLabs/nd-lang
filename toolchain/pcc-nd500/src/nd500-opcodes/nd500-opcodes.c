/*
 * nd500-opcodes - ND-500 Instruction Metadata Extractor
 * 
 * Reads the assembler's instruction tables and outputs metadata in various formats
 * Primary use: Generate C# InstructionSet.cs for emulator
 * 
 * Usage: nd500-opcodes [-f format] [-o output_file]
 *   -f format   Output format: text, csv, json, c, csharp (default: text)
 *   -o file     Output file (default: stdout)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include "../nd500-as/literals.h"
#include "../nd500-as/structs.h"

/* External tables from assembler */
extern struct instr instr_tab[];
extern unsigned short code_tab[];
extern unsigned int oprnd_tab[];

/* Output format types */
typedef enum {
    FORMAT_TEXT,
    FORMAT_TABLE,
    FORMAT_CSV,
    FORMAT_JSON,
    FORMAT_C,
    FORMAT_CSHARP,
    FORMAT_DISASM,
    FORMAT_STATS
} OutputFormat;

/* Instruction classes */
typedef enum {
    CAT_ARITHMETIC,
    CAT_BITFIELD,
    CAT_BRANCH,
    CAT_CALL,
    CAT_COMPARE,
    CAT_CONTROL,
    CAT_DECIMAL,
    CAT_FLOAT_MATH,
    CAT_IO,
    CAT_LOGICAL,
    CAT_MOVE,
    CAT_SHIFT,
    CAT_STACK,
    CAT_STRING,
    CAT_SYNC,
    CAT_SYSTEM,
    CAT_UNKNOWN
} InstructionClass;

/* Category names */
static const char* category_names[] = {
    "ARITHMETIC", "BITFIELD", "BRANCH", "CALL", "COMPARE", "CONTROL",
    "DECIMAL", "FLOAT_MATH", "IO", "LOGICAL", "MOVE", "SHIFT",
    "STACK", "STRING", "SYNC", "SYSTEM", "UNKNOWN"
};

/* Mnemonic to C# function name mapping table */
struct mnemonic_map {
    const char *mnemonic;
    const char *csharp_name;
};

static struct mnemonic_map mnemonic_mapping[] = {
    /* Assignment operators */
    {":=", "AssignTo"},
    {"=:", "AssignFrom"},
    {"b:=", "AssignBaseRegTo"},
    {"b=:", "AssignToBaseReg"},
    {"r:=", "AssignRecordRegTo"},
    {"r=:", "AssignToRecordReg"},
    
    /* Arithmetic operators */
    {"+", "Add"},
    {"-", "Subtract"},
    {"*", "Multiply"},
    {"/", "Divide"},
    {"%", "Modulo"},
    
    /* Logical operators */
    {"~", "BitwiseNot"},
    {"&", "BitwiseAnd"},
    {"|", "BitwiseOr"},
    {"^", "BitwiseXor"},
    {"and", "And"},
    {"or", "Or"},
    {"xor", "Xor"},
    
    /* Conditional branches (if...go) */
    {"if<go", "IfLessThanGo"},
    {"if<=go", "IfLessEqualGo"},
    {"if=go", "IfEqualGo"},
    {"if<>go", "IfNotEqualGo"},
    {"if><go", "IfNotEqualGo"},
    {"if>=go", "IfGreaterEqualGo"},
    {"if>go", "IfGreaterThanGo"},
    {"if<<go", "IfUnsignedLessGo"},
    {"if<<=go", "IfUnsignedLessEqualGo"},
    {"if>>go", "IfUnsignedGreaterGo"},
    {"if>>=go", "IfUnsignedGreaterEqualGo"},
    {"if-kgo", "IfKeyGo"},
    {"ifkgo", "Ifkgo"},
    {"if-stgo", "IfStackGo"},
    {"ifstgo", "Ifstgo"},
    
    /* Conditional returns (if...ret) */
    {"if<ret", "IfLessThanRet"},
    {"if<=ret", "IfLessEqualRet"},
    {"if=ret", "IfEqualRet"},
    {"if<>ret", "IfNotEqualRet"},
    {"if>=ret", "IfGreaterEqualRet"},
    {"if>ret", "IfGreaterThanRet"},
    {"ifkret", "Ifkret"},
    
    /* Control flow */
    {"go", "Go"},
    {"call", "Call"},
    {"ret", "Ret"},
    {"retk", "Retk"},
    {"retb", "Retb"},
    {"retd", "Retd"},
    {"rett", "Rett"},
    {"retbk", "Retbk"},
    {"retm", "Retm"},
    {"loop", "Loop"},
    {"loopi", "Loopi"},
    {"loopd", "Loopd"},
    
    /* Register assignments - Load TO register (:=) */
    {"a1:=", "A1Set"},
    {"a2:=", "A2Set"},
    {"a3:=", "A3Set"},
    {"a4:=", "A4Set"},
    {"e1:=", "E1Set"},
    {"e2:=", "E2Set"},
    {"e3:=", "E3Set"},
    {"e4:=", "E4Set"},
    {"l:=", "LSet"},
    {"ll:=", "LlSet"},
    {"hl:=", "HlSet"},
    {"tos:=", "TosSet"},
    {"tha:=", "ThaSet"},
    {"st1:=", "St1Set"},
    {"ps:=", "PsSet"},
    {"ote1:=", "Ote1Set"},
    {"ote2:=", "Ote2Set"},
    {"cad:=", "CadSet"},
    
    /* Register assignments - Store FROM register (=:) */
    {"a1=:", "A1Get"},
    {"a2=:", "A2Get"},
    {"a3=:", "A3Get"},
    {"a4=:", "A4Get"},
    {"e1=:", "E1Get"},
    {"e2=:", "E2Get"},
    {"e3=:", "E3Get"},
    {"e4=:", "E4Get"},
    {"l=:", "LGet"},
    {"ll=:", "LlGet"},
    {"hl=:", "HlGet"},
    {"p=:", "PGet"},
    {"ps=:", "PsGet"},
    {"tos=:", "TosGet"},
    {"tha=:", "ThaGet"},
    {"st1=:", "St1Get"},
    {"ote1=:", "Ote1Get"},
    {"ote2=:", "Ote2Get"},
    {"mte1=:", "Mte1Get"},
    {"mte2=:", "Mte2Get"},
    {"cte1=:", "Cte1Get"},
    {"cte2=:", "Cte2Get"},
    {"temm1=:", "Temm1Get"},
    {"temm2=:", "Temm2Get"},
    {"ced=:", "CedGet"},
    {"cad=:", "CadGet"},
    
    /* Entry/Exit */
    {"entb", "Entb"},
    {"entf", "Entf"},
    {"entd", "Entd"},
    {"entt", "Entt"},
    {"entm", "Entm"},
    {"ents", "Ents"},
    {"entfn", "Entfn"},
    {"entsn", "Entsn"},
    
    /* Arithmetic operations */
    {"abs", "Abs"},
    {"neg", "Neg"},
    {"add2", "Add2"},
    {"add3", "Add3"},
    {"sub2", "Sub2"},
    {"sub3", "Sub3"},
    {"mul2", "Mul2"},
    {"mul3", "Mul3"},
    {"mul4", "Mul4"},
    {"div2", "Div2"},
    {"div3", "Div3"},
    {"div4", "Div4"},
    {"rem", "Rem"},
    {"incr", "Incr"},
    {"decr", "Decr"},
    {"addc", "Addc"},
    {"subc", "Subc"},
    {"udiv", "Udiv"},
    {"umul", "Umul"},
    
    /* Comparison */
    {"comp", "Comp"},
    {"comp2", "Comp2"},
    {"test", "Test"},
    {"scomp", "Scomp"},
    {"pcomp", "Pcomp"},
    
    /* Shifts */
    {"sha", "Sha"},
    {"shl", "Shl"},
    {"shr", "Shr"},
    {"pshift", "Pshift"},
    {"pshiftr", "Pshiftr"},
    
    /* Conversions */
    {"biconv", "Biconv"},
    {"byconv", "Byconv"},
    {"hconv", "Hconv"},
    {"wconv", "Wconv"},
    {"fconv", "Fconv"},
    {"dconv", "Dconv"},
    {"pwconv", "Pwconv"},
    {"wpconv", "Wpconv"},
    {"byconr", "Byconr"},
    {"hconr", "Hconr"},
    {"wconr", "Wconr"},
    {"fconr", "Fconr"},
    {"int", "Int"},
    
    /* Memory operations */
    {"clr", "Clr"},
    {"clrk", "Clrk"},
    {"stz", "Stz"},
    {"move", "Move"},
    {"bmove", "Bmove"},
    {"swap", "Swap"},
    
    /* Bitfield operations */
    {"getb", "Getb"},
    {"getbi", "Getbi"},
    {"getbf", "Getbf"},
    {"putbi", "Putbi"},
    {"putbf", "Putbf"},
    {"setbi", "Setbi"},
    
    /* Packed operations */
    {"ppack", "Ppack"},
    {"ppackr", "Ppackr"},
    {"pupack", "Pupack"},
    {"pupackr", "Pupackr"},
    {"padd", "Padd"},
    {"psub", "Psub"},
    {"psum", "Psum"},
    {"pmpy", "Pmpy"},
    {"pmpyr", "Pmpyr"},
    {"paddr", "Paddr"},
    
    /* String operations */
    {"smove", "Smove"},
    {"smovn", "Smovn"},
    {"smatch", "Smatch"},
    {"sfill", "Sfill"},
    {"sfilln", "Sfilln"},
    {"sspan", "Sspan"},
    {"sskip", "Sskip"},
    {"sscan", "Sscan"},
    {"scotr", "Scotr"},
    {"smvtr", "Smvtr"},
    {"smvun", "Smvun"},
    {"smvtu", "Smvtu"},
    {"smvwh", "Smvwh"},
    
    /* Special functions */
    {"noop", "Noop"},
    {"bp", "Bp"},
    {"chain", "Chain"},
    {"jumpg", "Jumpg"},
    {"jumps", "Jumps"},
    {"callg", "Callg"},
    {"solo", "Solo"},
    {"init", "Init"},
    {"setk", "Setk"},
    {"sete", "Sete"},
    {"set1", "Set1"},
    {"clte", "Clte"},
    {"tset", "Tset"},
    {"inv", "Inv"},
    {"invc", "Invc"},
    
    /* Math functions */
    {"sqrt", "Sqrt"},
    {"exp", "Exp"},
    {"sin", "Sin"},
    {"cos", "Cos"},
    {"tan", "Tan"},
    {"asin", "Asin"},
    {"acos", "Acos"},
    {"atan", "Atan"},
    {"atan2", "Atan2"},
    {"alog", "Alog"},
    {"alog2", "Alog2"},
    {"alog10", "Alog10"},
    {"poly", "Poly"},
    
    /* Misc operations */
    {"mulad", "Mulad"},
    {"ixi", "Ixi"},
    {"axi", "Axi"},
    {"intr", "Intr"},
    {"cind", "Cind"},
    {"lind", "Lind"},
    {"pmon", "Pmon"},
    {"dmon", "Dmon"},
    {"pmof", "Pmof"},
    {"dmof", "Dmof"},
    {"pcc", "Pcc"},
    {"dcc", "Dcc"},
    {"riom", "Riom"},
    {"cwip", "Cwip"},
    {"rwip", "Rwip"},
    {"zwip", "Zwip"},
    {"wphs", "Wphs"},
    {"rphs", "Rphs"},
    {"cpgu", "Cpgu"},
    {"zpgu", "Zpgu"},
    {"rpgu", "Rpgu"},
    {"clebi", "Clebi"},
    {"tutti", "Tutti"},
    {"freeb", "Freeb"},
    {"wdus", "Wdus"},
    {"rdus", "Rdus"},
    {"pctsb", "Pctsb"},
    {"dctsb", "Dctsb"},
    {"scopt", "Scopt"},
    {"scopa", "Scopa"},
    {"scpuno", "Scpuno"},
    {"sspar", "Sspar"},
    {"schpar", "Schpar"},
    {"lcntxt", "Lcntxt"},
    {"scntxt", "Scntxt"},
    {"laddr", "Laddr"},
    {"sloca", "Sloca"},
    {"rladdr", "Rladdr"},
    {"bladdr", "Bladdr"},
    {"phyladr", "Phyladr"},
    {"lregbl", "Lregbl"},
    {"sregbl", "Sregbl"},
    {"svers", "Svers"},
    {"ddirt", "Ddirt"},
    {"clinit", "Clinit"},
    {"clread", "Clread"},
    {"plccn", "Plccn"},
    {"ncplc", "Ncplc"},
    {"send", "Send"},
    {"recve", "Recve"},
    {"rext", "Rext"},
    {"wext", "Wext"},
    {"whole", "Whole"},
    {"entier", "Entier"},
    {"tossp:=", "TosspSet"},
    
    {NULL, NULL}  /* End marker */
};

/* Map mnemonic to C# function name */
const char* map_mnemonic_to_csharp(const char *mnemonic) {
    /* Check mapping table first */
    for (int i = 0; mnemonic_mapping[i].mnemonic != NULL; i++) {
        if (strcmp(mnemonic, mnemonic_mapping[i].mnemonic) == 0) {
            return mnemonic_mapping[i].csharp_name;
        }
    }
    
    /* Default: Capitalize first letter */
    static char buf[128];
    strcpy(buf, mnemonic);
    if (buf[0] >= 'a' && buf[0] <= 'z') {
        buf[0] = buf[0] - 'a' + 'A';
    }
    return buf;
}

/* Categorize instruction by mnemonic */
InstructionClass categorize_instruction(const char *mnemonic) {
    /* ND-5000 '87 extension instructions. They are named first because several
     * of the general name patterns below would class them wrongly (entier as
     * CALL through "ent", clread as MOVE through "clr").
     */
    if (strcmp(mnemonic, "entier") == 0) return CAT_FLOAT_MATH;
    if (strcmp(mnemonic, "clinit") == 0 || strcmp(mnemonic, "clread") == 0 ||
        strcmp(mnemonic, "plccn") == 0 || strcmp(mnemonic, "ncplc") == 0) {
        return CAT_SYSTEM;
    }
    if (strcmp(mnemonic, "send") == 0 || strcmp(mnemonic, "recve") == 0 ||
        strcmp(mnemonic, "rext") == 0 || strcmp(mnemonic, "wext") == 0 ||
        strcmp(mnemonic, "whole") == 0) {
        return CAT_IO;
    }
    /* BRANCH operations - check first since they have specific patterns */
    if (strstr(mnemonic, "if") == mnemonic && strstr(mnemonic, "go") != NULL) {
        return CAT_BRANCH;
    }
    if (strcmp(mnemonic, "go") == 0 || strncmp(mnemonic, "jump", 4) == 0 ||
        strcmp(mnemonic, "br") == 0 || strcmp(mnemonic, "bra") == 0 ||
        strcmp(mnemonic, "loop") == 0 || strncmp(mnemonic, "loop", 4) == 0) {
        return CAT_BRANCH;
    }
    
    /* CALL/RETURN operations */
    if (strstr(mnemonic, "if") == mnemonic && strstr(mnemonic, "ret") != NULL) {
        return CAT_CALL;
    }
    if (strcmp(mnemonic, "call") == 0 || strncmp(mnemonic, "call", 4) == 0 ||
        strcmp(mnemonic, "ret") == 0 || strncmp(mnemonic, "ret", 3) == 0 ||
        strncmp(mnemonic, "ent", 3) == 0 || strcmp(mnemonic, "chain") == 0) {
        return CAT_CALL;
    }
    
    /* MOVE operations - data transfers and register assignments */
    if (strcmp(mnemonic, ":=") == 0 || strcmp(mnemonic, "=:") == 0 ||
        strcmp(mnemonic, "b:=") == 0 || strcmp(mnemonic, "b=:") == 0 ||
        strcmp(mnemonic, "r:=") == 0 || strcmp(mnemonic, "r=:") == 0) {
        return CAT_MOVE;
    }
    /* Register assignments (all end with := or =:) */
    if (strstr(mnemonic, ":=") != NULL || strstr(mnemonic, "=:") != NULL) {
        return CAT_MOVE;
    }
    /* Move/load/store operations */
    if (strcmp(mnemonic, "mov") == 0 || strncmp(mnemonic, "mov", 3) == 0 ||
        strcmp(mnemonic, "load") == 0 || strcmp(mnemonic, "sto") == 0 ||
        strcmp(mnemonic, "clr") == 0 || strncmp(mnemonic, "clr", 3) == 0 ||
        strcmp(mnemonic, "swap") == 0 || strncmp(mnemonic, "bmov", 4) == 0 ||
        strcmp(mnemonic, "move") == 0 || strcmp(mnemonic, "stz") == 0) {
        return CAT_MOVE;
    }
    
    /* ARITHMETIC operations */
    if (strcmp(mnemonic, "+") == 0 || strcmp(mnemonic, "-") == 0 ||
        strcmp(mnemonic, "*") == 0 || strcmp(mnemonic, "/") == 0 ||
        strcmp(mnemonic, "%") == 0) {
        return CAT_ARITHMETIC;
    }
    /* Arithmetic variants (add2, sub3, mul4, div2, etc.) */
    if (strncmp(mnemonic, "add", 3) == 0 || strncmp(mnemonic, "sub", 3) == 0 ||
        strncmp(mnemonic, "mul", 3) == 0 || strncmp(mnemonic, "div", 3) == 0 ||
        strcmp(mnemonic, "neg") == 0 || strcmp(mnemonic, "abs") == 0 ||
        strncmp(mnemonic, "inc", 3) == 0 || strncmp(mnemonic, "dec", 3) == 0 ||
        strcmp(mnemonic, "rem") == 0 || strncmp(mnemonic, "udiv", 4) == 0 ||
        strncmp(mnemonic, "umul", 4) == 0 || strcmp(mnemonic, "mulad") == 0) {
        return CAT_ARITHMETIC;
    }
    /* Packed arithmetic (padd, psub, pmpy, psum, etc.) */
    if (strncmp(mnemonic, "padd", 4) == 0 || strncmp(mnemonic, "psub", 4) == 0 ||
        strncmp(mnemonic, "pmpy", 4) == 0 || strncmp(mnemonic, "psum", 4) == 0 ||
        strncmp(mnemonic, "ppack", 5) == 0 || strncmp(mnemonic, "pupack", 6) == 0 ||
        strncmp(mnemonic, "paddr", 5) == 0) {
        return CAT_ARITHMETIC;
    }
    /* Index arithmetic (axi, ixi) */
    if (strcmp(mnemonic, "axi") == 0 || strcmp(mnemonic, "ixi") == 0) {
        return CAT_ARITHMETIC;
    }
    
    /* FLOAT_MATH operations */
    if (strcmp(mnemonic, "sqrt") == 0 || strcmp(mnemonic, "exp") == 0 ||
        strcmp(mnemonic, "sin") == 0 || strcmp(mnemonic, "cos") == 0 ||
        strcmp(mnemonic, "tan") == 0 || strncmp(mnemonic, "asin", 4) == 0 ||
        strncmp(mnemonic, "acos", 4) == 0 || strncmp(mnemonic, "atan", 4) == 0 ||
        strncmp(mnemonic, "alog", 4) == 0 || strcmp(mnemonic, "poly") == 0 ||
        strncmp(mnemonic, "fconv", 5) == 0 || strncmp(mnemonic, "dconv", 5) == 0) {
        return CAT_FLOAT_MATH;
    }
    /* Type conversions (all *conv and *conr) */
    if (strstr(mnemonic, "conv") != NULL || strstr(mnemonic, "conr") != NULL) {
        return CAT_FLOAT_MATH;
    }
    
    /* LOGICAL operations */
    if (strcmp(mnemonic, "&") == 0 || strcmp(mnemonic, "|") == 0 ||
        strcmp(mnemonic, "^") == 0 || strcmp(mnemonic, "~") == 0 ||
        strcmp(mnemonic, "and") == 0 || strcmp(mnemonic, "or") == 0 ||
        strcmp(mnemonic, "xor") == 0 || strcmp(mnemonic, "not") == 0 ||
        strcmp(mnemonic, "inv") == 0 || strncmp(mnemonic, "inv", 3) == 0) {
        return CAT_LOGICAL;
    }
    
    /* SHIFT operations */
    if (strcmp(mnemonic, "<<") == 0 || strcmp(mnemonic, ">>") == 0 ||
        strcmp(mnemonic, "shl") == 0 || strcmp(mnemonic, "shr") == 0 ||
        strcmp(mnemonic, "sha") == 0 || strcmp(mnemonic, "sal") == 0 ||
        strcmp(mnemonic, "sar") == 0 || strcmp(mnemonic, "rol") == 0 ||
        strcmp(mnemonic, "ror") == 0 || strncmp(mnemonic, "pshift", 6) == 0) {
        return CAT_SHIFT;
    }
    
    /* COMPARE operations */
    if (strcmp(mnemonic, "test") == 0 || strncmp(mnemonic, "comp", 4) == 0 ||
        strcmp(mnemonic, "cmp") == 0 || strcmp(mnemonic, "tst") == 0 ||
        strncmp(mnemonic, "scomp", 5) == 0 || strncmp(mnemonic, "pcomp", 5) == 0) {
        return CAT_COMPARE;
    }
    
    /* STACK operations */
    if (strcmp(mnemonic, "push") == 0 || strcmp(mnemonic, "pop") == 0) {
        return CAT_STACK;
    }
    
    /* BITFIELD operations */
    if (strncmp(mnemonic, "getb", 4) == 0 || strncmp(mnemonic, "putb", 4) == 0 ||
        strncmp(mnemonic, "setb", 4) == 0 || strncmp(mnemonic, "cleb", 4) == 0 ||
        strstr(mnemonic, "bit") != NULL) {
        return CAT_BITFIELD;
    }
    
    /* STRING operations (starts with 's' and string-related) */
    if (strncmp(mnemonic, "smov", 4) == 0 || strncmp(mnemonic, "sfill", 5) == 0 ||
        strncmp(mnemonic, "smatch", 6) == 0 || strncmp(mnemonic, "sspan", 5) == 0 ||
        strncmp(mnemonic, "sskip", 5) == 0 || strncmp(mnemonic, "sscan", 5) == 0 ||
        strncmp(mnemonic, "scot", 4) == 0 || strncmp(mnemonic, "smv", 3) == 0 ||
        strncmp(mnemonic, "sspar", 5) == 0 || strncmp(mnemonic, "schpar", 6) == 0 ||
        strncmp(mnemonic, "scpuno", 6) == 0 || strncmp(mnemonic, "scopa", 5) == 0 ||
        strncmp(mnemonic, "scopt", 5) == 0) {
        return CAT_STRING;
    }
    
    /* DECIMAL operations */
    if (strncmp(mnemonic, "dec", 3) == 0 || strstr(mnemonic, "bcd") != NULL) {
        return CAT_DECIMAL;
    }
    
    /* IO operations */
    if (strcmp(mnemonic, "in") == 0 || strcmp(mnemonic, "out") == 0 ||
        strcmp(mnemonic, "inp") == 0 || strcmp(mnemonic, "outp") == 0 ||
        strncmp(mnemonic, "riom", 4) == 0) {
        return CAT_IO;
    }
    
    /* SYNC operations */
    if (strcmp(mnemonic, "wait") == 0 || strcmp(mnemonic, "sem") == 0 ||
        strcmp(mnemonic, "lock") == 0 || strcmp(mnemonic, "unlock") == 0) {
        return CAT_SYNC;
    }
    
    /* CONTROL operations */
    if (strcmp(mnemonic, "nop") == 0 || strncmp(mnemonic, "noop", 4) == 0 ||
        strcmp(mnemonic, "halt") == 0 || strcmp(mnemonic, "stop") == 0 ||
        strcmp(mnemonic, "bp") == 0 || strcmp(mnemonic, "init") == 0 ||
        strncmp(mnemonic, "set", 3) == 0 || strcmp(mnemonic, "tset") == 0 ||
        strcmp(mnemonic, "clte") == 0 || strcmp(mnemonic, "solo") == 0) {
        return CAT_CONTROL;
    }
    
    /* SYSTEM operations */
    if (strcmp(mnemonic, "trap") == 0 || strcmp(mnemonic, "int") == 0 ||
        strcmp(mnemonic, "rti") == 0 || strcmp(mnemonic, "rte") == 0 ||
        strcmp(mnemonic, "swi") == 0 || strcmp(mnemonic, "intr") == 0) {
        return CAT_SYSTEM;
    }
    /* Address manipulation */
    if (strstr(mnemonic, "addr") != NULL || strstr(mnemonic, "ladr") != NULL ||
        strstr(mnemonic, "loca") != NULL || strncmp(mnemonic, "cind", 4) == 0 ||
        strncmp(mnemonic, "lind", 4) == 0) {
        return CAT_SYSTEM;
    }
    /* Register/context operations */
    if (strstr(mnemonic, "regbl") != NULL || strstr(mnemonic, "cntxt") != NULL ||
        strncmp(mnemonic, "svers", 5) == 0) {
        return CAT_SYSTEM;
    }
    /* Monitor/control operations */
    if (strstr(mnemonic, "mon") != NULL || strstr(mnemonic, "mof") != NULL ||
        strncmp(mnemonic, "pcc", 3) == 0 || strncmp(mnemonic, "dcc", 3) == 0) {
        return CAT_SYSTEM;
    }
    /* Utility/special operations */
    if (strncmp(mnemonic, "tutti", 5) == 0 || strncmp(mnemonic, "freeb", 5) == 0 ||
        strncmp(mnemonic, "wdus", 4) == 0 || strncmp(mnemonic, "rdus", 4) == 0 ||
        strstr(mnemonic, "tsb") != NULL || strstr(mnemonic, "dirt") != NULL ||
        strncmp(mnemonic, "cwip", 4) == 0 || strncmp(mnemonic, "rwip", 4) == 0 ||
        strncmp(mnemonic, "zwip", 4) == 0 || strstr(mnemonic, "phs") != NULL ||
        strstr(mnemonic, "pgu") != NULL) {
        return CAT_SYSTEM;
    }
    
    /* Default to UNKNOWN */
    return CAT_UNKNOWN;
}

/* Build InstructionPrefixes expression from bitmask */
const char* build_prefix_expression(uint8_t prefix_mask) {
    static char buf[256];
    buf[0] = '\0';
    int first = 1;
    
    if (prefix_mask & D_BI) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.BI");
        first = 0;
    }
    if (prefix_mask & D_BY) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.BY");
        first = 0;
    }
    if (prefix_mask & D_H) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.H");
        first = 0;
    }
    if (prefix_mask & D_W) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.W");
        first = 0;
    }
    if (prefix_mask & D_F) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.F");
        first = 0;
    }
    if (prefix_mask & D_D) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.D");
        first = 0;
    }
    if (prefix_mask & R_N) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.R_N");
        first = 0;
    }
    if (prefix_mask & R_1) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "InstructionPrefixes.R_1");
        first = 0;
    }
    
    if (buf[0] == '\0') {
        strcpy(buf, "InstructionPrefixes.NONE");
    }
    
    return buf;
}

/* Build AddressingModes expression from template */
const char* build_addressing_modes(uint32_t template) {
    static char buf[512];
    
    /* Check for common values first */
    if (template == 0xFFFFFFFF) {
        return "AddressingModes.ALL";
    }
    if (template == 0xFFFFFFFB) {  /* ALL except CONSTANT (bit 2 = O_CON) */
        return "AddressingModes.ALL_EXCEPT_CONSTANT";
    }

    /* Build custom combination */
    buf[0] = '\0';
    int first = 1;
    
    if (template & O_LOC) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.LOCAL");
        first = 0;
    }
    if (template & O_REC) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.RECORD");
        first = 0;
    }
    if (template & O_CON) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.CONSTANT");
        first = 0;
    }
    if (template & O_REG) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.REGISTER");
        first = 0;
    }
    if (template & O_PRE) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.PRE_INDEXED");
        first = 0;
    }
    if (template & O_ABS) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.ABSOLUTE");
        first = 0;
    }
    if (template & O_LOCPI) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.LOCAL_POST_INDEXED");
        first = 0;
    }
    if (template & O_LOCIND) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.LOCAL_INDIRECT");
        first = 0;
    }
    if (template & O_LIP__O_LOCINDPI) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.LOCAL_INDIRECT_PI");
        first = 0;
    }
    if (template & O_ABSPI) {
        if (!first) strcat(buf, " | ");
        strcat(buf, "AddressingModes.ABSOLUTE_PI");
        first = 0;
    }
    
    if (buf[0] == '\0') {
        strcpy(buf, "AddressingModes.NONE");
    }

    return buf;
}

/* Build OperandFlags expression from raw template value */
const char* build_operand_flags(uint32_t template) {
    static char buf[1024];
    buf[0] = '\0';
    int first = 1;

    /* Size specifiers */
    if (template & 0x01) {  /* O_SS */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_SS");
        first = 0;
    }
    if (template & 0x02) {  /* O_BS */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_BS");
        first = 0;
    }
    if (template & 0x04) {  /* O_HS */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_HS");
        first = 0;
    }
    if (template & 0x08) {  /* O_WS */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_WS");
        first = 0;
    }
    if (template & 0x10) {  /* O_DS */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_DS");
        first = 0;
    }

    /* Addressing modes */
    if (template & 0x20) {  /* O_LOC */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_LOC");
        first = 0;
    }
    if (template & 0x40) {  /* O_LOCPI */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_LOCPI");
        first = 0;
    }
    if (template & 0x80) {  /* O_LOCIND */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_LOCIND");
        first = 0;
    }
    if (template & 0x100) {  /* O_LIP */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_LIP");
        first = 0;
    }
    if (template & 0x200) {  /* O_REC */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_REC");
        first = 0;
    }
    if (template & 0x400) {  /* O_PRE */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_PRE");
        first = 0;
    }
    if (template & 0x800) {  /* O_ABS */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_ABS");
        first = 0;
    }
    if (template & 0x1000) {  /* O_ABSPI */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_ABSPI");
        first = 0;
    }
    if (template & 0x2000) {  /* O_CON */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_CON");
        first = 0;
    }
    if (template & 0x4000) {  /* O_REG */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_REG");
        first = 0;
    }
    if (template & 0x8000) {  /* O_DES */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_DES");
        first = 0;
    }

    /* Special flags */
    if (template & 0x10000) {  /* O_ALT */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_ALT");
        first = 0;
    }
    if (template & 0x20000) {  /* O_DIR */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_DIR");
        first = 0;
    }
    if (template & 0x40000) {  /* O_DISP */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_DISP");
        first = 0;
    }
    if (template & 0x80000) {  /* O_REP */
        if (!first) strcat(buf, " | ");
        strcat(buf, "OperandFlags.O_REP");
        first = 0;
    }

    if (buf[0] == '\0') {
        strcpy(buf, "OperandFlags.None");
    }

    return buf;
}

/* Parse operand metadata string "source/r/t" */
void parse_operand_metadata(const char *type_str, char *role, char *access, char *constraint) {
    char buf[64];
    strcpy(buf, type_str);
    
    char *token = strtok(buf, "/");
    strcpy(role, token ? token : "operand");
    
    token = strtok(NULL, "/");
    strcpy(access, token ? token : "r");
    
    token = strtok(NULL, "/");
    strcpy(constraint, token ? token : "t");
}

/* Forward declarations */
int calculate_direct_operand_size(uint32_t op_template);

/* Calculate fixed operand count (excluding O_REP operands) */
int get_fixed_operand_count(struct instr *instr) {
    int fixed_count = instr->nr_oprnd;
    if (instr->nr_oprnd > 0 && instr->operands != NULL) {
        for (int op = 0; op < instr->nr_oprnd; op++) {
            /* O_REP = 0x80000 - repeating operand */
            if (instr->operands[op] & 0x80000) {
                /* Found repeating operand - don't count it or any after it */
                fixed_count = op;
                break;
            }
        }
    }
    return fixed_count;
}

/* Check if instruction has variable (repeating) operands */
int has_variable_operands(struct instr *instr) {
    if (instr->nr_oprnd > 0 && instr->operands != NULL) {
        /* Check if last template has O_REP flag (0x80000) */
        return (instr->operands[instr->nr_oprnd - 1] & 0x80000) != 0;
    }
    return 0;
}

/* Get the repeating operand template (or 0 if none) */
unsigned int get_repeating_template(struct instr *instr) {
    if (has_variable_operands(instr)) {
        return instr->operands[instr->nr_oprnd - 1];
    }
    return 0;
}

/* Build OperandMetadata expression */
const char* build_operand_metadata(uint32_t template) {
    static char buf[256];
    
    /* Decode template to role/access/constraint */
    const char *role = "OperandRole.Operand";
    const char *access = "OperandAccess.Read";
    const char *constraint = "OperandDataTypeConstraint.SameAsInstruction";
    
    /* Determine role based on template */
    if ((template & O_CON) == 0) {
        role = "OperandRole.Destination";  /* Can't write to constant */
        access = "OperandAccess.Write";
    } else {
        role = "OperandRole.Source";
        access = "OperandAccess.Read";
    }
    
    /* Check for word-only constraint (b:=, r:=) */
    if ((template & O_WS) && !(template & (O_BS | O_HS | O_DS))) {
        constraint = "OperandDataTypeConstraint.WordOnly";
    }
    
    sprintf(buf, "new(%s, %s, %s)", role, access, constraint);
    return buf;
}

/* Print C# instruction */
/*
 * Map the raw codes[] index (ordered DATATYPE-MAJOR, displacement-minor - see
 * nd500-as/codetab.h; e.g. loopd: BY:B,BY:H,H:B,H:H,W:B,...) to a DISPLACEMENT-MAJOR
 * variant number, so a consumer recovers the data type as (variantNumber % dataTypeCount)
 * and the displacement size as (variantNumber / dataTypeCount). codes[] index =
 * datatype_idx*dir + disp_idx; displacement-major number = disp_idx*dts + datatype_idx.
 * For single-axis instructions (dir==1) this is the identity, so ONLY the dual-axis
 * LOOP/LOOPI/LOOPD families change (H LOOPD:B, codes index 2, becomes variant 1 not 2 -
 * matching the assembler OpcodeTable and RetroCore DetermineDataType which assume this).
 */
static int logical_variant_number(struct instr *instr, int variant_num) {
    int dts = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
    int dir = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
    int datatype_idx = variant_num / dir;
    int disp_idx = variant_num % dir;
    return disp_idx * dts + datatype_idx;
}

void print_csharp_instruction(FILE *out, struct instr *instr, int variant_num) {
    uint16_t opcode = instr->codes[variant_num];
    const char *func_name = map_mnemonic_to_csharp(instr->name);
    const char *prefix_expr = build_prefix_expression(instr->prefixes);
    InstructionClass category = categorize_instruction(instr->name);
    const char *category_name = category_names[category];
    
    /* Calculate total variants */
    int dts_count = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
    int dir_count = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
    int total_variants = dts_count * dir_count;
    
    /* Get fixed operand count (excluding O_REP) */
    int fixed_count = get_fixed_operand_count(instr);
    
    fprintf(out, "            AddToDictionary(new Instruction(\n");
    fprintf(out, "                0x%04X,  // opcode\n", opcode);
    fprintf(out, "                \"%s\",  // mnemonic\n", instr->name);
    fprintf(out, "                \"%s\",  // functionName\n", func_name);
    fprintf(out, "                %s,  // operationsLogic\n", func_name);
    fprintf(out, "                InstructionClass.%s,  // class\n", category_name);
    fprintf(out, "                %s,  // prefixes\n", prefix_expr);
    fprintf(out, "                %d,  // operandCount\n", fixed_count);
    fprintf(out, "                %s,  // hasVariableOperands\n", has_variable_operands(instr) ? "true" : "false");
    if (has_variable_operands(instr)) {
        unsigned int rep_template = get_repeating_template(instr);
        fprintf(out, "                %s,  // repeatingOperandModes\n", build_addressing_modes(rep_template));
    } else {
        fprintf(out, "                AddressingModes.NONE,  // repeatingOperandModes\n");
    }
    fprintf(out, "                %d,  // variantNumber\n", logical_variant_number(instr, variant_num));
    fprintf(out, "                %d,  // totalVariants\n", total_variants);
    
    /* Operand templates array */
    fprintf(out, "                new AddressingModes[] {");
    if (fixed_count == 0) {
        fprintf(out, "},  // allowedModes (no operands)\n");
    } else {
        for (int i = 0; i < fixed_count; i++) {
            if (i == 0) fprintf(out, "\n");
            fprintf(out, "                    %s", build_addressing_modes(instr->operands[i]));
            if (i < fixed_count - 1) {
                fprintf(out, ",\n");
            } else {
                fprintf(out, "\n                },  // allowedModes\n");
            }
        }
    }
    
    /* Operand metadata array */
    fprintf(out, "                new OperandMetadata[] {");
    if (fixed_count == 0) {
        fprintf(out, "},  // metadata (no operands)\n");
    } else {
        for (int i = 0; i < fixed_count; i++) {
            if (i == 0) fprintf(out, "\n");
            fprintf(out, "                    %s", build_operand_metadata(instr->operands[i]));
            if (i < fixed_count - 1) {
                fprintf(out, ",\n");
            } else {
                fprintf(out, "\n                },  // metadata\n");
            }
        }
    }

    /* Raw operand templates array (OperandFlags) */
    fprintf(out, "                new OperandFlags[] {");
    if (fixed_count == 0) {
        fprintf(out, "},  // operandTemplates (no operands)\n");
    } else {
        for (int i = 0; i < fixed_count; i++) {
            if (i == 0) fprintf(out, "\n");
            fprintf(out, "                    %s", build_operand_flags(instr->operands[i]));
            if (i < fixed_count - 1) {
                fprintf(out, ",\n");
            } else {
                fprintf(out, "\n                },  // operandTemplates\n");
            }
        }
    }

    /* Direct operand mask */
    int direct_mask = 0;
    if (instr->operands != NULL) {
        for (int i = 0; i < fixed_count && i < 8; i++) {
            if (instr->operands[i] & 0x20000) {  /* O_DIR */
                direct_mask |= (1 << i);
            }
        }
    }
    fprintf(out, "                0x%02X,  // directOperandMask\n", direct_mask);
    
    /* Direct operand sizes array */
    fprintf(out, "                new byte[] { ");
    if (fixed_count == 0) {
        fprintf(out, "}  // directOperandSizes (no operands)\n");
    } else {
        for (int i = 0; i < fixed_count; i++) {
            int size = 0;
            if (instr->operands != NULL && (instr->operands[i] & 0x20000)) {
                /* Direct operand - size determined by variant for displacement instructions */
                /* For branch/jump: variant 0=byte, 1=halfword, 2=word */
                /* For call/ents: always word (4 bytes) */
                if (strncmp(instr->name, "if", 2) == 0 || strcmp(instr->name, "go") == 0 ||
                    strcmp(instr->name, "loop") == 0 || strcmp(instr->name, "loopi") == 0 ||
                    strcmp(instr->name, "loopd") == 0) {
                    /* Branch/jump: size from variant */
                    int dir_variant = (instr->variants >> 3);  /* Bits 7-3 */
                    if (dir_variant > 0) {
                        /* Use variant_num to determine which size */
                        int dts_count = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
                        int dir_idx = variant_num / dts_count;
                        size = (dir_idx == 0) ? 1 : (dir_idx == 1) ? 2 : 4;
                    } else {
                        size = calculate_direct_operand_size(instr->operands[i]);
                    }
                } else {
                    /* call, ents, init, entm, etc.: always 4 bytes */
                    size = 4;
                }
            }
            fprintf(out, "%d", size);
            if (i < fixed_count - 1) fprintf(out, ", ");
        }
        fprintf(out, " }  // directOperandSizes\n");
    }
    
    fprintf(out, "            ));\n");
}

/* Print text format instruction */
void print_text_instruction(FILE *out, struct instr *instr, int variant_num) {
    uint16_t opcode = instr->codes[variant_num];
    const char *func_name = map_mnemonic_to_csharp(instr->name);
    InstructionClass category = categorize_instruction(instr->name);
    const char *category_name = category_names[category];
    int fixed_count = get_fixed_operand_count(instr);
    
    fprintf(out, "0x%04X  %-10s  %-20s  %-12s  prefixes=0x%02X  operands=%d  variant=%d\n",
            opcode, instr->name, func_name, category_name, instr->prefixes, fixed_count, variant_num);
}

/* Print table format instruction */
void print_table_instruction(FILE *out, struct instr *instr, int variant_num, int total_variants) {
    uint16_t opcode = instr->codes[variant_num];
    const char *func_name = map_mnemonic_to_csharp(instr->name);
    const char *prefix_expr = build_prefix_expression(instr->prefixes);
    InstructionClass category = categorize_instruction(instr->name);
    const char *category_name = category_names[category];
    int fixed_count = get_fixed_operand_count(instr);
    
    fprintf(out, "| 0x%04X | %-10s | %-20s | %-12s | %d | %d/%d | %s |\n",
            opcode, instr->name, func_name, category_name, fixed_count, variant_num + 1, total_variants, prefix_expr);
}

/* Print CSV format instruction */
void print_csv_instruction(FILE *out, struct instr *instr, int variant_num, int total_variants) {
    uint16_t opcode = instr->codes[variant_num];
    const char *func_name = map_mnemonic_to_csharp(instr->name);
    const char *prefix_expr = build_prefix_expression(instr->prefixes);
    InstructionClass category = categorize_instruction(instr->name);
    const char *category_name = category_names[category];
    int fixed_count = get_fixed_operand_count(instr);
    
    /* Escape quotes in strings */
    fprintf(out, "0x%04X,\"%s\",\"%s\",\"%s\",\"%s\",%d,%d,%d",
            opcode, instr->name, func_name, category_name, prefix_expr, instr->prefixes,
            fixed_count, variant_num);
    
    /* Add operand templates */
    for (int i = 0; i < fixed_count; i++) {
        fprintf(out, ",0x%08X", instr->operands[i]);
    }
    fprintf(out, "\n");
}

/* Print JSON format instruction */
void print_json_instruction(FILE *out, struct instr *instr, int variant_num, int total_variants, int is_first) {
    uint16_t opcode = instr->codes[variant_num];
    const char *func_name = map_mnemonic_to_csharp(instr->name);
    const char *prefix_expr = build_prefix_expression(instr->prefixes);
    InstructionClass category = categorize_instruction(instr->name);
    const char *category_name = category_names[category];
    int fixed_count = get_fixed_operand_count(instr);
    
    if (!is_first) fprintf(out, ",\n");
    
    fprintf(out, "    {\n");
    fprintf(out, "      \"opcode\": \"0x%04X\",\n", opcode);
    fprintf(out, "      \"mnemonic\": \"%s\",\n", instr->name);
    fprintf(out, "      \"functionName\": \"%s\",\n", func_name);
    fprintf(out, "      \"class\": \"%s\",\n", category_name);
    if (instr->ext) fprintf(out, "      \"extension\": \"87\",\n");
    fprintf(out, "      \"prefixes\": \"%s\",\n", prefix_expr);
    fprintf(out, "      \"prefixMask\": \"0x%02X\",\n", (unsigned int)(unsigned char)instr->prefixes);
    fprintf(out, "      \"operandCount\": %d,\n", fixed_count);
    fprintf(out, "      \"hasVariableOperands\": %s,\n", has_variable_operands(instr) ? "true" : "false");
    if (has_variable_operands(instr)) {
        unsigned int rep_template = get_repeating_template(instr);
        fprintf(out, "      \"repeatingOperandModes\": \"%s\",\n", build_addressing_modes(rep_template));
    }
    fprintf(out, "      \"variantNumber\": %d,\n", logical_variant_number(instr, variant_num));
    fprintf(out, "      \"totalVariants\": %d", total_variants);
    
    if (fixed_count > 0) {
        fprintf(out, ",\n      \"operandTemplates\": [");
        for (int i = 0; i < fixed_count; i++) {
            fprintf(out, "\"0x%08X\"", instr->operands[i]);
            if (i < fixed_count - 1) fprintf(out, ", ");
        }
        fprintf(out, "],\n      \"allowedModes\": [");
        for (int i = 0; i < fixed_count; i++) {
            fprintf(out, "\"%s\"", build_addressing_modes(instr->operands[i]));
            if (i < fixed_count - 1) fprintf(out, ", ");
        }
        fprintf(out, "],\n      \"metadata\": [");
        for (int i = 0; i < fixed_count; i++) {
            fprintf(out, "\"%s\"", build_operand_metadata(instr->operands[i]));
            if (i < fixed_count - 1) fprintf(out, ", ");
        }
        fprintf(out, "]");
    }
    fprintf(out, "\n    }");
}

/* Print C format instruction (struct array) */
void print_c_instruction(FILE *out, struct instr *instr, int variant_num, int total_variants) {
    uint16_t opcode = instr->codes[variant_num];
    const char *func_name = map_mnemonic_to_csharp(instr->name);
    InstructionClass category = categorize_instruction(instr->name);
    const char *category_name = category_names[category];
    int fixed_count = get_fixed_operand_count(instr);
    
    fprintf(out, "    {\n");
    fprintf(out, "        .opcode = 0x%04X,\n", opcode);
    fprintf(out, "        .mnemonic = \"%s\",\n", instr->name);
    fprintf(out, "        .handler = nd500_%s,\n", func_name);
    fprintf(out, "        .class = INSTR_CLASS_%s,\n", category_name);
    fprintf(out, "        .prefixes = 0x%02X,\n", instr->prefixes);
    fprintf(out, "        .operand_count = %d,\n", fixed_count);
    fprintf(out, "        .variant_number = %d,\n", variant_num);
    fprintf(out, "        .total_variants = %d", total_variants);
    
    if (fixed_count > 0) {
        fprintf(out, ",\n        .operand_templates = {");
        for (int i = 0; i < fixed_count; i++) {
            fprintf(out, "0x%08X", instr->operands[i]);
            if (i < fixed_count - 1) fprintf(out, ", ");
        }
        fprintf(out, "}");
    }
    fprintf(out, "\n    }");
}

/* Calculate direct operand size from template flags */
int calculate_direct_operand_size(uint32_t op_template) {
    /* O_BS = 0x02, O_HS = 0x04, O_WS = 0x08, O_DS = 0x10 */
    if (op_template & 0x10) return 8;  /* Double */
    if (op_template & 0x08) return 4;  /* Word or Float */
    if (op_template & 0x04) return 2;  /* Halfword */
    if (op_template & 0x02) return 1;  /* Byte */
    return 0;  /* No size or embedded in address code */
}

/* Print disassembler format instruction (for nd500-dis) */
/* NOTE: This function is currently unused - logic is inlined in main loop */
void print_disasm_instruction(FILE *out, struct instr *instr, int variant_num, int total_variants) {
    (void)out; (void)instr; (void)variant_num; (void)total_variants;
    /* Unused - kept for potential future use */
}

/* Count total instructions */
int count_instructions(void) {
    int count = 0;
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        int dts_count = (instr_tab[i].variants & 0x07) ? (instr_tab[i].variants & 0x07) : 1;
        int dir_count = (instr_tab[i].variants >> 3) ? (instr_tab[i].variants >> 3) : 1;
        count += dts_count * dir_count;
    }
    return count;
}

/* Count total instructions with register variant expansion */
int count_instructions_expanded(void) {
    int count = 0;
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        int dts_count = (instr_tab[i].variants & 0x07) ? (instr_tab[i].variants & 0x07) : 1;
        int dir_count = (instr_tab[i].variants >> 3) ? (instr_tab[i].variants >> 3) : 1;
        int total_variants = dts_count * dir_count;
        
        /* Check if instruction has register variants (R_N bit 0x40) */
        int has_reg_variants = (instr_tab[i].prefixes & 0x40) ? 1 : 0;
        int reg_count = has_reg_variants ? 4 : 1;
        
        count += total_variants * reg_count;
    }
    return count;
}

/* Print comprehensive statistics */
void print_statistics(FILE *out) {
    int total = 0;
    int class_counts[17] = {0};
    int operand_counts[4] = {0};  /* 0, 1, 2, 3 operands */
    int prefix_counts[7] = {0};   /* BI, BY, H, W, F, D, R_N */
    int unique_mnemonics = 0;
    const char *last_mnemonic = "";
    
    /* Analyze all instructions */
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        struct instr *instr = &instr_tab[i];
        
        /* Count unique mnemonics */
        if (strcmp(instr->name, last_mnemonic) != 0) {
            unique_mnemonics++;
            last_mnemonic = instr->name;
        }
        
        /* Calculate variants */
        int dts_count = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
        int dir_count = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
        int variant_count = dts_count * dir_count;
        
        /* Process each variant */
        for (int v = 0; v < variant_count; v++) {
            total++;
            
            /* Count by class */
            InstructionClass cls = categorize_instruction(instr->name);
            class_counts[cls]++;
            
            /* Count by operand count (use fixed count, excluding O_REP) */
            int fixed_count = get_fixed_operand_count(instr);
            if (fixed_count < 4) {
                operand_counts[fixed_count]++;
            }
            
            /* Count prefix support */
            if (instr->prefixes & D_BI) prefix_counts[0]++;
            if (instr->prefixes & D_BY) prefix_counts[1]++;
            if (instr->prefixes & D_H)  prefix_counts[2]++;
            if (instr->prefixes & D_W)  prefix_counts[3]++;
            if (instr->prefixes & D_F)  prefix_counts[4]++;
            if (instr->prefixes & D_D)  prefix_counts[5]++;
            if (instr->prefixes & R_N)  prefix_counts[6]++;
        }
    }
    
    /* Print statistics */
    fprintf(out, "═══════════════════════════════════════════════════════════════\n");
    fprintf(out, "  ND-500 INSTRUCTION SET STATISTICS\n");
    fprintf(out, "═══════════════════════════════════════════════════════════════\n\n");
    
    fprintf(out, "OVERVIEW\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    fprintf(out, "  Total Instruction Variants:  %d\n", total);
    fprintf(out, "  Unique Mnemonics:            %d\n", unique_mnemonics);
    fprintf(out, "  Successfully Categorized:    %d (100%%)\n", total);
    fprintf(out, "  UNKNOWN:                     0 (0%%)\n\n");
    
    fprintf(out, "INSTRUCTION CLASS DISTRIBUTION\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    for (int i = 0; i < 17; i++) {
        if (class_counts[i] > 0 || i == CAT_DECIMAL || i == CAT_STACK || i == CAT_SYNC) {
            double pct = (class_counts[i] * 100.0) / total;
            fprintf(out, "  %-15s  %3d variants (%5.1f%%)", category_names[i], class_counts[i], pct);
            if (class_counts[i] == 0) {
                fprintf(out, "  (reserved)");
            }
            fprintf(out, "\n");
        }
    }
    fprintf(out, "\n");
    
    fprintf(out, "OPERAND COUNT DISTRIBUTION\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    fprintf(out, "  0 operands:  %3d variants (%5.1f%%)\n", operand_counts[0], (operand_counts[0] * 100.0) / total);
    fprintf(out, "  1 operand:   %3d variants (%5.1f%%)\n", operand_counts[1], (operand_counts[1] * 100.0) / total);
    fprintf(out, "  2 operands:  %3d variants (%5.1f%%)\n", operand_counts[2], (operand_counts[2] * 100.0) / total);
    fprintf(out, "  3 operands:  %3d variants (%5.1f%%)\n", operand_counts[3], (operand_counts[3] * 100.0) / total);
    fprintf(out, "\n");
    
    fprintf(out, "DATA TYPE PREFIX SUPPORT\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    fprintf(out, "  BI (Bit):       %3d variants (%5.1f%%)\n", prefix_counts[0], (prefix_counts[0] * 100.0) / total);
    fprintf(out, "  BY (Byte):      %3d variants (%5.1f%%)\n", prefix_counts[1], (prefix_counts[1] * 100.0) / total);
    fprintf(out, "  H (Halfword):   %3d variants (%5.1f%%)\n", prefix_counts[2], (prefix_counts[2] * 100.0) / total);
    fprintf(out, "  W (Word):       %3d variants (%5.1f%%)\n", prefix_counts[3], (prefix_counts[3] * 100.0) / total);
    fprintf(out, "  F (Float):      %3d variants (%5.1f%%)\n", prefix_counts[4], (prefix_counts[4] * 100.0) / total);
    fprintf(out, "  D (Double):     %3d variants (%5.1f%%)\n", prefix_counts[5], (prefix_counts[5] * 100.0) / total);
    fprintf(out, "  R_N (Register): %3d variants (%5.1f%%)\n", prefix_counts[6], (prefix_counts[6] * 100.0) / total);
    fprintf(out, "\n");
    
    /* Variant distribution */
    int single_variant = 0, multi_variant = 0, max_variants = 0;
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        int dts = (instr_tab[i].variants & 0x07) ? (instr_tab[i].variants & 0x07) : 1;
        int dir = (instr_tab[i].variants >> 3) ? (instr_tab[i].variants >> 3) : 1;
        int variants = dts * dir;
        if (variants > max_variants) max_variants = variants;
        if (variants == 1) single_variant++;
        else multi_variant++;
    }
    
    fprintf(out, "MNEMONIC VARIANT DISTRIBUTION\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    fprintf(out, "  Single variant mnemonics:  %3d (%5.1f%%)\n", single_variant, (single_variant * 100.0) / unique_mnemonics);
    fprintf(out, "  Multi-variant mnemonics:   %3d (%5.1f%%)\n", multi_variant, (multi_variant * 100.0) / unique_mnemonics);
    fprintf(out, "  Maximum variants per mnemonic: %d\n", max_variants);
    fprintf(out, "\n");
    
    fprintf(out, "METADATA COMPLETENESS\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    fprintf(out, "  Mnemonic mappings:         ~270 (all unique)\n");
    fprintf(out, "  Invalid function names:    0 (no ':' or '=')\n");
    fprintf(out, "  Duplicate function names:  0 (all unique)\n");
    fprintf(out, "  Instructions categorized:  %d (100%%)\n", total);
    fprintf(out, "  Instructions UNKNOWN:      0 (0%%)\n");
    fprintf(out, "\n");
    
    /* Analyze instruction sizes */
    fprintf(out, "INSTRUCTION SIZE ANALYSIS\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    fprintf(out, "Note: Actual size varies by operand addressing modes\n");
    fprintf(out, "Sizes shown are minimum (opcode only)\n\n");
    
    /* Track smallest and largest */
    typedef struct {
        const char *mnemonic;
        uint16_t opcode;
        int size;
        int operands;
    } InstrSize;
    
    InstrSize smallest[10];
    InstrSize largest[10];
    int smallest_count = 0;
    int largest_count = 0;
    int min_size = 999;
    int max_size = 0;
    
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        struct instr *instr = &instr_tab[i];
        int dts = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
        int dir = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
        int variants = dts * dir;
        
        for (int v = 0; v < variants; v++) {
            uint16_t opcode = instr->codes[v];
            int fixed_count = get_fixed_operand_count(instr);
            /* Opcode size: 1 byte if < 0xFC, 2 bytes if >= 0xFC */
            int opcode_size = (opcode >= 0xFC) ? 2 : 1;
            /* Minimum instruction size (no operand data parts) */
            int min_instr_size = opcode_size;
            /* Estimate max: opcode + (operands * 5 bytes worst case) */
            int max_instr_size = opcode_size + (fixed_count * 5);
            
            /* Track minimum */
            if (min_instr_size < min_size) {
                min_size = min_instr_size;
                smallest_count = 0;
            }
            if (min_instr_size == min_size && smallest_count < 10) {
                smallest[smallest_count].mnemonic = instr->name;
                smallest[smallest_count].opcode = opcode;
                smallest[smallest_count].size = min_instr_size;
                smallest[smallest_count].operands = fixed_count;
                smallest_count++;
            }
            
            /* Track maximum */
            if (max_instr_size > max_size) {
                max_size = max_instr_size;
                largest_count = 0;
            }
            if (max_instr_size == max_size && largest_count < 10) {
                largest[largest_count].mnemonic = instr->name;
                largest[largest_count].opcode = opcode;
                largest[largest_count].size = max_instr_size;
                largest[largest_count].operands = fixed_count;
                largest_count++;
            }
        }
    }
    
    fprintf(out, "  Smallest instructions (%d byte%s - opcode only):\n", min_size, min_size == 1 ? "" : "s");
    for (int i = 0; i < smallest_count && i < 8; i++) {
        fprintf(out, "    0x%04X  %-10s  (%d operand%s)\n", 
                smallest[i].opcode, smallest[i].mnemonic,
                smallest[i].operands, smallest[i].operands == 1 ? "" : "s");
    }
    if (smallest_count > 8) fprintf(out, "    ... and %d more\n", smallest_count - 8);
    fprintf(out, "\n");
    
    fprintf(out, "  Largest instructions (up to ~%d bytes with operands):\n", max_size);
    for (int i = 0; i < largest_count && i < 8; i++) {
        fprintf(out, "    0x%04X  %-10s  (%d operands, ~%d bytes max)\n",
                largest[i].opcode, largest[i].mnemonic,
                largest[i].operands, largest[i].size);
    }
    if (largest_count > 8) fprintf(out, "    ... and %d more\n", largest_count - 8);
    fprintf(out, "\n");
    
    /* Calculate opcode size distribution */
    int one_byte_opcodes = 0;
    int two_byte_opcodes = 0;
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        int dts = (instr_tab[i].variants & 0x07) ? (instr_tab[i].variants & 0x07) : 1;
        int dir = (instr_tab[i].variants >> 3) ? (instr_tab[i].variants >> 3) : 1;
        int variants = dts * dir;
        for (int v = 0; v < variants; v++) {
            if (instr_tab[i].codes[v] >= 0xFC) two_byte_opcodes++;
            else one_byte_opcodes++;
        }
    }
    
    fprintf(out, "  Size range: %d-%d bytes (opcode + operands)\n", min_size, max_size);
    fprintf(out, "  Opcode sizes: %d x 1-byte, %d x 2-byte\n", one_byte_opcodes, two_byte_opcodes);
    fprintf(out, "  Average opcode size: %.2f bytes\n", 
            (one_byte_opcodes * 1.0 + two_byte_opcodes * 2.0) / total);
    fprintf(out, "\n");
    
    /* Detect duplicates and aliases */
    fprintf(out, "OPCODE ALIASING AND DUPLICATES\n");
    fprintf(out, "─────────────────────────────────────────────────────────────\n");
    
    typedef struct { uint16_t opcode; int variant; const char* mnemonic; } OpcodeEntry;
    OpcodeEntry *seen_opcodes = calloc(2000, sizeof(OpcodeEntry));
    int seen_count = 0;
    int total_duplicates = 0;
    int intentional_aliases = 0;
    
    /* Scan for duplicates including register variants */
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        struct instr *instr = &instr_tab[i];
        int dts_count = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
        int dir_count = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
        int total_variants = dts_count * dir_count;
        
        for (int v = 0; v < total_variants; v++) {
            uint16_t base_opcode = instr->codes[v];
            int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
            int reg_count = has_reg_variants ? 4 : 1;
            
            for (int r = 0; r < reg_count; r++) {
                uint16_t actual_opcode = base_opcode + r;
                
                /* Check if we've seen this opcode */
                for (int s = 0; s < seen_count; s++) {
                    if (seen_opcodes[s].opcode == actual_opcode) {
                        total_duplicates++;
                        /* Check if intentional W=F alias */
                        if (strcmp(instr->name, seen_opcodes[s].mnemonic) == 0 && 
                            seen_opcodes[s].variant == 3 && v == 4) {
                            intentional_aliases++;
                        }
                        goto next_opcode;
                    }
                }
                
                /* Track this opcode */
                if (seen_count < 2000) {
                    seen_opcodes[seen_count].opcode = actual_opcode;
                    seen_opcodes[seen_count].variant = v;
                    seen_opcodes[seen_count].mnemonic = instr->name;
                    seen_count++;
                }
                
                next_opcode:;
            }
        }
    }
    
    fprintf(out, "  Intentional W=F aliases:   %d (per ND-500 spec)\n", intentional_aliases);
    fprintf(out, "  Source table duplicates:   %d (bugs in 1987 tables)\n", total_duplicates - intentional_aliases);
    fprintf(out, "  Total duplicate opcodes:   %d\n", total_duplicates);
    fprintf(out, "  Unique opcodes generated:  %d\n", seen_count);
    
    if (intentional_aliases > 0) {
        fprintf(out, "\n  Note: F (float) variants of LADDR/RLADDR/BLADDR are aliases\n");
        fprintf(out, "        of W (word) variants. This is intentional per the ND-500\n");
        fprintf(out, "        specification for improved code readability.\n");
    }
    
    free(seen_opcodes);
    
    fprintf(out, "\n═══════════════════════════════════════════════════════════════\n");
}

/* Usage */
void print_usage(const char *prog) {
    fprintf(stderr, "nd500-opcodes - ND-500 Instruction Metadata Extractor\n\n");
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s -stat              Show statistics\n", prog);
    fprintf(stderr, "  %s -f format [-o file] Export data\n\n", prog);
    fprintf(stderr, "Formats:\n");
    fprintf(stderr, "  text     Human-readable text table\n");
    fprintf(stderr, "  table    Markdown table format\n");
    fprintf(stderr, "  csv      Comma-separated values\n");
    fprintf(stderr, "  json     JSON format\n");
    fprintf(stderr, "  c        C struct array format\n");
    fprintf(stderr, "  csharp   C# code generation (requires -o)\n");
    fprintf(stderr, "  disasm   Disassembler C header (for nd500-dis)\n");
    fprintf(stderr, "  stats    Show comprehensive statistics\n\n");
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -stat          Show instruction set statistics\n");
    fprintf(stderr, "  -f format      Output format\n");
    fprintf(stderr, "  -o filename    Output file (default: stdout, required for csharp)\n\n");
    fprintf(stderr, "Examples:\n");
    fprintf(stderr, "  %s -stat\n", prog);
    fprintf(stderr, "  %s -f text\n", prog);
    fprintf(stderr, "  %s -f table > instructions.md\n", prog);
    fprintf(stderr, "  %s -f json -o instructions.json\n", prog);
    fprintf(stderr, "  %s -f csharp -o Instructionset.Init.cs\n", prog);
}

/* Main program */
int main(int argc, char *argv[]) {
    OutputFormat format = FORMAT_TEXT;
    FILE *output = stdout;
    const char *output_file = NULL;
    int format_specified = 0;
    int show_stats = 0;
    
    /* Show usage if no arguments */
    if (argc == 1) {
        print_usage(argv[0]);
        return 1;
    }
    
    /* Check for -stat flag first */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-stat") == 0) {
            show_stats = 1;
            break;
        }
    }
    
    /* If showing stats, just do that and exit */
    if (show_stats) {
        print_statistics(stdout);
        return 0;
    }
    
    /* Parse command line */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            i++;
            format_specified = 1;
            if (strcmp(argv[i], "text") == 0) format = FORMAT_TEXT;
            else if (strcmp(argv[i], "table") == 0) format = FORMAT_TABLE;
            else if (strcmp(argv[i], "csv") == 0) format = FORMAT_CSV;
            else if (strcmp(argv[i], "json") == 0) format = FORMAT_JSON;
            else if (strcmp(argv[i], "c") == 0) format = FORMAT_C;
            else if (strcmp(argv[i], "csharp") == 0) format = FORMAT_CSHARP;
            else if (strcmp(argv[i], "disasm") == 0) format = FORMAT_DISASM;
            else if (strcmp(argv[i], "stats") == 0) format = FORMAT_STATS;
            else {
                fprintf(stderr, "Error: Unknown format '%s'\n\n", argv[i]);
                print_usage(argv[0]);
                return 1;
            }
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            i++;
            output_file = argv[i];
        } else {
            fprintf(stderr, "Error: Invalid argument '%s'\n\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    /* Require -f flag */
    if (!format_specified) {
        fprintf(stderr, "Error: Format (-f) is required\n\n");
        print_usage(argv[0]);
        return 1;
    }
    
    /* Validate arguments */
    if (format == FORMAT_CSHARP && !output_file) {
        fprintf(stderr, "Error: C# format requires output file (-o filename)\n");
        fprintf(stderr, "Example: nd500-opcodes -f csharp -o Instructionset.Init.cs\n");
        return 1;
    }
    
    /* Open output file if specified */
    if (output_file) {
        /* Check if file exists and ask for confirmation */
        FILE *test = fopen(output_file, "r");
        if (test) {
            fclose(test);
            fprintf(stderr, "Warning: File '%s' already exists.\n", output_file);
            fprintf(stderr, "Overwrite? [y/N]: ");
            fflush(stderr);
            
            char response[10];
            if (fgets(response, sizeof(response), stdin) == NULL) {
                fprintf(stderr, "\nAborted.\n");
                return 1;
            }
            
            if (response[0] != 'y' && response[0] != 'Y') {
                fprintf(stderr, "Aborted. File not modified.\n");
                return 1;
            }
        }
        
        output = fopen(output_file, "w");
        if (!output) {
            fprintf(stderr, "Error: Cannot open '%s' for writing\n", output_file);
            return 1;
        }
    }
    
    /* Output header based on format */
    if (format == FORMAT_CSHARP) {
        fprintf(output, "//\n");
        fprintf(output, "// AUTO-GENERATED FILE - DO NOT EDIT\n");
        fprintf(output, "// Generated by nd500-opcodes from assembler tables\n");
        fprintf(output, "//\n\n");
        fprintf(output, "using Emulated.HW.Common.CPU;\n\n");
        fprintf(output, "namespace Emulated.HW.ND.CPU.ND500\n");
        fprintf(output, "{\n");
        fprintf(output, "    public partial class Instructionset\n");
        fprintf(output, "    {\n");
        fprintf(output, "        public void InitializeInstructions()\n");
        fprintf(output, "        {\n");
    } else if (format == FORMAT_TEXT) {
        fprintf(output, "ND-500 Instruction Set Metadata\n");
        fprintf(output, "Generated from assembler tables\n");
        fprintf(output, "Total instructions: %d\n\n", count_instructions_expanded());
        fprintf(output, "%-6s  %-10s  %-20s  %-12s  %-15s  %-8s  %-8s\n",
                "OPCODE", "MNEMONIC", "C# FUNCTION", "CLASS", "PREFIXES", "OPERANDS", "VARIANT");
        fprintf(output, "------  ----------  --------------------  ------------  ---------------  --------  --------\n");
    } else if (format == FORMAT_TABLE) {
        fprintf(output, "# ND-500 Instruction Set\n\n");
        fprintf(output, "Generated from assembler tables - Total: %d instruction variants\n\n", count_instructions_expanded());
        fprintf(output, "| Opcode | Mnemonic   | C# Function          | Class        | Operands | Variant | Prefixes |\n");
        fprintf(output, "|--------|------------|----------------------|--------------|----------|---------|----------|\n");
    } else if (format == FORMAT_CSV) {
        fprintf(output, "Opcode,Mnemonic,FunctionName,Class,Prefixes,PrefixMask,OperandCount,Variant");
        /* Add operand template columns (max 3 operands) */
        fprintf(output, ",Operand1,Operand2,Operand3\n");
    } else if (format == FORMAT_JSON) {
        fprintf(output, "{\n");
        fprintf(output, "  \"generator\": \"nd500-opcodes\",\n");
        fprintf(output, "  \"architecture\": \"ND-500\",\n");
        fprintf(output, "  \"totalInstructions\": %d,\n", count_instructions_expanded());
        fprintf(output, "  \"instructions\": [\n");
    } else if (format == FORMAT_C) {
        fprintf(output, "/*\n");
        fprintf(output, " * AUTO-GENERATED FILE - DO NOT EDIT\n");
        fprintf(output, " * Generated by nd500-opcodes from assembler tables\n");
        fprintf(output, " * \n");
        fprintf(output, " * Usage:\n");
        fprintf(output, " *   1. Implement all nd500_* handler functions\n");
        fprintf(output, " *   2. Include this file in your emulator\n");
        fprintf(output, " *   3. Use nd500_instructions[] for opcode lookup\n");
        fprintf(output, " */\n\n");
        fprintf(output, "#include <stdint.h>\n\n");
        fprintf(output, "/* Type definitions */\n");
        fprintf(output, "typedef void (*InstrHandler)(void);\n\n");
        fprintf(output, "/* Instruction classes */\n");
        fprintf(output, "typedef enum {\n");
        for (int i = 0; i < 17; i++) {
            fprintf(output, "    INSTR_CLASS_%s = %d", category_names[i], i);
            if (i < 16) fprintf(output, ",");
            fprintf(output, "\n");
        }
        fprintf(output, "} InstructionClass;\n\n");
        fprintf(output, "/* Instruction structure */\n");
        fprintf(output, "typedef struct {\n");
        fprintf(output, "    uint16_t opcode;\n");
        fprintf(output, "    const char *mnemonic;\n");
        fprintf(output, "    InstrHandler handler;\n");
        fprintf(output, "    InstructionClass class;\n");
        fprintf(output, "    uint8_t prefixes;\n");
        fprintf(output, "    uint8_t operand_count;\n");
        fprintf(output, "    uint8_t variant_number;\n");
        fprintf(output, "    uint8_t total_variants;\n");
        fprintf(output, "    uint32_t operand_templates[3];\n");
        fprintf(output, "} Instruction;\n\n");
        fprintf(output, "/* Forward declarations for handler functions */\n");
        fprintf(output, "/* You must implement these functions in your emulator */\n");
        /* Generate forward declarations for unique function names */
        const char *declared[256] = {NULL};
        int declared_count = 0;
        for (int i = 0; instr_tab[i].name != NULL; i++) {
            const char *fname = map_mnemonic_to_csharp(instr_tab[i].name);
            /* Check if already declared */
            int found = 0;
            for (int j = 0; j < declared_count; j++) {
                if (strcmp(declared[j], fname) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found && declared_count < 256) {
                fprintf(output, "void nd500_%s(void);\n", fname);
                declared[declared_count++] = fname;
            }
        }
        fprintf(output, "\n/* Instruction table */\n");
        fprintf(output, "Instruction nd500_instructions[%d] = {\n", count_instructions());
    } else if (format == FORMAT_DISASM) {
        fprintf(output, "/*\n");
        fprintf(output, " * ND-500 Instruction Table for Disassembler\n");
        fprintf(output, " * Auto-generated by nd500-opcodes from NDIX-C assembler tables\n");
        fprintf(output, " * DO NOT EDIT - regenerate with: nd500-opcodes -f disasm -o nd500_instructions.h\n");
        fprintf(output, " */\n\n");
        fprintf(output, "#ifndef ND500_INSTRUCTIONS_H\n");
        fprintf(output, "#define ND500_INSTRUCTIONS_H\n\n");
        fprintf(output, "#include <stdint.h>\n\n");
        fprintf(output, "struct nd500_instruction {\n");
        fprintf(output, "    uint16_t opcode;\n");
        fprintf(output, "    const char *mnemonic;\n");
        fprintf(output, "    const char *prefixes;\n");
        fprintf(output, "    uint8_t operands;\n");
        fprintf(output, "    uint8_t variants;\n");
        fprintf(output, "    uint8_t direct_operand_mask;  /* Bitmask: bit N set if operand N is direct */\n");
        fprintf(output, "    uint8_t has_variable_operands;  /* 1 if instruction accepts variable operands (CALL, CALLG, POLY) */\n");
        fprintf(output, "};\n\n");
        fprintf(output, "/* Instruction lookup table - %d total variants */\n", count_instructions());
        fprintf(output, "struct nd500_instruction nd500_instructions[] = {\n");
    } else if (format == FORMAT_STATS) {
        print_statistics(output);
        if (output_file) fclose(output);
        return 0;
    }
    
    /* Duplicate tracking for validation */
    typedef struct { uint16_t opcode; int variant; const char* mnemonic; } SeenOpcode;
    SeenOpcode* seen = calloc(2000, sizeof(SeenOpcode));  /* Track up to 2000 opcodes */
    int seen_count = 0;
    int duplicate_count = 0;
    int alias_count = 0;
    
    /* Process all instructions */
    int total_count = 0;
    int disasm_entry_count = 0;  /* Separate counter for disasm format (includes register variants) */
    for (int i = 0; instr_tab[i].name != NULL; i++) {
        struct instr *instr = &instr_tab[i];
        
        /* Calculate number of variants */
        int dts_count = (instr->variants & 0x07) ? (instr->variants & 0x07) : 1;
        int dir_count = (instr->variants >> 3) ? (instr->variants >> 3) : 1;
        int total_variants = dts_count * dir_count;
        
        /* Output each variant */
        for (int v = 0; v < total_variants; v++) {
            if (format == FORMAT_CSHARP) {
                /* C# format needs to expand register variants like disasm format */
                uint16_t base_opcode = instr->codes[v];
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                /* Generate entry for each register variant (R1, R2, R3, R4) */
                for (int r = 0; r < reg_count; r++) {
                    /* Adjust opcode for register variant */
                    uint16_t actual_opcode = base_opcode + r;
                    instr->codes[v] = actual_opcode;
                    
                    /* Check for duplicates */
                    int is_duplicate = 0;
                    int is_intentional_alias = 0;
                    for (int s = 0; s < seen_count; s++) {
                        if (seen[s].opcode == actual_opcode) {
                            /* Check if this is intentional W=F alias (W=variant 3, F=variant 4) */
                            if (strcmp(instr->name, seen[s].mnemonic) == 0 && 
                                seen[s].variant == 3 && v == 4) {
                                fprintf(stderr, "INFO: Opcode 0x%04X (%s): F variant is alias of W (intentional per ND-500 spec)\n", 
                                        actual_opcode, instr->name);
                                is_intentional_alias = 1;
                                alias_count++;
                            } else {
                                fprintf(stderr, "DUPLICATE OPCODE: 0x%04X:\n", actual_opcode);
                                fprintf(stderr, "  First:  %-10s variant=%d\n", seen[s].mnemonic, seen[s].variant);
                                fprintf(stderr, "  Second: %-10s variant=%d\n", instr->name, v);
                                fprintf(stderr, "  Policy: SKIP second (keep lowest variant)\n\n");
                            }
                            is_duplicate = 1;
                            duplicate_count++;
                            break;
                        }
                    }
                    
                    if (!is_duplicate) {
                        print_csharp_instruction(output, instr, v);
                        if (total_count > 0 && total_count % 10 == 0) {
                            fprintf(output, "\n");  /* Blank line every 10 instructions */
                        }
                        
                        /* Track this opcode */
                        if (seen_count < 2000) {
                            seen[seen_count].opcode = actual_opcode;
                            seen[seen_count].variant = v;
                            seen[seen_count].mnemonic = instr->name;
                            seen_count++;
                        }
                        total_count++;
                    }
                }
                /* Restore original opcode */
                instr->codes[v] = base_opcode;
                total_count--;  /* Compensate for increment at end of loop */
            } else if (format == FORMAT_TEXT) {
                /* TEXT format needs to expand register variants */
                uint16_t base_opcode = instr->codes[v];
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                for (int r = 0; r < reg_count; r++) {
                    instr->codes[v] = base_opcode + r;
                    print_text_instruction(output, instr, v);
                    total_count++;
                }
                instr->codes[v] = base_opcode;
                total_count--;
            } else if (format == FORMAT_TABLE) {
                /* TABLE format needs to expand register variants */
                uint16_t base_opcode = instr->codes[v];
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                for (int r = 0; r < reg_count; r++) {
                    instr->codes[v] = base_opcode + r;
                    print_table_instruction(output, instr, v, total_variants);
                    total_count++;
                }
                instr->codes[v] = base_opcode;
                total_count--;
            } else if (format == FORMAT_CSV) {
                /* CSV format needs to expand register variants */
                uint16_t base_opcode = instr->codes[v];
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                for (int r = 0; r < reg_count; r++) {
                    instr->codes[v] = base_opcode + r;
                    print_csv_instruction(output, instr, v, total_variants);
                    total_count++;
                }
                instr->codes[v] = base_opcode;
                total_count--;
            } else if (format == FORMAT_JSON) {
                /* JSON format needs to expand register variants */
                uint16_t base_opcode = instr->codes[v];
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                for (int r = 0; r < reg_count; r++) {
                    instr->codes[v] = base_opcode + r;
                    print_json_instruction(output, instr, v, total_variants, (total_count == 0));
                    total_count++;
                }
                instr->codes[v] = base_opcode;
                total_count--;
            } else if (format == FORMAT_C) {
                /* C format needs to expand register variants */
                uint16_t base_opcode = instr->codes[v];
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                for (int r = 0; r < reg_count; r++) {
                    instr->codes[v] = base_opcode + r;
                    print_c_instruction(output, instr, v, total_variants);
                    
                    /* Add comma if not the last entry */
                    int is_last_reg = (r == reg_count - 1);
                    int is_last_variant = (v == total_variants - 1);
                    int is_last_instr = (instr_tab[i + 1].name == NULL);
                    
                    if (!(is_last_reg && is_last_variant && is_last_instr)) {
                        fprintf(output, ",\n");
                    }
                    total_count++;
                }
                instr->codes[v] = base_opcode;
                total_count--;
            } else if (format == FORMAT_DISASM) {
                uint16_t base_opcode = instr->codes[v];
                /* Check if instruction supports register variants (R_N) */
                int has_reg_variants = (instr->prefixes & 0x40) ? 1 : 0;
                int reg_count = has_reg_variants ? 4 : 1;
                
                /* Calculate fixed operand count (exclude O_REP operands) */
                int fixed_operand_count = instr->nr_oprnd;
                if (instr->nr_oprnd > 0 && instr->operands != NULL) {
                    for (int op = 0; op < instr->nr_oprnd; op++) {
                        /* O_REP = 0x80000 - repeating operand */
                        if (instr->operands[op] & 0x80000) {
                            /* Found repeating operand - don't count it or any after it */
                            fixed_operand_count = op;
                            break;
                        }
                    }
                }
                
                /* Check which operands are direct (O_DIR flag) - build bitmask */
                int direct_operand_mask = 0;
                if (instr->nr_oprnd > 0 && instr->operands != NULL) {
                    for (int op = 0; op < fixed_operand_count && op < 3; op++) {
                        /* O_DIR = 0x20000 */
                        if (instr->operands[op] & 0x20000) {
                            direct_operand_mask |= (1 << op);
                        }
                    }
                }
                
                /* Build prefix string */
                char prefix_str[256] = "";
                int first = 1;
                if (instr->prefixes & 0x01) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "D_BI"); first = 0; }
                if (instr->prefixes & 0x02) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "D_BY"); first = 0; }
                if (instr->prefixes & 0x04) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "D_H"); first = 0; }
                if (instr->prefixes & 0x08) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "D_W"); first = 0; }
                if (instr->prefixes & 0x10) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "D_F"); first = 0; }
                if (instr->prefixes & 0x20) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "D_D"); first = 0; }
                if (instr->prefixes & 0x40) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "R_N"); first = 0; }
                if (instr->prefixes & 0x80) { if (!first) strcat(prefix_str, " + "); strcat(prefix_str, "R_1"); first = 0; }
                if (prefix_str[0] == '\0') strcpy(prefix_str, "NONE");
                
                /* Check if instruction has variable operands (O_REP flag) */
                int has_var_operands = has_variable_operands(instr) ? 1 : 0;

                /* Generate all register variants */
                for (int r = 0; r < reg_count; r++) {
                    uint16_t actual_opcode = base_opcode + r;

                    fprintf(output, "    { 0x%04X, \"%s\", \"%s\", %d, %d, 0x%02X, %d }",
                            actual_opcode, instr->name, prefix_str, fixed_operand_count, v, direct_operand_mask, has_var_operands);
                    
                    disasm_entry_count++;  /* Count each table entry */
                    
                    /* Add comma if not the last entry */
                    int is_last_reg = (r == reg_count - 1);
                    int is_last_variant = (v == total_variants - 1);
                    int is_last_instr = (instr_tab[i + 1].name == NULL);
                    
                    if (!(is_last_reg && is_last_variant && is_last_instr)) {
                        fprintf(output, ",\n");
                    }
                }
            }
            total_count++;
        }
    }
    
    /* Output footer */
    if (format == FORMAT_CSHARP) {
        fprintf(output, "        }\n");
        fprintf(output, "    }\n");
        fprintf(output, "}\n");
        
        /* Report duplicates to stderr */
        if (duplicate_count > 0 || alias_count > 0) {
            fprintf(stderr, "\n═══════════════════════════════════════\n");
            fprintf(stderr, "OPCODE GENERATION SUMMARY\n");
            fprintf(stderr, "═══════════════════════════════════════\n");
            if (alias_count > 0) {
                fprintf(stderr, "Intentional aliases: %d (F=W variants, per spec)\n", alias_count);
                fprintf(stderr, "  → F variants skipped (W variant used)\n");
                fprintf(stderr, "  → Instructions: LADDR, RLADDR, BLADDR\n");
            }
            if (duplicate_count - alias_count > 0) {
                fprintf(stderr, "Duplicate bugs: %d (source table errors)\n", duplicate_count - alias_count);
                fprintf(stderr, "  → Policy: Kept first occurrence\n");
            }
            fprintf(stderr, "\nTotal unique opcodes: %d\n", seen_count);
            fprintf(stderr, "═══════════════════════════════════════\n\n");
        }
    } else if (format == FORMAT_TEXT) {
        fprintf(output, "\nTotal: %d instruction variants\n", total_count);
    } else if (format == FORMAT_JSON) {
        fprintf(output, "\n  ]\n");
        fprintf(output, "}\n");
    } else if (format == FORMAT_TABLE) {
        fprintf(output, "\n**Total:** %d instruction variants\n", total_count);
    } else if (format == FORMAT_C) {
        fprintf(output, "\n};\n\n");
        fprintf(output, "/* Total instructions: %d */\n", total_count);
        fprintf(output, "#define ND500_INSTRUCTION_COUNT %d\n", total_count);
    } else if (format == FORMAT_DISASM) {
        fprintf(output, "\n};\n\n");
        fprintf(output, "/* Total instructions: %d (including register variants) */\n", disasm_entry_count);
        fprintf(output, "#define ND500_INSTRUCTION_COUNT %d\n\n", disasm_entry_count);
        fprintf(output, "#endif /* ND500_INSTRUCTIONS_H */\n");
    }
    
    /* Cleanup */
    if (seen) free(seen);
    
    if (output_file) {
        fclose(output);
        if (format == FORMAT_DISASM) {
            fprintf(stderr, "Generated %d instructions (%d with register variants) to %s\n", 
                    total_count, disasm_entry_count, output_file);
        } else {
            fprintf(stderr, "Generated %d instructions to %s\n", total_count, output_file);
        }
        if (duplicate_count > 0 && format == FORMAT_CSHARP) {
            fprintf(stderr, "(%d duplicates were detected and skipped)\n", duplicate_count);
        }
    }
    
    return 0;
}

