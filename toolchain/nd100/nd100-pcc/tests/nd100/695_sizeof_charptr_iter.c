/* sizeof audit: char* iteration matches sizeof count
 * Verify that iterating with char* over sizeof(buf) bytes
 * touches exactly the right number of bytes.
 */
int words[10];

int
main()
{
	char *p;
	int count;
	int i;

	/* Fill 10 words with pattern */
	i = 0;
	while (i < 10) {
		words[i] = 0x4141;
		i++;
	}

	/* sizeof(words) = 10 * 2 = 20 bytes */
	if (sizeof(words) != 20) return 1;

	/* Iterate with char* for sizeof(words) bytes */
	p = (char *)words;
	count = 0;
	while (count < sizeof(words)) {
		*p = 0;
		p++;
		count++;
	}

	/* count must equal sizeof */
	if (count != 20) return 2;

	/* All words must be zero */
	i = 0;
	while (i < 10) {
		if (words[i] != 0) return 3;
		i++;
	}

	return 0;
}
