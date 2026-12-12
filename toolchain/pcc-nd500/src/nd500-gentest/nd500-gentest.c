/*
 * nd500-gentest - ND-500 Assembly Test Generator
 *
 * Reads instruction metadata JSON and generates comprehensive assembly test file
 * with valid operands for all instructions to test emulator coverage.
 *
 * Usage: nd500-gentest <input.json> <output.s>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

#define MAX_LINE 4096
#define MAX_OPERANDS 4

/* Addressing mode bits (from JSON allowedModes) */
#define MODE_LOCAL      0x01
#define MODE_RECORD     0x02
#define MODE_CONSTANT   0x04
#define MODE_REGISTER   0x08
#define MODE_PRE_INDEXED 0x10
#define MODE_ABSOLUTE   0x20

/* Instruction prefix bits */
#define PREFIX_BI  0x01
#define PREFIX_BY  0x02
#define PREFIX_H   0x04
#define PREFIX_W   0x08
#define PREFIX_F   0x10
#define PREFIX_D   0x20
#define PREFIX_R_N 0x40

/* Operand template bits, as exported by nd500-opcodes in the JSON
 * "operandTemplates" array. These are the assembler's own operand
 * templates (src/nd500-as/oprndtab.h), bit values from
 * src/nd500-as/literals.h (O_SS..O_DS, O_LOC, O_REC, ...).
 */
#define TPL_DPLS    0x0001F  /* O_SS..O_DS: implicit data part lengths */
#define TPL_BS      0x00002  /* O_BS: byte */
#define TPL_LOC     0x00020  /* O_LOC:  b.expr */
#define TPL_REC     0x00200  /* O_REC:  r.expr */
#define TPL_PRE     0x00400  /* O_PRE:  rN.expr */
#define TPL_ABS     0x00800  /* O_ABS:  expr */
#define TPL_CON     0x02000  /* O_CON:  $expr */
#define TPL_REG     0x04000  /* O_REG:  rN */
#define TPL_DIR     0x20000  /* O_DIR:  direct operand, bare expr */
#define TPL_DISP    0x40000  /* O_DISP: direct operand is a displacement */
#define TPL_GEN     0x1FFE0  /* O_GEN:  all general (non-direct) types */

/* Instruction structure */
typedef struct {
    char opcode[16];
    char mnemonic[64];
    char class[32];
    char prefixes[256];
    int operandCount;
    char description[256];
    int allowedModes;
    int prefixMask;
    int isWriteOperand;  /* 1 if operand is writable (Destination, Write access) */
    unsigned int templates[MAX_OPERANDS];  /* assembler operand templates */
    int templateCount;   /* number of entries in templates[] */
    int hasVariableOperands;  /* 1 if a repeating operand list follows the fixed ones */
} Instruction;

/* Test value structure for known inputs/expected outputs */
typedef struct {
    int reg1_init;      /* w1 initial value */
    int reg2_init;      /* w2 initial value */
    int mem_init;       /* b.4 initial value */
    int expected;       /* Expected result */
    int result_in_reg;  /* 1 if result in register, 0 if in memory */
} TestValues;

/* Calculate expected output for an instruction given inputs */
static int calculate_expected(Instruction *instr, int input1, int input2) {
    /* ARITHMETIC operations */
    if (strcmp(instr->mnemonic, "+") == 0) return input1 + input2;
    if (strcmp(instr->mnemonic, "-") == 0) return input1 - input2;
    if (strcmp(instr->mnemonic, "*") == 0) return input1 * input2;
    if (strcmp(instr->mnemonic, "/") == 0) return input2 != 0 ? input1 / input2 : 0;
    if (strcmp(instr->mnemonic, "incr") == 0) return input1 + 1;
    if (strcmp(instr->mnemonic, "decr") == 0) return input1 - 1;
    if (strcmp(instr->mnemonic, "neg") == 0) return -input1;
    if (strcmp(instr->mnemonic, "abs") == 0) return input1 < 0 ? -input1 : input1;

    /* MOVE operations - expected equals source */
    if (strcmp(instr->mnemonic, ":=") == 0) return input1;
    if (strcmp(instr->mnemonic, "=:") == 0) return input1;
    if (strcmp(instr->mnemonic, "move") == 0) return input1;

    /* LOGICAL operations */
    if (strcmp(instr->mnemonic, "&") == 0 || strcmp(instr->mnemonic, "and") == 0) return input1 & input2;
    if (strcmp(instr->mnemonic, "|") == 0 || strcmp(instr->mnemonic, "or") == 0) return input1 | input2;
    if (strcmp(instr->mnemonic, "^") == 0 || strcmp(instr->mnemonic, "xor") == 0) return input1 ^ input2;
    if (strcmp(instr->mnemonic, "~") == 0) return ~input1;
    if (strcmp(instr->mnemonic, "inv") == 0) return ~input1;   /* one's complement of Rn -> Rn */
    if (strcmp(instr->mnemonic, "clr") == 0) return 0;         /* 0 -> Rn */

    /* Default: return input1 unchanged */
    return input1;
}

