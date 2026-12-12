/* @(#)NDIX 1.1 temp.c 3.1  (86/02/11) */

#include <string.h>
#include <stdio.h>
#include <unistd.h>

char *mktemp(char *template);

maketemp(tname, s)
char *tname, *s;
/* make temp filename from s and terminal number */
{
	char template[100];
	sprintf(template,"/tmp/%sXXXXXX", s);
	strcpy(tname, mktemp(template));
}
