/*
 * assert.c - Assertion failure handler
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

int puts();
void abort();

void
__assert_fail(expr, file, line)
	char *expr;
	char *file;
	int line;
{
	puts("assert failed: ");
	puts(expr);
	puts(" at ");
	puts(file);
	abort();
}
