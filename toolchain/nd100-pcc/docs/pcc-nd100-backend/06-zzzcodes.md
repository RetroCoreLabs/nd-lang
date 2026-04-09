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
| [ZA](#zA) | 634 | Emit a/t/x depending on assigned reg | 10 templates |
| [Za](#za) | 638 | Emit a/t/x depending on assigned reg 2 | 2 templates |
| [ZB](#zB) | 642 | emit store in a FUNARG (word) | 2 templates |
| [ZC](#zC) | 647 | emit store in a FUNARG (char *) | 2 templates |
| [ZD](#zD) | 655 | Argument naming printout | 6 templates |
| [Zd](#zd) | 659 | Upper naming printout | 2 templates |
| [ZE](#zE) | 663 | Emit a/d/t/x depending on assigned reg | 0 templates |
| [Ze](#ze) | 667 | Emit store instruction for right reg | 3 templates |
| [Zf](#zf) | 689 | fix left OREG base: copy A/T to X | 6 templates |
| [Zj](#zj) | 701 | fix right OREG base: copy A/T to X | 3 templates |
| [ZT](#zT) | 713 | load global char: word read or LBYT | 1 templates |
| [ZF](#zF) | 778 | == 0 | 2 templates |
| [Zq](#zq) | 783 | literal fence: flush assembler delay pool | 31 templates |
| [Zw](#zw) | 791 | FP comparison: after FSB, test T register | 6 templates |
| [Zm](#zm) | 882 | long in memory -> double via NLZ | 1 templates |
| [Zp](#zp) | 931 | emit STF in a FUNARG (double/float) | 1 templates |
| [ZG](#zG) | 935 | shift constant | 3 templates |
| [Zg](#zg) | 940 | negated shift constant (for right shift) | 4 templates |
| [ZH](#zH) | 945 | load into B class | 4 templates |
| [Zh](#zh) | 967 | load long from right SOREG into result BREG | 1 templates |
| [Zy](#zy) | 985 | load long constant into result BREG pair | 1 templates |
| [ZI](#zI) | 994 | AL from a B class | 1 templates |
| [Zi](#zi) | 998 | A1 from a B class | 0 templates |
| [ZJ](#zJ) | 1002 | long comparison | 10 templates |
| [ZK](#zK) | 1006 | Store B reg | 2 templates |
| [Zl](#zl) | 1049 | small constant load: saa for -128..127, lda otherwise | 1 templates |
| [ZL](#zL) | 1069 | small numeric constant | 0 templates |
| [ZM](#zM) | 1073 | constant into char * | 1 templates |
| [ZN](#zN) | 1113 | compare two long | 0 templates |
| [Zn](#zn) | 1117 | struct copy with NAME/ICON (global) support | 1 templates |
| [ZU](#zU) | 1156 | struct copy: NAME dest, src addr in A | 1 templates |
| [Zk](#zk) | 1192 | struct copy: OREG dest, NAME src | 1 templates |
| [ZV](#zV) | 1251 | B-to-B struct copy: both sides are B-relative OREGs | 1 templates |
| [ZW](#zW) | 1279 | efcode struct copy: both sides hold pointers to struct | 1 templates |
| [ZP](#zP) | 1318 | struct assign: src addr in A, dest is OREG | 1 templates |
| [ZO](#zO) | 1396 | struct FUNARG: copy to outgoing arg area | 1 templates |
| [ZQ](#zQ) | 1435 | struct assign | 0 templates |
| [Zr](#zr) | 1451 | charptr diff: byte count from two SOREG charptrs | 1 templates |
| [ZY](#zY) | 1467 | BREG to BREG charptr copy (emit move if different) | 1 templates |
| [Zb](#zb) | 1480 | Load byte from packed char NAME (global/static) | 0 templates |
| [Zc](#zc) | 1513 | Store byte to packed char NAME (global/static) | 2 templates |
| [ZR](#zR) | 1557 | LBYT with byte pointer offset adjustment | 2 templates |
| [ZS](#zS) | 1577 | SBYT with byte pointer offset adjustment | 1 templates |
| [Zv](#zv) | 1598 | char ptr comparison via word-by-word | 3 templates |
| [ZZ](#zZ) | 1613 | compare long against 0 | 0 templates |

## Detailed Reference

### ZA

- **Letter**: `A`
- **Line**: `arch/nd100/local2.c:634`
- **Description**: Emit a/t/x depending on assigned reg
- **Used by templates**: [#11 SCONV](04-templates.md#11-SCONV), [#14 SCONV](04-templates.md#14-SCONV), [#15 SCONV](04-templates.md#15-SCONV), [#86 OPLTYPE](04-templates.md#86-OPLTYPE), [#87 OPLTYPE](04-templates.md#87-OPLTYPE), [#91 OPLTYPE](04-templates.md#91-OPLTYPE), [#92 OPLTYPE](04-templates.md#92-OPLTYPE), [#118 UMINUS](04-templates.md#118-UMINUS), [#144 UMUL](04-templates.md#144-UMUL), [#145 UMUL](04-templates.md#145-UMUL)

### Za

- **Letter**: `a`
- **Line**: `arch/nd100/local2.c:638`
- **Description**: Emit a/t/x depending on assigned reg 2
- **Used by templates**: [#15 SCONV](04-templates.md#15-SCONV), [#144 UMUL](04-templates.md#144-UMUL)

### ZB

- **Letter**: `B`
- **Line**: `arch/nd100/local2.c:642`
- **Description**: emit store in a FUNARG (word)
- **Used by templates**: [#181 FUNARG](04-templates.md#181-FUNARG), [#182 FUNARG](04-templates.md#182-FUNARG)

### ZC

- **Letter**: `C`
- **Line**: `arch/nd100/local2.c:647`
- **Description**: emit store in a FUNARG (char *)
- **Used by templates**: [#178 FUNARG](04-templates.md#178-FUNARG), [#179 FUNARG](04-templates.md#179-FUNARG)

### ZD

- **Letter**: `D`
- **Line**: `arch/nd100/local2.c:655`
- **Description**: Argument naming printout
- **Used by templates**: [#8 SCONV](04-templates.md#8-SCONV), [#11 SCONV](04-templates.md#11-SCONV), [#38 EQ](04-templates.md#38-EQ), [#106 PLUS](04-templates.md#106-PLUS), [#112 MINUS](04-templates.md#112-MINUS), [#118 UMINUS](04-templates.md#118-UMINUS)

### Zd

- **Letter**: `d`
- **Line**: `arch/nd100/local2.c:659`
- **Description**: Upper naming printout
- **Used by templates**: [#8 SCONV](04-templates.md#8-SCONV), [#38 EQ](04-templates.md#38-EQ)

### ZE

- **Letter**: `E`
- **Line**: `arch/nd100/local2.c:663`
- **Description**: Emit a/d/t/x depending on assigned reg

### Ze

- **Letter**: `e`
- **Line**: `arch/nd100/local2.c:667`
- **Description**: Emit store instruction for right reg
- **Used by templates**: [#70 ASSIGN](04-templates.md#70-ASSIGN), [#72 ASSIGN](04-templates.md#72-ASSIGN), [#76 ASSIGN](04-templates.md#76-ASSIGN)

### Zf

- **Letter**: `f`
- **Line**: `arch/nd100/local2.c:689`
- **Description**: fix left OREG base: copy A/T to X
- **Used by templates**: [#14 SCONV](04-templates.md#14-SCONV), [#15 SCONV](04-templates.md#15-SCONV), [#91 OPLTYPE](04-templates.md#91-OPLTYPE), [#109 PLUS](04-templates.md#109-PLUS), [#110 PLUS](04-templates.md#110-PLUS), [#135 MUL](04-templates.md#135-MUL)

### Zj

- **Letter**: `j`
- **Line**: `arch/nd100/local2.c:701`
- **Description**: fix right OREG base: copy A/T to X
- **Used by templates**: [#185 LS](04-templates.md#185-LS), [#189 RS](04-templates.md#189-RS), [#191 RS](04-templates.md#191-RS)

### ZT

- **Letter**: `T`
- **Line**: `arch/nd100/local2.c:713`
- **Description**: load global char: word read or LBYT
- **Used by templates**: [#90 OPLTYPE](04-templates.md#90-OPLTYPE)

### ZF

- **Letter**: `F`
- **Line**: `arch/nd100/local2.c:778`
- **Description**: == 0
- **Used by templates**: [#34 EQ](04-templates.md#34-EQ), [#36 EQ](04-templates.md#36-EQ)

### Zq

- **Letter**: `q`
- **Line**: `arch/nd100/local2.c:783`
- **Description**: literal fence: flush assembler delay pool
- **Used by templates**: [#35 NE](04-templates.md#35-NE), [#37 EQ](04-templates.md#37-EQ), [#38 EQ](04-templates.md#38-EQ), [#39 NE](04-templates.md#39-NE), [#40 NE](04-templates.md#40-NE), [#41 NE](04-templates.md#41-NE), [#42 GE](04-templates.md#42-GE), [#43 GE](04-templates.md#43-GE), [#54 LE](04-templates.md#54-LE), [#55 LT](04-templates.md#55-LT), [#56 GT](04-templates.md#56-GT), [#57 ULE](04-templates.md#57-ULE), [#58 ULT](04-templates.md#58-ULT), [#59 UGT](04-templates.md#59-UGT), [#61 UGE](04-templates.md#61-UGE), [#62 ULT](04-templates.md#62-ULT), [#63 ULE](04-templates.md#63-ULE), [#64 UGT](04-templates.md#64-UGT), [#65 UGE](04-templates.md#65-UGE), [#66 ASSIGN](04-templates.md#66-ASSIGN), [#82 ASSIGN](04-templates.md#82-ASSIGN), [#97 OPLTYPE](04-templates.md#97-OPLTYPE), [#101 OPLTYPE](04-templates.md#101-OPLTYPE), [#103 OPLTYPE](04-templates.md#103-OPLTYPE), [#107 PLUS](04-templates.md#107-PLUS), [#108 PLUS](04-templates.md#108-PLUS), [#113 MINUS](04-templates.md#113-MINUS), [#126 PLUS](04-templates.md#126-PLUS), [#128 MINUS](04-templates.md#128-MINUS), [#130 MUL](04-templates.md#130-MUL), [#132 DIV](04-templates.md#132-DIV)

### Zw

- **Letter**: `w`
- **Line**: `arch/nd100/local2.c:791`
- **Description**: FP comparison: after FSB, test T register
- **Used by templates**: [#26 EQ](04-templates.md#26-EQ), [#27 NE](04-templates.md#27-NE), [#28 LT](04-templates.md#28-LT), [#29 LE](04-templates.md#29-LE), [#30 GT](04-templates.md#30-GT), [#31 GE](04-templates.md#31-GE)

### Zm

- **Letter**: `m`
- **Line**: `arch/nd100/local2.c:882`
- **Description**: long in memory -> double via NLZ
- **Used by templates**: [#17 SCONV](04-templates.md#17-SCONV)

### Zp

- **Letter**: `p`
- **Line**: `arch/nd100/local2.c:931`
- **Description**: emit STF in a FUNARG (double/float)
- **Used by templates**: [#180 FUNARG](04-templates.md#180-FUNARG)

### ZG

- **Letter**: `G`
- **Line**: `arch/nd100/local2.c:935`
- **Description**: shift constant
- **Used by templates**: [#183 LS](04-templates.md#183-LS), [#192 LS](04-templates.md#192-LS), [#193 LS](04-templates.md#193-LS)

### Zg

- **Letter**: `g`
- **Line**: `arch/nd100/local2.c:940`
- **Description**: negated shift constant (for right shift)
- **Used by templates**: [#186 RS](04-templates.md#186-RS), [#187 RS](04-templates.md#187-RS), [#195 RS](04-templates.md#195-RS), [#196 RS](04-templates.md#196-RS)

### ZH

- **Letter**: `H`
- **Line**: `arch/nd100/local2.c:945`
- **Description**: load into B class
- **Used by templates**: [#93 OPLTYPE](04-templates.md#93-OPLTYPE), [#94 OPLTYPE](04-templates.md#94-OPLTYPE), [#98 OPLTYPE](04-templates.md#98-OPLTYPE), [#99 OPLTYPE](04-templates.md#99-OPLTYPE)

### Zh

- **Letter**: `h`
- **Line**: `arch/nd100/local2.c:967`
- **Description**: load long from right SOREG into result BREG
- **Used by templates**: [#148 UMUL](04-templates.md#148-UMUL)

### Zy

- **Letter**: `y`
- **Line**: `arch/nd100/local2.c:985`
- **Description**: load long constant into result BREG pair
- **Used by templates**: [#97 OPLTYPE](04-templates.md#97-OPLTYPE)

### ZI

- **Letter**: `I`
- **Line**: `arch/nd100/local2.c:994`
- **Description**: AL from a B class
- **Used by templates**: [#24 PCONV](04-templates.md#24-PCONV)

### Zi

- **Letter**: `i`
- **Line**: `arch/nd100/local2.c:998`
- **Description**: A1 from a B class

### ZJ

- **Letter**: `J`
- **Line**: `arch/nd100/local2.c:1002`
- **Description**: long comparison
- **Used by templates**: [#44 LT](04-templates.md#44-LT), [#45 LE](04-templates.md#45-LE), [#46 GT](04-templates.md#46-GT), [#47 GE](04-templates.md#47-GE), [#48 ULT](04-templates.md#48-ULT), [#49 ULE](04-templates.md#49-ULE), [#50 UGT](04-templates.md#50-UGT), [#51 UGE](04-templates.md#51-UGE), [#52 EQ](04-templates.md#52-EQ), [#53 NE](04-templates.md#53-NE)

### ZK

- **Letter**: `K`
- **Line**: `arch/nd100/local2.c:1006`
- **Description**: Store B reg
- **Used by templates**: [#67 ASSIGN](04-templates.md#67-ASSIGN), [#79 ASSIGN](04-templates.md#79-ASSIGN)

### Zl

- **Letter**: `l`
- **Line**: `arch/nd100/local2.c:1049`
- **Description**: small constant load: saa for -128..127, lda otherwise
- **Used by templates**: [#85 OPLTYPE](04-templates.md#85-OPLTYPE)

### ZL

- **Letter**: `L`
- **Line**: `arch/nd100/local2.c:1069`
- **Description**: small numeric constant

### ZM

- **Letter**: `M`
- **Line**: `arch/nd100/local2.c:1073`
- **Description**: constant into char *
- **Used by templates**: [#84 OPLTYPE](04-templates.md#84-OPLTYPE)

### ZN

- **Letter**: `N`
- **Line**: `arch/nd100/local2.c:1113`
- **Description**: compare two long

### Zn

- **Letter**: `n`
- **Line**: `arch/nd100/local2.c:1117`
- **Description**: struct copy with NAME/ICON (global) support
- **Used by templates**: [#201 STASG](04-templates.md#201-STASG)

### ZU

- **Letter**: `U`
- **Line**: `arch/nd100/local2.c:1156`
- **Description**: struct copy: NAME dest, src addr in A
- **Used by templates**: [#202 STASG](04-templates.md#202-STASG)

### Zk

- **Letter**: `k`
- **Line**: `arch/nd100/local2.c:1192`
- **Description**: struct copy: OREG dest, NAME src
- **Used by templates**: [#203 STASG](04-templates.md#203-STASG)

### ZV

- **Letter**: `V`
- **Line**: `arch/nd100/local2.c:1251`
- **Description**: B-to-B struct copy: both sides are B-relative OREGs
- **Used by templates**: [#205 STASG](04-templates.md#205-STASG)

### ZW

- **Letter**: `W`
- **Line**: `arch/nd100/local2.c:1279`
- **Description**: efcode struct copy: both sides hold pointers to struct
- **Used by templates**: [#206 STASG](04-templates.md#206-STASG)

### ZP

- **Letter**: `P`
- **Line**: `arch/nd100/local2.c:1318`
- **Description**: struct assign: src addr in A, dest is OREG
- **Used by templates**: [#204 STASG](04-templates.md#204-STASG)

### ZO

- **Letter**: `O`
- **Line**: `arch/nd100/local2.c:1396`
- **Description**: struct FUNARG: copy to outgoing arg area
- **Used by templates**: [#177 FUNARG](04-templates.md#177-FUNARG)

### ZQ

- **Letter**: `Q`
- **Line**: `arch/nd100/local2.c:1435`
- **Description**: struct assign

### Zr

- **Letter**: `r`
- **Line**: `arch/nd100/local2.c:1451`
- **Description**: charptr diff: byte count from two SOREG charptrs
- **Used by templates**: [#111 MINUS](04-templates.md#111-MINUS)

### ZY

- **Letter**: `Y`
- **Line**: `arch/nd100/local2.c:1467`
- **Description**: BREG to BREG charptr copy (emit move if different)
- **Used by templates**: [#71 ASSIGN](04-templates.md#71-ASSIGN)

### Zb

- **Letter**: `b`
- **Line**: `arch/nd100/local2.c:1480`
- **Description**: Load byte from packed char NAME (global/static)

### Zc

- **Letter**: `c`
- **Line**: `arch/nd100/local2.c:1513`
- **Description**: Store byte to packed char NAME (global/static)
- **Used by templates**: [#73 ASSIGN](04-templates.md#73-ASSIGN), [#74 ASSIGN](04-templates.md#74-ASSIGN)

### ZR

- **Letter**: `R`
- **Line**: `arch/nd100/local2.c:1557`
- **Description**: LBYT with byte pointer offset adjustment
- **Used by templates**: [#143 UMUL](04-templates.md#143-UMUL), [#144 UMUL](04-templates.md#144-UMUL)

### ZS

- **Letter**: `S`
- **Line**: `arch/nd100/local2.c:1577`
- **Description**: SBYT with byte pointer offset adjustment
- **Used by templates**: [#75 ASSIGN](04-templates.md#75-ASSIGN)

### Zv

- **Letter**: `v`
- **Line**: `arch/nd100/local2.c:1598`
- **Description**: char ptr comparison via word-by-word
- **Used by templates**: [#32 EQ](04-templates.md#32-EQ), [#33 NE](04-templates.md#33-NE), [#60 OPLOG](04-templates.md#60-OPLOG)

### ZZ

- **Letter**: `Z`
- **Line**: `arch/nd100/local2.c:1613`
- **Description**: compare long against 0


---
[< Template Format](05-template-format.md) | [Index](index.md) | [Key Functions >](07-functions.md)
