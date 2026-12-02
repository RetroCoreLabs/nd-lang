#include <stdio.h>
main()
{
#ifdef ND500
    printf("ND500\n");
#endif
#ifdef ND100
    printf("ND100\n");
#endif
    printf("BUFSIZ %d NFILE %d SIZE %d\n", BUFSIZ, _NFILE, sizeof(FILE));
}
