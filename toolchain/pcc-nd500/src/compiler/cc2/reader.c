/*============================== DESCRIPTION =================================
| SCCS ID	: @(#)reader.c	3.1	88/08/24
| Function	: Contains the major logic of the code generator. 
|------------------------------- GLOBAL DATA ---------------------------------
| Defined:
|   filename[]	: name of the source file. 
|   ftnno	: Number of the current function.
|   lineno	: Current line number in source file.
|   finp,foup	: Code generator input/output streams.
|   namebuf[]	: Buffer for input names.
|   nbufptr	: Current name pointer.
|   nbufctr	: Index in namebuf.
|   prog_name	: Code generator program name.
|   nrecur	: Recursion counter.
|   lflag	: option flag - output source filename and line numbers
|   Wflag	: option flag - suppress warnings.
|   aadebug	: debug flag -
|   cdebug	: debug flag -
|   edebug	: debug flag - print expression trees after reading them.
|   mdebug	: debug flag - match() debugging.
|   mmdebug	: debug flag -
|   odebug	: debug flag - order() debugging.
|   radebug	: debug flag - rallo() debugging.
|   rdebug	: debug flag - register (de)allocation debugging.
|   sdebug	: debug flag - tshape() debugging.
|   ssdebug	: debug flag - storage debugging.
|   tdebug	: debug flag - ttype() debugging.
|   udebug	: debug flag - Sethi-Ullman debugging.
|   xdebug	: debug flag - only top-levels of trees output.
|   vdebug	: debug flag -
|   tmpoff	: offset of first temporary, in bits for current block.
|   maxoff	: Maximum temporary offset over all blocks in current ftn,
|		  in bits.
|   baseoff	: Base offset of current block 
|   maxtemp	: Maximum current offset from baseoff.
|   stotree	: Pointer to subtree that had been stored.
|   stocook	: Stores cookie of subtree stored.
|   maxtreg	: Maximum temporary register number.
|   deli	: Increment/decrement(++/--) Delay counter. (Delay i).
|   deltrees[]  : Array of pointers to trees that have been delayed.
|   negrel[]	: Array holding relationals and negatives of relationals.
|   cnames[]	: Array of pointers to cookie names.
|--------------------------------- HISTORY -----------------------------------
|Version: Date		: Author	: Notes
|  1.1	| 02-JAN 1985	| 		| Created.
|  1.2	| 14-JAN 1985	| Steve Marsden	| Delete unused definitions.
|  1.3	| 23-JAN 1985	| Eric Padua 	| Documentation.
|  1.4	| 23-JAN 1985	| Eric Padua 	| Documentation.
|  1.5	| 25-JAN 1985	| Eric Padua	| Integrate ACE changes
|  1.6	| 31-JAN 1985	| Steve Marsden	| Documentation.
|  2.1	| 07-FEB 1985	| Steve Marsden	| Implement code generator changes.
|  2.2	| 07-FEB 1985	| Steve Marsden	| Only define prog_name for code
|					  generator.
|  2.5	| 28-MAR 1985	| Steve Marsden	| New usage of LogVersion
|  2.6	| 26-SEP 1985	| Eric Padua	| Allow CCODES to handle types other
|	|		|		| than INT
|  2.7	| 03-OCT 1985	| Eric Padua	| Same as 2.6
`---------------------------------------------------------------------------*/
# include "mfile2.h"

static char *sccs_id = "@(#)reader.c	3.1(NDIX 1.1)	88/08/24" ;

/*	some storage declarations */

# ifdef ONEPASS
# include "messages.h"
# else ONEPASS
char	*prog_name;
char	filename[1024] = "" ;	/* the name of the source file */
int	ftnno = 0 ;		/* number of current function */
int	lineno = 0 ;	/* line no. in source file */
int	language = 0 ;	/* source language */
FILE	*finp,
	*fout;
int	mdebug = 0 ,
	mmdebug = 0 ,
	ssdebug = 0 ,
	aadebug = 0 ,
	cdebug = 0 ;
# endif ONEPASS

char	namebuf[ NAMBUFL ];
char	*nbufptr = namebuf;
int	nbufctr = 0;

int	nrecur = 0 ;
int	lflag = 0 ;
int	Wflag = 0;
int	edebug = 0,
	xdebug = 0,
	udebug = 0,
	vdebug = 0,
	rdebug = 0,
	radebug = 0,
	sdebug = 0,
	tdebug = 0,
	odebug = 0;

OFFSZ tmpoff;  /* offset for first temporary, in bits for current block */
OFFSZ maxoff;  /* maximum temporary offset over all blocks in current ftn, in bits */
int maxtreg;

NODE *stotree;
int stocook;

OFFSZ baseoff = 0;
OFFSZ maxtemp = 0;

extern	char *version[] ;

/*============================== DESCRIPTION =================================
| Name		: p2init
| Function	: Set the values of the pass2 options (arguments).
| Method	: Read in the arguments and set the appropriate flags.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   argc	: Number of parameters.
|   argv	: Pointer to options string.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   aadebug	: Increment debug pointer,(Node count).
|   mmdebug	: Increment debug pointer.
|   odebug	: Increment debug pointer,(orders).
|   ssdebug	: Increment debug pointer,(Storage information).
|   radebug	: Increment debug pointer,(rallo).
|   cdebug	: Increment debug pointer.
|   edebug	: Increment debug pointer,(expressions).
|   mdebug	: Increment debug pointer,(match).
|   rdebug	: Increment debug pointer,(register allocation).
|   sdebug	: Increment debug pointer,(shapes).
|   tdebug	: Increment debug pointer,(type calls).
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
p2init( argc, argv ) char *argv[];{

	register int c;
	register char *cp;

	allo0();  /* free all regs */
	prog_name = argv[0] ;	/* get program name */

	for( c=1; c<argc; ++c ){
		if( *(cp=argv[c]) == '-' ){
			while( *++cp ){
				switch( *cp ){
				case 'A':
					++aadebug;
					break;

				case 'M':
					++mmdebug;
					break;

				case 'O':  /* orders */
					++odebug;
					break;

				case 'S':
					++ssdebug;
					break;

				case 'a':  /* rallo */
					++radebug;
					break;

				case 'c':
					++cdebug;
					break;

				case 'e':  /* expressions */
					++edebug;
					break;

				case 'l':
					++lflag;
					break;

				case 'm':
					++mdebug; /* for match */
					break;

				case 'o':
					if( fout != stdout )
						cerror("multiple -o options");
					if( ++c >= argc )
						cerror("no filename with -o");
					if( (fout = fopen( argv[c], "w")) == NULL )
						cerror("cannot create %s", argv[c]);
					break;

				case 'r':  /* register allocation */
					++rdebug;
					break;

				case 's':  /* shapes */
					++sdebug;
					break;

				case 't':  /* ttype calls */
					++tdebug;
					break;

				case 'u':  /* Sethi-Ullman testing (machine dependent) */
					++udebug;
					break;

				case 'v':
					++vdebug;
					break;

				case 'x':  /* general machine-dependent debugging flag */
					++xdebug;
					break;

				case 'w':  /* Suppress warnings */
				case 'W':
					++Wflag;
					break;

				case 'V':  /* Verbose */
					logVersion(version[0],version[1],version[2]);
					break;

				default:
					cerror( "bad option: %c", *cp );
					}
				}
			} else {
				if( finp != stdin )
					cerror("multiple input files");
				if( (finp = fopen( argv[c], "r")) == NULL )
					cerror("cannot read %s", argv[c] );
			}
		}

	mkdope(); 	/* Set up operator information arrays(tables)	*/
	setrew();	/* Set rewrite table (rwtable), set up operator
			   pointer array into template match table    */

	}

