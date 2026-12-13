/*
 * nd100/iox.h - IOX device addresses for ND-100
 *
 * Console terminal I/O device addresses for bare-metal operation.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#ifndef _ND100_IOX_H
#define _ND100_IOX_H

/* Console terminal device addresses (octal) */
#define IOX_TTY_READ		0300	/* read char from terminal */
#define IOX_TTY_RDSTAT		0302	/* read input status */
#define IOX_TTY_WRITE		0305	/* write char to terminal */
#define IOX_TTY_WRSTAT		0306	/* read output status */

/* Status register bit masks */
#define IOX_STAT_READY		0010	/* bit 3: device ready */

#endif /* _ND100_IOX_H */
