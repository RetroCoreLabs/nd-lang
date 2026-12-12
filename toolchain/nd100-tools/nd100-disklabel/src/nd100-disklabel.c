/*
 * nd100-disklabel.c - Read and write ND-100 BSD disk labels
 *
 * Host-side tool for managing disk labels on ND-100 SMD disk images.
 * Based on 2.11BSD disklabel(8), adapted for cross-platform use
 * with big-endian ND-100 disk images.
 *
 * Usage:
 *   nd100-disklabel disk.img                      (read label)
 *   nd100-disklabel -w disk.img type [packid]     (write label)
 *   nd100-disklabel -R disk.img protofile         (restore from proto)
 *   nd100-disklabel -e disk.img                   (edit label)
 *   nd100-disklabel -z disk.img                   (zero/clear label)
 *
 * The label is stored at sector 1 (LABELSECTOR=1) of the disk image,
 * at word offset 0 within the sector.  All values are big-endian
 * (ND-100 native word order) on disk.
 *
 * Copyright (c) 1987, 1993
 *	The Regents of the University of California.  All rights reserved.
 * Adapted for ND-100 by Ronny Hansen, 2026.
 * BSD 3-Clause License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>

#define DKTYPENAMES
#include "nd_disklabel.h"

static const char *progname = "nd100-disklabel";

/* Raw sector buffer for label (512 words) */
static uint16_t labelbuf[ND_SECTOR_WORDS];

/* Built-in disk type table (replaces /etc/disktab) */
struct disktype {
	const char *name;
	int type;
	int nsectors;
	int ntracks;
	int ncylinders;
	int rpm;
};

static struct disktype disktypes[] = {
	{ "smd75",  DTYPE_SMD, 18, 5,  823,  3600 },
	{ "smd300", DTYPE_SMD, 18, 19, 823,  3600 },
	{ "smd75s", DTYPE_SMD, 18, 5,  823,  3600 },  /* small */
	{ NULL, 0, 0, 0, 0, 0 }
};

/* ------------------------------------------------------------------ */
/* Byte-swap helpers for reading/writing big-endian disk images        */
/* ------------------------------------------------------------------ */

/*
 * Read a sector from a big-endian ND-100 disk image into a native
 * uint16_t[] buffer.
 */
static int
read_sector(FILE *f, uint32_t sector, uint16_t *buf)
{
	uint8_t raw[ND_SECTOR_BYTES];
	long offset;
	int i;

	offset = (long)sector * ND_SECTOR_BYTES;
	if (fseek(f, offset, SEEK_SET) != 0)
		return -1;
	if (fread(raw, 1, ND_SECTOR_BYTES, f) != ND_SECTOR_BYTES)
		return -1;

	/* Convert big-endian bytes to native uint16_t */
	for (i = 0; i < ND_SECTOR_WORDS; i++)
		buf[i] = ((uint16_t)raw[i*2] << 8) | raw[i*2 + 1];

	return 0;
}

/*
 * Write a native uint16_t[] buffer to a big-endian disk image sector.
 */
static int
write_sector(FILE *f, uint32_t sector, const uint16_t *buf)
{
	uint8_t raw[ND_SECTOR_BYTES];
	long offset;
	int i;

	/* Convert native uint16_t to big-endian bytes */
	for (i = 0; i < ND_SECTOR_WORDS; i++) {
		raw[i*2]     = (buf[i] >> 8) & 0xFF;
		raw[i*2 + 1] = buf[i] & 0xFF;
	}

	offset = (long)sector * ND_SECTOR_BYTES;
	if (fseek(f, offset, SEEK_SET) != 0)
		return -1;
	if (fwrite(raw, 1, ND_SECTOR_BYTES, f) != ND_SECTOR_BYTES)
		return -1;

	return 0;
}

/* ------------------------------------------------------------------ */
/* String packing helpers                                              */
/* ------------------------------------------------------------------ */

