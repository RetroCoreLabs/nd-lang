/*
 * menu_test.c - Interactive menu system for ND-100
 *
 * A stress test for the PCC compiler and ND-100 toolchain.
 * Exercises: many string literals, deep call chains, nested
 * control flow, arrays, char manipulation, arithmetic.
 *
 * Compile: cpp menu_test.c | ccom -xuchar | cc2 > menu_test.s
 * Assemble: as -u -o menu_test.o menu_test.s
 * Link: nd100-tools/nd100-ld/nd100-ld -o menu_test.out (CRT objects) menu_test.o -lc
 * Run: nd100x -b aout -i menu_test.out < menu_test.input
 *
 * Expected exit code: 21 (with provided input sequence)
 */

extern int printf();
extern int putchar();
extern int getchar();
extern int puts();
extern int strlen();
extern int strcpy();

int total_ops;
int verbose;
int last_result;

int read_digit(void);
void print_sep(void);
void show_cpu(void);
void show_cpu_regs(void);
void show_memory(void);
void show_mem_ptrs(void);
void show_arch(void);
void show_arch_branch(void);
void show_arch_mem(void);
void system_menu(void);
void do_add(void);
void do_sub(void);
void do_mul(void);
void do_div(void);
void do_mod(void);
void do_factorial(void);
void calc_menu(void);
void do_strlen_test(void);
void do_toupper_test(void);
void do_reverse_test(void);
void string_menu(void);
void do_fill(void);
void do_sort(void);
void do_search(void);
void array_menu(void);
void do_fibonacci(void);
void do_primes(void);
void do_triangular(void);
void do_power(void);
void game_menu(void);
void toggle_verbose(void);
void show_settings(void);
void settings_menu(void);
void main_menu(void);


int
read_digit(void)
{
	int c;

	c = getchar();
	if (c < 0)
		return -1;
	c = c & 127;
	while (c == 10 || c == 13 || c == 32) {
		c = getchar();
		if (c < 0)
			return -1;
		c = c & 127;
	}
	return c - 48;
}


void
print_sep(void)
{
	puts("================================");
}


void
show_cpu_regs(void)
{
	puts("Register pairs:");
	puts("  AD - 32-bit arithmetic (long)");
	puts("  TX - Byte pointer (char *)");
	puts("Addressing modes:");
	puts("  Direct, Indirect, Indexed");
	puts("  B-relative (stack frame)");
	puts("  X-relative (array index)");
	puts("Instructions: ~128 base opcodes");
	puts("Privilege levels: User, Privileged");
	puts("Interrupt levels: 16 priority levels");
}


void
show_cpu(void)
{
	print_sep();
	puts("  ND-100 CPU Information");
	print_sep();
	puts("Processor: Norsk Data ND-100");
	puts("Word size: 16 bits");
	puts("Address space: 64K words (128KB)");
	puts("Registers: A, D, T, X (general)");
	puts("           B (base), L (link)");
	puts("           S (status), P (program counter)");
	show_cpu_regs();
	print_sep();
	total_ops = total_ops + 1;
}


void
show_mem_ptrs(void)
{
	puts("Total addressable: 64K words");
	puts("Char pointers: 2 words (T=addr, X=byte)");
	puts("Int pointers: 1 word (word address)");
	puts("Long values: 2 words (MSW at low addr)");
	puts("Stack: grows downward from top of RAM");
	puts("Frame: B-relative, 64-word fixed size");
}


void
show_memory(void)
{
	print_sep();
	puts("  Memory Layout");
	print_sep();
	puts("0x0000-0x00FF : Interrupt vectors");
	puts("0x0100-0x7FFF : Program code and data");
	puts("0x8000-0xFBFF : Available RAM");
	puts("0xFC00-0xFDFF : Stack area");
	puts("0xFE00-0xFEFF : I/O page");
	puts("0xFF00-0xFFFF : Boot ROM / shadow");
	puts("");
	show_mem_ptrs();
	print_sep();
	total_ops = total_ops + 1;
}


void
show_arch_branch(void)
{
	puts("Branch/Skip:");
	puts("  JMP  - Unconditional jump");
	puts("  JPL  - Jump and link (call)");
	puts("  SKP  - Skip on condition");
	puts("  BSKP - Byte skip");
	puts("");
	puts("Conditions: EQL UEQ GRE LST MGRE MLST");
}


void
show_arch_mem(void)
{
	puts("Memory Transfer:");
	puts("  LDA/STA - Load/Store A");
	puts("  LDD/STD - Load/Store double (AD)");
	puts("  LDT/STT - Load/Store T");
	puts("  LDX/STX - Load/Store X");
	puts("  LBYT/SBYT - Load/Store byte via TX");
}


