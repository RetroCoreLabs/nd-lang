/*
 * link.h - the loader: it carries out the orders in NRF files and builds the program and
 * data segment of one ND-500 domain.
 *
 * An NRF file is a list of orders to a loader (see nrf.h). The loader keeps three byte
 * pointers and a symbol table (ND Linker manual ND-860289-2 EN, appendix D, "LM" + line
 * in the Markdown copy):
 *
 *   PP  program byte pointer - where the next program byte goes     (LM 8093)
 *   DP  data byte pointer    - where the next data byte goes        (LM 8094)
 *   XP  free pointer         - used to go back and change something (LM 8095)
 *   BP  whichever of the three the current mode uses                (LM 8096)
 *
 * This loader does what the manual says the ND Linker does, in the same order, straight
 * into the two segments. The orders cannot be turned into a list of "patch here later"
 * entries first, because they depend on what is already loaded: ADA stores an absolute
 * data address, a later FMO goes back to it and an ADI adds to it. So the bytes are built
 * the way the real linker builds them. Only references to symbols that are not defined yet
 * are remembered and filled in when the definition arrives.
 *
 * What is NOT done is listed in BUGS.md at the top of the repository. Every such case
 * stops the link with a message; nothing is skipped silently.
 */
#ifndef NDLINK_LINK_H
#define NDLINK_LINK_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/*
 * An ND-500 address is 32 bits: the upper five bits are the logical segment number, the
 * lower 27 the byte offset inside the segment (LM 10965: "the upper five bits (i.e. the
 * logical segment number)").
 *
 *     bit   31 .. 27 | 26 .............. 0
 *           segment  | byte offset
 *
 * Example: 08000004H is segment 1 (bits 31..27 = 00001), offset 4: the first byte the
 * loader fills (NDL_FIRST_LOAD_OFFSET).
 */
#define NDL_OFFSET_BITS   27
#define NDL_OFFSET_MASK   0x07FFFFFFu
#define NDL_SEGMENT_OF(a) ((unsigned)((uint32_t)(a) >> NDL_OFFSET_BITS))
#define NDL_OFFSET_OF(a)  ((uint32_t)(a) & NDL_OFFSET_MASK)

/*
 * The segment a plain LOAD uses. LM 5669: "the first LOAD command will allocate a default
 * segment". The real linker's load line names it: "Program:...676B P01  Data:...2154B D01"
 * (measured, docs/ndlink/measurements.md section 2). Other segment numbers need
 * SET-SEGMENT-NUMBER, which ndlink does not have.
 */
#define NDL_DEFAULT_SEGMENT 1u

/*
 * Where loading starts inside each segment. LM 10962: LOAD starts #PCLC and #DCLC at
 * segment 1, byte 4. (The manual prints the number as "10000000004B", which has one zero
 * too many for a 32-bit address; segment 1 byte 4 is 1000000004B = 08000004H, and that is
 * the start address in every real domain measured.) Bytes 0 to 3 of a segment stay zero.
 */
#define NDL_FIRST_LOAD_OFFSET 4u

/*
 * The data load address is moved up to a multiple of four before each module is loaded,
 * and once more when the domain is closed, before the trap area is allocated. The program
 * load address is never moved.
 *
 * Measured on the real ND Linker B01 with two hand-made files (measurements.md section 5): a
 * module that loads one data byte at 4 leaves the data address at 5; the next module's
 * data symbol gets the value 10B; after the last module the linker prints "Data: 15B"
 * (13, not rounded), and CLOSE puts THA at 20B (16).
 *
 * The ND Linker manual does not mention it. The older ND-500 Loader Monitor manual
 * (ND-60.136.04A, chapter 12, line 6744 of its Markdown copy) has the rule in a general
 * form: "Before an NRF module is loaded, the load address is adjusted upwards to a
 * multiple of the address length", for both pointers, with the address length taken from
 * the third byte of BEG. B01 does it for the data address only, by four, also when BEG has
 * no third byte.
 */
#define NDL_DATA_ALIGNMENT 4u

/*
 * The trap handler vector and trap stack. LM 7206: "the Linker allocates a traphandler
 * address vector and trap stack area unconditionally when a domain is closed" - 2000B
 * bytes at the current data load address, and THA points to it.
 */
#define NDL_TRAP_AREA_BYTES 02000u

/*
 * Space for each segment inside the domain file: 2 MB for the program, 32 MB for the data
 * (LM 8517-8518, LM 838). A segment that grows past its space would run into the next
 * area of the file. The real linker has SET-SEGMENT-SIZE for that; ndlink does not, so it
 * stops.
 */