/*
 * Pack an ASCII string into consecutive words (2 bytes per word,
 * big-endian: first char in high byte).  Pads with zeros.
 */
static void
pack_string(uint16_t *buf, int off, const char *s, int maxchars)
{
	int i, nwords;

	nwords = maxchars / 2;
	for (i = 0; i < nwords; i++) {
		uint8_t c0 = 0, c1 = 0;
		int idx = i * 2;

		if (idx < maxchars && s[idx] != '\0')
			c0 = (uint8_t)s[idx];
		if (idx + 1 < maxchars && c0 != 0 && s[idx + 1] != '\0')
			c1 = (uint8_t)s[idx + 1];
		buf[off + i] = DL_PACK_CHARS(c0, c1);
	}
}

/*
 * Unpack a string from consecutive words into a C string.
 */
static void
unpack_string(const uint16_t *buf, int off, char *out, int maxchars)
{
	int i, nwords;

	nwords = maxchars / 2;
	for (i = 0; i < nwords; i++) {
		out[i*2]     = (buf[off + i] >> 8) & 0xFF;
		out[i*2 + 1] = buf[off + i] & 0xFF;
	}
	out[maxchars] = '\0';
}

/* ------------------------------------------------------------------ */
/* Label validation                                                    */
/* ------------------------------------------------------------------ */

static int
validate_label(const uint16_t *buf)
{
	uint16_t sum;

	if (DL_MAGIC(buf) != DISKMAGIC) {
		fprintf(stderr, "%s: bad magic number 0x%08lX "
			"(expected 0x%08lX)\n",
			progname, (unsigned long)DL_MAGIC(buf),
			(unsigned long)DISKMAGIC);
		return -1;
	}
	if (DL_MAGIC2(buf) != DISKMAGIC) {
		fprintf(stderr, "%s: bad magic2 number\n", progname);
		return -1;
	}
	if (DL_NPARTITIONS(buf) > MAXPARTITIONS) {
		fprintf(stderr, "%s: too many partitions: %d\n",
			progname, DL_NPARTITIONS(buf));
		return -1;
	}

	sum = dl_checksum(buf, DL_NPARTITIONS(buf));
	if (sum != 0) {
		fprintf(stderr, "%s: bad checksum 0x%04X\n",
			progname, sum);
		return -1;
	}

	return 0;
}

/* ------------------------------------------------------------------ */
/* Display label                                                       */
/* ------------------------------------------------------------------ */

