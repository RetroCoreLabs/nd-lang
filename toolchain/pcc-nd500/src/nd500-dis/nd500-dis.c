/*
 * nd500-dis - ND-500/ND-5000 Disassembler
 * 
 * Disassembles ND-500 machine code back to assembly with full addressing mode support
 * 
 * Usage: nd500-dis [-a] [-s offset] [-n count] file.o
 *   -a         Show addresses and hex bytes
 *   -s offset  Start disassembly at offset (hex)
 *   -n count   Disassemble count instructions
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include "../include/nd500/a.out.h"
#include "nd500_instructions.h"

/* Maximum operands per instruction */
#define MAX_OPERANDS 4

/* Command line options */
int show_addresses = 0;
int start_offset = 0;
int instruction_count = -1;

/* Get data part size for an address code */
int get_data_part_size(uint8_t addr_code) {
    /* Short codes: no data part */
    if (addr_code < 0xC0) return 0;
    
    /* Special codes: no data part */
    if (addr_code == 0xC8) return 0;  /* ALTERNATIVE */
    if (addr_code >= 0xD0 && addr_code <= 0xD3) return 0;  /* REGISTER */
    if (addr_code >= 0xF0 && addr_code <= 0xF3) return 0;  /* DESCRIPTOR */
    
    /* Byte modes */
    if (addr_code == 0xC1 || addr_code == 0xC5 || addr_code == 0xC9 || addr_code == 0xCD ||
        (addr_code >= 0xD4 && addr_code <= 0xD7) ||
        (addr_code >= 0xE4 && addr_code <= 0xE7) ||
        (addr_code >= 0xF4 && addr_code <= 0xF7)) {
        return 1;
    }
    
    /* Halfword modes */
    if (addr_code == 0xC2 || addr_code == 0xC6 || addr_code == 0xCA || addr_code == 0xCE ||
        (addr_code >= 0xD8 && addr_code <= 0xDB) ||
        (addr_code >= 0xE8 && addr_code <= 0xEB) ||
        (addr_code >= 0xF8 && addr_code <= 0xFB)) {
        return 2;
    }
    
    /* Double mode */
    if (addr_code == 0xCC) return 8;
    
    /* Word modes (everything else in 0xC0-0xFF range) */
    return 4;
}

/* Read signed 16-bit word (little-endian) */
int16_t read_signed_word(uint8_t *code, size_t offset) {
    uint16_t val = code[offset] | (code[offset + 1] << 8);
    return (int16_t)val;
}

/* Read signed 32-bit dword (little-endian) */
int32_t read_signed_dword(uint8_t *code, size_t offset) {
    uint32_t val = code[offset] | (code[offset + 1] << 8) |
                   (code[offset + 2] << 16) | (code[offset + 3] << 24);
    return (int32_t)val;
}

/* Read unsigned 16-bit word (little-endian) */
uint16_t read_word(uint8_t *code, size_t offset) {
    return code[offset] | (code[offset + 1] << 8);
}

/* Read unsigned 32-bit dword (little-endian) */
uint32_t read_dword(uint8_t *code, size_t offset) {
    return code[offset] | (code[offset + 1] << 8) |
           (code[offset + 2] << 16) | (code[offset + 3] << 24);
}

