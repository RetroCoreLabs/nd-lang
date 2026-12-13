/*
 * iodevs.h - ND-100 I/O device register lookup
 *
 * The lookup tables in iodevs.c are GENERATED from io-devices.json by
 * gen_iodevs.py.  Each device type declares its register map once (indexed by
 * IOX offset); a base-address table has one row per thumbwheel base.  The
 * lookup resolves base+offset at run time - no per-address duplication.
 */

#ifndef IODEVS_H
#define IODEVS_H

/* One register within a device type, indexed by its IOX offset. */
struct iox_reg {
	const char *regname;    /* register name, or NULL if offset undefined */
	const char *direction;  /* "Read", "Write", or "Write/Read" */
	const char *bits;       /* bit field summary (may be "") */
};

/* A device type = a register map shared by all its thumbwheel bases. */
struct iox_devtype {
	const char *device;             /* device type key, e.g. "smd" */
	int register_count;             /* size of the IOX window / regs[] */
	const struct iox_reg *regs;     /* register map, indexed by offset */
};

/* One thumbwheel base address, pointing at a device type. */
struct iox_base {
	int base;                       /* base IOX address (octal literal) */
	const char *name;               /* instance name, e.g. "SMD1" */
	const struct iox_devtype *dev;  /* register map for this base */
};

/*
 * Result of a lookup.  For a conflicting address, 'device' lists all matching
 * instance names separated by '/', and regname/direction/bits come from the
 * first matching device that defines a register at that offset.
 */
struct iox_device {
	int address;            /* IOX address (octal) */
	const char *device;     /* instance name(s), e.g. "SMD1" or "WIN1/HAWK1" */
	const char *regname;    /* register name */
	const char *direction;  /* "Read", "Write", or "Write/Read" */
	const char *bits;       /* bit field summary */
};

/*
 * Look up an IOX address.  Returns pointer to a static result, or NULL.
 */
const struct iox_device *iox_lookup(int addr);

#endif /* IODEVS_H */
