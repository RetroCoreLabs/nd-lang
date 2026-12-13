/*
 * nd100-dump - ND-100 a.out16 file inspector
 *
 * Displays metadata from ND-100 object files and executables
 * in the a.out16 format (magic 0407, 0411, 0431) produced by the
 * ND-100 assembler and linker.
 *
 * Usage: nd100-dump [-hsrtxua] file.o [file2.o ...]
 *   -h  Show header and file layout (default)
 *   -s  Show symbol table
 *   -u  Show unresolved (undefined) symbols only
 *   -r  Show relocation information
 *   -t  Show string table
 *   -x  Show hex/octal dump of text and data sections
 *   -a  Show all (equivalent to -hsrtx)
 *
 * Build:  cc -o nd100-dump nd100-dump.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

/* a.out magic numbers */
#define A_MAGIC     0407    /* combined text+data (OMAGIC) */
#define A_MAGIC3    0411    /* separate text and data (split I/D) */
#define A_MAGIC_XEXEC 0431  /* auto-overlay (xexec) */

/* Header size in bytes */
#define AOUTHDRSZ   16
#define OVLHDRSZ    32      /* 16-word overlay header (xexec only) */
#define LD_NOVL     15      /* max overlay groups */
#define OVBASE      0130000 /* overlay window VA */

/* Relocation type constants (bits 1-3 of relocation word) */
#define REL_8       001
#define REL_ZP      002
#define REL_TEXT    004
#define REL_DATA    006
#define REL_BSS     010
#define REL_ABS     012
#define REL_UNDEXT  014
#define REL_BPTR    016
#define RELMSK      016

/* Symbol type constants */
#define N_UNDF      0x00
#define N_ABS       0x01
#define N_TEXT      0x02
#define N_DATA      0x03
#define N_BSS       0x04
#define N_ZREL      0x05
#define N_EXT       0x20
#define N_TYPE_MASK 0x1F

/* Command line flags */
static int show_header;
static int show_symbols;
static int show_unresolved;
static int show_reloc;
static int show_strings;
static int show_hex;

/* Parsed file data */
struct aout16_file {
	uint16_t a_magic;
	uint16_t a_text;
	uint16_t a_data;
	uint16_t a_bss;
	uint16_t a_syms;
	uint16_t a_entry;
	uint16_t a_zp;
	uint16_t a_flag;

	uint16_t *text;
	uint16_t *data;
	uint16_t *trel;
	uint16_t *drel;

	uint32_t *sym_strx;
	uint16_t *sym_type;
	uint16_t *sym_value;
	int nsyms;

	char *strtab;
	uint32_t strtab_size;

	/* xexec overlay header (magic 0431 only) */
	uint16_t ov_max;            /* max overlay size */
	uint16_t ov_siz[LD_NOVL];  /* per-group text sizes */
	int novl;                   /* number of non-zero overlays */
	uint16_t *ovl_text[LD_NOVL]; /* overlay text sections */
};

/*
 * Read a 16-bit little-endian word from file.
 */
static int
read_word(FILE *f, uint16_t *out)
{
	unsigned char buf[2];

	if (fread(buf, 1, 2, f) != 2)
		return 0;
	*out = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
	return 1;
}

/*
 * Read a 32-bit little-endian long from file.
 */
static int
read_long(FILE *f, uint32_t *out)
{
	uint16_t lo, hi;

	if (!read_word(f, &lo) || !read_word(f, &hi))
		return 0;
	*out = (uint32_t)lo | ((uint32_t)hi << 16);
	return 1;
}

static const char *
reltype_name(uint16_t rtype)
{
	switch (rtype & RELMSK) {
	case 000:       return "NONE";
	case REL_ZP:    return "ZP";
	case REL_TEXT:  return "TEXT";
	case REL_DATA:  return "DATA";
	case REL_BSS:   return "BSS";
	case REL_ABS:   return "ABS";
	case REL_UNDEXT: return "UNDEXT";
	case REL_BPTR:  return "BPTR";
	default:        return "???";
	}
}

