/*
 * demo.c - ND-100 libc demonstration program
 *
 * Exercises the major libc functions for bare-metal execution
 * on the nd100x emulator. Covers: console I/O, string operations,
 * memory operations, formatted output, number conversion, character
 * classification, math utilities, and dynamic allocation.
 *
 * Build and run:
 *   cd nd100-libc && make run-sample SAMPLE=samples/demo
 *
 * Copyright (c) 2026, Ronny Hansen
 * BSD 3-Clause License. See LICENSE.
 */

int puts();
int printf();
int sprintf();
int putchar();
unsigned int strlen();
char *strcpy();
char *strncpy();
int strcmp();
int strncmp();
char *strcat();
char *strncat();
char *strchr();
char *strrchr();
void *memset();
void *memcpy();
void *memmove();
int memcmp();
int atoi();
char *itoa();
int abs();
int div_quot();
int div_rem();
int rand();
void srand();
int toupper();
int tolower();
char *malloc();

/* ctype lookup table and flags */
extern char _ctype[];
#define _CT_U	0001
#define _CT_L	0002
#define _CT_D	0004
#define _CT_S	0010

static int pass;
static int fail;

static void
check(name, cond)
	char *name;
	int cond;
{
	if (cond) {
		printf("  [PASS] %s\n", name);
		pass++;
	} else {
		printf("  [FAIL] %s\n", name);
		fail++;
	}
}

static void
banner(title)
	char *title;
{
	puts("");
	printf("--- %s ---\n", title);
}

/*
 * String functions: strlen, strcpy, strncpy, strcmp, strncmp,
 * strcat, strncat, strchr, strrchr
 */
static void
demo_strings()
{
	char buf[32];
	char *p;

	banner("String Operations");

	/* strlen */
	check("strlen empty", strlen("") == 0);
	check("strlen hello", strlen("Hello") == 5);

	/* strcpy + strcmp */
	strcpy(buf, "ND-100");
	check("strcpy/strcmp", strcmp(buf, "ND-100") == 0);

	/* strncpy */
	strncpy(buf, "ABCDEF", 3);
	check("strncpy partial", buf[0] == 'A' && buf[1] == 'B' && buf[2] == 'C');

	/* strcmp ordering */
	check("strcmp less", strcmp("abc", "abd") < 0);
	check("strcmp greater", strcmp("abd", "abc") > 0);
	check("strcmp equal", strcmp("test", "test") == 0);

	/* strncmp */
	check("strncmp prefix", strncmp("hello", "help", 3) == 0);
	check("strncmp diff", strncmp("hello", "help", 4) != 0);

	/* strcat */
	strcpy(buf, "Norsk");
	strcat(buf, " Data");
	check("strcat", strcmp(buf, "Norsk Data") == 0);

	/* strncat */
	strcpy(buf, "Hi");
	strncat(buf, " World!", 4);
	check("strncat", strcmp(buf, "Hi Wor") == 0);

	/* strchr */
	p = strchr("bare-metal", '-');
	check("strchr found", p != 0 && *p == '-');
	check("strchr null", strchr("abc", 'z') == 0);

	/* strrchr */
	p = strrchr("a.b.c", '.');
	check("strrchr last", p != 0 && *(p + 1) == 'c');
}

/*
 * Memory functions: memset, memcpy, memmove, memcmp
 */
static void
demo_memory()
{
	char src[16];
	char dst[16];

	banner("Memory Operations");

	/* memset */
	memset(dst, '*', 6);
	dst[6] = '\0';
	check("memset fill", strcmp(dst, "******") == 0);

	/* memcpy */
	strcpy(src, "COPY ME");
	memcpy(dst, src, 8);
	check("memcpy", strcmp(dst, "COPY ME") == 0);

	/* memcmp */
	check("memcmp equal", memcmp("abc", "abc", 3) == 0);
	check("memcmp diff", memcmp("abc", "abd", 3) < 0);

	/* memmove - overlapping copy */
	strcpy(dst, "ABCDEF");
	memmove(dst + 2, dst, 4);
	check("memmove overlap",
		dst[0] == 'A' && dst[2] == 'A' && dst[4] == 'C');
}

/*
 * Printf and sprintf: format specifiers %d %u %x %o %s %c %%
 */