/* Decode addressing mode - returns data part size consumed */
int decode_addressing_mode(uint8_t addr_code, uint8_t *code, size_t offset, 
                          size_t code_size, char *output, size_t out_size) {
    int reg = (addr_code & 0x03) + 1;
    int data_size = get_data_part_size(addr_code);
    
    /* Check if we have enough bytes */
    if (offset + data_size > code_size) {
        snprintf(output, out_size, "[INCOMPLETE:0x%02X]", addr_code);
        return 0;
    }
    
    /* Classify by bits 7-6 */
    int mode_class = (addr_code >> 6) & 0x03;
    
    /* SHORT CODES (0x00-0xBF) */
    if (mode_class == 0) {  /* 0x00-0x3F: Constant short */
        snprintf(output, out_size, "$%d", addr_code & 0x3F);
        return 0;
    }
    if (mode_class == 1) {  /* 0x40-0x7F: Local short */
        snprintf(output, out_size, "b.%d", (addr_code & 0x3F) * 4);
        return 0;
    }
    if (mode_class == 2) {  /* 0x80-0xBF: Record short */
        snprintf(output, out_size, "r.%d", (addr_code & 0x3F) * 4);
        return 0;
    }
    
    /* FULL CODES (0xC0-0xFF) */
    
    /* Register mode */
    if (addr_code >= 0xD0 && addr_code <= 0xD3) {
        snprintf(output, out_size, "r%d", reg);
        return 0;
    }
    
    /* Alternative/Descriptor (should be handled as prefix, but show anyway) */
    if (addr_code == 0xC8) {
        snprintf(output, out_size, "ALT");
        return 0;
    }
    if (addr_code >= 0xF0 && addr_code <= 0xF3) {
        snprintf(output, out_size, "DESC(r%d)", reg);
        return 0;
    }
    
    /* LOCAL modes */
    if (addr_code == 0xC1) {
        snprintf(output, out_size, "b.%d", (int8_t)code[offset]);
        return 1;
    }
    if (addr_code == 0xC2) {
        snprintf(output, out_size, "b.%d", read_signed_word(code, offset));
        return 2;
    }
    if (addr_code == 0xC3) {
        snprintf(output, out_size, "b.%d", read_signed_dword(code, offset));
        return 4;
    }
    
    /* LOCAL POST-INDEXED */
    if (addr_code >= 0xD4 && addr_code <= 0xD7) {
        snprintf(output, out_size, "b.%d+", (int8_t)code[offset]);
        return 1;
    }
    if (addr_code >= 0xD8 && addr_code <= 0xDB) {
        snprintf(output, out_size, "b.%d+", read_signed_word(code, offset));
        return 2;
    }
    if (addr_code >= 0xDC && addr_code <= 0xDF) {
        snprintf(output, out_size, "b.%d+", read_signed_dword(code, offset));
        return 4;
    }
    
    /* LOCAL INDIRECT */
    if (addr_code == 0xC5) {
        snprintf(output, out_size, "@b.%d", (int8_t)code[offset]);
        return 1;
    }
    if (addr_code == 0xC6) {
        snprintf(output, out_size, "@b.%d", read_signed_word(code, offset));
        return 2;
    }
    if (addr_code == 0xC7) {
        snprintf(output, out_size, "@b.%d", read_signed_dword(code, offset));
        return 4;
    }
    
    /* LOCAL INDIRECT POST-INDEXED */
    if (addr_code >= 0xE4 && addr_code <= 0xE7) {
        snprintf(output, out_size, "@b.%d+", (int8_t)code[offset]);
        return 1;
    }
    if (addr_code >= 0xE8 && addr_code <= 0xEB) {
        snprintf(output, out_size, "@b.%d+", read_signed_word(code, offset));
        return 2;
    }
    if (addr_code >= 0xEC && addr_code <= 0xEF) {
        snprintf(output, out_size, "@b.%d+", read_signed_dword(code, offset));
        return 4;
    }
    
    /* RECORD modes */
    if (addr_code == 0xC9) {
        snprintf(output, out_size, "r.%d", (int8_t)code[offset]);
        return 1;
    }
    if (addr_code == 0xCA) {
        snprintf(output, out_size, "r.%d", read_signed_word(code, offset));
        return 2;
    }
    if (addr_code == 0xCB) {
        snprintf(output, out_size, "r.%d", read_signed_dword(code, offset));
        return 4;
    }
    
    /* PRE-INDEXED */
    if (addr_code >= 0xF4 && addr_code <= 0xF7) {
        snprintf(output, out_size, "r%d.(%d)", reg, (int8_t)code[offset]);
        return 1;
    }
    if (addr_code >= 0xF8 && addr_code <= 0xFB) {
        snprintf(output, out_size, "r%d.(%d)", reg, read_signed_word(code, offset));
        return 2;
    }
    if (addr_code >= 0xFC && addr_code <= 0xFF) {
        snprintf(output, out_size, "r%d.(%d)", reg, read_signed_dword(code, offset));
        return 4;
    }
    
    /* ABSOLUTE */
    if (addr_code == 0xC4) {
        snprintf(output, out_size, "$0x%08X", read_dword(code, offset));
        return 4;
    }
    
    /* ABSOLUTE POST-INDEXED */
    if (addr_code >= 0xE0 && addr_code <= 0xE3) {
        snprintf(output, out_size, "$0x%08X+", read_dword(code, offset));
        return 4;
    }
    
    /* CONSTANT modes */
    if (addr_code == 0xCD) {
        snprintf(output, out_size, "$%u", code[offset]);
        return 1;
    }
    if (addr_code == 0xCE) {
        snprintf(output, out_size, "$%u", read_word(code, offset));
        return 2;
    }
    if (addr_code == 0xCF) {
        snprintf(output, out_size, "$%u", read_dword(code, offset));
        return 4;
    }
    if (addr_code == 0xCC) {
        snprintf(output, out_size, "$<double>");
        return 8;
    }
    
    /* Unknown */
    snprintf(output, out_size, "[UNKNOWN:0x%02X]", addr_code);
    return 0;
}

