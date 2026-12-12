/*
 * pcc-docgen.c - PCC ND100 Backend Documentation Generator
 *
 * Parses PCC source files and generates multi-document Markdown
 * documentation with Mermaid diagrams.
 *
 * Build: gcc -O2 -Wall -Wno-format-truncation -o tools/pcc-docgen tools/pcc-docgen.c
 * Usage: tools/pcc-docgen [--srcdir=PATH] [--outdir=PATH]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>

/* Limits */
#define MAX_TEMPLATES	256
#define MAX_ZZZCODES	64
#define MAX_FUNCS	128
#define MAX_REGS	16
#define MAX_OPS		64
#define MAX_SHAPES	32
#define MAX_TYPES	32
#define MAX_RESULTS	16
#define MAX_REWRITES	16
#define MAX_CC2_RULES	16
#define MAX_LINE	4096
#define MAX_ASM		8192
#define MAX_NEEDS_TOK	16
#define MAX_ZZ_REFS	32
#define MAX_DOC		512
#define MAX_CLASSB_LVL	8

/* ---- Data Structures ---- */

struct needs_token {
	char macro[32];		/* e.g. "NREG", "NLEFT" */
	char args[64];		/* e.g. "A, 1", "RegX" */
	char english[256];	/* plain English */
};

struct template_entry {
	int idx;		/* sequential index */
	int line;		/* line in table.c */
	char op[32];		/* operator name */
	char visit[64];		/* cookie */
	char lshape[64];	/* left shape */
	char ltype[128];	/* left type */
	char rshape[64];	/* right shape */
	char rtype[128];	/* right type */
	char needs_raw[256];	/* raw NEEDS string */
	char rewrite[32];	/* rewrite cookie */
	char asmstr[MAX_ASM];	/* assembly template */
	char comment[256];	/* preceding comment */
	char doc[MAX_DOC];	/* @doc annotation */
	char example[MAX_DOC];	/* @example annotation */
	char zzused[MAX_ZZ_REFS]; /* zzzcode letters used */
	int nzz;
	struct needs_token ntok[MAX_NEEDS_TOK];
	int nntok;
};

struct zzzcode_entry {
	char letter;
	int line;
	char comment[256];
	int tmpl_refs[MAX_ZZ_REFS];
	int nrefs;
};

struct func_entry {
	char file[128];
	int line;
	char name[64];
	char rettype[32];
	int is_static;
	char description[256];
};

struct define_entry {
	char name[64];
	char value[64];
	char description[128];
};

struct cc2_rule {
	char funcname[32];
	int line;
	char description[256];
};

struct classb_level {
	int level;
	int line;
	char description[256];
};

/* ---- Global State ---- */

static struct template_entry templates[MAX_TEMPLATES];
static int ntemplates;

static struct zzzcode_entry zzzcodes[MAX_ZZZCODES];
static int nzzzcodes;

static struct func_entry funcs[MAX_FUNCS];
static int nfuncs;

static struct define_entry regs[MAX_REGS];
static int nregs;

static struct define_entry ops[MAX_OPS];
static int nops;

static struct define_entry shapes[MAX_SHAPES];
static int nshapes;

static struct define_entry types[MAX_TYPES];
static int ntypes;

static struct define_entry results[MAX_RESULTS];
static int nresults;

static struct define_entry rewrites[MAX_REWRITES];
static int nrewrites;

static struct cc2_rule cc2rules[MAX_CC2_RULES];
static int ncc2rules;

static struct classb_level classb_levels[MAX_CLASSB_LVL];
static int nclassb_levels;

/* Dynamic stats for register strategy chapter */
static int copy_template_count;	/* templates containing "copy" */
static int accum_template_count;	/* templates with radd/rsub/rmpy/rdiv */
static int rmove_line;		/* line of rmove() in local2.c */
static int colormap_line;		/* line of COLORMAP() in local2.c */
static int setorder_line;		/* line of setorder() in order.c */

static char srcdir[512] = ".";
static char outdir[512] = "docs/pcc-nd100-backend";

/* ---- String Utilities ---- */

static void
trim(char *s)
{
	char *e;

	while (*s && isspace((unsigned char)*s))
		memmove(s, s + 1, strlen(s));
	e = s + strlen(s) - 1;
	while (e > s && isspace((unsigned char)*e))
		*e-- = '\0';
}

static int
startswith(const char *s, const char *prefix)
{
	return strncmp(s, prefix, strlen(prefix)) == 0;
}

static char *
skip_ws(char *s)
{
	while (*s && isspace((unsigned char)*s))
		s++;
	return s;
}

static void
strip_trailing(char *s, int ch)
{
	char *e = s + strlen(s) - 1;
	while (e >= s && *e == ch)
		*e-- = '\0';
}

/* Copy src to dst, max n-1 chars, always NUL-terminate */
static void
sncpy(char *dst, const char *src, int n)
{
	snprintf(dst, n, "%s", src);
}

/* ---- File Utilities ---- */

static FILE *
open_src(const char *relpath)
{
	char path[1024];

	snprintf(path, sizeof(path), "%s/%s", srcdir, relpath);
	return fopen(path, "r");
}

static void
mkdirp(const char *dir)
{
	char tmp[512];
	char *p;

	sncpy(tmp, dir, sizeof(tmp));
	for (p = tmp + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			mkdir(tmp, 0755);
			*p = '/';
		}
	}
	mkdir(tmp, 0755);
}

/* ---- Operator Name Table ---- */

static const struct {
	int code;
	const char *name;
	const char *desc;
} op_names[] = {
	{1, "FREE", "freed node"},
	{2, "NAME", "symbol name"},
	{4, "ICON", "integer constant"},
	{5, "FCON", "float constant"},
	{6, "REG", "register"},
	{7, "OREG", "offset+register"},
	{8, "TEMP", "temporary"},
	{9, "XARG", "extended argument"},
	{10, "PLUS", "addition"},
	{11, "MINUS", "subtraction"},
	{12, "DIV", "division"},
	{13, "MOD", "modulo"},
	{14, "MUL", "multiplication"},
	{15, "AND", "bitwise AND"},
	{16, "OR", "bitwise OR"},
	{17, "ER", "bitwise XOR"},
	{18, "LS", "left shift"},
	{19, "RS", "right shift"},
	{20, "COMPL", "bitwise complement"},
	{23, "UMUL", "indirect load (dereference)"},
	{24, "UMINUS", "unary minus"},
	{25, "EQ", "equal"},
	{26, "NE", "not equal"},
	{27, "LE", "less or equal (signed)"},
	{28, "LT", "less than (signed)"},
	{29, "GE", "greater or equal (signed)"},
	{30, "GT", "greater than (signed)"},
	{31, "ULE", "less or equal (unsigned)"},
	{32, "ULT", "less than (unsigned)"},
	{33, "UGE", "greater or equal (unsigned)"},
	{34, "UGT", "greater than (unsigned)"},
	{35, "CBRANCH", "conditional branch"},
	{36, "FLD", "bit field"},
	{37, "SCONV", "type conversion"},
	{38, "PCONV", "pointer conversion"},
	{39, "PMCONV", "pointer multiply conv"},
	{40, "PVCONV", "pointer divide conv"},
	{41, "CALL", "function call"},
	{42, "UCALL", "function call (no args)"},
	{43, "FORTCALL", "Fortran call"},
	{44, "UFORTCALL", "Fortran call (no args)"},
	{45, "STCALL", "struct-returning call"},
	{46, "USTCALL", "struct-returning call (no args)"},
	{47, "CCODES", "condition codes"},
	{48, "CM", "comma (arg separator)"},
	{49, "ASSIGN", "assignment"},
	{50, "STASG", "struct assignment"},
	{51, "STARG", "struct argument"},
	{52, "FORCE", "force to register"},
	{53, "XASM", "inline assembly"},
	{54, "GOTO", "goto"},
	{55, "RETURN", "return"},
	{56, "STCLR", "struct clear"},
	{57, "FUNARG", "function argument push"},
	{58, "ADDROF", "address-of"},
	{0, NULL, NULL}
};

/* Look up operator description by name string (e.g. "ASSIGN" -> "assignment") */
static const char *
op_desc_by_name(const char *name)
{
	int i;
	char clean[32];
	const char *p;
	char *d;

	/* Strip OPLOG/OPSIMP/OPLEAF/OPUNARY/OPANY prefixes */
	if (startswith(name, "OP"))
		return NULL;

	/* Copy name, strip any trailing whitespace */
	d = clean;
	for (p = name; *p && !isspace((unsigned char)*p) &&
	    d < clean + sizeof(clean) - 1; )
		*d++ = *p++;
	*d = '\0';

	for (i = 0; op_names[i].name; i++)
		if (strcmp(op_names[i].name, clean) == 0)
			return op_names[i].desc;
	return NULL;
}

/* ---- NEEDS Parser ---- */

/*
 * Parse raw NEEDS string like "NEEDS(NREG(A,1), NSL(B), NLEFT(RegD))"
 * into human-readable tokens.  We parse the text form from source,
 * not the compiled byte array.
 */
static void
parse_needs_str(const char *raw, struct needs_token *tok, int *ntok)
{
	const char *p;
	char buf[256];
	char *b;
	int depth;

	*ntok = 0;
	if (!raw || !raw[0] || strcmp(raw, "0") == 0)
		return;

	/* Skip "NEEDS(" prefix if present */
	p = raw;
	if (startswith(p, "NEEDS("))
		p += 6;

	while (*p && *ntok < MAX_NEEDS_TOK) {
		while (*p && (isspace((unsigned char)*p) || *p == ','))
			p++;
		if (!*p || *p == ')')
			break;

		/* Extract one macro call like "NREG(A,1)" or "NLEFT(RegD)" */
		b = buf;
		depth = 0;
		while (*p) {
			if (*p == '(')
				depth++;
			else if (*p == ')') {
				if (depth == 0)
					break;
				depth--;
			} else if (*p == ',' && depth == 0) {
				break;
			}
			if (b < buf + sizeof(buf) - 1)
				*b++ = *p;
			p++;
		}
		*b = '\0';
		trim(buf);
		if (!buf[0])
			continue;

		/* Parse macro name and args */
		sncpy(tok[*ntok].macro, buf, sizeof(tok[*ntok].macro));
		sncpy(tok[*ntok].args, "", sizeof(tok[*ntok].args));
		sncpy(tok[*ntok].english, "", sizeof(tok[*ntok].english));

		/* Generate English description */
		if (startswith(buf, "NREG(")) {
			char cls = 'A';
			int num = 1;
			sscanf(buf, "NREG(%c,%d)", &cls, &num);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Allocate %d CLASS%c register%s", num, cls,
			    num > 1 ? "s" : "");
		} else if (startswith(buf, "NSL(")) {
			char cls = 'A';
			sscanf(buf, "NSL(%c)", &cls);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "No separate left for CLASS%c (reuse existing)",
			    cls);
		} else if (startswith(buf, "NSR(")) {
			char cls = 'A';
			sscanf(buf, "NSR(%c)", &cls);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "No separate right for CLASS%c", cls);
		} else if (startswith(buf, "NLEFT(")) {
			char reg[16] = "";
			sscanf(buf, "NLEFT(%15[^)])", reg);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Left operand must be in %s", reg);
		} else if (startswith(buf, "NRIGHT(")) {
			char reg[16] = "";
			sscanf(buf, "NRIGHT(%15[^)])", reg);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Right operand must be in %s", reg);
		} else if (startswith(buf, "NOLEFT(")) {
			char reg[16] = "";
			sscanf(buf, "NOLEFT(%15[^)])", reg);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Left operand must NOT be in %s", reg);
		} else if (startswith(buf, "NORIGHT(")) {
			char reg[16] = "";
			sscanf(buf, "NORIGHT(%15[^)])", reg);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Right operand must NOT be in %s", reg);
		} else if (startswith(buf, "NEVER(")) {
			char reg[16] = "";
			sscanf(buf, "NEVER(%15[^)])", reg);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Never allocate %s for this instruction", reg);
		} else if (startswith(buf, "NRES(")) {
			char reg[16] = "";
			sscanf(buf, "NRES(%15[^)])", reg);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Result must go in %s", reg);
		} else if (strcmp(buf, "NTL") == 0) {
			sncpy(tok[*ntok].english,
			    "Left must be leaf (NAME/ICON/REG/OREG)",
			    sizeof(tok[*ntok].english));
		} else if (strcmp(buf, "NTR") == 0) {
			sncpy(tok[*ntok].english,
			    "Right must NOT be leaf type",
			    sizeof(tok[*ntok].english));
		} else if (startswith(buf, "NTEMP(")) {
			int num = 1;
			sscanf(buf, "NTEMP(%d)", &num);
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "Allocate %d temporary stack slot%s", num,
			    num > 1 ? "s" : "");
		} else if (strcmp(buf, "NREWRITE") == 0) {
			sncpy(tok[*ntok].english,
			    "Rewrite rule (transform tree, don't emit)",
			    sizeof(tok[*ntok].english));
		} else {
			snprintf(tok[*ntok].english,
			    sizeof(tok[*ntok].english),
			    "%s", buf);
		}
		(*ntok)++;
	}
}

/* ---- Template Assembly Annotation ---- */

/*
 * Scan assembly string for Zx codes (zzzcode references).
 * Store unique letters found.
 */
static void
find_zzzcodes_in_asm(const char *asmstr, char *zzused, int *nzz)
{
	const char *p;

	*nzz = 0;
	for (p = asmstr; *p; p++) {
		if (*p == 'Z' && p[1] && isalpha((unsigned char)p[1])) {
			char c = p[1];
			int i, found = 0;
			for (i = 0; i < *nzz; i++)
				if (zzused[i] == c) { found = 1; break; }
			if (!found && *nzz < MAX_ZZ_REFS - 1)
				zzused[(*nzz)++] = c;
			p++;
		}
	}
	zzused[*nzz] = '\0';
}

/*
 * Look up a zzzcode letter in parsed zzzcodes array.
 * Returns description string or NULL.
 */
static const char *
lookup_zzzcode_desc(char letter)
{
	int i;

	for (i = 0; i < nzzzcodes; i++)
		if (zzzcodes[i].letter == letter)
			return zzzcodes[i].comment;
	return NULL;
}

/*
 * Annotate a template assembly string.
 * Produces a human-readable breakdown of each special code.
 * Format: each output line shows the expanded assembly with
 * special codes replaced by descriptive [brackets].
 */
static void
annotate_asm(const char *asmstr, char *out, int outsz)
{
	const char *p;
	char *o = out;
	char *end = out + outsz - 1;

	/* expand() dispatch: uppercase triggers are
	 * Z (zzzcode), A (adrput), U (upput), C (conput),
	 * F (FOREFF skip), plus getlr selectors L/R/1/2/3/D/C
	 * We annotate the important ones. */
	for (p = asmstr; *p && o < end; p++) {
		if (*p == 'Z' && p[1] && isalpha((unsigned char)p[1])) {
			const char *desc = lookup_zzzcode_desc(p[1]);
			if (desc && desc[0])
				o += snprintf(o, end - o,
				    "[Z%c: %s]", p[1], desc);
			else
				o += snprintf(o, end - o,
				    "[Z%c]", p[1]);
			p++;
		} else if (*p == 'A' && p[1] &&
		    (p[1] == 'L' || p[1] == 'R' || p[1] == '1' ||
		     p[1] == '2' || p[1] == '3')) {
			const char *what = "?";
			switch (p[1]) {
			case 'L': what = "left addr"; break;
			case 'R': what = "right addr"; break;
			case '1': what = "esc1 addr"; break;
			case '2': what = "esc2 addr"; break;
			case '3': what = "esc3 addr"; break;
			}
			o += snprintf(o, end - o, "[%s]", what);
			p++;
		} else if (*p == 'U' && p[1] &&
		    (p[1] == 'L' || p[1] == 'R')) {
			o += snprintf(o, end - o,
			    "[upper %s]",
			    p[1] == 'L' ? "left" : "right");
			p++;
		} else if (*p == 'C' && p[1] &&
		    (p[1] == 'L' || p[1] == 'R')) {
			o += snprintf(o, end - o,
			    "[const %s]",
			    p[1] == 'L' ? "left" : "right");
			p++;
		} else if (*p == 'O' && p == asmstr) {
			/* O at start = opcode from node op */
			o += snprintf(o, end - o, "[opcode]");
		} else if (*p == 'L' && p[1] == 'C') {
			o += snprintf(o, end - o, "[label]");
			p++;
		} else if (*p == 'L' && p[1] == 'L') {
			o += snprintf(o, end - o, "[goto label]");
			p++;
		} else if (*p == '\\' && p[1] == 'n') {
			if (o < end) *o++ = '\n';
			p++;
		} else if (*p == '\\' && p[1] == 't') {
			if (o < end) *o++ = '\t';
			p++;
		} else {
			if (o < end) *o++ = *p;
		}
	}
	*o = '\0';
}

