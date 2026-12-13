/*
 * archive.h - Archive (.a) library support for the ND-100 linker.
 *
 * Uses standard BSD archive format (same as ND-500 linker).
 */

#ifndef ARCHIVE_H
#define ARCHIVE_H

#include "aout16.h"

#define ARMAG   "!<arch>\n"     /* archive magic string */
#define SARMAG  8               /* length of ARMAG */
#define ARFMAG  "`\n"           /* member header trailer */

/* Archive member header (60 bytes on disk) */
struct ar_hdr {
    char ar_name[16];   /* member name, '/' terminated or space-padded */
    char ar_date[12];   /* modification time (decimal) */
    char ar_uid[6];     /* user ID (decimal) */
    char ar_gid[6];     /* group ID (decimal) */
    char ar_mode[8];    /* file mode (octal) */
    char ar_size[10];   /* file size in bytes (decimal) */
    char ar_fmag[2];    /* ARFMAG trailer */
};

/*
 * Load needed members from an archive library.
 *
 * Scans the archive for members that define currently-undefined
 * symbols.  Loads those members as object files and appends them
 * to the objs array.
 *
 * Repeats until no more symbols can be resolved (handles mutual
 * dependencies between archive members).
 *
 * arfile:  path to the .a archive file
 * objs:    array of object file pointers (may be reallocated)
 * nobj:    pointer to current count (updated on return)
 * maxobj:  pointer to current capacity (updated if grown)
 *
 * Returns 0 on success, -1 on error.
 */
int ar_load_needed(const char *arfile,
                   struct obj_file ***objs, int *nobj, int *maxobj);

#endif /* ARCHIVE_H */
