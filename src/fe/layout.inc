/*
 * layout.inc - how big a data-element is and where it lies: one table row per target
 * machine. Part of parse.c.
 *
 * THE ND-500 ROW. Every number was read from what the real PLANC-500 G compiler put into
 * its object files: docs/be-nd500/code-patterns.md section 1 (probes GEN01, GEN02, GEN03,
 * GEN26). Nothing is taken from the manuals' formulas where the two differ (the User
 * Guide's set size formula does not match what was measured).
 *
 *   type                                   bytes   starts on a multiple of
 *   INTEGER  INTEGER4  BOOLEAN  REAL         4       4
 *   enumeration, pointer                     4       4
 *   REAL8                                    8       4      (not 8: GEN01 puts one at 2334B)
 *   INTEGER2                                 2       2
 *   INTEGER1  BYTE                           1       1
 *   INTEGER RANGE (lo:hi)                    1, 2 or 4 - the smallest that holds the range;
 *                                            (0:255) and (-128:127) are 1 byte
 *   array, BYTES                             elements one after the other, aligned as one
 *                                            element is; nothing in front
 *   pointer to an array or to BYTES         12       4      (an array descriptor)
 *   RECORD                                   components aligned from the START of the
 *                                            record; the record itself is not aligned
 *   RECORD PACKED                            no gaps at all
 *   set                                      one bit per member, in whole 4-byte words
 *
 * THE ND-100 ROW. Read from what the real PLANC-100 F compiler put into its object for
 * probe GEN01 (docs/be-nd100/code-patterns.md section 1; the load addresses of
 * oracle-out/nd100/GEN01/GEN01.CODE) and for HELLO (BYTES). The ND-100 addresses words of
 * 16 bits, so every data-element starts on a word (2 bytes here).
 *
 *   as a data-element of its own             bytes
 *   INTEGER  INTEGER1  INTEGER2  BYTE          2     one word each - INTEGER1 and BYTE too
 *   BOOLEAN  enumeration  pointer              2
 *   INTEGER RANGE that fits 16 bits            2     (0:10), (0:255), (-128:127), (0:65535)
 *   INTEGER4, any wider range                  4     two words, the high word first
 *   REAL                                       6     three words (the machine of the
 *                                                    oracle has the 48-bit format)
 *   REAL8                                      8
 *   as an element of an array
 *   INTEGER                                    2     stack(0:300) is 301 words
 *   BYTE                                       1     BYTES: two characters to a word, the
 *                                                    first in the high byte
 *   NOT MEASURED, so 0 in the table and refused: arrays of any other element, pointers
 *   to arrays, records, sets.
 *
 * THE FRAME COLUMNS (head, errcode, descriptor, address) say how the stack element of a
 * routine is made on each machine. They are used by lower.c, which has the rule, the
 * evidence and the limits in its comment "THE FRAME PER MACHINE".
 */

static const target_layout layouts[] = {
    { 500,
      /*          INTEGER I1 I2 I4  R8 R16 R32  BYTE BOOL ENUM  REAL REAL8  PTR APTR */
      /* simple  */ { 4,  1, 2, 4,  1, 2,  4,   1,   4,   4,    4,   8,     4,  12 },
      /* element */ { 4,  1, 2, 4,  1, 2,  4,   1,   4,   4,    4,   8,     4,  12 },
      /* max_align */ 4, /* unit */ 1, /* set_word */ 4, /* records */ 1,
      /* frame: head */ 20, /* errcode */ 12, /* descriptor */ 12, /* address */ 4,
      /* for_start_first */ 0 },
    { 100,
      /* simple  */ { 2,  2, 2, 4,  2, 2,  4,   2,   2,   2,    6,   8,     2,  0 },
      /* element */ { 2,  0, 0, 0,  0, 0,  0,   1,   0,   0,    0,   0,     0,  0 },
      /* max_align */ 2, /* unit */ 2, /* set_word */ 0, /* records */ 0,
      /* descriptor 6: an array or BYTES parameter is three WORDS in the stack element -
       * the address index 0 would have, the lowest index, the highest index. Measured on
       * PLANC-100 F, tests/oracle100 DA3: "MININDEX(v,1) RETURN" is LDA ,B -171 and
       * MAXINDEX LDA ,B -170 with v the first parameter (listing 474, 503), and a
       * parameter behind v lies at B -167 (512); the caller writes the three words with
       * STF ,X 6 (647-654). docs/be-nd100/data-patterns.md section 2.4. */
      /* frame: head */ 12, /* errcode */ 10, /* descriptor */ 6, /* address */ 0,
      /* for_start_first */ 1 }
};

const target_layout *fe_layout(int data_layout)
{
    return data_layout == 100 ? &layouts[1] : &layouts[0];
}