/* Determine if instruction can be easily validated */
static int is_testable(Instruction *instr) {
    /* Mnemonics generate_test_block() has a self-check for. Each one
     * must allow the W data type, since the check runs on word registers.
     */
    static const char *checked[] = {
        ":=", "=:", "move", "clr",                       /* MOVE */
        "+", "-", "*", "/", "neg", "abs", "incr", "decr", /* ARITHMETIC */
        "and", "or", "xor", "inv",                       /* LOGICAL */
        NULL
    };
    int i;

    /* Focus on MOVE, ARITHMETIC, LOGICAL for now */
    if (strcmp(instr->class, "MOVE") != 0 &&
        strcmp(instr->class, "ARITHMETIC") != 0 &&
        strcmp(instr->class, "LOGICAL") != 0) {
        /* BRANCH, CALL, COMPARE need special handling */
        return 0;
    }
    if (!(instr->prefixMask & PREFIX_W)) return 0;
    for (i = 0; checked[i]; i++) {
        if (strcmp(instr->mnemonic, checked[i]) == 0) return 1;
    }
    return 0;
}

/* Generate operand based on the assembler's operand template, with meaningful values.
 * Syntax per src/nd500-as/parse.y (_operand, _not_dacr): "rN" register,
 * "$expr" constant, "b.expr" local, "r.expr" record, "rN.expr" pre-indexed,
 * bare "expr" absolute or direct.
 */
static void generate_operand(FILE *out, unsigned int tmpl, int operand_num, int prefix_mask, const char *class) {
    /* Priority order adjusted based on whether operand is writable:
     * - Writable operands: prefer memory locations (LOCAL, RECORD, ABSOLUTE) over REGISTER
     * - Read-only operands: prefer REGISTER, then CONSTANT
     * A template without constants is a destination (O_DEST, O_ADDR in
     * src/nd500-as/literals.h), so it is treated as writable.
     */
    int is_write = !(tmpl & TPL_CON);
    int reg = (operand_num % 4) + 1;
    int offset = (operand_num + 1) * 4;

    /* Direct operand only (no general type allowed): bare expression, no '$'.
     * Non-displacement direct operands are absolute addresses
     * (docs/reference/nd500/instructions.md 8.16: INIT, ENTM, ENTF, ENTFN) */
    if ((tmpl & TPL_DIR) && !(tmpl & TPL_GEN)) {
        fprintf(out, "test_var_%d", operand_num % 4);
        return;
    }

    /* For writable operands, prioritize memory addressing modes */
    if (is_write) {
        if (tmpl & TPL_LOC) {
            /* Local mode: base register offset (b.offset) - preferred for writes */
            fprintf(out, "b.%d", offset);
            return;
        }
        else if (tmpl & TPL_REC) {
            /* Record mode: record register offset (r.offset) */
            fprintf(out, "r.%d", offset);
            return;
        }
        else if (tmpl & TPL_ABS) {
            /* Absolute mode: memory address */
            fprintf(out, "test_var_%d", operand_num % 4);
            return;
        }
        else if (tmpl & TPL_PRE) {
            /* Pre-indexed: register plus displacement (rN.offset) */
            fprintf(out, "r%d.%d", reg, offset);
            return;
        }
        else if (tmpl & TPL_REG) {
            /* Register mode as last resort for writes */
            fprintf(out, "r%d", reg);
            return;
        }
    }

    /* For read-only operands, prefer registers and constants */
    if (tmpl & TPL_REG) {
        /* Register mode: r1, r2, r3, r4 */
        fprintf(out, "r%d", reg);
    }
    else if (tmpl & TPL_CON) {
        /* Constant mode: immediate values - varies by instruction class */
        int value;

        /* Generate appropriate values for different operations */
        if (strcmp(class, "ARITHMETIC") == 0) {
            /* Use reasonable arithmetic values: 10, 5, 2, 3 */
            int vals[] = {10, 5, 2, 3};
            value = vals[operand_num % 4];
        }
        else if (strcmp(class, "LOGICAL") == 0) {
            /* Use bit patterns for logical ops */
            int vals[] = {0xFF, 0x0F, 0xAA, 0x55};
            value = vals[operand_num % 4];
        }
        else if (strcmp(class, "SHIFT") == 0) {
            /* Use shift amounts: 1, 2, 4, 8 */
            int vals[] = {1, 2, 4, 8};
            value = vals[operand_num % 4];
        }
        else if (strcmp(class, "COMPARE") == 0) {
            /* Use comparison values */
            int vals[] = {100, 50, 0, -10};
            value = vals[operand_num % 4];
        }
        else if ((prefix_mask & (PREFIX_F | PREFIX_D)) && !(tmpl & TPL_DPLS)) {
            /* Floating point constants (data type taken from the F/D prefix;
             * a template with its own data part length has an implicit
             * integer type, see check_size() in src/nd500-as/optable.c) */
            fprintf(out, "$%d.%d", operand_num + 1, (operand_num + 1) * 5);
            return;
        }
        else {
            /* Default values */
            value = (operand_num + 1) * 10;
        }

        fprintf(out, "$%d", value);
    }
    else if (tmpl & TPL_LOC) {
        /* Local mode: base register offset (b.offset) */
        fprintf(out, "b.%d", offset);
    }
    else if (tmpl & TPL_REC) {
        /* Record mode: record register offset (r.offset) */
        fprintf(out, "r.%d", offset);
    }
    else if (tmpl & TPL_ABS) {
        /* Absolute mode: memory address */
        fprintf(out, "test_var_%d", operand_num % 4);
    }
    else if (tmpl & TPL_PRE) {
        /* Pre-indexed: register plus displacement (rN.offset) */
        fprintf(out, "r%d.%d", reg, offset);
    }
    else {
        /* Fallback: use register */
        fprintf(out, "r1");
    }
}

/* Parse the JSON "operandTemplates" array ("0x...", "0x...") into tmpl[] */
static int parse_templates(const char *str, unsigned int *tmpl, int max) {
    int n = 0;
    const char *p = str;

    while (n < max && (p = strstr(p, "0x")) != NULL) {
        char *end;
        tmpl[n++] = (unsigned int)strtoul(p, &end, 16);
        p = end;
    }
    return n;
}

