struct node {
	int val;
	int next;
};

int
get_val(struct node *np)
{
	return np->val;
}

int
main()
{
	struct node n;

	n.val = 42;
	n.next = 0;
	return get_val(&n);
}
