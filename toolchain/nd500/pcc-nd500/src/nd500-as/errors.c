
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) errors.c 3.1 87/12/15\n";
#endif	/* lint */

#include <stdarg.h>
#include "literals.h"
#include "externals.h"

/* This is used by the lexical scanner, and other parts of pass1 */

int	nrerrs = 0;	/* count of errors */
int	nrwarns = 0;	/* count of warnings */

/* Used to temporarily store error message for current line */
static char err_buf[200];
static char *err_start = err_buf;
static char warn_buf[200];
static char *warn_start = warn_buf;

/*
 * yyerror and yywarn take a printf format and its arguments, like the
 * pass 2 message functions below. They were K&R functions with five int
 * parameters, so on a 64-bit host a pointer argument (the name in
 * "%s redefined", the text in "%s is a bad floating point number") lost
 * its top half and sprintf read a cut address: nd500-as crashed on a
 * label defined twice. stdarg passes each argument with its own type.
 * The prototypes are in externals.h.
 */
void
yyerror(const char *fmt, ...)
{
	va_list ap;

#ifdef DEBUG
	TRACE("yyerror",1, fmt);
#endif
	/* Flag parser: pass1 error in current statement */
	s_errs = TRUE;

	if (l_errs) return;	/* Source line has already produced an error */

	if (!unlim_errs && (nrerrs > ERRLIM))
		return;	/* Enough errors, thank you */
	nrerrs++;

	/* save error message for end_line() in parser; cut to fit err_buf */
	va_start(ap, fmt);
	(void) vsnprintf(err_start,
			 sizeof(err_buf) - (size_t) (err_start - err_buf),
			 fmt, ap);
	va_end(ap);
	while (*err_start) err_start++;

	/* Flag parser: pass1 error in current line */
	l_errs = TRUE;
}

void
yywarn(const char *fmt, ...)
{
	va_list ap;

#ifdef DEBUG
	TRACE("yywarn",1, fmt);
#endif
	/* Flag parser: pass1 warnings in current statement */
	s_warns = TRUE;
	if (l_errs || l_warns)
		return;	/* Line has already produced an error/warning */
	if (silent)
		return;	/* No error reporting */

	/* save warning for end_line() in parser; cut to fit warn_buf */
	va_start(ap, fmt);
	(void) vsnprintf(warn_start,
			 sizeof(warn_buf) - (size_t) (warn_start - warn_buf),
			 fmt, ap);
	va_end(ap);
	while (*warn_start) warn_start++;

	/* Flag parser: pass1 warnings in current line */
	l_warns = TRUE;
}

err_out() {
#	ifdef DEBUG
	TRACE("err_out",1, err_buf);
#	endif
/*
 *	err_buf should go to the current intermediate file
 */

	if (l_errs) {
		err_add(if_nr, FATAL, err_buf);
	} else if (l_warns) {
		err_add(if_nr, WARNING, warn_buf);
	}

	err_start = err_buf;
	warn_start = warn_buf;
	warn_buf[0] = '\0';
}

/*
 * The three message functions below take a printf format and its
 * arguments. They were K&R functions with six int parameters, so on a
 * 64-bit host a pointer argument (the string of a "%s") lost its top
 * half and fprintf read a cut address: nd500-as crashed on the first
 * message printed in pass 2, e.g. a jump to an undefined label
 * (p2_src passes u_err_msg). stdarg passes each argument with its own
 * type. The prototypes are in externals.h.
 */
void
warn_msg(const char *fmt, ...)
{
	va_list ap;

	chk_1st_err();	/* Heading before first warning, and check limit */
	fprintf(stderr,"   Warning: ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

void
fatal_msg(const char *fmt, ...)
{
	va_list ap;

	chk_1st_err();	/* Heading before first error message, check limit */
	fprintf(stderr,"   Fatal:   ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

void
crash_error(const char *fmt, ...)
{
	va_list ap;

	fprintf(stderr,"INTERNAL ERROR: ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr,"\n");
	as_abort(1);
}

/* --------------------------------- PASS 2 --------------------------------- */

char 	fst_err = TRUE;
char    src_err_printed;

unsigned int 	error_status = NO_ERROR;	

char	source_string [LINESIZE+1]; 
char	err_strng [LINESIZE];
char	*u_err_msg;

#define FATAL_FMT	"      Fatal:   %s\n"
#define WARN_FMT	"      Warning: %s\n"

/*
 * Exceed error limit ?            - abort.
 * First error message ?           - print error header.
 * Source line not yet displayed ? - print source line.
 */
chk_1st_err()
{
	if ((nrerrs++ == ERRLIM) && !unlim_errs)
		as_abort(1);
	if (fst_err){
		fprintf(stderr,"as:\t%s\n", infilename);
		fst_err = FALSE;
	}
	if(src_err_printed == FALSE){
		fprintf(stderr,"%s", source_string);
		src_err_printed = TRUE;
	}
}

/* ---------------------------- user_error() ------------------------------- */

/*
 * User Error detected in Pass 2:
 * Save message until source line is obtained via intermediate file.
 */
user_error(e_str)
char *e_str;		/* points to static error message string */
{
	u_err_msg = e_str;
	error_status = USER_ERROR;	
}

/* ---------------- Read and Process Source Line from Pass 1 --------------- */

p2_src(file_nr)
int file_nr;
{
    fgets (source_string, LINESIZE, int_stream[file_nr]);
    src_err_printed = FALSE;
    if (u_err_msg) {
	fatal_msg("%s\n",u_err_msg);
	u_err_msg = NULL;
    }
}

/* --------------- Read and Process Error Message from Pass 1 -------------- */

p2_err(file_nr)
int file_nr;
{
    char err_form;
    size_t bytes_read;

    /* Read error severity character */
    bytes_read = fread(&err_form, sizeof(char), 1, int_stream[file_nr]);
    if (bytes_read != 1) {
        crash_error("p2_err(): Failed to read error severity\n");
    }

    /* Read error message line */
    if (fgets(err_strng, LINESIZE, int_stream[file_nr]) == NULL) {
        crash_error("p2_err(): Failed to read error message\n");
    }

    /* Ensure null termination */
    err_strng[LINESIZE - 1] = '\0';

    if (err_form == 'F') {
    	error_status = USER_ERROR;
    	chk_1st_err();
    	fprintf(stderr, "   Fatal:   %s", err_strng);

    } else if (err_form == 'W') {
    	chk_1st_err();
    	fprintf(stderr, "   Warning: %s", err_strng);

    } else {
        crash_error("proc_int_file(): E, %c\n",err_form);
    }
}

int
p2_end()
{
    if (error_status != NO_ERROR){
#	ifdef DEBUG
	TRACE("pass2",7,"Error_status = %d. %s file has been removed",
		error_status, otfn__outfilename);
#	endif
	unlink(otfn__outfilename);
    }
#   ifdef DEBUG
    TRACE("pass2",8,
	  "Pass2 status = %d (0=NO_ERROR, 1=USER_ERROR 2=IO_ERROR)",
	   error_status);
#   endif
    return(error_status);
}
