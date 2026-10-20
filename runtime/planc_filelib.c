/*
 * planc_filelib.c - the file standard routines of PLANC-LIB on the host: #OPFI (OPEN),
 * #CLFI (CLOSE), #FILO (FILESIZE), #BLACK (BLOCKSIZE), #UTFI (OUTPUT with a record
 * number) and #INFI (INPUT with a record number). A compiled PLANC program calls them as
 * planc_p_OPFI, planc_p_CLFI, planc_p_FILO, planc_p_BLACK, planc_p_UTFI, planc_p_INFI
 * (the library name without the #, like every library routine of the host back end).
 *
 * SOURCE. The steps below are the steps of the real routines. They were read from the
 * code of the real PLANC-LIB in a domain linked by the real ND Linker B01 (nd500-dis -a -x
 * -noansi of the DOM of the probes tests/oracle/file/FI01, FI03, FI04, FI05) and checked
 * against the monitor calls the real program makes on nd500x (tests/oracle/filelib/M01
 * to M05, docs/measurements/file-routines-library-2026-10-20.md and
 * docs/measurements/file-routines-host-2026-10-20.md). Each routine is two levels, like
 * the real one: the outer routine works out the parameters, the inner one holds the
 * monitor call and `IF K RET`. The monitor is ndmonlib through planc_mon_direct, the
 * same call the real inner routine makes with CALL 37'0B+n.
 *
 * ERRORS. Neither level makes an error code. An error is the K flag the monitor sets and
 * the monitor's code in W1; the routine returns with both unchanged (IF K RET).
 *
 * THE FRAME. As in every routine of PLANC-LIB: the parameters lie behind B.14H (a
 * WRITE or value parameter is one word, a BYTES parameter is a descriptor of three
 * words: the address for index 0, the lowest and the highest index), the in-value is in
 * W1. The frame sizes below are the ENTS demands of the real routines.
 *
 * NOT MEASURED, STOPS THE PROGRAM BY NAME (planc_stop): a character above 7FH in a name,
 * a type or an access text, a lowest index of a BYTES array that is negative and not a
 * multiple of 4. The real routines do something with them; what was not read.
 */
#include "planc_mon_ndmon.h"
#include "planc_rt.h"

/* The monitor calls the routines make, DECIMAL numbers (50B is 40). */
enum
{
    MON_CLOSE = 35u, /* 43B CloseFile         */
    MON_OPEN = 40u,  /* 50B OpenFile          */
    MON_RMAX = 50u,  /* 62B GetBytesInFile    */
    MON_SETBS = 62u, /* 76B SetBlockSize      */
    MON_RFILE = 79u, /* 117B ReadFromFile     */
    MON_WFILE = 80u  /* 120B WriteToFile      */
};

/* Sizes the real #OPFI uses (read from its code). */
enum
{
    NAME_MAX_CHARS = 0x95, /* "w comp2 b.54,$95": at most 149 characters of a name   */
    TYPE_MAX_CHARS = 4,    /* "w comp2 b.54,$4": at most 4 characters of a type      */
    TERMINATOR = 0x27      /* "by move $27,..": the byte that ends a name or a type  */
};

/* The set of characters a file name or a type may hold: data of the real library (domain
 * data 53CH, eight words). The character c is in the set when bit (c AND 0FH) of word
 * (c shifted right 4) is 1. The loop that copies a name stops at the first character that
 * is not in the set (a blank, an underscore, a slash, ...). */
static const uint32_t name_set[8] = {0x00000000u, 0x00000000u, 0x00006B04u, 0x00000FFFu,
                                     0x0000FFFEu, 0x000007FFu, 0x0000FFFEu, 0x000007FFu};

/* The access texts: the first two characters of the text, blank filled, and the access
 * code of the monitor (data of the real library, 4ECH, ten entries of eight bytes: two
 * characters, two zero bytes, the code in a word). */
typedef struct
{
    uint8_t c0;
    uint8_t c1;
    uint32_t code;
} access_entry;