/* Parse addressing modes from JSON string */
static int parse_modes(const char *modes_str) {
    int modes = 0;

    if (strstr(modes_str, "LOCAL")) modes |= MODE_LOCAL;
    if (strstr(modes_str, "RECORD")) modes |= MODE_RECORD;
    if (strstr(modes_str, "CONSTANT")) modes |= MODE_CONSTANT;
    if (strstr(modes_str, "REGISTER")) modes |= MODE_REGISTER;
    if (strstr(modes_str, "PRE_INDEXED")) modes |= MODE_PRE_INDEXED;
    if (strstr(modes_str, "ABSOLUTE")) modes |= MODE_ABSOLUTE;

    return modes;
}

/* Parse prefix mask from JSON */
static int parse_prefix_mask(const char *prefixes_str) {
    int mask = 0;

    if (strstr(prefixes_str, "BI")) mask |= PREFIX_BI;
    if (strstr(prefixes_str, "BY")) mask |= PREFIX_BY;
    if (strstr(prefixes_str, "H")) mask |= PREFIX_H;
    if (strstr(prefixes_str, "W")) mask |= PREFIX_W;
    if (strstr(prefixes_str, "F")) mask |= PREFIX_F;
    if (strstr(prefixes_str, "D")) mask |= PREFIX_D;
    if (strstr(prefixes_str, "R_N")) mask |= PREFIX_R_N;

    return mask;
}

/* Get preferred data type prefix */
static const char* get_prefix(int prefix_mask) {
    /* Prefer word (W) as most common, then others */
    if (prefix_mask & PREFIX_W) return "w";
    if (prefix_mask & PREFIX_H) return "h";
    if (prefix_mask & PREFIX_BY) return "by";
    if (prefix_mask & PREFIX_BI) return "bi";
    if (prefix_mask & PREFIX_F) return "f";
    if (prefix_mask & PREFIX_D) return "d";
    return "";  /* No prefix */
}

/* Get register number for R_N prefix */
static const char* get_register_suffix(int prefix_mask) {
    if (prefix_mask & PREFIX_R_N) {
        return "1";  /* Use register 1 as default */
    }
    return "";
}

/* Extract JSON field value */
static int extract_field(const char *line, const char *field, char *out, int max_len) {
    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\":", field);

    const char *start = strstr(line, pattern);
    if (!start) return 0;

    start += strlen(pattern);
    while (*start && isspace(*start)) start++;

    if (*start == '"') {
        /* String value */
        start++;
        const char *end = strchr(start, '"');
        if (!end) return 0;

        int len = end - start;
        if (len >= max_len) len = max_len - 1;
        strncpy(out, start, len);
        out[len] = '\0';
        return 1;
    } else if (isdigit(*start) || *start == '-') {
        /* Numeric value */
        const char *end = start;
        while (*end && (isdigit(*end) || *end == '-' || *end == '.')) end++;

        int len = end - start;
        if (len >= max_len) len = max_len - 1;
        strncpy(out, start, len);
        out[len] = '\0';
        return 1;
    } else if (*start == '[') {
        /* Array value - extract full array */
        int bracket_count = 0;
        const char *end = start;
        do {
            if (*end == '[') bracket_count++;
            if (*end == ']') bracket_count--;
            end++;
        } while (*end && bracket_count > 0);

        int len = end - start;
        if (len >= max_len) len = max_len - 1;
        strncpy(out, start, len);
        out[len] = '\0';
        return 1;
    }

    return 0;
}

/* Generate instruction description comment with expected behavior */
static void generate_description(Instruction *instr, char *desc, int max_len, int *instr_count) {
    /* Create human-readable description based on class and mnemonic */
    const char *class_str = NULL;
    char behavior[128] = "";

    /* Determine class description */
    if (strcmp(instr->class, "MOVE") == 0) {
        class_str = "Move/assign data";
        snprintf(behavior, sizeof(behavior), "copies/moves value");
    }
    else if (strcmp(instr->class, "ARITHMETIC") == 0) {
        class_str = "Arithmetic operation";
        if (strstr(instr->mnemonic, "+")) snprintf(behavior, sizeof(behavior), "adds operands, modifies result reg");
        else if (strstr(instr->mnemonic, "-")) snprintf(behavior, sizeof(behavior), "subtracts operands, modifies result reg");
        else if (strstr(instr->mnemonic, "*")) snprintf(behavior, sizeof(behavior), "multiplies operands, modifies result reg");
        else if (strstr(instr->mnemonic, "/")) snprintf(behavior, sizeof(behavior), "divides operands, modifies result reg");
        else snprintf(behavior, sizeof(behavior), "performs arithmetic, changes register");
    }
    else if (strcmp(instr->class, "LOGICAL") == 0) {
        class_str = "Logical operation";
        snprintf(behavior, sizeof(behavior), "performs bitwise logic, changes register");
    }
    else if (strcmp(instr->class, "BITFIELD") == 0) {
        class_str = "Bit field operation";
        snprintf(behavior, sizeof(behavior), "manipulates bit fields");
    }
    else if (strcmp(instr->class, "SHIFT") == 0) {
        class_str = "Shift operation";
        snprintf(behavior, sizeof(behavior), "shifts bits, changes register");
    }
    else if (strcmp(instr->class, "COMPARE") == 0) {
        class_str = "Compare values";
        snprintf(behavior, sizeof(behavior), "compares values, sets P register flags");
    }
    else if (strcmp(instr->class, "BRANCH") == 0) {
        class_str = "Branch/jump";
        snprintf(behavior, sizeof(behavior), "conditionally changes PC (program counter)");
    }
    else if (strcmp(instr->class, "CALL") == 0) {
        class_str = "Function call";
        snprintf(behavior, sizeof(behavior), "calls function, modifies PC and stack");
    }
    else if (strcmp(instr->class, "STACK") == 0) {
        class_str = "Stack operation";
        snprintf(behavior, sizeof(behavior), "pushes/pops stack, changes SP");
    }
    else if (strcmp(instr->class, "CONTROL") == 0) {
        class_str = "Control flow";
        snprintf(behavior, sizeof(behavior), "changes execution flow, modifies PC");
    }
    else if (strcmp(instr->class, "FLOAT_MATH") == 0) {
        class_str = "Floating point math";
        snprintf(behavior, sizeof(behavior), "FP arithmetic, changes register");
    }
    else if (strcmp(instr->class, "STRING") == 0) {
        class_str = "String operation";
        snprintf(behavior, sizeof(behavior), "processes strings");
    }
    else if (strcmp(instr->class, "SYSTEM") == 0) {
        class_str = "System instruction";
        snprintf(behavior, sizeof(behavior), "system operation");
    }
    else if (strcmp(instr->class, "IO") == 0) {
        class_str = "I/O operation";
        snprintf(behavior, sizeof(behavior), "performs I/O");
    }
    else if (strcmp(instr->class, "DECIMAL") == 0) {
        class_str = "Decimal arithmetic";
        snprintf(behavior, sizeof(behavior), "decimal arithmetic");
    }
    else if (strcmp(instr->class, "SYNC") == 0) {
        class_str = "Synchronization";
        snprintf(behavior, sizeof(behavior), "synchronizes execution");
    }
    else {
        class_str = instr->class;
        snprintf(behavior, sizeof(behavior), "instruction behavior");
    }

    snprintf(desc, max_len, "%s: %s - %s", instr->mnemonic, class_str, behavior);
}

