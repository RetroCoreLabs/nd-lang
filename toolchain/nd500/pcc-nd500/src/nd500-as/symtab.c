
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) symtab.c 3.1 87/12/15\n";
#endif	/* lint */

/* Routines that handle the symbol table */

#include "literals.h"
#include "structs.h"
#include "externals.h"

static struct symtab *shtab[NHASH];	/* symbol hash table */

unsigned shash(str)
char *str;
{
	register unsigned hash;	/* index into shtab[] (0 - NHASH-1) */
	register char *ch_p;	/* index into string to be hashed */

	for (hash = 0, ch_p = str; *ch_p; hash <<= 2, hash += *ch_p++) ;

	hash += ch_p[-1] << 5;	/* increase divergence of short names */
	hash %= NHASH;
	return (hash);
}

struct symtab *lookup(sym_name)
char *sym_name;
{
	/* Look for the symbol table entry with name == sym_name,
	 * if found: return pointer to it.
	 * else:     create the entry, and then return pointer to it.
	 */

	register struct symtab *p;	/* used to chain down list */
	register unsigned index;	/* index into shtab[] for sym_name */

#ifndef DEBUG
	char *strdup();
#endif

	p = shtab[index = shash(sym_name)];

	/* while it is possible that sym_name is in the list */
	while (p) {
		if (strcmp(sym_name, p->name) == 0) {
			/* found it! now return */
			return (p);
		} else {
			/* didn't match, so carry on looking */
			p = p->next;
		}
	} /* end while - didn't find the symbol */

	/* install symbol at HEAD of list at shtab[index], on
	 * the grounds that name occurences tend to group near the
	 * first occurence of the name (especially in big progs)
	 */

	/* allocate space for symbol */
	p = (struct symtab *)calloc(1, sizeof(struct symtab));

	/* save the name of the symbol */
	p->name = strdup(sym_name);
	/* Only reserve space that is necessary; has side-effect that
	 * names now have no maximum length. Line above replaces line below.
	strncpy (p->name, sym_name, NAMESIZE); p->name[NAMESIZE-1] = '\0';
	*/

#	ifdef DEBUG
	TRACE("lookup",1,"installed %s as N_UNDF, type %d, val %d",
		 p->name, p->data.type, p->data.value.i);
#	endif

	p->next = shtab[index];	/* new symbol points to old head of list */
	shtab[index] = p;	/* new symbol becomes head of list */
	return (p);
}

struct symtab *next_sym() {
	static struct symtab **pp = shtab;	/* for chaining */
	static struct symtab *next_p;		/* save for next call */
	static int shtab_index = 0;		/* shtab place holder */
	register struct symtab *sym_p;		/* the next symbol */

#	ifdef DEBUG
	TRACE("next_sym",1,"get next Symbol");
#	endif
	/* while empty list, or at end of list... */
	while (*pp == NULL) {

		/* if not at the last list in the symbol table... */
		if (shtab_index < NHASH - 1) {
			/* ...move on to next list. */
			pp = &shtab[ ++shtab_index ];
		} else {
			/* reset to start and indicate ended */
			shtab_index = 0; pp = shtab;
#			ifdef DEBUG
			TRACE("next_sym",2,"No more symbols");
#			endif
			return (NULL);
		}
	}
	sym_p = *pp;		/* save for return value */
	next_p = sym_p -> next;	/* save in case symbol at sym_p is removed
				 * elsewhere before this routine is called
				 * again. sym_p->next would then be undefined.
				 */
	pp = &next_p;		/* for next time this routine is called. */
#	ifdef DEBUG
	TRACE("next_sym",3,"found symbol %s", sym_p->name);
#	endif
	return (sym_p);
}

/*
 * Get symbols that should be in the symbol table of the output object file.
 * If -L option has been chosen, include symbols beginning with "L".
 */
struct symtab *next_nlist_sym()
{
	register struct symtab *p;

#	ifdef DEBUG
	TRACE("next_nlist_sym",1,"get next namelist symbol from symbol table");
#	endif
	for (	p=next_sym();
		p && (p->name[0] == 'L' && !savelabels);
		p=next_sym()
	);
#	ifdef DEBUG
	TRACE("next_nlist_sym",2,
	       p ? "found symbol %s for namelist" : "no more namelist symbols",
	       p->name);
#	endif
	return (p);
}

/*
 * Set the n_type (not affecting the N_EXT bit) of a symbol
 * and give it a typed value.
 */
set_symbol(sym, n_type, a_type, val)
struct symtab *sym;	/* the symbol to be set */
int n_type;		/* N_TEXT, N_DATA, N_BSS or N_ABS [ + N_EXT] */
unsigned char a_type;	/* arithmetic type of value */
union uval val;		/* The value itself */
{
#	ifdef DEBUG
	TRACE (	"set_symbol",1,
		"set symbol %s to n_type=%d, a_type=0x%x, val.i=%d",
		sym->name, n_type, a_type, val.i );
#	endif
	if (!sym) {
#       	ifdef DEBUG
		TRACE("set_symbol",2,"no symbol");
#		endif
		return;
	} else if (sym->n_type > N_EXT) {
		yyerror("%s redefined", sym->name);
		return;
	}

	sym->n_type |= n_type;
	sym->data.type = a_type;
	sym->data.value = val;
#	ifdef DEBUG
	TRACE("set_symbol",3,"symbol %s is n_type=0x%x, val=%d",
               sym->name, sym->n_type, val.i);
#	endif
}
