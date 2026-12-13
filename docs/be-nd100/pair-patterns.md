# Two operands, one of them an array element: both are described first

Measured 2026-10-13 on the real PLANC-100 F with the probes `tests/oracle100/EL5`
(relations), `EL6` and `EL8` (`+ - * / MOD`), `EL7` (the same with parameters and
locals), `EL9` (an operand that needs X or A while the index of the other one stands
there) and `ELA` (where the real compiler's result is not the manual's). The probes are
written by `tools/oracle/probes100/genp8.py`; an `OUTPUT` stands behind every measured
line, so each starts with nothing known in A, T and X. The listing lines are copied out
of the linker's `LIST-BRF-CODE` by `tools/oracle/gendoc100.py` from
`tools/oracle/doc-templates/pair-patterns.tpl`. Built in
`src/planc/be-nd100/emit100_pair.inc`, which cites this file as "PP n".

In the probes `sa`, `sb` are `BYTES (0:29)`, `ia`, `ib` are `INTEGER ARRAY (0:19)` and
`i`, `j`, `k`, `x`, `r` are INTEGERs of the module.

## 1. The rule

It is the rule of a store into an element (`store-patterns.md`) and of 32-bit values
(`long-patterns.md` section 8), for the two operands of an operator or a relation.

**Step 1.** Each operand is DESCRIBED, the left one first:

| the operand | what is written when it is described |
|---|---|
| a constant, a data-element, a parameter, a local | nothing |
| an element whose index is a constant or a data-element | nothing |
| an element whose index is `data-element + or - a constant` | the index into X: `LDX ; AAX` |
| an element with any other index | the index into A |
| any other value | the value into A |

**Step 2.** What a description left in A or X goes into a word of the stack element at
the moment an instruction is about to change that register: `STA ,B t` for A, `STX ,B t`
for X.

**Step 3.** The left operand is brought into A. What stands in A gives way first: the
index of the right element into a word (`STA ,B t`); a right VALUE into T for a relation
(`COPY SA DT`), into a word for `-`, `/` and MOD. Then a constant or data-element is
loaded; an element has its index put into X (it stands there, or `COPY SA DX`, or `LDX
,B t`, or the load of the data-element) and is loaded with `LDA ,X I`, or `LDT base ;
LBYT` for BYTES - with `STT ,B t` in front of the `LDT` when the right value waits in T.
For `+` and `*` with a right VALUE and a left ELEMENT the value stays in A and the
element is the operand.

**Step 4.** The right operand is used. A word element: its index into X and the
instruction itself (`ADD ,X I`, `SUB ,X I`, `MPY ,X I`; `LDT ,X I` for a relation and a
division). A BYTES element: its index into X, `LDT base`, the left value into a word
(`STA ,B t`), `LBYT`, and then `ADD ,B t`, `MPY ,B t`, `COPY CM2 SA DA ; ADD ,B t` for
`-`, or `COPY SA DT ; LDA ,B t` for a relation and a division. The left value is not
stored when it can be had again: a constant or data-element is loaded again, a value
that already lies in a word is taken from there.

The word a part was saved in is free again when the part is taken back - the word of an
index behind the `LDT base` or behind the instruction that used X - and the next save
takes the first free word.

A relation between two BYTES elements, or with one, is one "without sign" (`MLST`,
`MGRE`): a BYTES element is never negative.

## 2. Relations between two BYTES elements (EL5)

The index forms are written 0 (a data-element), 1 (`data-element + or - a constant`)
and 2 (anything else).

`sb(i) >< sa(k)`, forms 0 and 0:

```
642     55136 LDX I * 136
643     50146 LDT * 146
644    142200 LBYT
645     55141 LDX I * 141
646     50144 LDT * 144
647      4606 STA ,B - 172
650    142200 LBYT
651    146156 COPY SA DT
652     44606 LDA ,B - 172
653    142065 SKP DA UEQ ST
```

`sb(i) = sa(k + 1)`, 0 and 1 - the right index stands in X and is saved when the left
element needs X; its word is taken again for the left byte:

```
674     55112 LDX I * 112
675    173401 AAX 1
676     14606 STX ,B - 172
677     55101 LDX I * 101
700     50111 LDT * 111
701    142200 LBYT
702     54606 LDX ,B - 172
703     50107 LDT * 107
704      4606 STA ,B - 172
705    142200 LBYT
706    146156 COPY SA DT
707     44606 LDA ,B - 172
710    140065 SKP DA EQL ST
```

`sb(i) < sa(k * 2)`, 0 and 2:

