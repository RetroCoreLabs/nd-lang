/*
 * mkboot.c - Create bootable SMD disk images for the ND-100
 *
 * Reads a boot block (a.out16) and a payload (a.out16), patches the
 * boot block parameters, and writes a big-endian SMD disk image.
 *
 * Usage: mkboot [-o disk.img] [-T addr] boot.out payload.out
 *
 * The boot block's param_* symbols are found via the symbol table
 * and patched with the payload's entry point and size.
 *
 * Byte order:
 *   a.out16 files  = little-endian on disk
 *   SMD disk image = big-endian (MSB at lower byte offset)
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <errno.h>
#include <unistd.h>

/* a.out16 constants */
#define A_MAGIC     0407
#define AOUTHDRSZ   16
#define AOUTSYMSZ   8

/* Symbol type constants */
#define N_UNDF      0x00
#define N_ABS       0x01
#define N_TEXT      0x02
#define N_DATA      0x03
#define N_BSS       0x04
#define N_EXT       0x20
#define N_TYPE_MASK 0x1F

/* SMD disk parameters */
#define SECTOR_BYTES    1024	/* bytes per sector */
#define SECTOR_WORDS    512	/* words per sector */
#define BOOT_SECTORS    4	/* sectors reserved for boot block */
#define BOOT_WORDS      2048	/* max words in boot block */

static const char *progname = "mkboot";

struct aout16_header {
	uint16_t a_magic;
	uint16_t a_text;
	uint16_t a_data;
	uint16_t a_bss;
	uint16_t a_syms;
	uint16_t a_entry;
	uint16_t a_zp;
	uint16_t a_flag;
};

struct aout16_sym {
	uint32_t n_strx;
	uint16_t n_type;
	uint16_t n_value;
};

struct aout_file {
	struct aout16_header hdr;
	uint16_t *text;
	uint16_t *data;
	struct aout16_sym *syms;
	int nsyms;
	char *strtab;
	uint32_t strtab_size;
};

/*
 * Little-endian I/O for a.out16 files
 */
static int
read_word_le(FILE *f, uint16_t *out)
{
	int lo = fgetc(f);
	int hi = fgetc(f);

	if (lo == EOF || hi == EOF)
		return 0;
	*out = (uint16_t)(((hi & 0xFF) << 8) | (lo & 0xFF));
	return 1;
}

static int
read_long_le(FILE *f, uint32_t *out)
{
	int b0 = fgetc(f);
	int b1 = fgetc(f);
	int b2 = fgetc(f);
	int b3 = fgetc(f);

	if (b0 == EOF || b1 == EOF || b2 == EOF || b3 == EOF)
		return 0;
	*out = (uint32_t)((b3 & 0xFF) << 24) |
	       (uint32_t)((b2 & 0xFF) << 16) |
	       (uint32_t)((b1 & 0xFF) << 8)  |
	       (uint32_t)(b0 & 0xFF);
	return 1;
}

/*
 * Big-endian write for SMD disk image
 */
static void
write_word_be(FILE *f, uint16_t val)
{
	fputc((val >> 8) & 0xFF, f);
	fputc(val & 0xFF, f);
}

static void
fatal(const char *fmt, ...)
{
	va_list ap;

	fprintf(stderr, "%s: ", progname);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
	exit(1);
}

/*
 * Read a complete a.out16 file into memory.
 */
