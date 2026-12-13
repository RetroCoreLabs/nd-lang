/*
 *	@(#) Release 3 NDIX
 *
 *	Pre-Newbury versions:
 *
 *		UCB:	
 *		Logica:	
 */

#ifndef	lint
static char *sccsid = "@(#) arithmetic.c 3.1 87/12/15\n";
#endif	/* lint */

#include "structs.h"
#include "literals.h"

/*============================== DESCRIPTION =================================
| Function:
|  no_cvt (val_p)	- dummy, does no conversion.
|  si_f_cvt (val_p)	- convert int to float.
|  si_d_cvt (val_p)	- convert int to double.
|  f_si_cvt (val_p)	- convert float to int.
|  f_d_cvt (val_p)	- convert float to double.
|  d_si_cvt (val_p)	- convert double to int.
|  d_f_cvt (val_p)	- convert double to float.
| Notes:
|     none.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   struct typval *val_p : points to value to be converted.
| Output:
|   struct typval        : the converted value (at val_p).
| Return:
|     none.
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|     none.
| Modified:
|     none.
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-10-17  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/

/* ARGSUSED */
no_cvt(val_p)
struct typval *val_p;
{
	/* no conversion */
	;
}

si_f_cvt(val_p)
struct typval *val_p;
{
#	ifdef DEBUG
	TRACE("si_f_cvt",1,"convert int %d to float %e\n",
		val_p->value.i, (double)val_p->value.i);
#	endif DEBUG
	val_p->value.f = val_p->value.i;
	val_p->type = T_FLOAT;
}

si_d_cvt(val_p)
struct typval *val_p;
{
#	ifdef DEBUG
	TRACE("si_d_cvt",1,"convert int %d to double %e\n",
		val_p->value.i, (double)val_p->value.i);
#	endif DEBUG
	val_p->value.d = val_p->value.i;
	val_p->type = T_DOUBLE;
}

f_si_cvt(val_p)
struct typval *val_p;
{
#	ifdef DEBUG
	fprintf(stderr,"convert float %e to int %d\n",
		val_p->value.f, (int)val_p->value.f);
#	endif DEBUG
	val_p->value.i = val_p->value.f;
	val_p->type = T_S_INT;
}

f_d_cvt(val_p)
struct typval *val_p;
{
#	ifdef DEBUG
	fprintf(stderr,"convert float %e to double %e\n",
		val_p->value.f, (double)val_p->value.f);
#	endif DEBUG
	val_p->value.d = val_p->value.f;
	val_p->type = T_DOUBLE;
}

d_si_cvt(val_p)
struct typval *val_p;
{
#	ifdef DEBUG
	fprintf(stderr,"convert double %e to int %d\n",
		val_p->value.d, (int)val_p->value.d);
#	endif DEBUG
	val_p->value.i = val_p->value.d;
	val_p->type = T_S_INT;
}

d_f_cvt(val_p)
struct typval *val_p;
{
#	ifdef DEBUG
	fprintf(stderr,"convert double %e to float %e\n",
		val_p->value.d, (double)val_p->value.d);
#	endif DEBUG
	val_p->value.f = val_p->value.d;
	val_p->type = T_FLOAT;
}

(*typ_conv [N_TYPS] [N_TYPS]) () =
   {
   /*         |                   TO                     |
   |----------+------------------------------------------|
   |   FROM   |   T_S_INT       T_FLOAT      T_DOUBLE    |
   |----------+------------------------------------------|
   | T_S_INT  */  no_cvt,       si_f_cvt,    si_d_cvt,  /*
   | T_FLOAT  */  f_si_cvt,     no_cvt,      f_d_cvt,   /*
   | T_DOUBLE */  d_si_cvt,     d_f_cvt,     no_cvt     /*
   `----------'-----------------------------------------*/
   };