static const char *
symtype_name(uint16_t ntype)
{
	static char buf[64];
	const char *base;
	int ext = ntype & N_EXT;

	switch (ntype & N_TYPE_MASK) {
	case N_UNDF: base = "UNDF"; break;
	case N_ABS:  base = "ABS";  break;
	case N_TEXT: base = "TEXT"; break;
	case N_DATA: base = "DATA"; break;
	case N_BSS:  base = "BSS";  break;
	case N_ZREL: base = "ZREL"; break;
	default:
		snprintf(buf, sizeof(buf), "?%02x%s",
			 ntype & N_TYPE_MASK, ext ? "|EXT" : "");
		return buf;
	}

	if (ext) {
		snprintf(buf, sizeof(buf), "%s|EXT", base);
		return buf;
	}
	return base;
}

static const char *
sym_name(struct aout16_file *af, int idx)
{
	uint32_t strx;

	if (idx < 0 || idx >= af->nsyms)
		return "<invalid>";
	strx = af->sym_strx[idx];
	if (af->strtab == NULL || strx >= af->strtab_size)
		return "<bad strx>";
	return af->strtab + strx;
}

/*
 * Read and parse an a.out16 file.
 * Returns 0 on success, -1 on error.
 */
static int
aout16_read(FILE *f, const char *filename, struct aout16_file *af)
{
	long off_text, off_data, off_trel, off_drel, off_syms, off_str;
	int i;

	memset(af, 0, sizeof(*af));

	/* Read header */
	if (!read_word(f, &af->a_magic) || !read_word(f, &af->a_text) ||
	    !read_word(f, &af->a_data) || !read_word(f, &af->a_bss) ||
	    !read_word(f, &af->a_syms) || !read_word(f, &af->a_entry) ||
	    !read_word(f, &af->a_zp)   || !read_word(f, &af->a_flag)) {
		fprintf(stderr, "nd100-dump: %s: truncated header\n", filename);
		return -1;
	}

	if (af->a_magic != A_MAGIC && af->a_magic != A_MAGIC3 &&
	    af->a_magic != A_MAGIC_XEXEC) {
		fprintf(stderr, "nd100-dump: %s: bad magic 0%o "
			"(expected 0%o, 0%o, or 0%o)\n",
			filename, af->a_magic, A_MAGIC, A_MAGIC3,
			A_MAGIC_XEXEC);
		return -1;
	}

	/* Read xexec overlay header if present */
	if (af->a_magic == A_MAGIC_XEXEC) {
		int k;
		if (!read_word(f, &af->ov_max)) {
			fprintf(stderr, "%s: truncated overlay header\n",
				filename);
			return -1;
		}
		af->novl = 0;
		for (k = 0; k < LD_NOVL; k++) {
			if (!read_word(f, &af->ov_siz[k])) {
				fprintf(stderr,
					"%s: truncated overlay header\n",
					filename);
				return -1;
			}
			if (af->ov_siz[k] > 0)
				af->novl++;
		}
	}

	/* Compute total overlay text size on disk */
	{
		long ovl_total = 0;
		int is_xexec = (af->a_magic == A_MAGIC_XEXEC);
		long hdr_extra = is_xexec ? OVLHDRSZ : 0;
		int k;

		if (is_xexec) {
			for (k = 0; k < LD_NOVL; k++)
				ovl_total += af->ov_siz[k];
		}

		/* File layout offsets (bytes) */
		off_text = AOUTHDRSZ + hdr_extra + af->a_zp * 2;
		off_data = off_text + af->a_text * 2 + ovl_total * 2;
		off_trel = off_data + af->a_data * 2 + af->a_zp * 2;
		off_drel = off_trel + af->a_text * 2;
		off_syms = off_drel + af->a_data * 2;
		off_str  = off_syms + af->a_syms * 2;
	}

	af->nsyms = af->a_syms / 4;

	/* Allocate and read text */
	if (af->a_text > 0) {
		af->text = malloc(af->a_text * sizeof(uint16_t));
		af->trel = calloc(af->a_text, sizeof(uint16_t));
		if (!af->text || !af->trel)
			return -1;

		fseek(f, off_text, SEEK_SET);
		for (i = 0; i < af->a_text; i++) {
			if (!read_word(f, &af->text[i])) {
				fprintf(stderr, "%s: truncated text at word %d\n",
					filename, i);
				return -1;
			}
		}
	}

	/* Read overlay text sections (xexec: between BASE text and data) */
	if (af->a_magic == A_MAGIC_XEXEC) {
		int k;
		/* overlay text follows BASE text immediately */
		long ovl_off = off_text + af->a_text * 2;
		for (k = 0; k < LD_NOVL; k++) {
			if (af->ov_siz[k] == 0) {
				af->ovl_text[k] = NULL;
				continue;
			}
			af->ovl_text[k] = malloc(af->ov_siz[k] * sizeof(uint16_t));
			if (!af->ovl_text[k])
				return -1;
			fseek(f, ovl_off, SEEK_SET);
			for (i = 0; i < af->ov_siz[k]; i++) {
				if (!read_word(f, &af->ovl_text[k][i])) {
					fprintf(stderr,
						"%s: truncated overlay %d text\n",
						filename, k + 1);
					return -1;
				}
			}
			ovl_off += af->ov_siz[k] * 2;
		}
	}

	/* Allocate and read data */
	if (af->a_data > 0) {
		af->data = malloc(af->a_data * sizeof(uint16_t));
		af->drel = calloc(af->a_data, sizeof(uint16_t));
		if (!af->data || !af->drel)
			return -1;

		fseek(f, off_data, SEEK_SET);
		for (i = 0; i < af->a_data; i++) {
			if (!read_word(f, &af->data[i])) {
				fprintf(stderr, "%s: truncated data at word %d\n",
					filename, i);
				return -1;
			}
		}
	}

	/* Read relocation arrays (if present) */
	if (!af->a_flag) {
		if (af->a_text > 0) {
			fseek(f, off_trel, SEEK_SET);
			for (i = 0; i < af->a_text; i++) {
				if (!read_word(f, &af->trel[i]))
					break;
			}
		}
		if (af->a_data > 0) {
			fseek(f, off_drel, SEEK_SET);
			for (i = 0; i < af->a_data; i++) {
				if (!read_word(f, &af->drel[i]))
					break;
			}
		}
	}

	/* Read symbol table */
	if (af->nsyms > 0) {
		af->sym_strx  = malloc(af->nsyms * sizeof(uint32_t));
		af->sym_type  = malloc(af->nsyms * sizeof(uint16_t));
		af->sym_value = malloc(af->nsyms * sizeof(uint16_t));
		if (!af->sym_strx || !af->sym_type || !af->sym_value)
			return -1;

		fseek(f, off_syms, SEEK_SET);
		for (i = 0; i < af->nsyms; i++) {
			if (!read_long(f, &af->sym_strx[i]) ||
			    !read_word(f, &af->sym_type[i]) ||
			    !read_word(f, &af->sym_value[i])) {
				fprintf(stderr, "%s: truncated symbol table at %d\n",
					filename, i);
				return -1;
			}
		}

		/* Read string table */
		fseek(f, off_str, SEEK_SET);
		if (read_long(f, &af->strtab_size) && af->strtab_size >= 4) {
			af->strtab = malloc(af->strtab_size);
			if (af->strtab) {
				af->strtab[0] = af->strtab_size & 0xFF;
				af->strtab[1] = (af->strtab_size >> 8) & 0xFF;
				af->strtab[2] = (af->strtab_size >> 16) & 0xFF;
				af->strtab[3] = (af->strtab_size >> 24) & 0xFF;
				if (af->strtab_size > 4) {
					if (fread(af->strtab + 4, 1,
						  af->strtab_size - 4, f)
					    != af->strtab_size - 4) {
						fprintf(stderr, "%s: truncated string table\n",
							filename);
					}
				}
			}
		}
	}

	return 0;
}