```
731     45055 LDA I * 55
732    154401 SHA 1
733      4606 STA ,B - 172
734     55044 LDX I * 44
735     50054 LDT * 54
736    142200 LBYT
737     54606 LDX ,B - 172
740     50052 LDT * 52
741      4606 STA ,B - 172
742    142200 LBYT
743    146156 COPY SA DT
744     44606 LDA ,B - 172
745    143465 SKP DA MLST ST
```

`sb(i - 1) <= sa(k)`, 1 and 0:

```
1046    55332 LDX I * - 46
1047   173777 AAX - 1
1050    50341 LDT * - 37
1051   142200 LBYT
1052    55334 LDX I * - 44
1053    50337 LDT * - 41
1054     4606 STA ,B - 172
1055   142200 LBYT
1056   146156 COPY SA DT
1057    44606 LDA ,B - 172
1060   141456 SKP DT MGRE SA
```

`sb(i - 1) >= sa(k + 1)`, 1 and 1 - both indexes are saved:

```
1101    55277 LDX I * - 101
1102   173777 AAX - 1
1103    14606 STX ,B - 172
1104    55302 LDX I * - 76
1105   173401 AAX 1
1106    14607 STX ,B - 171
1107    54606 LDX ,B - 172
1110    50301 LDT * - 77
1111   142200 LBYT
1112    54607 LDX ,B - 171
1113    50277 LDT * - 101
1114     4606 STA ,B - 172
1115   142200 LBYT
1116   146156 COPY SA DT
1117    44606 LDA ,B - 172
1120   141465 SKP DA MGRE ST
```

`sb(i - 1) >< sa(k * 2)`, 1 and 2 - the left index stays in X, the right one is saved
in front of the `LDT`:

```
1141    55237 LDX I * - 141
1142   173777 AAX - 1
1143    45243 LDA I * - 135
1144   154401 SHA 1
1145     4606 STA ,B - 172
1146    50243 LDT * - 135
1147   142200 LBYT
1150    54606 LDX ,B - 172
1151    50241 LDT * - 137
1152     4606 STA ,B - 172
1153   142200 LBYT
1154   146156 COPY SA DT
1155    44606 LDA ,B - 172
1156   142065 SKP DA UEQ ST
```

`sb(i + j) < sa(k)`, 2 and 0:

```
1244    45171 LDA I * 171
1245    61171 ADD I * 171
1246   146157 COPY SA DX
1247    50170 LDT * 170
1250   142200 LBYT
1251    55167 LDX I * 167
1252    50167 LDT * 167
1253     4606 STA ,B - 172
1254   142200 LBYT
1255   146156 COPY SA DT
1256    44606 LDA ,B - 172
1257   143465 SKP DA MLST ST
```

`sb(i + j) > sa(k + 1)`, 2 and 1:

```
1300    45135 LDA I * 135
1301    61135 ADD I * 135
1302    55136 LDX I * 136
1303   173401 AAX 1
1304    14606 STX ,B - 172
1305   146157 COPY SA DX
1306    50131 LDT * 131
1307   142200 LBYT
1310    54606 LDX ,B - 172
1311    50130 LDT * 130
1312     4606 STA ,B - 172
1313   142200 LBYT
1314   146156 COPY SA DT
1315    44606 LDA ,B - 172
1316   143456 SKP DT MLST SA
```

`sb(i + j) <= sa(k * 2)`, 2 and 2:

```
1337    45076 LDA I * 76
1340    61076 ADD I * 76
1341     4606 STA ,B - 172
1342    45076 LDA I * 76
1343   154401 SHA 1
1344     4607 STA ,B - 171
1345    54606 LDX ,B - 172
1346    50071 LDT * 71
1347   142200 LBYT
1350    54607 LDX ,B - 171
1351    50070 LDT * 70
1352     4606 STA ,B - 172
1353   142200 LBYT
1354   146156 COPY SA DT
1355    44606 LDA ,B - 172
1356   141456 SKP DT MGRE SA
```

`sb(i + j - 1) >< sa(k)` - the line of the chat source CHATARR, `IF inBuf(textAt + i -
1) >< myName(i - 1)` has this left side:

```
1454    45361 LDA I * - 17
1455    61361 ADD I * - 17
1456   172777 AAA - 1
1457   146157 COPY SA DX
1460    50357 LDT * - 21
1461   142200 LBYT
1462    55356 LDX I * - 22
1463    50356 LDT * - 22
1464     4606 STA ,B - 172
1465   142200 LBYT
1466   146156 COPY SA DT
1467    44606 LDA ,B - 172
1470   142065 SKP DA UEQ ST
```

