
/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 *
 * static char *sccsid = "@(#) Release 3 NDIX    @(#) structs.h 3.1 87/12/15"
 */


#ifndef STRUCTS_H
#define STRUCTS_H
/* ------------- STRUCTURE DEFINITIONS FOR ENTIRE ASSEMBLER ---------------- */

/* ----------------- uval (union of Absolute Sub-Types) -------------------- */

union uval {
	int i;
	float f;
	double d;
};

/* ------------------ typval (struct for Typed Value) ---------------------- */

struct typval {
	union uval value;
	/*
	 * Sub-Type of Absolute value: Can be int, float or double.
	 * (T_S_INT, T_FLOAT or T_REAL)
	 */
	unsigned char type;
};

/* ------------------- xresult (result of expression) ----------------------- */

struct xresult {
	unsigned char type;	/* T_S_INT, T_FLOAT or T_REAL */
	unsigned char size;	/* number of bytes: 1 - 8 */
	char pcrel;		/* If result is relocatable, then it must be
				 * pcrel-relocated if TRUE, else normally.
				 */
};

/*
 * Intermediate file format rule (struct xnode_disk and struct rldt_disk below):
 * pass 1 (intfiles.c: xpr_add, xpr_end, rel_add) must write symbol NAMES into
 * the intermediate files, never host pointers such as struct symtab *.
 * pass 2 (pass2.c) reads the records back and turns each name into a symbol
 * table entry again with lookup(). Until commit b31dc69 the 1988 code wrote
 * struct xnode and struct rldt__relocation_datum, host pointers included,
 * straight to the files with fwrite(); the b31dc69 commit message reports
 * that this failed on 64-bit hosts. Pass 2 runs in the same process as
 * pass 1 (as.c main), so the exact failure mechanism of the old raw-pointer
 * records is not established.
 */

/* Maximum symbol name length for on-disk storage */
#define MAXSYMLEN 256

/* ------------------ xnode (node in an RPN expression) -------------------- */

/*
 * An Expression Node can be Symbolic, Numeric, an Operator or a Terminator:
 *  Symbolic:	n_type = N_UNDF or N_EXT
 *		specifies symbol with unknown value.
 *  Numeric:	n_type = N_ABS, N_TEXT, N_DATA, N_BSS [+ N_EXT]
 *		specifies type and value.
 *  Operator:	n_type = (N_STAB + OP_ADD) to (N_STAB + OP_NOT).
 *		specifies nothing more.
 *  Terminator:	n_type = N_STAB + OP_EQ
 *		specifies end result type and end result size (in bytes).
 */
struct xnode {
	union {
		struct symtab *sym;	/* Symbolic node */
		struct typval num;	/* Numeric node */
		struct xresult res;	/* Terminator */
	} x;
	struct symtab *rel_p;		/* Symbol that relocates this node */
	unsigned char n_type;
};

/* --------- xnode_disk (on-disk format with symbol names) ---------------- */
/*
 * On-disk version of xnode that stores symbol names as strings instead of
 * pointers. This avoids 32-bit vs 64-bit pointer corruption when writing
 * intermediate files in Pass 1 and reading them in Pass 2.
 */
struct xnode_disk {
	union {
		char sym_name[MAXSYMLEN];	/* Symbolic node - name as string */
		struct typval num;		/* Numeric node */
		struct xresult res;		/* Terminator */
	} x;
	char rel_sym_name[MAXSYMLEN];		/* Relocation symbol name */
	unsigned char n_type;
	unsigned char has_sym;			/* 1 if x.sym_name is valid */
	unsigned char has_rel;			/* 1 if rel_sym_name is valid */
};

/* ----------------- instr (struct of Instruction Table) ------------------- */