/*============================== DESCRIPTION =================================
| Function: char match(a_p,b_p)
|   Determine arithmetic result type of the combination of the values pointed
|   to by a_p and b_p, convert them both to this type, and return the type.
| Notes:
|   none.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   struct typval *a_p  : points to the lhs value.
|   struct typval *b_p  : points to the rhs value.
| Output:
|   struct tvpval a     : value at a_p which may have been type-converted.
|   struct tvpval b     : value at b_p which may have been type-converted.
| Return:
|   char                : result type (both a and b will be of this type)
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   (*typ_conv [] []) ()  : 2-D array of pointers to type-conversion functions.
| Modified:
|   none.
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | 1984-10-17  | Ian H James      | Created.
`----------'-------------'------------------'-------------------------------*/
char			/* return Type of result		*/
match(a_p, b_p)
struct typval *a_p, *b_p;	/* pointers to left and right Values	*/
{
   static char result [N_TYPS] [N_TYPS] =
   {
   /*         |                  RIGHT                    |
   |----------+-------------------------------------------|
   |   LEFT   |   T_S_INT       T_FLOAT      T_DOUBLE     |
   |----------+-------------------------------------------|
   | T_S_INT  */  T_S_INT,      T_FLOAT,     T_DOUBLE,   /*
   | T_FLOAT  */  T_FLOAT,      T_FLOAT,     T_DOUBLE,   /*
   | T_DOUBLE */  T_DOUBLE,     T_DOUBLE,    T_DOUBLE    /*
   `----------'------------------------------------------*/
   };
   char end_type;

	end_type = result[a_p->type][b_p->type];
	typ_conv[a_p->type][end_type](a_p);
	typ_conv[b_p->type][end_type](b_p);
	return(end_type);
}