static void
display_label(FILE *out, const uint16_t *buf)
{
	char typename[17], packname[17];
	int i, npart;
	uint32_t psize, poffset;
	int fstype;
	uint32_t secpercyl;

	unpack_string(buf, DL_OFF_TYPENAME, typename, 16);
	unpack_string(buf, DL_OFF_PACKNAME, packname, 16);

	fprintf(out, "# ND-100 disklabel:\n");

	if (DL_TYPE(buf) < DKMAXTYPES)
		fprintf(out, "type: %s\n", dktypenames[DL_TYPE(buf)]);
	else
		fprintf(out, "type: %d\n", DL_TYPE(buf));
	fprintf(out, "disk: %s\n", typename);
	fprintf(out, "label: %s\n", packname);

	fprintf(out, "flags:");
	if (DL_FLAGS(buf) & D_REMOVABLE)
		fprintf(out, " removeable");
	if (DL_FLAGS(buf) & D_ECC)
		fprintf(out, " ecc");
	if (DL_FLAGS(buf) & D_BADSECT)
		fprintf(out, " badsect");
	fprintf(out, "\n");

	fprintf(out, "bytes/sector: %d\n", DL_SECSIZE(buf));
	fprintf(out, "sectors/track: %d\n", DL_NSECTORS(buf));
	fprintf(out, "tracks/cylinder: %d\n", DL_NTRACKS(buf));
	fprintf(out, "sectors/cylinder: %d\n", DL_SECPERCYL(buf));
	fprintf(out, "cylinders: %d\n", DL_NCYLINDERS(buf));
	fprintf(out, "total sectors: %lu\n",
		(unsigned long)DL_SECPERUNIT(buf));
	fprintf(out, "rpm: %d\n", DL_RPM(buf));
	fprintf(out, "interleave: %d\n", DL_INTERLEAVE(buf));
	fprintf(out, "trackskew: %d\n", DL_TRACKSKEW(buf));
	fprintf(out, "cylinderskew: %d\n", DL_CYLSKEW(buf));
	fprintf(out, "headswitch: %d\t\t# milliseconds\n",
		DL_HEADSWITCH(buf));
	fprintf(out, "track-to-track seek: %d\t# milliseconds\n",
		DL_TRKSEEK(buf));
	fprintf(out, "drivedata: ");
	for (i = NDDATA - 1; i >= 0; i--)
		if (DL_DRIVEDATA(buf, i))
			break;
	if (i < 0)
		i = 0;
	{
		int j;
		for (j = 0; j <= i; j++)
			fprintf(out, "%lu ", (unsigned long)DL_DRIVEDATA(buf, j));
	}
	fprintf(out, "\n");

	npart = DL_NPARTITIONS(buf);
	secpercyl = DL_SECPERCYL(buf);

	fprintf(out, "\n%d partitions:\n", npart);
	fprintf(out,
	    "#        size   offset    fstype   [fsize bsize]\n");

	for (i = 0; i < npart; i++) {
		psize = DL_P_SIZE(buf, i);
		poffset = DL_P_OFFSET(buf, i);
		if (psize == 0)
			continue;

		fstype = DL_P_FSTYPE(buf, i);
		fprintf(out, "  %c: %8lu %8lu  ", 'a' + i,
			(unsigned long)psize, (unsigned long)poffset);

		if ((unsigned)fstype < FSMAXTYPES)
			fprintf(out, "%8.8s", fstypenames[fstype]);
		else
			fprintf(out, "%8d", fstype);

		if (fstype == FS_V71K || fstype == FS_UNUSED) {
			int fsize = DL_P_FSIZE(buf, i);
			int frag = DL_P_FRAG(buf, i);

			if (fsize)
				fprintf(out, "    %5d %5d ",
					fsize, fsize * frag);
		}

		if (secpercyl > 0) {
			fprintf(out, "\t# (Cyl. %4lu",
				(unsigned long)(poffset / secpercyl));
			if (poffset % secpercyl)
				fputc('*', out);
			else
				fputc(' ', out);
			fprintf(out, "- %lu",
				(unsigned long)((poffset + psize +
				secpercyl - 1) / secpercyl - 1));
			if (psize % secpercyl)
				fputc('*', out);
			fputc(')', out);
		}
		fputc('\n', out);
	}
	fflush(out);
}

/* ------------------------------------------------------------------ */
/* Parse ASCII label (same format as display output)                   */
/* ------------------------------------------------------------------ */

static char *
skip_ws(char *cp)
{
	while (*cp != '\0' && isspace((unsigned char)*cp))
		cp++;
	if (*cp == '\0' || *cp == '#')
		return NULL;
	return cp;
}

static char *
next_word(char *cp)
{
	char c;

	while (*cp != '\0' && !isspace((unsigned char)*cp) && *cp != '#')
		cp++;
	if ((c = *cp) != '\0') {
		*cp++ = '\0';
		if (c != '#')
			return skip_ws(cp);
	}
	return NULL;
}

