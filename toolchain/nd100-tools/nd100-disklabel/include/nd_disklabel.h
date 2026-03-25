/*
 * nd_disklabel.h - ND-100 disk label structures (2.11BSD-compatible)
 *
 * On-disk format for the ND-100 minicomputer.  Matches the 2.11BSD
 * disklabel as closely as possible, adapted for a 16-bit word-addressed
 * machine with 1024-byte sectors.
 *
 * Disk layout:
 *   Sector 0:  Boot block (512 words, loaded by microcode)
 *   Sector 1:  Disk label (this structure at word offset 0)
 *   Sector 2:  Superblock (SBLOCK=2)
 *   Sector 3+: Inode area, then data
 *
 * The label occupies sector 1 (LABELSECTOR=1), matching the 2.11BSD
 * convention where the boot ROM loads sector 0 and the label lives
 * in the next sector.  On PDP-11, sector 0 = 512 bytes (boot) and
 * sector 1 = 512 bytes (label), both within the 1024-byte block 0.
 * On ND-100, sectors are 1024 bytes (512 words), so the label gets
 * a full sector to itself.
 *
 * The boot block reads sector 1 to find the partition 'a' offset,
 * then reads the superblock at partition_offset + SBLOCK.
 *
 * All multi-byte values are stored in ND-100 native order (big-endian
 * words).  32-bit values occupy two consecutive 16-bit words, high
 * word first.
 *
 * Based on 2.11BSD sys/h/disklabel.h
 * Copyright (c) 1987, 1988, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Adapted for ND-100 by Ronny Hansen, 2026.
 * BSD 3-Clause License.
 */

#ifndef _ND_DISKLABEL_H_
#define _ND_DISKLABEL_H_

#ifndef __nd100__
#include <stdint.h>
#include <sys/types.h>
/* u_long, u_short, u_char provided by sys/types.h on most hosts.
 * If not, uncomment the typedefs below.
 */
/* typedef uint32_t u_long; */
/* typedef uint16_t u_short; */
/* typedef uint8_t  u_char; */
#endif

/*
 * Constants
 */
#define DISKMAGIC	0x82564557UL	/* The disk magic number */
#define LABELSECTOR	1		/* sector containing label */
#define LABELOFFSET	0		/* offset of label in sector (words) */
#define SBLOCK		2		/* superblock sector number */
#define MAXPARTITIONS	8

/*
 * Sector geometry for ND-100
 */
#define ND_SECTOR_WORDS	512		/* words per sector */
#define ND_SECTOR_BYTES	1024		/* bytes per sector */

/*
 * Boot area: sector 0 only (microcode loads 512 words)
 */
#define BBSIZE		ND_SECTOR_BYTES	/* boot block size in bytes */

/*
 * Superblock size: one sector
 */
#define SBSIZE		ND_SECTOR_BYTES

/*
 * On-disk disklabel structure.
 *
 * This matches the 2.11BSD disklabel field-for-field.  The sizes
 * are those of the original PDP-11 types (u_long = 4 bytes, etc.)
 * but stored as big-endian ND-100 words on disk.
 *
 * WARNING: Do NOT cast a raw disk buffer to this struct.  The host
 * compiler may insert padding.  Use the DL_xxx accessor macros to
 * read/write the raw word buffer at correct offsets.
 *
 * This struct definition documents the logical fields; the actual
 * on-disk word layout is given by the DL_OFF_xxx constants below.
 */
struct disklabel {
	u_long	d_magic;		/* the magic number */
	u_char	d_type;			/* drive type */
	u_char	d_subtype;		/* controller/d_type specific */
	char	d_typename[16];		/* type name, e.g. "SMD" */
	char	d_packname[16];		/* pack identifier */
			/* disk geometry: */
	u_short	d_secsize;		/* # of bytes per sector */
	u_short	d_nsectors;		/* # of data sectors per track */
	u_short	d_ntracks;		/* # of tracks per cylinder */
	u_short	d_ncylinders;		/* # of data cylinders per unit */
	u_short	d_secpercyl;		/* # of data sectors per cylinder */
	u_long	d_secperunit;		/* # of data sectors per unit */
	u_short	d_sparespertrack;	/* # of spare sectors per track */
	u_short	d_sparespercyl;		/* # of spare sectors per cylinder */
	u_short	d_acylinders;		/* # of alt. cylinders per unit */
			/* hardware characteristics: */
	u_short	d_rpm;			/* rotational speed */
	u_char	d_interleave;		/* hardware sector interleave */
	u_char	d_trackskew;		/* sector 0 skew, per track */
	u_char	d_cylskew;		/* sector 0 skew, per cylinder */
	u_char	d_headswitch;		/* head switch time, usec */
	u_short	d_trkseek;		/* track-to-track seek, msec */
	u_short	d_flags;		/* generic flags */
#define NDDATA 5
	u_long	d_drivedata[NDDATA];	/* drive-type specific information */
#define NSPARE 5
	u_long	d_spare[NSPARE];	/* reserved for future use */
	u_long	d_magic2;		/* the magic number (again) */
	u_short	d_checksum;		/* xor of data incl. partitions */
			/* filesystem and partition information: */
	u_short	d_npartitions;		/* number of partitions in following */
	u_short	d_bbsize;		/* size of boot area at sn0, bytes */
	u_short	d_sbsize;		/* max size of fs superblock, bytes */
	struct	partition {		/* the partition table */
		u_long	p_size;		/* number of sectors in partition */
		u_long	p_offset;	/* starting sector */
		u_short	p_fsize;	/* filesystem basic fragment size */
		u_char	p_fstype;	/* filesystem type, see below */
		u_char	p_frag;		/* filesystem fragments per block */
	} d_partitions[MAXPARTITIONS];	/* actually may be more */
};

