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
| [ZA](#zA) | 944 | Emit a/t/x depending on assigned reg | 10 templates |
| [Za](#za) | 955 | Emit a/t/x depending on assigned reg 2 | 2 templates |
| [ZB](#zB) | 959 | emit store in a FUNARG (word) | 2 templates |
| [ZC](#zC) | 969 | emit store in a FUNARG (char *) | 2 templates |
| [ZD](#zD) | 978 | Argument naming printout | 6 templates |
| [Zd](#zd) | 982 | Upper naming printout | 2 templates |
| [ZE](#zE) | 986 | Emit a/d/t/x depending on assigned reg | 0 templates |
| [Ze](#ze) | 990 | Emit store instruction for right reg | 3 templates |
| [Zf](#zf) | 1031 | fix left OREG base: copy A/T to X | 6 templates |
| [Zj](#zj) | 1044 | fix right OREG base: copy A/T to X | 3 templates |
| [ZT](#zT) | 1056 | load global char: word read or LBYT | 1 templates |
| [ZF](#zF) | 1121 | == 0 | 2 templates |
| [Zq](#zq) | 1126 | literal fence: flush assembler delay pool | 31 templates |
| [Zw](#zw) | 1134 | FP comparison: after FSB, test T register | 6 templates |
| [Zm](#zm) | 1225 | long in memory -> double via NLZ | 1 templates |
| [ZX](#zX) | 1274 | double in TAD -> 32-bit long in AD | 2 templates |
| [Zx](#zx) | 1278 | double in TAD -> 16-bit int in A | 1 templates |
| [Zp](#zp) | 1282 | emit STF in a FUNARG (double/float) | 1 templates |
| [ZG](#zG) | 1286 | shift constant | 3 templates |
| [Zg](#zg) | 1291 | negated shift constant (for right shift) | 4 templates |
| [ZH](#zH) | 1296 | load into B class | 4 templates |
| [Zh](#zh) | 1318 | load long from right SOREG into result BREG | 1 templates |
| [Zy](#zy) | 1336 | load long constant into result BREG pair | 1 templates |
| [ZI](#zI) | 1345 | AL from a B class | 1 templates |
| [Zi](#zi) | 1349 | A1 from a B class | 0 templates |
| [ZJ](#zJ) | 1353 | long comparison | 10 templates |
| [ZK](#zK) | 1357 | Store B reg | 2 templates |
| [Zl](#zl) | 1400 | small constant load: saa for -128..127, lda otherwise | 1 templates |
| [ZL](#zL) | 1420 | small numeric constant | 0 templates |
| [ZM](#zM) | 1424 | constant into char * | 1 templates |
| [ZN](#zN) | 1464 | compare two long | 0 templates |
| [Zn](#zn) | 1468 | struct copy with NAME/ICON (global) support | 1 templates |
| [ZU](#zU) | 1507 | struct copy: NAME dest, src addr in A | 1 templates |
| [Zk](#zk) | 1543 | struct copy: OREG dest, NAME src | 1 templates |
| [ZV](#zV) | 1601 | struct copy: both sides are OREGs | 1 templates |
| [ZW](#zW) | 1823 | efcode struct copy: both sides hold pointers to struct | 1 templates |
| [ZP](#zP) | 1893 | struct assign: src addr in A, dest is OREG | 1 templates |
| [ZO](#zO) | 1962 | struct FUNARG: copy to outgoing arg area | 1 templates |
| [ZQ](#zQ) | 1994 | struct assign | 0 templates |
| [Zr](#zr) | 2010 | charptr diff: byte count from two SOREG charptrs | 1 templates |
| [ZY](#zY) | 2026 | BREG to BREG charptr copy (emit move if different) | 1 templates |
| [Zb](#zb) | 2039 | Load byte from packed char NAME (global/static) | 0 templates |
| [Zc](#zc) | 2072 | Store byte to packed char NAME (global/static) | 2 templates |
| [ZR](#zR) | 2116 | LBYT with byte pointer offset adjustment | 2 templates |
| [ZS](#zS) | 2142 | SBYT with byte pointer offset adjustment | 1 templates |
| [Zv](#zv) | 2169 | char ptr comparison via word-by-word | 3 templates |
| [Zu](#zu) | 2184 | char ptr comparison, right operand in memory | 1 templates |
| [ZZ](#zZ) | 2195 | compare long against 0 | 0 templates |

## Detailed Reference

### ZA

- **Letter**: `A`
- **Line**: `arch/nd100/local2.c:944`
- **Description**: Emit a/t/x depending on assigned reg
- **Used by templates**: [#12 SCONV](04-templates.md#12-SCONV), [#15 SCONV](04-templates.md#15-SCONV), [#16 SCONV](04-templates.md#16-SCONV), [#88 OPLTYPE](04-templates.md#88-OPLTYPE), [#89 OPLTYPE](04-templates.md#89-OPLTYPE), [#93 OPLTYPE](04-templates.md#93-OPLTYPE), [#94 OPLTYPE](04-templates.md#94-OPLTYPE), [#120 UMINUS](04-templates.md#120-UMINUS), [#146 UMUL](04-templates.md#146-UMUL), [#147 UMUL](04-templates.md#147-UMUL)

### Za

- **Letter**: `a`
- **Line**: `arch/nd100/local2.c:955`
- **Description**: Emit a/t/x depending on assigned reg 2
- **Used by templates**: [#16 SCONV](04-templates.md#16-SCONV), [#146 UMUL](04-templates.md#146-UMUL)

### ZB

- **Letter**: `B`
- **Line**: `arch/nd100/local2.c:959`
- **Description**: emit store in a FUNARG (word)
- **Used by templates**: [#183 FUNARG](04-templates.md#183-FUNARG), [#184 FUNARG](04-templates.md#184-FUNARG)

### ZC

- **Letter**: `C`
- **Line**: `arch/nd100/local2.c:969`
- **Description**: emit store in a FUNARG (char *)
- **Used by templates**: [#180 FUNARG](04-templates.md#180-FUNARG), [#181 FUNARG](04-templates.md#181-FUNARG)

### ZD

- **Letter**: `D`
- **Line**: `arch/nd100/local2.c:978`
- **Description**: Argument naming printout
- **Used by templates**: [#8 SCONV](04-templates.md#8-SCONV), [#12 SCONV](04-templates.md#12-SCONV), [#39 EQ](04-templates.md#39-EQ), [#108 PLUS](04-templates.md#108-PLUS), [#114 MINUS](04-templates.md#114-MINUS), [#120 UMINUS](04-templates.md#120-UMINUS)

### Zd

- **Letter**: `d`
- **Line**: `arch/nd100/local2.c:982`
- **Description**: Upper naming printout
- **Used by templates**: [#8 SCONV](04-templates.md#8-SCONV), [#39 EQ](04-templates.md#39-EQ)

### ZE

- **Letter**: `E`
- **Line**: `arch/nd100/local2.c:986`
- **Description**: Emit a/d/t/x depending on assigned reg

### Ze

- **Letter**: `e`
- **Line**: `arch/nd100/local2.c:990`
- **Description**: Emit store instruction for right reg
- **Used by templates**: [#72 ASSIGN](04-templates.md#72-ASSIGN), [#74 ASSIGN](04-templates.md#74-ASSIGN), [#78 ASSIGN](04-templates.md#78-ASSIGN)

### Zf

- **Letter**: `f`
- **Line**: `arch/nd100/local2.c:1031`
- **Description**: fix left OREG base: copy A/T to X
- **Used by templates**: [#15 SCONV](04-templates.md#15-SCONV), [#16 SCONV](04-templates.md#16-SCONV), [#93 OPLTYPE](04-templates.md#93-OPLTYPE), [#111 PLUS](04-templates.md#111-PLUS), [#112 PLUS](04-templates.md#112-PLUS), [#137 MUL](04-templates.md#137-MUL)

### Zj

- **Letter**: `j`
- **Line**: `arch/nd100/local2.c:1044`
- **Description**: fix right OREG base: copy A/T to X
- **Used by templates**: [#187 LS](04-templates.md#187-LS), [#191 RS](04-templates.md#191-RS), [#193 RS](04-templates.md#193-RS)

### ZT

- **Letter**: `T`
- **Line**: `arch/nd100/local2.c:1056`
- **Description**: load global char: word read or LBYT
- **Used by templates**: [#92 OPLTYPE](04-templates.md#92-OPLTYPE)

### ZF

- **Letter**: `F`
- **Line**: `arch/nd100/local2.c:1121`
- **Description**: == 0
- **Used by templates**: [#35 EQ](04-templates.md#35-EQ), [#37 EQ](04-templates.md#37-EQ)

### Zq

- **Letter**: `q`
- **Line**: `arch/nd100/local2.c:1126`
- **Description**: literal fence: flush assembler delay pool
- **Used by templates**: [#36 NE](04-templates.md#36-NE), [#38 EQ](04-templates.md#38-EQ), [#39 EQ](04-templates.md#39-EQ), [#40 NE](04-templates.md#40-NE), [#41 NE](04-templates.md#41-NE), [#42 NE](04-templates.md#42-NE), [#43 GE](04-templates.md#43-GE), [#44 GE](04-templates.md#44-GE), [#55 LE](04-templates.md#55-LE), [#56 LT](04-templates.md#56-LT), [#57 GT](04-templates.md#57-GT), [#58 ULE](04-templates.md#58-ULE), [#59 ULT](04-templates.md#59-ULT), [#60 UGT](04-templates.md#60-UGT), [#63 UGE](04-templates.md#63-UGE), [#64 ULT](04-templates.md#64-ULT), [#65 ULE](04-templates.md#65-ULE), [#66 UGT](04-templates.md#66-UGT), [#67 UGE](04-templates.md#67-UGE), [#68 ASSIGN](04-templates.md#68-ASSIGN), [#84 ASSIGN](04-templates.md#84-ASSIGN), [#99 OPLTYPE](04-templates.md#99-OPLTYPE), [#103 OPLTYPE](04-templates.md#103-OPLTYPE), [#105 OPLTYPE](04-templates.md#105-OPLTYPE), [#109 PLUS](04-templates.md#109-PLUS), [#110 PLUS](04-templates.md#110-PLUS), [#115 MINUS](04-templates.md#115-MINUS), [#128 PLUS](04-templates.md#128-PLUS), [#130 MINUS](04-templates.md#130-MINUS), [#132 MUL](04-templates.md#132-MUL), [#134 DIV](04-templates.md#134-DIV)

### Zw

- **Letter**: `w`
- **Line**: `arch/nd100/local2.c:1134`
- **Description**: FP comparison: after FSB, test T register
- **Used by templates**: [#27 EQ](04-templates.md#27-EQ), [#28 NE](04-templates.md#28-NE), [#29 LT](04-templates.md#29-LT), [#30 LE](04-templates.md#30-LE), [#31 GT](04-templates.md#31-GT), [#32 GE](04-templates.md#32-GE)

### Zm

- **Letter**: `m`
- **Line**: `arch/nd100/local2.c:1225`
- **Description**: long in memory -> double via NLZ
- **Used by templates**: [#18 SCONV](04-templates.md#18-SCONV)

### ZX

- **Letter**: `X`
- **Line**: `arch/nd100/local2.c:1274`
- **Description**: double in TAD -> 32-bit long in AD
- **Used by templates**: [#20 SCONV](04-templates.md#20-SCONV), [#21 SCONV](04-templates.md#21-SCONV)

### Zx

- **Letter**: `x`
- **Line**: `arch/nd100/local2.c:1278`
- **Description**: double in TAD -> 16-bit int in A
- **Used by templates**: [#19 SCONV](04-templates.md#19-SCONV)

### Zp

- **Letter**: `p`
- **Line**: `arch/nd100/local2.c:1282`
- **Description**: emit STF in a FUNARG (double/float)
- **Used by templates**: [#182 FUNARG](04-templates.md#182-FUNARG)

### ZG

- **Letter**: `G`
- **Line**: `arch/nd100/local2.c:1286`
- **Description**: shift constant
- **Used by templates**: [#185 LS](04-templates.md#185-LS), [#194 LS](04-templates.md#194-LS), [#195 LS](04-templates.md#195-LS)

### Zg

- **Letter**: `g`
- **Line**: `arch/nd100/local2.c:1291`
- **Description**: negated shift constant (for right shift)
- **Used by templates**: [#188 RS](04-templates.md#188-RS), [#189 RS](04-templates.md#189-RS), [#197 RS](04-templates.md#197-RS), [#198 RS](04-templates.md#198-RS)

### ZH

- **Letter**: `H`
- **Line**: `arch/nd100/local2.c:1296`
- **Description**: load into B class
- **Used by templates**: [#95 OPLTYPE](04-templates.md#95-OPLTYPE), [#96 OPLTYPE](04-templates.md#96-OPLTYPE), [#100 OPLTYPE](04-templates.md#100-OPLTYPE), [#101 OPLTYPE](04-templates.md#101-OPLTYPE)

### Zh

- **Letter**: `h`
- **Line**: `arch/nd100/local2.c:1318`
- **Description**: load long from right SOREG into result BREG
- **Used by templates**: [#150 UMUL](04-templates.md#150-UMUL)

### Zy

- **Letter**: `y`
- **Line**: `arch/nd100/local2.c:1336`
- **Description**: load long constant into result BREG pair
- **Used by templates**: [#99 OPLTYPE](04-templates.md#99-OPLTYPE)

### ZI

- **Letter**: `I`
- **Line**: `arch/nd100/local2.c:1345`
- **Description**: AL from a B class
- **Used by templates**: [#25 PCONV](04-templates.md#25-PCONV)

### Zi

- **Letter**: `i`
- **Line**: `arch/nd100/local2.c:1349`
- **Description**: A1 from a B class

### ZJ

- **Letter**: `J`
- **Line**: `arch/nd100/local2.c:1353`
- **Description**: long comparison
- **Used by templates**: [#45 LT](04-templates.md#45-LT), [#46 LE](04-templates.md#46-LE), [#47 GT](04-templates.md#47-GT), [#48 GE](04-templates.md#48-GE), [#49 ULT](04-templates.md#49-ULT), [#50 ULE](04-templates.md#50-ULE), [#51 UGT](04-templates.md#51-UGT), [#52 UGE](04-templates.md#52-UGE), [#53 EQ](04-templates.md#53-EQ), [#54 NE](04-templates.md#54-NE)

### ZK

- **Letter**: `K`
- **Line**: `arch/nd100/local2.c:1357`
- **Description**: Store B reg
- **Used by templates**: [#69 ASSIGN](04-templates.md#69-ASSIGN), [#81 ASSIGN](04-templates.md#81-ASSIGN)

### Zl

- **Letter**: `l`
- **Line**: `arch/nd100/local2.c:1400`
- **Description**: small constant load: saa for -128..127, lda otherwise
- **Used by templates**: [#87 OPLTYPE](04-templates.md#87-OPLTYPE)

### ZL

- **Letter**: `L`
- **Line**: `arch/nd100/local2.c:1420`
- **Description**: small numeric constant

### ZM

- **Letter**: `M`
- **Line**: `arch/nd100/local2.c:1424`
- **Description**: constant into char *
- **Used by templates**: [#86 OPLTYPE](04-templates.md#86-OPLTYPE)

### ZN

- **Letter**: `N`
- **Line**: `arch/nd100/local2.c:1464`
- **Description**: compare two long

### Zn

- **Letter**: `n`
- **Line**: `arch/nd100/local2.c:1468`
- **Description**: struct copy with NAME/ICON (global) support
- **Used by templates**: [#203 STASG](04-templates.md#203-STASG)

### ZU

- **Letter**: `U`
- **Line**: `arch/nd100/local2.c:1507`
- **Description**: struct copy: NAME dest, src addr in A
- **Used by templates**: [#204 STASG](04-templates.md#204-STASG)

### Zk

- **Letter**: `k`
- **Line**: `arch/nd100/local2.c:1543`
- **Description**: struct copy: OREG dest, NAME src
- **Used by templates**: [#205 STASG](04-templates.md#205-STASG)

### ZV

- **Letter**: `V`
- **Line**: `arch/nd100/local2.c:1601`
- **Description**: struct copy: both sides are OREGs
- **Used by templates**: [#207 STASG](04-templates.md#207-STASG)

### ZW

- **Letter**: `W`
- **Line**: `arch/nd100/local2.c:1823`
- **Description**: efcode struct copy: both sides hold pointers to struct
- **Used by templates**: [#208 STASG](04-templates.md#208-STASG)

### ZP

- **Letter**: `P`
- **Line**: `arch/nd100/local2.c:1893`
- **Description**: struct assign: src addr in A, dest is OREG
- **Used by templates**: [#206 STASG](04-templates.md#206-STASG)

### ZO

- **Letter**: `O`
- **Line**: `arch/nd100/local2.c:1962`
- **Description**: struct FUNARG: copy to outgoing arg area
- **Used by templates**: [#179 FUNARG](04-templates.md#179-FUNARG)

### ZQ

- **Letter**: `Q`
- **Line**: `arch/nd100/local2.c:1994`
- **Description**: struct assign

### Zr

- **Letter**: `r`
- **Line**: `arch/nd100/local2.c:2010`
- **Description**: charptr diff: byte count from two SOREG charptrs
- **Used by templates**: [#113 MINUS](04-templates.md#113-MINUS)

### ZY

- **Letter**: `Y`
- **Line**: `arch/nd100/local2.c:2026`
- **Description**: BREG to BREG charptr copy (emit move if different)
- **Used by templates**: [#73 ASSIGN](04-templates.md#73-ASSIGN)

### Zb

- **Letter**: `b`
- **Line**: `arch/nd100/local2.c:2039`
- **Description**: Load byte from packed char NAME (global/static)

### Zc

- **Letter**: `c`
- **Line**: `arch/nd100/local2.c:2072`
- **Description**: Store byte to packed char NAME (global/static)
- **Used by templates**: [#75 ASSIGN](04-templates.md#75-ASSIGN), [#76 ASSIGN](04-templates.md#76-ASSIGN)

### ZR

- **Letter**: `R`
- **Line**: `arch/nd100/local2.c:2116`
- **Description**: LBYT with byte pointer offset adjustment
- **Used by templates**: [#145 UMUL](04-templates.md#145-UMUL), [#146 UMUL](04-templates.md#146-UMUL)

### ZS

- **Letter**: `S`
- **Line**: `arch/nd100/local2.c:2142`
- **Description**: SBYT with byte pointer offset adjustment
- **Used by templates**: [#77 ASSIGN](04-templates.md#77-ASSIGN)

### Zv

- **Letter**: `v`
- **Line**: `arch/nd100/local2.c:2169`
- **Description**: char ptr comparison via word-by-word
- **Used by templates**: [#33 EQ](04-templates.md#33-EQ), [#34 NE](04-templates.md#34-NE), [#62 OPLOG](04-templates.md#62-OPLOG)

### Zu

- **Letter**: `u`
- **Line**: `arch/nd100/local2.c:2184`
- **Description**: char ptr comparison, right operand in memory
- **Used by templates**: [#61 OPLOG](04-templates.md#61-OPLOG)

### ZZ

- **Letter**: `Z`
- **Line**: `arch/nd100/local2.c:2195`
- **Description**: compare long against 0


---
[< Template Format](05-template-format.md) | [Index](index.md) | [Key Functions >](07-functions.md)