/*============================== DESCRIPTION =================================
| Name		: mainp2
| Function	: Main program (entry point into code generator).
| Method	: Read first characters of intermediate code, and determine
|		  the logic of the code generator.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   argc	: Number of parameters.
|   argv	: Pointer to options string.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   baseoff	: Absolute base offset.
|   namebuf	: Name buffer.
| Modified:
|   maxtemp	: Maximum number of temporary locations.
|   maxtreg	: Maximum temporary register number.
|   nbufctr	: Name buffer counter.
|   nbufptr	: name pointer.
|   lineno	: Current line number.
|   ftnno	: Number of the current function.
|   tmpoff	: offset of first temporary, in bits for current block.
|   maxoff	: Maximum temporary offset over all blocks in current ftn,
|   nrecur	: Number of recursions set to 0.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
|  1.2	| 28-MAR-85	| Steve Marsden	| Use the new 'version' string array
|					  in call to logVersion().
|  2.8	| 25-OCT-85	| Steve Marsden	| Allow '-V' flag, control version
|	|		|		| reporting by REPORT.
`---------------------------------------------------------------------------*/
# ifndef ONEPASS

unsigned int caloff();
extern unsigned int offsz;

mainp2( argc, argv ) char *argv[]; {
	register temp;
	register c;
	register char *cp;
	register NODE *p;
	register FILE *fp;
	int dummy;

	finp = stdin;
        fout = stdout;


	offsz = caloff();
	p2init( argc, argv );	/*  Process options */
	tinit();

# ifdef REPORT
	logVersion(version[0],version[1],version[2]);
# endif REPORT
	fp = finp;
	while( (c=getc( fp )) > 0 ) switch( c ){
	default:
	case RPAR:
		/* copy line unchanged */
		if ( c != RPAR ) {
			werror("unrecognised character '%c' at start of line.",c);
			PUTCHAR( c );  /*  initial char  */
		}
		else	werror("use of assembler in source code.");
		while( (c=getc( fp )) > 0 ){
			PUTCHAR(c);  	/*  Write out line unchanged  */
			if( c == '\n' ) break;
			}
		continue;

	case BBEG:
		/* beginning of a block */
		temp = rdin(10);  /* ftnno */
		tmpoff = baseoff = (unsigned int) rdin(10); /* autooff for block gives max offset of autos in block */
		maxtreg = rdin(10);
		dummy = rdin(10);	/* dummy for ND500 	*/
		if( getc( fp ) != '\n' ) cerror( "intermediate file format error");

		if( temp != ftnno ){ /* beginning of function */
			maxoff = baseoff;
			ftnno = temp;
			maxtemp = 0;
			}
		else {
			if( baseoff > maxoff ) maxoff = baseoff;
			/* maxoff at end of ftn is max of autos and temps
			   over all blocks in the function */
			}
		setregs();
		continue;

	case BEND:  /* end of block */
		SETOFF( maxoff, ALSTACK );
		eobl2();
		while( (c=getc( fp )) != '\n' ){
			if( c <= 0 ) cerror( "intermediate file format eof" );
			}
		continue;

	case EXPR:  /* expression */
		lineno = rdin( 10 );
		/* bound the copy: filename[1024]; an over-long path used to
		   run past the buffer into adjacent globals */
		for( cp=filename; (c=getc( fp )) != '\n'; )
			if( cp < &filename[1023] ) *cp++ = (char)c;
		*cp = '\0';
		if( lflag ) lineid( lineno, filename );

		tmpoff = baseoff;  /* expression at top level reuses temps */
		nbufptr = namebuf; /* reset name buffer pointer and counter */
		nbufctr = 0;
		p = eread();

		if( edebug ) fwalk( p, eprint, 0 );

		MYREADER(p);  /* do your own laundering of the input */

		nrecur = 0;
		delay( p );  /* expression statement  throws out results */
		reclaim( p, RNULL, 0 );

		allchk();
		tcheck();
		continue;

	case TIC:
		/* read IC code */
		rdic();
		continue;

		}

	/* EOF */
	return(nerrors);

	}

# endif ONEPASS

/*============================== DESCRIPTION =================================
| Name		: p2compile
| Function	: Generate code for tree rooted at p.
| Method	: Call delay(),to generate code.
|		       reclaim(), to reclaim resources, and reduce tree.
|		       allchk(), to check everything is ok.
| Notes		: Only used in ONEPASS operation.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree to be processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   nrecur	: Number of recursions set to 0.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
# ifdef ONEPASS

p2compile( p ) NODE *p; {

	if( lflag ) lineid( lineno, filename );
	tmpoff = baseoff;  /* expression at top level reuses temps */
	/* generate code for the tree p */
	if( edebug ) fwalk( p, eprint, 0 );

	MYREADER(p);  /* do your own laundering of the input */
	nrecur = 0;
	delay( p );  /* do the code generation */
	reclaim( p, RNULL, 0 );
	allchk();
	/* can't do tcheck here; some stuff (e.g., attributes) may be around from first pass */
	/* first pass will do it... */
	}

