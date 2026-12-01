#include "(LANE2)500-STDIO:H"
main()
{
    FILE *f;
    int c, n;
    f = fopen("FSD", "w");
    printf("W %d\n", f != 0);
    fprintf(f, "LINE %d\n", 42);
    fputs("TWO\n", f);
    printf("FILENO %d\n", fileno(stdout));
    fclose(f);
    f = fopen("FSD", "r");
    printf("R %d\n", f != 0);
    n = 0;
    while ((c = getc(f)) != EOF) n++;
    printf("N %d EOF %d ERR %d\n", n, feof(f) != 0, ferror(f) != 0);
    fclose(f);
    printf("SIZE %d FLAGOFF %d\n", sizeof(FILE), (char *)&stdout->_flag - (char *)stdout);
    putchar(80);
    putchar(10);
    fprintf(stdout, "END\n");
}
