
struct node {
	int val;
	int next;
};

int
sum_list(struct node *pool, int head)
{
	int sum, cur;

	sum = 0;
	cur = head;
	while (cur != -1) {
		sum += pool[cur].val;
		cur = pool[cur].next;
	}
	return sum;
}

int
main()
{
	struct node pool[4];

	pool[0].val = 10;
	pool[0].next = 1;
	pool[1].val = 20;
	pool[1].next = 2;
	pool[2].val = 30;
	pool[2].next = 3;
	pool[3].val = 40;
	pool[3].next = -1;
	return sum_list(pool, 0);
}