void
show_arch(void)
{
	print_sep();
	puts("  Architecture Details");
	print_sep();
	puts("ALU Operations:");
	puts("  RADD - Register add");
	puts("  RSUB - Register subtract");
	puts("  RMPY - Register multiply");
	puts("  MPY  - Memory multiply");
	puts("  SAA  - Set A to constant");
	puts("  AAA  - Add constant to A");
	puts("  SHA  - Shift A (arithmetic)");
	puts("  RORA - Register OR");
	puts("  REXO - Register XOR");
	puts("");
	show_arch_branch();
	puts("");
	show_arch_mem();
	print_sep();
	total_ops = total_ops + 1;
}


void
system_menu(void)
{
	int ch;

	while (1) {
		puts("");
		puts("--- System Information ---");
		puts("1. CPU Information");
		puts("2. Memory Layout");
		puts("3. Architecture Details");
		puts("0. Back");
		printf("> ");
		ch = read_digit();
		if (ch <= 0)
			return;
		if (ch == 1)
			show_cpu();
		else if (ch == 2)
			show_memory();
		else if (ch == 3)
			show_arch();
		else
			puts("  Invalid choice.");
	}
}


void
do_add(void)
{
	int a, b, r;

	printf("  a? ");
	a = read_digit();
	if (a < 0) return;
	printf("  b? ");
	b = read_digit();
	if (b < 0) return;
	r = a + b;
	printf("  %d + %d = %d\n", a, b, r);
	last_result = r;
	total_ops = total_ops + 1;
}


void
do_sub(void)
{
	int a, b, r;

	printf("  a? ");
	a = read_digit();
	if (a < 0) return;
	printf("  b? ");
	b = read_digit();
	if (b < 0) return;
	r = a - b;
	printf("  %d - %d = %d\n", a, b, r);
	last_result = r;
	total_ops = total_ops + 1;
}


void
do_mul(void)
{
	int a, b, r;

	printf("  a? ");
	a = read_digit();
	if (a < 0) return;
	printf("  b? ");
	b = read_digit();
	if (b < 0) return;
	r = a * b;
	printf("  %d * %d = %d\n", a, b, r);
	last_result = r;
	total_ops = total_ops + 1;
}


void
do_div(void)
{
	int a, b, r;

	printf("  a? ");
	a = read_digit();
	if (a < 0) return;
	printf("  b? ");
	b = read_digit();
	if (b <= 0) {
		puts("  Error: invalid divisor");
		return;
	}
	r = a / b;
	printf("  %d / %d = %d\n", a, b, r);
	last_result = r;
	total_ops = total_ops + 1;
}


void
do_mod(void)
{
	int a, b, r;

	printf("  a? ");
	a = read_digit();
	if (a < 0) return;
	printf("  b? ");
	b = read_digit();
	if (b <= 0) {
		puts("  Error: invalid divisor");
		return;
	}
	r = a % b;
	printf("  %d mod %d = %d\n", a, b, r);
	last_result = r;
	total_ops = total_ops + 1;
}


void
do_factorial(void)
{
	int n, i, r;

	printf("  n? ");
	n = read_digit();
	if (n < 0) return;
	if (n > 7) {
		puts("  Max input is 7 (overflow)");
		n = 7;
	}
	r = 1;
	i = 2;
	while (i <= n) {
		r = r * i;
		i = i + 1;
	}
	printf("  %d! = %d\n", n, r);
	last_result = r;
	total_ops = total_ops + 1;
}


void
calc_menu(void)
{
	int ch;

	while (1) {
		puts("");
		puts("--- Calculator ---");
		puts("1. Add       (a + b)");
		puts("2. Subtract  (a - b)");
		puts("3. Multiply  (a * b)");
		puts("4. Divide    (a / b)");
		puts("5. Modulo    (a mod b)");
		puts("6. Factorial (n!)");
		puts("0. Back");
		printf("> ");
		ch = read_digit();
		if (ch <= 0)
			return;
		switch (ch) {
		case 1:
			do_add();
			break;
		case 2:
			do_sub();
			break;
		case 3:
			do_mul();
			break;
		case 4:
			do_div();
			break;
		case 5:
			do_mod();
			break;
		case 6:
			do_factorial();
			break;
		default:
			puts("  Invalid choice.");
			break;
		}
	}
}


void
do_strlen_test(void)
{
	int len;

	len = strlen("Norsk Data ND-100");
	printf("  strlen(\"Norsk Data ND-100\") = %d\n", len);
	if (verbose)
		puts("  (expected: 17)");
	total_ops = total_ops + 1;
}