/*============================== DESCRIPTION =================================
| Name		: p2bbeg
| Function	: Set up register information for the beginning of a
|		  function block, and begin function.
| Method	: Set up offsets to local data storage.
|		  Call setregs(), to set up registers.
| Notes		: Only used in ONEPASS operation.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   aoff	: Max offset for autos and temporaries in current ftn
|   myreg	: No. of register to be used.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   ftnno	: Number of current function.
| Modified:
|   tmpoff	: offset of first temporary, in bits for current block,
|		  set to aoff.
|   baseoff	: Base offset of current block ,set to aoff
|   maxtreg	: Current max. reg. number ,set to myreg.
|   maxoff	: Maximum temporary offset over all blocks in current ftn,
|		  in bits, set to baseoff.
|   maxtemp	: Maximum current offset from baseoff, set to 0.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
p2bbeg( aoff, myreg ) {
	static int myftn = -1;

	tmpoff = baseoff = (unsigned int) aoff;
	maxtreg = myreg;
	if( myftn != ftnno ){ /* beginning of function */
		maxoff = baseoff;
		myftn = ftnno;
		maxtemp = 0;
		}
	else {
		if( baseoff > maxoff ) maxoff = baseoff;
		/* maxoff at end of ftn is max of autos and temps over all blocks */
		}
	setregs();
	}


/*============================== DESCRIPTION =================================
| Name		: p2bend
| Function	: Set up end of function block.
| Method	: Self evident.
|		  Calls eobl2(); end of block for pass 2.
| Notes		: Only used in ONEPASS operation.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   maxoff	: Maximum temporary offset over all blocks in current ftn,
|		  in bits.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
p2bend(){
	SETOFF( maxoff, ALSTACK );
	eobl2();
	}

# endif ONEPASS

/*============================== DESCRIPTION =================================
| Name		: delay
| Function	: Logic of delay process, to delay processing of certain
|		  operators (++,--,comma), so that expressions can be calculated
|		  correctly. 
| Method	: Look for delayable operators by call to delay1(),and delay2().
|		  Generate code for those subtrees not delayed, by calling
|		  codgen().
|		  Process remaining subtrees (that hed been delayed).
| Note		: don't delay ++ and -- within calls or things like getchar
|		  (in their macro forms) will start behaving strangely.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree to try and delay.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   deltrees[]	: Array of pointer to the top of the delayed subtrees.
| Modified:
|   deli	: Counter of delayed operators.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
NODE *deltrees[DELAYS];
int deli;

void
delay( p ) register NODE *p; {
	register i;

	/* look for visible COMOPS, and rewrite repeatedly */

	while( delay1( p ) ) { /* VOID */ }

	/* look for visible, delayable ++ and -- */

	deli = 0;
	delay2( p );	/* delay ++ -- operators */
	codgen( p, FOREFF );  /* do what is left */
	for( i = 0; i<deli; ++i ) codgen( deltrees[i], FOREFF );  /* do the rest */
	}

/*============================== DESCRIPTION =================================
| Name		: delay1
| Function	: Look for delayable operator nodes and move down the 
|		  left or right subtrees if one found, setting p subtree 
|		  to be processed.
|		  Deal with comma operators.
| Method	: Get the operator and type of node at p.
|		  If the type is a leaf type, then return 0 (cannot delay).
|		  Check the operator.
|		  If it is ?,&&,or ||, operator then call delay1 recursively
|		  moving down left branch of node.
|		  If comma operator is encountered ,call delay1 recursively
|		  and move down left branch.
|		  Copy the right branch into node p, and return 1 (delayed).
|		  Otherwise return recursive calls to  delay1 on left
|		  or right subtrees, trying to find delayable ops.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to tree being processed.
| Output:
| Return:
|   0		: Cannot delay node.
|   1		: Comma operator node delayed.
|   Recursive calls to delay1() also returned, moving down left or right
|   subtrees.	
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
delay1( p ) register NODE *p; {
	register o, ty;

	o = p->in.op;
	ty = optype( o );
	if( ty == LTYPE ) return( 0 );
	else if( ty == UTYPE ) return( delay1( p->in.left ) );

	switch( o ){

	case QUEST:
	case ANDAND:
	case OROR:
		/* don't look on RHS */
		return( delay1(p->in.left ) );

	case COMOP:  /* the meat of the routine */
		delay( p->in.left );  /* completely evaluate the LHS */
		/* rewrite the COMOP */
		/* Right subtree is copied into p */
		{ register NODE *q;
			q = p->in.right;
			ncopy( p, p->in.right ); /* copy right subtree to p */
			free_node( q );
			}
		return( 1 );
		}
	/* Recursively move down the tree if a delayable op. is encountered.  */
	return( delay1(p->in.left) || delay1(p->in.right ) );
	}

/*============================== DESCRIPTION =================================
| Name		: delay2
| Function	: Look for delayable inrement/decrement (++/--) operators
|		  recursively, and set up subtree for processing if found.
| Method	: Look at operator and type of node p.
|		  If a conditional or a call operator is found, do nothing
|		  and return.
|		  If an increment/decrement op is found then,
|		  If the left op of the left son is REG,NAME,or OREG then ,
|		  If the number of --/++ delays is < the max allowable then,
|		  Set the delay pointer to the node delayeble,
|		  Delete the right son (constant),
|		  Move the left subtree up to p, and return.
|		  Otherwise if the original operator is not conditional,
|		  or a call ,or a ++/-- op, then call delay2 recursively,
|		  moving down the left or right subtrees.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   deli	: Count of the number of increment/decrement delays updated.
|   deltrees[]	: Array of pointers to the head of trees that have been
|		  delayed because of inrement/decrement operators.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
delay2( p ) register NODE *p; {

	register o, ty;
	o = p->in.op;
	ty = optype( o );

	switch( o ){

	case NOT:
	case QUEST:
	case ANDAND:
	case OROR:
	case CALL:
	case UNARY CALL:
	case STCALL:
	case UNARY STCALL:
	case FORTCALL:
	case UNARY FORTCALL:
	case COMOP:
	case CBRANCH:
		/* for the moment, don't delay past a conditional context, or
		/* inside of a call */
		return;

	case INCR:
	case DECR:
		/* Delay node p, if the operator of the left son is:
		 *		REG or NAME or OREG			*/
		if( deltest( p ) ){
			if( deli < DELAYS ){  /* If No. --/++ delays < max no */
				register NODE *q;
				deltrees[deli++] = tcopy(p);
				q = p->in.left;
				free_node( p->in.right );  /* zap constant */
				ncopy( p, q );   /* Copy left subtree to p */
				free_node( q );
				return;
				}
			}

		}

	if( ty == BITYPE ) delay2( p->in.right );
	if( ty != LTYPE ) delay2( p->in.left );
	}

