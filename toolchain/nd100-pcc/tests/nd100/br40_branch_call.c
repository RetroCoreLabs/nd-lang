int newproc(x) int x; { return x; }
int expand() { return 1; }
int sched() { return 42; }

main() {
    if (newproc(0)) {
        return expand();
    } else
        return sched();
}