/* Lookup instruction by opcode - prefer lower variant numbers */
const struct nd500_instruction *lookup_instruction(uint16_t opcode) {
    const struct nd500_instruction *best_match = NULL;
    int best_variant = 999;
    
    /* Find all matches, prefer instruction with lowest variant */
    for (int i = 0; i < ND500_INSTRUCTION_COUNT; i++) {
        if (nd500_instructions[i].opcode == opcode) {
            if (nd500_instructions[i].variants < best_variant) {
                best_match = &nd500_instructions[i];
                best_variant = nd500_instructions[i].variants;
            }
        }
    }
    
    return best_match;
}

/* Determine data type prefix from variant and prefix string */
const char* get_data_type_prefix(const struct nd500_instruction *instr) {
    /* Parse what data types are available (assembler uses D_BI, D_BY, etc.) */
    int has_bi = (strstr(instr->prefixes, "D_BI") != NULL || strstr(instr->prefixes, "bi") != NULL);
    int has_by = (strstr(instr->prefixes, "D_BY") != NULL || strstr(instr->prefixes, "by") != NULL);
    int has_h = (strstr(instr->prefixes, "D_H") != NULL || strstr(instr->prefixes, "h") != NULL);
    int has_w = (strstr(instr->prefixes, "D_W") != NULL || strstr(instr->prefixes, "w") != NULL);
    int has_f = (strstr(instr->prefixes, "D_F") != NULL || strstr(instr->prefixes, "f") != NULL);
    int has_d = (strstr(instr->prefixes, "D_D") != NULL || strstr(instr->prefixes, "d") != NULL);
    
    /* Count data types */
    int type_count = has_bi + has_by + has_h + has_w + has_f + has_d;
    if (type_count == 0) return "";
    
    /* Variant maps to data type */
    int variant = instr->variants;
    
    /* Build type list and index into it */
    int type_idx = 0;
    if (has_bi && variant == type_idx++) return "bi";
    if (has_by && variant == type_idx++) return "by";
    if (has_h && variant == type_idx++) return "h";
    if (has_w && variant == type_idx++) return "w";
    if (has_f && variant == type_idx++) return "f";
    if (has_d && variant == type_idx++) return "d";
    
    return "";
}