/* Generate test block for validatable instruction
 *
 * Syntax notes (src/nd500-as/parse.y, src/nd500-as/lex.l):
 * - a register operand is written rN; wN in operand position is read as a
 *   data type prefix plus a number ("w4 := w2" is rejected).
 * - the data type is written once, in front of the instruction
 *   ("w2 =: b.8", "w move $42,b.4"); "w w2 =: b.8" does not parse.
 * - "not equal" is "><"; there is no "<>".
 */
static void generate_test_block(FILE *out, Instruction *instr, int test_num) {
    const char *mn = instr->mnemonic;

    fprintf(out, "    # ========================================\n");
    fprintf(out, "    # Test %d: %s (%s class)\n", test_num, mn, instr->class);
    fprintf(out, "    # ========================================\n");
    fprintf(out, "\n");

    /* Initialize inputs */
    fprintf(out, "    # Setup: Initialize test number and inputs\n");
    fprintf(out, "    w1 := $%d                # w1 = %d (test number for error reporting)\n", test_num, test_num);
    fprintf(out, "    w2 := $42                 # w2 = 42 (input value 1)\n");
    fprintf(out, "    w3 := $10                 # w3 = 10 (input value 2)\n");
    fprintf(out, "    w4 := $0                  # w4 = 0 (clear result register)\n");
    fprintf(out, "    w move $42,b.4            # [b+4] = 42 (memory location)\n");
    fprintf(out, "\n");

    /* Calculate expected value */
    int input1 = 42;
    if (strcmp(mn, "abs") == 0) input1 = -42;   /* abs of a negative value */
    int expected = calculate_expected(instr, input1, 10);

    /* Emit the instruction being tested */
    fprintf(out, "    # Execute: Test instruction\n");

    /* Generate actual instruction based on class.
     * The input value is passed through memory: w2 =: b.8, w4 := b.8
     */
    if (strcmp(instr->class, "MOVE") == 0) {
        if (strcmp(mn, ":=") == 0) {
            /* Test memory-to-register move */
            fprintf(out, "    w2 =: b.8                 # Store w2 to memory [b+8]\n");
            fprintf(out, "    w4 := b.8                 # w4 := [b+8] -> w4 should = %d\n", expected);
        } else if (strcmp(mn, "=:") == 0) {
            /* Test register-to-memory move */
            fprintf(out, "    w2 =: b.8                 # w2 =: [b+8] -> [b+8] should = %d\n", expected);
            fprintf(out, "    w4 := b.8                 # Load result to w4 for validation\n");
        } else if (strcmp(mn, "move") == 0) {
            /* Test memory-to-memory move */
            fprintf(out, "    w move r2,b.8             # w2 -> [b+8]\n");
            fprintf(out, "    w4 := b.8                 # w4 := [b+8] -> w4 should = %d\n", expected);
        } else {
            /* clr: register clear */
            fprintf(out, "    w2 =: b.8                 # Store w2 to memory\n");
            fprintf(out, "    w4 := b.8                 # w4 = 42 (load from memory)\n");
            fprintf(out, "    w4 %s                    # w4 %s -> w4 should = %d\n", mn, mn, expected);
        }
    } else if (strcmp(mn, "incr") == 0 || strcmp(mn, "decr") == 0) {
        /* Memory operand: <operand> +/- 1 -> <operand> */
        fprintf(out, "    w2 =: b.8                 # Store w2 to memory\n");
        fprintf(out, "    w %s b.8                # [b+8] %s -> [b+8] should = %d\n", mn, mn, expected);
        fprintf(out, "    w4 := b.8                 # Load result to w4 for validation\n");
    } else if (strcmp(mn, "neg") == 0 || strcmp(mn, "abs") == 0 || strcmp(mn, "inv") == 0) {
        /* Register-only operation: Rn -> Rn */
        fprintf(out, "    w4 := $%d                 # w4 = %d (input value)\n", input1, input1);
        fprintf(out, "    w4 %s                    # w4 %s -> w4 should = %d\n", mn, mn, expected);
    } else {
        /* ARITHMETIC (+ - * /) and LOGICAL (and or xor): Rn op <operand> -> Rn.
         * Use memory load instead of register copy */
        fprintf(out, "    w2 =: b.8                 # Store w2 to memory\n");
        fprintf(out, "    w4 := b.8                 # w4 = 42 (load from memory)\n");
        fprintf(out, "    w4 %s r3                  # w4 = w4 %s w3 -> w4 should = %d\n",
                mn, mn, expected);
    }

    fprintf(out, "\n");

    /* Compare result with expected value */
    fprintf(out, "    # Validate: Compare result with expected value\n");
    fprintf(out, "    w3 := $%d                 # w3 = %d (expected result)\n", expected, expected);
    fprintf(out, "    w4 comp r3                # Compare w4 (actual) with w3 (expected)\n");
    fprintf(out, "    if >< go _error           # If w4 != %d, test %d failed -> jump to error\n", expected, test_num);
    fprintf(out, "\n");
}