static void
aout16_free(struct aout16_file *af)
{
	int k;
	free(af->text);
	free(af->data);
	free(af->trel);
	free(af->drel);
	free(af->sym_strx);
	free(af->sym_type);
	free(af->sym_value);
	free(af->strtab);
	for (k = 0; k < LD_NOVL; k++)
		free(af->ovl_text[k]);
}

/*
 * Detect whether this is an object file or executable.
 */
static const char *
file_type_str(struct aout16_file *af)
{
	int has_reloc = 0;
	int has_undef = 0;
	int i;

	if (af->a_magic == A_MAGIC_XEXEC && af->a_flag)
		return "executable, xexec overlay (reloc stripped)";
	if (af->a_magic == A_MAGIC_XEXEC)
		return "executable, xexec overlay";
	if (af->a_flag && af->a_magic == A_MAGIC3)
		return "executable, split I/D (reloc stripped)";
	if (af->a_flag)
		return "executable (reloc stripped)";

	/* Check for relocation entries */
	if (af->trel) {
		for (i = 0; i < af->a_text; i++) {
			if (af->trel[i] != 0) {
				has_reloc = 1;
				break;
			}
		}
	}
	if (!has_reloc && af->drel) {
		for (i = 0; i < af->a_data; i++) {
			if (af->drel[i] != 0) {
				has_reloc = 1;
				break;
			}
		}
	}

	/* Check for undefined symbols */
	for (i = 0; i < af->nsyms; i++) {
		if ((af->sym_type[i] & N_TYPE_MASK) == N_UNDF &&
		    (af->sym_type[i] & N_EXT)) {
			has_undef = 1;
			break;
		}
	}

	if (has_undef)
		return "object (has unresolved externals)";
	if (has_reloc)
		return "object (relocatable)";
	if (af->a_magic == A_MAGIC3)
		return "executable, split I/D";
	return "executable";
}