static const access_entry access_table[10] = {
    {'W', ' ', 0u}, {'R', ' ', 1u}, {'W', 'X', 2u}, {'R', 'X', 3u}, {'R', 'W', 4u},
    {'W', 'A', 5u}, {'W', 'C', 6u}, {'R', 'C', 7u}, {'D', ' ', 8u}, {'D', 'C', 9u}};

/* The text of the default type (data 55CH) used for an empty type. */
static const char default_type[4] = {'S', 'Y', 'M', 'B'};
/* The texts the whole access text is compared with (data 560H and 564H). */
static const char text_read[4] = {'R', 'E', 'A', 'D'};
static const char text_write[5] = {'W', 'R', 'I', 'T', 'E'};

static void stop_not_measured(const char *what)
{
    planc_stop(what);
}

/* The monitor call `number` with the operand addresses addr[0..count-1]. */
static void monitor_call(uint32_t number, uint32_t count, const uint32_t *addr)
{
    planc_mon_direct(number, count, addr);
}

/* ---- #CLFI --------------------------------------------------------------------------- */

/* The inner routine of #CLFI (code 292H): CALL 37'43B,1,b.14H; IF K RET; RET. */
static void clfi_inner(uint32_t pb)
{
    uint32_t b = planc_ents(pb, 0x18u, 0);
    uint32_t addr[1];

    addr[0] = b + 0x14u;
    monitor_call(MON_CLOSE, 1u, addr);
}

/* #CLFI - CLOSE(file). The file number is the one parameter, by value. */
void planc_p_CLFI(uint32_t pb)
{
    uint32_t b = planc_ents(pb, 0x18u, 0);
    uint32_t r = planc_ld4(b + 8u);

    planc_st4(r + 0x14u, planc_ld4(b + 0x14u));
    clfi_inner(b);
}

/* ---- #FILO --------------------------------------------------------------------------- */

/* The inner routine of #FILO (code 63H): CALL 37'62B,2,b.14H,b.1CH; IF K RET;
 * W1 := b.1CH; RET. */
static void filo_inner(uint32_t pb)
{
    uint32_t b = planc_ents(pb, 0x20u, 0);
    uint32_t addr[2];

    addr[0] = b + 0x14u;
    addr[1] = b + 0x1Cu;
    planc_st4(b + 0x1Cu, 0u);
    monitor_call(MON_RMAX, 2u, addr);
    if (planc_k)
    {
        return;
    }
    planc_w1 = planc_ld4(b + 0x1Cu);
}

/* #FILO - FILESIZE(file): the number of bytes the monitor says the file holds, in W1,
 * not changed. */
void planc_p_FILO(uint32_t pb)
{
    uint32_t b = planc_ents(pb, 0x1Cu, 0);
    uint32_t r = planc_ld4(b + 8u);

    planc_st4(r + 0x14u, planc_ld4(b + 0x14u));
    filo_inner(b);
}

/* ---- #BLACK -------------------------------------------------------------------------- */

/* The inner routine of #BLACK (code 51H): the in-value arrives in W1 and is shifted left
 * one bit (W SHA R1,1); CALL 37'76B,2,b.14H,b.1CH; IF K RET; RET. */
static void black_inner(uint32_t pb)
{
    uint32_t b = planc_ents(pb, 0x20u, 0);
    uint32_t addr[2];

    planc_st4(b + 0x18u, planc_w1);
    planc_st4(b + 0x1Cu, planc_w1);
    planc_w1 = planc_ld4(b + 0x1Cu) << 1; /* W SHA R1,1: the bit shifted out is lost */
    planc_st4(b + 0x1Cu, planc_w1);
    addr[0] = b + 0x14u;
    addr[1] = b + 0x1Cu;
    monitor_call(MON_SETBS, 2u, addr);
}

/* #BLACK - n BLOCKSIZE(file): the size n comes in W1 and is shifted right one bit
 * (arithmetic), then left one bit by the inner routine: the lowest bit is cleared. */
void planc_p_BLACK(uint32_t pb)
{
    uint32_t b = planc_ents(pb, 0x1Cu, 0);
    uint32_t r;
    int32_t v = (int32_t)planc_w1;

    planc_st4(b + 0x18u, planc_w1);
    v = v >> 1; /* W SHA R1,-1: arithmetic shift right (gcc and clang) */
    planc_w1 = (uint32_t)v;
    r = planc_ld4(b + 8u);
    planc_st4(r + 0x14u, planc_ld4(b + 0x14u));
    black_inner(b);
}

