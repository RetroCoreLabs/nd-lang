
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) as.c 3.1 87/12/15\n";
#endif	/* lint */

#include "signal.h"	/* for caught signals */
#include <stdlib.h>	/* for getenv() */
#include <string.h>	/* for strcmp() */
#include "literals.h"
#include "structs.h"
#include "externals.h"
# define logVersion(s1,s2,s3) fprintf( stderr, "%-10s%-20s%s\n", s1, s2, s3)

char	*tmpdirprefix = "/tmp";	/* directory to put temporary files */

main (argc, argv)
int argc;
char *argv[];
{
	int i;
	int status;

# ifdef REPORT
	logVersion("as","Version: 5.0","Last Modified: 17:00:00 85/10/31");
# endif

#ifdef DEBUG
	ontrace();
#endif
	argprocess(argc, argv);

#ifdef DEBUG
	{
		int i;
		for (i = 0; i < nr_in_files ; i++) {
#			ifdef DEBUG
			TRACE("main",1,"input file %d: %s",i,in_file_names[i]);
#			endif
		}
	}
#endif
	/* Open intermediate files, build instruction hash table,
	 * initialise segmentation information to zero.
	 */
	start_pass1();
	if (nr_in_files == 0) {
		infilename = "<stdin>";
		infile = stdin;
		start_file();
		if ( yyparse() != 0) {
			as_error("Errors in the source file");
		}
		end_file();
	} else {
		for (i = 0; i < nr_in_files; i++) {
			infilename = in_file_names[i];
#			ifdef DEBUG
			TRACE("main",2,"processing file %s...", infilename);
#			endif
			infile = fopen(infilename, "r");
			if (infile == NULL) {
				as_error("Can't open source file %s",infilename);
				as_abort(2);
			}
			start_file();
			if ( yyparse() != 0) {
				as_error("Errors in source file %s",infilename);
			}
			end_file();
		}
	}
	end_pass1();
	status = pass2();
	end_assembly();
#	ifdef DEBUG
	TRACE ("main",3, "Total allocated = %d, sbrk(0) = %d\n",
		allocated, sbrk(0));
#	endif
	exit(status);
}

argprocess(argc, argv)
int argc;
char *argv[];
{
	register char *flag_char_p;	/* points to char in flag argument */
	char *env_val;			/* for environment variable checks */

	/* allocate space for all in_file_name pointers */
	in_file_names = (char **)calloc(argc + 1, sizeof (in_file_names[0]));

	/* Check environment variables for map generation */
	if ((env_val = getenv("ND500_GENERATE_MAPS")) != NULL && strcmp(env_val, "1") == 0) {
		mapflag = TRUE;
	}
	if ((env_val = getenv("ND500_AS_MAP")) != NULL && strcmp(env_val, "1") == 0) {
		mapflag = TRUE;
	}

	while (argc > 1) {
		if (argv[1][0] != '-')
			in_file_names[nr_in_files++] = argv[1];
		else {
			/* it is a flag */
			flag_char_p = argv[1] + 1;
			while (*flag_char_p) {
				switch (*flag_char_p++) {
				case 'a':
					/* Parse sub-flags: -am (map file) */
					while (*flag_char_p) {
						if (*flag_char_p == 'm') {
							mapflag = TRUE;
							flag_char_p++;
						} else {
							break;
						}
					}
					break;
				case 'L':
					savelabels = TRUE;
					break;
				case 'E':
					unlim_errs = TRUE;
					break;
				case 'W':
					silent = TRUE;
					break;
				case 'V':
					logVersion("as","Version: 5.0","Last Modified: 17:00:00 85/10/31");
					break;
				case 'o':
					if (argc < 3) {
						as_error("-o what?");
						as_abort (1);
					}
					otfn__outfilename = argv[2];
					goto bumpone;
				case 't':
					if (argc < 3) {
						as_error("-t what?");
						as_abort (1);
					}
					tmpdirprefix = argv[2];
				bumpone:
					argc -= 2;
					argv += 2;
					goto nextarg;
				default:
					as_error("flag?: %c", *--flag_char_p);
					flag_char_p++;
					break;
				} /* end of flag switch */
			} /* end of while flag argument */
		} /* end of flag argument */
		--argc; ++argv;	/* next argument */
	nextarg: ;		/* ready for next argument */
	}

} /* end of process arguments */