/* ------------------------------------------------------------------ */
/*  Display functions                                                  */
/* ------------------------------------------------------------------ */

static void
dump_header(const char *filename, struct aout16_file *af)
{
	long off_text, off_data, off_trel, off_drel, off_syms, off_str;

	printf("=== HEADER ===\n");
	printf("  magic   = 0%06o (0x%04X)%s\n", af->a_magic, af->a_magic,
	       (af->a_magic == A_MAGIC || af->a_magic == A_MAGIC3 ||
	        af->a_magic == A_MAGIC_XEXEC)
	       ? "" : "  *** BAD MAGIC ***");
	printf("  type    = %s\n", file_type_str(af));
	printf("  a_text  = %5u words  (%u bytes)\n",
	       af->a_text, af->a_text * 2);
	printf("  a_data  = %5u words  (%u bytes)\n",
	       af->a_data, af->a_data * 2);
	printf("  a_bss   = %5u words  (%u bytes)\n",
	       af->a_bss, af->a_bss * 2);
	printf("  a_syms  = %5u words  (%u bytes, %d symbols)\n",
	       af->a_syms, af->a_syms * 2, af->nsyms);
	printf("  a_entry = 0%06o (0x%04X)\n", af->a_entry, af->a_entry);
	printf("  a_zp    = %5u words\n", af->a_zp);
	printf("  a_flag  = %5u%s\n", af->a_flag,
	       af->a_flag ? "  (reloc stripped)" : "  (reloc present)");

	/* Overlay header (xexec) */
	if (af->a_magic == A_MAGIC_XEXEC) {
		int k;
		long ovl_total = 0;
		printf("\n=== OVERLAY HEADER ===\n");
		printf("  max_ovl  = %5u words  (%u bytes)\n",
		       af->ov_max, af->ov_max * 2);
		printf("  groups   = %5d non-empty\n", af->novl);
		for (k = 0; k < LD_NOVL; k++) {
			if (af->ov_siz[k] > 0) {
				printf("  ov[%2d]   = %5u words  (%5u bytes)"
				       "  VA 0%06o - 0%06o\n",
				       k + 1, af->ov_siz[k],
				       af->ov_siz[k] * 2,
				       (unsigned)OVBASE,
				       (unsigned)(OVBASE + af->ov_siz[k] - 1));
				ovl_total += af->ov_siz[k];
			}
		}
		printf("  total    = %5ld words  (%5ld bytes)\n",
		       ovl_total, ovl_total * 2);
	}

	/* Memory layout */
	printf("\n=== MEMORY LAYOUT ===\n");
	if (af->a_magic == A_MAGIC_XEXEC) {
		/* xexec: split I/D with overlay window */
		printf("  TEXT:  0%06o - 0%06o  (%5u words) [I-space, BASE]\n",
		       0, af->a_text > 0 ? af->a_text - 1 : 0, af->a_text);
		{
			int k;
			for (k = 0; k < LD_NOVL; k++) {
				if (af->ov_siz[k] > 0)
					printf("  OV%d:%*s 0%06o - 0%06o  "
					       "(%5u words) [I-space, overlay]\n",
					       k + 1,
					       (k + 1 < 10) ? 2 : 1, "",
					       (unsigned)OVBASE,
					       (unsigned)(OVBASE + af->ov_siz[k] - 1),
					       af->ov_siz[k]);
			}
		}
		printf("  DATA:  0%06o - 0%06o  (%5u words) [D-space]\n",
		       0,
		       af->a_data > 0 ? af->a_data - 1 : 0,
		       af->a_data);
		if (af->a_bss > 0) {
			printf("  BSS:   0%06o - 0%06o  (%5u words) [D-space]\n",
			       af->a_data,
			       af->a_data + af->a_bss - 1,
			       af->a_bss);
		}
	} else if (af->a_magic == A_MAGIC3) {
		/* Split I/D: text in I-space, data/bss in D-space at 0 */
		printf("  TEXT:  0%06o - 0%06o  (%u words) [I-space]\n",
		       0, af->a_text > 0 ? af->a_text - 1 : 0, af->a_text);
		printf("  DATA:  0%06o - 0%06o  (%u words) [D-space]\n",
		       0,
		       af->a_data > 0 ? af->a_data - 1 : 0,
		       af->a_data);
		if (af->a_bss > 0) {
			printf("  BSS:   0%06o - 0%06o  (%u words) [D-space]\n",
			       af->a_data,
			       af->a_data + af->a_bss - 1,
			       af->a_bss);
		}
	} else {
		printf("  TEXT:  0%06o - 0%06o  (%u words)\n",
		       0, af->a_text > 0 ? af->a_text - 1 : 0, af->a_text);
		printf("  DATA:  0%06o - 0%06o  (%u words)\n",
		       af->a_text,
		       af->a_data > 0 ? af->a_text + af->a_data - 1 : af->a_text,
		       af->a_data);
		if (af->a_bss > 0) {
			printf("  BSS:   0%06o - 0%06o  (%u words)\n",
			       af->a_text + af->a_data,
			       af->a_text + af->a_data + af->a_bss - 1,
			       af->a_bss);
		}
	}

	/* File layout */
	{
		long ovl_total = 0;
		long hdr_extra = 0;
		int k;

		if (af->a_magic == A_MAGIC_XEXEC) {
			hdr_extra = OVLHDRSZ;
			for (k = 0; k < LD_NOVL; k++)
				ovl_total += af->ov_siz[k];
		}

		off_text = AOUTHDRSZ + hdr_extra + af->a_zp * 2;
		off_data = off_text + af->a_text * 2 + ovl_total * 2;
		off_trel = off_data + af->a_data * 2 + af->a_zp * 2;
		off_drel = off_trel + af->a_text * 2;
		off_syms = off_drel + af->a_data * 2;
		off_str  = off_syms + af->a_syms * 2;

		printf("\n=== FILE LAYOUT ===\n");
		printf("  header:          0x%04x  (%d bytes)\n",
		       0, AOUTHDRSZ);
		if (af->a_magic == A_MAGIC_XEXEC)
			printf("  overlay header:  0x%04x  (%d bytes)\n",
			       AOUTHDRSZ, OVLHDRSZ);
		printf("  text segment:    0x%04lx  (%u words, %u bytes)\n",
		       off_text, af->a_text, af->a_text * 2);
		if (af->a_magic == A_MAGIC_XEXEC) {
			long ovl_off = off_text + af->a_text * 2;
			for (k = 0; k < LD_NOVL; k++) {
				if (af->ov_siz[k] > 0) {
					printf("  overlay %2d text: 0x%04lx"
					       "  (%u words, %u bytes)\n",
					       k + 1, ovl_off,
					       af->ov_siz[k],
					       af->ov_siz[k] * 2);
					ovl_off += af->ov_siz[k] * 2;
				}
			}
		}
		printf("  data segment:    0x%04lx  (%u words, %u bytes)\n",
		       off_data, af->a_data, af->a_data * 2);
		if (!af->a_flag) {
			printf("  text relocation: 0x%04lx  (%u words)\n",
			       off_trel, af->a_text);
			printf("  data relocation: 0x%04lx  (%u words)\n",
			       off_drel, af->a_data);
		}
		printf("  symbol table:    0x%04lx  (%d symbols)\n",
		       off_syms, af->nsyms);
		printf("  string table:    0x%04lx  (%u bytes)\n",
		       off_str, af->strtab_size);
	}
	printf("\n");
}