/* Build mnemonic string with prefix and register */
void build_mnemonic_string(char *output, size_t size,
                          const struct nd500_instruction *instr,
                          uint16_t opcode) {
    /* Check for register variant (R_N in assembler constants, r1-4 in readable format) */
    int has_reg_variant = (strstr(instr->prefixes, "R_N") != NULL || 
                          strstr(instr->prefixes, "r1-4") != NULL);
    const char *data_type = get_data_type_prefix(instr);
    
    if (has_reg_variant) {
        /* Extract register from opcode bits 1-0 */
        int reg = (opcode & 0x03) + 1;
        
        if (data_type[0]) {
            /* Has both data type and register: "w1 :=" */
            snprintf(output, size, "%s%d %s", data_type, reg, instr->mnemonic);
        } else {
            /* Just register: "r1" (for register-only instructions) */
            snprintf(output, size, "%s", instr->mnemonic);
        }
    } else {
        /* No register variant */
        if (data_type[0]) {
            /* Just data type: "w move" */
            snprintf(output, size, "%s %s", data_type, instr->mnemonic);
        } else {
            /* Plain mnemonic: "ret" */
            snprintf(output, size, "%s", instr->mnemonic);
        }
    }
}

/* Disassemble one instruction - returns bytes consumed */
int disassemble_instruction(uint8_t *code, size_t code_size, size_t start_offset) {
    size_t offset = start_offset;
    char mnemonic[64] = "";
    char operands_str[256] = "";
    char hex_bytes[128] = "";
    
    /* Check minimum size */
    if (offset >= code_size) return 0;
    
    /* === STEP 1: READ OPCODE === */
    uint16_t opcode;
    uint8_t first_byte = code[offset];
    
    if (first_byte >= 0xFC) {
        /* Long opcode (2 bytes) */
        if (offset + 1 >= code_size) {
            printf("[TRUNCATED]\n");
            return 0;
        }
        opcode = code[offset] | (code[offset + 1] << 8);
        if (show_addresses) {
            sprintf(hex_bytes, "%04zx:  %02x %02x ", offset, code[offset], code[offset + 1]);
        }
        offset += 2;
    } else {
        /* Short opcode (1 byte) */
        opcode = first_byte;
        if (show_addresses) {
            sprintf(hex_bytes, "%04zx:  %02x ", offset, first_byte);
        }
        offset += 1;
    }
    
    /* === STEP 2: LOOKUP INSTRUCTION === */
    const struct nd500_instruction *instr = lookup_instruction(opcode);
    if (!instr) {
        if (show_addresses) {
            printf("%-24s", hex_bytes);
        }
        printf("        ??? ; opcode 0x%04X\n", opcode);
        return offset - start_offset;
    }
    
    /* === STEP 3: BUILD MNEMONIC === */
    build_mnemonic_string(mnemonic, sizeof(mnemonic), instr, opcode);
    
    /* === STEP 4: DECODE OPERANDS === */
    for (int i = 0; i < instr->operands; i++) {
        if (offset >= code_size) {
            strcat(operands_str, "[TRUNCATED]");
            break;
        }
        
        /* Handle prefix bytes (ALT, DESC) */
        char op_prefix[32] = "";
        while (offset < code_size) {
            uint8_t byte = code[offset];
            if (byte == 0xC8) {  /* ALT */
                strcat(op_prefix, "ALT ");
                if (show_addresses) {
                    sprintf(hex_bytes + strlen(hex_bytes), "%02x ", byte);
                }
                offset++;
            } else if (byte >= 0xF0 && byte <= 0xF3) {  /* DESC */
                int desc_reg = (byte & 0x03) + 1;
                char desc[16];
                sprintf(desc, "DESC(r%d) ", desc_reg);
                strcat(op_prefix, desc);
                if (show_addresses) {
                    sprintf(hex_bytes + strlen(hex_bytes), "%02x ", byte);
                }
                offset++;
            } else {
                break;  /* Not a prefix */
            }
        }
        
        /* Read address code */
        if (offset >= code_size) {
            strcat(operands_str, "[NO_ADDR_CODE]");
            break;
        }
        uint8_t addr_code = code[offset];
        if (show_addresses) {
            sprintf(hex_bytes + strlen(hex_bytes), "%02x ", addr_code);
        }
        offset++;
        
        /* Decode addressing mode */
        char operand[64];
        int data_size = decode_addressing_mode(addr_code, code, offset, code_size, 
                                              operand, sizeof(operand));
        
        /* Show data bytes */
        if (show_addresses && data_size > 0) {
            for (int j = 0; j < data_size && j < 8; j++) {
                if (offset + j < code_size) {
                    sprintf(hex_bytes + strlen(hex_bytes), "%02x ", code[offset + j]);
                }
            }
        }
        
        offset += data_size;
        
        /* Build operands string */
        if (i > 0) strcat(operands_str, ",");
        strcat(operands_str, op_prefix);
        strcat(operands_str, operand);
    }
    
    /* === STEP 5: PRINT INSTRUCTION === */
    if (show_addresses) {
        printf("%-40s", hex_bytes);
    }
    
    if (operands_str[0]) {
        printf("%-12s %s\n", mnemonic, operands_str);
    } else {
        printf("%s\n", mnemonic);
    }
    
    return offset - start_offset;
}