/* d_type values: */
#define DTYPE_SMD		1		/* SMD, XSMD */
#define DTYPE_MSCP		2		/* MSCP */
#define DTYPE_DEC		3		/* other DEC (rk, rl) */
#define DTYPE_SCSI		4		/* SCSI */
#define DTYPE_ESDI		5		/* ESDI interface */
#define DTYPE_ST506		6		/* ST506 etc. */
#define DTYPE_FLOPPY		7		/* floppy */

#ifdef DKTYPENAMES
static char *dktypenames[] = {
	"unknown",
	"SMD",
	"MSCP",
	"old DEC",
	"SCSI",
	"ESDI",
	"ST506",
	"floppy",
	0
};
#define DKMAXTYPES	(sizeof(dktypenames) / sizeof(dktypenames[0]) - 1)
#endif

/*
 * Filesystem type and version.
 */
#define FS_UNUSED	0		/* unused */
#define FS_SWAP		1		/* swap */
#define FS_V6		2		/* Sixth Edition */
#define FS_V7		3		/* Seventh Edition */
#define FS_SYSV		4		/* System V */
#define FS_V71K		5		/* V7 with 1K blocks (4.1, 2.9, 2.11) */
#define FS_V8		6		/* Eighth Edition, 4K blocks */
#define FS_BSDFFS	7		/* 4.2BSD fast file system */

#ifdef DKTYPENAMES
static char *fstypenames[] = {
	"unused",
	"swap",
	"Version 6",
	"Version 7",
	"System V",
	"2.11BSD",
	"Eighth Edition",
	"4.2BSD",
	0
};
#define FSMAXTYPES	(sizeof(fstypenames) / sizeof(fstypenames[0]) - 1)
#endif

/* flags shared by various drives: */
#define D_REMOVABLE	0x01		/* removable media */
#define D_ECC		0x02		/* supports ECC */
#define D_BADSECT	0x04		/* supports bad sector forw. */
#define D_RAMDISK	0x08		/* disk emulator */

/*
 * ================================================================
 * On-disk word layout
 * ================================================================
 *
 * The disklabel is stored as big-endian 16-bit words on disk.
 * 32-bit values occupy two consecutive words (high word first).
 * Byte fields (d_type, d_subtype, etc.) are packed two per word
 * in big-endian order (first byte in high 8 bits).
 * Character arrays are packed two bytes per word.
 *
 * Word offsets for a raw uint16_t[] buffer:
 */