static int
parse_label(FILE *f, uint16_t *buf)
{
	char line[512];
	char *cp, *tp;
	int lineno = 0;
	int errors = 0;
	long v;
	int npart = 0;
	int i;

	while (fgets(line, sizeof(line), f)) {
		lineno++;
		cp = strchr(line, '\n');
		if (cp)
			*cp = '\0';
		cp = skip_ws(line);
		if (cp == NULL)
			continue;
		tp = strchr(cp, ':');
		if (tp == NULL) {
			fprintf(stderr, "line %d: syntax error\n", lineno);
			errors++;
			continue;
		}
		*tp++ = '\0';
		tp = skip_ws(tp);

		if (strcmp(cp, "type") == 0) {
			if (tp == NULL)
				tp = "unknown";
			for (i = 0; i < (int)DKMAXTYPES; i++) {
				if (dktypenames[i] &&
				    strcmp(dktypenames[i], tp) == 0) {
					DL_SET_TYPE(buf, i,
						    DL_SUBTYPE(buf));
					goto next;
				}
			}
			v = atoi(tp);
			DL_SET_TYPE(buf, (int)v, DL_SUBTYPE(buf));
			continue;
		}
		if (strcmp(cp, "disk") == 0) {
			if (tp)
				pack_string(buf, DL_OFF_TYPENAME, tp, 16);
			continue;
		}
		if (strcmp(cp, "label") == 0) {
			if (tp)
				pack_string(buf, DL_OFF_PACKNAME, tp, 16);
			continue;
		}
		if (strcmp(cp, "flags") == 0) {
			v = 0;
			while ((cp = tp) != NULL && *cp != '\0') {
				tp = next_word(cp);
				if (strcmp(cp, "removeable") == 0)
					v |= D_REMOVABLE;
				else if (strcmp(cp, "ecc") == 0)
					v |= D_ECC;
				else if (strcmp(cp, "badsect") == 0)
					v |= D_BADSECT;
			}
			DL_SET_FLAGS(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "bytes/sector") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_SECSIZE(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "sectors/track") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_NSECTORS(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "tracks/cylinder") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_NTRACKS(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "sectors/cylinder") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_SECPERCYL(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "cylinders") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_NCYLINDERS(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "total sectors") == 0) {
			v = tp ? atol(tp) : 0;
			DL_SET_SECPERUNIT(buf, (uint32_t)v);
			continue;
		}
		if (strcmp(cp, "rpm") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_RPM(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "interleave") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_INTERLEAVE(buf, (uint8_t)v,
					  DL_TRACKSKEW(buf));
			continue;
		}
		if (strcmp(cp, "trackskew") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_INTERLEAVE(buf, DL_INTERLEAVE(buf),
					  (uint8_t)v);
			continue;
		}
		if (strcmp(cp, "cylinderskew") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_CYLSKEW(buf, (uint8_t)v,
				       DL_HEADSWITCH(buf));
			continue;
		}
		if (strcmp(cp, "headswitch") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_CYLSKEW(buf, DL_CYLSKEW(buf),
				       (uint8_t)v);
			continue;
		}
		if (strcmp(cp, "track-to-track seek") == 0) {
			v = tp ? atoi(tp) : 0;
			DL_SET_TRKSEEK(buf, (uint16_t)v);
			continue;
		}
		if (strcmp(cp, "drivedata") == 0) {
			for (i = 0; (cp = tp) != NULL && *cp != '\0'
			     && i < NDDATA; i++) {
				DL_SET_DRIVEDATA(buf, i,
						 (uint32_t)atol(cp));
				tp = next_word(cp);
			}
			continue;
		}
		if (sscanf(cp, "%ld partitions", &v) == 1) {
			if (v > 0 && v <= MAXPARTITIONS)
				npart = (int)v;
			continue;
		}

		/* Partition line: "a: size offset fstype [fsize bsize]" */
		if (*cp >= 'a' && *cp <= 'h' && cp[1] == '\0') {
			int part = *cp - 'a';
			long psize, poffset;
			int fstype_val;

			if (part >= MAXPARTITIONS) {
				errors++;
				continue;
			}
			if (part >= npart)
				npart = part + 1;

			/* size */
			cp = tp;
			tp = cp ? next_word(cp) : NULL;
			psize = cp ? atol(cp) : 0;

			/* offset */
			cp = tp;
			tp = cp ? next_word(cp) : NULL;
			poffset = cp ? atol(cp) : 0;

			/* fstype */
			cp = tp;
			tp = cp ? next_word(cp) : NULL;
			fstype_val = FS_UNUSED;
			if (cp) {
				for (i = 0; i < (int)FSMAXTYPES; i++) {
					if (fstypenames[i] &&
					    strcmp(fstypenames[i], cp) == 0) {
						fstype_val = i;
						break;
					}
				}
				if (i >= (int)FSMAXTYPES && isdigit((unsigned char)*cp))
					fstype_val = atoi(cp);
			}

			DL_SET_P_SIZE(buf, part, (uint32_t)psize);
			DL_SET_P_OFFSET(buf, part, (uint32_t)poffset);
			DL_SET_P_FSTYPE(buf, part, fstype_val, 0);

			/* Optional fsize and bsize */
			if (fstype_val == FS_V71K || fstype_val == FS_UNUSED) {
				int fsize_val = 0, bsize_val = 0;

				cp = tp;
				tp = cp ? next_word(cp) : NULL;
				fsize_val = cp ? atoi(cp) : 0;

				cp = tp;
				tp = cp ? next_word(cp) : NULL;
				bsize_val = cp ? atoi(cp) : 0;

				DL_SET_P_FSIZE(buf, part,
					       (uint16_t)fsize_val);
				if (fsize_val > 0)
					DL_SET_P_FSTYPE(buf, part,
						fstype_val,
						bsize_val / fsize_val);
			}
			continue;
		}
	next:
		;
	}

	if (npart > 0)
		DL_SET_NPARTITIONS(buf, (uint16_t)npart);

	return (errors == 0);
}

