/*
 * fputs.c - Write string to stream (bare-metal stub)
 *
 * On bare metal, the stream argument is ignored.
 * All output goes to the console terminal.
 * Unlike puts(), fputs() does NOT append a newline.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

int putchar();

int
fputs(s, stream)
	char *s;
	int *stream;
{
	while (*s)
		putchar(*s++);
	return 0;
}
