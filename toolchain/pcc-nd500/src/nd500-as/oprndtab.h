/* Operand Template Table Initialisation */



/* := */
O_GEN,

/* b:= */
O_GEN + O_WS,

/* r:= */
O_GEN + O_WS,

/* =: */
O_DEST,

/* b=: */
O_DEST + O_WS,

/* r=: */
O_DEST + O_WS,

/* move */
O_GEN,
O_DEST,

/* swap */
O_DEST,
O_DEST,

/* comp */
O_GEN,

/* comp2 */
O_GEN,
O_GEN,

/* test */
O_GEN,

/* neg */

/* inv */

/* invc */

/* abs */

/* clr */

/* stz */
O_DEST,

/* set1 */
O_DEST,

/* incr */
O_DEST,

/* decr */
O_DEST,

/* and */
O_GEN,

/* or */
O_GEN,

/* xor */
O_GEN,

/* shl */
O_DEST,
O_GEN + O_BS,

/* sha */
O_DEST,
O_GEN + O_BS,

/* shr */
O_DEST,
O_GEN + O_BS,

/* getbi */
O_GEN,
O_GEN + O_BS,

/* putbi */
O_DEST,
O_GEN + O_BS,

/* clebi */
O_DEST,
O_GEN + O_BS,

/* setbi */
O_DEST,
O_GEN + O_BS,

/* getbf */
O_GEN,
O_GEN + O_BS,
O_GEN + O_BS,

/* putbf */
O_DEST,
O_GEN + O_BS,
O_GEN + O_BS,

/* rem */
O_GEN,
O_GEN,
O_DEST,

/* int */
O_GEN,

/* intr */
O_GEN,

/* + */
O_GEN,

/* - */
O_GEN,

/* * */
O_GEN,

/* / */
O_GEN,

/* add2 */
O_DEST,
O_GEN,

/* sub2 */
O_DEST,
O_GEN,

/* mul2 */
O_DEST,
O_GEN,

/* div2 */
O_DEST,
O_GEN,

/* add3 */
O_GEN,
O_GEN,
O_DEST,

/* sub3 */
O_GEN,
O_GEN,
O_DEST,

/* mul3 */
O_GEN,
O_GEN,
O_DEST,

/* div3 */
O_GEN,
O_GEN,
O_DEST,

/* mul4 */
O_GEN,
O_GEN,
O_DEST,

/* div4 */
O_GEN,
O_GEN,
O_DEST,

/* umul */
O_GEN,
O_GEN,
O_DEST,

/* udiv */
O_GEN,
O_GEN,
O_DEST,

/* addc */
O_GEN,

/* subc */
O_GEN,

/* mulad */
O_GEN,
O_GEN,

/* psum */
O_GEN,
O_GEN,

/* axi */
O_GEN,
O_GEN + O_WS,

/* ixi */
O_GEN,
O_GEN,

/* poly */
O_GEN,
O_CON + O_BS,
O_REP + O_GEN,

/* sqrt */
O_GEN,

/* sin */
O_GEN,

/* asin */
O_GEN,

/* cos */
O_GEN,

/* acos */
O_GEN,

/* tan */
O_GEN,

/* atan */
O_GEN,

/* atan2 */
O_GEN,
O_GEN,

/* exp */
O_GEN,

/* alog */
O_GEN,

/* alog2 */
O_GEN,

/* alog10 */
O_GEN,

/* go */
O_DISP + O_DIR + O_BS + O_HS + O_WS,

/* jumpg */
O_BASIC + O_DES + O_WS,

/* if=go */
O_DISP + O_DIR + O_BS + O_HS,

/* if><go */
O_DISP + O_DIR + O_BS + O_HS,

/* if>go */
O_DISP + O_DIR + O_BS + O_HS,

/* if<go */
O_DISP + O_DIR + O_BS + O_HS,

/* if>=go */
O_DISP + O_DIR + O_BS + O_HS,

/* if<=go */
O_DISP + O_DIR + O_BS + O_HS,

/* ifkgo */
O_DISP + O_DIR + O_BS + O_HS,

/* if-kgo */
O_DISP + O_DIR + O_BS + O_HS,

/* if>>go */
O_DISP + O_DIR + O_BS + O_HS,

/* if>>=go */
O_DISP + O_DIR + O_BS + O_HS,

/* if<<go */
O_DISP + O_DIR + O_BS + O_HS,

/* if<<=go */
O_DISP + O_DIR + O_BS + O_HS,

/* ifstgo */
O_GEN + O_BS,
O_DISP + O_DIR + O_BS + O_HS,

/* if-stgo */
O_GEN + O_BS,
O_DISP + O_DIR + O_BS + O_HS,