/* ------------------------------------------------------------------ */
/* Write label with type from built-in table                           */
/* ------------------------------------------------------------------ */

static int
make_label_from_type(uint16_t *buf, const char *type, const char *packid)
{
	struct disktype *dt;
	uint32_t secperunit;

	for (dt = disktypes; dt->name; dt++) {
		if (strcmp(dt->name, type) == 0)
			break;
	}
	if (!dt->name) {
		fprintf(stderr, "%s: unknown disk type '%s'\n",
			progname, type);
		fprintf(stderr, "known types:");
		for (dt = disktypes; dt->name; dt++)
			fprintf(stderr, " %s", dt->name);
		fprintf(stderr, "\n");
		return -1;
	}

	memset(buf, 0, ND_SECTOR_BYTES);

	DL_SET_MAGIC(buf, DISKMAGIC);
	DL_SET_TYPE(buf, dt->type, 0);
	pack_string(buf, DL_OFF_TYPENAME, type, 16);
	if (packid)
		pack_string(buf, DL_OFF_PACKNAME, packid, 16);

	DL_SET_SECSIZE(buf, ND_SECTOR_BYTES);
	DL_SET_NSECTORS(buf, (uint16_t)dt->nsectors);
	DL_SET_NTRACKS(buf, (uint16_t)dt->ntracks);
	DL_SET_NCYLINDERS(buf, (uint16_t)dt->ncylinders);
	DL_SET_SECPERCYL(buf, (uint16_t)(dt->nsectors * dt->ntracks));
	secperunit = (uint32_t)dt->nsectors * dt->ntracks * dt->ncylinders;
	DL_SET_SECPERUNIT(buf, secperunit);
	DL_SET_RPM(buf, (uint16_t)dt->rpm);
	DL_SET_INTERLEAVE(buf, 1, 0);
	DL_SET_BBSIZE(buf, BBSIZE);
	DL_SET_SBSIZE(buf, SBSIZE);

	/* Default partitions: 'a' = whole disk, 'b' = swap (empty) */
	DL_SET_NPARTITIONS(buf, 3);

	/* 'a': root filesystem, starts at 0, moderate size */
	DL_SET_P_SIZE(buf, 0, secperunit / 4);
	DL_SET_P_OFFSET(buf, 0, 0);
	DL_SET_P_FSIZE(buf, 0, ND_SECTOR_BYTES);
	DL_SET_P_FSTYPE(buf, 0, FS_V71K, 1);

	/* 'b': swap */
	DL_SET_P_SIZE(buf, 1, secperunit / 8);
	DL_SET_P_OFFSET(buf, 1, secperunit / 4);
	DL_SET_P_FSTYPE(buf, 1, FS_SWAP, 0);

	/* 'c': whole disk */
	DL_SET_P_SIZE(buf, 2, secperunit);
	DL_SET_P_OFFSET(buf, 2, 0);
	DL_SET_P_FSTYPE(buf, 2, FS_UNUSED, 0);

	DL_SET_MAGIC2(buf, DISKMAGIC);

	/* Compute and store checksum */
	DL_SET_CHECKSUM(buf, 0);
	DL_SET_CHECKSUM(buf, dl_checksum(buf, DL_NPARTITIONS(buf)));

	return 0;
}

