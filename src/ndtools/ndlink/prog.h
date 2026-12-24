/*
 * prog.h - linking ND-100 BRF objects into a SINTRAN III program file (:PROG), the file the
 * real BRF-LINKER C01 writes.
 *
 * Sources, and how they are cited:
 *   RL nnnn   "ND Relocating Loader", ND-60.066.04, line nnnn of the Markdown copy in the
 *             NDInsight repository (the BRF control numbers, RL 1330-1410; library units,
 *             RL 1213).
 *   PM n      docs/measurements/ndlink-prog-nd100-2026-12-24.md section n: what the real
 *             BRF-LINKER wrote, decoded from the bytes of tests/nd100-golden/NAME.PROG.
 *   fact n    docs/ndlink/measurements.md section 17.2 (the :PROG header, the file length).
 *
 * THE FILE (fact 1, fact 2, PM 2). Every word HIGH byte first.
 *
 *     byte 0000H  header word 0  start address (the address of the MAIN group)
 *     byte 0002H  header word 1  restart address: the start address again
 *     byte 0004H  header word 2  first address of the program: 0
 *     byte 0006H  header word 3  last address: the highest address anything was loaded at
 *     byte 0008H  header word 4  177777: no second bank
 *     byte 000AH  header words 5, 6, 7: 0
 *     byte 0010H  zero up to 01FFH
 *     byte 0200H  the words of addresses 0 up to the last address
 *     then        zero up to a multiple of 2048 bytes, as the real linker writes for the first
 *                 link of a session; a later link of the same session leaves there the words
 *                 of the previous program at those addresses (PM 6).
 *
 * HOW THE OBJECTS ARE LOADED (RL 1330-1410, PM 3 and PM 4)
 *
 * One location counter for the whole program, from address 0. Each object file is read
 * unit by unit in the order given; a unit's program base PB is the counter at its BEG.
 * A relative word counts the unit's first word as 1: LR W1 loads PB + W1 - 1, and the
 * address W2 of AFR and the W1 of SRL count the same way (brf.h, "RELATIVE ADDRESSES").
 * A REF word gets the address of its symbol, now or when the symbol is defined later.
 *
 * A LIBRARY (the real "LIBRARY-MODE ON" then "LOAD file") is read once, front to back. A
 * unit is loaded only when one of its LIBR symbols is referred to and not yet defined at
 * the moment the unit is reached (RL 1213); every other unit is skipped, also a unit with
 * no LIBR group at all (the STAMP unit at the front of PLANC-1BANK-F00). PM 4 has the
 * evidence: the addresses every library unit got in the real files.
 *
 * WHAT IS REFUSED, BY NAME (docs/BUGS.md F7a to F7c): a unit that is loaded and holds a group
 * other than BEG, LONGF, LIBR, ENTR, MAIN, LF, LR, LNF, AFL, AFR, SRL, REF, END (the COMMON
 * groups, the two-bank groups PMO/DMO/LRP/LRD, the other fix-ups); a program that leaves a
 * name undefined; a program with no MAIN.
 */
#ifndef NDLINK_PROG_H
#define NDLINK_PROG_H

#include <stddef.h>
#include <stdint.h>

/* One object or library file, in the order the real linker would be given them. */
typedef struct
{
    const uint8_t *data;
    size_t len;
    int library;      /* 1: loaded in library mode (only the units that are wanted) */
    const char *name; /* for messages */
} prog_input;

enum prog_layout_numbers
{
    PROG_HEADER_SIZE = 512,       /* the image starts at byte 200H (fact 1)              */
    PROG_FILE_ROUND = 2048,       /* the file is a whole number of 2048-byte pages (fact 2) */
    PROG_NO_BANK2 = 0xffff,       /* header word 4 of a one-bank program                 */
    PROG_ADDRESS_SPACE = 0x10000u /* the words an ND-100 bank has                       */
};

/**
 * @brief Links the files into a :PROG file.
 *
 * @param in        the files, in load order
 * @param n         how many
 * @param out       out: the :PROG file; the caller frees it (NULL after a failure)
 * @param out_len   out: its length in bytes
 * @param why       out: the reason, when the link fails
 * @param why_size  the size of `why`
 * @return 0 the file was made; -1 not made, `why` says why (a group that is not built, a
 *         name defined twice, names left undefined, no MAIN, a file that is not BRF).
 */
int prog_link(const prog_input *in, size_t n, uint8_t **out, size_t *out_len, char *why, size_t why_size);

/**
 * @brief The command `ndlink --prog -o NAME.PROG OBJECT.BRF ... [-l LIBRARY.BRF] ...`.
 *
 * @param argc  the arguments from "--prog" on
 * @param argv  the same
 * @return 0 written; 1 not written (the reason is printed)
 */
int prog_command(int argc, char **argv);

#endif /* NDLINK_PROG_H */