## 3. A BYTES element and a value (EL5)

`sb(i) = 67`, `sb(i + j) = 70` and `sb(i) = x`: the right side needs no description.

```
1662    55171 LDX I * 171
1663    50171 LDT * 171
1664   142200 LBYT
1665   171103 SAT 103
1666   140065 SKP DA EQL ST
1707    45144 LDA I * 144
1710    61146 ADD I * 146
1711   146157 COPY SA DX
1712    50142 LDT * 142
1713   142200 LBYT
1714   171106 SAT 106
1715   140065 SKP DA EQL ST
1736    55115 LDX I * 115
1737    50115 LDT * 115
1740   142200 LBYT
1741    51117 LDT I * 117
1742   140065 SKP DA EQL ST
```

`x = sb(i)`: the data-element is loaded, lost in the `LBYT` and loaded again. `67 =
sb(i)` the same with the constant.

```
1763    45075 LDA I * 75
1764    55067 LDX I * 67
1765    50067 LDT * 67
1766   142200 LBYT
1767   146156 COPY SA DT
1770    45070 LDA I * 70
1771   140065 SKP DA EQL ST
2275   170503 SAA 103
2276    55172 LDX I * 172
2277    50172 LDT * 172
2300   142200 LBYT
2301   146156 COPY SA DT
2302   170503 SAA 103
2303   140065 SKP DA EQL ST
```

`x = sb(i + j)`: the index is described BEFORE the data-element is loaded.

```
2012    45041 LDA I * 41
2013    61043 ADD I * 43
2014     4606 STA ,B - 172
2015    45043 LDA I * 43
2016    54606 LDX ,B - 172
2017    50035 LDT * 35
2020   142200 LBYT
2021   146156 COPY SA DT
2022    45036 LDA I * 36
2023   140065 SKP DA EQL ST
```

`sb(i) < x + 1`: the value goes from A to T, and T is saved round the `LDT base`. `sb(i -
1) >< x - 4` and `sb(i + j) < x + 1` the same.

```
2112    45346 LDA I * - 32
2113   172401 AAA 1
2114   146156 COPY SA DT
2115    55336 LDX I * - 42
2116    10606 STT ,B - 172
2117    50335 LDT * - 43
2120   142200 LBYT
2121    50606 LDT ,B - 172
2122   143465 SKP DA MLST ST
2143    55310 LDX I * - 70
2144   173777 AAX - 1
2145    45313 LDA I * - 65
2146   172774 AAA - 4
2147   146156 COPY SA DT
2150    10606 STT ,B - 172
2151    50303 LDT * - 75
2152   142200 LBYT
2153    50606 LDT ,B - 172
2154   142065 SKP DA UEQ ST
2175    45256 LDA I * - 122
2176    61260 ADD I * - 120
2177     4606 STA ,B - 172
2200    45260 LDA I * - 120
2201   172401 AAA 1
2202   146156 COPY SA DT
2203    54606 LDX ,B - 172
2204    10607 STT ,B - 171
2205    50247 LDT * - 131
2206   142200 LBYT
2207    50607 LDT ,B - 171
2210   143465 SKP DA MLST ST
```

`x + 1 > sb(i + j)`: the value waits in a word, is loaded again when the index gives
way, and is taken from its word a second time behind the `LBYT`.

```
2231    45227 LDA I * - 151
2232   172401 AAA 1
2233     4606 STA ,B - 172
2234    45217 LDA I * - 161
2235    61221 ADD I * - 157
2236     4607 STA ,B - 171
2237    44606 LDA ,B - 172
2240    54607 LDX ,B - 171
2241    50213 LDT * - 165
2242   142200 LBYT
2243   146156 COPY SA DT
2244    44606 LDA ,B - 172
2245   143456 SKP DT MLST SA
```

## 4. Word elements (EL5, EL8)

`ia(i) <= ib(k)`, `ia(i + j) >= ib(k + 1)`, `ia(i - 1) = ib(k * 2)` and `ia(i - 1) >=
ib(k + 1)`:

```
2324    55144 LDX I * 144
2325    47146 LDA ,X I * 146
2326    55146 LDX I * 146
2327    53146 LDT ,X I * 146
2330   141056 SKP DT GRE SA
2351    45117 LDA I * 117
2352    61125 ADD I * 125
2353    55121 LDX I * 121
2354   173401 AAX 1
2355    14606 STX ,B - 172
2356   146157 COPY SA DX
2357    47114 LDA ,X I * 114
2360    54606 LDX ,B - 172
2361    53114 LDT ,X I * 114
2362   141065 SKP DA GRE ST
2436    55032 LDX I * 32
2437   173777 AAX - 1
2440    45034 LDA I * 34
2441   154401 SHA 1
2442     4606 STA ,B - 172
2443    47030 LDA ,X I * 30
2444    54606 LDX ,B - 172
2445    53030 LDT ,X I * 30
2446   140065 SKP DA EQL ST
2617    55251 LDX I * - 127
2620   173777 AAX - 1
2621    14606 STX ,B - 172
2622    55252 LDX I * - 126
2623   173401 AAX 1
2624    14607 STX ,B - 171
2625    54606 LDX ,B - 172
2626    47245 LDA ,X I * - 133
2627    54607 LDX ,B - 171
2630    53245 LDT ,X I * - 133
2631   141065 SKP DA GRE ST
```

A word element and a BYTES element, `ia(i + j) < sb(k + 1)` and `sb(i + j) > ia(k +
1)`:

```
2652    45216 LDA I * - 162
2653    61224 ADD I * - 154
2654    55220 LDX I * - 160
2655   173401 AAX 1
2656    14606 STX ,B - 172
2657   146157 COPY SA DX
2660    47213 LDA ,X I * - 165
2661    54606 LDX ,B - 172
2662    50207 LDT * - 171
2663     4606 STA ,B - 172
2664   142200 LBYT
2665   146156 COPY SA DT
2666    44606 LDA ,B - 172
2667   143465 SKP DA MLST ST
2716    45070 LDA I * 70
2717    61070 ADD I * 70
2720    55070 LDX I * 70
2721   173401 AAX 1
2722    14606 STX ,B - 172
2723   146157 COPY SA DX
2724    50065 LDT * 65
2725   142200 LBYT
2726    54606 LDX ,B - 172
2727    53063 LDT ,X I * 63
2730   143456 SKP DT MLST SA
```

`x < ia(k + 1)` (x is known to be in A: no load) and `x < ia(k * 2)`: the index of the
right element is described before the left operand is loaded.

```
641      1147 STZ I * 147
642     55144 LDX I * 144
643    173401 AAX 1
644     53136 LDT ,X I * 136
645    143065 SKP DA LST ST
666     45120 LDA I * 120
667    154401 SHA 1
670      4606 STA ,B - 172
671     45116 LDA I * 116
672     54606 LDX ,B - 172
673     53107 LDT ,X I * 107
674    143065 SKP DA LST ST
```

`x + 1 < ia(k * 2)`, `ia(i - 1) < x + 1` and `ia(i + j) < x + 1`:

```
743     45044 LDA I * 44
744    172401 AAA 1
745      4606 STA ,B - 172
746     45040 LDA I * 40
747    154401 SHA 1
750      4607 STA ,B - 171
751     44606 LDA ,B - 172
752     54607 LDX ,B - 171
753     53027 LDT ,X I * 27
754    143065 SKP DA LST ST
1071    55307 LDX I * - 71
1072   173777 AAX - 1
1073    45314 LDA I * - 64
1074   172401 AAA 1
1075   146156 COPY SA DT
1076    47304 LDA ,X I * - 74
1077   143065 SKP DA LST ST
1120    45260 LDA I * - 120
1121    61264 ADD I * - 114
1122     4606 STA ,B - 172
1123    45264 LDA I * - 114
1124   172401 AAA 1
1125   146156 COPY SA DT
1126    54606 LDX ,B - 172
1127    47253 LDA ,X I * - 125
1130   143065 SKP DA LST ST
```

## 5. + - * (EL6, EL8)

`sb(i) + sa(k)`, `sb(i + j - 1) + sa(k + 1)` and `sb(i - 1) + sa(k + 1)`:

```
642     55136 LDX I * 136
643     50146 LDT * 146
644    142200 LBYT
645     55141 LDX I * 141
646     50144 LDT * 144
647      4606 STA ,B - 172
650    142200 LBYT
651     60606 ADD ,B - 172
667     45111 LDA I * 111
670     61115 ADD I * 115
671    172777 AAA - 1
672     55114 LDX I * 114
673    173401 AAX 1
674     14606 STX ,B - 172
675    146157 COPY SA DX
676     50113 LDT * 113
677    142200 LBYT
700     54606 LDX ,B - 172
701     50111 LDT * 111
702      4606 STA ,B - 172
703    142200 LBYT
704     60606 ADD ,B - 172
755     55023 LDX I * 23
756    173777 AAX - 1
757     14606 STX ,B - 172
760     55026 LDX I * 26
761    173401 AAX 1
762     14607 STX ,B - 171
763     54606 LDX ,B - 172
764     50025 LDT * 25
765    142200 LBYT
766     54607 LDX ,B - 171
767     50023 LDT * 23
770      4606 STA ,B - 172
771    142200 LBYT
772     60606 ADD ,B - 172
```