/*============================== DESCRIPTION =================================
| Name		: codgen
| Function	: Control the code generation on tree p.
| Method	: While there are trees stored,
|		  Put p into canonical form and create OREG nodes (canon(p)).
|		  Store any subtrees of p that need storing.
|		  Generate code for stored trees.
|	 	  If there are no more trees stored,
|		  Generate code for the rest of tree p.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree currently being processed.
|   cookie	: Preferred objective of processing tree p.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   stocook	: The cookie corresponding to the tree to be stored.
| Modified:
|   stotree	: Pointer to the subtree stored.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
codgen( p, cookie ) NODE *p; {

	for(;;){
		canon(p);  /* creates OREG from * if possible and does sucomp */
		stotree = NIL;
		if( edebug ){
			printf( "store called on:\n");
			fwalk( p, eprint, 0 );
			}
		store(p);
		if( stotree==NIL ) break;

		/* because it's minimal, can do w.o. stores */

		order( stotree, stocook );
		}

	order( p, cookie );

	}

/*============================== DESCRIPTION =================================
| Name		: prcook
| Function	: Print out description of cookie names, for debugging purposes.
| Method	: Self evident.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   cookie	: Preferred objective for processing tree.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   cnames[]	: Array holding cookie names for tree being processed. 
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
char *cnames[] = {
	"SANY",
	"SAREG",
	"STAREG",
	"SBREG",
	"STBREG",
	"SCC",
	"SNAME",
	"SCON",
	"SFLD",
	"SOREG",
	"STARNM",
	"STARREG",
	"INTEMP",
	"FORARG",
	"SWADD",
	0,
	};

void
prcook( cookie ){

	int i, flag;

	if( cookie & SPECIAL ){
		if( cookie == SZERO ) printf( "SZERO" );
		else if( cookie == SONE ) printf( "SONE" );
		else if( cookie == SMONE ) printf( "SMONE" );
		else printf( "SPECIAL+%d", cookie & ~SPECIAL );
		return;
		}

	flag = 0;
	for( i=0; cnames[i]; ++i ){
		if( cookie & (1<<i) ){
			if( flag ) printf( "|" );
			++flag;
			printf( cnames[i] );
			}
		}

	}

/*============================== DESCRIPTION =================================
| Name		: order
| Function	: Generate code, and apply major code generation logic, 
|		  to tree p.
| Method	: Check that max. no. of recursions has not been exceeded.
|		  Put tree p into canonical form and put in OREG nodes.
|		  If tree p is now in a shape acceptable by the cookie,
|		  except for FOREFF,FORREW,INTEMP cookies, then exit.
|		  Look at operator at p.
|		  Try to match operator with matching given in operator
|		  table (opptr[], array of pointers in to template match table
|		  corresponding to simple operators).
|		  If a 'hard operator' is encountered set up pointers to
|		  left and right subtrees (p1, and p2).
|		  Deal with code generation of these operators.
|		  Clean up, reclaiming all possible registers,
|		  Else return error if cannot generate code.
| Notes		: May call codgen() recursively.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|  p		: Pointer to the top of the tree currently being processed.
|  cook		: Preferred objective of processing tree p (cookie).
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   opst[]	: Vector containing names for ops.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
order(p,cook) register NODE *p; {

	register o, ty, m;
	int m1;
	int cookie;
	register NODE *p1, *p2;

	cookie = cook;
	rcount();
	canon(p);
	rallo( p, p->in.rall );
	goto first;
	/* by this time, p should be able to be generated without stores;
	   the only question is how */

	again:

	cookie = cook;
	rcount();
	canon(p);
	rallo( p, p->in.rall );
	/* if any rewriting and canonicalization has put
	 * the tree (p) into a shape that cook is happy
	 * with (exclusive of FOREFF, FORREW, and INTEMP)
	 * then we are done.
	 * this allows us to call order with shapes in
	 * addition to cookies and stop short if possible.
	 */
	if( tshape(p, cook &(~(FOREFF|FORREW|INTEMP))) )return;

	first:
	if( odebug ){
		printf( "order( %p, ", p );
		prcook( cookie );
		printf( " )\n" );
		fwalk( p, eprint, 0 );
		}

	o = p->in.op;
	ty = optype(o);

	/* first of all, for most ops, see if it is in the table */

	/* look for ops */

	switch( m = o ){

	default:
		/* look for op in table */
		for(;;){
			if( (m = match( p, cookie ) ) == MDONE ) goto cleanup;
			else if( m == MNOPE ){
				if( !(cookie = nextcook( p, cookie ) ) ) goto nomat;
				continue;
				}
			else break;
			}
		break;

	case COMOP:
	case FORCE:
	case CBRANCH:
	case QUEST:
	case ANDAND:
	case OROR:
	case NOT:
	case UNARY CALL:
	case CALL:
	case UNARY STCALL:
	case STCALL:
	case UNARY FORTCALL:
	case FORTCALL:
		/* don't even go near the table... */
		;

		}
	/* get here to do rewriting if no match or
	 * fall through from above for hard ops 
	 * Set up pointers to left and right subtrees of p  
	 */
	p1 = p->in.left;
	/* If binary type (has a right son), setup pointer to it	*/
	if( ty == BITYPE ) p2 = p->in.right;
	else p2 = NIL;
	
	if( odebug ){
		printf( "order( %p, ", p );
		prcook( cook );
		printf( " ), cookie " );
		prcook( cookie );
		printf( ", rewrite %s\n", opst[m] );
		}

	/* Deal with hard operators	*/
	switch( m ){
	default:	/* Cannot generate code */
		goto nomat;

	case COMOP:	/* Code generation strategy for comma op	*/
		codgen( p1, FOREFF );
		p2->in.rall = p->in.rall;
		codgen( p2, cookie );
		if( p2->in.op == FREE )
			free_node( p );
		else {	/* Reduce tree	*/
			ncopy( p, p2 );
			free_node( p2 );
		}
		goto cleanup;

	case FORCE:
		/* recurse, letting the work be done by rallo */
		order( p->in.left, cook = INTAREG|INTBREG );
		reclaim( p, RLEFT, cook );
		goto cleanup;

	case CBRANCH:	/* Code generation strategy for comma op	*/
		o = p2->tn.lval;
		cbranch( p1, -1, o );
		free_node( p2 );
		free_node( p );
		return;

	case QUEST:	/* Code generation strategy for comma op	*/
		cbranch( p1, -1, m=getlab() );
		p2->in.left->in.rall = p->in.rall;
		codgen( p2->in.left, INTAREG|INTBREG );
		/* force right to compute result into same reg used by left */
		p2->in.right->in.rall = p2->in.left->tn.rval|MUSTDO;
		reclaim( p2->in.left, RNULL, 0 );
		cbgen( 0, m1 = getlab(), 'I' );
		deflab( m );
		codgen( p2->in.right, INTAREG|INTBREG );
		deflab( m1 );
		p->in.op = REG;  /* set up node describing result */
		p->tn.lval = 0;
		p->tn.rval = p2->in.right->tn.rval;
		p->in.type = p2->in.right->in.type;
		tfree( p2->in.right );
		free_node( p2 );
		goto cleanup;

	case ANDAND:
	case OROR:
	case NOT:  /* Logical operators */
		/* if here, must be a logical operator for 0-1 value */
		p1 = talloc();
		*p1 = *p;	/* for register alloction info */
		cbranch( p1, -1, m=getlab() );
		p->in.op = CCODES;
		/*
		 * EMP Logica 3rd October 1985
		 * - Needs to be able to handle other types besides INT
		 * ie. SHORT, CHAR , This is for other languages other
		 * than C
		 * p->in.type = INT;
		 */
		if ( language == L_C )
			p->in.type = INT;
		else
			p->in.type = p->in.left->in.type; /* EMP */
		p->bn.label = m;
		order( p, INTAREG );
		goto cleanup;

	case FLD:	/* fields of funny type */
		if ( p1->in.op == UNARY MUL ){
			offstar( p1->in.left, cook );
			goto again;
			}

	case UNARY MINUS:
		/* Call recursively on left subtree	*/
		order( p1, INBREG|INAREG ); 
		goto again;

	case NAME:
		/* all leaves end up here ... */
		if( o == REG ) goto nomat;
		order( p, INTAREG|INTBREG );
		goto again;

	case INIT:
		uerror( "illegal initialization" );
		return;

	case UNARY FORTCALL:
		p->in.right = NIL;

	case FORTCALL:
		o = p->in.op = UNARY FORTCALL;
		if( genfcall( p, cookie ) ) goto nomat;
		goto cleanup;

	case UNARY CALL:
		p->in.right = NIL;

	case CALL: 	/* Call node	*/
		o = p->in.op = UNARY CALL;
		if( gencall( p, cookie ) ) goto nomat;
		goto cleanup;

	case UNARY STCALL:
		p->in.right = NIL;

	case STCALL:
		o = p->in.op = UNARY STCALL;
		if( genscall( p, cookie ) ) goto nomat;
		goto cleanup;

		/* if arguments are passed in register, care must be taken that reclaim
		/* not throw away the register which now has the result... */

	case UNARY MUL:
		if( cook == FOREFF ){
			/* do nothing */
			order( p->in.left, FOREFF );
			free_node( p );
			return;
			}
		offstar( p->in.left, cook );
		goto again;

	case INCR:  /* INCR and DECR */
		if( setincr(p, cook) ) goto again;

		/* x++ becomes (x += 1) -1; */

		if( cook & FOREFF ){  /* result not needed so inc or dec and be done with it */
			/* x++ => x += 1 */
			p->in.op = (p->in.op==INCR)?ASG PLUS:ASG MINUS;
			goto again;
			}

		p1 = tcopy(p);
		reclaim( p->in.left, RNULL, 0 );
		p->in.left = p1;
		p1->in.op = (p->in.op==INCR)?ASG PLUS:ASG MINUS;
		p->in.op = (p->in.op==INCR)?MINUS:PLUS;
		goto again;

	case STASG:
		if( setstr( p, cook ) ) goto again;
		goto nomat;

	case ASG PLUS:  /* and other assignment ops */
		if( setasop(p, cook) ) goto again;

		/* there are assumed to be no side effects in LHS */

		p2 = tcopy(p);
		p->in.op = ASSIGN;
		reclaim( p->in.right, RNULL, 0 );
		p->in.right = p2;
# ifdef ACE
		p2->in.op = NOASG p2->in.op;
# endif ACE
		canon(p);
		rallo( p, p->in.rall );

		if( odebug ) fwalk( p, eprint, 0 );

		order( p2->in.left, INTBREG|INTAREG );
		order( p2, INTBREG|INTAREG );
		goto again;

	case ASSIGN:
		if( setasg( p, cook ) ) goto again;
		goto nomat;


	case BITYPE:
		if( setbin( p, cook ) ) goto again;
		/* try to replace binary ops by =ops */
		switch(o){

		case PLUS:
		case MINUS:
		case MUL:
		case DIV:
		case MOD:
		case AND:
		case OR:
		case ER:
		case LS:
		case RS:
			p->in.op = ASG o;
			goto again;
			}
		goto nomat;

		}

	cleanup:

	/* if it is not yet in the right state, put it there */

	if( cook & FOREFF ){	/* reclaim all resources	*/
		reclaim( p, RNULL, 0 );
		return;
		}

	if( p->in.op==FREE ) return;
	if( tshape( p, cook ) ) return;

	if( (m=match(p,cook) ) == MDONE ) return;

	/* we are in bad shape, try one last chance */
	if( lastchance( p, cook ) ) goto again;

	nomat:
	/* no match found */
	cerror( "no table entry for op %s", opst[p->in.op] );

	}