/* ---- Parser: table.c ---- */

/*
 * Parse template entries from arch/nd100/table.c.
 *
 * Strategy: accumulate all text between { and }, into a buffer,
 * strip comments, then split into 9 comma-separated fields.
 * This handles multi-line NEEDS, multi-line asm strings, etc.
 */

/* Strip C comments from a buffer (in-place) */
static void
strip_comments(char *buf)
{
	char *r = buf, *w = buf;
	int in_string = 0;

	while (*r) {
		if (in_string) {
			if (*r == '\\' && r[1]) {
				*w++ = *r++;
				*w++ = *r++;
				continue;
			}
			if (*r == '"')
				in_string = 0;
			*w++ = *r++;
		} else {
			if (*r == '"') {
				in_string = 1;
				*w++ = *r++;
			} else if (*r == '/' && r[1] == '*') {
				/* Skip block comment */
				r += 2;
				while (*r && !(*r == '*' && r[1] == '/'))
					r++;
				if (*r) r += 2;
				*w++ = ' ';
			} else {
				*w++ = *r++;
			}
		}
	}
	*w = '\0';
}

/*
 * Split entry buffer into comma-separated fields at the top level
 * (not inside parentheses or quotes).  Returns number of fields.
 */
static int
split_fields(char *buf, char *fields[], int maxfields)
{
	int n = 0;
	int depth = 0;
	int in_string = 0;
	char *start = buf;

	while (*buf && isspace((unsigned char)*buf))
		buf++;
	start = buf;

	while (*buf) {
		if (in_string) {
			if (*buf == '\\' && buf[1]) {
				buf += 2;
				continue;
			}
			if (*buf == '"')
				in_string = 0;
			buf++;
		} else if (*buf == '"') {
			in_string = 1;
			buf++;
		} else if (*buf == '(') {
			depth++;
			buf++;
		} else if (*buf == ')') {
			depth--;
			buf++;
		} else if (*buf == ',' && depth == 0) {
			*buf = '\0';
			if (n < maxfields)
				fields[n++] = start;
			buf++;
			while (*buf && isspace((unsigned char)*buf))
				buf++;
			start = buf;
		} else {
			buf++;
		}
	}
	/* Last field */
	if (start < buf && n < maxfields) {
		/* Trim trailing whitespace and }, */
		char *e = buf - 1;
		while (e > start && (isspace((unsigned char)*e) ||
		    *e == '}' || *e == ','))
			*e-- = '\0';
		if (*start)
			fields[n++] = start;
	}

	return n;
}

/* Concatenate quoted strings in a field into plain text */
static void
extract_strings(const char *field, char *out, int outsz)
{
	const char *p = field;
	char *o = out;
	char *end = out + outsz - 1;

	while (*p && o < end) {
		if (*p == '"') {
			p++;
			while (*p && *p != '"' && o < end) {
				*o++ = *p++;
			}
			if (*p == '"') p++;
		} else {
			p++;
		}
	}
	*o = '\0';
}

static void
parse_table_c(void)
{
	FILE *fp;
	char line[MAX_LINE];
	int lineno = 0;
	int in_table = 0;
	char pending_comment[512] = "";
	char pending_doc[MAX_DOC] = "";
	char pending_example[MAX_DOC] = "";
	char entrybuf[MAX_ASM * 2];
	int entry_line = 0;
	int collecting = 0;
	int brace_depth = 0;

	fp = open_src("arch/nd100/table.c");
	if (!fp) {
		fprintf(stderr, "Cannot open arch/nd100/table.c\n");
		return;
	}

	ntemplates = 0;

	while (fgets(line, sizeof(line), fp)) {
		char *s;

		lineno++;

		/* Detect start of table array */
		if (!in_table) {
			if (strstr(line, "struct optab table[]"))
				in_table = 1;
			continue;
		}

		/* End of table array */
		if (!collecting && line[0] == '}' && line[1] == ';')
			break;

		s = skip_ws(line);

		/* Capture preceding comments (not inside entry) */
		if (!collecting && s[0] == '/' && s[1] == '*') {
			char *at;
			sncpy(pending_comment, s, sizeof(pending_comment));
			strip_trailing(pending_comment, '\n');

			at = strstr(s, "@doc ");
			if (at) {
				at += 5; trim(at);
				strip_trailing(at, '*');
				strip_trailing(at, '/');
				trim(at);
				sncpy(pending_doc, at, sizeof(pending_doc));
			}
			at = strstr(s, "@example ");
			if (at) {
				at += 9; trim(at);
				strip_trailing(at, '*');
				strip_trailing(at, '/');
				trim(at);
				sncpy(pending_example, at,
				    sizeof(pending_example));
			}
			/* Multi-line comments */
			if (!strstr(s, "*/")) {
				while (fgets(line, sizeof(line), fp)) {
					lineno++;
					s = skip_ws(line);
					at = strstr(s, "@doc ");
					if (at) {
						at += 5; trim(at);
						strip_trailing(at, '*');
						strip_trailing(at, '/');
						trim(at);
						sncpy(pending_doc, at,
						    sizeof(pending_doc));
					}
					at = strstr(s, "@example ");
					if (at) {
						at += 9; trim(at);
						strip_trailing(at, '*');
						strip_trailing(at, '/');
						trim(at);
						sncpy(pending_example, at,
						    sizeof(pending_example));
					}
					if (strlen(pending_comment) +
					    strlen(s) + 2 <
					    sizeof(pending_comment)) {
						strcat(pending_comment, " ");
						strcat(pending_comment, s);
					}
					strip_trailing(pending_comment, '\n');
					if (strstr(s, "*/"))
						break;
				}
			}
			continue;
		}

		/* Detect start of entry */
		if (!collecting) {
			char *brace = strchr(s, '{');
			if (brace) {
				collecting = 1;
				entry_line = lineno;
				entrybuf[0] = '\0';
				brace_depth = 0;
			} else {
				continue;
			}
		}

		/* Accumulate into entry buffer */
		if (collecting) {
			char *p;

			if (strlen(entrybuf) + strlen(line) + 2 <
			    sizeof(entrybuf)) {
				strcat(entrybuf, " ");
				strcat(entrybuf, line);
			}

			/* Track brace depth */
			for (p = line; *p; p++) {
				if (*p == '"') {
					/* skip string content */
					p++;
					while (*p && *p != '"') {
						if (*p == '\\' && p[1])
							p++;
						p++;
					}
					if (!*p) break;
				} else if (*p == '{') {
					brace_depth++;
				} else if (*p == '}') {
					brace_depth--;
					if (brace_depth <= 0) {
						/* Entry complete - parse it */
						collecting = 0;
						goto parse_entry;
					}
				}
			}
			continue;
		}

	parse_entry: ;
		{
			struct template_entry *t;
			char *fields[16];
			int nf;
			char *body;

			if (ntemplates >= MAX_TEMPLATES)
				continue;

			t = &templates[ntemplates];
			memset(t, 0, sizeof(*t));
			t->idx = ntemplates;
			t->line = entry_line;
			sncpy(t->comment, pending_comment,
			    sizeof(t->comment));
			sncpy(t->doc, pending_doc, sizeof(t->doc));
			sncpy(t->example, pending_example,
			    sizeof(t->example));
			pending_comment[0] = '\0';
			pending_doc[0] = '\0';
			pending_example[0] = '\0';

			/* Strip C comments from entry */
			strip_comments(entrybuf);

			/* Find the opening brace */
			body = strchr(entrybuf, '{');
			if (!body) continue;
			body++; /* skip { */

			/* Split into fields */
			nf = split_fields(body, fields, 16);

			/* Field mapping:
			 * 0: op, 1: visit, 2: lshape, 3: ltype,
			 * 4: rshape, 5: rtype, 6: needs, 7: rewrite,
			 * 8: cstring
			 */
			if (nf >= 1) {
				trim(fields[0]);
				sncpy(t->op, fields[0], sizeof(t->op));
			}

			/* Check for DF() entries (only 2 fields) */
			if (nf == 2 && strstr(fields[1], "DF(")) {
				trim(fields[1]);
				sncpy(t->visit, fields[1],
				    sizeof(t->visit));
				ntemplates++;
				continue;
			}

			/* Check for FREE sentinel (nf >= 8 all FREE) */
			if (nf >= 2) {
				trim(fields[1]);
				sncpy(t->visit, fields[1],
				    sizeof(t->visit));
			}
			if (nf >= 3) {
				trim(fields[2]);
				sncpy(t->lshape, fields[2],
				    sizeof(t->lshape));
			}
			if (nf >= 4) {
				trim(fields[3]);
				sncpy(t->ltype, fields[3],
				    sizeof(t->ltype));
			}
			if (nf >= 5) {
				trim(fields[4]);
				sncpy(t->rshape, fields[4],
				    sizeof(t->rshape));
			}
			if (nf >= 6) {
				trim(fields[5]);
				sncpy(t->rtype, fields[5],
				    sizeof(t->rtype));
			}
			if (nf >= 7) {
				trim(fields[6]);
				sncpy(t->needs_raw, fields[6],
				    sizeof(t->needs_raw));
				parse_needs_str(t->needs_raw,
				    t->ntok, &t->nntok);
			}
			if (nf >= 8) {
				trim(fields[7]);
				sncpy(t->rewrite, fields[7],
				    sizeof(t->rewrite));
			}
			if (nf >= 9) {
				/* Extract assembly from quoted strings */
				extract_strings(fields[8],
				    t->asmstr, MAX_ASM);
			}

			find_zzzcodes_in_asm(t->asmstr,
			    t->zzused, &t->nzz);
			ntemplates++;
		}
	}

	fclose(fp);
	printf("  Parsed %d template entries from table.c\n", ntemplates);
}

/* ---- Parser: zzzcode cases from local2.c ---- */

static void
parse_zzzcodes(void)
{
	FILE *fp;
	char line[MAX_LINE];
	int lineno = 0;
	int in_zzzcode = 0;
	int depth = 0;

	fp = open_src("arch/nd100/local2.c");
	if (!fp) {
		fprintf(stderr, "Cannot open arch/nd100/local2.c\n");
		return;
	}

	nzzzcodes = 0;

	while (fgets(line, sizeof(line), fp)) {
		char *s;

		lineno++;

		/* Find zzzcode function */
		if (!in_zzzcode) {
			if (strstr(line, "zzzcode(NODE *p, int c)")) {
				in_zzzcode = 1;
				depth = 0;
			}
			continue;
		}

		/* Track brace depth */
		for (s = line; *s; s++) {
			if (*s == '{') depth++;
			if (*s == '}') {
				depth--;
				if (depth <= 0) {
					in_zzzcode = 0;
					goto done_zz;
				}
			}
		}

		/* Look for case 'X': */
		s = skip_ws(line);
		if (startswith(s, "case '") && s[7] == '\'' && s[8] == ':') {
			char letter = s[6];
			char *cmt;

			if (nzzzcodes >= MAX_ZZZCODES)
				continue;

			zzzcodes[nzzzcodes].letter = letter;
			zzzcodes[nzzzcodes].line = lineno;
			zzzcodes[nzzzcodes].nrefs = 0;
			zzzcodes[nzzzcodes].comment[0] = '\0';

			/* Extract inline comment */
			cmt = strstr(s, "/*");
			if (cmt) {
				char *end_cmt;
				cmt += 2;
				while (*cmt == ' ') cmt++;
				end_cmt = strstr(cmt, "*/");
				if (end_cmt) *end_cmt = '\0';
				trim(cmt);
				sncpy(zzzcodes[nzzzcodes].comment, cmt,
				    sizeof(zzzcodes[nzzzcodes].comment));
			}

			nzzzcodes++;
		}
	}

done_zz:
	fclose(fp);

	/* Build cross-references: which templates use each zzzcode */
	{
		int i, j, k;
		for (i = 0; i < nzzzcodes; i++) {
			for (j = 0; j < ntemplates; j++) {
				for (k = 0; k < templates[j].nzz; k++) {
					if (templates[j].zzused[k] ==
					    zzzcodes[i].letter) {
						if (zzzcodes[i].nrefs <
						    MAX_ZZ_REFS)
							zzzcodes[i].tmpl_refs[
							    zzzcodes[i].nrefs++
							] = j;
						break;
					}
				}
			}
		}
	}

	printf("  Parsed %d zzzcode cases from local2.c\n", nzzzcodes);
}

/* ---- Parser: functions from arch files ---- */

static void
parse_functions_file(const char *relpath)
{
	FILE *fp;
	char line[MAX_LINE];
	char prev_line[MAX_LINE] = "";
	int lineno = 0;
	char rettype[32] = "";
	int is_static = 0;

	fp = open_src(relpath);
	if (!fp)
		return;

	while (fgets(line, sizeof(line), fp)) {
		char *s, *paren;

		lineno++;

		/* Function pattern: return type on prev line,
		 * name(args) on this line with opening { on next */
		s = skip_ws(line);

		/* Check if this line is a function name line */
		paren = strchr(s, '(');
		if (paren && s[0] != '#' && s[0] != '/' && s[0] != '*' &&
		    s[0] != '{' && s[0] != '\t' && !isspace((unsigned char)s[0]) &&
		    !startswith(s, "if ") && !startswith(s, "for ") &&
		    !startswith(s, "while ") && !startswith(s, "switch ") &&
		    !startswith(s, "return") && !startswith(s, "case ") &&
		    !startswith(s, "extern ") && !startswith(s, "struct ") &&
		    !startswith(s, "typedef ")) {
			/* prev_line should be return type */
			char *ps = skip_ws(prev_line);
			strip_trailing(ps, '\n');
			trim(ps);

			if (ps[0] && (startswith(ps, "void") ||
			    startswith(ps, "int") ||
			    startswith(ps, "static") ||
			    startswith(ps, "char") ||
			    startswith(ps, "NODE") ||
			    startswith(ps, "P1ND") ||
			    startswith(ps, "TWORD") ||
			    startswith(ps, "OFFSZ") ||
			    startswith(ps, "unsigned"))) {
				if (nfuncs >= MAX_FUNCS)
					goto done_func;

				is_static = startswith(ps, "static");
				sncpy(rettype, ps, sizeof(rettype));

				/* Extract function name */
				*paren = '\0';
				sncpy(funcs[nfuncs].name, s,
				    sizeof(funcs[nfuncs].name));
				sncpy(funcs[nfuncs].rettype, rettype,
				    sizeof(funcs[nfuncs].rettype));
				sncpy(funcs[nfuncs].file, relpath,
				    sizeof(funcs[nfuncs].file));
				funcs[nfuncs].line = lineno;
				funcs[nfuncs].is_static = is_static;
				funcs[nfuncs].description[0] = '\0';
				nfuncs++;
			}
		}

		sncpy(prev_line, line, sizeof(prev_line));
	}

done_func:
	fclose(fp);
}

static void
parse_functions(void)
{
	nfuncs = 0;
	parse_functions_file("arch/nd100/local.c");
	parse_functions_file("arch/nd100/local2.c");
	parse_functions_file("arch/nd100/code.c");
	parse_functions_file("arch/nd100/order.c");
	parse_functions_file("cc2/cc2.nd100.c");
	printf("  Parsed %d functions from arch files\n", nfuncs);
}

/* ---- Parser: macdefs.h registers ---- */