#define NDL_PROGRAM_SPACE 0x00200000u
#define NDL_DATA_SPACE    0x02000000u

/*
 * The link information area of the domain file: where it starts in the file and how much
 * room it has (measured: 202000H in every real domain, dom.h; 2 MB, LM 834 and the store
 * "W MOVE 200000H" at B0020275H of LINKER-B01). The loader has to know both, because the
 * entries of the area point at each other with addresses in the LINKER's address space:
 * the real linker has the domain file as one of its own segments while it works.
 *
 * Which segment that is the monitor decides when the linker opens the file. Under the
 * nd500x emulator it is segment 3: the first entry of every real domain measured points at
 * 182020xxH = segment 3, byte 2020xxH. Under SINTRAN III (booted on the nd100x emulator
 * with its ND-5000) it is segment 1 (measured 2026-10-12: 082020xxH; tests/ndlink/sintran;
 * measured again 2026-10-14 on the probes of tests/oracle, tools/image/lane2-probes.sh).
 * The default is SINTRAN III's (owner, 2026-10-14, PLAN.md Q5): a domain ndlink writes is
 * the one the ND Linker writes on the machine. A test that compares with a domain made
 * under nd500x sets NDL_ND500X_FILE_SEGMENT with ndl_set_linker_segments().
 */
#define NDL_LINK_AREA_AT         0x00202000u
#define NDL_LINK_AREA_SPACE      0x00200000u
#define NDL_SINTRAN_FILE_SEGMENT 1u
#define NDL_ND500X_FILE_SEGMENT  3u
#define NDL_DEFAULT_FILE_SEGMENT NDL_SINTRAN_FILE_SEGMENT

typedef struct ndl_linker ndl_linker;

/* How a file is to be loaded. */
enum ndl_load_type
{
    NDL_LOAD,        /* the LOAD command, LM 5667                              */
    NDL_LOAD_LIBRARY /* SPECIAL-LOAD ... LIBRARY, LM 7485: only what is wanted */
};

/* What the linker has built, valid after ndl_close() returned 0. */
typedef struct ndl_domain
{
    const uint8_t *program;        /* the program segment, from byte 0                    */
    uint32_t program_size;         /* bytes in it                                         */
    const uint8_t *data;           /* the data segment, from byte 0, trap area included   */
    uint32_t data_size;            /* bytes in it                                         */
    uint32_t program_bytes;        /* bytes to write: more than program_size when groups
                                     loaded bytes above the load address (BUGS.md N12) */
    uint32_t data_bytes;           /* the same for the data segment                      */
    uint32_t start_address;        /* main start address, a full ND-500 address           */
    uint32_t trap_handler_address; /* THA: where the trap area starts              */
    uint32_t language_mask;        /* one bit per language loaded, bit 31 - code, LM 9040 */
    unsigned msa_language;         /* language code of the module that gave the MSA       */
    unsigned segment;              /* logical segment number of both segments             */
    const uint8_t *link_info;      /* the link information area from its first byte; NULL
                                     when there is none                                  */
    uint32_t link_info_size;       /* its size as the domain header gives it            */
    uint32_t link_info_bytes;      /* bytes to write: more than the size, linkinfo.h    */
    uint32_t undefined;            /* places that still wait for a symbol. Not 0: the
                                     domain is "insufficiently loaded" (ndl_close)        */
    uint32_t undefined_data;       /* how many of them wait for a DATA symbol (DRF); the
                                      others wait for a program symbol (REF)             */
    uint8_t machine;               /* header byte MACHINE: the first non-zero 4th BEG byte    */
    uint8_t os_id;                 /* header byte OSID: the first non-zero 5th BEG byte     */
} ndl_domain;

/*
 * What a domain without a main start address has in the start address field and in the
 * byte for the language of the main start address.
 * Measured on ND Linker B01 (docs/ndlink/measurements.md section 13): a module that only
 * exports, loaded alone and closed - the header has FFFFFFFFH at 330B and 200000FFH in
 * the language word at 1110B (language bit PLANC, language of the start address FFH).
 */
#define NDL_NO_START_ADDRESS 0xFFFFFFFFu
#define NDL_NO_MSA_LANGUAGE  0xFFu

/**
 * @brief Make a linker.
 *
 * @param messages  gets the text of MSG groups and warnings (the real linker prints them
 *                  on the terminal); NULL means do not print
 * @param verbose   gets one line for every module taken from or left in a file, with the
 *                  reason; NULL means do not print
 * @return the linker, or NULL if there is no memory
 */
ndl_linker *ndl_create(FILE *messages, FILE *verbose);

/**
 * @brief Free a linker and everything it owns, including the pointers in a closed domain.
 *
 * @param l  the linker from ndl_create(); NULL does nothing
 */
