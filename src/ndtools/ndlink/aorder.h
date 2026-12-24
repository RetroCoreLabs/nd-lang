/*
 * aorder.h - the order of the things inside one a.out object of nd500-as, and the names
 * our compiler puts in its assembly text.
 *
 * An NRF module is ONE stream of orders. An a.out object keeps text and data apart, each
 * with its own table of relocations. The compiler's marks (planc_syncN_t / planc_syncN_d)
 * say how the two were interleaved; this file reads them and lists the definitions and the
 * relocations of the object in the order the compiler wrote them. Two users:
 *
 *   link.c      carries the orders out into a domain (ndl_load_aout)
 *   emitnrf.c   writes the orders as NRF groups (ndl_emit_nrf)
 *
 * The rules, their evidence and their limits are written beside the code in aorder.c.
 */
#ifndef NDLINK_AORDER_H
#define NDLINK_AORDER_H

#include <stddef.h>
#include <stdint.h>

#include "aout.h"

/* "ndlib_X" in the assembly text is the run-time routine "#X" (nd500-as reads '#' as the
 * start of a comment). */
#define AOUT_LIBRARY_PREFIX "ndlib_"
/* "ndnum_X" in the assembly text is the name X that starts with a digit (nd500-as takes no
 * such name; probe exp/QP01, ALIAS '5STCO'). */
#define AOUT_DIGIT_PREFIX "ndnum_"
/* The global text symbol that marks the main start address (emit.c: "planc_start"). */
#define AOUT_START_SYMBOL "planc_start"
/* Local symbols that give the true (often odd) length of the text and of the data. */
#define AOUT_TEXT_END_SYMBOL "planc_text_end"
#define AOUT_DATA_END_SYMBOL "planc_data_end"
/* "ndref_NAME" is a REF (program symbol) and "nddrf_NAME" a DRF (data symbol). */
#define AOUT_REF_PREFIX "ndref_"
#define AOUT_DRF_PREFIX "nddrf_"
/* The marks planc_syncN_t and planc_syncN_d. */
#define AOUT_SYNC_PREFIX "planc_sync"
/* marks[2n] is the text offset of pair n, marks[2n + 1] its data offset; this value where
 * a half has not been seen. */
#define AOUT_NO_MARK 0xFFFFFFFFu
/* The marks of declared storage and of late values (BUGS.md N21): planc_stoN_d / planc_enoN_d
 * start and end of a ".space" in the data, planc_lateN_bB_t after the four-byte frame-size field
 * of an entry instruction with B bytes of the instruction behind the field. */
#define AOUT_STORE_START_PREFIX "planc_sto"
#define AOUT_STORE_END_PREFIX "planc_eno"
#define AOUT_LATE_PREFIX "planc_late"
/* planc_jmpN_lL_t: behind a jump with a two-byte distance; the distance is the two bytes in
 * front, L numbers the label the jump goes to (src/planc/be-nd500/jumps.c). The older form
 * planc_jmpN_t (no label number) is still read; its label is AOUT_NO_MARK. */
#define AOUT_JUMP_PREFIX "planc_jmp"
/* planc_rtN_t: the end of a routine that is declared inside another (text offset). */
#define AOUT_NESTED_END_PREFIX "planc_rt"
/* planc_rdN_d: in the data, where the data-elements declared behind routine N start. */
#define AOUT_ROUTINE_DATA_PREFIX "planc_rd"
/* planc_modN_t / planc_modN_d: where module N (from 1) starts in the text and in the data. */
#define AOUT_MODULE_PREFIX "planc_mod"
/* *data_ref of aout_reference_name when the name does not say its kind. */
#define AOUT_REF_ANY (-1)

/* A two-byte jump distance: where it lies and which label the jump goes to. */
struct aout_jump
{
    uint32_t at;    /* text offset of the distance (the mark minus two) */
    uint32_t label; /* the label number L of planc_jmpN_lL_t, or AOUT_NO_MARK */
};

