/*
 * archive.c - Archive (.a) library support for the ND-100 linker.
 *
 * Scans archive libraries for members that define needed symbols.
 * Supports both sequential scan and __.SYMDEF (ranlib) TOC.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "archive.h"
#include "symbol.h"
#include "util.h"

/*
 * Parse a decimal number from a fixed-width ASCII field,
 * ignoring trailing spaces.
 */
static long
parse_decimal(const char *s, int len)
{
    char buf[32];
    int i;

    if (len > (int)(sizeof(buf) - 1))
        len = (int)(sizeof(buf) - 1);
    memcpy(buf, s, len);
    buf[len] = '\0';

    /* Trim trailing spaces */
    for (i = len - 1; i >= 0 && buf[i] == ' '; i--)
        buf[i] = '\0';

    return strtol(buf, NULL, 10);
}

/*
 * Extract the member name from an ar_hdr, stripping trailing
 * '/' and spaces.  Returns a static buffer.
 */
static const char *
ar_member_name(struct ar_hdr *hdr)
{
    static char namebuf[17];
    int i;

    memcpy(namebuf, hdr->ar_name, 16);
    namebuf[16] = '\0';

    /* Strip trailing spaces and '/' */
    for (i = 15; i >= 0; i--) {
        if (namebuf[i] == ' ' || namebuf[i] == '/')
            namebuf[i] = '\0';
        else
            break;
    }

    return namebuf;
}

/*
 * Check if an archive member defines any currently-undefined symbol.
 * Does this by reading the member as a temporary object file and
 * checking its symbol table.
 *
 * Returns 1 if the member is needed, 0 if not.
 */
static int
member_needed(FILE *f, long member_offset, long member_size)
{
    long saved_pos;
    long sym_start;
    struct aout16_header hdr;
    int nsyms, i;
    long off_syms, off_str;
    uint32_t strx, strtab_size;
    uint16_t ntype, nvalue;
    char name[256];

    saved_pos = ftell(f);
    fseek(f, member_offset, SEEK_SET);

    /* Read header */
    if (!read_word(f, &hdr.a_magic) || hdr.a_magic != A_MAGIC) {
        fseek(f, saved_pos, SEEK_SET);
        return 0;   /* Not an object file member */
    }
    read_word(f, &hdr.a_text);
    read_word(f, &hdr.a_data);
    read_word(f, &hdr.a_bss);
    read_word(f, &hdr.a_syms);
    read_word(f, &hdr.a_entry);
    read_word(f, &hdr.a_zp);
    read_word(f, &hdr.a_flag);

    nsyms = hdr.a_syms / 4;
    if (nsyms == 0) {
        fseek(f, saved_pos, SEEK_SET);
        return 0;
    }

    /* Calculate symbol and string table offsets within the member */
    off_syms = member_offset + AOUTHDRSZ +
               (2 * hdr.a_zp + 2 * hdr.a_text + 2 * hdr.a_data) * 2;
    off_str = off_syms + hdr.a_syms * 2;

    /* Read string table size */
    fseek(f, off_str, SEEK_SET);
    if (!read_long(f, &strtab_size) || strtab_size < 4) {
        fseek(f, saved_pos, SEEK_SET);
        return 0;
    }

    /* Scan symbols for defined externals that we need */
    fseek(f, off_syms, SEEK_SET);
    for (i = 0; i < nsyms; i++) {
        uint8_t base_type;

        if (!read_long(f, &strx) ||
            !read_word(f, &ntype) ||
            !read_word(f, &nvalue))
            break;

        base_type = ntype & N_TYPE_MASK;

        /* Only interested in defined external symbols.
         * Common symbols (N_UNDF|N_EXT with value>0) count as
         * tentative definitions and can satisfy undefined refs. */
        if (!(ntype & N_EXT))
            continue;
        if (base_type == N_UNDF && nvalue == 0)
            continue;

        /* Read the symbol name from string table */
        sym_start = ftell(f);
        fseek(f, off_str + strx, SEEK_SET);

        memset(name, 0, sizeof(name));
        if (fread(name, 1, sizeof(name) - 1, f) == 0)
            name[0] = '\0';
        /* Ensure null-termination */
        name[sizeof(name) - 1] = '\0';

        fseek(f, sym_start, SEEK_SET);

        /* Check if this symbol is currently undefined in the global table.
         * For .comm (tentative) symbols, only match if the global
         * symbol has no common allocation yet -- once a member is
         * loaded and its .comm enters the table (common_size > 0),
         * we must not re-pull the same member on the next scan. */
        {
            struct ld_symbol *gsym = sym_lookup(name);
            if (gsym && !gsym->defined) {
                int is_common = (base_type == N_UNDF && nvalue > 0);
                if (is_common && gsym->common_size > 0)
                    continue;  /* already have common storage */
                fseek(f, saved_pos, SEEK_SET);
                if (verbose_flag)
                    fprintf(stderr, "  archive: need member for '%s'%s\n",
                            name, is_common ? " (common)" : "");
                return 1;
            }
        }
    }

    fseek(f, saved_pos, SEEK_SET);
    return 0;
}