int callflag;
int fregs;

/*============================== DESCRIPTION =================================
| Name		: store
| Function	: Find a subtree of p which should be stored.
| Method	: Look at the operator and type at node p.
|		  Take the appropriate action according to operator.
|	   	  If the Sethi-Ullman no. (Estimated no. of registers required
|		  to process tree p, is > No. free registers store tree
|		  and cookie.
|		  Recursively call store() moving down left/right subtree of p.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree currently being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   ssdebug	: Store debugging flag.
|   fregs	: No. free registers.
| Modified:
|   callflag	: No. calls incremented if a call node is encountered.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
store( p ) register NODE *p; {

	register o, ty;

	if (ssdebug) {  /* Store debugging  */
		printf("Store:\n");
		fwalk( p, eprint, 0);
	}
	o = p->in.op;
	ty = optype(o);

	if( ty == LTYPE ) return;

	switch( o ){

	/* Call with no args, increment callflag  */
	case UNARY CALL:
	case UNARY FORTCALL:
	case UNARY STCALL:
		++callflag;
		break;

	case UNARY MUL:  	/* Try to store assignment op	*/
		if( asgop(p->in.left->in.op) ) stoasg( p->in.left, UNARY MUL );
		break;

	case CALL:
	case FORTCALL:
	case STCALL:
	/* Calls with arguments		
	 * Store left subtree of call node	 
	 * Since args of a call node lie in right subtree, call stoarg on right
	 * subtree.			*/
		store( p->in.left );
		stoarg( p->in.right, o );
		++callflag;
		return;

	case COMOP:
	/* Mark calls in right subtree of node.
	 * If the Sethi-Ullman no. (estimated reg requirements) of
	 * right subtree > No. free registers, then store p with INTEMP
	 * cookie. 
	 * Call store() recursively on left subtree of p.	*/
		markcall( p->in.right );
		if( p->in.right->in.su > fregs ) SETSTO( p, INTEMP );
		store( p->in.left );
		return;

	case ANDAND:
	case OROR:
	case QUEST:
		markcall( p->in.right );
	/* If Sethi-Ullman No. > No. free regs, then store p  */
		if( p->in.right->in.su > fregs ) SETSTO( p, INTEMP );
	case CBRANCH:   /* to prevent complicated expressions on the LHS from being stored */
	case NOT:
		constore( p->in.left );	/* Deal with conditional expressions */
		return;

		}

	if( ty == UTYPE ){	/* If unary type */
		store( p->in.left );
		return;
		}

	if( asgop( p->in.right->in.op ) ) stoasg( p->in.right, o );

	/* If the Sethi-Ullman no. (estimated reg requirements) of
	   right subtree > No. free registers, then must try to store p */
	if( p->in.su>fregs ){ /* must store */
		mkadrs( p );  /* set up stotree and stocook to subtree
				 that must be stored */
		}

	store( p->in.right ); 	/* Call store() recursively on right    */
	store( p->in.left );	/* or left subtrees.			*/
	}

