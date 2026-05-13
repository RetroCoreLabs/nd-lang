/* sizeof audit: struct types
 * ND-100 aligns everything to word boundary (ALCHAR=16).
 * sizeof(struct) in bytes.
 */
struct s_int {
	int a;
};

struct s_long {
	long b;
};

struct s_mixed {
	int a;
	long b;
	int c;
};

struct s_charfield {
	int a;
	char c;
	int b;
};

struct s_chararray {
	int a;
	char name[12];
	int b;
};

struct s_charptr {
	int x;
	char *cp;
	int y;
};

struct s_nested {
	int a;
	struct s_int inner;
	int b;
};

int
main()
{
	/* single-field structs */
	if (sizeof(struct s_int) != 2) return 1;      /* 1 word = 2 bytes */
	if (sizeof(struct s_long) != 4) return 2;     /* 2 words = 4 bytes */

	/* mixed int+long+int: 1+2+1 = 4 words = 8 bytes */
	if (sizeof(struct s_mixed) != 8) return 3;

	/* char field: int(1w) + char(1w, padded to word) + int(1w) = 3w = 6 bytes */
	if (sizeof(struct s_charfield) != 6) return 4;

	/* char array: int(1w) + char[12](12w) + int(1w) = 14w = 28 bytes */
	if (sizeof(struct s_chararray) != 28) return 5;

	/* charptr field: int(1w) + char*(2w) + int(1w) = 4w = 8 bytes */
	if (sizeof(struct s_charptr) != 8) return 6;

	/* nested: int(1w) + s_int(1w) + int(1w) = 3w = 6 bytes */
	if (sizeof(struct s_nested) != 6) return 7;

	return 0;
}
