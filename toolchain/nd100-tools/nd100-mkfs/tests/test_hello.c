/*
 * test_hello.c - Test payload for SMD boot
 *
 * Simple program that prints a message and halts.
 * Linked at address 04000 and loaded by the boot block.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */
int puts();

int
main()
{
	puts("Hello from SMD boot!");
	return 0;
}