init_int_files()
{
    char fname [255];		/* temp space for building int file name */
    int i;			/* index for temp files */
    int fdesc;			/* temporary file descriptor */

    /* open intermediate files */

    for (i = 0; i < NR_INT_FILES; i++ ) {
	sprintf (fname, "%s/as%d%d\0", tmpdirprefix, i+1, getpid());
	fdesc = creat (fname, 0600);
	if (fdesc == -1) {
		crash_error("Can't create intermediate file %s",fname);
		as_abort(2);
	}
	fdesc = open (fname, 2);
	if (fdesc == -1) {
		crash_error("Can't open file %s for read/write",fname);
		as_abort(2);
	}
	if ( !(int_stream[i] = fdopen(fdesc, "w")) ) {
		crash_error("Can't associate stream with %s", fname);
	}
	intfilename[i] = (char *)strdup(fname);
#	ifdef DEBUG
	TRACE("init_int_files",1,"temp file: %s", intfilename[i]);
#	endif
    }
}

/* A signal handler: signal() takes a void (*)(int); clang 16 and newer refuse an int () one. */
void
sig_abort(sig)
int sig;
{
	(void)sig;
	as_abort(1);
}

start_pass1() {
	if (signal(SIGHUP, SIG_IGN) != SIG_IGN)
		signal(SIGHUP, sig_abort);	/* hangup */
	if (signal(SIGINT, SIG_IGN) != SIG_IGN)
		signal(SIGINT, sig_abort);	/* interrupt */
	if (signal(SIGQUIT, SIG_IGN) != SIG_IGN)
		signal(SIGQUIT, sig_abort);	/* quit */
	if (signal(SIGTERM, SIG_IGN) != SIG_IGN)
		signal(SIGTERM, sig_abort);	/* terminate */

	init_int_files();	/* open intermediate files */
	instrtab_init();	/* build up instr hash table */

#	ifdef DEBUG
	TRACE("start_pass1",1,"seg_info.rel_items zeroed");
#	endif
	seg_info.rel_items[0] = seg_info.rel_items[1] = 0;

#	ifdef DEBUG
	TRACE("start_pass1",2,"seg_info.sym_tab_entries = 0");
#	endif
	seg_info.sym_tab_entries = 0;
}

start_file() {
	inlnp__in_line_p = in_line; /* initialise source line accumulator */
	lineno = 1;		/* re-initialise line number for each file */
	SET_SEG(T_SEG);		/* Start in the Text segment */
}

end_pass1() {
	/* Ordinality of first symbol is 0 (somewhat strange) */
	int ordinal = 0;
	struct symtab *p;

	while (p = next_nlist_sym()) {
#		ifdef DEBUG
		TRACE("end_pass1",1,"%s ordinal = %1d", p->name, ordinal);
#		endif
		/*
		 * ld expects no undefined symbols. Force all N_UNDF
		 * symbols to be undefined external (N_EXT).
		 */
		if (p->n_type == N_UNDF) {
			p->n_type = N_EXT;
		}
		p->r_symbolnum = ordinal++;
		seg_info.sym_tab_entries++;
	}

#	ifdef DEBUG
	TRACE("end_pass1",1,"Flushing Text & Data intermediate files");
#	endif

	lit_flush(TXTFILE);	fflush (int_stream[TXTFILE]);
	lit_flush(DATFILE);	fflush (int_stream[DATFILE]);
	lit_flush(STABFILE);	fflush (int_stream[STABFILE]);

	nrerrs = 0;
	nrwarns = 0;
}

end_file() {
	/* wrap up processing of file */
	fclose(infile);
}

end_assembly() {
	int i;

	for (i = 0; i < NR_INT_FILES; i++ ) {
#		ifdef DEBUG
		TRACE("end_assembly",1,"Unlink temp file: %s", intfilename[i]);
#		endif
		unlink (intfilename[i]);
	}
}

as_abort(exit_value)
int exit_value;
{
	end_assembly();
	unlink(otfn__outfilename);

	/* Delete map file on error */
	if (mapfd) {
		char *mapname = malloc(strlen(otfn__outfilename) + 5);
		if (mapname) {
			strcpy(mapname, otfn__outfilename);
			char *dot = strrchr(mapname, '.');
			if (dot) *dot = '\0';
			strcat(mapname, ".map");
			fclose(mapfd);
			unlink(mapname);
			free(mapname);
			mapfd = NULL;
		}
	}

	exit(exit_value);
}

as_error(str, s1, s2, s3, s4, s5, s6)
char *str;
{
	char dummy[100]; /* Save space on stack for all arguements */

	fprintf(stderr,str,s1,s2,s3,s4,s5,s6);
	fprintf(stderr,"\n");
}
