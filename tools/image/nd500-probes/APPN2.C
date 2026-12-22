/* APPN2 - application lane, 2026-12-22: NC-A06 (ND-500). Writes two numbers to APPN2D:DATA, reads them back,
   reads a line from the terminal, prints a sum, a product and a quotient with formats. No #include:
   K&R declarations only, so the same source compiles without the header files. Compared whole on
   lane 2 and sintranx (test-system-layout plan page). */
main()
{
    char *f;
    char *fopen();
    char line[40];
    int a, b, c;
    f = fopen("APPN2D:DATA", "w");
    fprintf(f, "%d %d\n", 12, 34);
    fclose(f);
    f = fopen("APPN2D:DATA", "r");
    fscanf(f, "%d %d", &a, &b);
    fclose(f);
    printf("NAME?\n");
    gets(line);
    c = a * b + 7;
    printf("A=%4d B=%4d S=%5d C=%6d Q=%10.4f\n", a, b, a + b, c, c / 3.0);
    printf("N=[%s]\n", line);
}