/* d_magic: 32-bit at words 0-1 */
#define DL_OFF_MAGIC		0
/* d_type + d_subtype: packed in word 2 */
#define DL_OFF_TYPE		2
/* d_typename[16]: 8 words at 3-10 */
#define DL_OFF_TYPENAME		3
/* d_packname[16]: 8 words at 11-18 */
#define DL_OFF_PACKNAME		11
/* d_secsize: word 19 */
#define DL_OFF_SECSIZE		19
/* d_nsectors: word 20 */
#define DL_OFF_NSECTORS		20
/* d_ntracks: word 21 */
#define DL_OFF_NTRACKS		21
/* d_ncylinders: word 22 */
#define DL_OFF_NCYLINDERS	22
/* d_secpercyl: word 23 */
#define DL_OFF_SECPERCYL	23
/* d_secperunit: 32-bit at words 24-25 */
#define DL_OFF_SECPERUNIT	24
/* d_sparespertrack: word 26 */
#define DL_OFF_SPARESPERTRACK	26
/* d_sparespercyl: word 27 */
#define DL_OFF_SPARESPERCYL	27
/* d_acylinders: word 28 */
#define DL_OFF_ACYLINDERS	28
/* d_rpm: word 29 */
#define DL_OFF_RPM		29
/* d_interleave + d_trackskew: packed in word 30 */
#define DL_OFF_INTERLEAVE	30
/* d_cylskew + d_headswitch: packed in word 31 */
#define DL_OFF_CYLSKEW		31
/* d_trkseek: word 32 */
#define DL_OFF_TRKSEEK		32
/* d_flags: word 33 */
#define DL_OFF_FLAGS		33
/* d_drivedata[5]: 10 words at 34-43 (5 x 32-bit) */
#define DL_OFF_DRIVEDATA	34
/* d_spare[5]: 10 words at 44-53 (5 x 32-bit) */
#define DL_OFF_SPARE		44
/* d_magic2: 32-bit at words 54-55 */
#define DL_OFF_MAGIC2		54
/* d_checksum: word 56 */
#define DL_OFF_CHECKSUM		56
/* d_npartitions: word 57 */
#define DL_OFF_NPARTITIONS	57
/* d_bbsize: word 58 */
#define DL_OFF_BBSIZE		58
/* d_sbsize: word 59 */
#define DL_OFF_SBSIZE		59
/* d_partitions[]: starts at word 60, 6 words each */
#define DL_OFF_PARTITIONS	60
/* Each partition: p_size(2w) p_offset(2w) p_fsize(1w) p_fstype+p_frag(1w) */
#define DL_PART_WORDS		6

/* Total words for header + 8 partitions: 60 + 8*6 = 108 words (216 bytes) */
#define DL_LABEL_WORDS		(DL_OFF_PARTITIONS + MAXPARTITIONS * DL_PART_WORDS)

/*
 * ================================================================
 * Accessor macros for raw uint16_t[] disk buffer
 * ================================================================
 *
 * All read 32-bit values as high-word-first (ND-100 native order).
 */

/* 32-bit read/write */
#define DL_RD32(buf, off) \
	(((uint32_t)(buf)[(off)] << 16) | (uint32_t)(buf)[(off)+1])

#define DL_WR32(buf, off, v) do { \
	(buf)[(off)]   = (uint16_t)((v) >> 16); \
	(buf)[(off)+1] = (uint16_t)((v) & 0xFFFF); \
} while (0)

/* Header fields */
#define DL_MAGIC(buf)		DL_RD32(buf, DL_OFF_MAGIC)
#define DL_TYPE(buf)		((buf)[DL_OFF_TYPE] >> 8)
#define DL_SUBTYPE(buf)		((buf)[DL_OFF_TYPE] & 0xFF)
#define DL_SECSIZE(buf)		((buf)[DL_OFF_SECSIZE])
#define DL_NSECTORS(buf)	((buf)[DL_OFF_NSECTORS])
#define DL_NTRACKS(buf)		((buf)[DL_OFF_NTRACKS])
#define DL_NCYLINDERS(buf)	((buf)[DL_OFF_NCYLINDERS])
#define DL_SECPERCYL(buf)	((buf)[DL_OFF_SECPERCYL])
#define DL_SECPERUNIT(buf)	DL_RD32(buf, DL_OFF_SECPERUNIT)
#define DL_SPARESPERTRACK(buf)	((buf)[DL_OFF_SPARESPERTRACK])
#define DL_SPARESPERCYL(buf)	((buf)[DL_OFF_SPARESPERCYL])
#define DL_ACYLINDERS(buf)	((buf)[DL_OFF_ACYLINDERS])
#define DL_RPM(buf)		((buf)[DL_OFF_RPM])
#define DL_INTERLEAVE(buf)	((buf)[DL_OFF_INTERLEAVE] >> 8)
#define DL_TRACKSKEW(buf)	((buf)[DL_OFF_INTERLEAVE] & 0xFF)
#define DL_CYLSKEW(buf)		((buf)[DL_OFF_CYLSKEW] >> 8)
#define DL_HEADSWITCH(buf)	((buf)[DL_OFF_CYLSKEW] & 0xFF)
#define DL_TRKSEEK(buf)		((buf)[DL_OFF_TRKSEEK])
#define DL_FLAGS(buf)		((buf)[DL_OFF_FLAGS])
#define DL_DRIVEDATA(buf, i)	DL_RD32(buf, DL_OFF_DRIVEDATA + (i)*2)
#define DL_MAGIC2(buf)		DL_RD32(buf, DL_OFF_MAGIC2)
#define DL_CHECKSUM(buf)	((buf)[DL_OFF_CHECKSUM])
#define DL_NPARTITIONS(buf)	((buf)[DL_OFF_NPARTITIONS])
#define DL_BBSIZE(buf)		((buf)[DL_OFF_BBSIZE])
#define DL_SBSIZE(buf)		((buf)[DL_OFF_SBSIZE])