`sb(i) - sa(k)` is minus the right byte plus the left one; `sb(i) * sa(k)`:

```
1167    55211 LDX I * - 167
1170    50221 LDT * - 157
1171   142200 LBYT
1172    55214 LDX I * - 164
1173    50217 LDT * - 161
1174     4606 STA ,B - 172
1175   142200 LBYT
1176   146755 COPY CM2 SA DA
1177    60606 ADD ,B - 172
1527    55111 LDX I * 111
1530    50300 LDT * - 100
1531   142200 LBYT
1532    55275 LDX I * - 103
1533    50276 LDT * - 102
1534     4606 STA ,B - 172
1535   142200 LBYT
1536   120606 MPY ,B - 172
```

`ia(i + j - 1) + ib(k + 1)`, `ia(i + j) - ib(k * 2)`, `ia(i - 1) * ib(k + 1)`:

```
2102    45357 LDA I * - 21
2103    61162 ADD I * 162
2104   172777 AAA - 1
2105    55343 LDX I * - 35
2106   173401 AAX 1
2107    14606 STX ,B - 172
2110   146157 COPY SA DX
2111    47351 LDA ,X I * - 27
2112    54606 LDX ,B - 172
2113    63146 ADD ,X I * 146
2341    45134 LDA I * 134
2342    61323 ADD I * - 55
2343     4606 STA ,B - 172
2344    45124 LDA I * 124
2345   154401 SHA 1
2346     4607 STA ,B - 171
2347    54606 LDX ,B - 172
2350    47126 LDA ,X I * 126
2351    54607 LDX ,B - 171
2352    67307 SUB ,X I * - 71
2602    55273 LDX I * - 105
2603   173777 AAX - 1
2604    14606 STX ,B - 172
2605    55263 LDX I * - 115
2606   173401 AAX 1
2607    14607 STX ,B - 171
2610    54606 LDX ,B - 172
2611    47265 LDA ,X I * - 113
2612    54607 LDX ,B - 171
2613   123070 MPY ,X I * 70
```

A constant or data-element on the left of `-`: `x - sb(i)` and `5 - sb(i)` (the left
operand is loaded, lost, and added at the end), `x - ia(k + 1)` and `x - ia(k * 2)`
(the index first):

```
2700    45016 LDA I * 16
2701    55016 LDX I * 16
2720       24 LNF 175
2720    50175 LDT * 175
2721   142200 LBYT
2722   146755 COPY CM2 SA DA
2723    61373 ADD I * - 5
2352   170405 SAA 5
2353    55127 LDX I * 127
2354    50322 LDT * - 56
2355   142200 LBYT
2356   146755 COPY CM2 SA DA
2357   172405 AAA 5
1542    55273 LDX I * - 105
1543   173401 AAX 1
1544    45274 LDA I * - 104
1545    67106 SUB ,X I * 106
1563    45252 LDA I * - 126
1564   154401 SHA 1
1565     4606 STA ,B - 172
1566    45252 LDA I * - 126
1567    54606 LDX ,B - 172
1570    67063 SUB ,X I * 63
```

On the left of `+` and `*` it changes sides - `x + ia(k * 2)`, `x * ia(k + 1)`, `x *
sb(i)`:

```
1606    45227 LDA I * - 151
1607   154401 SHA 1
1610   146157 COPY SA DX
1611    47042 LDA ,X I * 42
1612    61226 ADD I * - 152
1662    55175 LDX I * 175
1663   173401 AAX 1
1664    47367 LDA ,X I * - 11
1665   121173 MPY I * 173
2741    55356 LDX I * - 22
2742    50153 LDT * 153
2743   142200 LBYT
2744   121352 MPY I * - 26
```

A value on the left: `x + 1 - sb(i)`, `x + 1 - sb(i + j)`, `(x + 1) * sb(i - 1)`, `(x +
1) - ia(k * 2)`:

```
2762    45334 LDA I * - 44
2763   172401 AAA 1
2764    55333 LDX I * - 45
2765    50130 LDT * 130
2766     4606 STA ,B - 172
2767   142200 LBYT
2770   146755 COPY CM2 SA DA
2771    60606 ADD ,B - 172
3007    45307 LDA I * - 71
3010   172401 AAA 1
3011     4606 STA ,B - 172
3012    45305 LDA I * - 73
3013    61274 ADD I * - 104
3014     4607 STA ,B - 171
3015    44606 LDA ,B - 172
3016    54607 LDX ,B - 171
3017    50076 LDT * 76
3020   142200 LBYT
3021   146755 COPY CM2 SA DA
3022    60606 ADD ,B - 172
3040    45256 LDA I * - 122
3041   172401 AAA 1
3042    55255 LDX I * - 123
3043   173777 AAX - 1
3044    50051 LDT * 51
3045     4606 STA ,B - 172
3046   142200 LBYT
3047   120606 MPY ,B - 172
1770    45070 LDA I * 70
1771   172401 AAA 1
1772     4606 STA ,B - 172
1773    45064 LDA I * 64
1774   154401 SHA 1
1775     4607 STA ,B - 171
1776    44606 LDA ,B - 172
1777    54607 LDX ,B - 171
2000    67253 SUB ,X I * - 125
```

A value on the right. `-`: it waits in a word - `sb(i + j) - (x + 1)` (a list of
address words stands in the middle), `ia(i) - (x + 1)`:

```
3106    45211 LDA I * - 167
3107    61015 ADD I * 15
3110     4606 STA ,B - 172
3111    45205 LDA I * - 173
3112   172401 AAA 1
3113     4607 STA ,B - 171
3125       24 LNF 140
3125    54606 LDX ,B - 172
3126    50367 LDT * - 11
3127   142200 LBYT
3130    64607 SUB ,B - 171
2153    45305 LDA I * - 73
2154   172401 AAA 1
2155     4606 STA ,B - 172
2156    55306 LDX I * - 72
2157    47113 LDA ,X I * 113
2160    64606 SUB ,B - 172
```

`+` and `*`: the value stays in A and the element is the operand - `ia(i - 1) + (x +
1)`, `ia(i + j) * (x + 1)`, `sb(i) + (x + 1)`:

```
2040    55024 LDX I * 24
2041   173777 AAX - 1
2042    45016 LDA I * 16
2043   172401 AAA 1
2044    63207 ADD ,X I * - 171
2101    45363 LDA I * - 15
2102    61363 ADD I * - 15
2103     4606 STA ,B - 172
2104    45354 LDA I * - 24
2105   172401 AAA 1
2106    54606 LDX ,B - 172
2107   123163 MPY ,X I * 163
2176    45262 LDA I * - 116
2177   172401 AAA 1
2200    55264 LDX I * - 114
2201    50075 LDT * 75
2202     4606 STA ,B - 172
2203   142200 LBYT
2204    60606 ADD ,B - 172
```

## 6. / and MOD (EL6, EL8, EL9)

The left operand comes into A and is made 32 bits (`SAD SHR 20`, or `SWAP CLD SA DD`
for one that is never negative); the right one goes into T as in a relation.

`sb(i) / sa(k)`, `sb(i + j) / sa(k + 1)`, `x / ia(k + 1)`, `ia(i) / ib(k * 2)`, `(x + 1)
/ sb(i)`:

```
3146    55123 LDX I * 123
3147    50346 LDT * - 32
3150   142200 LBYT
3151   144151 SWAP CLD SA DD
3152    55120 LDX I * 120
3153    50120 LDT * 120
3154     4606 STA ,B - 172
3155   142200 LBYT
3156   146156 COPY SA DT
3157    44606 LDA ,B - 172
3160   141660 RDIV ST
3176    45073 LDA I * 73
3177    61325 ADD I * - 53
3200    55072 LDX I * 72
3201   173401 AAX 1
3202    14606 STX ,B - 172
3203   146157 COPY SA DX
3204    50311 LDT * - 67
3205   142200 LBYT
3206   144151 SWAP CLD SA DD
3207    54606 LDX ,B - 172
3210    50063 LDT * 63
3211     4606 STA ,B - 172
3212   142200 LBYT
3213   146156 COPY SA DT
3214    44606 LDA ,B - 172
3215   141660 RDIV ST
2701    55212 LDX I * - 166
2702   173401 AAX 1
2703    45201 LDA I * - 177
2704   154760 SAD SHR 20
2705    53021 LDT ,X I * 21
2706   141660 RDIV ST
3037    45070 LDA I * 70
3040   154401 SHA 1
3041     4606 STA ,B - 172
3042    55057 LDX I * 57
3043    47263 LDA ,X I * - 115
3044   154760 SAD SHR 20
3045    54606 LDX ,B - 172
3046    53062 LDT ,X I * 62
3047   141660 RDIV ST
3010    45113 LDA I * 113
3011   172401 AAA 1
3012   154760 SAD SHR 20
3013    55106 LDX I * 106
3014    50302 LDT * - 76
3015     4606 STA ,B - 172
3016   142200 LBYT
3017   146156 COPY SA DT
3020    44606 LDA ,B - 172
3021   141660 RDIV ST
```