static void
parse_macdefs(void)
{
	FILE *fp;
	char line[MAX_LINE];

	fp = open_src("arch/nd100/macdefs.h");
	if (!fp) {
		fprintf(stderr, "Cannot open arch/nd100/macdefs.h\n");
		return;
	}

	nregs = 0;

	while (fgets(line, sizeof(line), fp)) {
		char name[64], val[64];

		if (sscanf(line, "#define %63s %63s", name, val) == 2) {
			if (startswith(name, "Reg") || startswith(name, "MAXREG") ||
			    startswith(name, "SZ") || startswith(name, "AL")) {
				if (nregs < MAX_REGS) {
					sncpy(regs[nregs].name, name,
					    sizeof(regs[nregs].name));
					sncpy(regs[nregs].value, val,
					    sizeof(regs[nregs].value));
					/* Extract inline comment */
					{
						char *cmt = strstr(line, "/*");
						if (cmt) {
							char *e;
							cmt += 2;
							while (*cmt == ' ')
								cmt++;
							e = strstr(cmt, "*/");
							if (e) *e = '\0';
							trim(cmt);
							sncpy(regs[nregs].description,
							    cmt,
							    sizeof(regs[nregs].description));
						}
					}
					nregs++;
				}
			}
		}
	}

	fclose(fp);
	printf("  Parsed %d defines from macdefs.h\n", nregs);
}

/* ---- Parser: shapes/types/results from pass2.h ---- */

static void
add_define(struct define_entry *arr, int *n, int max,
    const char *name, const char *val, const char *desc)
{
	if (*n >= max)
		return;
	sncpy(arr[*n].name, name, sizeof(arr[*n].name));
	sncpy(arr[*n].value, val, sizeof(arr[*n].value));
	sncpy(arr[*n].description, desc, sizeof(arr[*n].description));
	(*n)++;
}

static void
parse_pass2h(void)
{
	nshapes = 0;
	ntypes = 0;
	nresults = 0;
	nrewrites = 0;

	/* Shapes - hardcoded from pass2.h since format is well-known */
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SANY", "01", "Any shape");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SAREG", "02", "CLASSA register (A, D, T, X)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SBREG", "04", "CLASSB pair (AD or TX)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SCREG", "010", "CLASSC triple (ADT)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SDREG", "020", "CLASSD register (unused on ND100)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SNAME", "0100", "Memory NAME node (global/static)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SCON", "0200", "Constant (ICON)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SFLD", "0400", "Bit field");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SOREG", "01000", "Offset+register (B-relative)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SZERO", "SPECIAL", "Zero constant");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SONE", "SPECIAL|1", "Constant 1");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SMONE", "SPECIAL|2", "Constant -1");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SCCON", "SPECIAL|3", "Small constant (-256..255)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SSCON", "SPECIAL|4", "Short constant (-32768..32767)");
	add_define(shapes, &nshapes, MAX_SHAPES,
	    "SSOREG", "SPECIAL|5", "Non-indexed OREG");

	/* Types */
	add_define(types, &ntypes, MAX_TYPES,
	    "TCHAR", "01", "char");
	add_define(types, &ntypes, MAX_TYPES,
	    "TSHORT", "02", "short");
	add_define(types, &ntypes, MAX_TYPES,
	    "TINT", "04", "int");
	add_define(types, &ntypes, MAX_TYPES,
	    "TLONG", "010", "long");
	add_define(types, &ntypes, MAX_TYPES,
	    "TFLOAT", "020", "float");
	add_define(types, &ntypes, MAX_TYPES,
	    "TDOUBLE", "040", "double");
	add_define(types, &ntypes, MAX_TYPES,
	    "TPOINT", "0100", "pointer (word-sized)");
	add_define(types, &ntypes, MAX_TYPES,
	    "TUCHAR", "0200", "unsigned char");
	add_define(types, &ntypes, MAX_TYPES,
	    "TUSHORT", "0400", "unsigned short");
	add_define(types, &ntypes, MAX_TYPES,
	    "TUNSIGNED", "01000", "unsigned int");
	add_define(types, &ntypes, MAX_TYPES,
	    "TULONG", "02000", "unsigned long");
	add_define(types, &ntypes, MAX_TYPES,
	    "TPTRTO", "04000", "pointer to (combined with base type)");
	add_define(types, &ntypes, MAX_TYPES,
	    "TANY", "010000", "any type");
	add_define(types, &ntypes, MAX_TYPES,
	    "TSTRUCT", "020000", "struct or union");
	add_define(types, &ntypes, MAX_TYPES,
	    "TLDOUBLE", "0200000", "long double");

	/* Result cookies */
	add_define(results, &nresults, MAX_RESULTS,
	    "FOREFF", "01", "Compute for side effects only");
	add_define(results, &nresults, MAX_RESULTS,
	    "INAREG", "02", "Result in CLASSA register");
	add_define(results, &nresults, MAX_RESULTS,
	    "INBREG", "04", "Result in CLASSB pair");
	add_define(results, &nresults, MAX_RESULTS,
	    "INCREG", "010", "Result in CLASSC triple");
	add_define(results, &nresults, MAX_RESULTS,
	    "FORCC", "040", "Compute for condition codes");
	add_define(results, &nresults, MAX_RESULTS,
	    "INTEMP", "010000", "Result in temporary (stack)");

	/* Rewrites */
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RNULL", "0", "Clobber result (no preservation)");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RLEFT", "01", "Result in left operand register");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RRIGHT", "02", "Result in right operand register");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RESC1", "04", "Result in escape register 1");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RESC2", "010", "Result in escape register 2");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RESC3", "020", "Result in escape register 3");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RDEST", "040", "Result at destination");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RESCC", "04000", "Result sets condition codes");
	add_define(rewrites, &nrewrites, MAX_REWRITES,
	    "RNOP", "010000", "No-op (reuse input, may loop)");

	printf("  Loaded %d shapes, %d types, %d results, %d rewrites\n",
	    nshapes, ntypes, nresults, nrewrites);
}

/* ---- Parser: operators from node.h ---- */

static void
parse_operators(void)
{
	/* Use built-in table since node.h defines are simple #defines */
	int i;

	nops = 0;
	for (i = 0; op_names[i].name; i++) {
		if (nops >= MAX_OPS)
			break;
		sncpy(ops[nops].name, op_names[i].name,
		    sizeof(ops[nops].name));
		snprintf(ops[nops].value, sizeof(ops[nops].value),
		    "%d", op_names[i].code);
		sncpy(ops[nops].description, op_names[i].desc,
		    sizeof(ops[nops].description));
		nops++;
	}
	printf("  Loaded %d operator codes from node.h\n", nops);
}

/* ---- Parser: cc2 peephole rules ---- */

static void
parse_cc2(void)
{
	ncc2rules = 0;

	add_define((struct define_entry *)(void *)cc2rules,
	    &ncc2rules, MAX_CC2_RULES,
	    "optfence", "", "");
	/* Re-do with proper struct init */
	ncc2rules = 0;

	sncpy(cc2rules[0].funcname, "readftn", sizeof(cc2rules[0].funcname));
	sncpy(cc2rules[0].description,
	    "Read assembly lines between #BEGFTN/#ENDFTN into linked list",
	    sizeof(cc2rules[0].description));
	cc2rules[0].line = 165;
	ncc2rules++;

	sncpy(cc2rules[1].funcname, "optfence", sizeof(cc2rules[1].funcname));
	sncpy(cc2rules[1].description,
	    "Remove redundant literal fence jumps where no .word literals pending",
	    sizeof(cc2rules[1].description));
	cc2rules[1].line = 617;
	ncc2rules++;

	sncpy(cc2rules[2].funcname, "optinsfence",
	    sizeof(cc2rules[2].funcname));
	sncpy(cc2rules[2].description,
	    "Insert literal fence jumps every ~20 literal references to prevent out-of-range",
	    sizeof(cc2rules[2].description));
	cc2rules[2].line = 674;
	ncc2rules++;

	sncpy(cc2rules[3].funcname, "optload", sizeof(cc2rules[3].funcname));
	sncpy(cc2rules[3].description,
	    "Store-load forwarding: remove redundant load after store to same B-relative offset",
	    sizeof(cc2rules[3].description));
	cc2rules[3].line = 815;
	ncc2rules++;

	sncpy(cc2rules[4].funcname, "optdead", sizeof(cc2rules[4].funcname));
	sncpy(cc2rules[4].description,
	    "Dead store elimination: remove store if followed by another store to same location with no read",
	    sizeof(cc2rules[4].description));
	cc2rules[4].line = 910;
	ncc2rules++;

	sncpy(cc2rules[5].funcname, "movecon", sizeof(cc2rules[5].funcname));
	sncpy(cc2rules[5].description,
	    "Move literal constants from inline .word to end-of-function literal pool",
	    sizeof(cc2rules[5].description));
	cc2rules[5].line = 328;
	ncc2rules++;

	printf("  Loaded %d cc2 peephole rules\n", ncc2rules);
}

/* ---- Parser: classb_reduce levels from local.c ---- */

static void
parse_classb_levels(void)
{
	FILE *fp;
	char line[MAX_LINE];
	int lineno = 0;
	int in_func = 0;

	fp = open_src("arch/nd100/local.c");
	if (!fp)
		return;

	nclassb_levels = 0;

	while (fgets(line, sizeof(line), fp)) {
		lineno++;

		if (strstr(line, "classb_reduce("))
			in_func = 1;

		if (in_func) {
			char *lv = strstr(line, "Level ");
			if (lv && isdigit((unsigned char)lv[6])) {
				int level = lv[6] - '0';
				char *cmt = strstr(line, "/*");

				if (nclassb_levels < MAX_CLASSB_LVL) {
					classb_levels[nclassb_levels].level =
					    level;
					classb_levels[nclassb_levels].line =
					    lineno;
					if (cmt) {
						char *e;
						cmt += 2;
						while (*cmt == ' ') cmt++;
						e = strstr(cmt, "*/");
						if (e) *e = '\0';
						trim(cmt);
						sncpy(classb_levels[
						    nclassb_levels].description,
						    cmt, sizeof(classb_levels[
						    nclassb_levels].description));
					}
					nclassb_levels++;
				}
			}
		}
	}

	fclose(fp);
	printf("  Parsed %d classb_reduce levels\n", nclassb_levels);
}

/* ---- parse_regstrategy: count copy/accum templates, find key lines ---- */

static void
parse_regstrategy(void)
{
	FILE *fp;
	char line[MAX_LINE];
	int lineno, i;

	/* Count templates with copy and accumulator instructions */
	copy_template_count = 0;
	accum_template_count = 0;
	for (i = 0; i < ntemplates; i++) {
		if (strstr(templates[i].asmstr, "copy"))
			copy_template_count++;
		if (strstr(templates[i].asmstr, "radd") ||
		    strstr(templates[i].asmstr, "rsub") ||
		    strstr(templates[i].asmstr, "rmpy") ||
		    strstr(templates[i].asmstr, "rdiv") ||
		    strstr(templates[i].asmstr, "rand") ||
		    strstr(templates[i].asmstr, "rora") ||
		    strstr(templates[i].asmstr, "rexo"))
			accum_template_count++;
	}

	/* Find rmove() and COLORMAP() line numbers in local2.c */
	rmove_line = 0;
	colormap_line = 0;
	fp = open_src("arch/nd100/local2.c");
	if (fp) {
		lineno = 0;
		while (fgets(line, sizeof(line), fp)) {
			lineno++;
			if (!rmove_line && startswith(line, "rmove("))
				rmove_line = lineno;
			if (!colormap_line && startswith(line, "COLORMAP("))
				colormap_line = lineno;
		}
		fclose(fp);
	}

	/* Find setorder() line in order.c */
	setorder_line = 0;
	fp = open_src("arch/nd100/order.c");
	if (fp) {
		lineno = 0;
		while (fgets(line, sizeof(line), fp)) {
			lineno++;
			if (!setorder_line && startswith(line, "setorder("))
				setorder_line = lineno;
		}
		fclose(fp);
	}

	printf("  Parsed register strategy: %d copy templates, "
	    "%d accumulator templates\n",
	    copy_template_count, accum_template_count);
}

/* ======== Output Helpers ======== */

static const char *nav_titles[] = {
	"index", "01-pipeline", "02-two-pass", "03-matching",
	"04-templates", "05-template-format", "06-zzzcodes",
	"07-functions", "08-operators", "09-registers",
	"10-oreg", "11-charptr", "12-spill", "13-peephole",
	"14-regstrategy", "glossary", NULL
};

static const char *nav_labels[] = {
	"Index", "Pipeline", "Two-Pass Architecture", "Template Matching",
	"Template Reference", "Template Format", "Zzzcode Reference",
	"Key Functions", "Operators & Types", "Register Model",
	"OREG Formation", "Char Pointer System", "Spill Mechanism",
	"Peephole Optimizer", "Register Strategy", "Glossary", NULL
};

static FILE *
open_doc(const char *basename, const char *title, int nav_idx)
{
	char path[1024];
	FILE *fp;
	int prev_idx, next_idx;

	snprintf(path, sizeof(path), "%s/%s.md", outdir, basename);
	fp = fopen(path, "w");
	if (!fp) {
		fprintf(stderr, "Cannot create %s: %s\n", path,
		    strerror(errno));
		return NULL;
	}

	fprintf(fp, "# %s\n\n", title);

	/* Navigation bar */
	prev_idx = nav_idx - 1;
	next_idx = nav_idx + 1;

	fprintf(fp, "---\n");
	if (prev_idx >= 0)
		fprintf(fp, "[< %s](%s.md)", nav_labels[prev_idx],
		    nav_titles[prev_idx]);
	else
		fprintf(fp, "< Start");
	fprintf(fp, " | [Index](index.md)");
	if (nav_titles[next_idx])
		fprintf(fp, " | [%s >](%s.md)", nav_labels[next_idx],
		    nav_titles[next_idx]);
	else
		fprintf(fp, " | End >");
	fprintf(fp, "\n---\n\n");

	return fp;
}

static void
close_doc(FILE *fp, int nav_idx)
{
	int prev_idx, next_idx;

	if (!fp)
		return;

	prev_idx = nav_idx - 1;
	next_idx = nav_idx + 1;

	fprintf(fp, "\n---\n");
	if (prev_idx >= 0)
		fprintf(fp, "[< %s](%s.md)", nav_labels[prev_idx],
		    nav_titles[prev_idx]);
	else
		fprintf(fp, "< Start");
	fprintf(fp, " | [Index](index.md)");
	if (nav_titles[next_idx])
		fprintf(fp, " | [%s >](%s.md)", nav_labels[next_idx],
		    nav_titles[next_idx]);
	else
		fprintf(fp, " | End >");
	fprintf(fp, "\n");

	fclose(fp);
}

/* Escape pipe characters in markdown table cells */
static void
md_escape(FILE *fp, const char *s)
{
	while (*s) {
		if (*s == '|')
			fputc('\\', fp);
		if (*s == '\n') {
			fprintf(fp, "<br>");
			s++;
			continue;
		}
		fputc(*s, fp);
		s++;
	}
}

/* ======== Section Generators ======== */

/* ---- gen_index (index.md) ---- */

static void
gen_index(void)
{
	FILE *fp;
	time_t now;
	struct tm *tm;
	char datebuf[64];
	int i;

	fp = open_doc("index", "PCC ND-100 Backend Documentation", 0);
	if (!fp)
		return;

	time(&now);
	tm = localtime(&now);
	strftime(datebuf, sizeof(datebuf), "%Y-%m-%d %H:%M", tm);

	fprintf(fp, "Auto-generated documentation for the PCC cross-compiler "
	    "targeting the ND-100 minicomputer.\n\n");
	fprintf(fp, "**Generated**: %s\n\n", datebuf);
	fprintf(fp, "**Statistics**: %d templates, %d zzzcodes, "
	    "%d functions, %d operators\n\n",
	    ntemplates, nzzzcodes, nfuncs, nops);

	fprintf(fp, "## Table of Contents\n\n");
	for (i = 1; nav_titles[i]; i++)
		fprintf(fp, "%d. [%s](%s.md)\n", i, nav_labels[i],
		    nav_titles[i]);

	fprintf(fp, "\n## Related Documentation\n\n");
	fprintf(fp, "- [Documentation index](../README.md)\n");
	fprintf(fp, "- [Calling convention](../nd100-calling-convention.md)\n");
	fprintf(fp, "- [Large frames](../old/nd100-large-frames.md)\n");
	fprintf(fp, "- [Floating point](../nd100-floating-point.md)\n");
	fprintf(fp, "- [Bug fix log](../old/nd100-assembler-fixes.md)\n");
	fprintf(fp, "- [Test creation guide](../old/test-creation-guide.md)\n");

	close_doc(fp, 0);
	printf("  Generated index.md\n");
}