int fe_layout_kind(const fe_type *t, layout_kind *k)
{
    switch (t->kind) {
    case TY_INTEGER:
        if (t->has_range) {
            if (!t->range_known)
                return 0;
            if ((t->lo >= 0 && t->hi <= 255) || (t->lo >= -128 && t->hi <= 127))
                *k = LK_RANGE8;
            else if ((t->lo >= 0 && t->hi <= 65535) || (t->lo >= -32768 && t->hi <= 32767))
                *k = LK_RANGE16;
            else
                *k = LK_RANGE32;
        } else
            *k = t->bits == 0 ? LK_INTEGER : t->bits == 8 ? LK_INTEGER1
               : t->bits == 16 ? LK_INTEGER2 : LK_INTEGER4;
        return 1;
    case TY_BYTE:    *k = LK_BYTE;    return 1;
    case TY_BOOLEAN: *k = LK_BOOLEAN; return 1;
    case TY_ENUM:    *k = LK_ENUM;    return 1;
    case TY_REAL:    *k = t->bits == 64 ? LK_REAL8 : LK_REAL; return 1;
    case TY_POINTER:
        *k = (t->base && t->base->kind == TY_ARRAY) ? LK_ARRAY_POINTER : LK_POINTER;
        return 1;
    default:
        return 0;
    }
}

/* Size and alignment of one data-element of a type; `element`: of one element of an array
 * of that type. Returns 0 if the size is not known at compile time or not measured on the
 * machine of `L`. */
static int type_size_of(const target_layout *L, const fe_type *t, int element,
                        uint32_t *size, uint32_t *align)
{
    layout_kind k;

    if (fe_layout_kind(t, &k)) {
        *size = element ? L->element[k] : L->simple[k];
        *align = *size < L->max_align ? *size : L->max_align;
        if (*align < L->unit)
            *align = L->unit;
        return *size != 0;
    }
    switch (t->kind) {
    case TY_ARRAY:
        return t->base ? type_size_of(L, t->base, 1, size, align) : 0;
    case TY_RECORD:
        if (!L->records)
            return 0;
        *size = t->rec_size;
        *align = 1;
        return t->rec_size != 0;
    case TY_SET: {
        uint32_t members;
        const fe_type *b = t->base;
        if (!b || !L->set_word)
            return 0;
        if (b->kind == TY_ENUM) {
            const fe_sym *f;
            members = 0;
            for (f = b->fields; f; f = f->next)
                members++;
        } else if (b->kind == TY_INTEGER && b->has_range && b->range_known && b->hi >= 0)
            members = (uint32_t)b->hi + 1u;
        else
            return 0;
        *size = (members + L->set_word * 8u - 1u) / (L->set_word * 8u) * L->set_word;
        *align = L->set_word;
        return *size != 0;
    }
    default:
        return 0;
    }
}

/* Size and alignment of ONE element of a type (for an array type: of its element).
 * Returns 0 if the size is not known. */
static int type_size(const target_layout *L, const fe_type *t, uint32_t *size, uint32_t *align)
{
    return type_size_of(L, t, 0, size, align);
}

/* Gives every component of a record its place and the record its size. */
static void layout_record(const target_layout *L, fe_type *rec)
{
    fe_sym *f;
    uint32_t pos = 0;
    for (f = rec->fields; f; f = f->next) {
        uint32_t size, align;
        if (!L->records || f->kind != SY_FIELD || !f->type ||
            !type_size(L, f->type, &size, &align) || f->count == 0) {
            rec->rec_size = 0;                 /* a component of unknown size */
            return;
        }
        if (!rec->packed)
            pos = (pos + align - 1u) / align * align;
        f->offset = pos;
        f->size = size * f->count;
        f->placed = 1;
        pos += f->size;
    }
    rec->rec_size = pos;
}

/* Gives a newly declared data-element its place in the data area of its module. Only
 * module-level data is placed here; locals of a routine live in its stack frame, which
 * the back end lays out. `no_storage`: an equivalence, an import or a predeclaration -
 * the name gets no room of its own. */
static void place(parser *p, fe_sym *y, int no_storage)
{
    uint32_t size, align;
    planc_result *res = p->res;

    if (y->kind != SY_VAR || p->sc->kind != SC_MODULE || no_storage || !y->type)
        return;
    if ((y->count == 0 && !y->empty) || !type_size(p->lay, y->type, &size, &align))
        return;
    p->sc->data_size = (p->sc->data_size + align - 1u) / align * align;
    y->offset = p->sc->data_size;
    y->size = size * y->count;
    y->placed = 1;
    p->sc->data_size += y->size;
    res->data = realloc(res->data, (res->ndata + 1) * sizeof *res->data);
    if (!res->data) {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    res->data[res->ndata++] = y;
}
