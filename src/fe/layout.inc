/*
 * layout.inc - how big a data-element is and where it lies, for the ND-500.
 * Part of parse.c.
 *
 * Every number here was read from what the real PLANC-500 G compiler put into its object
 * files: docs/be-nd500/code-patterns.md section 1 (probes GEN01, GEN02, GEN03, GEN26).
 * Nothing is taken from the manuals' formulas where the two differ (the User Guide's set
 * size formula does not match what was measured).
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
 * The other target machines get their own table when their back ends are built; the sizes
 * are "target layout facts" in the sense of docs/ir.md.
 */

/* Size and alignment of ONE element of a type (for an array type: of its element).
 * Returns 0 if the size is not known at compile time. */
static int type_size(const fe_type *t, uint32_t *size, uint32_t *align)
{
    switch (t->kind) {
    case TY_INTEGER:
        if (t->has_range) {
            if (!t->range_known)
                return 0;
            if ((t->lo >= 0 && t->hi <= 255) || (t->lo >= -128 && t->hi <= 127))
                *size = 1;
            else if ((t->lo >= 0 && t->hi <= 65535) || (t->lo >= -32768 && t->hi <= 32767))
                *size = 2;
            else
                *size = 4;
        } else
            *size = t->bits == 8 ? 1 : t->bits == 16 ? 2 : 4;
        *align = *size;
        return 1;
    case TY_BYTE:
        *size = *align = 1;
        return 1;
    case TY_BOOLEAN: case TY_ENUM:
        *size = *align = 4;
        return 1;
    case TY_REAL:
        *size = t->bits == 64 ? 8 : 4;
        *align = 4;
        return 1;
    case TY_POINTER:
        *size = (t->base && t->base->kind == TY_ARRAY) ? 12 : 4;
        *align = 4;
        return 1;
    case TY_ARRAY:
        return t->base ? type_size(t->base, size, align) : 0;
    case TY_RECORD:
        *size = t->rec_size;
        *align = 1;
        return t->rec_size != 0;
    case TY_SET: {
        uint32_t members;
        const fe_type *b = t->base;
        if (!b)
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
        *size = (members + 31u) / 32u * 4u;
        *align = 4;
        return *size != 0;
    }
    default:
        return 0;
    }
}

/* Gives every component of a record its place and the record its size. */
static void layout_record(fe_type *rec)
{
    fe_sym *f;
    uint32_t pos = 0;
    for (f = rec->fields; f; f = f->next) {
        uint32_t size, align;
        if (f->kind != SY_FIELD || !f->type || !type_size(f->type, &size, &align) ||
            f->count == 0) {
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
    if ((y->count == 0 && !y->empty) || !type_size(y->type, &size, &align))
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
