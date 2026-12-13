struct ttychars {
	char tc_erase;
	char tc_kill;
	char tc_intrc;
	char tc_quitc;
	char tc_startc;
	char tc_stopc;
	char tc_eofc;
	char tc_brkc;
};

struct ttychars ttydefaults = {
	127, 21, 3, 28, 17, 19, 4, 0
};

void ttychars(tp) struct ttychars *tp; { *tp = ttydefaults; }

int
main()
{
	struct ttychars tp;

	ttychars(&tp);
	if (tp.tc_erase != 127) return 1;
	if (tp.tc_kill != 21) return 2;
	if (tp.tc_intrc != 3) return 3;
	if (tp.tc_quitc != 28) return 4;
	if (tp.tc_startc != 17) return 5;
	if (tp.tc_stopc != 19) return 6;
	if (tp.tc_eofc != 4) return 7;
	if (tp.tc_brkc != 0) return 8;
	return 42;
}