static void
dump_symbols(struct aout16_file *af)
{
	int i;

	printf("=== SYMBOL TABLE (%d symbols) ===\n", af->nsyms);
	if (af->nsyms == 0) {
		printf("  (none)\n\n");
		return;
	}

	printf("  %-4s  %-8s  %-8s  %-10s  %s\n",
	       "Idx", "Value", "Type", "TypeName", "Name");
	printf("  %-4s  %-8s  %-8s  %-10s  %s\n",
	       "---", "-----", "----", "--------", "----");

	for (i = 0; i < af->nsyms; i++) {
		printf("  %-4d  0%06o   0x%04X   %-10s  %s\n",
		       i,
		       af->sym_value[i],
		       af->sym_type[i],
		       symtype_name(af->sym_type[i]),
		       sym_name(af, i));
	}
	printf("\n");
}

static void
dump_unresolved(struct aout16_file *af)
{
	int i, count = 0;

	printf("=== UNRESOLVED SYMBOLS ===\n");

	for (i = 0; i < af->nsyms; i++) {
		uint16_t type = af->sym_type[i];
		if ((type & N_TYPE_MASK) == N_UNDF && (type & N_EXT)) {
			if (count == 0) {
				printf("  %-4s  %-8s  %s\n",
				       "Idx", "Value", "Name");
				printf("  %-4s  %-8s  %s\n",
				       "---", "-----", "----");
			}
			printf("  %-4d  0%06o   %s%s\n",
			       i,
			       af->sym_value[i],
			       sym_name(af, i),
			       af->sym_value[i] ? "  (common)" : "");
			count++;
		}
	}

	if (count == 0)
		printf("  (none)\n");
	else
		printf("  Total: %d unresolved\n", count);
	printf("\n");
}