/*============================== DESCRIPTION =================================
| Name		: constore
| Function	: Deal with the storing of conditional expressions. 
|		  Avoid storing conditional expressions, because the order
|		  of evaluation is predetermined.
| Method	: Examine the operator of tree p.
|		  If special case of NOT operator, then call constore 
|		  recursively on left subtree.
|		  If &&,|| or ? operator is found mark any calls below p.
|		  Call store(p). - constore is called from store with a subtree
|		  of p, thus calling store within constore, effectively avoids 
|		  storing the conditional node (Restarts store() with p moved
|		  down one of the subtrees).
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top of the tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
constore( p ) register NODE *p; {

	switch( p->in.op ) {

	case ANDAND:
	case OROR:
	case QUEST:
		markcall( p->in.right );
	case NOT:
		constore( p->in.left );
		return;

		}

	store( p );
	}

/*============================== DESCRIPTION =================================
| Name		: markcall
| Function	: Mark off calls below the current node.
| Method	: Examine the operator at node p.
|		  If the current node is a call operator , increment
|		  the call flag, then exit.
|		  If the op is not a call node, then examine the type of
|		  node.
|		  If the type is a binary type ( has left and right sons),
|		  then call markcall recursively on the right subtree,
|		  searching for call nodes.
|		  If the type is a unary type then move down the left subtree
|		  and test that operator again (start the function again,
|		  without recursion).
|		  If the type is a leaf type then exit.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   callflag	: Incremented to keep a count of the number of calls below
|		  the current node.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
markcall( p ) register NODE *p; {

	again:
	switch( p->in.op ){

	case UNARY CALL:
	case UNARY STCALL:
	case UNARY FORTCALL:
	case CALL:
	case STCALL:
	case FORTCALL:
		++callflag;
		return;

		}

	switch( optype( p->in.op ) ){

	case BITYPE:
		markcall( p->in.right );
	case UTYPE:
		p = p->in.left;
		/* eliminate recursion (aren't I clever...) */
		goto again;
	case LTYPE:
		return;
		}

	}

/*============================== DESCRIPTION =================================
| Name		: stoarg
| Function	: Deal with storing arguments to calls.
| Method	: stoarg is called using the right subtree of p, since args
|		  are located on the right branch of call nodes.
|		  Check operator.
|		  If it is CM (Comma), then there is more than 1 arg (at least
|		  2 args), so call stoarg recursively for the left subtree.
|		  Set p to point to the right subtree (next arg).
|		  set callflag to 0.
|		  Call store() using right subtree.
| Notes		: Calls to STOARG,STOSTARG, and STOFARG ,do nothing.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to the top of current tree being processed.
|   calltype	: Holds type of call. (redundant).
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   callflag	: As call node is processed, callflag set to 0.
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
stoarg( p, calltype ) register NODE *p; {

	if( p->in.op == CM ){
		stoarg( p->in.left, calltype );
		p = p->in.right ;
		}
	if( calltype == CALL ){
		STOARG(p); 	/* Call does nothing - dummy call */
		}
	else if( calltype == STCALL ){
		STOSTARG(p);	/* Call does nothing - dummy call */
		}
	else {
		STOFARG(p);	/* Call does nothing - dummy call */
		}
	callflag = 0;
	store(p);
	if( callflag ){ /* prevent two calls from being active at once  */
		SETSTO(p,INTEMP);
		store(p); /* do again to preserve bottom up nature....  */
		}
	}

/*============================== DESCRIPTION =================================
| Name		: cbranch
| Function	: Evaluate conditional for p, and branch to true or false
|		  accordingly,(Conditional Branch).
| Method	: Examine the conditional operator at p.
|		  Generate code for the operator, depending on the resulting
|		  conditions, (using condition codes).
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
|   true	: Condition indicator (if <0 not true).
|   false	: Condition indicator (if <0 not false).
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   negrel[]	: Array holding relationals, and negatives of relationals.
|		  Used to give oppesite relations.
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
  /* negatives of relationals */
int negrel[] = { NE, EQ, GT, GE, LT, LE, UGT, UGE, ULT, ULE } ;