/* ---- gen_pipeline (01-pipeline.md) ---- */

static void
gen_pipeline(void)
{
	FILE *fp;

	fp = open_doc("01-pipeline", "How C Becomes Assembly", 1);
	if (!fp)
		return;

	fprintf(fp, "The PCC compilation pipeline transforms C source into "
	    "ND-100 assembly through\nseveral stages. Each stage is a "
	    "separate program communicating via pipes or\ntemporary files.\n\n");

	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart LR\n");
	fprintf(fp, "    subgraph Input\n");
	fprintf(fp, "        A[\"C Source\\n.c file\"]\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    subgraph CPP[\"Preprocessor\"]\n");
	fprintf(fp, "        B[\"nd100-nd-bsd-cpp\\ncc/cpp/\"]\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    subgraph CCOM[\"Compiler (ccom)\"]\n");
	fprintf(fp, "        C[\"Pass 1: Frontend\\ncc/ccom/ + arch/nd100/\"]\n");
	fprintf(fp, "        D[\"Pass 2: Backend\\nmip/ + arch/nd100/\"]\n");
	fprintf(fp, "        C -->|\"IR trees\"| D\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    subgraph CC2[\"Peephole\"]\n");
	fprintf(fp, "        E[\"nd100-nd-bsd-cc2\\ncc2/cc2.nd100.c\"]\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    subgraph Output\n");
	fprintf(fp, "        F[\"Assembly\\n.s file\"]\n");
	fprintf(fp, "    end\n\n");
	fprintf(fp, "    A -->|\"C text\"| B\n");
	fprintf(fp, "    B -->|\"preprocessed C\"| C\n");
	fprintf(fp, "    D -->|\"raw asm\"| E\n");
	fprintf(fp, "    E -->|\"optimized asm\"| F\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style C fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style D fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "    style E fill:#F3E5F5,stroke:#7B1FA2,color:#000\n");
	fprintf(fp, "    style F fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "## Stage Details\n\n");
	fprintf(fp, "| Stage | Binary | Source | Input | Output |\n");
	fprintf(fp, "|-------|--------|--------|-------|--------|\n");
	fprintf(fp, "| Preprocessor | nd100-nd-bsd-cpp | cc/cpp/ | "
	    "C source | Preprocessed C |\n");
	fprintf(fp, "| Compiler | nd100-nd-bsd-ccom | cc/ccom/ + arch/nd100/ + mip/ | "
	    "Preprocessed C | Raw assembly |\n");
	fprintf(fp, "| Peephole | nd100-nd-bsd-cc2 | cc2/cc2.nd100.c | "
	    "Raw assembly | Optimized assembly |\n");
	fprintf(fp, "| Assembler | nd100-as | (external) | "
	    "Assembly | Object file (.o) |\n");
	fprintf(fp, "| Linker | nd100-ld | (external) | "
	    "Object files | Executable (.out) |\n");

	close_doc(fp, 1);
	printf("  Generated 01-pipeline.md\n");
}

/* ---- gen_two_pass (02-two-pass.md) ---- */

static void
gen_two_pass(void)
{
	FILE *fp;

	fp = open_doc("02-two-pass", "Pass 1 / Pass 2 Architecture", 2);
	if (!fp)
		return;

	fprintf(fp, "PCC uses a two-pass compilation model within ccom. "
	    "Pass 1 is the frontend\n(parsing, type checking, tree building). "
	    "Pass 2 is the backend (template matching,\nregister allocation, "
	    "code emission).\n\n");

	fprintf(fp, "## Pass 1: Frontend\n\n");
	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart TD\n");
	fprintf(fp, "    A[\"cgram.y\\nYacc parser\"] --> B[\"buildtree()\\n"
	    "Build expression tree\"]\n");
	fprintf(fp, "    B --> C[\"optim()\\nConstant folding\"]\n");
	fprintf(fp, "    C --> D[\"clocal()\\nMachine-dependent\\n"
	    "tree transforms\"]\n");
	fprintf(fp, "    D --> E[\"ecomp()\\nEmit IR to pass 2\"]\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style C fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style D fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "    style E fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "**Key files**: `cgram.y` (parser), `trees.c` "
	    "(buildtree), `arch/nd100/local.c` (clocal)\n\n");

	fprintf(fp, "### clocal() Transformations\n\n");
	fprintf(fp, "The `clocal()` function in `arch/nd100/local.c` performs "
	    "ND-100-specific tree\nrewrites before IR emission:\n\n");
	fprintf(fp, "- **CLASSB pressure reduction**: `classb_reduce()` "
	    "extracts complex sub-expressions\n  into TEMPs when char pointer "
	    "operations would exhaust register pairs\n");
	fprintf(fp, "- **PCONV folding**: Folds `PCONV(ICON 0)` to `ICON 0` "
	    "for char pointer null comparisons\n");
	fprintf(fp, "- **FP operand extraction**: Extracts `SCONV(int->double)` "
	    "in FP arithmetic to TEMP\n");
	fprintf(fp, "- **Long conversion splitting**: Splits `long->char` into "
	    "`long->int->char`\n\n");

	fprintf(fp, "## Pass 2: Backend\n\n");
	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart TD\n");
	fprintf(fp, "    A[\"pass2_compile()\\nreader.c\"] --> B[\"myreader()\\n"
	    "ND100 pre-processing\"]\n");
	fprintf(fp, "    B --> C[\"TEMP->OREG\\nConvert temps to stack\"]\n");
	fprintf(fp, "    C --> D[\"canon()\\nOreg formation\"]\n");
	fprintf(fp, "    D --> E[\"optimize()\\noptim2.c\"]\n");
	fprintf(fp, "    E --> F[\"ngenregs()\\nRegister allocation\"]\n");
	fprintf(fp, "    F --> G[\"emit()\\nCode emission\"]\n");
	fprintf(fp, "    G --> H[\"gencode()\\nTemplate expansion\"]\n");
	fprintf(fp, "    H --> I[\"expand()\\nAssembly output\"]\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "    style C fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style D fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style E fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style F fill:#F3E5F5,stroke:#7B1FA2,color:#000\n");
	fprintf(fp, "    style G fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "    style H fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "    style I fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "**Key files**: `mip/reader.c` (pass2_compile, geninsn, "
	    "gencode, expand), `mip/regs.c` (ngenregs),\n"
	    "`arch/nd100/local2.c` (zzzcode, adrput, prologue)\n");

	close_doc(fp, 2);
	printf("  Generated 02-two-pass.md\n");
}

/* ---- gen_matching (03-matching.md) ---- */

static void
gen_matching(void)
{
	FILE *fp;

	fp = open_doc("03-matching",
	    "How PCC Picks Templates (Matching Algorithm)", 3);
	if (!fp)
		return;

	fprintf(fp, "When pass 2 needs to generate code for a tree node, "
	    "it searches `table.c`\nfor the best matching template. This "
	    "section explains that algorithm.\n\n");

	fprintf(fp, "## The qtable Fast Path\n\n");
	fprintf(fp, "At build time, `mip/mkext.c` generates `qtable[]` -- "
	    "an index that maps each\noperator code to the subset of "
	    "templates that handle it. This avoids scanning\nall ~%d "
	    "templates for every node.\n\n", ntemplates);

	fprintf(fp, "## Matching Entry Points\n\n");
	fprintf(fp, "Five functions in `mip/match.c` handle different "
	    "node categories:\n\n");
	fprintf(fp, "| Function | Node Type | Example |\n");
	fprintf(fp, "|----------|-----------|--------|\n");
	fprintf(fp, "| `findops()` | Binary operators | "
	    "PLUS, MINUS, MUL, AND |\n");
	fprintf(fp, "| `findasg()` | Assignments | ASSIGN |\n");
	fprintf(fp, "| `findumul()` | Dereferences | UMUL |\n");
	fprintf(fp, "| `findleaf()` | Leaf nodes | NAME, ICON, REG, OREG |\n");
	fprintf(fp, "| `finduni()` | Unary operators | SCONV, UMINUS, COMPL |\n");

	fprintf(fp, "\n## Matching Algorithm\n\n");
	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart TD\n");
	fprintf(fp, "    A[\"Node arrives with\\noperator + cookie\"] "
	    "--> B[\"Look up qtable[op]\\nGet candidate list\"]\n");
	fprintf(fp, "    B --> C{\"For each\\ncandidate\"}\n");
	fprintf(fp, "    C --> D[\"Check cookie\\n"
	    "(FOREFF/INAREG/etc)\"]\n");
	fprintf(fp, "    D -->|\"no match\"| C\n");
	fprintf(fp, "    D -->|\"match\"| E[\"Check types\\n"
	    "ttype(left) + ttype(right)\"]\n");
	fprintf(fp, "    E -->|\"no match\"| C\n");
	fprintf(fp, "    E -->|\"match\"| F[\"Check shapes\\n"
	    "tshape(left) + tshape(right)\"]\n");
	fprintf(fp, "    F -->|\"no match\"| C\n");
	fprintf(fp, "    F -->|\"match\"| G[\"Score: SRDIR=1\\n"
	    "SROREG=2, SRREG=3\"]\n");
	fprintf(fp, "    G --> H[\"Pick lowest\\nscore template\"]\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style C fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "    style D fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style E fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style F fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style G fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "    style H fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "## Shape Scoring\n\n");
	fprintf(fp, "Templates are scored by how much work is needed to "
	    "make operands fit:\n\n");
	fprintf(fp, "| Score | Constant | Meaning |\n");
	fprintf(fp, "|-------|----------|---------|\n");
	fprintf(fp, "| 1 | SRDIR | Direct match (operand already in right shape) |\n");
	fprintf(fp, "| 2 | SROREG | Can convert to OREG (call offstar) |\n");
	fprintf(fp, "| 3 | SRREG | Must load into register (call geninsn recursively) |\n");

	fprintf(fp, "\n## Shape Conversion\n\n");
	fprintf(fp, "When a template needs an operand in a shape it's not "
	    "currently in:\n\n");
	fprintf(fp, "- **SRREG**: `geninsn()` is called recursively to "
	    "compute the operand into a register\n");
	fprintf(fp, "- **SROREG**: `offstar()` (in `arch/nd100/order.c`) "
	    "converts UMUL addresses to OREG form\n");
	fprintf(fp, "- **NEEDS constraints** are checked during register "
	    "allocation, not during matching\n");

	close_doc(fp, 3);
	printf("  Generated 03-matching.md\n");
}

/* ---- gen_templates (04-templates.md) ---- */

static void
gen_templates(void)
{
	FILE *fp;
	int i, j;

	fp = open_doc("04-templates",
	    "Template Table Reference (table.c)", 4);
	if (!fp)
		return;

	fprintf(fp, "This section documents all %d entries in "
	    "`arch/nd100/table.c`.\nEach template tells PCC how to generate "
	    "ND-100 assembly for a specific\ncombination of operator, operand "
	    "shapes, and types.\n\n", ntemplates);

	fprintf(fp, "See [Template Format](05-template-format.md) for how "
	    "to read assembly strings.\n");
	fprintf(fp, "See [Zzzcode Reference](06-zzzcodes.md) for what "
	    "each `ZX` code does.\n\n");

	for (i = 0; i < ntemplates; i++) {
		struct template_entry *t = &templates[i];

		/* Skip dummy first entry */
		if (strcmp(t->op, "-1") == 0)
			continue;

		/* Skip DF() default entries - document them briefly */
		if (startswith(t->visit, "DF(")) {
			fprintf(fp, "### %s (default)\n\n", t->op);
			fprintf(fp, "- **Line**: %d\n", t->line);
			fprintf(fp, "- **Type**: Default/fallback entry "
			    "(%s)\n\n", t->visit);
			continue;
		}

		/* Section header */
		if (t->doc[0]) {
			fprintf(fp, "### %s -- %s\n\n", t->op,
			    t->doc);
		} else {
			const char *opdesc = op_desc_by_name(t->op);
			if (opdesc)
				fprintf(fp, "### %s (%s) %s -> %s\n\n",
				    t->op, opdesc,
				    t->ltype[0] ? t->ltype : "?",
				    t->visit);
			else
				fprintf(fp, "### %s %s -> %s\n\n",
				    t->op,
				    t->ltype[0] ? t->ltype : "?",
				    t->visit);
		}

		fprintf(fp, "- **Line**: %d\n", t->line);

		if (t->example[0])
			fprintf(fp, "- **C example**: `%s`\n", t->example);

		fprintf(fp, "- **Cookie**: %s\n", t->visit);

		if (t->lshape[0])
			fprintf(fp, "- **Left**: %s %s\n",
			    t->lshape, t->ltype);
		if (t->rshape[0])
			fprintf(fp, "- **Right**: %s %s\n",
			    t->rshape, t->rtype);

		if (t->needs_raw[0] && strcmp(t->needs_raw, "0") != 0) {
			fprintf(fp, "- **NEEDS**: `%s`\n", t->needs_raw);
			if (t->nntok > 0) {
				fprintf(fp, "  - ");
				for (j = 0; j < t->nntok; j++) {
					if (j > 0) fprintf(fp, "; ");
					fprintf(fp, "%s", t->ntok[j].english);
				}
				fprintf(fp, "\n");
			}
		}

		fprintf(fp, "- **Rewrite**: %s\n", t->rewrite);

		if (t->asmstr[0]) {
			fprintf(fp, "- **Assembly**:\n");
			fprintf(fp, "  ```\n");
			/* Print assembly with escaped newlines expanded */
			{
				const char *p;
				fprintf(fp, "  ");
				for (p = t->asmstr; *p; p++) {
					if (*p == '\\' && p[1] == 'n') {
						fprintf(fp, "\n  ");
						p++;
					} else if (*p == '\\' && p[1] == 't') {
						fprintf(fp, "\t");
						p++;
					} else {
						fputc(*p, fp);
					}
				}
				fprintf(fp, "\n");
			}
			fprintf(fp, "  ```\n");

			/* Annotated assembly breakdown */
			{
				char annot[MAX_ASM * 4];
				annotate_asm(t->asmstr, annot,
				    sizeof(annot));
				if (annot[0]) {
					fprintf(fp, "- **Annotated**:\n");
					fprintf(fp, "  ```\n");
					fprintf(fp, "%s", annot);
					fprintf(fp, "  ```\n");
				}
			}
		}

		if (t->nzz > 0) {
			fprintf(fp, "- **Zzzcodes used**: ");
			for (j = 0; j < t->nzz; j++) {
				if (j > 0) fprintf(fp, ", ");
				fprintf(fp, "[Z%c](06-zzzcodes.md#z%c)",
				    t->zzused[j], t->zzused[j]);
			}
			fprintf(fp, "\n");
		}

		if (t->comment[0] && !t->doc[0]) {
			fprintf(fp, "- **Note**: ");
			md_escape(fp, t->comment);
			fprintf(fp, "\n");
		}

		fprintf(fp, "\n");
	}

	close_doc(fp, 4);
	printf("  Generated 04-templates.md\n");
}

/* ---- gen_template_format (05-template-format.md) ---- */

static void
gen_template_format(void)
{
	FILE *fp;

	fp = open_doc("05-template-format",
	    "How to Read Template Assembly Strings", 5);
	if (!fp)
		return;

	fprintf(fp, "Template strings in `table.c` contain a mix of literal "
	    "assembly text and\nspecial codes that PCC's `expand()` function "
	    "(in `mip/match.c`) interprets at\ncode generation time.\n\n");

	fprintf(fp, "## Key Insight\n\n");
	fprintf(fp, "ND-100 assembly mnemonics are **always lowercase** "
	    "(`lda`, `sta`, `copy`, `skp`).\nSpecial codes are **uppercase** "
	    "single letters. This means there is zero\nambiguity in template "
	    "strings.\n\n");

	fprintf(fp, "## Special Code Reference\n\n");
	fprintf(fp, "| Code | Function | Description |\n");
	fprintf(fp, "|------|----------|-------------|\n");
	fprintf(fp, "| `AL` | `adrput(left)` | Emit address of left operand "
	    "(e.g., `,b -2` or `i [.word _foo]`) |\n");
	fprintf(fp, "| `AR` | `adrput(right)` | Emit address of right operand |\n");
	fprintf(fp, "| `A1` | `adrput(resc[0])` | Emit address of escape "
	    "register 1 |\n");
	fprintf(fp, "| `A2` | `adrput(resc[1])` | Emit address of escape "
	    "register 2 |\n");
	fprintf(fp, "| `A3` | `adrput(resc[2])` | Emit address of escape "
	    "register 3 |\n");
	fprintf(fp, "| `CL` | `conput(left)` | Emit constant value of "
	    "left operand |\n");
	fprintf(fp, "| `CR` | `conput(right)` | Emit constant value of "
	    "right operand |\n");
	fprintf(fp, "| `UL` | `upput(left)` | Emit upper word address of "
	    "left operand |\n");
	fprintf(fp, "| `UR` | `upput(right)` | Emit upper word address of "
	    "right operand |\n");
	fprintf(fp, "| `ZX` | `zzzcode(p,'X')` | Call zzzcode with letter X "
	    "(see [Zzzcode Reference](06-zzzcodes.md)) |\n");
	fprintf(fp, "| `F` | (FOREFF) | Delete this line if computing for "
	    "effects only |\n");
	fprintf(fp, "| `\\n` | newline | End of assembly line |\n");
	fprintf(fp, "| `\\t` | tab | Field separator in assembly |\n");

	fprintf(fp, "\n## The getlr() Selectors\n\n");
	fprintf(fp, "The letter after `A`, `C`, or `U` selects which "
	    "operand:\n\n");
	fprintf(fp, "| Selector | Meaning |\n");
	fprintf(fp, "|----------|---------|\n");
	fprintf(fp, "| `L` | Left child of current node |\n");
	fprintf(fp, "| `R` | Right child of current node |\n");
	fprintf(fp, "| `1` | Escape register 1 (RESC1) |\n");
	fprintf(fp, "| `2` | Escape register 2 (RESC2) |\n");
	fprintf(fp, "| `3` | Escape register 3 (RESC3) |\n");
	fprintf(fp, "| `D` | Current node itself |\n");

	fprintf(fp, "\n## Worked Example\n\n");
	fprintf(fp, "Template string: `\"Zf\\tldZA UL\\t\\t# (u)long mem -> "
	    "int\\n\"`\n\n");
	fprintf(fp, "| Part | Type | Output |\n");
	fprintf(fp, "|------|------|--------|\n");
	fprintf(fp, "| `Zf` | zzzcode | Fix OREG base: copy A/T to X |\n");
	fprintf(fp, "| `\\t` | literal | Tab character |\n");
	fprintf(fp, "| `ld` | literal | \"ld\" |\n");
	fprintf(fp, "| `ZA` | zzzcode | Register name suffix (a/t/x) |\n");
	fprintf(fp, "| ` ` | literal | Space |\n");
	fprintf(fp, "| `UL` | upput | Upper word address of left operand |\n");
	fprintf(fp, "| `\\t\\t` | literal | Two tabs |\n");
	fprintf(fp, "| `# ...` | literal | Assembly comment |\n");
	fprintf(fp, "| `\\n` | literal | Newline |\n");

	fprintf(fp, "\nIf left operand is at B-2 (a long), this might "
	    "produce:\n```\n\tlda ,b -2\t\t# (u)long mem -> int\n```\n");

	close_doc(fp, 5);
	printf("  Generated 05-template-format.md\n");
}

/* ---- gen_zzzcodes (06-zzzcodes.md) ---- */

static void
gen_zzzcodes(void)
{
	FILE *fp;
	int i, j;

	fp = open_doc("06-zzzcodes",
	    "Zzzcode Reference (local2.c)", 6);
	if (!fp)
		return;

	fprintf(fp, "Zzzcodes are single-letter codes in template assembly "
	    "strings that invoke\ncustom code generation in "
	    "`arch/nd100/local2.c:zzzcode()`. When `expand()`\nencounters "
	    "`ZX` in a template, it calls `zzzcode(p, 'X')`.\n\n");

	fprintf(fp, "## Summary\n\n");
	fprintf(fp, "| Letter | Line | Description | Templates |\n");
	fprintf(fp, "|--------|------|-------------|----------|\n");
	for (i = 0; i < nzzzcodes; i++) {
		fprintf(fp, "| [Z%c](#z%c) | %d | ",
		    zzzcodes[i].letter, zzzcodes[i].letter,
		    zzzcodes[i].line);
		md_escape(fp, zzzcodes[i].comment);
		fprintf(fp, " | %d templates |\n", zzzcodes[i].nrefs);
	}

	fprintf(fp, "\n## Detailed Reference\n\n");

	for (i = 0; i < nzzzcodes; i++) {
		fprintf(fp, "### Z%c\n\n", zzzcodes[i].letter);
		fprintf(fp, "- **Letter**: `%c`\n", zzzcodes[i].letter);
		fprintf(fp, "- **Line**: `arch/nd100/local2.c:%d`\n",
		    zzzcodes[i].line);
		fprintf(fp, "- **Description**: %s\n",
		    zzzcodes[i].comment[0] ? zzzcodes[i].comment :
		    "(no inline comment)");

		if (zzzcodes[i].nrefs > 0) {
			fprintf(fp, "- **Used by templates**: ");
			for (j = 0; j < zzzcodes[i].nrefs; j++) {
				int ti = zzzcodes[i].tmpl_refs[j];
				if (j > 0) fprintf(fp, ", ");
				fprintf(fp, "[#%d %s](04-templates.md#%d-%s)",
				    ti, templates[ti].op,
				    ti, templates[ti].op);
			}
			fprintf(fp, "\n");
		}
		fprintf(fp, "\n");
	}

	close_doc(fp, 6);
	printf("  Generated 06-zzzcodes.md\n");
}

/* ---- gen_functions (07-functions.md) ---- */

/* Key functions we want to document with descriptions */
static const struct {
	const char *name;
	const char *description;
} key_funcs[] = {
	{"clocal", "Machine-dependent tree transformations (Pass 1). "
	    "Rewrites expression trees before IR emission."},
	{"offcon", "Convert bit offset to address offset for struct "
	    "member access."},
	{"ninval", "Emit initialized data for global/static variables."},
	{"defzero", "Emit BSS (uninitialized data) allocations via "
	    ".comm/.local directives."},
	{"classb_reduce", "Register pressure reduction for char pointer "
	    "expressions. Extracts sub-expressions to TEMPs."},
	{"mycallspec", "Set up function calling convention: which registers "
	    "for arguments and return values."},
	{"notoff", "Check if an offset is legal for OREG (register+offset) "
	    "addressing. ND-100 B-relative range: [-128, 127]."},
	{"offstar", "Convert UMUL address into OREG form, or materialize "
	    "address into register."},
	{"shumul", "Shape matching for UMUL nodes: returns SROREG or SRNOPE."},
	{"adrput", "Emit an address operand in ND-100 assembly format "
	    "(B-relative, indirect, NAME)."},
	{"conput", "Emit a constant or symbol reference in assembly format."},
	{"prologue", "Generate function entry code: ldt NNN (P-relative, "
	    "I-space safe for split I/D), copy sl da, jpl csav. "
	    "Computes actual_NNN (true value, not clamped), spill detection "
	    "for far-zone indirect B-relative, literal fence."},
	{"eoftn", "Generate function exit code: struct return handling."},
	{"zzzcode", "Dispatch table for template assembly special codes "
	    "(40+ cases)."},
	{"COLORMAP", "Register allocation feasibility check: can the "
	    "interference graph be colored?"},
	{"myreader", "ND-100 pre-processing of IR before register "
	    "allocation. Computes spill state."},
	{"rmove", "Generate register-to-register move instructions."},
	{"hopcode", "Emit branch instruction for comparison operator."},
	{"twolcomp", "Generate code for 32-bit long comparisons "
	    "AND char pointer comparisons (MSW-first word-by-word). "
	    "Used by Zv zzzcode for charptr EQ/NE/LT/GT/LE/GE."},
	{"classb_demote_excess", "Whole-function pass to demote excess "
	    "CLASSB TEMPs to CLASSA when possible."},
	{"fun_leave", "Generate function return sequence with register restore."},
	{NULL, NULL}
};

static void
gen_functions(void)
{
	FILE *fp;
	int i, j;

	fp = open_doc("07-functions",
	    "Key Functions Inventory", 7);
	if (!fp)
		return;

	fprintf(fp, "This section documents the most important functions "
	    "in the ND-100 backend.\n\n");

	for (i = 0; key_funcs[i].name; i++) {
		/* Find this function in our parsed list */
		int found = 0;
		for (j = 0; j < nfuncs; j++) {
			if (strcmp(funcs[j].name, key_funcs[i].name) == 0) {
				fprintf(fp, "### %s()\n\n", funcs[j].name);
				fprintf(fp, "- **File**: `%s:%d`\n",
				    funcs[j].file, funcs[j].line);
				fprintf(fp, "- **Returns**: `%s`\n",
				    funcs[j].rettype);
				if (funcs[j].is_static)
					fprintf(fp, "- **Scope**: static\n");
				fprintf(fp, "- **Description**: %s\n\n",
				    key_funcs[i].description);
				found = 1;
				break;
			}
		}
		if (!found) {
			fprintf(fp, "### %s()\n\n", key_funcs[i].name);
			fprintf(fp, "- **Description**: %s\n",
			    key_funcs[i].description);
			fprintf(fp, "- *(not found in parsed files)*\n\n");
		}
	}

	close_doc(fp, 7);
	printf("  Generated 07-functions.md\n");
}

/* ---- gen_operators (08-operators.md) ---- */

static void
gen_operators(void)
{
	FILE *fp;
	int i;

	fp = open_doc("08-operators",
	    "Operators, Node Types, and Shapes", 8);
	if (!fp)
		return;

	fprintf(fp, "## Operator Codes (node.h)\n\n");
	fprintf(fp, "Every node in PCC's expression tree has an operator "
	    "code (`n_op`).\n\n");
	fprintf(fp, "| Code | Name | Description |\n");
	fprintf(fp, "|------|------|-------------|\n");
	for (i = 0; i < nops; i++)
		fprintf(fp, "| %s | %s | %s |\n",
		    ops[i].value, ops[i].name, ops[i].description);

	fprintf(fp, "\n## Shapes (pass2.h)\n\n");
	fprintf(fp, "Shapes describe where an operand currently lives "
	    "or must be placed.\n\n");
	fprintf(fp, "| Name | Value | Description |\n");
	fprintf(fp, "|------|-------|-------------|\n");
	for (i = 0; i < nshapes; i++)
		fprintf(fp, "| %s | %s | %s |\n",
		    shapes[i].name, shapes[i].value, shapes[i].description);

	fprintf(fp, "\n## Types (pass2.h)\n\n");
	fprintf(fp, "Type masks specify what C types a template operand "
	    "can match.\nMultiple types are OR'd together "
	    "(e.g., `TINT|TUNSIGNED`).\n\n");
	fprintf(fp, "| Name | Value | C Type |\n");
	fprintf(fp, "|------|-------|--------|\n");
	for (i = 0; i < ntypes; i++)
		fprintf(fp, "| %s | %s | %s |\n",
		    types[i].name, types[i].value, types[i].description);

	fprintf(fp, "\n### Common Type Combinations (table.c)\n\n");
	fprintf(fp, "| Macro | Expansion | Meaning |\n");
	fprintf(fp, "|-------|-----------|--------|\n");
	fprintf(fp, "| TWORD | TINT\\|TUNSIGNED | Any word-sized integer |\n");
	fprintf(fp, "| ANYSIGNED | TINT\\|TLONG\\|TSHORT\\|TCHAR | "
	    "Any signed type |\n");
	fprintf(fp, "| ANYUSIGNED | TUNSIGNED\\|TULONG\\|TUSHORT\\|TUCHAR | "
	    "Any unsigned type |\n");
	fprintf(fp, "| ANYFIXED | ANYSIGNED\\|ANYUSIGNED | "
	    "Any integer type |\n");

	fprintf(fp, "\n## Result Cookies (pass2.h)\n\n");
	fprintf(fp, "Cookies tell PCC where the result of an operation "
	    "should end up.\n\n");
	fprintf(fp, "| Name | Value | Description |\n");
	fprintf(fp, "|------|-------|-------------|\n");
	for (i = 0; i < nresults; i++)
		fprintf(fp, "| %s | %s | %s |\n",
		    results[i].name, results[i].value,
		    results[i].description);

	fprintf(fp, "\n## Rewrite Codes (pass2.h)\n\n");
	fprintf(fp, "Rewrite codes tell PCC which operand holds the "
	    "result after code emission.\n\n");
	fprintf(fp, "| Name | Value | Description |\n");
	fprintf(fp, "|------|-------|-------------|\n");
	for (i = 0; i < nrewrites; i++)
		fprintf(fp, "| %s | %s | %s |\n",
		    rewrites[i].name, rewrites[i].value,
		    rewrites[i].description);

	fprintf(fp, "\n## NODE Structure\n\n");
	fprintf(fp, "The fundamental data structure in PCC "
	    "(defined in `mip/node.h`):\n\n");
	fprintf(fp, "| Field | Type | Description |\n");
	fprintf(fp, "|-------|------|-------------|\n");
	fprintf(fp, "| `n_op` | int | Operator code (see table above) |\n");
	fprintf(fp, "| `n_type` | TWORD | Data type of this node |\n");
	fprintf(fp, "| `n_qual` | TWORD | Type qualifiers |\n");
	fprintf(fp, "| `n_reg` | int | Assigned register (pass 2) |\n");
	fprintf(fp, "| `n_left` | NODE* | Left child |\n");
	fprintf(fp, "| `n_right` | NODE* | Right child |\n");
	fprintf(fp, "| `n_val` | CONSZ | Constant value (for ICON) |\n");
	fprintf(fp, "| `n_rval` | int | Register number (for REG) |\n");
	fprintf(fp, "| `n_name` | char* | Symbol name (for NAME/ICON) |\n");

	close_doc(fp, 8);
	printf("  Generated 08-operators.md\n");
}

/* ---- gen_registers (09-registers.md) ---- */

static void
gen_registers(void)
{
	FILE *fp;

	fp = open_doc("09-registers",
	    "ND-100 Register Model", 9);
	if (!fp)
		return;

	fprintf(fp, "The ND-100 has 7 programmer-visible registers. PCC can "
	    "allocate 4 of them\n(A, D, T, X) for expression evaluation. "
	    "B and L are reserved for the\nstack frame. P is the program "
	    "counter. The 4 allocatable registers form\noverlapping pairs "
	    "and triples that are critical for register allocation.\n\n");

	fprintf(fp, "```mermaid\n");
	fprintf(fp, "block-beta\n");
	fprintf(fp, "    columns 7\n");
	fprintf(fp, "    A[\"A\"]:1\n");
	fprintf(fp, "    D[\"D\"]:1\n");
	fprintf(fp, "    T[\"T\"]:1\n");
	fprintf(fp, "    X[\"X\"]:1\n");
	fprintf(fp, "    B[\"B\"]:1\n");
	fprintf(fp, "    L[\"L\"]:1\n");
	fprintf(fp, "    P[\"P\"]:1\n");
	fprintf(fp, "    AD[\"AD pair\\n32-bit long\"]:2\n");
	fprintf(fp, "    TX[\"TX pair\\nchar* ptr\"]:2\n");
	fprintf(fp, "    BLP[\"B, L, P\\nframe + PC\"]:3\n");
	fprintf(fp, "    ADT[\"ADT triple\\n48-bit float\"]:3\n");
	fprintf(fp, "    space:4\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style D fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style T fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style X fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#E0F2F1,stroke:#00695C,color:#000\n");
	fprintf(fp, "    style L fill:#E0F2F1,stroke:#00695C,color:#000\n");
	fprintf(fp, "    style P fill:#E0F2F1,stroke:#00695C,color:#000\n");
	fprintf(fp, "    style AD fill:#F3E5F5,stroke:#7B1FA2,color:#000\n");
	fprintf(fp, "    style TX fill:#F3E5F5,stroke:#7B1FA2,color:#000\n");
	fprintf(fp, "    style BLP fill:#E0F2F1,stroke:#00695C,color:#000\n");
	fprintf(fp, "    style ADT fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "**Color key:** "
	    "Blue = CLASSA (allocatable singles), "
	    "Purple = CLASSB (allocatable pairs), "
	    "Orange = CLASSC (allocatable triple), "
	    "Teal = non-allocatable (frame/PC).\n\n");

	fprintf(fp, "## Register Details\n\n");
	fprintf(fp, "| Register | Number | Class | Size | Usage |\n");
	fprintf(fp, "|----------|--------|-------|------|-------|\n");
	fprintf(fp, "| A | 0 | CLASSA | 16-bit | Accumulator, MSW of AD pair |\n");
	fprintf(fp, "| D | 1 | CLASSA | 16-bit | LSW of AD pair |\n");
	fprintf(fp, "| T | 2 | CLASSA | 16-bit | MSW of TX pair, part of ADT triple |\n");
	fprintf(fp, "| X | 3 | CLASSA | 16-bit | Index, LSW of TX pair |\n");
	fprintf(fp, "| L | 4 | - | 16-bit | Return address / link (not allocatable) |\n");
	fprintf(fp, "| B | 5 | - | 16-bit | Frame pointer (not allocatable) |\n");
	fprintf(fp, "| P | 6 | - | 16-bit | Program counter (not allocatable) |\n");
	fprintf(fp, "| AD | 7 | CLASSB | 32-bit | Long words (A=MSW, D=LSW) |\n");
	fprintf(fp, "| ADT | 8 | CLASSC | 48-bit | Float/double (T,A,D) |\n");
	fprintf(fp, "| TX | 9 | CLASSB | 32-bit | Char pointer (T=word addr, X=byte offset) |\n");

	fprintf(fp, "\n## B as Frame Pointer AND Stack Pointer "
	    "(PDP-11 R5/R6 Mapping)\n\n");
	fprintf(fp, "The PDP-11, which BSD was originally written for, has "
	    "two separate registers\nfor stack management:\n\n");
	fprintf(fp, "- **R5** = frame pointer (BP) -- points to the current "
	    "stack frame\n");
	fprintf(fp, "- **R6** = stack pointer (SP) -- points to the top of "
	    "the stack\n\n");
	fprintf(fp, "The ND-100 has **no separate hardware stack pointer "
	    "register**. The B register\nserves as the **frame pointer**, "
	    "and there is no equivalent of the PDP-11's R6.\n"
	    "The entire \"stack\" is managed through B and the csav/cret "
	    "frame chain:\n\n");
	fprintf(fp, "- **csav** computes `new_B = old_B - (frame_size + 2)`"
	    ", which effectively\n  \"grows the stack\" downward and sets B "
	    "to point at the new frame.\n");
	fprintf(fp, "- **cret** restores the saved old_B from the frame, "
	    "which \"pops\" the frame.\n");
	fprintf(fp, "- All local variables and arguments are accessed via "
	    "B-relative addressing\n  (e.g., `,b -1` for locals, `,b 2` "
	    "for arguments).\n\n");
	fprintf(fp, "Because B serves **both** the frame pointer and stack "
	    "pointer roles, the BSD\nkernel's PDP-11 register constants "
	    "must map as follows:\n\n");
	fprintf(fp, "| PDP-11 | Role | ND-100 Mapping |\n");
	fprintf(fp, "|--------|------|----------------|\n");
	fprintf(fp, "| R5 | Frame pointer | B (REG_B) |\n");
	fprintf(fp, "| R6 | Stack pointer | B (REG_B) |\n\n");
	fprintf(fp, "**Both R5 and R6 map to B.** This is correct because "
	    "there is no separate SP\non the ND-100 -- B is the only "
	    "register that tracks stack position.\n\n");
	fprintf(fp, "This mapping matters in BSD kernel code such as "
	    "`exec()`, which sets\n`u.u_ar0[R6] = ap` to point the user "
	    "stack pointer at the argc/argv layout it\nbuilt. On the ND-100,"
	    " this sets B to that address, which is exactly what crt0\n"
	    "expects -- it reads argc and argv from B-relative offsets.\n\n");
	fprintf(fp, "The ND-100 does have a hardware stack mechanism (the L "
	    "register used by\n`bsav`/`bret` instructions, and the "
	    "ENTR/LEAVE frame model), but PCC and the\nBSD port do not use "
	    "them. The csav/cret software frame chain is used instead\n"
	    "because it has only 2 words of overhead per frame versus 128 "
	    "words for the\nhardware ENTR model. See "
	    "[Calling Convention](../nd100-calling-convention.md) for full\ndetails "
	    "on the csav/cret frame layout.\n");

	fprintf(fp, "\n## Register Overlap\n\n");
	fprintf(fp, "Allocating a pair/triple **consumes** its component "
	    "registers:\n\n");
	fprintf(fp, "- Allocating **AD** locks out A, D, and ADT\n");
	fprintf(fp, "- Allocating **TX** locks out T, X, and ADT\n");
	fprintf(fp, "- Allocating **ADT** locks out A, D, T, AD, and TX\n");
	fprintf(fp, "- **2 CLASSB pairs = all 4 CLASSA registers consumed** "
	    "-> zero free\n\n");
	fprintf(fp, "This is why char pointer expressions can cause "
	    "COLORMAP failures.\n");

	fprintf(fp, "\n## Return Registers\n\n");
	fprintf(fp, "| C Type | Return Register |\n");
	fprintf(fp, "|--------|----------------|\n");
	fprintf(fp, "| int, unsigned, pointer | A (RegA) |\n");
	fprintf(fp, "| long, unsigned long | AD (RegAD) |\n");
	fprintf(fp, "| float, double | ADT (RegADT) |\n");
	fprintf(fp, "| char* | TX (RegTX) |\n");

	close_doc(fp, 9);
	printf("  Generated 09-registers.md\n");
}

/* ---- gen_oreg (10-oreg.md) ---- */

static void
gen_oreg(void)
{
	FILE *fp;

	fp = open_doc("10-oreg",
	    "OREG Formation Pipeline", 10);
	if (!fp)
		return;

	fprintf(fp, "OREG (Offset + REGister) nodes represent memory "
	    "accesses like `variable ,b -5`\n(B-relative addressing). "
	    "This section explains how PCC creates them.\n\n");

	fprintf(fp, "```mermaid\n");
	fprintf(fp, "sequenceDiagram\n");
	fprintf(fp, "    participant P1 as Pass 1\n");
	fprintf(fp, "    participant Canon as canon()\n");
	fprintf(fp, "    participant Oreg2 as oreg2()\n");
	fprintf(fp, "    participant NotOff as notoff()\n");
	fprintf(fp, "    participant Make as ormake()\n");
	fprintf(fp, "    participant Star as offstar()\n\n");
	fprintf(fp, "    P1->>Canon: UMUL(PLUS(REG_B, ICON_off))\n");
	fprintf(fp, "    Canon->>Oreg2: Try to form OREG\n");
	fprintf(fp, "    Oreg2->>NotOff: Is offset legal?\n");
	fprintf(fp, "    alt offset in [-128, 127]\n");
	fprintf(fp, "        NotOff-->>Oreg2: Yes (0)\n");
	fprintf(fp, "        Oreg2->>Make: Convert to OREG\n");
	fprintf(fp, "        Make-->>Canon: OREG(B, offset)\n");
	fprintf(fp, "    else offset out of range\n");
	fprintf(fp, "        NotOff-->>Oreg2: No (1)\n");
	fprintf(fp, "        Note over Star: offstar() loads<br/>address "
	    "into register\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "## Offset Limits\n\n");
	fprintf(fp, "ND-100 B-relative addressing uses an 8-bit signed "
	    "displacement: **[-128, 127]**.\n\n");
	fprintf(fp, "- **Near zone**: offsets within the limit -> direct "
	    "B-relative OREG\n");
	fprintf(fp, "- **Far zone**: offsets outside the limit -> "
	    "spill mechanism redirects to static area\n\n");
	fprintf(fp, "See [Spill Mechanism](12-spill.md) for how far-zone "
	    "accesses are handled.\n");

	close_doc(fp, 10);
	printf("  Generated 10-oreg.md\n");
}

/* ---- gen_charptr (11-charptr.md) ---- */

static void
gen_charptr(void)
{
	FILE *fp;
	int i;

	fp = open_doc("11-charptr",
	    "Char Pointer System", 11);
	if (!fp)
		return;

	fprintf(fp, "The ND-100 is a **word-addressed** machine. Bytes "
	    "don't have native addresses.\nChar pointers require special "
	    "2-word representation and runtime helpers.\n\n");

	fprintf(fp, "## char* Representation\n\n");
	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart LR\n");
	fprintf(fp, "    subgraph CharPtr[\"char* (2 words)\"]\n");
	fprintf(fp, "        T[\"T register\\nWord address\"]\n");
	fprintf(fp, "        X[\"X register\\nByte offset (0 or 1)\"]\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    subgraph Mem[\"Memory word\"]\n");
	fprintf(fp, "        HI[\"High byte\\n(offset 0)\"]\n");
	fprintf(fp, "        LO[\"Low byte\\n(offset 1)\"]\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    T -->|\"points to\"| Mem\n");
	fprintf(fp, "    X -->|\"selects\"| HI\n");
	fprintf(fp, "    X -->|\"selects\"| LO\n\n");
	fprintf(fp, "    style T fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style X fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style HI fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "    style LO fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "## Byte Access Instructions\n\n");
	fprintf(fp, "| Instruction | Operation | Description |\n");
	fprintf(fp, "|-------------|-----------|-------------|\n");
	fprintf(fp, "| `lbyt` | `A = mem[T][X]` | Load byte selected "
	    "by T (word addr) and X (byte index) |\n");
	fprintf(fp, "| `sbyt` | `mem[T][X] = A` | Store byte from A "
	    "to location selected by T,X |\n");

	fprintf(fp, "\n## Runtime Helpers\n\n");
	fprintf(fp, "| Function | Operation | Description |\n");
	fprintf(fp, "|----------|-----------|-------------|\n");
	fprintf(fp, "| `cptr_add` | `TX += n` | Add integer to char pointer |\n");
	fprintf(fp, "| `cptr_sub` | `TX -= n` | Subtract integer from char pointer |\n");

	fprintf(fp, "\n## Register Pressure Problem\n\n");
	fprintf(fp, "Each char pointer needs a CLASSB pair (TX or AD). "
	    "With only 2 CLASSB pairs\navailable, expressions with "
	    "multiple char pointers can exhaust registers.\n\n");
	fprintf(fp, "**COLORMAP** checks if the register interference "
	    "graph can be colored. When it\ncannot (too many live CLASSB "
	    "values), compilation fails.\n\n");

	fprintf(fp, "## classb_reduce() Levels\n\n");
	fprintf(fp, "The `classb_reduce()` function in `arch/nd100/local.c` "
	    "extracts sub-expressions\nto TEMPs to reduce register "
	    "pressure:\n\n");

	for (i = 0; i < nclassb_levels; i++) {
		fprintf(fp, "- **Level %d** (line %d): %s\n",
		    classb_levels[i].level,
		    classb_levels[i].line,
		    classb_levels[i].description[0] ?
		    classb_levels[i].description :
		    "(see source)");
	}

	close_doc(fp, 11);
	printf("  Generated 11-charptr.md\n");
}

/* ---- gen_spill (12-spill.md) ---- */

static void
gen_spill(void)
{
	FILE *fp;

	fp = open_doc("12-spill",
	    "Large Frame Support (Far-Zone Indirect Access)", 12);
	if (!fp)
		return;

	fprintf(fp, "When a function's stack frame exceeds the ND-100 "
	    "8-bit displacement limit\n(127 words), variables in the "
	    "**far zone** are accessed via indirect B-relative\n"
	    "addressing (`op i ,b -3`). The frame stays entirely on "
	    "the stack (re-entrant).\n\n");

	fprintf(fp, "## csav Calling Convention\n\n");
	fprintf(fp, "Every C function uses the csav/cret prologue/epilogue "
	    "pair.\n"
	    "The caller prepares arguments, then the callee executes a "
	    "4-instruction\nprologue that calls csav to set up the "
	    "frame.\n\n");

	/* Diagram: Function call sequence flow */
	fprintf(fp, "```mermaid\n");
	fprintf(fp, "%%%%{init: {'theme': 'base', 'themeVariables': {"
	    "'primaryColor': '#E3F2FD', 'primaryBorderColor': '#0D47A1',"
	    "'secondaryColor': '#E0F7FA', 'secondaryBorderColor': '#00838F',"
	    "'tertiaryColor': '#F3E5F5', 'tertiaryBorderColor': '#7B1FA2'"
	    "}}}%%%%\n");
	fprintf(fp, "sequenceDiagram\n");
	fprintf(fp, "    participant C as Caller\n");
	fprintf(fp, "    participant F as Callee Entry\n");
	fprintf(fp, "    participant S as csav\n");
	fprintf(fp, "    participant B as Function Body\n");
	fprintf(fp, "    participant R as cret\n");
	fprintf(fp, "    Note over C: Store args at<br/>B-(NNN+1)..B-(NNN+n)\n");
	fprintf(fp, "    C->>F: jpl i [.word _func]\n");
	fprintf(fp, "    Note over F: ldt [.word NNN]<br/>copy sl da\n");
	fprintf(fp, "    F->>S: jpl i [.word csav]\n");
	fprintf(fp, "    Note over S: Compute new_B =<br/>"
	    "old_B - caller_NNN - 3\n");
	fprintf(fp, "    Note over S: Store old_B, ret_addr,<br/>"
	    "callee_NNN in frame\n");
	fprintf(fp, "    Note over S: B = new_B\n");
	fprintf(fp, "    S->>B: exit (skip .word, jmp Lcode)\n");
	fprintf(fp, "    Note over B: Execute function<br/>"
	    "locals at B-7..<br/>args at B+2..\n");
	fprintf(fp, "    B->>R: jmp i [.word cret]\n");
	fprintf(fp, "    Note over R: A = return value<br/>"
	    "Restore B, L from frame\n");
	fprintf(fp, "    R->>C: exit (PC = saved L)\n");
	fprintf(fp, "```\n\n");

	/* Diagram: Stack frame spatial layout */
	fprintf(fp, "```mermaid\n");
	fprintf(fp, "%%%%{init: {'theme': 'base', 'themeVariables': {"
	    "'primaryColor': '#E3F2FD', 'primaryBorderColor': '#0D47A1'"
	    "}}}%%%%\n");
	fprintf(fp, "block-beta\n");
	fprintf(fp, "    columns 1\n");
	fprintf(fp, "    block:caller[\"Caller Frame\"]\n");
	fprintf(fp, "        columns 3\n");
	fprintf(fp, "        ca[\"arg area\"] cb[\"B-(NNN+1)\"]:1 "
	    "cc[\"Outgoing args for callee\"]:1\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    block:header[\"Frame Header (stored by csav)\"]\n");
	fprintf(fp, "        columns 3\n");
	fprintf(fp, "        h0[\"saved B\"] h1[\"B+0\"]:1 "
	    "h2[\"Previous frame pointer\"]:1\n");
	fprintf(fp, "        h3[\"saved L\"] h4[\"B+1\"]:1 "
	    "h5[\"Return address\"]:1\n");
	fprintf(fp, "        h6[\"NNN\"] h7[\"B-1\"]:1 "
	    "h8[\"Frame size word\"]:1\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    block:near[\"Near Zone (direct ,b N)\"]\n");
	fprintf(fp, "        columns 3\n");
	fprintf(fp, "        n0[\"pad\"] n1[\"B-2\"]:1 "
	    "n2[\"Absorbs STD ,b -3 D word\"]:1\n");
	fprintf(fp, "        n3[\"scratch\"] n4[\"B-3..B-5\"]:1 "
	    "n5[\"Far-access pointer/address/value\"]:1\n");
	fprintf(fp, "        n9[\"_ovno\"] n10[\"B-6\"]:1 "
	    "n11[\"Overlay number (kernel)\"]:1\n");
	fprintf(fp, "        n6[\"locals\"] n7[\"B-7..B-127\"]:1 "
	    "n8[\"User variables (direct ,b N)\"]:1\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    block:far[\"Far Zone (indirect: op i ,b -3)\"]\n");
	fprintf(fp, "        columns 3\n");
	fprintf(fp, "        f0[\"far locals\"] f1[\"beyond -128\"]:1 "
	    "f2[\"Address computed into B-3, then op i ,b -3\"]:1\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    block:args[\"Outgoing Arg Area\"]\n");
	fprintf(fp, "        columns 3\n");
	fprintf(fp, "        a0[\"call args\"] a1[\"B-(NNN+1)\"]:1 "
	    "a2[\"Next callee reads as B+2\"]:1\n");
	fprintf(fp, "    end\n");
	fprintf(fp, "    style caller fill:#E3F2FD,stroke:#0D47A1\n");
	fprintf(fp, "    style header fill:#E8F5E9,stroke:#2E7D32\n");
	fprintf(fp, "    style near fill:#E0F7FA,stroke:#00838F\n");
	fprintf(fp, "    style far fill:#FFF3E0,stroke:#E65100\n");
	fprintf(fp, "    style args fill:#F3E5F5,stroke:#7B1FA2\n");
	fprintf(fp, "```\n\n");
	fprintf(fp, "### Prologue (caller + callee entry)\n\n");
	fprintf(fp, "| Step | Instruction | Purpose |\n");
	fprintf(fp, "|------|-------------|---------|\n");
	fprintf(fp, "| 1 | Caller pushes args at B-(NNN+1)..B-(NNN+nargs)"
	    " | Arguments placed by caller before call |\n");
	fprintf(fp, "| 2 | `jpl i [.word _func]` | Call the function "
	    "(L = return addr) |\n");
	fprintf(fp, "| 3 | `ldt [.word NNN]` | Load frame size into T "
	    "(P-relative, I-space safe) |\n");
	fprintf(fp, "| 4 | `copy sl da` | Save return address in A |\n");
	fprintf(fp, "| 5 | `jpl i [.word csav]` | Jump to csav "
	    "(L = addr of .word NNN) |\n");
	fprintf(fp, "| 6 | `.word NNN` | Frame size literal "
	    "(backward compat, skipped by csav) |\n");
	fprintf(fp, "| 7 | `jmp Lcode` | Literal fence / jump to "
	    "function body |\n\n");
	fprintf(fp, "### csav internals\n\n");
	fprintf(fp, "| Step | Code | Effect |\n");
	fprintf(fp, "|------|------|---------|\n");
	fprintf(fp, "| 1 | `copy sa dd` | D = return address |\n");
	fprintf(fp, "| 2 | `lda ,b -1` | A = caller's NNN |\n");
	fprintf(fp, "| 3 | A += 3 (3x rinc) | A = caller_NNN + 3 |\n");
	fprintf(fp, "| 4 | `copy sb dx; rsub sa dx` | "
	    "X = old_B - (caller_NNN+3) = new_B |\n");
	fprintf(fp, "| 5 | `sta ,x 0` | new_B[0] = old_B "
	    "(save frame pointer) |\n");
	fprintf(fp, "| 6 | `sta ,x 1` | new_B[1] = return address |\n");
	fprintf(fp, "| 7 | `sta ,x -1` | new_B[-1] = callee_NNN "
	    "(frame size) |\n");
	fprintf(fp, "| 8 | `copy sx db` | B = new_B |\n");
	fprintf(fp, "| 9 | L += 1, exit | Skip .word NNN, resume at "
	    "jmp Lcode |\n\n");
	fprintf(fp, "### cret (function return)\n\n");
	fprintf(fp, "| Step | Code | Effect |\n");
	fprintf(fp, "|------|------|---------|\n");
	fprintf(fp, "| 1 | `copy sa dt` | T = return value (save A) |\n");
	fprintf(fp, "| 2 | `lda ,b 1; copy sa dl` | "
	    "L = saved return address |\n");
	fprintf(fp, "| 3 | `lda ,b 0; copy sa db` | "
	    "B = saved old B (restore caller frame) |\n");
	fprintf(fp, "| 4 | `copy st da; exit` | "
	    "A = return value, PC = L |\n\n");

	fprintf(fp, "## Stack Frame Layout\n\n");
	fprintf(fp, "After csav completes, B points to the new frame. "
	    "All offsets are relative\nto B. Positive offsets are "
	    "arguments (placed by the caller). Negative offsets\nare "
	    "the frame header and local variables.\n\n");
	fprintf(fp, "| Offset | Content | Notes |\n");
	fprintf(fp, "|--------|---------|-------|\n");
	fprintf(fp, "| B+N+1 | argN | Last argument (rightmost) |\n");
	fprintf(fp, "| ... | ... | Additional arguments |\n");
	fprintf(fp, "| B+2 | arg0 | First argument "
	    "(char* args take 2 words) |\n");
	fprintf(fp, "| B+1 | saved L | Return address "
	    "(stored by csav) |\n");
	fprintf(fp, "| B+0 | saved B | Previous frame pointer "
	    "(stored by csav) |\n");
	fprintf(fp, "| B-1 | NNN | Frame size in words "
	    "(stored by csav) |\n");
	fprintf(fp, "| B-2 | (pad) | Absorbs the D word of `std ,b -3` "
	    "so it cannot hit _ovno |\n");
	fprintf(fp, "| B-3 | far_ptr | Far-access scratch: computed address |\n");
	fprintf(fp, "| B-4 | far_addr | Far-access scratch: address save |\n");
	fprintf(fp, "| B-5 | far_save | Far-access scratch: value save |\n");
	fprintf(fp, "| B-6 | _ovno | Saved overlay number (kernel only) |\n");
	fprintf(fp, "| B-7 | local 0 | First user local "
	    "(NEAR zone, direct `,b N`; AUTOINIT=96) |\n");
	fprintf(fp, "| B-8 | local 1 | |\n");
	fprintf(fp, "| ... | ... | Direct `,b N` down to -128 "
	    "(8-bit signed limit) |\n");
	fprintf(fp, "| beyond -128 | far local | FAR zone: still on the stack; "
	    "reached through `op i ,b -3` after an address preamble |\n");
	fprintf(fp, "| ... | ... | |\n");
	fprintf(fp, "| B-(NNN+1) | arg area | Outgoing call arguments "
	    "(stkcallpos) |\n\n");
	fprintf(fp, "**Frame placement:** csav computes "
	    "`new_B = old_B - caller_NNN - 3`.\n"
	    "This places the callee frame directly below the caller's "
	    "outgoing argument\narea, so callee B+2 = the first argument "
	    "the caller stored.\n\n");

	fprintf(fp, "## How Far Access Works\n\n");
	fprintf(fp, "For each far-zone access, the compiler emits a "
	    "multi-instruction preamble:\n\n");
	fprintf(fp, "1. Compute target address: "
	    "`copy sb da; add [.word offset]`\n");
	fprintf(fp, "2. Store in scratch slot: `sta ,b -3`\n");
	fprintf(fp, "3. Access through it: `op i ,b -3`\n\n");
	fprintf(fp, "For loads into T/X (where A might be live), A is "
	    "saved to B[-4] first\nand restored after the address "
	    "computation.\n\n");
	fprintf(fp, "For stores, the first instruction of the sequence "
	    "saves the value to B[-3],\nthen the preamble computes the "
	    "address into B[-4], restores the value,\nand stores through "
	    "the indirect pointer.\n\n");

	fprintf(fp, "## Key Variables\n\n");
	fprintf(fp, "| Variable | Type | Description |\n");
	fprintf(fp, "|----------|------|-------------|\n");
	fprintf(fp, "| `spill_active` | int | Nonzero when frame "
	    "exceeds 127 words |\n");
	fprintf(fp, "| `spill_near_limit` | int | Max absolute offset "
	    "for direct ,b access (typically 119) |\n");
	fprintf(fp, "| `spill_p2max` | int | p2maxautooff at spill "
	    "setup |\n\n");

	fprintf(fp, "## Re-Entrancy\n\n");
	fprintf(fp, "The frame is entirely on the stack. Each function "
	    "invocation gets its own\ncopy of all locals (near AND far). "
	    "If a kernel function calls `sleep()` and\nanother process "
	    "enters the same function, both have separate stack frames.\n"
	    "No shared static state. Safe for recursive functions.\n\n");

	fprintf(fp, "## Performance\n\n");
	fprintf(fp, "| Access | Near zone | Far zone |\n");
	fprintf(fp, "|--------|-----------|----------|\n");
	fprintf(fp, "| Load A | 1 instr | 4 instr |\n");
	fprintf(fp, "| Load T/X | 1 instr | 6 instr |\n");
	fprintf(fp, "| Store A | 1 instr | 6 instr |\n");
	fprintf(fp, "| Store double | 1 instr | 6 instr |\n\n");
	fprintf(fp, "Functions with NNN <= 127 have no far-zone "
	    "accesses (zero overhead).\n");

	fprintf(fp, "\n## Detection Timing\n\n");
	fprintf(fp, "`spill_active` is computed early in `myreader()` "
	    "so that `offstar()` and\n`notoff()` can accept far-zone "
	    "OREGs during register allocation. The actual\nNNN emission "
	    "happens later in `prologue()` with the true (unclamped) "
	    "value.\n");

	close_doc(fp, 12);
	printf("  Generated 12-spill.md\n");
}

/* ---- gen_peephole (13-peephole.md) ---- */

static void
gen_peephole(void)
{
	FILE *fp;
	int i;

	fp = open_doc("13-peephole",
	    "cc2 Peephole Optimizer", 13);
	if (!fp)
		return;

	fprintf(fp, "The peephole optimizer (`cc2/cc2.nd100.c`) is a "
	    "stdin/stdout filter that\nruns between ccom and the assembler. "
	    "It reads raw assembly, applies\npattern-based optimizations "
	    "per-function, and outputs improved assembly.\n\n");

	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart TD\n");
	fprintf(fp, "    A[\"Read function\\n#BEGFTN..#ENDFTN\"] --> "
	    "B[\"movecon()\\nMove literals to pool\"]\n");
	fprintf(fp, "    B --> C[\"optfence()\\nRemove redundant\\n"
	    "fence jumps\"]\n");
	fprintf(fp, "    C --> D[\"optinsfence()\\nInsert fences for\\n"
	    "long literal runs\"]\n");
	fprintf(fp, "    D --> E[\"optload()\\nStore-load\\nforwarding\"]\n");
	fprintf(fp, "    E --> F[\"optdead()\\nDead store\\nelimination\"]\n");
	fprintf(fp, "    F --> G[\"printftn()\\nOutput optimized asm\"]\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style C fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style D fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style E fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "    style F fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "    style G fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "## Optimization Passes\n\n");
	for (i = 0; i < ncc2rules; i++) {
		fprintf(fp, "### %s() (line %d)\n\n",
		    cc2rules[i].funcname, cc2rules[i].line);
		fprintf(fp, "%s\n\n", cc2rules[i].description);
	}

	fprintf(fp, "## Important Exclusions\n\n");
	fprintf(fp, "- `std`/`ldd` (double-word instructions) are excluded "
	    "from store-load forwarding\n  because they touch TWO "
	    "consecutive offsets\n");
	fprintf(fp, "- `stf`/`ldf` (triple-word float instructions) are "
	    "similarly excluded\n");
	fprintf(fp, "- Flow control instructions (`jmp`, `jpl`, `skp`, "
	    "`bskp`) break optimization\n  windows\n");

	close_doc(fp, 13);
	printf("  Generated 13-peephole.md\n");
}

/* ---- gen_regstrategy (14-regstrategy.md) ---- */

static void
gen_regstrategy(void)
{
	FILE *fp;
	int i, copy_assign = 0, copy_sconv = 0, copy_pconv = 0;
	int copy_arith = 0, copy_load = 0;

	fp = open_doc("14-regstrategy",
	    "Register Emulation Strategy", 14);
	if (!fp)
		return;

	fprintf(fp, "The ND-100 has a non-orthogonal register file: "
	    "arithmetic is tied to the A\n"
	    "accumulator, byte operations require the TX pair, and "
	    "long operations need the\n"
	    "AD pair.  PCC's code generator expects general-purpose "
	    "registers where any\n"
	    "operation can use any register.  This chapter documents "
	    "the three-layer strategy\n"
	    "that bridges this gap.\n\n");

	fprintf(fp, "## The Three-Layer Strategy\n\n");

	fprintf(fp, "```mermaid\n");
	fprintf(fp, "flowchart LR\n");
	fprintf(fp, "    A[\"PCC Register\\nAllocator\\n"
	    "(general-purpose)\"] -->|\"emits liberal\\n"
	    "COPY instructions\"| B[\"ccom\\nCode Generation\\n"
	    "(%d templates)\"]\n", ntemplates);
	fprintf(fp, "    B -->|\"assembly with\\nredundant copies\"| "
	    "C[\"cc2\\nPeephole Optimizer\\n"
	    "(%d rules)\"]\n", ncc2rules);
	fprintf(fp, "    C -->|\"cleaned assembly\"| "
	    "D[\"ND-100\\nAssembly\"]\n\n");
	fprintf(fp, "    style A fill:#E3F2FD,stroke:#0D47A1,color:#000\n");
	fprintf(fp, "    style B fill:#E0F7FA,stroke:#00838F,color:#000\n");
	fprintf(fp, "    style C fill:#FFF3E0,stroke:#E65100,color:#000\n");
	fprintf(fp, "    style D fill:#E8F5E9,stroke:#2E7D32,color:#000\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "**Layer 1 -- Pretend registers are general-purpose.**  "
	    "The backend declares\n"
	    "all four single-word registers (A, D, T, X) as equivalent "
	    "CLASSA temporaries.\n"
	    "PCC's allocator assigns registers freely without knowing "
	    "that, for example,\n"
	    "only A can be used for arithmetic.\n\n");

	fprintf(fp, "**Layer 2 -- Emit COPY instructions.**  "
	    "When a value ends up in the wrong\n"
	    "register, the backend emits ND-100 `copy` instructions to "
	    "swap it into place.\n"
	    "This happens both in templates (%d of %d contain `copy`) "
	    "and in `rmove()`\n"
	    "(local2.c:%d), which PCC calls whenever the allocator "
	    "needs a register-to-register\nmove.\n\n",
	    copy_template_count, ntemplates, rmove_line);

	fprintf(fp, "**Layer 3 -- Clean up in cc2.**  "
	    "The peephole optimizer removes redundant\n"
	    "copies by converting store-load pairs into direct "
	    "register moves (optload),\n"
	    "eliminating dead stores (optdead), and removing "
	    "unnecessary literal fence\n"
	    "jumps (optfence).\n\n");

	/* --- Section: Register Presentation --- */

	fprintf(fp, "## How Registers Are Presented to PCC\n\n");

	fprintf(fp, "The `RSTATUS` array in macdefs.h declares which "
	    "registers are allocatable\n"
	    "and what class they belong to:\n\n");

	fprintf(fp, "| Register | Number | Class | Role | "
	    "Allocatable |\n");
	fprintf(fp, "|----------|--------|-------|------|"
	    "-------------|\n");
	fprintf(fp, "| A  | 0 | CLASSA | Accumulator "
	    "(arithmetic) | Yes |\n");
	fprintf(fp, "| D  | 1 | CLASSA | Data register "
	    "(div remainder) | Yes |\n");
	fprintf(fp, "| T  | 2 | CLASSA | Tag / char ptr "
	    "word addr | Yes |\n");
	fprintf(fp, "| X  | 3 | CLASSA | Index / char ptr "
	    "byte offset | Yes |\n");
	fprintf(fp, "| L  | 4 | --     | Link (return addr) "
	    "| No |\n");
	fprintf(fp, "| B  | 5 | --     | Frame pointer "
	    "| No |\n");
	fprintf(fp, "| AD | 7 | CLASSB | 32-bit long pair "
	    "| Yes |\n");
	fprintf(fp, "| TX | 9 | CLASSB | char* byte pointer "
	    "pair | Yes |\n");
	fprintf(fp, "| ADT| 8 | CLASSC | 48-bit float "
	    "triple | Yes |\n\n");

	fprintf(fp, "The `ROVERLAP` table tells PCC which registers "
	    "conflict: allocating AD\n"
	    "consumes both A and D; allocating TX consumes both T and X.  "
	    "The critical\n"
	    "constraint is that **2 CLASSB pairs exhaust all 4 CLASSA "
	    "registers**, leaving\n"
	    "none for scratch values.\n\n");

	/* --- Section: rmove --- */

	fprintf(fp, "## The rmove() Copy Emitter\n\n");

	fprintf(fp, "When PCC's register allocator decides a value must "
	    "move from one register\n"
	    "to another, it calls `rmove()` "
	    "(local2.c:%d).  This function\n"
	    "emits the ND-100 `copy` instruction:\n\n", rmove_line);

	fprintf(fp, "| Move Type | Instructions Emitted | Example |\n");
	fprintf(fp, "|-----------|---------------------|---------|\n");
	fprintf(fp, "| CLASSA to CLASSA | `copy sR dS` | "
	    "`copy sa dd` (A to D) |\n");
	fprintf(fp, "| CLASSB to CLASSB | `copy sM dN` + "
	    "`copy sL dK` | `copy sa dt` + `copy sd dx` "
	    "(AD to TX) |\n");
	fprintf(fp, "| Frame pointer (B) | *(ignored)* | "
	    "OREG base, template handles load |\n\n");

	fprintf(fp, "CLASSB pair copies require **two** instructions "
	    "because the ND-100 `copy`\n"
	    "instruction moves one word at a time.  For AD-to-TX: "
	    "first copy A to T\n(MSW), then copy D to X (LSW).\n\n");

	/* --- Section: Templates with copy --- */

	fprintf(fp, "## Templates That Emit COPY Instructions\n\n");

	fprintf(fp, "Of the %d code generation templates, **%d** "
	    "contain explicit `copy`\n"
	    "instructions in their assembly strings.  These fall into "
	    "several categories:\n\n", ntemplates, copy_template_count);

	/* Categorize copy templates */
	for (i = 0; i < ntemplates; i++) {
		if (!strstr(templates[i].asmstr, "copy"))
			continue;
		if (startswith(templates[i].op, "ASSIGN"))
			copy_assign++;
		else if (startswith(templates[i].op, "SCONV"))
			copy_sconv++;
		else if (startswith(templates[i].op, "PCONV"))
			copy_pconv++;
		else if (startswith(templates[i].op, "PLUS") ||
		    startswith(templates[i].op, "MINUS") ||
		    startswith(templates[i].op, "MUL") ||
		    startswith(templates[i].op, "MOD") ||
		    startswith(templates[i].op, "DIV") ||
		    startswith(templates[i].op, "RS") ||
		    startswith(templates[i].op, "LS"))
			copy_arith++;
		else if (startswith(templates[i].op, "OPLTYPE"))
			copy_load++;
	}

	fprintf(fp, "| Category | Count | Why COPY Is Needed |\n");
	fprintf(fp, "|----------|-------|-----------"
	    "--------------------|\n");
	fprintf(fp, "| ASSIGN (reg-to-reg) | %d | Value in wrong "
	    "register for store |\n", copy_assign);
	fprintf(fp, "| SCONV (type convert) | %d | Size change "
	    "requires different register class |\n", copy_sconv);
	fprintf(fp, "| PCONV (ptr convert) | %d | Word ptr (CLASSA) "
	    "vs char ptr (CLASSB) |\n", copy_pconv);
	fprintf(fp, "| Arithmetic | %d | Result in A/D, needed "
	    "elsewhere |\n", copy_arith);
	fprintf(fp, "| OPLTYPE (load) | %d | Register promotion "
	    "(A-class to B-class) |\n\n", copy_load);

	/* --- Section: Accumulator constraint --- */

	fprintf(fp, "## Accumulator-Only Instructions\n\n");

	fprintf(fp, "The ND-100 performs arithmetic through the A "
	    "register.  The following\n"
	    "instructions modify A in-place, requiring COPY to move "
	    "operands and results:\n\n");

	fprintf(fp, "| Instruction | Operation | Result Register "
	    "| Emitted By |\n");
	fprintf(fp, "|-------------|-----------|----------"
	    "-------|-----------|\n");
	fprintf(fp, "| `radd` | A = A + operand | A | "
	    "hopcode() PLUS |\n");
	fprintf(fp, "| `rsub` | A = A - operand | A | "
	    "hopcode() MINUS |\n");
	fprintf(fp, "| `rmpy` | AD = A * operand | A (MSW), "
	    "D (LSW) | templates |\n");
	fprintf(fp, "| `rdiv` | A = A / operand, D = remainder | "
	    "A (quot), D (rem) | templates |\n");
	fprintf(fp, "| `rand` | A = A AND operand | A | "
	    "hopcode() AND |\n");
	fprintf(fp, "| `rora` | A = A OR operand | A | "
	    "hopcode() OR |\n");
	fprintf(fp, "| `rexo` | A = A XOR operand | A | "
	    "hopcode() XOR |\n\n");

	fprintf(fp, "**%d templates** use these accumulator "
	    "instructions.  When the result\n"
	    "is needed in a register other than A (or the remainder "
	    "from D), a `copy`\n"
	    "instruction transfers it.\n\n", accum_template_count);

	/* --- Section: COLORMAP --- */

	fprintf(fp, "## COLORMAP -- Register Allocation Feasibility\n\n");

	fprintf(fp, "`COLORMAP()` (local2.c:%d) tells PCC's graph-"
	    "coloring register allocator\n"
	    "whether a register assignment is feasible given the "
	    "interference from\n"
	    "neighboring live values:\n\n", colormap_line);

	fprintf(fp, "| Situation | CLASSA Colorable? | "
	    "CLASSB Colorable? |\n");
	fprintf(fp, "|-----------|-------------------|"
	    "-------------------|\n");
	fprintf(fp, "| No neighbors | Yes (4 free) | "
	    "Yes (2 pairs free) |\n");
	fprintf(fp, "| 1 CLASSB neighbor | Yes if <2 CLASSA "
	    "neighbors | Yes if <=2 CLASSA neighbors |\n");
	fprintf(fp, "| 2 CLASSB neighbors | **No** (all 4 "
	    "AREG consumed) | Only if 0 CLASSA neighbors |\n");
	fprintf(fp, "| 1 CLASSC neighbor | Only if 0 others | "
	    "**No** |\n\n");

	fprintf(fp, "The critical bottleneck: **2 simultaneous "
	    "CLASSB values** (e.g., two live\n"
	    "char pointers) consume all four CLASSA registers, "
	    "leaving none for scratch.\n"
	    "This is why `classb_reduce()` in clocal() extracts "
	    "sub-expressions to\n"
	    "temporaries before register allocation sees them.\n\n");

	/* --- Section: setorder --- */

	fprintf(fp, "## Evaluation Ordering\n\n");

	fprintf(fp, "`setorder()` (order.c:%d) controls which side "
	    "of a binary expression\n"
	    "is evaluated first, reducing register pressure:\n\n",
	    setorder_line);

	fprintf(fp, "| Rule | Direction | Rationale |\n");
	fprintf(fp, "|------|-----------|----------|\n");
	fprintf(fp, "| Comparison with constant | Right first | "
	    "Pre-load constant into register for SKP |\n");
	fprintf(fp, "| Left is SCONV | Left first | Complete type "
	    "conversion before using result |\n");
	fprintf(fp, "| One side CLASSB | CLASSB first | Claim "
	    "register pair before CLASSA consumes individuals |\n\n");

	/* --- Section: cc2 cleanup --- */

	fprintf(fp, "## Peephole Cleanup of Redundant Copies\n\n");

	fprintf(fp, "The cc2 peephole optimizer "
	    "([13-peephole.md](13-peephole.md)) removes\n"
	    "redundant code introduced by liberal COPY emission:\n\n");

	fprintf(fp, "| Pass | Pattern | Result |\n");
	fprintf(fp, "|------|---------|--------|\n");
	fprintf(fp, "| optload | `sta ,b N` then `lda ,b N` | "
	    "Remove load (value already in A) |\n");
	fprintf(fp, "| optload | `sta ,b N` then `ldd ,b N` | "
	    "Replace load with `copy sa dd` |\n");
	fprintf(fp, "| optdead | `sta ,b N` ... `sta ,b N` "
	    "(no read) | Remove first store |\n");
	fprintf(fp, "| optfence | `jmp L` then `L:` "
	    "(no literals) | Remove no-op fence jump |\n\n");

	/* --- Section: Worked Example --- */

	fprintf(fp, "## Worked Example\n\n");

	fprintf(fp, "Consider `int x = a + b;` where `a` is in "
	    "memory and `b` is in <drive-D>/n\n");

	fprintf(fp, "**Before cc2** (ccom output):\n");
	fprintf(fp, "```\n");
	fprintf(fp, "lda ,b -2        ; load a into A\n");
	fprintf(fp, "radd sd da       ; A = A + D\n");
	fprintf(fp, "sta ,b -3        ; store result to x\n");
	fprintf(fp, "lda ,b -3        ; reload x (allocator wants "
	    "it in A)\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "**After cc2** (optload removes redundant "
	    "reload):\n");
	fprintf(fp, "```\n");
	fprintf(fp, "lda ,b -2        ; load a into A\n");
	fprintf(fp, "radd sd da       ; A = A + D\n");
	fprintf(fp, "sta ,b -3        ; store result to x\n");
	fprintf(fp, "```\n\n");

	fprintf(fp, "The store-load forwarding in optload detects "
	    "that the `lda ,b -3`\n"
	    "immediately follows `sta ,b -3` with the same register "
	    "and offset,\n"
	    "so the load is redundant and removed.\n\n");

	/* --- Section: Cost model / future --- */

	fprintf(fp, "## Cost Model and Future Directions\n\n");

	fprintf(fp, "PCC's template matching uses a simple cost model "
	    "based on operand shapes:\n"
	    "register operands (SRDIR, cost 1) are preferred over "
	    "memory operands\n"
	    "(SROREG, cost 2) which are preferred over operands that "
	    "need register\n"
	    "allocation (SRREG, cost 3).  The template with the "
	    "lowest total cost wins.\n\n");

	fprintf(fp, "A more advanced approach would use "
	    "instruction-level cost modeling,\n"
	    "where each ND-100 instruction has a cycle cost and the "
	    "allocator finds\n"
	    "the minimum-cost register assignment for entire "
	    "expression trees.  This\n"
	    "would reduce the number of COPY instructions emitted "
	    "at the source,\n"
	    "rather than cleaning them up afterward.  However, PCC's "
	    "architecture\n"
	    "does not support per-instruction cost functions, so the "
	    "current\n"
	    "approach of liberal copies plus peephole cleanup is the "
	    "pragmatic choice.\n\n");

	/* --- Section: Summary Stats --- */

	fprintf(fp, "## Summary\n\n");

	fprintf(fp, "| Metric | Count |\n");
	fprintf(fp, "|--------|-------|\n");
	fprintf(fp, "| Total templates | %d |\n", ntemplates);
	fprintf(fp, "| Templates with COPY | %d (%d%%) |\n",
	    copy_template_count,
	    ntemplates ? (copy_template_count * 100 / ntemplates) : 0);
	fprintf(fp, "| Templates with accumulator ops | %d |\n",
	    accum_template_count);
	fprintf(fp, "| cc2 optimization passes | %d |\n", ncc2rules);
	fprintf(fp, "| CLASSA registers | 4 (A, D, T, X) |\n");
	fprintf(fp, "| CLASSB pairs | 2 (AD, TX) |\n");
	fprintf(fp, "| CLASSC triples | 1 (ADT) |\n");

	close_doc(fp, 14);
	printf("  Generated 14-regstrategy.md\n");
}

/* ---- gen_glossary (glossary.md) ---- */

static void
gen_glossary(void)
{
	FILE *fp;

	fp = open_doc("glossary", "PCC Glossary", 15);
	if (!fp)
		return;

	fprintf(fp, "| Term | Definition |\n");
	fprintf(fp, "|------|------------|\n");
	fprintf(fp, "| **CLASSB** | Register class for 32-bit pairs (AD, TX). "
	    "Used for long and char*. |\n");
	fprintf(fp, "| **CLASSA** | Register class for 16-bit singles "
	    "(A, D, T, X). |\n");
	fprintf(fp, "| **CLASSC** | Register class for 48-bit triples "
	    "(ADT). Used for float/double. |\n");
	fprintf(fp, "| **COLORMAP** | Function that checks if register "
	    "allocation is feasible for a given set of live values. |\n");
	fprintf(fp, "| **Cookie** | Bitmask specifying where a result "
	    "should be computed (FOREFF, INAREG, etc.). |\n");
	fprintf(fp, "| **clocal()** | Pass 1 machine-dependent tree "
	    "transformation hook. |\n");
	fprintf(fp, "| **expand()** | Function that interprets template "
	    "assembly strings and emits actual assembly. |\n");
	fprintf(fp, "| **FOREFF** | Cookie meaning compute for side effects "
	    "only (discard result). |\n");
	fprintf(fp, "| **geninsn()** | Recursive function that matches IR "
	    "trees to templates and generates instructions. |\n");
	fprintf(fp, "| **IR** | Intermediate Representation - the tree "
	    "nodes passed from pass 1 to pass 2. |\n");
	fprintf(fp, "| **Literal fence** | A jump instruction that forces "
	    "the assembler to dump pending .word literal pool entries. |\n");
	fprintf(fp, "| **NEEDS** | Template constraint specifying register "
	    "requirements for an instruction. |\n");
	fprintf(fp, "| **OREG** | Offset+Register addressing mode. On ND-100, "
	    "typically B-relative (`,b offset`). |\n");
	fprintf(fp, "| **Rewrite** | Code telling PCC which operand register "
	    "holds the result after template expansion. |\n");
	fprintf(fp, "| **Shape** | Classification of where an operand "
	    "currently lives (SAREG, SOREG, SNAME, etc.). |\n");
	fprintf(fp, "| **SNAME** | Shape for global/static variables "
	    "accessed by name. |\n");
	fprintf(fp, "| **SOREG** | Shape for variables accessed via "
	    "register+offset (stack variables). |\n");
	fprintf(fp, "| **Spill** | Mechanism for handling stack frames "
	    "larger than 127 words via static overflow area. |\n");
	fprintf(fp, "| **Template** | An entry in table.c that maps an "
	    "IR pattern to ND-100 assembly. |\n");
	fprintf(fp, "| **rmove()** | Function that emits COPY instructions "
	    "when the allocator moves a value between registers. |\n");
	fprintf(fp, "| **Register emulation** | Strategy of treating "
	    "non-orthogonal registers as general-purpose, then cleaning "
	    "up with a peephole optimizer. |\n");
	fprintf(fp, "| **Zzzcode** | Custom code generation routine called "
	    "from template assembly strings via `ZX` notation. |\n");

	close_doc(fp, 15);
	printf("  Generated glossary.md\n");
}

/* ======== Main ======== */

static void
usage(void)
{
	fprintf(stderr, "Usage: pcc-docgen [--srcdir=PATH] [--outdir=PATH]\n");
	exit(1);
}

int
main(int argc, char *argv[])
{
	int i;

	/* Parse arguments */
	for (i = 1; i < argc; i++) {
		if (startswith(argv[i], "--srcdir="))
			sncpy(srcdir, argv[i] + 9, sizeof(srcdir));
		else if (startswith(argv[i], "--outdir="))
			sncpy(outdir, argv[i] + 9, sizeof(outdir));
		else if (strcmp(argv[i], "--help") == 0 ||
		    strcmp(argv[i], "-h") == 0)
			usage();
		else {
			fprintf(stderr, "Unknown option: %s\n", argv[i]);
			usage();
		}
	}

	printf("PCC ND-100 Documentation Generator\n");
	printf("  Source: %s\n", srcdir);
	printf("  Output: %s\n\n", outdir);

	/* Create output directory */
	mkdirp(outdir);

	/* Run all parsers */
	printf("Parsing source files...\n");
	parse_table_c();
	parse_zzzcodes();
	parse_functions();
	parse_macdefs();
	parse_pass2h();
	parse_operators();
	parse_cc2();
	parse_classb_levels();
	parse_regstrategy();

	printf("\nGenerating documentation...\n");

	/* Generate all sections */
	gen_index();
	gen_pipeline();
	gen_two_pass();
	gen_matching();
	gen_templates();
	gen_template_format();
	gen_zzzcodes();
	gen_functions();
	gen_operators();
	gen_registers();
	gen_oreg();
	gen_charptr();
	gen_spill();
	gen_peephole();
	gen_regstrategy();
	gen_glossary();

	printf("\nDone! Generated 16 documents in %s/\n", outdir);
	return 0;
}