/* ---- #UTFI and #INFI ------------------------------------------------------------------ */

/* The inner routine of #UTFI and #INFI (code 113H and 0EFH): the monitor call 120B (80)
 * or 117B (79) with FileNo, the flag 0, the buffer, the record number and the bytes.
 *
 * The frame the outer routine prepared: 14H file, 18H the flag word (0), 1CH the
 * descriptor (address, lowest index / 4, highest index / 4), 28H the record number, 2CH
 * the length counted in 16-bit units rounded up. The buffer address is the address word
 * plus FOUR TIMES the lowest index / 4 (W2 LADDR @b.1CH+ with W1 = b.20H: the index of a
 * word array scales by 4; probe HF1 checks it); the byte count is the length * 2. */
static void io_inner(uint32_t pb, uint32_t number)
{
    uint32_t b = planc_ents(pb, 0x38u, 0);
    uint32_t addr[5];
    uint32_t index = planc_ld4(b + 0x20u);

    planc_st4(b + 0x30u, planc_ld4(b + 0x1Cu) + (index << 2));
    planc_st4(b + 0x34u, planc_ld4(b + 0x2Cu) << 1); /* W SHA R3,1 */
    addr[0] = b + 0x14u;
    addr[1] = b + 0x18u;
    addr[2] = planc_ld4(b + 0x30u); /* @b.30H: the address the word holds */
    addr[3] = b + 0x28u;
    addr[4] = b + 0x34u;
    monitor_call(number, 5u, addr);
}

/* The outer routine of #UTFI and #INFI (code 9BH and 47H). Parameters: 14H the file
 * number, 18H the record number, 1CH 20H 24H the BYTES array (address, lowest index,
 * highest index). Returns highest - lowest + 1 in W1, whatever the monitor moved. */
static void io_outer(uint32_t pb, uint32_t number)
{
    uint32_t b = planc_ents(pb, 0x44u, 0);
    int32_t lo = (int32_t)planc_ld4(b + 0x20u);
    int32_t hi = (int32_t)planc_ld4(b + 0x24u);
    int32_t words = (hi - lo + 2) >> 1; /* W1 := hi - lo + 1 + 1; W SHA R1,-1 */
    uint32_t r;

    if (lo < 0 && (lo % 4) != 0)
    {
        stop_not_measured("OUTPUT or INPUT of a file with a BYTES array whose lowest index is "
                          "negative and not a multiple of 4: not measured (BUGS.md B10)");
    }
    planc_st4(b + 0x2Cu, (uint32_t)words);
    planc_st4(b + 0x30u, (uint32_t)(lo / 4));
    planc_st4(b + 0x34u, (uint32_t)(hi / 4));
    r = planc_ld4(b + 8u);
    planc_st4(r + 0x14u, planc_ld4(b + 0x14u));
    planc_st4(r + 0x18u, 0u); /* the flag: a word of the library's data, 0 */
    planc_st4(r + 0x1Cu, planc_ld4(b + 0x1Cu));
    planc_st4(r + 0x20u, (uint32_t)(lo / 4)); /* the descriptor behind the address */
    planc_st4(r + 0x24u, (uint32_t)(hi / 4));
    planc_st4(r + 0x28u, planc_ld4(b + 0x18u));
    planc_st4(r + 0x2Cu, (uint32_t)words);
    io_inner(b, number);
    if (planc_k)
    {
        return;
    }
    planc_w1 = (uint32_t)(hi - lo + 1);
}

/* #UTFI - OUTPUT(file, record, array) =: n. */
void planc_p_UTFI(uint32_t pb)
{
    io_outer(pb, MON_WFILE);
}

/* #INFI - INPUT(file, record, array) =: n. */
void planc_p_INFI(uint32_t pb)
{
    io_outer(pb, MON_RFILE);
}

/* ---- #OPFI --------------------------------------------------------------------------- */