static struct aout_file *
read_aout(const char *filename)
{
	struct aout_file *af;
	FILE *f;
	long off_text, off_data, off_syms, off_str;
	int i;

	f = fopen(filename, "rb");
	if (!f)
		fatal("cannot open %s: %s", filename, strerror(errno));

	af = calloc(1, sizeof(*af));
	if (!af)
		fatal("out of memory");

	/* Read header */
	if (!read_word_le(f, &af->hdr.a_magic) ||
	    !read_word_le(f, &af->hdr.a_text)  ||
	    !read_word_le(f, &af->hdr.a_data)  ||
	    !read_word_le(f, &af->hdr.a_bss)   ||
	    !read_word_le(f, &af->hdr.a_syms)  ||
	    !read_word_le(f, &af->hdr.a_entry) ||
	    !read_word_le(f, &af->hdr.a_zp)    ||
	    !read_word_le(f, &af->hdr.a_flag))
		fatal("%s: truncated header", filename);

	if (af->hdr.a_magic != A_MAGIC)
		fatal("%s: bad magic 0%o (expected 0%o)",
		      filename, af->hdr.a_magic, A_MAGIC);

	/* Calculate file offsets */
	off_text = AOUTHDRSZ + af->hdr.a_zp * 2;
	off_data = off_text + af->hdr.a_text * 2;

	/* Symbol table comes after text+data relocation arrays.
	 * For linked executables (a_flag != 0), reloc is still present
	 * as zero-filled arrays in our linker's output. */
	off_syms = off_data + af->hdr.a_data * 2 +
		   af->hdr.a_zp * 2 +
		   af->hdr.a_text * 2 +
		   af->hdr.a_data * 2;
	off_str = off_syms + af->hdr.a_syms * 2;

	/* Read text segment */
	if (af->hdr.a_text > 0) {
		af->text = calloc(af->hdr.a_text, sizeof(uint16_t));
		if (!af->text)
			fatal("out of memory");
		fseek(f, off_text, SEEK_SET);
		for (i = 0; i < af->hdr.a_text; i++) {
			if (!read_word_le(f, &af->text[i]))
				fatal("%s: truncated text at word %d",
				      filename, i);
		}
	}

	/* Read data segment */
	if (af->hdr.a_data > 0) {
		af->data = calloc(af->hdr.a_data, sizeof(uint16_t));
		if (!af->data)
			fatal("out of memory");
		fseek(f, off_data, SEEK_SET);
		for (i = 0; i < af->hdr.a_data; i++) {
			if (!read_word_le(f, &af->data[i]))
				fatal("%s: truncated data at word %d",
				      filename, i);
		}
	}

	/* Read symbol table */
	af->nsyms = af->hdr.a_syms / 4;
	if (af->nsyms > 0) {
		af->syms = calloc(af->nsyms, sizeof(struct aout16_sym));
		if (!af->syms)
			fatal("out of memory");
		fseek(f, off_syms, SEEK_SET);
		for (i = 0; i < af->nsyms; i++) {
			if (!read_long_le(f, &af->syms[i].n_strx) ||
			    !read_word_le(f, &af->syms[i].n_type) ||
			    !read_word_le(f, &af->syms[i].n_value))
				fatal("%s: truncated symbol table at %d",
				      filename, i);
		}

		/* Read string table */
		fseek(f, off_str, SEEK_SET);
		if (!read_long_le(f, &af->strtab_size))
			fatal("%s: cannot read string table size", filename);
		if (af->strtab_size < 4)
			fatal("%s: invalid string table size %u",
			      filename, af->strtab_size);

		af->strtab = calloc(1, af->strtab_size);
		if (!af->strtab)
			fatal("out of memory");

		/* Store size in first 4 bytes */
		af->strtab[0] = af->strtab_size & 0xFF;
		af->strtab[1] = (af->strtab_size >> 8) & 0xFF;
		af->strtab[2] = (af->strtab_size >> 16) & 0xFF;
		af->strtab[3] = (af->strtab_size >> 24) & 0xFF;

		if (af->strtab_size > 4) {
			size_t rem = af->strtab_size - 4;

			if (fread(af->strtab + 4, 1, rem, f) != rem)
				fatal("%s: truncated string table", filename);
		}
	}

	fclose(f);
	return af;
}

static void
free_aout(struct aout_file *af)
{
	if (!af)
		return;
	free(af->text);
	free(af->data);
	free(af->syms);
	free(af->strtab);
	free(af);
}

/*
 * Get symbol name from string table.
 */
static const char *
sym_name(struct aout_file *af, int idx)
{
	uint32_t strx;

	if (idx < 0 || idx >= af->nsyms)
		return "<invalid>";
	strx = af->syms[idx].n_strx;
	if (!af->strtab || strx >= af->strtab_size)
		return "<bad strx>";
	return af->strtab + strx;
}

/*
 * Look up a symbol by name. Returns the symbol index, or -1 if not found.
 */
static int
find_symbol(struct aout_file *af, const char *name)
{
	int i;

	for (i = 0; i < af->nsyms; i++) {
		if (strcmp(sym_name(af, i), name) == 0)
			return i;
	}
	return -1;
}

/*
 * Patch a word in the boot block's combined text+data image.
 * The symbol value gives the word address (with text_base = 0,
 * this equals the index into the word array).
 */
static void
patch_boot_param(uint16_t *words, int total_words,
		 struct aout_file *boot, const char *name,
		 uint16_t value)
{
	int idx;
	uint16_t offset;

	idx = find_symbol(boot, name);
	if (idx < 0)
		fatal("boot block missing symbol '%s'", name);

	offset = boot->syms[idx].n_value;
	if (offset >= total_words)
		fatal("symbol '%s' offset %u out of range (max %d)",
		      name, offset, total_words);

	words[offset] = value;
	fprintf(stderr, "  %-20s = %06o (%u) at offset %06o\n",
		name, value, value, offset);
}

static void
usage(void)
{
	fprintf(stderr,
		"usage: %s [-o disk.img] [-T addr] boot.out payload.out\n"
		"\n"
		"  -o file   Output SMD disk image (default: disk.img)\n"
		"  -T addr   Override payload load address (octal)\n"
		"\n"
		"Creates a bootable SMD disk image from a boot block and\n"
		"a payload executable (both in a.out16 format).\n",
		progname);
	exit(1);
}

