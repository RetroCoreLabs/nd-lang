#ifdef DEBUG


/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) trace.c 3.1 87/12/15\n";
#endif	/* lint */

#include "literals.h"
#include "structs.h"
#include "externals.h"

/* Calling TRACE outputs text just like fprintf(stderr,....) does, but is
 * switchable and is to be used for debugging and testing.
 *
 * to get TRACE to work, put lines in the "trace.h" file in the form:
 * <name> <num> <num>...
 * The <name> is usually the name of the function called, and the <num> is
 * the number of the TRACE within that function.
 * Special lines in "trace.h" are:
 * "parse 1"			switches yacc debugging on
 * "_grammar_rule 1 2"		switches TRACEs 1 and 2 of the parser grammar
 *				rule on.
 * "lineno 1"			outputs the source line number as well
 * "instrname 1"		outputs the latest instruction name as well.
 * "alltraces 1"		outputs all traces
 * "operand 1"			output current operand record each TRACE
 *
 * Compile at least "trace.c" with -DDEBUG, preferably other files too.
 */

#ifdef YYDEBUG
extern int yydebug;
#endif

struct tr_rec { char *name;
		int num[40];
		struct tr_rec *next;
	      };

static struct tr_rec *tr_head = NULL;
static int tr_line;	 /* Flag tells whether to output lineno each time */
static int tr_operand;	 /* Flag tells whether to output op. rec each time */
static int tr_instrname; /* Flag for output of instr name */
static int tr_all;	 /* Flag for output of ALL traces */

static struct instr dummy;	/* for non-existent instructions */

struct tr_rec *trlookup(str)
char *str;
{
	extern char *s/**/trdup();
	struct tr_rec *tr_p;
	tr_p = tr_head;
	while (tr_p != NULL) {
		if (strcmp(str, tr_p->name) == 0) return (tr_p);
		tr_p = tr_p->next;
	}
	/* Not there already, so install it - at head of list */
	tr_p = (struct tr_rec *)c/**/alloc(1, sizeof(struct tr_rec));
	tr_p->name = s/**/trdup(str);
	tr_p->next = tr_head;
	tr_head = tr_p;
	return (tr_p);
}

ontrace() {
	FILE *tracefile;
	int status;
	struct tr_rec *tr_p;

	char mod_name[100];	/* Temporary buffer */
	int tr_num;		/* Temporary number */

	printf("\nRunning with traces enabled:\n");

	tracefile = fopen("trace.h", "r");
	if (tracefile == NULL) {
		fprintf(stderr,"can't open trace file - default trace:\n");
		tr_p = trlookup("err_out");
		tr_p->num[1] = tr_p->num[2] = tr_p->num[3] = TRUE;
		fprintf(stderr, "tracing %s: 1, 2, 3\n", tr_p->name);
		tr_p = trlookup("flush_in_line");
		tr_p->num[1] = tr_p->num[2] = tr_p->num[3] = TRUE;
		fprintf(stderr, "tracing %s: 1, 2, 3\n", tr_p->name);
		return;
	}
	
	while ((status = fscanf(tracefile,"%s",mod_name)) != EOF) {
	    if (status == 0) {
		fprintf(stderr, "bad trace name in trace.h\n");
	    } else {
		fprintf(stderr, "tracing %s:", mod_name);
		tr_p = trlookup(mod_name);
		while (status = fscanf(tracefile,"%d", &tr_num)) {
		    if (status == EOF) {
			break;
		    } else {
			fprintf(stderr, "%d, ", tr_num);
			tr_p->num[tr_num]=TRUE;
		    }
		}
		fprintf(stderr, "\n");
	    }
	}
#ifdef YYDEBUG
	tr_p = trlookup("parse");
	if (tr_p->num[1]) yydebug = 1;
#endif
	tr_p = trlookup("alltraces");
	if (tr_p->num[1])
		tr_all = TRUE;
	else
		tr_all = FALSE;

	tr_p = trlookup("lineno");
	if (tr_p->num[1])
		tr_line = TRUE;
	else
		tr_line = FALSE;

	tr_p = trlookup("operand");
	if (tr_p->num[1])
		tr_operand = TRUE;
	else
		tr_operand = FALSE;

	tr_p = trlookup("instrname");
	if (tr_p->num[1]) {
		tr_instrname = TRUE;
		dummy.name = "dummy";
		instr.instr = &dummy;
	} else {
		tr_instrname = FALSE;
	}
}

TRACE(name, num, fmt, a1, a2, a3, a4, a5, a6, a7, a8)
char *name;	/* name of function */
int num;	/* number of trace within this function */
char *fmt;	/* format */

{
	if ((trlookup(name)->num[num]) || (tr_all)) {
		fprintf (stderr, "%s: (%d)", name, num);
		if (tr_line)
			fprintf(stderr," line %d/%d",lineno, lineno+1);

		if (  (tr_instrname)
		   && (instr.instr != NULL)
		   && (instr.instr->name != NULL)
		   ) fprintf(stderr,"\"%s\"", instr.instr->name);

		fprintf(stderr,"\n");
		fprintf(stderr,fmt,a1,a2,a3,a4,a5,a6,a7,a8);
		fprintf(stderr,
		   "\n--------------------------------------------------\n");
	}
	if (tr_operand) {
		fprintf(stderr,"OPERAND:\n");
		/* op_debug(); TAKEN OUT BECAUSE V2 NO LONGER HAS THIS FN */
		fprintf(stderr,
		   "--------------------------------------------------\n");
	}
}
#endif