/* loopi */
O_DEST,
O_GEN,
O_DISP + O_DIR + O_BS + O_HS,

/* loopd */
O_DEST,
O_GEN,
O_DISP + O_DIR + O_BS + O_HS,

/* loop */
O_DEST,
O_GEN,
O_GEN,
O_DISP + O_DIR + O_BS + O_HS,

/* callg */
O_GEN + O_WS,
O_CON + O_BS,
O_REP + O_ADDR + O_DES + O_WS,

/* call */
O_DIR + O_WS,
O_CON + O_BS,
O_REP + O_ADDR + O_DES + O_WS,

/* init */
O_DIR + O_WS,
O_GEN + O_WS,
O_GEN + O_WS,

/* entm */
O_DIR + O_WS,
O_GEN + O_WS,
O_GEN + O_WS,

/* entd */

/* ents */
O_GEN + O_WS,

/* entsn */
O_GEN + O_WS,
O_GEN + O_WS,

/* entf */
O_DIR + O_WS,

/* entfn */
O_DIR + O_WS,
O_GEN + O_WS,

/* entt */
O_GEN + O_WS,
O_GEN + O_WS,

/* entb */
O_GEN + O_BS,

/* ret */

/* retk */

/* retd */

/* rett */

/* ifkret */

/* retb */

/* retbk */

/* smove */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* smvwh */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_GEN + O_BS,
O_GEN + O_BS,

/* smvun */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_GEN + O_BS,
O_GEN + O_BS,

/* smvtr */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_ADDR + O_ALT + O_DES + O_BS,

/* smvtu */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_ADDR + O_ALT + O_DES + O_BS,

/* smovn */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_GEN + O_WS,

/* sfill */
O_BASIC + O_ALT,

/* sfilln */
O_BASIC + O_ALT,
O_GEN + O_WS,

/* scomp */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,

/* scotr */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_ADDR + O_ALT + O_DES + O_BS,

/* scopa */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_GEN + O_BS,

/* scopt */
O_BASIC + O_ALT + O_BS,
O_BASIC + O_ALT + O_BS,
O_ADDR + O_ALT + O_DES + O_BS,
O_GEN + O_BS,

/* sskip */
O_BASIC + O_ALT + O_BS,
O_GEN + O_BS,

/* sloca */
O_BASIC + O_ALT,
O_GEN + O_BS,

/* sscan */
O_BASIC + O_ALT + O_SS + O_BS,
O_GEN + O_SS + O_BS,
O_ADDR + O_ALT + O_DES + O_SS + O_BS,

/* sspan */
O_BASIC + O_ALT + O_SS + O_BS,
O_GEN + O_SS + O_BS,
O_ADDR + O_ALT + O_DES + O_SS + O_BS,

/* smatch */
O_BASIC + O_ALT + O_SS + O_BS,
O_BASIC + O_ALT + O_SS + O_BS,

/* sspar */
O_BASIC + O_ALT + O_SS + O_BS,
O_GEN + O_SS + O_BS,

/* schpar */
O_BASIC + O_ALT + O_BS,
O_GEN + O_BS,

/* bmove */
O_GEN,
O_ADDR + O_ALT + O_DES,
O_GEN + O_WS,

/* biconv */
O_GEN,
O_DEST,

/* byconv */
O_GEN,
O_DEST + O_BS,

/* hconv */
O_GEN,
O_DEST + O_HS,

/* wconv */
O_GEN,
O_DEST + O_WS,

/* fconv */
O_GEN,
O_DEST + O_WS,

/* dconv */
O_GEN,
O_DEST + O_DS,

/* byconr */
O_GEN,
O_DEST + O_BS,

/* hconr */
O_GEN,
O_DEST + O_HS,

/* wconr */
O_GEN,
O_DEST + O_WS,

/* fconr */
O_GEN,
O_DEST + O_WS,

/* laddr */
O_ADDR + O_DES + O_ALT,

/* rladdr */
O_ADDR + O_DES + O_ALT,

/* bladdr */
O_ADDR + O_DES + O_ALT,

/* chain */
O_ADDR + O_DES + O_ALT + O_WS,
O_GEN + O_WS,
O_GEN + O_WS,

/* lind */
O_GEN,
O_GEN,
O_GEN,

/* cind */
O_GEN,
O_GEN,
O_GEN,

/* noop */

/* setk */

/* clrk */

/* getb */
O_GEN,

/* freeb */
O_GEN + O_BS,
O_GEN + O_WS,

/* solo */

/* tutti */

/* tset */
O_DEST + O_BS,

/* bp */

/* sete */
O_GEN + O_BS,