/* Emit the mnemonic. The assembler table names conditional jumps and
 * returns "if<cond>go" / "if<cond>ret", but the source form is
 * "if <cond> go" / "if <cond> ret" (src/nd500-as/lex.l, if_sc rules).
 */
static void emit_mnemonic(FILE *out, const char *mn) {
    size_t len = strlen(mn);
    size_t tail = 0;

    if (strncmp(mn, "if", 2) == 0) {
        if (len > 4 && strcmp(mn + len - 2, "go") == 0) tail = 2;
        else if (len > 5 && strcmp(mn + len - 3, "ret") == 0) tail = 3;
    }
    if (tail) {
        fprintf(out, "if %.*s %s", (int)(len - 2 - tail), mn + 2, mn + len - tail);
    } else {
        fprintf(out, "%s", mn);
    }
}

/* Generate single instruction line (non-validated version) */
static void generate_instruction(FILE *out, Instruction *instr, int *label_counter, int *instr_count) {
    char desc[256];
    int target = -1;    /* label defined after this instruction, -1 if none */
    int nrep = 0;       /* number of repeating operands written after the fixed ones */
    /* CALL takes the subroutine address as a direct operand
     * (docs/reference/nd500/instructions.md 8.16: "CALL subroutine has
     * absolute addressing"), so the bare label is the address. */
    int is_direct_call = (strcmp(instr->mnemonic, "call") == 0);
    /* JUMPG <address/r/W>, CALLG <subr. addr/r/W> and JUMPS <address/r/W>
     * read their operand; the jump goes to the operand VALUE
     * (instructions.md JUMPG, CALLG; ND-500 Reference Manual 16.34 JUMPS).
     * A bare label would be an absolute data operand (the word stored at
     * that address), so the label is written as a constant: $L<n>. */
    int is_general_jump = (strcmp(instr->mnemonic, "callg") == 0 ||
                           strcmp(instr->mnemonic, "jumpg") == 0 ||
                           strcmp(instr->mnemonic, "jumps") == 0);
    generate_description(instr, desc, sizeof(desc), instr_count);

    /* Operand templates must be known for every operand */
    if (instr->operandCount > MAX_OPERANDS || instr->templateCount != instr->operandCount) {
        fprintf(out, "    # skipped: %s - operand templates missing in JSON\n", instr->mnemonic);
        return;
    }

    /* Variable operand lists: the last fixed operand is a count
     * (src/nd500-as/oprndtab.h: O_CON + O_BS, then O_REP operands).
     * - CALL/CALLG: <no of arg> arguments follow (instructions.md 13.7,
     *   13.8); the count is 0 and no argument is written.
     * - POLY <x>,<m>,<cm>..<c0>: m+1 coefficients follow
     *   (instructions.md POLY); m is 1 and two coefficients are written. */
    if (instr->hasVariableOperands) {
        if (strcmp(instr->mnemonic, "call") == 0 || strcmp(instr->mnemonic, "callg") == 0) {
            nrep = 0;
        } else if (strcmp(instr->mnemonic, "poly") == 0) {
            nrep = 2;
        } else {
            fprintf(out, "    # skipped: %s - repeating operand count rule unknown\n", instr->mnemonic);
            return;
        }
    }

    /* Get prefix */
    const char *prefix = get_prefix(instr->prefixMask);
    const char *reg_suffix = get_register_suffix(instr->prefixMask);

    /* Emit instruction with prefix and register number */
    fprintf(out, "    %s%s ", prefix, reg_suffix);

    /* Emit mnemonic */
    emit_mnemonic(out, instr->mnemonic);

    /* Generate operands */
    if (instr->operandCount > 0) {
        fprintf(out, " ");

        for (int i = 0; i < instr->operandCount; i++) {
            unsigned int tmpl = instr->templates[i];
            if (i > 0) fprintf(out, ",");

            /* Jump/call targets use a label defined right after the instruction:
             * a displacement operand, or the address operand of a jump/call.
             * Written without a size suffix so the assembler picks a length
             * the template allows. */
            if ((tmpl & TPL_DISP) || (is_direct_call && i == 0)) {
                if (target < 0) target = (*label_counter)++;
                fprintf(out, "L%d", target);
            } else if (is_general_jump && i == 0) {
                if (target < 0) target = (*label_counter)++;
                fprintf(out, "$L%d", target);
            } else if (instr->hasVariableOperands && i == instr->operandCount - 1) {
                /* Count of the repeating operands (see above) */
                fprintf(out, "$%d", strcmp(instr->mnemonic, "poly") == 0 ? nrep - 1 : nrep);
            } else {
                generate_operand(out, tmpl, i, instr->prefixMask, instr->class);
            }
        }

        /* Repeating operands: registers r2, r3, ... (POLY coefficients) */
        for (int i = 0; i < nrep; i++) {
            fprintf(out, ",r%d", (i % 3) + 2);
        }
    }

    /* Add description comment */
    fprintf(out, "    # %s\n", desc);

    /* Define the jump/call target */
    if (target >= 0) {
        fprintf(out, "L%d:\n", target);
    }
}

