/* Test struct pointer return - pass through param */
struct node { int val; };
struct node *identity(p)
struct node *p;
{ return p; }
struct node g;
int main() { g.val = 7; return identity(&g)->val == 7 ? 0 : 1; }