void ndl_destroy(ndl_linker *l);

/**
 * @brief Load one NRF file that is already in memory.
 *
 * @param l     the linker
 * @param name  only used in messages
 * @param buf   the file contents
 * @param len   number of bytes in @p buf
 * @param type  how the file is loaded (enum ndl_load_type)
 * @return 0, or -1 with the reason in ndl_error()
 */
int ndl_load(ndl_linker *l, const char *name, const uint8_t *buf, size_t len,
             enum ndl_load_type type);

/**
 * @brief Load one object file from the nd500-as assembler that is already in memory.
 *
 * It is an "a.out" object, see aout.h. Its text goes to the program segment and its data
 * to the data segment, at the current load addresses, like one NRF module.
 *
 * Three things an NRF module says and such an object does not are settled like this:
 *
 *   language     nd500-as writes none. `language` is the NRF language code (nrf.h) to
 *                count the object as; it goes into the language mask of the domain.
 *   start        a global text symbol named "planc_start", or "planc_start_K" for a further
 *                PROGRAM of the module (aout_is_start_symbol), is a main start address, as
 *                the MSA group is in NRF. The first one counts; the others are warned about.
 *   "#" names    an undefined or defined global symbol "ndlib_X" is the symbol "#X" of
 *                the link, because nd500-as cannot write '#' in a name.
 *
 * @param l         the linker
 * @param name      only used in messages
 * @param buf       the file contents
 * @param len       number of bytes in @p buf
 * @param language  the NRF language code to count the object as
 * @return 0, or -1 with the reason in ndl_error()
 */
int ndl_load_aout(ndl_linker *l, const char *name, const uint8_t *buf, size_t len,
                  unsigned language);

/**
 * @brief Close the domain: allocate the trap area and write the link information.
 *
 * The pointers in @p out are valid until ndl_destroy().
 *
 * A domain with references to names nobody defined is closed all the same, as the real
 * linker closes it: `out->undefined` says how many places wait, the bytes of those places
 * stay as they were loaded, and the domain is marked "insufficiently loaded" (dom.c). The
 * caller has to look at `out->undefined`: 0 from this routine does not say the program is
 * complete. ndl_undefined_at() names the places.
 *
 * @param l    the linker
 * @param out  filled on success
 * @return 0 and @p out filled, or -1 with the reason in ndl_error()
 */
int ndl_close(ndl_linker *l, ndl_domain *out);

/**
 * @brief Give waiting place number @p i, in the order the references were loaded.
 *
 * @param l            the linker
 * @param i            place number
 * @param name         receives the name of the symbol, not a C string
 * @param len          receives the length of the name
 * @param data_symbol  receives 1 for a reference to a data symbol (DRF), else 0
 * @param area         receives 'P' or 'D'
 * @param offset       receives the byte offset of the place in that segment
 * @return 1 and the outputs set, or 0 when @p i is past the end
 */
int ndl_undefined_at(const ndl_linker *l, size_t i, const uint8_t **name, unsigned *len,
                     int *data_symbol, char *area, uint32_t *offset);

/**
 * @brief After ndl_close(): give undefined entry number @p i in the order ND Linker B01
 *        lists them when it closes such a domain.
 *
 * The order is four groups, by the byte 07B of the entry (@p kind: 01H a reference to a
 * program symbol from the program area, 03H to a program symbol from the data area, 05H to
 * a data symbol from the program area, 07H to a data symbol from the data area), each
 * group by name and one name's places by rising address.
 *
 * @param l       the linker
 * @param i       entry number
 * @param name    receives the name of the symbol, not a C string
 * @param len     receives the length of the name
 * @param kind    receives 01H, 03H, 05H or 07H
 * @param area    receives 'P' or 'D'
 * @param offset  receives the byte offset of the place in that segment
 * @return 1 and the outputs set, or 0 when @p i is past the end
 */
int ndl_listed_at(const ndl_linker *l, size_t i, const uint8_t **name, unsigned *len,
                  unsigned *kind, char *area, uint32_t *offset);

/**
 * @brief Set the two segments of the real linker's own address space that show in the link
 *        information.
 *
 * These are the one its symbol table lies in (linkinfo.h, LIT_DEFAULT_TABLE_SEGMENT) and
 * the one the domain file is (NDL_DEFAULT_FILE_SEGMENT). Both are given to the real linker
 * by the monitor. To be called before anything is loaded.
 *
 * @param l              the linker
 * @param table_segment  the segment of the symbol table
 * @param file_segment   the segment of the domain file
 * @return 0, or -1 with the reason in ndl_error()
 */
