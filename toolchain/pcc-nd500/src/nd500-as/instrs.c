
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) instrs.c 3.1 87/12/15\n";
#endif	/* lint */

/* routines to process the Instruction picked up by the parser
 * and routines that handle the instruction hash table
 */

#include "literals.h"
#include "structs.h"
#include "externals.h"
#include "ninstr.h"	/* defines NINSTR, from tables.ai & tables.awk */

#define NIHASH 717	/* carefully chosen to be optimal */

static struct instr *ihtab[NIHASH];	/* instruction hash table */

check_instr()
{
#ifdef DEBUG
	if (instr.instr != NULL) {
		TRACE("check_instr",1,
			"INSTR: pre%4xH, var%4xH, cod%4xH, nr_%d, %s",
			instr.instr->prefixes,
			instr.instr->variants,
			instr.instr->codes[0] & 0xFFFF,
			instr.instr->nr_oprnd,
			instr.instr -> name);
	} else {
		TRACE("check_instr",2, "Cant find instr");
	}
#endif
	if (instr.instr == NULL) {
		yyerror("unknown instruction");
	} else if ((instr.instr->prefixes & D_MASK) && !(instr.dts)) {
		yyerror("missing data type specifier prefix");
	} else if (!(instr.instr->prefixes & D_MASK) && (instr.dts)) {
		yyerror("unwanted data type specifier prefix");
	} else if ((instr.instr->prefixes & instr.dts) != instr.dts) {
		yyerror("wrong data type specifier prefix");
	} else if ((instr.rn < 0) || (instr.rn > 4)) {
		yyerror("register number range is 1-4");
	} else if ((instr.instr->prefixes & (R_N | R_1)) && !(instr.rn)) {
		yyerror("missing register number");
	} else if ((instr.instr->prefixes & R_1) && (instr.rn != 1)) {
		yyerror("register number must be 1");
	} else if (!(instr.instr->prefixes & (R_N | R_1)) && (instr.rn)) {
		yyerror("unwanted register number");
	} else {
		/* instruction (not operands) is perfectly okay */
#		ifdef DEBUG
		TRACE("check_instr",3, "INSTR: %4xH, %4xH, %4xH, %d, %s",
			instr.instr->prefixes,
			instr.instr->variants,
			instr.instr->codes[0] & 0xFFFF,
			instr.instr->nr_oprnd,
			instr.instr -> name);
#		endif
	}
}

p_instr() {
#	ifdef DEBUG
	TRACE("p_instr",1,"process the instruction");
#	endif
	if (!s_errs) {
		instr_out();
		ops_out();
	}

	/*
	 * Finish with current parsed instruction
	 */
	instr.d_o_var_nr = 0;
	instr.instr = NULL;
	retire_ops();	/* Finish with all current operands */
	clear_xnodes();	/* Finish with all current expressions */
}