/* Disassemble segment */
void disassemble_segment(uint8_t *code, size_t code_size, size_t start, size_t length) {
    size_t offset = start;
    size_t end = start + length;
    int count = 0;
    
    while (offset < end && offset < code_size) {
        int bytes;
        
        if (instruction_count > 0 && count >= instruction_count) break;
        
        bytes = disassemble_instruction(code, code_size, offset);
        if (bytes == 0) break;
        
        offset += bytes;
        count++;
    }
}

/* Usage */
void usage(const char *prog) {
    fprintf(stderr, "Usage: %s [-a] [-s offset] [-n count] file.o\n", prog);
    fprintf(stderr, "\nOptions:\n");
    fprintf(stderr, "  -a         Show addresses and hex bytes\n");
    fprintf(stderr, "  -s offset  Start at hex offset (default: 0)\n");
    fprintf(stderr, "  -n count   Disassemble count instructions (default: all)\n");
    exit(1);
}

int main(int argc, char *argv[]) {
    struct exec hdr;
    uint8_t *code;
    int fd, opt;
    const char *filename = NULL;
    int segment_offset, segment_size;
    
    /* Parse options */
    while ((opt = getopt(argc, argv, "as:n:")) != -1) {
        switch (opt) {
            case 'a': show_addresses = 1; break;
            case 's': start_offset = strtol(optarg, NULL, 16); break;
            case 'n': instruction_count = atoi(optarg); break;
            default: usage(argv[0]);
        }
    }
    
    if (optind >= argc) {
        fprintf(stderr, "Error: No input file specified\n");
        usage(argv[0]);
    }
    filename = argv[optind];
    
    /* Open and read file */
    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error: Cannot open '%s': %s\n", filename, strerror(errno));
        return 1;
    }
    
    if (read(fd, &hdr, sizeof(hdr)) != sizeof(hdr)) {
        fprintf(stderr, "Error: Cannot read header\n");
        close(fd);
        return 1;
    }
    
    if (N_BADMAG(hdr)) {
        fprintf(stderr, "Error: Bad magic: 0x%04x\n", hdr.a_magic);
        close(fd);
        return 1;
    }
    
    /* Read text segment */
    segment_offset = N_TXTOFF(hdr);
    segment_size = hdr.a_text;
    
    printf("; ND-500 Disassembly\n");
    printf("; File: %s\n", filename);
    printf("; Text size: %u bytes\n", segment_size);
    printf(";\n");
    
    if (segment_size == 0) {
        printf("; (empty)\n");
        close(fd);
        return 0;
    }
    
    code = malloc(segment_size);
    if (!code) {
        fprintf(stderr, "Error: Out of memory\n");
        close(fd);
        return 1;
    }
    
    lseek(fd, segment_offset, SEEK_SET);
    if (read(fd, code, segment_size) != segment_size) {
        fprintf(stderr, "Error: Cannot read segment\n");
        free(code);
        close(fd);
        return 1;
    }
    
    disassemble_segment(code, segment_size, start_offset, segment_size - start_offset);
    
    free(code);
    close(fd);
    return 0;
}
