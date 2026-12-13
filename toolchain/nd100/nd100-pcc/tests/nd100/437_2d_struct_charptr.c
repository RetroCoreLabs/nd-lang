/* Bug 043: 2D array struct charptr COLORMAP.
 * From tbl/t5.c: table[nlin][icol].col assignment.
 * Tests 2D indexing with charptr struct members.
 */
struct colstr { char *col; char *rcol; };
struct colstr table[4][4];

char *strs[4];

fill_table()
{
	int i, j;
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 4; j++) {
			table[i][j].col = strs[j];
			table[i][j].rcol = (char *)0;
		}
	}
}

main()
{
	char *p;
	p = "test";

	strs[0] = p;
	strs[1] = p;
	strs[2] = p;
	strs[3] = p;

	fill_table();

	if (table[0][0].col != p) return 1;
	if (table[2][3].col != p) return 2;
	if (table[1][1].rcol != (char *)0) return 3;
	return 0;
}