int
main(int argc, char *argv[])
{
	const char *outfile = "disk.img";
	uint16_t load_addr_override = 0;
	int use_load_override = 0;
	struct aout_file *boot_af, *payload_af;
	uint16_t *boot_words;
	int boot_total, payload_total;
	int payload_sectors, total_sectors;
	long image_bytes;
	FILE *out;
	int i, opt;

	while ((opt = getopt(argc, argv, "o:T:h")) != -1) {
		switch (opt) {
		case 'o':
			outfile = optarg;
			break;
		case 'T':
			load_addr_override = (uint16_t)strtoul(optarg,
							       NULL, 8);
			use_load_override = 1;
			break;
		case 'h':
		default:
			usage();
		}
	}

	if (argc - optind != 2)
		usage();

	/* Read boot block */
	fprintf(stderr, "Reading boot block: %s\n", argv[optind]);
	boot_af = read_aout(argv[optind]);
	boot_total = boot_af->hdr.a_text + boot_af->hdr.a_data;
	if (boot_total > BOOT_WORDS)
		fatal("boot block too large: %d words (max %d)",
		      boot_total, BOOT_WORDS);
	fprintf(stderr, "  text=%u data=%u total=%d words\n",
		boot_af->hdr.a_text, boot_af->hdr.a_data, boot_total);

	/* Read payload */
	fprintf(stderr, "Reading payload: %s\n", argv[optind + 1]);
	payload_af = read_aout(argv[optind + 1]);
	payload_total = payload_af->hdr.a_text + payload_af->hdr.a_data;
	fprintf(stderr, "  text=%u data=%u total=%d words entry=0%o\n",
		payload_af->hdr.a_text, payload_af->hdr.a_data,
		payload_total, payload_af->hdr.a_entry);

	if (payload_total == 0)
		fatal("payload has no text or data");

	/* Build boot block word image (zero-padded to BOOT_WORDS) */
	boot_words = calloc(BOOT_WORDS, sizeof(uint16_t));
	if (!boot_words)
		fatal("out of memory");

	/* Copy text segment */
	for (i = 0; i < boot_af->hdr.a_text; i++)
		boot_words[i] = boot_af->text[i];

	/* Copy data segment (immediately after text) */
	for (i = 0; i < boot_af->hdr.a_data; i++)
		boot_words[boot_af->hdr.a_text + i] = boot_af->data[i];

	/* Round payload word count up to sector boundary.
	 * The emulator's SMD DMA calculates blockCounter = (words*2)/1024,
	 * so a word count that doesn't fill a complete sector reads 0 blocks. */
	payload_total = ((payload_total + SECTOR_WORDS - 1) / SECTOR_WORDS)
			* SECTOR_WORDS;

	/* Patch boot parameters */
	fprintf(stderr, "Patching boot parameters:\n");
	patch_boot_param(boot_words, BOOT_WORDS, boot_af,
			 "param_word_count", (uint16_t)payload_total);
	patch_boot_param(boot_words, BOOT_WORDS, boot_af,
			 "param_entry", payload_af->hdr.a_entry);

	if (use_load_override)
		patch_boot_param(boot_words, BOOT_WORDS, boot_af,
				 "param_load_addr", load_addr_override);

	/* Calculate image size */
	payload_sectors = (payload_total + SECTOR_WORDS - 1) / SECTOR_WORDS;
	total_sectors = BOOT_SECTORS + payload_sectors;

	/* Minimum image size: enough for one track (18 sectors for 75MB) */
	if (total_sectors < 18)
		total_sectors = 18;

	image_bytes = (long)total_sectors * SECTOR_BYTES;

	fprintf(stderr, "Writing SMD image: %s\n", outfile);
	fprintf(stderr, "  boot: %d sectors (%d words)\n",
		BOOT_SECTORS, boot_total);
	fprintf(stderr, "  payload: %d sectors (%d words)\n",
		payload_sectors, payload_total);
	fprintf(stderr, "  image: %d sectors (%ld bytes)\n",
		total_sectors, image_bytes);

	/* Write SMD image */
	out = fopen(outfile, "wb");
	if (!out)
		fatal("cannot create %s: %s", outfile, strerror(errno));

	/* Write boot block (sectors 0-3) as big-endian words */
	for (i = 0; i < BOOT_WORDS; i++)
		write_word_be(out, boot_words[i]);

	/* Write payload text+data (sectors 4+) as big-endian words */
	for (i = 0; i < payload_af->hdr.a_text; i++)
		write_word_be(out, payload_af->text[i]);
	for (i = 0; i < payload_af->hdr.a_data; i++)
		write_word_be(out, payload_af->data[i]);

	/* Pad payload to sector boundary */
	i = payload_total;
	while (i % SECTOR_WORDS != 0) {
		write_word_be(out, 0);
		i++;
	}

	/* Pad remaining sectors with zeros */
	while (ftell(out) < image_bytes) {
		write_word_be(out, 0);
	}

	fclose(out);

	fprintf(stderr, "Done. Entry point: 0%o, load address: 0%o\n",
		payload_af->hdr.a_entry,
		use_load_override ? load_addr_override :
		boot_words[boot_af->syms[find_symbol(boot_af,
			"param_load_addr")].n_value]);

	free(boot_words);
	free_aout(boot_af);
	free_aout(payload_af);

	return 0;
}