void
cbranch( p, true, false ) NODE *p; {

	register o, lab, flab, tlab;

	lab = -1;

	switch( o=p->in.op ){

	case ULE:
	case ULT:
	case UGE:
	case UGT:
	case EQ:
	case NE:
	case LE:
	case LT:
	case GE:
	case GT:
		if( true < 0 ){
		/* If not true then
		 * set the op of p (op->in.op) to be the negative of o.
		 * This is done by taking the o-EQ value in negrel.
		 * Thus the ordering of negrel is important.
		 * set true to be >0 ie. true, and false <0.
		 */
			o = p->in.op = negrel[ o-EQ ];
			true = false;
			false = -1;
			}
		if( p->in.right->in.op == ICON && p->in.right->tn.lval == 0 &&
					p->in.right->in.name == NULL ){
		/* If right son of p is a 'normal' constant	*/
			switch( o ){

			case UGT:
			case ULE:
				o = p->in.op = (o==UGT)?NE:EQ;
			case EQ:
			case NE:
			case LE:
			case LT:
			case GE:
			case GT:
				if( logop(p->in.left->in.op) ){
					/* strange situation: e.g., (a!=0) == 0 */
					/* must prevent reference to p->in.left->lable, so get 0/1 */
					/* we could optimize, but why bother */
					codgen( p->in.left, INAREG|INBREG );
					}
				/* Process left subtree for condition codes
				 * Generate conditional branch code for p
				 */
				codgen( p->in.left, FORCC );
				cbgen( o, true, 'I' );
				break;

				/* UGE and ULT: Don't set the condition codes */
				/* do side effects and branch or fall through */
			case UGE:
				codgen( tcopy(p->in.left), FOREFF);
				cbgen( 0, true, 'I' );  /* unconditional branch */
				break;
			case ULT:
				codgen( tcopy(p->in.left), FOREFF);
				}
			}
		else
			{
			p->bn.label = true;
			codgen( p, FORCC );	/* Process for condition codes*/
			}
		if( false>=0 ) cbgen( 0, false, 'I' );
		reclaim( p, RNULL, 0 );
		return;

	case ANDAND:	/* && Conditional branch logic	*/
		lab = false<0 ? getlab() : false ;
		cbranch( p->in.left, -1, lab );
		cbranch( p->in.right, true, false );
		if( false < 0 ) deflab( lab );
		free_node( p );
		return;

	case OROR:	/* || Conditional branch logic	*/
		lab = true<0 ? getlab() : true;
		cbranch( p->in.left, lab, -1 );
		cbranch( p->in.right, true, false );
		if( true < 0 ) deflab( lab );
		free_node( p );
		return;

	case NOT:	/* NOT Conditional branch logic	*/
		cbranch( p->in.left, false, true );
		free_node( p );
		break;

	case COMOP:	/* COMMA Conditional branch logic	*/
		codgen( p->in.left, FOREFF );
		free_node( p );
		cbranch( p->in.right, true, false );
		return;

	case QUEST:	/* ? Conditional branch logic	*/
		flab = false<0 ? getlab() : false;
		tlab = true<0 ? getlab() : true;
		cbranch( p->in.left, -1, lab = getlab() );
		cbranch( p->in.right->in.left, tlab, flab );
		deflab( lab );
		cbranch( p->in.right->in.right, true, false );
		if( true < 0 ) deflab( tlab);
		if( false < 0 ) deflab( flab );
		free_node( p->in.right );
		free_node( p );
		return;

	case ICON:	/* Constant Conditional branch logic	*/
		if( p->in.type != FLOAT && p->in.type != DOUBLE ){

			if( p->tn.lval || p->in.name!=NULL ){
				/* addresses of C objects are never 0 */
				if( true>=0 ) cbgen( 0, true, 'I' );
				}
			else if( false>=0 ) cbgen( 0, false, 'I' );
			free_node( p );
			return;
			}
		/* fall through to default with other strange constants */

	default:
		/* get condition codes for tree p */
		codgen( p, FORCC );
		if( true >= 0 ) cbgen( NE, true, 'I' );
		if( false >= 0 ) cbgen( true >= 0 ? 0 : EQ, false, 'I' );
		reclaim( p, RNULL, 0 );
		return;

		}

	}

/*============================== DESCRIPTION =================================
| Name		: rcount
| Function	: Check that the max no. of recursions is not exceeded.
| Method	: Check no. recursions against max no. recursions,
|		  Output error if max no. of recursions is exceeded,
|		  and terminate.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   max_recur	: Maximum no. of recursions allowable.
| Modified:
|   nrecur	: Number of current recursions, incremented .
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
rcount(){
	extern int max_recur;
	if( ++nrecur > max_recur ){
		cerror( "expression causes compiler loop: try simplifying" );
		}

	}

/*============================== DESCRIPTION =================================
| Name		: eprint
| Function	: Print out an expression for node p, properly indented
|		  to represent tree structure.
| Method	: Self evident.
| Notes		: Only prints the expression for 1 node p.
|		  Usually called by walkf() or fwalk() to print whole
|		  tree structure.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
|   down	: Indicates what level down tree p you are. 
| Output:
|   a		: Pointer keeping track of the next level down.
|   b		: Pointer keeping track of the next level down.
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   rnames[]	: Array of pointers to register names.>
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
eprint( p, down, a, b ) NODE *p; int *a, *b; {

	*a = *b = down+1;
	while( down >= 2 ){
		printf( "\t" );
		down -= 2;
		}
	if( down-- ) printf( "    " );

	if( p == NIL ) {
		printf("NIL node\n");
		return;
	}

	printf( "%p) %s", p, opst[p->in.op] );
	switch( p->in.op ) { /* special cases */

	case REG:
		printf( " %s", rnames[p->tn.rval] );
		break;

	case ICON:
	case NAME:
	case OREG:
	case FCON:
		printf( " " );
		adrput( p );
		break;

	case STCALL:
	case UNARY STCALL:
	case STARG:
	case STASG:
		printf( " size=%d", p->stn.stsize );
		printf( " align=%d", p->stn.stalign );
		break;
		}

	printf( ", " );
	tprint( stdout, p->in.type );
	printf( ", " );
	if( p->in.rall == NOPREF ) printf( "NOPREF" );
	else {
		if( p->in.rall & MUSTDO ) printf( "MUSTDO " );
		else printf( "PREF " );
		printf( "%s", rnames[p->in.rall&~MUSTDO]);
		}
	printf( ", SU= %d\n", p->in.su );

	}