/*
 * Read a member at the given file offset as an object file.
 * The member data starts at member_offset and is member_size bytes.
 *
 * We write the member to a temporary file and use aout16_read(),
 * or we could read directly.  For simplicity, we read directly
 * by creating a temporary file.
 */
static struct obj_file *
read_member(const char *arfile, long member_offset, long member_size,
            const char *member_name)
{
    FILE *af;
    FILE *tf;
    char tmpname[256];
    unsigned char *buf;
    struct obj_file *obj;

    af = fopen(arfile, "rb");
    if (!af)
        return NULL;

    /* Create a temp file with the member contents */
    snprintf(tmpname, sizeof(tmpname), "/tmp/nd100ld-%s-XXXXXX", member_name);
    {
        int fd = mkstemp(tmpname);
        if (fd < 0) {
            fclose(af);
            return NULL;
        }
        tf = fdopen(fd, "wb");
    }

    fseek(af, member_offset, SEEK_SET);
    buf = xmalloc(member_size);
    if ((long)fread(buf, 1, member_size, af) != member_size) {
        warning("%s(%s): short read", arfile, member_name);
        free(buf);
        fclose(af);
        fclose(tf);
        unlink(tmpname);
        return NULL;
    }
    fwrite(buf, 1, member_size, tf);
    free(buf);
    fclose(af);
    fclose(tf);

    /* Read the temp file as an object */
    obj = aout16_read(tmpname);
    unlink(tmpname);

    if (obj) {
        /* Replace filename with archive(member) notation */
        free(obj->filename);
        {
            char label[512];
            snprintf(label, sizeof(label), "%s(%s)", arfile, member_name);
            obj->filename = xstrdup(label);
        }
        /* Mark as archive-loaded so multiply-defined symbols are
         * not treated as fatal errors (first definition wins). */
        obj->from_archive = 1;
    }

    return obj;
}

int
ar_load_needed(const char *arfile,
               struct obj_file ***objs, int *nobj, int *maxobj)
{
    FILE *f;
    char magic[SARMAG];
    int loaded_any;
    int pass;

    f = fopen(arfile, "rb");
    if (!f) {
        warning("cannot open library %s", arfile);
        return -1;
    }

    /* Verify archive magic */
    if (fread(magic, 1, SARMAG, f) != SARMAG ||
        memcmp(magic, ARMAG, SARMAG) != 0) {
        warning("%s: not an archive", arfile);
        fclose(f);
        return -1;
    }

    /*
     * Single-pass scan: load any member that defines a currently-
     * undefined symbol.  The caller is responsible for entering
     * newly loaded members' symbols into the global table and
     * re-scanning the archive if needed (to handle mutual
     * dependencies between library members).
     */
    (void)loaded_any;
    (void)pass;

    fseek(f, SARMAG, SEEK_SET);

    while (1) {
        struct ar_hdr hdr;
        long pos;
        long member_size;
        long member_offset;
        const char *mname;

        pos = ftell(f);

        /* Read member header */
        if (fread(&hdr, sizeof(hdr), 1, f) != 1)
            break;  /* end of archive */

        if (memcmp(hdr.ar_fmag, ARFMAG, 2) != 0) {
            warning("%s: corrupt archive member header at offset %ld",
                    arfile, pos);
            break;
        }

        member_size = parse_decimal(hdr.ar_size, sizeof(hdr.ar_size));
        member_offset = ftell(f);
        mname = ar_member_name(&hdr);

        /* Skip __.SYMDEF and other special __.* members */
        if (mname[0] == '_' && mname[1] == '_' && mname[2] == '.') {
            fseek(f, member_offset + member_size, SEEK_SET);
            if (member_size & 1)
                fseek(f, 1, SEEK_CUR);
            continue;
        }

        /* Check if this member defines any needed symbol */
        if (member_needed(f, member_offset, member_size)) {
            struct obj_file *obj;

            obj = read_member(arfile, member_offset, member_size, mname);
            if (!obj) {
                fclose(f);
                return -1;
            }

            /* Add to object list */
            if (*nobj >= *maxobj) {
                *maxobj *= 2;
                *objs = xrealloc(*objs,
                                 *maxobj * sizeof(struct obj_file *));
            }
            (*objs)[*nobj] = obj;
            (*nobj)++;

            if (verbose_flag)
                fprintf(stderr, "  loaded %s(%s)\n", arfile, mname);
        }

        /* Advance to next member (pad to even byte) */
        fseek(f, member_offset + member_size, SEEK_SET);
        if (member_size & 1)
            fseek(f, 1, SEEK_CUR);
    }

    fclose(f);
    return 0;
}
