/*
 * reloc.h - Relocation processing for the ND-100 linker.
 */

#ifndef RELOC_H
#define RELOC_H

#include "aout16.h"

/*
 * Apply relocations to an object file's text and data segments.
 *
 * Each word in the text/data segments has a corresponding relocation
 * word in the trel/drel arrays.  This function modifies the segment
 * words in-place based on the relocation type and the object's
 * assigned base addresses.
 *
 * For REL_UNDEXT relocations, the symbol is looked up in the global
 * symbol table using the object's local symbol array.
 *
 * Returns 0 on success, -1 on error.
 */
int reloc_apply(struct obj_file *obj);

#endif /* RELOC_H */