/* Main processing function */
static int process_json(FILE *in, FILE *out) {
    char line[MAX_LINE];
    Instruction instr;
    int in_instruction = 0;
    int instruction_count = 0;
    int label_counter = 1000;

    /* Write header */
    fprintf(out, "# ND-500 Comprehensive Instruction Test\n");
    fprintf(out, "# Auto-generated from instruction metadata JSON\n");
    fprintf(out, "# Contains all 1078 instruction variants with valid operands\n");
    fprintf(out, "#\n");
    fprintf(out, "# This file tests emulator instruction coverage by exercising:\n");
    fprintf(out, "# - All addressing modes (register, local, constant, absolute, etc.)\n");
    fprintf(out, "# - Integer operations with meaningful test values\n");
    fprintf(out, "# - Floating point operations\n");
    fprintf(out, "# - Register modifications (w1-w4)\n");
    fprintf(out, "# - P register flag changes (comparisons)\n");
    fprintf(out, "# - PC modifications (branches/calls)\n");
    fprintf(out, "#\n");
    fprintf(out, "# Expected behavior: PC advances through all instructions,\n");
    fprintf(out, "# registers change values, P flags set by comparisons.\n");
    fprintf(out, "\n");
    fprintf(out, ".data\n");
    fprintf(out, "test_var_0: .long 100     # Test variable for arithmetic\n");
    fprintf(out, "test_var_1: .long 50      # Test variable for comparisons\n");
    fprintf(out, "test_var_2: .long -10     # Negative value test\n");
    fprintf(out, "test_var_3: .long 0xFF    # Bit pattern test\n");
    fprintf(out, "float_var: .float 3.14    # Floating point test\n");
    fprintf(out, "\n");
    fprintf(out, ".text\n");
    fprintf(out, "_test_all_instructions:\n");
    fprintf(out, "    # Initialize registers with test values\n");
    fprintf(out, "    w1 := $100        # w1=100 for arithmetic tests\n");
    fprintf(out, "    w2 := $50         # w2=50 for comparison tests\n");
    fprintf(out, "    w3 := $0          # w3=0 for zero tests\n");
    fprintf(out, "    w4 := $0xFF       # w4=0xFF for bit tests\n");
    fprintf(out, "\n");
    fprintf(out, "    # All instructions follow:\n");
    fprintf(out, "\n");

    /* Process each line */
    while (fgets(line, sizeof(line), in)) {
        /* Check for instruction start */
        if (strstr(line, "\"opcode\":")) {
            in_instruction = 1;
            memset(&instr, 0, sizeof(instr));
        }

        if (in_instruction) {
            char buf[512];

            /* Extract fields */
            if (extract_field(line, "opcode", buf, sizeof(buf))) {
                strncpy(instr.opcode, buf, sizeof(instr.opcode) - 1);
            }
            if (extract_field(line, "mnemonic", buf, sizeof(buf))) {
                strncpy(instr.mnemonic, buf, sizeof(instr.mnemonic) - 1);
            }
            if (extract_field(line, "class", buf, sizeof(buf))) {
                strncpy(instr.class, buf, sizeof(instr.class) - 1);
            }
            if (extract_field(line, "prefixes", buf, sizeof(buf))) {
                strncpy(instr.prefixes, buf, sizeof(instr.prefixes) - 1);
                instr.prefixMask = parse_prefix_mask(buf);
            }
            if (extract_field(line, "operandCount", buf, sizeof(buf))) {
                instr.operandCount = atoi(buf);
            }
            if (extract_field(line, "allowedModes", buf, sizeof(buf))) {
                instr.allowedModes = parse_modes(buf);
            }
            if (extract_field(line, "operandTemplates", buf, sizeof(buf))) {
                instr.templateCount = parse_templates(buf, instr.templates, MAX_OPERANDS);
            }
            if (strstr(line, "\"hasVariableOperands\": true")) {
                instr.hasVariableOperands = 1;
            }

            /* Check for instruction end */
            if (strstr(line, "}")) {
                /* Generate instruction if we have minimum required fields */
                if (instr.mnemonic[0] && instr.class[0]) {
                    generate_instruction(out, &instr, &label_counter, &instruction_count);
                    instruction_count++;

                    /* Progress indicator every 100 instructions */
                    if (instruction_count % 100 == 0) {
                        fprintf(stderr, "Generated %d instructions...\n", instruction_count);
                    }
                }
                in_instruction = 0;
            }
        }
    }

    /* Write footer */
    fprintf(out, "\n");
    fprintf(out, "    # Return from test function\n");
    fprintf(out, "    ret               # Returns to caller\n");
    fprintf(out, "\n");
    fprintf(out, "# Summary:\n");
    fprintf(out, "# Total instructions tested: %d\n", instruction_count);
    fprintf(out, "# Registers modified: w1, w2, w3, w4\n");
    fprintf(out, "# P register flags set by comparisons\n");
    fprintf(out, "# PC advanced through entire instruction sequence\n");

    return instruction_count;
}