/* One character of a name or a type into buf: 1 when it is stored. The characters of the
 * set are stored, a lower case letter as a capital (AND 60H = 60H: minus 20H); the first
 * character outside the set ends the copy. */
static int store_name_char(uint32_t c, uint32_t buf, uint32_t index)
{
    if (c > 0x7Fu)
    {
        stop_not_measured("OPEN with a file name or a type that holds a character above "
                          "7FH: not measured (BUGS.md B10)");
    }
    if (((name_set[c >> 4] >> (c & 0xFu)) & 1u) == 0u)
    {
        return 0;
    }
    if ((c & 0x60u) == 0x60u)
    {
        c -= 0x20u;
    }
    planc_st1(buf + index, c);
    return 1;
}

/* Copies the characters lo..hi of the BYTES text (address for index 0 `text`) into buf
 * as far as the set allows and `limit` characters; ends the copy with the byte 27B. */
static void copy_name(uint32_t text, int32_t lo, int32_t hi, uint32_t buf, uint32_t limit)
{
    uint32_t count = 0;
    int32_t i;

    for (i = lo; i <= hi; i++)
    {
        if (!store_name_char(planc_ld1(text + (uint32_t)i), buf, count))
        {
            break;
        }
        count++;
        if (count >= limit)
        {
            break;
        }
    }
    planc_st1(buf + count, TERMINATOR);
}

/* The access code of the text lo..hi at `text`: the first two characters that are not
 * blanks (a lower case letter as a capital), looked up in access_table; -1 when there is
 * no such entry and the whole text is neither READ (11) nor WRITE (10), compared as it
 * is. */
static uint32_t access_code(uint32_t text, int32_t lo, int32_t hi)
{
    uint8_t two[2] = {' ', ' '};
    uint32_t count = 0;
    int32_t i;
    uint32_t k;
    int32_t len;

    for (i = lo; i <= hi; i++)
    {
        uint32_t c = planc_ld1(text + (uint32_t)i);
        if (c == ' ')
        {
            continue; /* a blank is skipped, it does not count */
        }
        if (c > 0x7Fu)
        {
            stop_not_measured("OPEN with an access text that holds a character above 7FH: "
                              "not measured (BUGS.md B10)");
        }
        if ((c & 0x60u) == 0x60u)
        {
            c -= 0x20u;
        }
        two[count] = (uint8_t)c;
        count++;
        if (count >= 2u)
        {
            break;
        }
    }
    for (k = 0; k < 10u; k++)
    {
        if (access_table[k].c0 == two[0] && access_table[k].c1 == two[1])
        {
            return access_table[k].code;
        }
    }
    /* SCOPA with the pad byte 0 of the whole text (the shorter side is filled with 0) */
    len = hi - lo + 1;
    for (k = 0; k < 2u; k++)
    {
        const char *s = k == 0 ? text_read : text_write;
        int32_t n = k == 0 ? 4 : 5;
        int32_t m = len > n ? len : n;
        int32_t j;
        int same = 1;
        for (j = 0; j < m && same; j++)
        {
            uint32_t a = j < len ? planc_ld1(text + (uint32_t)(lo + j)) : 0u;
            uint32_t c = j < n ? (uint32_t)(uint8_t)s[j] : 0u;
            same = a == c;
        }
        if (same)
        {
            return k == 0 ? 11u : 10u;
        }
    }
    return 0xFFFFFFFFu;
}

/* The inner routine of #OPFI (code 2A1H): the name (address, 0, 149), the type (address,
 * 0, 4) and the access code, in the frame behind 14H, 20H and 2CH. Copies the name and
 * the type, byte for byte, into its own buffers, puts the byte 27B behind each, and makes
 * the monitor call 50B with the file number 0, the access code and the two texts as
 * (length, address) pairs. The file number comes back in W1. */
