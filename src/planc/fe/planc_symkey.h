/*
 * planc_symkey.h - the type of a declaration as a short key, for comparing two
 * declarations of one name (lint rule L006, src/planc/lint/lint.c). Read-only: it looks at the
 * result of planc_analyse() and changes nothing.
 *
 * Kept out of planc.h on purpose: one function, used by the linter only.
 */
#ifndef PLANC_SYMKEY_H
#define PLANC_SYMKEY_H

#include "planc.h"

#include <stddef.h>

/**
 * @brief Writes the type of a declaration as a key: two declarations whose keys are
 *        equal have the same type, as far as the key goes.
 *
 * What the key holds (src/planc/fe/symkey.c):
 *   - INTEGER, INTEGER1, INTEGER2, INTEGER4: "I" and the size in bytes on `machine`
 *     (the "simple" row of the table in layout.inc, or "element" inside an array), so
 *     INTEGER and INTEGER2 are one key on the ND-100 and two on the ND-500;
 *   - REAL, REAL8: "R" and the size in bytes on `machine`, as above;
 *   - BOOLEAN "B", BYTE "Y";
 *   - an array: "A" and the element's key, once per dimension. The bounds are NOT in
 *     the key;
 *   - a routine: "P", the in-type, the out-type and each parameter type, in brackets.
 *
 * Anything else (INTEGER RANGE, a record, a set, an enumeration, a pointer, a type that
 * failed to parse) gives no key: the function returns 0, and the two declarations are
 * then not to be compared.
 *
 * @param res      the result of planc_analyse()
 * @param index    a declaration, below planc_symbol_count()
 * @param machine  100 or 500 (0 means 500): whose sizes are used
 * @param buf      out: the key, ended by a 0 byte
 * @param cap      room in buf
 * @return 1 when a key was written; 0 when the type has no key or buf is too small.
 */
int planc_symbol_type_key(const planc_result *res, size_t index, int machine, char *buf,
                          size_t cap);

#endif /* PLANC_SYMKEY_H */