instr_out() {
	/* Output the code for the instruction */
	int codevarnr;
	unsigned int opcode;      /* Use unsigned int (at least 16 bits) */
	unsigned char outbuf[2];  /* Output buffer for big-endian bytes */
	int major_variants;
	int minor_variants;

#	ifdef DEBUG
	TRACE("instr_out",1,"Output the instruction code");
#	endif

	/* Find the correct code */
	major_variants = instr.instr->variants & 7;
	minor_variants = instr.instr->variants >> 3;
#	ifdef DEBUG
	TRACE("instr_out",2,"Variants: major = %1d, minor = %1d",
	       major_variants, minor_variants);
#	endif

	/* Find out which major variant (determined by dts prefix) is required,
	 * by working out how many bits in the mask of permitted dts prefixes
	 * are set to the right of the bit that is set for the requested dts
	 */
	if (!instr.dts) {
		/* No major variants of this instruction */
		codevarnr = 0;
	} else {
		/* select the appropriate bits of the permitted dts prefixes
		 * by masking, and count them.
		 */
		codevarnr = nr_bits_set(instr.instr->prefixes & (instr.dts-1));
	}
#	ifdef DEBUG
	TRACE("instr_out",3,"codevarnr=%1d, instr.d_o_var=%1d",
	       codevarnr, instr.d_o_var_nr);
#	endif
	codevarnr *= minor_variants;
	codevarnr += instr.d_o_var_nr;
#	ifdef DEBUG
	TRACE("instr_out",4,"Code variant number %1d is needed",codevarnr);
#	endif
	if (codevarnr > (minor_variants * major_variants)) {
		crash_error("Not enough code variants to satisfy demand");
	}
	opcode = *(instr.instr->codes + codevarnr) & 0xFFFF;
	if (instr.instr->prefixes & R_N) opcode += instr.rn - 1;
#	ifdef DEBUG
	TRACE("instr_out",5,"Opcode=0x%04x", opcode);
#	endif

	/* ===================================================================
	 * PORTABLE ENDIANNESS HANDLING
	 * ===================================================================
	 * TARGET: ND-500 is BIG-ENDIAN
	 *   - 2-byte opcodes (0xFC00-0xFFFF) output as [high][low]
	 *   - Example: 0xFD20 (bmove) outputs as [FD][20]
	 *
	 * OPCODE FORMAT IN INSTRUCTION TABLE:
	 *   - 1-byte opcodes: 0x00XX (high byte is 0x00)
	 *   - 2-byte opcodes: 0xXXYY where XX >= 0xFC (prefix byte)
	 *
	 * This code uses bit shifting which is ENDIAN-INDEPENDENT:
	 *   - (opcode >> 8) always gives the high byte
	 *   - (opcode & 0xFF) always gives the low byte
	 *   - Works correctly on ANY host architecture
	 * ===================================================================
	 */
	if (opcode > 0xFF) {
		/* 2-byte opcode: output in BIG-ENDIAN order */
		outbuf[0] = (unsigned char)((opcode >> 8) & 0xFF);  /* High byte first */
		outbuf[1] = (unsigned char)(opcode & 0xFF);         /* Low byte second */
		lit_add(if_nr, 2, outbuf);
		INC_SEG(C_SEG,2);
	} else {
		/* 1-byte opcode */
		outbuf[0] = (unsigned char)(opcode & 0xFF);
		lit_add(if_nr, 1, outbuf);
		INC_SEG(C_SEG,1);
	}
}

ihash(str)
char *str;
{
	register unsigned hash;	/* index into shtab[] (0 - NIHASH-1) */
	register char *ch_p;	/* index into string to be hashed */

	/* This algorithm & the value of NIHASH have been chosen to optimize
	 * the hashing of the instructions - reducing the number of
	 * duplicated hash numbers, whilst not making the hash table or
	 * the hashing algorith too large.
	 */
	for (hash = 0, ch_p = str; *ch_p; hash <<= 5, hash += *ch_p++) ;

	hash %= NIHASH;
	return (hash);
}

struct instr *ilookup(str)
char *str;
{
	/* Look for the instruction template with name == str,
	 * if found: return pointer to it
	 * else:     return NULL
	 */

	register struct instr *i_p;	/* chain down instr list */

	i_p = ihtab[ihash(str)];

	while (i_p != NULL) {
		if (strcmp(i_p->name, str) == 0) {
			/* Found it! (the strings matched) */
			return(i_p);
		} else {
			/* try next one down list */
			i_p = i_p->next;
		}
	}
	/* return NULL to indicate not found */
	return (i_p);
}

instrtab_init() {
	/* This builds the instruction hash table using instr_tab[] */

	register int i;		/* index through instr_tab[] */
	register int index;	/* index into ihtab[] */
#ifdef DEBUG
	static int same_hash_count = 0;
#endif

	for (i = 0; i < NINSTR; i++) {
		index = ihash(instr_tab[i].name);	/* hash instr name */
#ifdef DEBUG
		if (ihtab[index] != NULL) {
			same_hash_count += 1;
			TRACE("instrtab_init",1, "%s and %s both at %d",
				instr_tab[i].name,
				ihtab[index]->name,
				index);
		}
#endif
		instr_tab[i].next = ihtab[index];	/* link instr into.. */
		ihtab[index] = &instr_tab[i];		/* ..head of list.  */
	}
#ifdef DEBUG
	TRACE("instrtab_init",2, "%d identical instr-name hashes",
		same_hash_count);
	same_hash_count = 0;
#endif
}