/*============================== DESCRIPTION =================================
| Name		: eread
| Function	: Set up tree structure from intermediate code.
| Method	: Read in the operator no.
|		  Allocate space for new node p.
|		  Setup operator of p, and get operator type of p.
|		  If node is leaf type (LTYPE) read in left and right sons.
|		  If node is unary type read in value of right son.
|		  Read in type of node p.
|		  If node is a structure type set up structure size and 
|		  alignment info.
|		  Else if it is a reg, set reg to busy.
|		  If node has a name connected to it , read in the name from
|		  buffer.Set up NAME, increment name counter.
|		  Recursively call eread to set up descendents of p.
|------------------------------- PARAMETERS ----------------------------------
| Input:
| Output:
| Return:
|   p		: Pointer to the top of the tree just setup.
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|   nbufptr	: Pointer to name of node.
|   nbufctr	: Counter of the number of names (incremented).
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
# ifndef ONEPASS

NODE *
eread(){

	register NODE *p;
	register i, c;
	register char *pc;
	register FILE *fp = finp;

	i = rdin( 10 );	/* Read in operator no. from ic code	*/

	p = talloc();	/* Allocate space for new node p	*/

	p->in.op = i;	/* Setup operator of p	*/

	i = optype(i);

	/* If operator type is leaf read in right & left values from ic 
	 * If Unary type read in right value from ic
	 */
	if( i == LTYPE ) p->tn.lval = rdin( 10 );
	if( i != BITYPE ) p->tn.rval = rdin( 10 );

	/* Read in type of node from ic	*/
	p->in.type = (TWORD)rdin( 8 );
	p->in.rall = NOPREF;  /* register allocation information */

	/* If structure type setup structure info	*/
	if( p->in.op == STASG || p->in.op == STARG || p->in.op == STCALL || p->in.op == UNARY STCALL ){
		p->stn.stsize = (rdin( 10 ) + (SZCHAR-1) )/SZCHAR;
		p->stn.stalign = rdin(10) / SZCHAR;
		if( getc( fp ) != '\n' ) cerror( "illegal \n" );
		}
	else {   /* usual case */
		if( p->in.op == REG ) rbusy( p->tn.rval, p->in.type );  /* non usually, but sometimes justified */
		pc = nbufptr;
		while( (c = getc( fp ) ) != '\n' ) {
			if( nbufctr++ > NAMBUFL-2 )
				cerror( "namebuffer overflow" );
			*pc++ = c;
		}
		if( nbufptr != pc ) {
			/* a name read in */
			*pc++ = '\0';
			p->in.name = nbufptr;
			nbufptr = pc;
			nbufctr++;
		}
		}

	/* now, recursively read descendents, if any */
	/* If Binary type call recursively on left and right subtrees
	 * If Unary, call recursively on left subtree	
	 */
	if( i != LTYPE ) p->in.left = eread();
	if( i == BITYPE ) p->in.right = eread();

	return( p );

	}

/*============================== DESCRIPTION =================================
| Name		: rdin
| Function	: Read a number as a string of characters ,
|		  from standard input, and returns the numeric value 
|		  of the characters , given the base they are represented in.
| Method	: Check if the characters are legal to represent no.
|		  Convert the chars into numbers in the required base.
| Notes		: The number to be converted is read in through stdin.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   base	: Base that number is being represented in.
| Output:
| Return:
|   val		: The numeric value of the number(read in as chars).
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
CONSZ
rdin( base ) register base;{
	register sign, c;
	register CONSZ val;
	register FILE *fp = finp;

	sign = 1;
	val = 0;

	while( (c=getc( fp )) > 0 ) {
		/* Check for negative no. */
		if( c == '-' ){
			if( val != 0 ) cerror( "illegal -");
			sign = -sign;
			continue;
			}
		if( c == '\t' ) break;	/* End of number	*/
		if( c>='0' && c<='9' ) {
			val *= base;
			if( sign > 0 )
				val += c-'0';
			else
				val -= c-'0';
			continue;
		}
		else if( base==16 && c>='a' && c<='f' ) {	/* Hex */
			val *= 16; val += c - 'a' + 10; continue;
		} else if( base==16 && c>='A' && c<='F' ) {
			val *= 16; val += c - 'A' + 10; continue;
		}
		cerror( "illegal character `%c' on intermediate file", c );
		break;
		}

	if( c <= 0 ) {
		cerror( "unexpected EOF");
		}
	return( val );
	}
# endif ONEPASS

/*============================== DESCRIPTION =================================
| Name		: oreg2
| Function	: Look for nodes that should be converted to OREG nodes,
|		  and convert them.
| Method	: Look for UNARY MUL node at p (Only want to create an 
|		  OREG from a UNARY MUL).
|		  If left son is a REG node , save info connected to REG node,
|		  create an OREG node at p and reset the node info at p to 
|		  that of REG node.
|		  Free saved node.
|		  If left son of p is not MINUS or PLUS exit.
|		  If left son of p is PLUS or MINUS, and the left and right
|		  sons of the PLUS/MINUS nodes are REG and ICON respectively,
|		  Then Save the node info for PLUS/MINUS and REG and ICON.
|		  Check for legal names & ops.
|		  create an OREG node at p and reset the node info at p to 
|		  that saved.
|		  Free saved node.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.age>
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
oreg2( p ) register NODE *p; {

	NODE *q;
	register i;
	register r;
	register char *cp;
	register NODE *ql, *qr;
	CONSZ temp;

	/* Only want to create OREG for UNARY MUL nodes	*/
	if( p->in.op == UNARY MUL ){
		q = p->in.left;
		if( q->in.op == REG ){	/* If left son is a REG node	*/
			temp = q->tn.lval;
			r = q->tn.rval;
			cp = q->in.name;
			goto ormake;
			}

		if( q->in.op != PLUS && q->in.op != MINUS ) return;
		ql = q->in.left;
		qr = q->in.right;

		if( (q->in.op==PLUS || q->in.op==MINUS) && qr->in.op == ICON &&
				ql->in.op==REG ) {
			temp = qr->tn.lval;
			if( q->in.op == MINUS ) temp = -temp;
			r = ql->tn.rval;
			temp += ql->tn.lval;
			cp = qr->in.name;
			if( cp && ( q->in.op == MINUS || ql->in.name ) ) return;
			if( !cp ) cp = ql->in.name;

			ormake:
			if( notoff( p->in.type, r, temp, cp ) ) return;
			p->in.op = OREG;
			p->tn.rval = r;
			p->tn.lval = temp;
			p->in.name = cp;
			tfree(q);
			return;
			}
		}

	}

/*============================== DESCRIPTION =================================
| Name		: canon
| Function	: Look for and create oreg nodes, and do Sethi-Ullman
|		  computation.
| Method	: Call walkf(), and call oreg2() on each node encountered.
|		  Call walkf(), and call sucomp() on each node encountered.
| Notes		: FIELDOPS is defined. Special hardware supports fields on
|		  the nd 500.
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   p		: Pointer to top of tree being processed.
| Output:
| Return:
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
| Modified:
|--------------------------------- HISTORY -----------------------------------
|Version:    Date	:    Author	:             Notes
|  1.1	| 02-JAN-85	|		|
`---------------------------------------------------------------------------*/
void
canon(p) NODE *p; {
	int oreg2(), sucomp(), swptree();

	walkf( p, oreg2 );  /* look for and create OREG nodes */
	MYCANON(p);  /* your own canonicalization routine(s) */
	walkf( p, sucomp );  /* do the Sethi-Ullman computation */

	}

/*----------------------------- END ----------------------------------------*/