void
do_toupper_test(void)
{
	char buf[20];
	int i, c;

	strcpy(buf, "hello nd-100");
	i = 0;
	while (buf[i] != 0) {
		c = buf[i];
		if (c >= 97 && c <= 122)
			buf[i] = c - 32;
		i = i + 1;
	}
	printf("  toupper: %s\n", buf);
	if (verbose)
		puts("  (expected: HELLO ND-100)");
	total_ops = total_ops + 1;
}


void
do_reverse_test(void)
{
	char buf[20];
	int i, j, len;
	int tmp;

	strcpy(buf, "ABCDEFGH");
	len = strlen(buf);
	i = 0;
	j = len - 1;
	while (i < j) {
		tmp = buf[i];
		buf[i] = buf[j];
		buf[j] = tmp;
		i = i + 1;
		j = j - 1;
	}
	printf("  reverse: %s\n", buf);
	if (verbose)
		puts("  (expected: HGFEDCBA)");
	total_ops = total_ops + 1;
}


void
string_menu(void)
{
	int ch;

	while (1) {
		puts("");
		puts("--- String Tools ---");
		puts("1. String Length");
		puts("2. To Uppercase");
		puts("3. Reverse String");
		puts("0. Back");
		printf("> ");
		ch = read_digit();
		if (ch <= 0)
			return;
		if (ch == 1)
			do_strlen_test();
		else if (ch == 2)
			do_toupper_test();
		else if (ch == 3)
			do_reverse_test();
		else
			puts("  Invalid choice.");
	}
}


void
do_fill(void)
{
	int arr[8];
	int i, sum;

	i = 0;
	while (i < 8) {
		arr[i] = (i + 1) * 3;
		i = i + 1;
	}
	sum = 0;
	i = 0;
	while (i < 8) {
		sum = sum + arr[i];
		i = i + 1;
	}
	printf("  Fill: 3,6,9,...,24  sum = %d\n", sum);
	if (verbose)
		puts("  (expected: 108)");
	total_ops = total_ops + 1;
}


void
do_sort(void)
{
	int arr[8];
	int i, j, tmp;

	arr[0] = 7;
	arr[1] = 3;
	arr[2] = 9;
	arr[3] = 1;
	arr[4] = 5;
	arr[5] = 8;
	arr[6] = 2;
	arr[7] = 6;

	i = 0;
	while (i < 7) {
		j = 0;
		while (j < 7 - i) {
			if (arr[j] > arr[j + 1]) {
				tmp = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = tmp;
			}
			j = j + 1;
		}
		i = i + 1;
	}

	puts("  Sorted: ");
	i = 0;
	while (i < 8) {
		printf("  [%d] = %d\n", i, arr[i]);
		i = i + 1;
	}
	total_ops = total_ops + 1;
}


void
do_search(void)
{
	int arr[8];
	int i, target, found;

	arr[0] = 10;
	arr[1] = 25;
	arr[2] = 33;
	arr[3] = 42;
	arr[4] = 55;
	arr[5] = 67;
	arr[6] = 78;
	arr[7] = 99;
	target = 42;
	found = -1;

	i = 0;
	while (i < 8) {
		if (arr[i] == target) {
			found = i;
			i = 8;
		}
		i = i + 1;
	}

	if (found >= 0)
		printf("  Found %d at index %d\n", target, found);
	else
		printf("  %d not found\n", target);
	total_ops = total_ops + 1;
}


void
array_menu(void)
{
	int ch;

	while (1) {
		puts("");
		puts("--- Array Tests ---");
		puts("1. Fill and Sum");
		puts("2. Bubble Sort");
		puts("3. Linear Search");
		puts("0. Back");
		printf("> ");
		ch = read_digit();
		if (ch <= 0)
			return;
		switch (ch) {
		case 1:
			do_fill();
			break;
		case 2:
			do_sort();
			break;
		case 3:
			do_search();
			break;
		default:
			puts("  Invalid choice.");
			break;
		}
	}
}


void
do_fibonacci(void)
{
	int n, i, a, b, tmp;

	printf("  n? ");
	n = read_digit();
	if (n < 0) return;
	if (n == 0) {
		puts("  fib(0) = 0");
		total_ops = total_ops + 1;
		return;
	}
	a = 0;
	b = 1;
	i = 1;
	while (i < n) {
		tmp = a + b;
		a = b;
		b = tmp;
		i = i + 1;
	}
	printf("  fib(%d) = %d\n", n, b);
	last_result = b;
	total_ops = total_ops + 1;
}