static void
demo_printf()
{
	char buf[32];
	int n;

	banner("Formatted Output");

	/* printf demos (visual check) */
	printf("  decimal:     %d\n", 12345);
	printf("  negative:    %d\n", -42);
	/* NB: literal 65535 is long in K&R C (>INT_MAX), use variable */
	{
		unsigned int umax;
		umax = 65535;
		printf("  unsigned:    %u\n", umax);
	}
	printf("  hex:         %x\n", 255);
	printf("  octal:       %o\n", 255);
	printf("  string:      %s\n", "hello");
	printf("  char:        %c\n", 'Z');
	printf("  zero-padded: %04x\n", 42);
	printf("  width:       %6d\n", 99);
	printf("  percent:     100%%\n");

	/* sprintf verification */
	sprintf(buf, "%d", -123);
	check("sprintf decimal", strcmp(buf, "-123") == 0);

	sprintf(buf, "%x", 4095);
	check("sprintf hex", strcmp(buf, "fff") == 0);

	sprintf(buf, "v%d.%d", 2, 11);
	check("sprintf mixed", strcmp(buf, "v2.11") == 0);

	n = sprintf(buf, "test");
	check("sprintf retval", n == 4);
}

/*
 * Number conversion: atoi, itoa, abs, div
 */
static void
demo_math()
{
	char buf[20];

	banner("Number Conversion & Math");

	/* atoi */
	check("atoi positive", atoi("42") == 42);
	check("atoi negative", atoi("-7") == -7);
	check("atoi spaces", atoi("  123") == 123);

	/* itoa */
	itoa(255, buf, 16);
	check("itoa hex", strcmp(buf, "ff") == 0);
	itoa(-42, buf, 10);
	check("itoa negative", strcmp(buf, "-42") == 0);
	itoa(7, buf, 2);
	check("itoa binary", strcmp(buf, "111") == 0);

	/* abs */
	check("abs positive", abs(5) == 5);
	check("abs negative", abs(-5) == 5);
	check("abs zero", abs(0) == 0);

	/* division */
	check("div_quot", div_quot(17, 5) == 3);
	check("div_rem", div_rem(17, 5) == 2);
	check("div_quot neg", div_quot(-10, 3) == -3);
	check("div_rem neg", div_rem(-10, 3) == -1);
}

/*
 * Character classification: toupper, tolower, ctype table
 */
static void
demo_ctype()
{
	banner("Character Classification");

	/* toupper / tolower */
	check("toupper a->A", toupper('a') == 'A');
	check("toupper Z->Z", toupper('Z') == 'Z');
	check("tolower A->a", tolower('A') == 'a');
	check("tolower z->z", tolower('z') == 'z');
	check("toupper digit", toupper('5') == '5');

	/* ctype table lookups */
	check("isdigit 7", (_ctype['7'] & _CT_D) != 0);
	check("isupper B", (_ctype['B'] & _CT_U) != 0);
	check("islower b", (_ctype['b'] & _CT_L) != 0);
	check("isspace sp", (_ctype[' '] & _CT_S) != 0);
	check("not digit A", (_ctype['A'] & _CT_D) == 0);
}

/*
 * Random number generator
 */
static void
demo_rand()
{
	int r1;
	int r2;
	int r3;
	int ok_flag;

	banner("Random Numbers");

	srand(12345);
	r1 = rand();
	r2 = rand();
	r3 = rand();

	/* basic checks: in range and not all same */
	ok_flag = (r1 >= 0 && r1 <= 32767);
	check("rand range", ok_flag);
	check("rand varies", r1 != r2 || r2 != r3);

	printf("  samples: %d, %d, %d\n", r1, r2, r3);

	/* reproducibility */
	srand(12345);
	check("srand repeat", rand() == r1);
}

/*
 * Dynamic memory allocation (bump allocator)
 */
static void
demo_malloc()
{
	char *p1;
	char *p2;

	banner("Memory Allocation");

	p1 = malloc(10);
	check("malloc non-null", p1 != 0);

	/* write to allocated memory */
	strcpy(p1, "alloc");
	check("malloc usable", strcmp(p1, "alloc") == 0);

	/* second allocation should be at higher address */
	p2 = malloc(10);
	check("malloc grows", p2 > p1);

	/* char* is 32-bit on ND-100, can't use %o directly */
	printf("  p1=%o p2=%o\n", (int)p1, (int)p2);
}

int
main()
{
	puts("================================");
	puts("  ND-100 libc Demo");
	puts("  Bare-metal on nd100x emulator");
	puts("================================");

	pass = 0;
	fail = 0;

	demo_strings();
	demo_memory();
	demo_printf();
	demo_math();
	demo_ctype();
	demo_rand();
	demo_malloc();

	puts("");
	puts("================================");
	printf("  Results: %d passed, %d failed\n", pass, fail);
	puts("================================");

	return 0;
}