static void opfi_inner(uint32_t pb)
{
    enum
    {
        NAME_AT = 0x44u, /* b.44H: the copy of the name, 151 bytes */
        TYPE_AT = 0xDCu, /* the copy of the type, 6 bytes          */
        FILE_AT = 0xECu  /* b.ECH: the file number, 0 in, the number out */
    };
    uint32_t b = planc_ents(pb, 0x108u, 0);
    uint32_t addr[4];
    uint32_t n;
    uint32_t i;
    uint32_t name = planc_ld4(b + 0x14u);
    uint32_t type = planc_ld4(b + 0x20u);

    n = 0;
    for (i = 0; i <= 149u; i++) /* lowest 0, highest 149 of the name descriptor */
    {
        planc_st1(b + NAME_AT + n, planc_ld1(name + i));
        n++;
    }
    planc_st1(b + NAME_AT + n, TERMINATOR);
    planc_st4(b + 0x34u, n + 1u);
    planc_st4(b + 0x38u, b + NAME_AT);
    n = 0;
    for (i = 0; i <= 4u; i++) /* lowest 0, highest 4 of the type descriptor */
    {
        planc_st1(b + TYPE_AT + n, planc_ld1(type + i));
        n++;
    }
    planc_st1(b + TYPE_AT + n, TERMINATOR);
    planc_st4(b + 0x3Cu, n + 1u);
    planc_st4(b + 0x40u, b + TYPE_AT);
    planc_st4(b + FILE_AT, 0u);
    addr[0] = b + FILE_AT;
    addr[1] = b + 0x2Cu; /* the access code */
    addr[2] = b + 0x34u;
    addr[3] = b + 0x3Cu;
    monitor_call(MON_OPEN, 4u, addr);
    if (planc_k)
    {
        return;
    }
    planc_w1 = planc_ld4(b + FILE_AT);
}

/* #OPFI - OPEN(file, access, name, type). Parameters: 14H the file number (WRITE), 18H
 * the access text, 24H the name, 30H the type (BYTES descriptors of three words each).
 * The file number comes back in W1 and in the WRITE parameter. */
void planc_p_OPFI(uint32_t pb)
{
    enum
    {
        NAME_AT = 0x5Du, /* b.5DH: the name, 150 bytes  */
        TYPE_AT = 0x58u  /* b.58H: the type, 5 bytes    */
    };
    uint32_t b = planc_ents(pb, 0x118u, 0);
    uint32_t a_addr = planc_ld4(b + 0x18u);
    int32_t a_lo = (int32_t)planc_ld4(b + 0x1Cu);
    int32_t a_hi = (int32_t)planc_ld4(b + 0x20u);
    uint32_t n_addr = planc_ld4(b + 0x24u);
    int32_t n_lo = (int32_t)planc_ld4(b + 0x28u);
    int32_t n_hi = (int32_t)planc_ld4(b + 0x2Cu);
    uint32_t t_addr = planc_ld4(b + 0x30u);
    int32_t t_lo = (int32_t)planc_ld4(b + 0x34u);
    int32_t t_hi = (int32_t)planc_ld4(b + 0x38u);
    uint32_t code;
    uint32_t r;
    uint32_t i;

    /* the type: an empty type (highest index -1) is SYMB */
    if (t_hi == -1)
    {
        for (i = 0; i < 4u; i++)
        {
            planc_st1(b + TYPE_AT + i, (uint32_t)(uint8_t)default_type[i]);
        }
        planc_st1(b + TYPE_AT + 4u, TERMINATOR);
    }
    else
    {
        copy_name(t_addr, t_lo, t_hi, b + TYPE_AT, TYPE_MAX_CHARS);
    }
    copy_name(n_addr, n_lo, n_hi, b + NAME_AT, NAME_MAX_CHARS);
    code = access_code(a_addr, a_lo, a_hi);

    r = planc_ld4(b + 8u);
    planc_st4(r + 0x14u, b + NAME_AT);
    planc_st4(r + 0x18u, 0u);
    planc_st4(r + 0x1Cu, NAME_MAX_CHARS);
    planc_st4(r + 0x20u, b + TYPE_AT);
    planc_st4(r + 0x24u, 0u);
    planc_st4(r + 0x28u, TYPE_MAX_CHARS);
    planc_st4(r + 0x2Cu, code);
    opfi_inner(b);
    if (planc_k)
    {
        return;
    }
    planc_st4(b + 0x14u, planc_w1);
}