/* ------------------------------------------------------------------ */
/* Finalize label (set magic, compute checksum)                        */
/* ------------------------------------------------------------------ */

static void
finalize_label(uint16_t *buf)
{
	DL_SET_MAGIC(buf, DISKMAGIC);
	DL_SET_MAGIC2(buf, DISKMAGIC);
	DL_SET_CHECKSUM(buf, 0);
	DL_SET_CHECKSUM(buf, dl_checksum(buf, DL_NPARTITIONS(buf)));
}

/* ------------------------------------------------------------------ */
/* Check label for consistency                                         */
/* ------------------------------------------------------------------ */

static int
check_label(const uint16_t *buf)
{
	int errors = 0;
	int npart, i;
	uint32_t secperunit;

	if (DL_SECSIZE(buf) == 0) {
		fprintf(stderr, "sector size 0\n");
		errors++;
	}
	if (DL_NSECTORS(buf) == 0) {
		fprintf(stderr, "sectors/track 0\n");
		errors++;
	}
	if (DL_NTRACKS(buf) == 0) {
		fprintf(stderr, "tracks/cylinder 0\n");
		errors++;
	}
	if (DL_NCYLINDERS(buf) == 0) {
		fprintf(stderr, "cylinders 0\n");
		errors++;
	}

	secperunit = DL_SECPERUNIT(buf);
	npart = DL_NPARTITIONS(buf);

	for (i = 0; i < npart; i++) {
		uint32_t psize = DL_P_SIZE(buf, i);
		uint32_t poff = DL_P_OFFSET(buf, i);

		if (psize == 0)
			continue;
		if (poff > secperunit) {
			fprintf(stderr,
				"partition %c: offset %lu past end\n",
				'a' + i, (unsigned long)poff);
			errors++;
		}
		if (poff + psize > secperunit) {
			fprintf(stderr,
				"partition %c: extends past end "
				"(%lu + %lu > %lu)\n",
				'a' + i, (unsigned long)poff,
				(unsigned long)psize,
				(unsigned long)secperunit);
			errors++;
		}
	}

	return errors;
}

/* ------------------------------------------------------------------ */
/* Usage and main                                                      */
/* ------------------------------------------------------------------ */

static void
usage(void)
{
	fprintf(stderr,
"usage: %s disk.img\n"
"\t(to read label)\n"
"or %s -w disk.img type [packid]\n"
"\t(to write label from built-in type)\n"
"or %s -R disk.img protofile\n"
"\t(to restore label from proto file)\n"
"or %s -z disk.img\n"
"\t(to zero/clear label sector)\n",
		progname, progname, progname, progname);
	exit(1);
}

