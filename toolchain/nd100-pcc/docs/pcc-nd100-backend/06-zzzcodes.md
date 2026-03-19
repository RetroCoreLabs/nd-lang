# Zzzcode Reference (local2.c)

---
[< Template Format](05-template-format.md) | [Index](index.md) | [Key Functions >](07-functions.md)
---

Zzzcodes are single-letter codes in template assembly strings that invoke
custom code generation in `arch/nd100/local2.c:zzzcode()`. When `expand()`
encounters `ZX` in a template, it calls `zzzcode(p, 'X')`.

## Summary

| Letter | Line | Description | Templates |
|--------|------|-------------|----------|
| [ZA](#zA) | 609 | Emit a/t/x depending on assigned reg | 10 templates |
| [Za](#za) | 613 | Emit a/t/x depending on assigned reg 2 | 2 templates |
| [ZB](#zB) | 617 | emit store in a FUNARG (word) | 2 templates |
| [ZC](#zC) | 622 | emit store in a FUNARG (char *) | 2 templates |
| [ZD](#zD) | 630 | Argument naming printout | 5 templates |
| [Zd](#zd) | 634 | Upper naming printout | 1 templates |
| [ZE](#zE) | 638 | Emit a/d/t/x depending on assigned reg | 0 templates |
| [Ze](#ze) | 642 | Emit store instruction for right reg | 3 templates |
| [Zf](#zf) | 664 | fix left OREG base: copy A/T to X | 6 templates |
| [Zj](#zj) | 676 | fix right OREG base: copy A/T to X | 3 templates |
| [ZF](#zF) | 688 | == 0 | 2 templates |
| [Zq](#zq) | 693 | literal fence: flush assembler delay pool | 30 templates |
| [Zw](#zw) | 701 | FP comparison: after FSB, test T register | 6 templates |
| [Zm](#zm) | 792 | long in memory -> double via NLZ | 1 templates |
| [Zp](#zp) | 841 | emit STF in a FUNARG (double/float) | 1 templates |
| [ZG](#zG) | 845 | shift constant | 3 templates |
| [Zg](#zg) | 850 | negated shift constant (for right shift) | 4 templates |
| [ZH](#zH) | 855 | load into B class | 4 templates |
| [Zh](#zh) | 877 | load long from right SOREG into result BREG | 1 templates |
| [Zy](#zy) | 895 | load long constant into result BREG pair | 1 templates |
| [ZI](#zI) | 904 | AL from a B class | 1 templates |
| [Zi](#zi) | 908 | A1 from a B class | 0 templates |
| [ZJ](#zJ) | 912 | long comparison | 10 templates |
| [ZK](#zK) | 916 | Store B reg | 2 templates |
| [Zl](#zl) | 959 | small constant load: saa for -128..127, lda otherwise | 1 templates |
| [ZL](#zL) | 979 | small numeric constant | 0 templates |
| [ZM](#zM) | 983 | constant into char * | 1 templates |
| [ZN](#zN) | 1004 | compare two long | 0 templates |
| [Zn](#zn) | 1008 | struct copy with NAME/ICON (global) support | 1 templates |
| [ZU](#zU) | 1047 | struct copy: NAME dest, src addr in A | 1 templates |
| [Zk](#zk) | 1083 | struct copy: OREG dest, NAME src | 1 templates |
| [ZV](#zV) | 1115 | B-to-B struct copy: both sides are B-relative OREGs | 1 templates |
| [ZW](#zW) | 1134 | efcode struct copy: both sides hold pointers to struct | 1 templates |
| [ZP](#zP) | 1173 | struct assign: src addr in A, dest is B-relative OREG | 1 templates |
| [ZO](#zO) | 1222 | struct FUNARG: copy to outgoing arg area | 1 templates |
| [ZQ](#zQ) | 1261 | struct assign | 0 templates |
| [Zr](#zr) | 1277 | charptr diff: byte count from two SOREG charptrs | 1 templates |
| [ZY](#zY) | 1293 | BREG to BREG charptr copy (emit move if different) | 1 templates |
| [Zb](#zb) | 1306 | Load byte from packed char NAME (global/static) | 1 templates |
| [Zc](#zc) | 1339 | Store byte to packed char NAME (global/static) | 2 templates |
| [ZR](#zR) | 1383 | LBYT with byte pointer offset adjustment | 2 templates |
| [ZS](#zS) | 1403 | SBYT with byte pointer offset adjustment | 1 templates |
| [Zv](#zv) | 1424 | char ptr comparison via word-by-word | 3 templates |
| [ZZ](#zZ) | 1439 | compare long against 0 | 0 templates |

## Detailed Reference

### ZA

- **Letter**: `A`
- **Line**: `arch/nd100/local2.c:609`
- **Description**: Emit a/t/x depending on assigned reg
- **Used by templates**: [#9 SCONV](04-templates.md#9-SCONV), [#11 SCONV](04-templates.md#11-SCONV), [#12 SCONV](04-templates.md#12-SCONV), [#82 OPLTYPE](04-templates.md#82-OPLTYPE), [#83 OPLTYPE](04-templates.md#83-OPLTYPE), [#87 OPLTYPE](04-templates.md#87-OPLTYPE), [#88 OPLTYPE](04-templates.md#88-OPLTYPE), [#113 UMINUS](04-templates.md#113-UMINUS), [#139 UMUL](04-templates.md#139-UMUL), [#140 UMUL](04-templates.md#140-UMUL)

### Za

- **Letter**: `a`
- **Line**: `arch/nd100/local2.c:613`
- **Description**: Emit a/t/x depending on assigned reg 2
- **Used by templates**: [#12 SCONV](04-templates.md#12-SCONV), [#139 UMUL](04-templates.md#139-UMUL)

### ZB

- **Letter**: `B`
- **Line**: `arch/nd100/local2.c:617`
- **Description**: emit store in a FUNARG (word)
- **Used by templates**: [#176 FUNARG](04-templates.md#176-FUNARG), [#177 FUNARG](04-templates.md#177-FUNARG)

### ZC

- **Letter**: `C`
- **Line**: `arch/nd100/local2.c:622`
- **Description**: emit store in a FUNARG (char *)
- **Used by templates**: [#173 FUNARG](04-templates.md#173-FUNARG), [#174 FUNARG](04-templates.md#174-FUNARG)

### ZD

- **Letter**: `D`
- **Line**: `arch/nd100/local2.c:630`
- **Description**: Argument naming printout
- **Used by templates**: [#9 SCONV](04-templates.md#9-SCONV), [#34 EQ](04-templates.md#34-EQ), [#102 PLUS](04-templates.md#102-PLUS), [#107 MINUS](04-templates.md#107-MINUS), [#113 UMINUS](04-templates.md#113-UMINUS)

### Zd

- **Letter**: `d`
- **Line**: `arch/nd100/local2.c:634`
- **Description**: Upper naming printout
- **Used by templates**: [#34 EQ](04-templates.md#34-EQ)

### ZE

- **Letter**: `E`
- **Line**: `arch/nd100/local2.c:638`
- **Description**: Emit a/d/t/x depending on assigned reg

### Ze

- **Letter**: `e`
- **Line**: `arch/nd100/local2.c:642`
- **Description**: Emit store instruction for right reg
- **Used by templates**: [#66 ASSIGN](04-templates.md#66-ASSIGN), [#68 ASSIGN](04-templates.md#68-ASSIGN), [#72 ASSIGN](04-templates.md#72-ASSIGN)

### Zf

- **Letter**: `f`
- **Line**: `arch/nd100/local2.c:664`
- **Description**: fix left OREG base: copy A/T to X
- **Used by templates**: [#11 SCONV](04-templates.md#11-SCONV), [#12 SCONV](04-templates.md#12-SCONV), [#87 OPLTYPE](04-templates.md#87-OPLTYPE), [#104 PLUS](04-templates.md#104-PLUS), [#105 PLUS](04-templates.md#105-PLUS), [#130 MUL](04-templates.md#130-MUL)

### Zj

- **Letter**: `j`
- **Line**: `arch/nd100/local2.c:676`
- **Description**: fix right OREG base: copy A/T to X
- **Used by templates**: [#180 LS](04-templates.md#180-LS), [#184 RS](04-templates.md#184-RS), [#186 RS](04-templates.md#186-RS)

### ZF

- **Letter**: `F`
- **Line**: `arch/nd100/local2.c:688`
- **Description**: == 0
- **Used by templates**: [#30 EQ](04-templates.md#30-EQ), [#32 EQ](04-templates.md#32-EQ)

### Zq

- **Letter**: `q`
- **Line**: `arch/nd100/local2.c:693`
- **Description**: literal fence: flush assembler delay pool
- **Used by templates**: [#31 NE](04-templates.md#31-NE), [#33 EQ](04-templates.md#33-EQ), [#34 EQ](04-templates.md#34-EQ), [#35 NE](04-templates.md#35-NE), [#36 NE](04-templates.md#36-NE), [#37 NE](04-templates.md#37-NE), [#38 GE](04-templates.md#38-GE), [#39 GE](04-templates.md#39-GE), [#50 LE](04-templates.md#50-LE), [#51 LT](04-templates.md#51-LT), [#52 GT](04-templates.md#52-GT), [#53 ULE](04-templates.md#53-ULE), [#54 ULT](04-templates.md#54-ULT), [#55 UGT](04-templates.md#55-UGT), [#57 UGE](04-templates.md#57-UGE), [#58 ULT](04-templates.md#58-ULT), [#59 ULE](04-templates.md#59-ULE), [#60 UGT](04-templates.md#60-UGT), [#61 UGE](04-templates.md#61-UGE), [#62 ASSIGN](04-templates.md#62-ASSIGN), [#78 ASSIGN](04-templates.md#78-ASSIGN), [#93 OPLTYPE](04-templates.md#93-OPLTYPE), [#97 OPLTYPE](04-templates.md#97-OPLTYPE), [#99 OPLTYPE](04-templates.md#99-OPLTYPE), [#103 PLUS](04-templates.md#103-PLUS), [#108 MINUS](04-templates.md#108-MINUS), [#121 PLUS](04-templates.md#121-PLUS), [#123 MINUS](04-templates.md#123-MINUS), [#125 MUL](04-templates.md#125-MUL), [#127 DIV](04-templates.md#127-DIV)

### Zw

- **Letter**: `w`
- **Line**: `arch/nd100/local2.c:701`
- **Description**: FP comparison: after FSB, test T register
- **Used by templates**: [#22 EQ](04-templates.md#22-EQ), [#23 NE](04-templates.md#23-NE), [#24 LT](04-templates.md#24-LT), [#25 LE](04-templates.md#25-LE), [#26 GT](04-templates.md#26-GT), [#27 GE](04-templates.md#27-GE)

### Zm

- **Letter**: `m`
- **Line**: `arch/nd100/local2.c:792`
- **Description**: long in memory -> double via NLZ
- **Used by templates**: [#14 SCONV](04-templates.md#14-SCONV)

### Zp

- **Letter**: `p`
- **Line**: `arch/nd100/local2.c:841`
- **Description**: emit STF in a FUNARG (double/float)
- **Used by templates**: [#175 FUNARG](04-templates.md#175-FUNARG)

### ZG

- **Letter**: `G`
- **Line**: `arch/nd100/local2.c:845`
- **Description**: shift constant
- **Used by templates**: [#178 LS](04-templates.md#178-LS), [#187 LS](04-templates.md#187-LS), [#188 LS](04-templates.md#188-LS)

### Zg

- **Letter**: `g`
- **Line**: `arch/nd100/local2.c:850`
- **Description**: negated shift constant (for right shift)
- **Used by templates**: [#181 RS](04-templates.md#181-RS), [#182 RS](04-templates.md#182-RS), [#190 RS](04-templates.md#190-RS), [#191 RS](04-templates.md#191-RS)

### ZH

- **Letter**: `H`
- **Line**: `arch/nd100/local2.c:855`
- **Description**: load into B class
- **Used by templates**: [#89 OPLTYPE](04-templates.md#89-OPLTYPE), [#90 OPLTYPE](04-templates.md#90-OPLTYPE), [#94 OPLTYPE](04-templates.md#94-OPLTYPE), [#95 OPLTYPE](04-templates.md#95-OPLTYPE)

### Zh

- **Letter**: `h`
- **Line**: `arch/nd100/local2.c:877`
- **Description**: load long from right SOREG into result BREG
- **Used by templates**: [#143 UMUL](04-templates.md#143-UMUL)

### Zy

- **Letter**: `y`
- **Line**: `arch/nd100/local2.c:895`
- **Description**: load long constant into result BREG pair
- **Used by templates**: [#93 OPLTYPE](04-templates.md#93-OPLTYPE)

### ZI

- **Letter**: `I`
- **Line**: `arch/nd100/local2.c:904`
- **Description**: AL from a B class
- **Used by templates**: [#20 PCONV](04-templates.md#20-PCONV)

### Zi

- **Letter**: `i`
- **Line**: `arch/nd100/local2.c:908`
- **Description**: A1 from a B class

### ZJ

- **Letter**: `J`
- **Line**: `arch/nd100/local2.c:912`
- **Description**: long comparison
- **Used by templates**: [#40 LT](04-templates.md#40-LT), [#41 LE](04-templates.md#41-LE), [#42 GT](04-templates.md#42-GT), [#43 GE](04-templates.md#43-GE), [#44 ULT](04-templates.md#44-ULT), [#45 ULE](04-templates.md#45-ULE), [#46 UGT](04-templates.md#46-UGT), [#47 UGE](04-templates.md#47-UGE), [#48 EQ](04-templates.md#48-EQ), [#49 NE](04-templates.md#49-NE)

### ZK

- **Letter**: `K`
- **Line**: `arch/nd100/local2.c:916`
- **Description**: Store B reg
- **Used by templates**: [#63 ASSIGN](04-templates.md#63-ASSIGN), [#75 ASSIGN](04-templates.md#75-ASSIGN)

### Zl

- **Letter**: `l`
- **Line**: `arch/nd100/local2.c:959`
- **Description**: small constant load: saa for -128..127, lda otherwise
- **Used by templates**: [#81 OPLTYPE](04-templates.md#81-OPLTYPE)

### ZL

- **Letter**: `L`
- **Line**: `arch/nd100/local2.c:979`
- **Description**: small numeric constant

### ZM

- **Letter**: `M`
- **Line**: `arch/nd100/local2.c:983`
- **Description**: constant into char *
- **Used by templates**: [#80 OPLTYPE](04-templates.md#80-OPLTYPE)

### ZN

- **Letter**: `N`
- **Line**: `arch/nd100/local2.c:1004`
- **Description**: compare two long

### Zn

- **Letter**: `n`
- **Line**: `arch/nd100/local2.c:1008`
- **Description**: struct copy with NAME/ICON (global) support
- **Used by templates**: [#196 STASG](04-templates.md#196-STASG)

### ZU

- **Letter**: `U`
- **Line**: `arch/nd100/local2.c:1047`
- **Description**: struct copy: NAME dest, src addr in A
- **Used by templates**: [#197 STASG](04-templates.md#197-STASG)

### Zk

- **Letter**: `k`
- **Line**: `arch/nd100/local2.c:1083`
- **Description**: struct copy: OREG dest, NAME src
- **Used by templates**: [#198 STASG](04-templates.md#198-STASG)

### ZV

- **Letter**: `V`
- **Line**: `arch/nd100/local2.c:1115`
- **Description**: B-to-B struct copy: both sides are B-relative OREGs
- **Used by templates**: [#200 STASG](04-templates.md#200-STASG)

### ZW

- **Letter**: `W`
- **Line**: `arch/nd100/local2.c:1134`
- **Description**: efcode struct copy: both sides hold pointers to struct
- **Used by templates**: [#201 STASG](04-templates.md#201-STASG)

### ZP

- **Letter**: `P`
- **Line**: `arch/nd100/local2.c:1173`
- **Description**: struct assign: src addr in A, dest is B-relative OREG
- **Used by templates**: [#199 STASG](04-templates.md#199-STASG)

### ZO

- **Letter**: `O`
- **Line**: `arch/nd100/local2.c:1222`
- **Description**: struct FUNARG: copy to outgoing arg area
- **Used by templates**: [#172 FUNARG](04-templates.md#172-FUNARG)

### ZQ

- **Letter**: `Q`
- **Line**: `arch/nd100/local2.c:1261`
- **Description**: struct assign

### Zr

- **Letter**: `r`
- **Line**: `arch/nd100/local2.c:1277`
- **Description**: charptr diff: byte count from two SOREG charptrs
- **Used by templates**: [#106 MINUS](04-templates.md#106-MINUS)

### ZY

- **Letter**: `Y`
- **Line**: `arch/nd100/local2.c:1293`
- **Description**: BREG to BREG charptr copy (emit move if different)
- **Used by templates**: [#67 ASSIGN](04-templates.md#67-ASSIGN)

### Zb

- **Letter**: `b`
- **Line**: `arch/nd100/local2.c:1306`
- **Description**: Load byte from packed char NAME (global/static)
- **Used by templates**: [#86 OPLTYPE](04-templates.md#86-OPLTYPE)

### Zc

- **Letter**: `c`
- **Line**: `arch/nd100/local2.c:1339`
- **Description**: Store byte to packed char NAME (global/static)
- **Used by templates**: [#69 ASSIGN](04-templates.md#69-ASSIGN), [#70 ASSIGN](04-templates.md#70-ASSIGN)

### ZR

- **Letter**: `R`
- **Line**: `arch/nd100/local2.c:1383`
- **Description**: LBYT with byte pointer offset adjustment
- **Used by templates**: [#138 UMUL](04-templates.md#138-UMUL), [#139 UMUL](04-templates.md#139-UMUL)

### ZS

- **Letter**: `S`
- **Line**: `arch/nd100/local2.c:1403`
- **Description**: SBYT with byte pointer offset adjustment
- **Used by templates**: [#71 ASSIGN](04-templates.md#71-ASSIGN)

### Zv

- **Letter**: `v`
- **Line**: `arch/nd100/local2.c:1424`
- **Description**: char ptr comparison via word-by-word
- **Used by templates**: [#28 EQ](04-templates.md#28-EQ), [#29 NE](04-templates.md#29-NE), [#56 OPLOG](04-templates.md#56-OPLOG)

### ZZ

- **Letter**: `Z`
- **Line**: `arch/nd100/local2.c:1439`
- **Description**: compare long against 0


---
[< Template Format](05-template-format.md) | [Index](index.md) | [Key Functions >](07-functions.md)