/* clte */
O_GEN + O_BS,

/* l:= */
O_GEN + O_WS,

/* hl:= */
O_GEN + O_WS,

/* ll:= */
O_GEN + O_WS,

/* st1:= */
O_GEN + O_WS,

/* ote1:= */
O_GEN + O_WS,

/* ote2:= */
O_GEN + O_WS,

/* tos:= */
O_GEN + O_WS,

/* tha:= */
O_GEN + O_WS,

/* l=: */
O_DEST + O_WS,

/* hl=: */
O_DEST + O_WS,

/* ll=: */
O_DEST + O_WS,

/* st1=: */
O_DEST + O_WS,

/* ote1=: */
O_DEST + O_WS,

/* ote2=: */
O_DEST + O_WS,

/* mte1=: */
O_DEST + O_WS,

/* mte2=: */
O_DEST + O_WS,

/* cte1=: */
O_DEST + O_WS,

/* cte2=: */
O_DEST + O_WS,

/* temm1=: */
O_DEST + O_WS,

/* temm2=: */
O_DEST + O_WS,

/* ced=: */
O_DEST + O_WS,

/* cad=: */
O_DEST + O_WS,

/* ps=: */
O_DEST + O_WS,

/* tos=: */
O_DEST + O_WS,

/* tha=: */
O_DEST + O_WS,

/* p=: */
O_DEST + O_WS,

/* a1:= */
O_GEN + O_WS,

/* a2:= */
O_GEN + O_WS,

/* a3:= */
O_GEN + O_WS,

/* a4:= */
O_GEN + O_WS,

/* e1:= */
O_GEN + O_WS,

/* e2:= */
O_GEN + O_WS,

/* e3:= */
O_GEN + O_WS,

/* e4:= */
O_GEN + O_WS,

/* a1=: */
O_DEST + O_WS,

/* a2=: */
O_DEST + O_WS,

/* a3=: */
O_DEST + O_WS,

/* a4=: */
O_DEST + O_WS,

/* e1=: */
O_DEST + O_WS,

/* e2=: */
O_DEST + O_WS,

/* e3=: */
O_DEST + O_WS,

/* e4=: */
O_DEST + O_WS,

/* dcc */

/* pcc */

/* dmon */

/* pmon */

/* dmof */

/* pmof */

/* rwip */
O_GEN,

/* zwip */
O_GEN + O_WS,

/* cwip */

/* rpgu */
O_GEN + O_WS,

/* zpgu */
O_GEN + O_WS,

/* cpgu */

/* riom */
O_GEN + O_WS,
O_GEN + O_SS + O_BS + O_HS + O_WS,
O_GEN + O_SS + O_BS + O_HS + O_WS,

/* pctsb */

/* dctsb */

/* rdus */
O_GEN,

/* wdus */
O_GEN,

/* padd */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* paddr */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* psub */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* psubr */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pmpy */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pmpyr */
O_BASIC + O_ALT,
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pcomp */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pshift */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pshiftr */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* ppack */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* ppackr */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pupack */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pupackr */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* pwconv */
O_BASIC + O_ALT,

/* wpconv */
O_BASIC + O_ALT,

/* wphs */
O_ALL + O_WS,

/* rphs */
O_ALL + O_WS,

/* ps:= */
O_GEN + O_WS,

/* cad:= */
O_GEN + O_WS,

/* sregbl */
O_ALL + O_WS,
O_GEN + O_WS,

/* lregbl */
O_ALL + O_WS,
O_GEN + O_WS,

/* scntxt */
O_ALL + O_WS,
O_DEST + O_WS,

/* lcntxt */
O_ALL + O_WS,
O_DEST + O_WS,
O_ALL + O_WS,

/* jumps */
O_BASIC + O_DES + O_WS,

/* svers */
O_DEST + O_WS,

/* scpuno */
O_DEST + O_WS,

/* phyladr */
O_ADDR + O_WS,

/* ddirt */

/* plccn */
O_GEN,
O_DEST,

/* ncplc */
O_GEN,
O_DEST,

/* send */
O_GEN,

/* recve */
O_GEN,
O_DEST,

/* rext */
O_GEN,

/* wext */
O_GEN,

/* whole */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* tossp:= */
O_GEN + O_WS,

/* entier */
O_GEN,
O_DEST + O_WS,

/* rhole: the same operand rules as whole (the manual gives
 * BY RHOLE <hole/r/by/I1>,<string/w/by/I2>; not proven further) */
O_BASIC + O_ALT,
O_BASIC + O_ALT,

/* ces=: */
O_DEST + O_WS,

/* cas=: */
O_DEST + O_WS

 /* end of oprnd_tab[] init */
