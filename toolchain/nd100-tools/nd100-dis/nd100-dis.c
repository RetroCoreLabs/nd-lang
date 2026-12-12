/*
 * nd100-dis - ND-100 Disassembler
 *
 * Disassembles ND-100 a.out16 executables, object files,
 * BPUN bootstrap files, or raw binary files back to assembly mnemonics.
 *
 * Usage: nd100-dis [options] file
 *   -a         Show address + raw word prefix
 *   -o         Octal number format (default)
 *   -x         Hexadecimal number format
 *   -d         Decimal number format
 *   -s <off>   Start at word offset
 *   -n <cnt>   Disassemble N instructions only
 *   -b <addr>  Override base address
 *   -O <file>  Output to file (default: stdout)
 *   -r         Show relocation comments
 *   -S         Show symbol labels
 *   -110       ND-110 instruction set mode
 *
 * Supported file formats:
 *   - a.out16:  ND-100 object files and executables (magic 0407/0411/0431 xexec)
 *   - BPUN:     Bootstrap punch files (ASCII preamble + binary data)
 *   - Raw:      Plain binary files (16-bit words, little-endian)
 *
 * Build:  make
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>

#include "decode.h"
#include "iodevs.h"
#include "moncalls.h"

/* a.out magic numbers */
#define A_MAGIC     0407    /* combined text+data (OMAGIC) */
#define A_MAGIC3    0411    /* separate text and data (split I/D) */
#define A_MAGIC_XEXEC 0431  /* auto-overlay (xexec) */

/* Header size in bytes */
#define AOUTHDRSZ   16
#define OVLHDRSZ    32      /* 16-word overlay header (xexec only) */
#define LD_NOVL     15      /* max overlay groups */
#define OVBASE      0130000 /* overlay window VA */

/* Relocation type constants */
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

/* Number format */
#define FMT_OCTAL   0
#define FMT_HEX     1
#define FMT_DECIMAL 2

/* Parsed a.out16 file */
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
	uint16_t ov_max;
	uint16_t ov_siz[LD_NOVL];
	int novl;
	uint16_t *ovl_text[LD_NOVL];
};


/* Command line options */
static int opt_addr;        /* -a: show address prefix */
static int opt_fmt = FMT_OCTAL; /* -o/-x/-d */
static int opt_start;       /* -s: start offset */
static int opt_count;       /* -n: instruction count (0=all) */
static int opt_base = -1;   /* -b: base address override (-1=auto) */
static char *opt_output;    /* -O: output file */
static int opt_reloc = -1;  /* -r: show relocs (-1=auto) */
static int opt_syms = -1;   /* -S: show symbols (-1=auto) */
static int opt_cpu = CPU_ND100; /* -110 */

/* ------------------------------------------------------------------ */
/*  I/O helpers                                                        */
/* ------------------------------------------------------------------ */

static int
read_word(FILE *f, uint16_t *out)
{
	unsigned char buf[2];

	if (fread(buf, 1, 2, f) != 2)
		return 0;
	*out = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
	return 1;
}

static int
read_long(FILE *f, uint32_t *out)
{
	uint16_t lo, hi;

	if (!read_word(f, &lo) || !read_word(f, &hi))
		return 0;
	*out = (uint32_t)lo | ((uint32_t)hi << 16);
	return 1;
}

/* ------------------------------------------------------------------ */
/*  a.out16 loading                                                    */
/* ------------------------------------------------------------------ */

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