/* One thing of an a.out object that is carried out at its place in the order. */
struct aout_order
{
    uint32_t major;    /* the text offset the order stands at in the stream            */
    unsigned in_text;  /* 0: in the piece of data written when the text was at `major`;
                          1: in the text itself. Data comes first at the same `major`. */
    uint32_t at;       /* offset in its own part (0 for an object with no marks: the sort  */
                       /* then keeps the order of the tables)                              */
    uint32_t place;    /* offset in its own part, always: a definition's value, a field's address */
    unsigned rank;     /* 0 a definition, 1 a relocation: the tie at one address       */
    size_t seq;        /* its place in the tables of the file: the last tie            */
    unsigned is_reloc; /* 0: symbol number `index`; 1: relocation number `index`       */
    unsigned in_data;  /* a relocation: of the data (1) or of the text (0)             */
    size_t index;
};

/* One run of declared storage in the data: bytes from <= offset < to (an NRF "REP n, LDI 0"). */
struct aout_span
{
    uint32_t from;
    uint32_t to;
};

/* The sorted orders of one object. Fill f and name, call aout_order_build, free with
 * aout_order_free. */
struct aout_order_list
{
    const aout_file *f;        /* the object; set by the caller                         */
    const char *name;          /* its file name, for messages; set by the caller        */
    struct aout_order *orders; /* sorted                                                */
    size_t norders;
    uint32_t *marks; /* see AOUT_NO_MARK                                      */
    size_t nmarks;
    struct aout_span *spans; /* declared storage in the data, by rising offset              */
    size_t nspans;
    uint32_t *lates; /* text offsets of four-byte late values (frame sizes), rising       */
    size_t nlates;
    struct aout_jump *jumps; /* two-byte jump distances, by rising text offset */
    size_t njumps;
    uint32_t *ends; /* text offsets of the ends of nested routines, rising */
    size_t nends;
    uint32_t *rds; /* [N]: the data offset where routine N's frame sizes are patched, or
                      AOUT_NO_MARK; nrds is the highest N seen plus one */
    size_t nrds;
    uint32_t *mod_t; /* [N]: text offset where module N starts; N >= 1 */
    uint32_t *mod_d; /* [N]: data offset where module N starts */
    size_t nmods;    /* the highest N plus one (1 for an object of one module) */
    char err[256]; /* the reason, when aout_order_build returns -1          */
};

/** The name of a symbol in the link: "ndlib_X" becomes "#X". Returns the length, or -1. */
int aout_link_name(const char *name, uint8_t out[256]);

/** As aout_link_name, and sets *data_ref to 0 (ndref_), 1 (nddrf_) or AOUT_REF_ANY. */
int aout_reference_name(const char *name, uint8_t out[256], int *data_ref);

/** 1 if the name starts with ndref_ or nddrf_. */
int aout_is_reference_name(const char *name);

/**
 * @brief 1 if the name marks a main start address: "planc_start", or "planc_start_K" (K a
 *        decimal number) for a further PROGRAM of the same module (emit.c, write_entry).
 *
 * @param name  a symbol name of the object.
 * @return 1 or 0.
 */
int aout_is_start_symbol(const char *name);

/**
 * @brief The true length of the text or data of an object (see AOUT_TEXT_END_SYMBOL).
 * @return 0, or -1 with the reason in err
 */
int aout_true_length(const char *fname, char *err, size_t errsz, const aout_file *f,
                     const char *name, unsigned type, const uint8_t *part, uint32_t size,
                     uint32_t *length);

/**
 * @brief Read the marks, list the global definitions and the relocations, sort them.
 * @return 0, or -1 with the reason in ld->err
 */
int aout_order_build(struct aout_order_list *ld);

/** Free what aout_order_build made. */
void aout_order_free(struct aout_order_list *ld);

#endif /* NDLINK_AORDER_H */