struct instr {
	char *name;		/* null terminated string */
	char prefixes;
		/* Defines Prefix required.
		 *
		 * Bit 7:    Register Number 1 needed, no other. (R_1)
		 * Bit 6:    Register Number needed. (R_N)
		 * Bits 5-0: Mask of valid DTS prefixes -
		 *   bit 5: d (D_D)   bit 3: w  (D_W)  bit 1: by (D_BY)
		 *   bit 4: f (D_F)   bit 2: h  (D_H)  bit 0: bi (D_BI)
		 */
	char variants;
		/* Number of Instruction Code variants:
		 *
		 * BITS 7-3: Number of variants due to Direct Operand sizes.
		 * BITS 2-0: Variants due to DTS Prefixes.
		 *
		 * Total number of Code Variants is
		 * obtained by multiplying the two fields.
		 */
	unsigned short *codes;
		/* First Code Variant for this instruction (in code_tab[])
		 */
	char nr_oprnd;
	  	/* Number of Operand Templates */
	unsigned int *operands;
		/* First Operand Template for this instruction (in oprnd_tab[])
		 */
	struct instr *next;
		/* for next instr in instr hash table */
	char ext;
		/* 1 if the instruction is an ND-5000 '87 extension
		 * instruction (ND-500 Reference Manual ND-05.009.4,
		 * June 1987), 0 otherwise.
		 */
};

/* ----------------------------- Symbol Table ------------------------------ */

struct symtab {
	char *name;
	struct typval data;	/* value or offset in segment */
	int r_symbolnum;
		/* local symbol "ordinal", assigned at end of Pass 1.
		 *  This will be used for r_symbolnum in relocation
		 *  information. (defined in "/usr/include/a.out.h")
		 *  It is not actually an ordinal number as claimed,
		 *  since these values start at 0.
		 */
	struct symtab *next;	/* next entry in list */
	unsigned char n_type;
		/* As in n_type of struct nlist in a.out format.
		 * bits 7-5 : Reserved for stabs. (not used in this version)
		 *             (defined in "/usr/include/stab.h")
		 * bits 4-0 : Simple values for n_types.
		 *             (defined in "/usr/include/a.out.h")
		 */
};

/* --------------------- Intermediate File Relocation ---------------------- */

struct rldt__relocation_datum {
	int r_address;			/* Offset of item within its segment */
	struct symtab *symtab_ptr;	/* Pointer into symbol table */
	char r_length;			/* size of relocatable item in bytes */
	char pcrel_poss;		/* If PCREL may be necessary */
};

/* --- rldt_disk (on-disk relocation format with symbol name) ------------- */
/*
 * On-disk version of rldt__relocation_datum that stores symbol name as
 * string instead of pointer.
 */
struct rldt_disk {
	int r_address;			/* Offset of item within its segment */
	char sym_name[MAXSYMLEN];	/* Symbol name as string */
	char r_length;			/* size of relocatable item in bytes */
	char pcrel_poss;		/* If PCREL may be necessary */
};

/* ------------------------------ Instructions ----------------------------- */

struct pdin__parsed_instr {
	char dts;		/* DTS prefix indicated by which bit is set */
	char rn;		/* Register number 1-4, 0 if none */
	char d_o_var_nr;	/* Direct-Op sub-variation nr (0-3) */
	struct instr *instr;	/* NULL if instr not identified */
};

/* -------------------------------- Operands -------------------------------- */

struct pdop__parsed_operand {
	unsigned int mask;	/* Operand type (bit mask) 		*/
	unsigned int prefix;	/* [O_ALT] + [O_DES + rn]		*/
	struct xnode *expr;	/* RPN expr, if not evaluated.   	*/
	unsigned char sz;	/* Size of data (O_SS - O_DS)		*/
	unsigned char rn;	/* Register number 1-4, 0 if none.	*/
	char dptype;		/* Data Part type T_S_INT to T_DOUBLE	*/
	char eval;		/* TRUE if expression evaluated.	*/
	char maybe_pcrel;	/* May have to relocate PC relative.	*/

	struct pdop__parsed_operand *next;	/* next operand in list */
};

/* 6.1 Segment Information */

struct segmentation_info {
	unsigned rel_items [2];		/* count of relocatable items for
					 * each segment .text .data
					 */
	unsigned sym_tab_entries;	/* number of external symbols */
};

#endif /* STRUCTS_H */