A divisor that is worked out waits in a word: `ia(i) / (x - 60)` (x is known to be in
A), `sb(i + j) / (x - 60)`:

```
642    172704 AAA - 74
643      4606 STA ,B - 172
644     55132 LDX I * 132
645     47133 LDA ,X I * 133
646    154760 SAD SHR 20
647     50606 LDT ,B - 172
650    141660 RDIV ST
666     45110 LDA I * 110
667     61114 ADD I * 114
670      4606 STA ,B - 172
671     45114 LDA I * 114
672    172704 AAA - 74
673      4607 STA ,B - 171
674     54606 LDX ,B - 172
675     50115 LDT * 115
676    142200 LBYT
677    144151 SWAP CLD SA DD
700     50607 LDT ,B - 171
701    141660 RDIV ST
```

## 7. An operand that needs the register the other one's index stands in (EL9)

`sb(i - 1) + (sa(k) + 1)`: the right value needs X, so the left index is saved with
`STX`. `ia(i - 1) - (ib(k) + 1)` the same.

```
1044    55332 LDX I * - 46
1045   173777 AAX - 1
1046    14606 STX ,B - 172
1047    55335 LDX I * - 43
1050    50144 LDT * 144
1051   142200 LBYT
1052   172401 AAA 1
1053    54606 LDX ,B - 172
1054    50336 LDT * - 42
1055     4606 STA ,B - 172
1056   142200 LBYT
1057    60606 ADD ,B - 172
1075    55301 LDX I * - 77
1076   173777 AAX - 1
1077    14606 STX ,B - 172
1100    55304 LDX I * - 74
1101    47301 LDA ,X I * - 77
1102   172401 AAA 1
1103     4607 STA ,B - 171
1104    54606 LDX ,B - 172
1105    47273 LDA ,X I * - 105
1106    64607 SUB ,B - 171
```

`sb(i + j) + sa(k + 1) * 2`: the left index stands in A while the index of the element
inside the right value goes into X; it is saved in front of the `LDT`, when that element
is loaded.

```
1124    45252 LDA I * - 126
1125    61256 ADD I * - 122
1126    55256 LDX I * - 122
1127   173401 AAX 1
1130     4606 STA ,B - 172
1131    50063 LDT * 63
1132   142200 LBYT
1133   154401 SHA 1
1134    54606 LDX ,B - 172
1135    50255 LDT * - 123
1136     4606 STA ,B - 172
1137   142200 LBYT
1140    60606 ADD ,B - 172
```

`ia(i - 1) < ib(j) + 1` (a list of address words stands in front of its last two
lines) and `sb(i - 1) < sa(k) + 1` (the right value into T, the left index back from
its word, T saved round the `LDT base`):

```
1411    55210 LDX I * - 170
1412   173777 AAX - 1
1413    14606 STX ,B - 172
1414    55017 LDX I * 17
1415    47206 LDA ,X I * - 172
1416   172401 AAA 1
1417   146156 COPY SA DT
1420    54606 LDX ,B - 172
1437       24 LNF 176
1437    47363 LDA ,X I * - 15
1440   143065 SKP DA LST ST
1605    55032 LDX I * 32
1606   173777 AAX - 1
1607    14606 STX ,B - 172
1610    55030 LDX I * 30
1611    50030 LDT * 30
1612   142200 LBYT
1613   172401 AAA 1
1614   146156 COPY SA DT
1615    54606 LDX ,B - 172
1616    10607 STT ,B - 171
1617    50211 LDT * - 167
1620   142200 LBYT
1621    50607 LDT ,B - 171
1622   143465 SKP DA MLST ST
```

An index that is itself an element is loaded where it is used - `sb(ia(i)) =
sa(ia(k))`:

```
1522    55115 LDX I * 115
1523    57277 LDX ,X I * - 101
1524    50304 LDT * - 74
1525   142200 LBYT
1526    55112 LDX I * 112
1527    57273 LDX ,X I * - 105
1530    50111 LDT * 111
1531     4606 STA ,B - 172
1532   142200 LBYT
1533   146156 COPY SA DT
1534    44606 LDA ,B - 172
1535   140065 SKP DA EQL ST
```