void
do_primes(void)
{
	int n, i, j, is_prime, count;

	printf("  max? ");
	n = read_digit();
	if (n < 2) {
		puts("  No primes below 2");
		total_ops = total_ops + 1;
		return;
	}
	puts("  Primes:");
	count = 0;
	i = 2;
	while (i <= n) {
		is_prime = 1;
		j = 2;
		while (j * j <= i) {
			if (i % j == 0) {
				is_prime = 0;
				j = i;
			}
			j = j + 1;
		}
		if (is_prime) {
			printf("    %d\n", i);
			count = count + 1;
		}
		i = i + 1;
	}
	printf("  Found %d primes\n", count);
	total_ops = total_ops + 1;
}


void
do_triangular(void)
{
	int n, i, sum;

	printf("  n? ");
	n = read_digit();
	if (n < 0) return;
	sum = 0;
	i = 1;
	while (i <= n) {
		sum = sum + i;
		i = i + 1;
	}
	printf("  T(%d) = %d\n", n, sum);
	if (verbose)
		printf("  (formula: %d * %d / 2 = %d)\n",
		    n, n + 1, n * (n + 1) / 2);
	last_result = sum;
	total_ops = total_ops + 1;
}


void
do_power(void)
{
	int base, exp, result, i;

	printf("  base? ");
	base = read_digit();
	if (base < 0) return;
	printf("  exp? ");
	exp = read_digit();
	if (exp < 0) return;
	result = 1;
	i = 0;
	while (i < exp) {
		result = result * base;
		i = i + 1;
	}
	printf("  %d ^ %d = %d\n", base, exp, result);
	last_result = result;
	total_ops = total_ops + 1;
}


void
game_menu(void)
{
	int ch;

	while (1) {
		puts("");
		puts("--- Number Games ---");
		puts("1. Fibonacci");
		puts("2. Find Primes");
		puts("3. Triangular Number");
		puts("4. Power (a^b)");
		puts("0. Back");
		printf("> ");
		ch = read_digit();
		if (ch <= 0)
			return;
		switch (ch) {
		case 1:
			do_fibonacci();
			break;
		case 2:
			do_primes();
			break;
		case 3:
			do_triangular();
			break;
		case 4:
			do_power();
			break;
		default:
			puts("  Invalid choice.");
			break;
		}
	}
}


void
toggle_verbose(void)
{
	if (verbose) {
		verbose = 0;
		puts("  Verbose mode: OFF");
	} else {
		verbose = 1;
		puts("  Verbose mode: ON");
	}
	total_ops = total_ops + 1;
}


void
show_settings(void)
{
	print_sep();
	puts("  Current Settings");
	print_sep();
	if (verbose)
		puts("  Verbose: ON");
	else
		puts("  Verbose: OFF");
	printf("  Total operations: %d\n", total_ops);
	printf("  Last result: %d\n", last_result);
	print_sep();
	total_ops = total_ops + 1;
}


void
settings_menu(void)
{
	int ch;

	while (1) {
		puts("");
		puts("--- Settings ---");
		puts("1. Toggle Verbose");
		puts("2. Show Settings");
		puts("0. Back");
		printf("> ");
		ch = read_digit();
		if (ch <= 0)
			return;
		if (ch == 1)
			toggle_verbose();
		else if (ch == 2)
			show_settings();
		else
			puts("  Invalid choice.");
	}
}


void
main_menu(void)
{
	int ch;

	while (1) {
		puts("");
		print_sep();
		puts("  ND-100 SYSTEM MENU");
		print_sep();
		puts("1. System Information");
		puts("2. Calculator");
		puts("3. String Tools");
		puts("4. Array Tests");
		puts("5. Number Games");
		puts("6. Settings");
		puts("0. Exit");
		print_sep();
		printf("> ");
		ch = read_digit();
		if (ch <= 0) {
			puts("");
			puts("Goodbye!");
			printf("Operations completed: %d\n", total_ops);
			return;
		}
		switch (ch) {
		case 1:
			system_menu();
			break;
		case 2:
			calc_menu();
			break;
		case 3:
			string_menu();
			break;
		case 4:
			array_menu();
			break;
		case 5:
			game_menu();
			break;
		case 6:
			settings_menu();
			break;
		default:
			puts("  Invalid choice.");
			break;
		}
	}
}


int
main()
{
	total_ops = 0;
	verbose = 0;
	last_result = 0;

	puts("ND-100 Menu System v1.0");
	puts("Loading...");

	main_menu();

	return total_ops;
}
