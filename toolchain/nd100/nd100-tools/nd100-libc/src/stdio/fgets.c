/*
 * fgets.c - Read line from stream (bare-metal stub)
 *
 * On bare metal, the stream argument is ignored.
 * All input comes from the console terminal.
 * Reads up to n-1 characters or until newline.
 * The newline is stored in the buffer.
 * Always null-terminates.
 *
 * Returns s on success, 0 (NULL) on EOF or error.
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

int getchar();

char *
fgets(s, n, stream)
	char *s;
	int n;
	int *stream;
{
	int c;
	int i;

	if (n <= 0)
		return 0;

	i = 0;
	while (i < n - 1) {
		c = getchar();
		if (c < 0) {
			if (i == 0)
				return 0;
			break;
		}
		s[i] = c;
		i++;
		if (c == '\n')
			break;
	}
	s[i] = '\0';
	return s;
}