int ndl_set_linker_segments(ndl_linker *l, unsigned table_segment, unsigned file_segment);

/**
 * @brief Give the reason for the last -1.
 *
 * @param l  the linker
 * @return the text; never NULL
 */
const char *ndl_error(const ndl_linker *l);

/**
 * @brief Give the value of a defined symbol.
 *
 * @param l      the linker
 * @param name   the symbol name as a C string
 * @param value  receives the value
 * @return 1 and *value set, or 0 if the symbol is not defined
 */
int ndl_symbol_value(const ndl_linker *l, const char *name, uint32_t *value);

/*
 * Watching the address fields - for a test that compares two objects of the same source
 * (tests/bytes): the real compiler's NRF module and our compiler's nd500-as object.
 *
 * The two formats say "here stands an address" in different ways (NRF: an APA, ADA, REF or
 * DRF group; a.out: a relocation record), and the bytes of such a field in the file mean
 * different things. After loading they mean the same. The loader therefore tells the
 * watcher, for every field it fills with an address, WHERE the field is and WHAT KIND of
 * address went in:
 *
 *   NDL_FIELD_PROGRAM  an address in the program segment (NRF APA; a.out relocation with
 *                      segment type text). The loaded bytes are the address.
 *   NDL_FIELD_DATA     an address in the data segment (NRF ADA; a.out relocation with
 *                      segment type data). The loaded bytes are the address. A later ADI
 *                      that adds to the field changes the bytes, not the kind.
 *   NDL_FIELD_SYMBOL   the value of the named symbol plus `addend` (NRF REF and DRF; a.out
 *                      relocation against a symbol the object does not define). The name is
 *                      the link name: "ndlib_X" of an a.out object is given as "#X". The
 *                      bytes are only right once the symbol is defined.
 *
 * The pointers in an ndl_field are valid during the call only.
 */
enum
{
    NDL_FIELD_PROGRAM = 1,
    NDL_FIELD_DATA = 2,
    NDL_FIELD_SYMBOL = 3
};

typedef struct ndl_field
{
    char area;           /* 'P' or 'D': the segment the field lies in               */
    uint32_t offset;     /* its byte offset in that segment                         */
    unsigned nbytes;     /* 4, or NL of an NRF reference                            */
    int kind;            /* NDL_FIELD_...                                           */
    const uint8_t *name; /* NDL_FIELD_SYMBOL: the name, not a C string              */
    unsigned name_len;
    uint32_t addend; /* NDL_FIELD_SYMBOL: what is added to the symbol's value   */
} ndl_field;

typedef void ndl_field_note(void *ctx, const ndl_field *field);

/**
 * @brief Watch the address fields: from now on @p note is called for every address field
 *        loaded.
 *
 * @param l     the linker
 * @param note  the watcher; NULL stops it
 * @param ctx   passed to @p note
 */
void ndl_watch_fields(ndl_linker *l, ndl_field_note *note, void *ctx);

/**
 * @brief Give the two segments as they are now, without closing the domain.
 *
 * `program`, `program_size`, `data`, `data_size` and `segment` of @p out are set, the rest
 * is zero. Unlike ndl_close() this does not ask that every symbol is defined, so one
 * object can be looked at alone. The pointers are valid until the next load.
 *
 * @param l    the linker
 * @param out  filled
 */
void ndl_segments(const ndl_linker *l, ndl_domain *out);

/**
 * @brief Give the main start address, if a module has given one.
 *
 * @param l        the linker
 * @param address  receives the address
 * @return 1 and *address set, or 0 if no module has given one
 */
int ndl_start_address(const ndl_linker *l, uint32_t *address);

/**
 * @brief Give symbol number @p i of the table, in the order the names were first seen.
 *
 * @param l        the linker
 * @param i        symbol number
 * @param name     receives the name, not a C string
 * @param len      receives the length of the name
 * @param defined  receives 0 for a name that is only referred to (and for one that RMV
 *                 took out), else a non-zero value
 * @param is_data  receives non-zero for a data symbol
 * @param value    receives the value
 * @return 1 and the outputs set, or 0 when @p i is past the end
 */
int ndl_symbol_at(const ndl_linker *l, size_t i, const uint8_t **name, unsigned *len, int *defined,
                  int *is_data, uint32_t *value);

/**
 * @brief Give the current program load address, #PCLC (LM 4006).
 *
 * @param l  the linker
 * @return the address
 */
uint32_t ndl_program_address(const ndl_linker *l);

/**
 * @brief Give the current data load address, #DCLC (LM 4006).
 *
 * @param l  the linker
 * @return the address
 */
uint32_t ndl_data_address(const ndl_linker *l);

#endif /* NDLINK_LINK_H */