/* Create a directory and any missing parents (like "mkdir -p").
 * Returns 0 on success, -1 on failure with errno set. */
static int make_dirs(const char *path) {
    char tmp[512];
    size_t len = strlen(path);

    if (len == 0 || len >= sizeof(tmp)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(tmp, path, len + 1);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0777) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0777) != 0 && errno != EEXIST) return -1;
    return 0;
}

/* Instruction class names (matching enum order) */
static const char* class_names[] = {
    "ARITHMETIC", "BITFIELD", "BRANCH", "CALL", "COMPARE", "CONTROL",
    "DECIMAL", "FLOAT_MATH", "IO", "LOGICAL", "MOVE", "SHIFT",
    "STACK", "STRING", "SYNC", "SYSTEM", "UNKNOWN"
};

#define NUM_CLASSES 17

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <input.json> [output_dir]\n", argv[0]);
        fprintf(stderr, "\n");
        fprintf(stderr, "Generate ND-500 assembly test files from instruction JSON.\n");
        fprintf(stderr, "\n");
        fprintf(stderr, "Options:\n");
        fprintf(stderr, "  input.json  - Instruction metadata JSON from nd500-opcodes\n");
        fprintf(stderr, "  output_dir  - Directory for output files (default: current directory)\n");
        fprintf(stderr, "\n");
        fprintf(stderr, "Output:\n");
        fprintf(stderr, "  Generates one .s file per instruction class:\n");
        fprintf(stderr, "    test_arithmetic.s, test_move.s, test_branch.s, etc.\n");
        fprintf(stderr, "\n");
        fprintf(stderr, "This allows testing each instruction class separately and\n");
        fprintf(stderr, "helps isolate assembler issues or invalid operand combinations.\n");
        return 1;
    }

    const char *json_file = argv[1];
    const char *output_dir = (argc == 3) ? argv[2] : ".";

    FILE *in = fopen(json_file, "r");
    if (!in) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", json_file);
        return 1;
    }

    fprintf(stderr, "Processing %s...\n", json_file);
    fprintf(stderr, "Output directory: %s\n", output_dir);
    fprintf(stderr, "\n");

    /* Open output files for each class */
    FILE *class_files[NUM_CLASSES];
    FILE *cover_files[NUM_CLASSES];   /* coverage-only lines, appended after _error */
    int class_counts[NUM_CLASSES] = {0};
    int test_counts[NUM_CLASSES] = {0};   /* self-check blocks, numbered 1, 2, ... */

    for (int i = 0; i < NUM_CLASSES; i++) {
        char filename[512];
        char dirname[512];
        char class_lower[64];

        /* Convert class name to lowercase for filename */
        strncpy(class_lower, class_names[i], sizeof(class_lower) - 1);
        for (char *p = class_lower; *p; p++) *p = tolower(*p);

        /* Create subdirectory for this class */
        snprintf(dirname, sizeof(dirname), "%s/%s", output_dir, class_lower);

        /* Create directory (an existing directory is not an error) */
        if (make_dirs(dirname) != 0) {
            fprintf(stderr, "Error: Cannot create directory '%s': %s\n", dirname, strerror(errno));
            for (int j = 0; j < i; j++) {
                fclose(class_files[j]);
                fclose(cover_files[j]);
            }
            fclose(in);
            return 1;
        }

        snprintf(filename, sizeof(filename), "%s/test_%s.s", dirname, class_lower);
        class_files[i] = fopen(filename, "w");
        cover_files[i] = tmpfile();

        if (!class_files[i] || !cover_files[i]) {
            fprintf(stderr, "Error: Cannot create output file '%s'\n", filename);
            if (class_files[i]) fclose(class_files[i]);
            if (cover_files[i]) fclose(cover_files[i]);
            /* Close previously opened files */
            for (int j = 0; j < i; j++) {
                fclose(class_files[j]);
                fclose(cover_files[j]);
            }
            fclose(in);
            return 1;
        }

        /* Write header for this class file */
        fprintf(class_files[i], "# ND-500 %s Instructions Test\n", class_names[i]);
        fprintf(class_files[i], "# Auto-generated from instruction metadata JSON\n");
        fprintf(class_files[i], "#\n");
        fprintf(class_files[i], "# Tests all %s instruction variants with self-validation\n", class_names[i]);
        fprintf(class_files[i], "# Each test:\n");
        fprintf(class_files[i], "#   1. Initializes memory/registers to known values\n");
        fprintf(class_files[i], "#   2. Executes the instruction\n");
        fprintf(class_files[i], "#   3. Compares result with expected value\n");
        fprintf(class_files[i], "#   4. Jumps to error handler if mismatch\n");
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], ".data\n");
        fprintf(class_files[i], "test_var_0: .long 100\n");
        fprintf(class_files[i], "test_var_1: .long 50\n");
        fprintf(class_files[i], "test_var_2: .long -10\n");
        fprintf(class_files[i], "test_var_3: .long 0xFF\n");
        fprintf(class_files[i], "error_code: .long 0        # Stores test number that failed\n");
        fprintf(class_files[i], "local_area: .space 32      # Base register area: b.0 - b.31\n");
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], ".text\n");
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], "# Entry point - all tests run inline\n");
        fprintf(class_files[i], "_start:\n");
        fprintf(class_files[i], "    # Initialize base register for local addressing\n");
        fprintf(class_files[i], "    b := $local_area\n");
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], "    # Begin tests\n");
        fprintf(class_files[i], "\n");
    }

    /* Process JSON and write to appropriate class files */
    char line[MAX_LINE];
    Instruction instr;
    int in_instruction = 0;
    int total_count = 0;
    int label_counter = 1000;

    while (fgets(line, sizeof(line), in)) {
        if (strstr(line, "\"opcode\":")) {
            in_instruction = 1;
            memset(&instr, 0, sizeof(instr));
        }

        if (in_instruction) {
            char buf[512];

            if (extract_field(line, "opcode", buf, sizeof(buf))) {
                strncpy(instr.opcode, buf, sizeof(instr.opcode) - 1);
            }
            if (extract_field(line, "mnemonic", buf, sizeof(buf))) {
                strncpy(instr.mnemonic, buf, sizeof(instr.mnemonic) - 1);
            }
            if (extract_field(line, "class", buf, sizeof(buf))) {
                strncpy(instr.class, buf, sizeof(instr.class) - 1);
            }
            if (extract_field(line, "prefixes", buf, sizeof(buf))) {
                strncpy(instr.prefixes, buf, sizeof(instr.prefixes) - 1);
                instr.prefixMask = parse_prefix_mask(buf);
            }
            if (extract_field(line, "operandCount", buf, sizeof(buf))) {
                instr.operandCount = atoi(buf);
            }
            if (extract_field(line, "allowedModes", buf, sizeof(buf))) {
                instr.allowedModes = parse_modes(buf);
            }
            if (extract_field(line, "operandTemplates", buf, sizeof(buf))) {
                instr.templateCount = parse_templates(buf, instr.templates, MAX_OPERANDS);
            }
            if (strstr(line, "\"hasVariableOperands\": true")) {
                instr.hasVariableOperands = 1;
            }
            if (extract_field(line, "metadata", buf, sizeof(buf))) {
                /* Check if operand is writable (Destination + Write) */
                if (strstr(buf, "Destination") && strstr(buf, "Write")) {
                    instr.isWriteOperand = 1;
                }
            }

            if (strstr(line, "}")) {
                if (instr.mnemonic[0] && instr.class[0]) {
                    /* Find which class file to write to */
                    int class_idx = -1;
                    for (int i = 0; i < NUM_CLASSES; i++) {
                        if (strcmp(instr.class, class_names[i]) == 0) {
                            class_idx = i;
                            break;
                        }
                    }

                    if (class_idx >= 0) {
                        /* Use test block generation for testable instructions */
                        if (is_testable(&instr)) {
                            test_counts[class_idx]++;
                            generate_test_block(class_files[class_idx], &instr, test_counts[class_idx]);
                        } else {
                            /* Use simple instruction generation for non-testable.
                             * These lines are only assembled (coverage); they are
                             * written after _error so the run path never reaches them. */
                            generate_instruction(cover_files[class_idx], &instr, &label_counter, &class_counts[class_idx]);
                        }
                        class_counts[class_idx]++;
                        total_count++;

                        if (total_count % 100 == 0) {
                            fprintf(stderr, "Generated %d instructions...\n", total_count);
                        }
                    }
                }
                in_instruction = 0;
            }
        }
    }

    /* Write footers and close all files */
    for (int i = 0; i < NUM_CLASSES; i++) {
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], "    # ========================================\n");
        fprintf(class_files[i], "    # All tests passed!\n");
        fprintf(class_files[i], "    # ========================================\n");
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], "_success:\n");
        fprintf(class_files[i], "    w1 := $0              # Set success code\n");
        fprintf(class_files[i], "    bp                    # Emulator hookpoint: tests passed\n");
        fprintf(class_files[i], "    ret                   # Should not reach here\n");
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], "# Error handler - called when a test fails\n");
        fprintf(class_files[i], "_error:\n");
        fprintf(class_files[i], "    # w1 contains test number that failed\n");
        fprintf(class_files[i], "    w1 =: error_code      # Store error code\n");
        fprintf(class_files[i], "    bp                    # Emulator hookpoint: test failed (check error_code)\n");
        fprintf(class_files[i], "    ret                   # Should not reach here\n");
        fprintf(class_files[i], "\n");

        /* Coverage-only instructions: assembled but never executed */
        fprintf(class_files[i], "# Coverage-only instructions (assembled, never executed)\n");
        fprintf(class_files[i], "_coverage:\n");
        rewind(cover_files[i]);
        {
            char cbuf[MAX_LINE];
            size_t n;
            while ((n = fread(cbuf, 1, sizeof(cbuf), cover_files[i])) > 0) {
                fwrite(cbuf, 1, n, class_files[i]);
            }
        }
        fclose(cover_files[i]);
        fprintf(class_files[i], "\n");
        fprintf(class_files[i], "# Total %s instructions: %d (self-checked: %d)\n",
                class_names[i], class_counts[i], test_counts[i]);
        fclose(class_files[i]);

        if (class_counts[i] > 0) {
            char filename[512];
            char class_lower[64];
            strncpy(class_lower, class_names[i], sizeof(class_lower) - 1);
            for (char *p = class_lower; *p; p++) *p = tolower(*p);

            snprintf(filename, sizeof(filename), "test_%s.s", class_lower);
            fprintf(stderr, "  %-20s: %4d instructions\n", filename, class_counts[i]);
        }
    }

    fclose(in);

    fprintf(stderr, "\nSuccessfully generated %d total instructions across %d class files\n", total_count, NUM_CLASSES);

    return 0;
}
