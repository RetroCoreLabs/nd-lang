
#include <stdio.h>

static
f (i,j) int i,j;
{
  printf ("i = %d  -->  j = %d\n", i, j);
}

main ()
{
 int i;
 printf ("--- Test Example ---\n\n");
 i = 0;
 do
  { f (i, i*i);
   i++;
  }
 while (i < 16);
}
