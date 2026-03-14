/*
 * malloc.c - Simple bump allocator for ND-100
 *
 * Memory layout:
 *   _end (linker symbol) ... heap grows up ... stack grows down ... 0xFE00
 *
 * This is a minimal bump allocator. free() is a no-op.
 * Suitable for programs that allocate but rarely free.
 *
 * All sizes are in bytes but internally we work in words
 * since the ND-100 is word-addressed.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

#include <stddef.h>

extern int end;		/* linker-defined _end (compiler prepends _) */

static int *_heap_ptr;

void *
malloc(size)
	unsigned int size;
{
	int *p;
	unsigned int words;

	/* First call: initialize heap pointer */
	if (_heap_ptr == (int *)0)
		_heap_ptr = &end;

	/* Convert byte size to words, rounding up */
	words = (size + 1) / 2;
	if (words == 0)
		words = 1;

	p = _heap_ptr;
	_heap_ptr += words;

	return (void *)p;
}

void
free(ptr)
	void *ptr;
{
	/* No-op for bump allocator */
}
