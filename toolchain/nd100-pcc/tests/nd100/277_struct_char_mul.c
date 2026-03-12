/* struct char member access with multiply indexing (sizeof > 2) */
struct s3 {
	long val;
	char flag;
};

struct s4 {
	int a;
	int b;
	char c;
};

struct s3 arr3[5];
struct s4 arr4[5];

int test3(int i) { return arr3[i].flag; }
int test4(int i) { return arr4[i].c; }

void set3(int i, char v) { arr3[i].flag = v; }
void set4(int i, char v) { arr4[i].c = v; }

int
main()
{
	int r;

	set3(0, 10);
	set3(1, 20);
	set3(2, 30);
	set4(0, 40);
	set4(3, 50);

	r = test3(0);
	if (r != 10) return 1;
	r = test3(1);
	if (r != 20) return 2;
	r = test3(2);
	if (r != 30) return 3;
	r = test4(0);
	if (r != 40) return 4;
	r = test4(3);
	if (r != 50) return 5;

	return 0;
}