int
main(int argc, char *argv[])
{
	int opt;
	int do_write = 0;
	int do_restore = 0;
	int do_zero = 0;
	const char *imgfile;
	FILE *f;

	while ((opt = getopt(argc, argv, "wRzh")) != -1) {
		switch (opt) {
		case 'w':
			do_write = 1;
			break;
		case 'R':
			do_restore = 1;
			break;
		case 'z':
			do_zero = 1;
			break;
		case 'h':
		default:
			usage();
		}
	}
	argc -= optind;
	argv += optind;

	if (argc < 1)
		usage();
	imgfile = argv[0];

	/* ---- Zero label ---- */
	if (do_zero) {
		f = fopen(imgfile, "r+b");
		if (!f) {
			fprintf(stderr, "%s: cannot open %s: %s\n",
				progname, imgfile, strerror(errno));
			return 1;
		}
		memset(labelbuf, 0, sizeof(labelbuf));
		if (write_sector(f, LABELSECTOR, labelbuf) != 0) {
			fprintf(stderr, "%s: write error: %s\n",
				progname, strerror(errno));
			fclose(f);
			return 1;
		}
		fclose(f);
		fprintf(stderr, "Label sector cleared.\n");
		return 0;
	}

	/* ---- Write from type ---- */
	if (do_write) {
		if (argc < 2)
			usage();
		f = fopen(imgfile, "r+b");
		if (!f) {
			fprintf(stderr, "%s: cannot open %s: %s\n",
				progname, imgfile, strerror(errno));
			return 1;
		}
		if (make_label_from_type(labelbuf, argv[1],
					argc > 2 ? argv[2] : NULL) != 0) {
			fclose(f);
			return 1;
		}
		if (check_label(labelbuf) != 0) {
			fclose(f);
			return 1;
		}
		if (write_sector(f, LABELSECTOR, labelbuf) != 0) {
			fprintf(stderr, "%s: write error: %s\n",
				progname, strerror(errno));
			fclose(f);
			return 1;
		}
		fclose(f);
		fprintf(stderr, "Label written.\n");
		display_label(stdout, labelbuf);
		return 0;
	}

	/* ---- Restore from proto file ---- */
	if (do_restore) {
		FILE *proto;

		if (argc < 2)
			usage();
		f = fopen(imgfile, "r+b");
		if (!f) {
			fprintf(stderr, "%s: cannot open %s: %s\n",
				progname, imgfile, strerror(errno));
			return 1;
		}
		proto = fopen(argv[1], "r");
		if (!proto) {
			fprintf(stderr, "%s: cannot open %s: %s\n",
				progname, argv[1], strerror(errno));
			fclose(f);
			return 1;
		}
		memset(labelbuf, 0, sizeof(labelbuf));
		if (!parse_label(proto, labelbuf)) {
			fprintf(stderr, "%s: errors in proto file\n",
				progname);
			fclose(proto);
			fclose(f);
			return 1;
		}
		fclose(proto);

		finalize_label(labelbuf);

		if (check_label(labelbuf) != 0) {
			fclose(f);
			return 1;
		}
		if (write_sector(f, LABELSECTOR, labelbuf) != 0) {
			fprintf(stderr, "%s: write error: %s\n",
				progname, strerror(errno));
			fclose(f);
			return 1;
		}
		fclose(f);
		fprintf(stderr, "Label restored.\n");
		display_label(stdout, labelbuf);
		return 0;
	}

	/* ---- Read and display ---- */
	f = fopen(imgfile, "rb");
	if (!f) {
		fprintf(stderr, "%s: cannot open %s: %s\n",
			progname, imgfile, strerror(errno));
		return 1;
	}
	if (read_sector(f, LABELSECTOR, labelbuf) != 0) {
		fprintf(stderr, "%s: cannot read sector %d: %s\n",
			progname, LABELSECTOR, strerror(errno));
		fclose(f);
		return 1;
	}
	fclose(f);

	if (validate_label(labelbuf) != 0)
		return 1;

	display_label(stdout, labelbuf);
	return check_label(labelbuf) != 0;
}