/* Partition fields (i = partition index 0-7) */
#define DL_P_OFF(i)		(DL_OFF_PARTITIONS + (i) * DL_PART_WORDS)
#define DL_P_SIZE(buf, i)	DL_RD32(buf, DL_P_OFF(i))
#define DL_P_OFFSET(buf, i)	DL_RD32(buf, DL_P_OFF(i) + 2)
#define DL_P_FSIZE(buf, i)	((buf)[DL_P_OFF(i) + 4])
#define DL_P_FSTYPE(buf, i)	((buf)[DL_P_OFF(i) + 5] >> 8)
#define DL_P_FRAG(buf, i)	((buf)[DL_P_OFF(i) + 5] & 0xFF)

/* Write macros */
#define DL_SET_MAGIC(buf, v)		DL_WR32(buf, DL_OFF_MAGIC, v)
#define DL_SET_TYPE(buf, t, s)		((buf)[DL_OFF_TYPE] = ((t) << 8) | ((s) & 0xFF))
#define DL_SET_SECSIZE(buf, v)		((buf)[DL_OFF_SECSIZE] = (v))
#define DL_SET_NSECTORS(buf, v)		((buf)[DL_OFF_NSECTORS] = (v))
#define DL_SET_NTRACKS(buf, v)		((buf)[DL_OFF_NTRACKS] = (v))
#define DL_SET_NCYLINDERS(buf, v)	((buf)[DL_OFF_NCYLINDERS] = (v))
#define DL_SET_SECPERCYL(buf, v)	((buf)[DL_OFF_SECPERCYL] = (v))
#define DL_SET_SECPERUNIT(buf, v)	DL_WR32(buf, DL_OFF_SECPERUNIT, v)
#define DL_SET_SPARESPERTRACK(buf, v)	((buf)[DL_OFF_SPARESPERTRACK] = (v))
#define DL_SET_SPARESPERCYL(buf, v)	((buf)[DL_OFF_SPARESPERCYL] = (v))
#define DL_SET_ACYLINDERS(buf, v)	((buf)[DL_OFF_ACYLINDERS] = (v))
#define DL_SET_RPM(buf, v)		((buf)[DL_OFF_RPM] = (v))
#define DL_SET_INTERLEAVE(buf, il, ts)	((buf)[DL_OFF_INTERLEAVE] = ((il) << 8) | ((ts) & 0xFF))
#define DL_SET_CYLSKEW(buf, cs, hs)	((buf)[DL_OFF_CYLSKEW] = ((cs) << 8) | ((hs) & 0xFF))
#define DL_SET_TRKSEEK(buf, v)		((buf)[DL_OFF_TRKSEEK] = (v))
#define DL_SET_FLAGS(buf, v)		((buf)[DL_OFF_FLAGS] = (v))
#define DL_SET_DRIVEDATA(buf, i, v)	DL_WR32(buf, DL_OFF_DRIVEDATA + (i)*2, v)
#define DL_SET_MAGIC2(buf, v)		DL_WR32(buf, DL_OFF_MAGIC2, v)
#define DL_SET_CHECKSUM(buf, v)		((buf)[DL_OFF_CHECKSUM] = (v))
#define DL_SET_NPARTITIONS(buf, v)	((buf)[DL_OFF_NPARTITIONS] = (v))
#define DL_SET_BBSIZE(buf, v)		((buf)[DL_OFF_BBSIZE] = (v))
#define DL_SET_SBSIZE(buf, v)		((buf)[DL_OFF_SBSIZE] = (v))

#define DL_SET_P_SIZE(buf, i, v)	DL_WR32(buf, DL_P_OFF(i), v)
#define DL_SET_P_OFFSET(buf, i, v)	DL_WR32(buf, DL_P_OFF(i) + 2, v)
#define DL_SET_P_FSIZE(buf, i, v)	((buf)[DL_P_OFF(i) + 4] = (v))
#define DL_SET_P_FSTYPE(buf, i, t, f)	((buf)[DL_P_OFF(i) + 5] = ((t) << 8) | ((f) & 0xFF))

/*
 * Pack two ASCII bytes into one word (big-endian: first char in high byte).
 */
#define DL_PACK_CHARS(c0, c1)	(((uint16_t)(c0) << 8) | (uint16_t)(c1))

/*
 * Compute XOR checksum over label words.
 * Covers words 0 through end of partition table.
 */
static inline uint16_t
dl_checksum(const uint16_t *buf, int npartitions)
{
	int nwords, i;
	uint16_t sum;

	nwords = DL_OFF_PARTITIONS + npartitions * DL_PART_WORDS;
	sum = 0;
	for (i = 0; i < nwords; i++)
		sum ^= buf[i];
	return sum;
}

#endif /* _ND_DISKLABEL_H_ */