static int
aout16_read(FILE *f, const char *filename, struct aout16_file *af)
{
	long off_text, off_data, off_trel, off_drel, off_syms, off_str;
	int i;

	memset(af, 0, sizeof(*af));

	if (!read_word(f, &af->a_magic) || !read_word(f, &af->a_text) ||
	    !read_word(f, &af->a_data) || !read_word(f, &af->a_bss) ||
	    !read_word(f, &af->a_syms) || !read_word(f, &af->a_entry) ||
	    !read_word(f, &af->a_zp)   || !read_word(f, &af->a_flag)) {
		fprintf(stderr, "nd100-dis: %s: truncated header\n", filename);
		return -1;
	}

	if (af->a_magic != A_MAGIC && af->a_magic != A_MAGIC3 &&
	    af->a_magic != A_MAGIC_XEXEC) {
		fprintf(stderr, "nd100-dis: %s: bad magic 0%o "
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

	{
		long ovl_total = 0;
		long hdr_extra = (af->a_magic == A_MAGIC_XEXEC) ? OVLHDRSZ : 0;
		int k;

		if (af->a_magic == A_MAGIC_XEXEC) {
			for (k = 0; k < LD_NOVL; k++)
				ovl_total += af->ov_siz[k];
		}

		off_text = AOUTHDRSZ + hdr_extra + af->a_zp * 2;
		off_data = off_text + af->a_text * 2 + ovl_total * 2;
		off_trel = off_data + af->a_data * 2 + af->a_zp * 2;
		off_drel = off_trel + af->a_text * 2;
		off_syms = off_drel + af->a_data * 2;
		off_str  = off_syms + af->a_syms * 2;
	}

	af->nsyms = af->a_syms / 4;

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

	/* Read overlay text sections (xexec) */
	if (af->a_magic == A_MAGIC_XEXEC) {
		int k;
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

/* ------------------------------------------------------------------ */
/*  Symbol and relocation lookup                                       */
/* ------------------------------------------------------------------ */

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

static const char *
find_sym_at_addr(struct aout16_file *af, uint16_t addr)
{
	const char *name;

	name = find_sym_at(af, addr, N_TEXT);
	if (name)
		return name;
	name = find_sym_at(af, addr, N_DATA);
	if (name)
		return name;
	name = find_sym_at(af, addr, N_BSS);
	if (name)
		return name;
	name = find_sym_at(af, addr, N_ABS);
	return name;
}


/* ------------------------------------------------------------------ */
/*  Number formatting                                                  */
/* ------------------------------------------------------------------ */

static void
fmt_addr(char *buf, int bufsz, uint16_t addr)
{
	switch (opt_fmt) {
	case FMT_HEX:
		snprintf(buf, bufsz, "%04X", addr);
		break;
	case FMT_DECIMAL:
		snprintf(buf, bufsz, "%5u", addr);
		break;
	default:
		snprintf(buf, bufsz, "%06o", addr);
		break;
	}
}

static void
fmt_word(char *buf, int bufsz, uint16_t word)
{
	switch (opt_fmt) {
	case FMT_HEX:
		snprintf(buf, bufsz, "%04X", word);
		break;
	case FMT_DECIMAL:
		snprintf(buf, bufsz, "%5u", word);
		break;
	default:
		snprintf(buf, bufsz, "%06o", word);
		break;
	}
}

/* ------------------------------------------------------------------ */
/*  Format detection                                                   */
/* ------------------------------------------------------------------ */

static int
detect_aout16(FILE *f)
{
	uint16_t magic;
	int rc;

	fseek(f, 0, SEEK_SET);
	rc = read_word(f, &magic);
	fseek(f, 0, SEEK_SET);
	return (rc && (magic == A_MAGIC || magic == A_MAGIC3 ||
		       magic == A_MAGIC_XEXEC));
}

/* ------------------------------------------------------------------ */
/*  Raw binary loading                                                 */
/* ------------------------------------------------------------------ */

static uint16_t *
load_raw(FILE *f, int *nwords)
{
	long sz;
	uint16_t *buf;
	int i;

	fseek(f, 0, SEEK_END);
	sz = ftell(f);
	fseek(f, 0, SEEK_SET);

	if (sz < 2) {
		*nwords = 0;
		return NULL;
	}

	*nwords = sz / 2;
	buf = malloc(*nwords * sizeof(uint16_t));
	if (!buf)
		return NULL;

	for (i = 0; i < *nwords; i++) {
		if (!read_word(f, &buf[i])) {
			*nwords = i;
			break;
		}
	}
	return buf;
}

/* ------------------------------------------------------------------ */
/*  BPUN format loading                                                */
/* ------------------------------------------------------------------ */

/*
 * BPUN (Bootstrap Punch) file format:
 *   - ASCII preamble with octal addresses (/ = location counter, ! = end)
 *   - Binary sections: address(2), count(2), data(count*2), checksum(2), action(2)
 *   - All binary values are big-endian 16-bit words
 *   - FloMon variant: 4 bytes per word (00 HI 00 LO)
 */

#define BPUN_MAX_WORDS  65536

struct bpun_file {
	uint16_t start;         /* start address from preamble */
	uint16_t boot;          /* boot address */
	uint16_t address;       /* load address of data */
	uint16_t count;         /* word count */
	uint16_t checksum;      /* stored checksum */
	uint16_t calc_checksum; /* calculated checksum */
	uint16_t action;        /* action field */
	int is_flomon;          /* FloMon format flag */
	uint16_t *data;         /* loaded words */
	int nwords;             /* number of loaded words */
};

enum bpun_state {
	BPUN_PREAMBLE,
	BPUN_ADDRESS,
	BPUN_COUNT,
	BPUN_DATA,
	BPUN_CHECKSUM,
	BPUN_ACTION,
	BPUN_FLOMON_COUNT,
	BPUN_FLOMON_LOAD
};

/*
 * Detect BPUN format.
 * BPUN files start with ASCII preamble containing octal digits,
 * '/' delimiters, and end with '!'. We look for this pattern.
 */
static int
detect_bpun(FILE *f)
{
	unsigned char buf[64];
	size_t n, i;
	int has_slash = 0;
	int has_digits = 0;

	fseek(f, 0, SEEK_SET);
	n = fread(buf, 1, sizeof(buf), f);
	fseek(f, 0, SEEK_SET);

	if (n < 4)
		return 0;

	/*
	 * BPUN preamble is 7-bit ASCII with octal digits, '/' and '!'.
	 * Floppy boot sectors (FloMon) pad each byte with a leading 0x00,
	 * so we must also allow NUL bytes in the preamble.
	 */
	for (i = 0; i < n; i++) {
		char c = buf[i] & 0x7F;

		if (c == 0)
			continue; /* NUL padding (floppy boot sector) */
		else if (c == '!')
			break; /* end of preamble, binary data follows */
		else if (c == '/')
			has_slash = 1;
		else if (c >= '0' && c <= '7')
			has_digits = 1;
		else if (c == 0x0D || c == 0x0A || c == ' ')
			continue;
		else if (c < ' ')
			return 0; /* non-printable = not BPUN preamble */
	}

	return (has_slash && has_digits);
	/* Note: '!' might not be in first 64 bytes for large preambles */
}

static int
bpun_read(FILE *f, const char *filename, struct bpun_file *bp)
{
	enum bpun_state state = BPUN_PREAMBLE;
	char tmpstr[52];
	int tmppos = 0;
	uint16_t loc_counter = 0;
	uint16_t load_addr = 0;
	uint16_t last_value = 0;
	uint16_t data_counter = 0;
	int data_load_addr = 0;
	int b;

	memset(bp, 0, sizeof(*bp));
	bp->data = calloc(BPUN_MAX_WORDS, sizeof(uint16_t));
	if (!bp->data)
		return -1;

	fseek(f, 0, SEEK_SET);

	while ((b = fgetc(f)) != EOF) {
		switch (state) {
		case BPUN_PREAMBLE: {
			char c = (char)(b & 0x7F);

			if (c == '!') {
				if (tmppos > 0) {
					tmpstr[tmppos] = '\0';
					load_addr = (uint16_t)strtol(tmpstr, NULL, 8);
				}
				if (load_addr == bp->start)
					bp->boot = last_value;
				else
					bp->boot = load_addr;
				state = BPUN_ADDRESS;
				tmppos = 0;
				continue;
			} else if (c == '/') {
				if (tmppos > 0) {
					tmpstr[tmppos] = '\0';
					loc_counter = (uint16_t)strtol(tmpstr, NULL, 8);
					last_value = loc_counter;
					bp->start = loc_counter;
					if (load_addr == 0)
						load_addr = loc_counter;
				}
				tmppos = 0;
			} else if (c >= '0' && c <= '9') {
				if (tmppos < 50)
					tmpstr[tmppos++] = c;
			} else if (c == 0x0D) {
				if (tmppos > 0) {
					tmpstr[tmppos] = '\0';
					last_value = (uint16_t)strtol(tmpstr, NULL, 8);
					tmppos = 0;
				}
			}
			break;
		}

		case BPUN_ADDRESS:
			bp->address = (uint16_t)(b << 8);
			b = fgetc(f);
			if (b == EOF) goto fail;
			bp->address |= (uint8_t)b;
			data_load_addr = bp->address;
			state = BPUN_COUNT;
			break;

		case BPUN_COUNT:
			bp->count = (uint16_t)(b << 8);
			b = fgetc(f);
			if (b == EOF) goto fail;
			bp->count |= (uint8_t)b;
			data_counter = bp->count * 2;
			state = BPUN_DATA;
			break;

		case BPUN_DATA: {
			uint16_t dw = 0;

			if (data_counter > 0) {
				data_counter--;
				dw = (b << 8) & 0xFF00;
			}
			if (data_counter > 0) {
				b = fgetc(f);
				if (b == EOF) goto fail;
				data_counter--;
				dw |= (b & 0xFF);
			}

			if (data_load_addr < BPUN_MAX_WORDS) {
				bp->data[data_load_addr] = dw;
				if (data_load_addr + 1 > (uint16_t)bp->nwords)
					bp->nwords = data_load_addr + 1;
			}
			data_load_addr++;

			bp->calc_checksum = (uint16_t)(bp->calc_checksum + dw);

			if (data_counter == 0)
				state = BPUN_CHECKSUM;
			break;
		}

		case BPUN_CHECKSUM:
			bp->checksum = (uint16_t)(b << 8);
			b = fgetc(f);
			if (b == EOF) goto fail;
			bp->checksum |= (uint8_t)b;

			if (bp->address == 0 && bp->count == 0 && bp->checksum == 0)
				state = BPUN_FLOMON_COUNT;
			else
				state = BPUN_ACTION;
			break;

		case BPUN_ACTION:
			bp->action = (uint16_t)(b << 8);
			b = fgetc(f);
			if (b == EOF) goto fail;
			bp->action |= (uint8_t)b;
			goto done;

		case BPUN_FLOMON_COUNT:
			bp->is_flomon = 1;
			bp->count = (uint16_t)b;
			state = BPUN_FLOMON_LOAD;
			break;

		case BPUN_FLOMON_LOAD: {
			uint16_t flo_words = 0;

			while (flo_words < bp->count) {
				uint16_t dw;

				if (b != 0) goto fail;
				b = fgetc(f);
				if (b == EOF) goto fail;
				dw = (b << 8);
				b = fgetc(f);
				if (b == EOF || b != 0) goto fail;
				b = fgetc(f);
				if (b == EOF) goto fail;
				dw |= b & 0xFF;

				if ((bp->address + flo_words) < BPUN_MAX_WORDS) {
					bp->data[bp->address + flo_words] = dw;
					if ((int)(bp->address + flo_words + 1) > bp->nwords)
						bp->nwords = bp->address + flo_words + 1;
				}
				flo_words++;

				b = fgetc(f);
				if (b == EOF) goto done;
			}
			goto done;
		}
		} /* switch */
	}

fail:
	fprintf(stderr, "nd100-dis: %s: BPUN parse error\n", filename);
	free(bp->data);
	bp->data = NULL;
	return -1;

done:
	/* Adjust nwords to span from address to end of loaded data */
	if (bp->nwords > 0 && bp->address > 0 && bp->nwords > bp->address)
		bp->nwords = bp->nwords;
	return 0;
}

static void
bpun_free(struct bpun_file *bp)
{
	free(bp->data);
}

/* ------------------------------------------------------------------ */
/*  Disassembly output                                                 */
/* ------------------------------------------------------------------ */

static void
disasm_segment(FILE *out, const char *seg_name,
	       uint16_t *words, int nwords,
	       uint16_t *rels, int nrels,
	       uint16_t base_addr,
	       struct aout16_file *af,
	       int is_data, int show_relocs, int show_syms)
{
	int i, start, count, limit;
	char addr_buf[16], word_buf[16];
	char disasm_buf[64];
	const char *label;
	int printed;

	start = opt_start;
	if (start >= nwords)
		return;

	count = opt_count > 0 ? opt_count : nwords;
	limit = start + count;
	if (limit > nwords)
		limit = nwords;

	for (i = start; i < limit; i++) {
		uint16_t w = words[i];
		uint16_t addr = base_addr + i;

		/* Print symbol label */
		if (show_syms && af) {
			label = find_sym_at_addr(af, addr);
			if (label)
				fprintf(out, "%s:\n", label);
		}

		if (is_data) {
			/* Data segment: show as .word */
			int hi = (w >> 8) & 0xFF;
			int lo = w & 0xFF;
			char ascii[8];
			int pos = 0;

			if (hi >= 32 && hi < 127)
				ascii[pos++] = hi;
			if (lo >= 32 && lo < 127)
				ascii[pos++] = lo;
			ascii[pos] = '\0';

			fmt_word(word_buf, sizeof(word_buf), w);

			if (opt_addr) {
				fmt_addr(addr_buf, sizeof(addr_buf), addr);
				fprintf(out, "%s  %s  ", addr_buf, word_buf);
			}
			fprintf(out, "\t.word %s", word_buf);
			if (pos > 0)
				fprintf(out, "\t\t; \"%s\"", ascii);
			/* Relocation comment for data */
			if (show_relocs && rels && i < nrels && rels[i]) {
				uint16_t r = rels[i];
				uint16_t rtype = r & RELMSK;
				if (rtype == REL_UNDEXT && af) {
					int symnum = r >> 4;
					fprintf(out, "\t; reloc: %s (%s)",
						reltype_name(rtype),
						sym_name(af, symnum));
				} else {
					fprintf(out, "\t; reloc: %s",
						reltype_name(rtype));
				}
			}
			fprintf(out, "\n");
		} else {
			/* Text segment: disassemble */
			nd100_disasm(w, disasm_buf, sizeof(disasm_buf), opt_cpu);

			if (opt_addr) {
				fmt_addr(addr_buf, sizeof(addr_buf), addr);
				fmt_word(word_buf, sizeof(word_buf), w);
				fprintf(out, "%s  %s  ", addr_buf, word_buf);
			}

			fprintf(out, "\t%s", disasm_buf);

			/* Branch target annotation */
			printed = 0;
			if (nd100_is_branch(w)) {
				int off = nd100_branch_offset(w);
				uint16_t target = addr + off;

				if (show_syms && af) {
					const char *tgt_name;
					tgt_name = find_sym_at_addr(af, target);
					if (tgt_name) {
						char tbuf[16];
						fmt_addr(tbuf, sizeof(tbuf), target);
						fprintf(out, "\t\t; -> %s (%s)",
							tgt_name, tbuf);
						printed = 1;
					}
				}
				if (!printed) {
					char tbuf[16];
					fmt_addr(tbuf, sizeof(tbuf), target);
					fprintf(out, "\t\t; -> %s", tbuf);
					printed = 1;
				}
			}

			/* MON call annotation */
			if ((w & 0xFF00) == 0xD600) {
				/* MON instruction: 0153000 range */
				int mon_num = w & 0xFF;
				const struct mon_call *mc = mon_lookup(mon_num);

				if (mc && !printed) {
					fprintf(out, "\t\t; %s / %s (%oB)",
						mc->name, mc->short_name,
						mon_num);
					printed = 1;
				}
			}

			/* IOX device annotation */
			if ((w & 0xF800) == 0xE800) {
				/* IOX instruction: device addr in bits 0-10 */
				int iox_addr = w & 0x07FF;
				const struct iox_device *dev;

				dev = iox_lookup(iox_addr);
				if (dev) {
					fprintf(out, "\t; %s %s (%s)",
						dev->device, dev->regname,
						dev->direction);
					if (dev->bits[0] != '\0')
						fprintf(out, " [%s]", dev->bits);
					printed = 1;
				}
			}

			/* Relocation comment */
			if (show_relocs && rels && i < nrels && rels[i]) {
				uint16_t r = rels[i];
				uint16_t rtype = r & RELMSK;
				if (rtype == REL_UNDEXT && af) {
					int symnum = r >> 4;
					fprintf(out, "\t; reloc: %s (%s)",
						reltype_name(rtype),
						sym_name(af, symnum));
				} else {
					fprintf(out, "\t; reloc: %s",
						reltype_name(rtype));
				}
			}

			fprintf(out, "\n");
		}
	}
}

/* ------------------------------------------------------------------ */
/*  File type description                                              */
/* ------------------------------------------------------------------ */

static const char *
file_type_str(struct aout16_file *af)
{
	int has_undef = 0;
	int i;

	if (af->a_magic == A_MAGIC_XEXEC)
		return "a.out16 xexec overlay executable";
	if (af->a_flag)
		return "a.out16 executable (reloc stripped)";

	for (i = 0; i < af->nsyms; i++) {
		if ((af->sym_type[i] & N_TYPE_MASK) == N_UNDF &&
		    (af->sym_type[i] & N_EXT)) {
			has_undef = 1;
			break;
		}
	}

	if (has_undef)
		return "a.out16 object (relocatable)";
	return "a.out16 executable";
}

/* ------------------------------------------------------------------ */
/*  Main                                                               */
/* ------------------------------------------------------------------ */

static void
usage(const char *prog)
{
	fprintf(stderr, "nd100-dis - ND-100/ND-110 Disassembler\n\n");
	fprintf(stderr, "Usage: %s [options] file\n\n", prog);
	fprintf(stderr, "Options:\n");
	fprintf(stderr, "  -a         Show address and raw word prefix\n");
	fprintf(stderr, "  -o         Octal number format (default)\n");
	fprintf(stderr, "  -x         Hexadecimal number format\n");
	fprintf(stderr, "  -d         Decimal number format\n");
	fprintf(stderr, "  -s <off>   Start at word offset\n");
	fprintf(stderr, "  -n <cnt>   Disassemble N instructions only\n");
	fprintf(stderr, "  -b <addr>  Override base address\n");
	fprintf(stderr, "  -O <file>  Output to file (default: stdout)\n");
	fprintf(stderr, "  -r         Show relocation comments\n");
	fprintf(stderr, "  -S         Show symbol labels\n");
	fprintf(stderr, "  -110       ND-110 instruction set mode\n");
	exit(1);
}

int
main(int argc, char **argv)
{
	FILE *inf, *outf;
	const char *filename;
	int i, is_aout;
	char addr_buf[16];

	/* Parse arguments - manual loop for -110 support */
	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-a") == 0) {
			opt_addr = 1;
		} else if (strcmp(argv[i], "-o") == 0) {
			opt_fmt = FMT_OCTAL;
		} else if (strcmp(argv[i], "-x") == 0) {
			opt_fmt = FMT_HEX;
		} else if (strcmp(argv[i], "-d") == 0) {
			opt_fmt = FMT_DECIMAL;
		} else if (strcmp(argv[i], "-r") == 0) {
			opt_reloc = 1;
		} else if (strcmp(argv[i], "-S") == 0) {
			opt_syms = 1;
		} else if (strcmp(argv[i], "-110") == 0) {
			opt_cpu = CPU_ND110;
		} else if (strcmp(argv[i], "-s") == 0) {
			if (++i >= argc) usage(argv[0]);
			opt_start = (int)strtol(argv[i], NULL, 0);
		} else if (strcmp(argv[i], "-n") == 0) {
			if (++i >= argc) usage(argv[0]);
			opt_count = (int)strtol(argv[i], NULL, 0);
		} else if (strcmp(argv[i], "-b") == 0) {
			if (++i >= argc) usage(argv[0]);
			opt_base = (int)strtol(argv[i], NULL, 0);
		} else if (strcmp(argv[i], "-O") == 0) {
			if (++i >= argc) usage(argv[0]);
			opt_output = argv[i];
		} else if (argv[i][0] == '-') {
			fprintf(stderr, "nd100-dis: unknown option: %s\n", argv[i]);
			usage(argv[0]);
		} else {
			break;
		}
	}

	if (i >= argc) {
		fprintf(stderr, "nd100-dis: no input file\n");
		usage(argv[0]);
	}
	filename = argv[i];

	/* Open input */
	inf = fopen(filename, "rb");
	if (!inf) {
		fprintf(stderr, "nd100-dis: cannot open %s\n", filename);
		return 1;
	}

	/* Open output */
	outf = stdout;
	if (opt_output) {
		outf = fopen(opt_output, "w");
		if (!outf) {
			fprintf(stderr, "nd100-dis: cannot open output %s\n",
				opt_output);
			fclose(inf);
			return 1;
		}
	}

	is_aout = detect_aout16(inf);

	if (is_aout) {
		/* a.out16 format */
		struct aout16_file af;
		int show_relocs, show_syms;
		uint16_t text_base, data_base;

		if (aout16_read(inf, filename, &af) < 0) {
			aout16_free(&af);
			fclose(inf);
			if (outf != stdout) fclose(outf);
			return 1;
		}
		fclose(inf);

		/* Auto-detect reloc/symbol display */
		show_relocs = (opt_reloc == -1) ? !af.a_flag : opt_reloc;
		show_syms = (opt_syms == -1) ? (af.nsyms > 0) : opt_syms;

		text_base = (opt_base >= 0) ? (uint16_t)opt_base : 0;
		data_base = (af.a_magic == A_MAGIC3 ||
		             af.a_magic == A_MAGIC_XEXEC) ? 0
		            : text_base + af.a_text;

		/* Header comment */
		fprintf(outf, "; nd100-dis: %s (%s)\n", filename,
			file_type_str(&af));
		fmt_addr(addr_buf, sizeof(addr_buf), af.a_entry);
		fprintf(outf, "; entry: %s\n", addr_buf);
		fprintf(outf, "; text: %u words, data: %u words, bss: %u words\n",
			af.a_text, af.a_data, af.a_bss);
		if (af.a_magic == A_MAGIC_XEXEC) {
			int k;
			fprintf(outf, "; overlays: %d group(s), max_ovl: %u words\n",
				af.novl, af.ov_max);
			for (k = 0; k < LD_NOVL; k++) {
				if (af.ov_siz[k] > 0) {
					char vbuf[16];
					fmt_addr(vbuf, sizeof(vbuf), OVBASE);
					fprintf(outf, ";   ov%d: %u words at %s\n",
						k + 1, af.ov_siz[k], vbuf);
				}
			}
		}
		if (opt_cpu == CPU_ND110)
			fprintf(outf, "; mode: ND-110\n");
		fprintf(outf, "\n");

		/* Disassemble text segment */
		if (af.a_text > 0) {
			disasm_segment(outf, "TEXT",
				af.text, af.a_text,
				af.trel, af.a_text,
				text_base, &af,
				0, show_relocs, show_syms);
		}

		/* Disassemble overlay text sections */
		if (af.a_magic == A_MAGIC_XEXEC) {
			int k;
			for (k = 0; k < LD_NOVL; k++) {
				if (af.ov_siz[k] > 0 && af.ovl_text[k]) {
					fprintf(outf,
						"\n; --- overlay %d text"
						" (VA 0%o) ---\n",
						k + 1, OVBASE);
					disasm_segment(outf, "OVL",
						af.ovl_text[k],
						af.ov_siz[k],
						NULL, 0,
						(uint16_t)OVBASE, &af,
						0, 0, show_syms);
				}
			}
		}

		/* Show data segment */
		if (af.a_data > 0) {
			fprintf(outf, "\n; --- data segment ---\n");
			disasm_segment(outf, "DATA",
				af.data, af.a_data,
				af.drel, af.a_data,
				data_base, &af,
				1, show_relocs, show_syms);
		}

		aout16_free(&af);
	} else if (detect_bpun(inf)) {
		/* BPUN bootstrap format */
		struct bpun_file bp;
		int dis_start, dis_count;

		if (bpun_read(inf, filename, &bp) < 0) {
			fclose(inf);
			if (outf != stdout) fclose(outf);
			return 1;
		}
		fclose(inf);

		fprintf(outf, "; nd100-dis: %s (BPUN%s)\n", filename,
			bp.is_flomon ? " FloMon" : "");
		fmt_addr(addr_buf, sizeof(addr_buf), bp.start);
		fprintf(outf, "; start: %s\n", addr_buf);
		fmt_addr(addr_buf, sizeof(addr_buf), bp.boot);
		fprintf(outf, "; boot: %s\n", addr_buf);
		fmt_addr(addr_buf, sizeof(addr_buf), bp.address);
		fprintf(outf, "; load address: %s\n", addr_buf);
		fprintf(outf, "; words: %u\n", bp.count);
		if (bp.checksum != bp.calc_checksum)
			fprintf(outf, "; WARNING: checksum mismatch (file: %06o, calc: %06o)\n",
				bp.checksum, bp.calc_checksum);
		if (opt_cpu == CPU_ND110)
			fprintf(outf, "; mode: ND-110\n");
		fprintf(outf, "\n");

		/* Disassemble from load address for count words */
		dis_start = bp.address;
		dis_count = bp.count;
		if (dis_start + dis_count > bp.nwords)
			dis_count = bp.nwords - dis_start;
		if (dis_count < 0)
			dis_count = 0;

		/* Use opt_start/opt_count relative to the loaded region */
		if (opt_start > 0) {
			dis_start += opt_start;
			dis_count -= opt_start;
			if (dis_count < 0) dis_count = 0;
		}
		if (opt_count > 0 && opt_count < dis_count)
			dis_count = opt_count;

		/* Temporarily override opt_start/opt_count for disasm_segment */
		{
			int saved_start = opt_start;
			int saved_count = opt_count;
			opt_start = 0;
			opt_count = dis_count;

			disasm_segment(outf, "BPUN",
				bp.data + dis_start, dis_count,
				NULL, 0,
				(uint16_t)dis_start, NULL,
				0, 0, 0);

			opt_start = saved_start;
			opt_count = saved_count;
		}

		bpun_free(&bp);
	} else {
		/* Raw binary */
		uint16_t *words;
		int nwords;
		uint16_t base;

		words = load_raw(inf, &nwords);
		fclose(inf);

		if (!words || nwords == 0) {
			fprintf(stderr, "nd100-dis: %s: empty or unreadable\n",
				filename);
			if (outf != stdout) fclose(outf);
			return 1;
		}

		base = (opt_base >= 0) ? (uint16_t)opt_base : 0;

		fprintf(outf, "; nd100-dis: %s (raw binary, %d words)\n",
			filename, nwords);
		if (opt_cpu == CPU_ND110)
			fprintf(outf, "; mode: ND-110\n");
		fprintf(outf, "\n");

		disasm_segment(outf, "RAW",
			words, nwords,
			NULL, 0,
			base, NULL,
			0, 0, 0);

		free(words);
	}

	if (outf != stdout)
		fclose(outf);

	return 0;
}