## 8. Where the real compiler's result is not the manual's (ELA; BUGS.md nd100 D26)

A division or MOD whose dividend "can be had again" - a constant, a data-element, or a
value that already lies in a word - by a BYTES element: PLANC-100 F loads the dividend
again behind the `LBYT`, as it does for a relation. But the widening has made A the high
word of the dividend by then, so the division is of another number. `x / sb(i)` with 70
and 67:

```
641      1147 STZ I * 147
642    154760 SAD SHR 20
643     55135 LDX I * 135
644     50145 LDT * 145
645    142200 LBYT
646    146156 COPY SA DT
647     45140 LDA I * 140
650    141660 RDIV ST
```

`100 / sb(i)` and `x MOD sb(i - 1)`:

```
716    170544 SAA 144
717    154760 SAD SHR 20
720     55060 LDX I * 60
721     50070 LDT * 70
722    142200 LBYT
723    146156 COPY SA DT
724    170544 SAA 144
725    141660 RDIV ST
743     55035 LDX I * 35
744    173777 AAX - 1
745     45042 LDA I * 42
746    154760 SAD SHR 20
747     50042 LDT * 42
750    142200 LBYT
751    146156 COPY SA DT
752     45035 LDA I * 35
753    141660 RDIV ST
754    146115 COPY SD DA
```

The real program prints 3, 0, 33, 70, 0, 1 for `x / sb(i)`, `x / sb(i + j)`, `100 /
sb(i)`, `x MOD sb(i - 1)`, `x / sa(k + 1)` and `(x + 1) / sb(i + j)`; the quotients and
the remainder are 1, 1, 1, 4, 1, 1 (`tests/oracle100/ELA.manual`). The manual gives a
division its quotient, so ours keeps the widened A in a word like any other value -
which is what PLANC-100 F itself writes for `(x + 1) / sb(i)` in section 6 - and the
object of ELA differs for good.

## 9. A second word for an address on a list (EL6)

Found on the way, and built in `pool_first` / `pool_aim` of
`src/planc/be-nd100/emit100_regs.inc` (`byte-rules.md` 2). The word with the address of `r`
stands first in the list at 1637:

```
1635    45002 LDA I * 2
1636   124011 JMP * 11
1637        2 LR 570
1640        2 LR 564
1641        2 LR 0
1642        2 LR 0
1643        2 LR 0
1644        2 LR 565
1645        2 LR 0
1646        2 LR 0
1647       24 LNF 176
1647   154760 SAD SHR 20
```

Behind `r` that list held the words of the two calls of the `OUTPUT` in front (`5UTI4`,
`5ERET`), which used older words and were left out. 127 words on, `LDA I r` takes the
word at 1637 - and puts a second word for `r` on the list all the same, which the next
store takes:

```
2036    45201 LDA I * - 177
2045        1 LF 124016 JMP * 16
2046       20 REF 5UTI4
2047       20 REF 5ERET
2050        2 LR 566
2051        2 LR 475
2052        2 LR 456
2053        2 LR 0
2054        2 LR 0
2055        2 LR 0
2056        2 LR 0
2057        2 LR 0
2060        2 LR 570
2061        2 LR 564
2062        2 LR 514
2063       24 LNF 176
2063    55365 LDX I * - 13
2064    63175 ADD ,X I * 175
2065     5373 STA I * - 5
```

In the first count of the routine the two words left out still take their places, so
the way from 1637 to the instruction is 129 words there, and more than 127 means a new
word; the instruction is aimed with the addresses that are written, in which the old
word is in reach. Probe N100A has the same instruction 127 words behind its word in the
FIRST list of the program, where no word was left out, and no second word (1072, the
list at 1105). The same rule closes `BUGS.md` nd100 D11: `c < 3 =: p` of probe DB3 takes
the word 122 back although its list wrote a second one - nine jumps on A between them
were two words each in the first count.

## 10. Limits

- The rule is used when the right operand is an array element, or the left one is and
  the right one a value that has to be worked out. A right operand that is a constant
  or a data-element needs no description; the code is the same.
- An operand that holds a call, and a record component as an operand, go the ways they
  went before; neither was measured beside an element with a described index.
- Relations, `+`, `-`, `*`, `/` and MOD of 16-bit values. AND, OR and XOR between
  elements were not measured.
- EL7 has the same lines with parameters, locals and a BYTES parameter: the same code
  with `,B` places (it is on the gate's list; no lines of it are quoted here).