static void
dump_reloc_section(const char *label, uint16_t *rels, int nwords,
		   struct aout16_file *af)
{
	int i, count = 0;

	printf("  %s relocations (%d words):\n", label, nwords);

	if (rels == NULL || nwords == 0) {
		printf("    (none)\n");
		return;
	}

	for (i = 0; i < nwords; i++) {
		uint16_t r = rels[i];
		uint16_t rtype;
		int symnum;

		if (r == 0)
			continue;

		rtype = r & RELMSK;
		symnum = r >> 4;
		count++;

		printf("    [%04o] rel=0%06o  type=%-6s",
		       i, r, reltype_name(rtype));

		if (r & REL_8)
			printf(" 8bit");

		if (rtype == REL_UNDEXT) {
			printf("  sym=%d", symnum);
			if (symnum < af->nsyms)
				printf(" (%s)", sym_name(af, symnum));
			else
				printf(" (OUT OF RANGE)");
		}

		printf("\n");
	}

	if (count == 0)
		printf("    (no relocatable words)\n");
	else
		printf("    Total: %d relocated words\n", count);
}

static void
dump_reloc(struct aout16_file *af)
{
	printf("=== RELOCATION INFORMATION ===\n");

	if (af->a_flag) {
		printf("  (relocation stripped)\n\n");
		return;
	}

	dump_reloc_section("Text", af->trel, af->a_text, af);
	dump_reloc_section("Data", af->drel, af->a_data, af);
	printf("\n");
}

static void
dump_strings(struct aout16_file *af)
{
	uint32_t pos;

	printf("=== STRING TABLE (%u bytes) ===\n", af->strtab_size);

	if (af->strtab == NULL || af->strtab_size <= 4) {
		printf("  (empty)\n\n");
		return;
	}

	pos = 4;
	while (pos < af->strtab_size) {
		size_t slen = strlen(af->strtab + pos);
		printf("  [%4u] \"%s\"\n", pos, af->strtab + pos);
		pos += slen + 1;
	}
	printf("\n");
}

/*
 * Find a symbol name at a given address/section.
 */
static const char *
find_sym_at(struct aout16_file *af, uint16_t value, uint8_t section)
{
	int i;

	for (i = 0; i < af->nsyms; i++) {
		if (af->sym_value[i] == value &&
		    (af->sym_type[i] & N_TYPE_MASK) == section)
			return sym_name(af, i);
	}
	return NULL;
}

static void
dump_hex_section(const char *label, uint16_t *words, int nwords,
		 uint16_t base_addr, struct aout16_file *af, uint8_t section)
{
	int i;

	printf("  %s section: %d words\n", label, nwords);

	if (words == NULL || nwords == 0) {
		printf("    (empty)\n");
		return;
	}

	for (i = 0; i < nwords; i++) {
		uint16_t w = words[i];
		const char *sname;
		char ascii[3];
		int hi, lo;

		/* Show label if a symbol matches this address */
		sname = find_sym_at(af, base_addr + i, section);
		if (sname)
			printf("  %s:\n", sname);

		/* Word address, octal value, hex value */
		hi = (w >> 8) & 0xFF;
		lo = w & 0xFF;
		ascii[0] = (hi >= 32 && hi < 127) ? hi : '.';
		ascii[1] = (lo >= 32 && lo < 127) ? lo : '.';
		ascii[2] = '\0';

		printf("    %06o  %06o  %04X  |%s|\n",
		       base_addr + i, w, w, ascii);
	}
}