/*============================== DESCRIPTION =================================
| Function:
|   int add(l_p, r_p, res_p)	- add two values together.
|   int sub(l_p, r_p, res_p)	- subtract one value from another.
|   int mul(l_p, r_p, res_p)	- multiply two values.
|       etc.
|   int umin(l_p, r_p, res_p)	- negate a value.
|   int not(l_p, r_p, res_p)	- bitwise-not a value.
| Notes:
|   Unary Operations do not use r_p.
|   Some Operations require correct value types.
|   rsh() and lsh() have special result-type rules.
|   status returned indicates Success/Failure.
|
|------------------------------- PARAMETERS ----------------------------------
| Input:
|   <type name 1>   : <description, assumptions and usage>
|   <type name 2>   : <description, assumptions and usage>
| Output:
|   <type name 1>   : <description, assumptions and usage>
|   <type name 2>   : <description, assumptions and usage>
| Return:
|   <type>          : <description, assumptions and usage>
|
|--------------------------- GLOBAL DATA USAGE -------------------------------
| Accessed:
|   <type name 1>    : <description, assumptions and usage>
|   <type name 2>    : <description, assumptions and usage>
| Modified:
|   <type name 1>    : <description, assumptions and usage>
|   <type name 2>    : <description, assumptions and usage>
|
|--------------------------------- HISTORY -----------------------------------
| Version  :    Date     :      Author      :             Notes
|   1.0    | yyyy-mm-dd  | John J Smith     | Created.
|   1.1    |   <date>    | <name>           | <reason for modification>
`----------'-------------'------------------'-------------------------------*/
int				/* return status (OK or NOT_OK)	*/
add(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	switch (result_p->type = match(l_p, r_p)) {
	case T_S_INT:
		result_p->value.i = l_p->value.i + r_p->value.i;
		break;
	case T_FLOAT:
		result_p->value.f = l_p->value.f + r_p->value.f;
		break;
	case T_DOUBLE:
		result_p->value.d = l_p->value.d + r_p->value.d;
		break;
	default:
#		ifdef DEBUG
		fprintf(stderr,"Expression Node Value has bad type !!\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
sub(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	switch (result_p->type = match(l_p, r_p)) {
	case T_S_INT:
		result_p->value.i = l_p->value.i - r_p->value.i;
		break;
	case T_FLOAT:
		result_p->value.f = l_p->value.f - r_p->value.f;
		break;
	case T_DOUBLE:
		result_p->value.d = l_p->value.d - r_p->value.d;
		break;
	default:
#		ifdef DEBUG
		fprintf(stderr,"Expression Node Value has bad type !!\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
mul(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	switch (result_p->type = match(l_p, r_p)) {
	case T_S_INT:
		result_p->value.i = l_p->value.i * r_p->value.i;
		break;
	case T_FLOAT:
		result_p->value.f = l_p->value.f * r_p->value.f;
		break;
	case T_DOUBLE:
		result_p->value.d = l_p->value.d * r_p->value.d;
		break;
	default:
#		ifdef DEBUG
		fprintf(stderr,"Expression Node Value has bad type !!\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
div(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	switch (result_p->type = match(l_p, r_p)) {
	case T_S_INT:
		if (r_p->value.i == 0)
			return(NOT_OK);	/* cannot divide by Zero */
		result_p->value.i = l_p->value.i / r_p->value.i;
		break;
	case T_FLOAT:
		if (r_p->value.f == 0.0)
			return(NOT_OK);	/* cannot divide by Zero */
		result_p->value.f = l_p->value.f / r_p->value.f;
		break;
	case T_DOUBLE:
		if (r_p->value.d == 0.0)
			return(NOT_OK);	/* cannot divide by Zero */
		result_p->value.d = l_p->value.d / r_p->value.d;
		break;
	default:
#		ifdef DEBUG
		fprintf(stderr,"Expression Node Value has bad type !!\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
mod(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		result_p->value.i = l_p->value.i % r_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of % operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
and(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		result_p->value.i = l_p->value.i & r_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of & operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
or(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		result_p->value.i = l_p->value.i | r_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of | operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
xor(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		result_p->value.i = l_p->value.i ^ r_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of ^ operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
ornot(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		result_p->value.i = l_p->value.i | ~r_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of ! operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
rsh(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		/* Logical (unsigned) right shift. The `>>` of a negative signed int is
		 * implementation-defined in C; the original ND K&R compiler zero-filled
		 * (logical), modern gcc/clang sign-extend (arithmetic). Force logical so
		 * top-bit-set address constants fold as the kernel expects - e.g. the asm
		 * `(_u>>SGSHIFT)` in __resume must match the C `btos()` macro's
		 * `((unsigned)x)>>SGSHIFT` (both give segment 29, not -3). Without this the
		 * u-area capability write lands in pcb_pc[] instead of pcb_dc[]. */
		result_p->value.i = (int)((unsigned)l_p->value.i >> r_p->value.i);
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of >> operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

int				/* return status (OK or NOT_OK)	*/
lsh(l_p, r_p, result_p)
struct typval *l_p, *r_p;	/* input left and right values	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = match(l_p, r_p)) == T_S_INT) {
		result_p->value.i = l_p->value.i << r_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal types of << operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}

/* ARGSUSED */
int				/* return status (OK or NOT_OK)	*/
umin(l_p, null_p, result_p)
struct typval *l_p;		/* input left value		*/
struct typval *null_p;		/* null right value (not used)	*/
struct typval *result_p;	/* output result value		*/
{
	switch (result_p->type = l_p->type) {
	case T_S_INT:
#		ifdef DEBUG
		TRACE("umin",1,"lval = %d", l_p->value.i);
#		endif
		result_p->value.i = -(l_p->value.i);
		break;
	case T_FLOAT:
#		ifdef DEBUG
		TRACE("umin",3,"lval = %e", l_p->value.f);
#		endif
		result_p->value.f = -(l_p->value.f);
		break;
	case T_DOUBLE:
#		ifdef DEBUG
		TRACE("umin",4,"lval = %e", l_p->value.d);
#		endif
		result_p->value.d = -(l_p->value.d);
		break;
	default:
#		ifdef DEBUG
		TRACE("umin",5,"Expression Node Value has bad type !!\n");
#		endif
		return(NOT_OK);
	}
#	ifdef DEBUG
	TRACE("umin",6,"Calculated result OK\n");
#	endif
	return(OK);
}

/* ARGSUSED */
int				/* return status (OK or NOT_OK)	*/
not(l_p, null_p, result_p)
struct typval *l_p;		/* input left value		*/
struct typval *null_p;		/* null right value (not used)	*/
struct typval *result_p;	/* output result value		*/
{
	if ((result_p->type = l_p->type) == T_S_INT) {
		result_p->value.i = ~l_p->value.i;
	} else {
#		ifdef DEBUG
		fprintf(stderr,"Illegal type of ~ operator\n");
#		endif DEBUG
		return(NOT_OK);
	}
	return(OK);
}


/*
 * Convert an IEEE-754 host double to the ND-500 native double bit pattern.
 *
 *   ND-500 (Reference Manual 2.5.3.6):  (-1)^S * 2^(E-256) * 0.1F
 *      bit 63     sign
 *      bits 62-54 exponent, 9 bits, bias 256, 0 means EXACTLY zero
 *      bits 53-0  mantissa, 54 bits, value M = 0.5 + F/2^55
 *   IEEE-754 double:                   (-1)^S * 2^(E-1023) * 1.F
 *
 * The leading 1 of IEEE becomes ND's implicit "0.1", so the exponent gains
 * one: E_nd = E_ieee - 1023 + 256 + 1 = E_ieee - 766, and the 52-bit IEEE
 * mantissa widens to 54 bits by shifting left 2.  Same arithmetic as the
 * original dblconv() in xfloat.c, but written without assuming a big-endian
 * host.  Verified against the 1988 libc: genlib/atof.o holds 10.0 as
 * 0x4110000000000000 and 1.0 as 0x4040000000000000, which is what this
 * produces.
 *
 * Out-of-range exponents saturate rather than abort the assembly: too large
 * -> largest magnitude with the sign kept, too small -> zero.
 */
static unsigned long long
nd500_double_bits(v)
double v;
{
	union { double d; unsigned long long u; } cvt;
	unsigned long long ieee, sign, mant;
	int e;

	if (v == 0.0)
		return (0ULL);
	cvt.d = v;
	ieee = cvt.u;
	sign = ieee & 0x8000000000000000ULL;
	e = (int)((ieee >> 52) & 0x7FF) - 766;
	mant = (ieee & 0x000FFFFFFFFFFFFFULL) << 2;
	if (e > 511)
		return (sign | 0x7FC0000000000000ULL | 0x003FFFFFFFFFFFFFULL);
	if (e < 1)
		return (sign);
	return (sign | ((unsigned long long)e << 54) | mant);
}

unsigned char *			/* pointer to bytes of value, NULL if failed */
v_str_cvt (type, size, v_p)
int type;			/* Type required (T_S_INT,T_FLOAT,etc.)	*/
int size;			/* Size required (Number of bytes)	*/
struct typval *v_p;		/* Points to Value to be converted	*/
{
	/* Conversion structure	 */
	static struct {
		int pad;
		union uval val;
	} num;
	unsigned char *p = (unsigned char *)&num;
	unsigned char *val_p = (unsigned char *)&num.val;  /* Pointer to start of val */

	/* Convert Value to required type */
	if (type == T_YIELDED)
		type = v_p->type;
	typ_conv [v_p->type] [type] (v_p);

	num.pad = 0;
	num.val = v_p->value;

	/* ===================================================================
	 * CRITICAL: Endianness conversion for integer constants
	 * ===================================================================
	 * ORIGINAL DESIGN (1980s):
	 *   32-bit big-endian host → 32-bit big-endian ND-500 target
	 *   No byte-swapping needed: host and target have same byte order
	 *
	 * CURRENT ENVIRONMENT (2025):
	 *   64-bit little-endian host (x86/ARM) → 32-bit big-endian ND-500 target
	 *   Requires byte-swapping: reverse bytes for target
	 *
	 * STRUCTURE LAYOUT (64-bit little-endian):
	 *   struct { int pad; union uval val; } num;
	 *   - Compiler adds padding for alignment
	 *   - num.val.i stores int in little-endian byte order
	 *
	 * EXAMPLE: Value 20 (0x14) for CONSTANT_SHORT
	 *   On little-endian: int_p = [14][00][00][00]
	 *   Need big-endian:  result = [14] (for size=1)
	 *
	 *   Value 0x1234 for 2-byte constant:
	 *   On little-endian: int_p = [34][12][00][00]
	 *   Need big-endian:  result = [12][34] (for size=2)
	 *
	 * WARNING: If porting to big-endian host, this byte-swapping must be
	 *          disabled or reversed! Original code: return (p + 8 - size)
	 * ===================================================================
	 */
	switch (type) {
	case T_S_INT: {
	    /* Convert int value from little-endian host to big-endian target */
	    static unsigned char result[8];
	    unsigned char *int_p = (unsigned char *)&num.val.i;
	    int i;

	    /* Extract least significant size bytes and reverse for big-endian output
	     * This reads from LSB (int_p[0] on little-endian) and reverses byte order
	     */
	    for (i = 0; i < size; i++) {
	        result[size - 1 - i] = int_p[i];
	    }

	    return result;
	}
	case T_FLOAT: {
	    /*
	     * The 1988 assembler ran NATIVELY on an ND-500, where a host
	     * double already WAS an ND-500 double - hence the original
	     * "do not convert ... as not Cross-ass." note and the disabled
	     * dblconv() in xfloat.c.  Cross-assembling on an IEEE-754
	     * little-endian host, the conversion is mandatory: without it
	     * every .float/.double landed in the object as raw host bytes
	     * and printf("%f") in the guest printed garbage.
	     */
	    static unsigned char result[4];
	    unsigned long long nd = nd500_double_bits((double)v_p->value.f);
	    unsigned long single = (unsigned long)(nd >> 32);   /* S|E9|M22 */
	    int i;

	    for (i = 0; i < 4; i++)
		result[3 - i] = (unsigned char)((single >> (i * 8)) & 0xFF);
	    return result;
	}
	case T_DOUBLE: {
	    static unsigned char result[8];
	    unsigned long long nd = nd500_double_bits(v_p->value.d);
	    int i;

	    for (i = 0; i < 8; i++)
		result[7 - i] = (unsigned char)((nd >> (i * 8)) & 0xFF);
	    return result;
	}
	}
}

/*
 * Table of pointers to functions returning int:
 * Optimises selection of Operation functions (better than a switch construct)
 * Must be in same order as the Operation Literals.
 */
int (*operation [N_OPS]) () =
   {
   /*  Operation   |  Function  |
   |---------------+------------|
   |   OP_ADD      */   add,   /*	\
   |   OP_SUB      */   sub,   /*	 |
   |   OP_MUL      */   mul,   /*	 |
   |   OP_DIV      */   div,   /*	 |
   |   OP_MOD      */   mod,   /*	 |
   |   OP_AND      */   and,   /*	 |-  Binary Operators
   |   OP_OR       */   or,    /*	 |
   |   OP_XOR      */   xor,   /*	 |
   |   OP_ORNOT    */   ornot, /*	 |
   |   OP_RSH      */   rsh,   /*	 |
   |   OP_LSH      */   lsh,   /*	/
   |---------------+------------|
   |   OP_UMIN     */   umin,  /*	\__  Unary
   |   OP_NOT      */   not    /*	/    Operators
   `---------------'-----------*/
   };

int			/* return status OK or NOT_OK */
arith_op (op, left_p, right_p, result_p)

unsigned char op;		/* Operation to perform			*/
struct typval *left_p;		/* Pointer to left argument Value	*/
struct typval *right_p;		/* Pointer to right argument Value	*/
struct typval *result_p;	/* Pointer to result argument Value	*/

{
	if (op >= N_OPS) {
#		ifdef DEBUG
		fprintf(stderr,"Non-existent Operator !!\n");
#		endif DEBUG
		return(NOT_OK);
	} else {
		return(operation[op] (left_p, right_p, result_p));
	}
}