static void
dump_hex(struct aout16_file *af)
{
	printf("=== SECTION DUMP ===\n");
	dump_hex_section("TEXT", af->text, af->a_text, 0, af, N_TEXT);
	if (af->a_magic == A_MAGIC_XEXEC) {
		int k;
		for (k = 0; k < LD_NOVL; k++) {
			if (af->ov_siz[k] > 0 && af->ovl_text[k]) {
				char label[32];
				snprintf(label, sizeof(label),
					 "OVERLAY %d", k + 1);
				dump_hex_section(label, af->ovl_text[k],
				                 af->ov_siz[k], OVBASE,
				                 af, N_TEXT);
			}
		}
	}
	dump_hex_section("DATA", af->data, af->a_data,
	                 (af->a_magic == A_MAGIC3 ||
	                  af->a_magic == A_MAGIC_XEXEC) ? 0 : af->a_text,
	                 af, N_DATA);
	if (af->a_bss > 0)
		printf("  BSS: %u words (uninitialized, zero-filled)\n",
		       af->a_bss);
	printf("\n");
}

/* ------------------------------------------------------------------ */
/*  Main                                                               */
/* ------------------------------------------------------------------ */

static void
usage(const char *prog)
{
	fprintf(stderr, "nd100-dump - ND-100 a.out16 file inspector\n\n");
	fprintf(stderr, "Usage: %s [-hsrtxua] file.o [file2.o ...]\n\n", prog);
	fprintf(stderr, "Options:\n");
	fprintf(stderr, "  -h  Show header and file layout (default)\n");
	fprintf(stderr, "  -s  Show symbol table\n");
	fprintf(stderr, "  -u  Show unresolved symbols only\n");
	fprintf(stderr, "  -r  Show relocation information\n");
	fprintf(stderr, "  -t  Show string table\n");
	fprintf(stderr, "  -x  Show section dump (octal word dump)\n");
	fprintf(stderr, "  -a  Show all (equivalent to -hsrtx)\n");
	exit(1);
}

static int
dump_file(const char *filename)
{
	FILE *f;
	struct aout16_file af;
	int rc;

	f = fopen(filename, "rb");
	if (!f) {
		fprintf(stderr, "nd100-dump: cannot open %s\n", filename);
		return 1;
	}

	printf("======================================================\n");
	printf("File: %s\n", filename);
	printf("======================================================\n\n");

	rc = aout16_read(f, filename, &af);
	fclose(f);

	if (rc < 0) {
		aout16_free(&af);
		return 1;
	}

	if (show_header)
		dump_header(filename, &af);
	if (show_symbols)
		dump_symbols(&af);
	if (show_unresolved)
		dump_unresolved(&af);
	if (show_reloc)
		dump_reloc(&af);
	if (show_strings)
		dump_strings(&af);
	if (show_hex)
		dump_hex(&af);

	aout16_free(&af);
	return 0;
}

int
main(int argc, char **argv)
{
	int opt, i, rc = 0;

	while ((opt = getopt(argc, argv, "hsrtxua")) != -1) {
		switch (opt) {
		case 'h': show_header = 1; break;
		case 's': show_symbols = 1; break;
		case 'r': show_reloc = 1; break;
		case 't': show_strings = 1; break;
		case 'x': show_hex = 1; break;
		case 'u': show_unresolved = 1; break;
		case 'a':
			show_header = 1;
			show_symbols = 1;
			show_reloc = 1;
			show_strings = 1;
			show_hex = 1;
			break;
		default:
			usage(argv[0]);
		}
	}

	if (optind >= argc) {
		fprintf(stderr, "nd100-dump: no input file\n");
		usage(argv[0]);
	}

	/* Default: show header */
	if (!show_header && !show_symbols && !show_reloc &&
	    !show_strings && !show_hex && !show_unresolved)
		show_header = 1;

	for (i = optind; i < argc; i++) {
		if (i > optind)
			printf("\n");
		rc |= dump_file(argv[i]);
	}

	return rc;
}
