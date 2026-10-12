# module PQ1: ND-100 code for nd100-as, written by plancc
	.text
Lv0:			# STACK
	.space 301
Lv1:			# G
	.space 1
Lv2:			# H
	.space 1
Lv3:			# CNT
	.space 1
Lr0:			# MAYFAIL
Ll2:
	copy ad1 sl dx
	jpl i Lp0
	.word 2
	lda ,b -122
	sat 5
	skp dt lst sa
	jmp Ll1
	jpl i Lp2
Ll1:
Ll0:
	lda ,b -122
	aaa 1
	jpl i Lp3
Lp0:	.word _5ENTR
Lp2:	.word _5ERET
Lp3:	.word _5LEAV
Lr1:			# QA
Ll5:
	copy ad1 sl dx
	jpl i Lp4
	.word 2
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll4
	saa 0
	jpl i Lp6
Ll4:
Ll3:
	lda i Lp7
	add Lp8
	sta i Lp9
	add Lp10
	sta i Lp7
	add Lp11
	sta i Lp9
	add Lp12
	sta i Lp7
	add Lp13
	sta i Lp9
	add Lp14
	sta i Lp7
	add Lp15
	sta i Lp9
	add Lp16
	sta i Lp7
	add Lp17
	sta i Lp9
	add Lp18
	sta i Lp7
	add Lp19
	sta i Lp9
	add Lp20
	sta i Lp7
	add Lp21
	sta i Lp9
	add Lp22
	sta i Lp7
	add Lp23
	sta i Lp9
	add Lp24
	sta i Lp7
	add Lp25
	sta i Lp9
	add Lp26
	sta i Lp7
	add Lp27
	sta i Lp9
	add Lp28
	sta i Lp7
	add Lp29
	sta i Lp9
	add Lp30
	sta i Lp7
	add Lp31
	sta i Lp9
	add Lp32
	sta i Lp7
	add Lp33
	sta i Lp9
	add Lp34
	sta i Lp7
	add Lp35
	sta i Lp9
	add Lp36
	sta i Lp7
	add Lp37
	sta i Lp9
	add Lp38
	sta i Lp7
	add Lp39
	sta i Lp9
	add Lp40
	sta i Lp7
	add Lp41
	sta i Lp9
	add Lp42
	sta i Lp7
	add Lp43
	sta i Lp9
	add Lp44
	sta i Lp7
	add Lp45
	sta i Lp9
	add Lp46
	sta i Lp7
	add Lp47
	sta i Lp9
	add Lp48
	sta i Lp7
	add Lp49
	sta i Lp9
	add Lp50
	sta i Lp7
	add Lp51
	sta i Lp9
	add Lp52
	sta i Lp7
	add Lp53
	sta i Lp9
	add Lp54
	sta i Lp7
	add Lp55
	sta i Lp9
	add Lp56
	sta i Lp7
	add Lp57
	sta i Lp9
	add Lp58
	sta i Lp7
	add Lp59
	sta i Lp9
	add Lp60
	sta i Lp7
	add Lp61
	sta i Lp9
	add Lp62
	sta i Lp7
	add Lp63
	sta i Lp9
	add Lp64
	sta i Lp7
	add Lp65
	sta i Lp9
	add Lp66
	jmp Lk1
Lp4:	.word _5ENTR
Lp6:	.word _5LEAV
Lp7:	.word Lv1
Lp8:	.word 200
Lp9:	.word Lv2
Lp10:	.word 300
Lp11:	.word 201
Lp12:	.word 301
Lp13:	.word 202
Lp14:	.word 302
Lp15:	.word 203
Lp16:	.word 303
Lp17:	.word 204
Lp18:	.word 304
Lp19:	.word 205
Lp20:	.word 305
Lp21:	.word 206
Lp22:	.word 306
Lp23:	.word 207
Lp24:	.word 307
Lp25:	.word 208
Lp26:	.word 308
Lp27:	.word 209
Lp28:	.word 309
Lp29:	.word 210
Lp30:	.word 310
Lp31:	.word 211
Lp32:	.word 311
Lp33:	.word 212
Lp34:	.word 312
Lp35:	.word 213
Lp36:	.word 313
Lp37:	.word 214
Lp38:	.word 314
Lp39:	.word 215
Lp40:	.word 315
Lp41:	.word 216
Lp42:	.word 316
Lp43:	.word 217
Lp44:	.word 317
Lp45:	.word 218
Lp46:	.word 318
Lp47:	.word 219
Lp48:	.word 319
Lp49:	.word 220
Lp50:	.word 320
Lp51:	.word 221
Lp52:	.word 321
Lp53:	.word 222
Lp54:	.word 322
Lp55:	.word 223
Lp56:	.word 323
Lp57:	.word 224
Lp58:	.word 324
Lp59:	.word 225
Lp60:	.word 325
Lp61:	.word 226
Lp62:	.word 326
Lp63:	.word 227
Lp64:	.word 327
Lp65:	.word 228
Lp66:	.word 328
Lk1:
	sta i Lp7
	add Lp67
	sta i Lp9
	add Lp68
	sta i Lp7
	add Lp69
	sta i Lp9
	add Lp70
	sta i Lp7
	add Lp71
	sta i Lp9
	add Lp72
	sta i Lp7
	add Lp73
	sta i Lp9
	add Lp74
	sta i Lp7
	add Lp75
	sta i Lp9
	add Lp76
	sta i Lp7
	jpl i Lp6
Lp67:	.word 229
Lp68:	.word 329
Lp69:	.word 230
Lp70:	.word 330
Lp71:	.word 231
Lp72:	.word 331
Lp73:	.word 232
Lp74:	.word 332
Lp75:	.word 233
Lp76:	.word 333
Lr2:			# QB
Ll8:
	copy ad1 sl dx
	jpl i Lp78
	.word 1
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll7
	jpl i Lp80
Ll7:
Ll6:
	lda i Lp81
	add Lp82
	sta i Lp83
	add Lp84
	sta i Lp81
	add Lp85
	sta i Lp83
	add Lp86
	sta i Lp81
	add Lp87
	sta i Lp83
	add Lp88
	sta i Lp81
	add Lp89
	sta i Lp83
	add Lp90
	sta i Lp81
	add Lp91
	sta i Lp83
	add Lp92
	sta i Lp81
	add Lp93
	sta i Lp83
	add Lp94
	sta i Lp81
	add Lp95
	sta i Lp83
	add Lp96
	sta i Lp81
	add Lp97
	sta i Lp83
	add Lp98
	sta i Lp81
	add Lp99
	sta i Lp83
	add Lp100
	sta i Lp81
	add Lp101
	sta i Lp83
	add Lp102
	sta i Lp81
	add Lp103
	sta i Lp83
	add Lp104
	sta i Lp81
	add Lp105
	sta i Lp83
	add Lp106
	sta i Lp81
	add Lp107
	sta i Lp83
	add Lp108
	sta i Lp81
	add Lp109
	sta i Lp83
	add Lp110
	sta i Lp81
	add Lp111
	sta i Lp83
	add Lp112
	sta i Lp81
	add Lp113
	sta i Lp83
	add Lp114
	sta i Lp81
	add Lp115
	sta i Lp83
	add Lp116
	sta i Lp81
	add Lp117
	sta i Lp83
	add Lp118
	sta i Lp81
	add Lp119
	sta i Lp83
	add Lp120
	sta i Lp81
	add Lp121
	sta i Lp83
	add Lp122
	sta i Lp81
	add Lp123
	sta i Lp83
	add Lp124
	sta i Lp81
	add Lp125
	sta i Lp83
	add Lp126
	sta i Lp81
	add Lp127
	sta i Lp83
	add Lp128
	sta i Lp81
	add Lp129
	sta i Lp83
	add Lp130
	sta i Lp81
	add Lp131
	sta i Lp83
	add Lp132
	sta i Lp81
	add Lp133
	sta i Lp83
	add Lp134
	sta i Lp81
	add Lp135
	sta i Lp83
	add Lp136
	sta i Lp81
	add Lp137
	sta i Lp83
	add Lp138
	sta i Lp81
	add Lp139
	sta i Lp83
	add Lp140
	sta i Lp81
	jmp Lk3
Lp78:	.word _5ENTR
Lp80:	.word _5LEAV
Lp81:	.word Lv1
Lp82:	.word 200
Lp83:	.word Lv2
Lp84:	.word 300
Lp85:	.word 201
Lp86:	.word 301
Lp87:	.word 202
Lp88:	.word 302
Lp89:	.word 203
Lp90:	.word 303
Lp91:	.word 204
Lp92:	.word 304
Lp93:	.word 205
Lp94:	.word 305
Lp95:	.word 206
Lp96:	.word 306
Lp97:	.word 207
Lp98:	.word 307
Lp99:	.word 208
Lp100:	.word 308
Lp101:	.word 209
Lp102:	.word 309
Lp103:	.word 210
Lp104:	.word 310
Lp105:	.word 211
Lp106:	.word 311
Lp107:	.word 212
Lp108:	.word 312
Lp109:	.word 213
Lp110:	.word 313
Lp111:	.word 214
Lp112:	.word 314
Lp113:	.word 215
Lp114:	.word 315
Lp115:	.word 216
Lp116:	.word 316
Lp117:	.word 217
Lp118:	.word 317
Lp119:	.word 218
Lp120:	.word 318
Lp121:	.word 219
Lp122:	.word 319
Lp123:	.word 220
Lp124:	.word 320
Lp125:	.word 221
Lp126:	.word 321
Lp127:	.word 222
Lp128:	.word 322
Lp129:	.word 223
Lp130:	.word 323
Lp131:	.word 224
Lp132:	.word 324
Lp133:	.word 225
Lp134:	.word 325
Lp135:	.word 226
Lp136:	.word 326
Lp137:	.word 227
Lp138:	.word 327
Lp139:	.word 228
Lp140:	.word 328
Lk3:
	add Lp141
	sta i Lp83
	add Lp142
	sta i Lp81
	add Lp143
	sta i Lp83
	add Lp144
	sta i Lp81
	add Lp145
	sta i Lp83
	add Lp146
	sta i Lp81
	add Lp147
	sta i Lp83
	add Lp148
	sta i Lp81
	add Lp149
	sta i Lp83
	add Lp150
	sta i Lp81
	lda ,b -122
	sta i Lp81
	jpl i Lp80
Lp141:	.word 229
Lp142:	.word 329
Lp143:	.word 230
Lp144:	.word 330
Lp145:	.word 231
Lp146:	.word 331
Lp147:	.word 232
Lp148:	.word 332
Lp149:	.word 233
Lp150:	.word 333
Lr3:			# QC
Ll11:
	copy ad1 sl dx
	jpl i Lp152
	.word 1
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll10
	jpl i Lp154
Ll10:
Ll9:
	lda i Lp155
	add Lp156
	sta i Lp157
	add Lp158
	sta i Lp155
	add Lp159
	sta i Lp157
	add Lp160
	sta i Lp155
	add Lp161
	sta i Lp157
	add Lp162
	sta i Lp155
	add Lp163
	sta i Lp157
	add Lp164
	sta i Lp155
	add Lp165
	sta i Lp157
	add Lp166
	sta i Lp155
	add Lp167
	sta i Lp157
	add Lp168
	sta i Lp155
	add Lp169
	sta i Lp157
	add Lp170
	sta i Lp155
	add Lp171
	sta i Lp157
	add Lp172
	sta i Lp155
	add Lp173
	sta i Lp157
	add Lp174
	sta i Lp155
	add Lp175
	sta i Lp157
	add Lp176
	sta i Lp155
	add Lp177
	sta i Lp157
	add Lp178
	sta i Lp155
	add Lp179
	sta i Lp157
	add Lp180
	sta i Lp155
	add Lp181
	sta i Lp157
	add Lp182
	sta i Lp155
	add Lp183
	sta i Lp157
	add Lp184
	sta i Lp155
	add Lp185
	sta i Lp157
	add Lp186
	sta i Lp155
	add Lp187
	sta i Lp157
	add Lp188
	sta i Lp155
	add Lp189
	sta i Lp157
	add Lp190
	sta i Lp155
	add Lp191
	sta i Lp157
	add Lp192
	sta i Lp155
	add Lp193
	sta i Lp157
	add Lp194
	sta i Lp155
	add Lp195
	sta i Lp157
	add Lp196
	sta i Lp155
	add Lp197
	sta i Lp157
	add Lp198
	sta i Lp155
	add Lp199
	sta i Lp157
	add Lp200
	sta i Lp155
	add Lp201
	sta i Lp157
	add Lp202
	sta i Lp155
	add Lp203
	sta i Lp157
	add Lp204
	sta i Lp155
	add Lp205
	sta i Lp157
	add Lp206
	sta i Lp155
	add Lp207
	sta i Lp157
	add Lp208
	sta i Lp155
	add Lp209
	sta i Lp157
	add Lp210
	sta i Lp155
	add Lp211
	sta i Lp157
	add Lp212
	sta i Lp155
	add Lp213
	sta i Lp157
	add Lp214
	sta i Lp155
	jmp Lk5
Lp152:	.word _5ENTR
Lp154:	.word _5LEAV
Lp155:	.word Lv1
Lp156:	.word 200
Lp157:	.word Lv2
Lp158:	.word 300
Lp159:	.word 201
Lp160:	.word 301
Lp161:	.word 202
Lp162:	.word 302
Lp163:	.word 203
Lp164:	.word 303
Lp165:	.word 204
Lp166:	.word 304
Lp167:	.word 205
Lp168:	.word 305
Lp169:	.word 206
Lp170:	.word 306
Lp171:	.word 207
Lp172:	.word 307
Lp173:	.word 208
Lp174:	.word 308
Lp175:	.word 209
Lp176:	.word 309
Lp177:	.word 210
Lp178:	.word 310
Lp179:	.word 211
Lp180:	.word 311
Lp181:	.word 212
Lp182:	.word 312
Lp183:	.word 213
Lp184:	.word 313
Lp185:	.word 214
Lp186:	.word 314
Lp187:	.word 215
Lp188:	.word 315
Lp189:	.word 216
Lp190:	.word 316
Lp191:	.word 217
Lp192:	.word 317
Lp193:	.word 218
Lp194:	.word 318
Lp195:	.word 219
Lp196:	.word 319
Lp197:	.word 220
Lp198:	.word 320
Lp199:	.word 221
Lp200:	.word 321
Lp201:	.word 222
Lp202:	.word 322
Lp203:	.word 223
Lp204:	.word 323
Lp205:	.word 224
Lp206:	.word 324
Lp207:	.word 225
Lp208:	.word 325
Lp209:	.word 226
Lp210:	.word 326
Lp211:	.word 227
Lp212:	.word 327
Lp213:	.word 228
Lp214:	.word 328
Lk5:
	add Lp215
	sta i Lp157
	add Lp216
	sta i Lp155
	add Lp217
	sta i Lp157
	add Lp218
	sta i Lp155
	add Lp219
	sta i Lp157
	add Lp220
	sta i Lp155
	add Lp221
	sta i Lp157
	add Lp222
	sta i Lp155
	add Lp223
	sta i Lp157
	add Lp224
	sta i Lp155
	jpl i Lp154
Lp215:	.word 229
Lp216:	.word 329
Lp217:	.word 230
Lp218:	.word 330
Lp219:	.word 231
Lp220:	.word 331
Lp221:	.word 232
Lp222:	.word 332
Lp223:	.word 233
Lp224:	.word 333
Lr4:			# QD
Ll16:
	copy ad1 sl dx
	jpl i Lp226
	.word 3
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll13
	saa 0
	jpl i Lp228
Ll13:
Ll12:
	lda i Lp229
	add Lp230
	sta i Lp231
	add Lp232
	sta i Lp229
	add Lp233
	sta i Lp231
	add Lp234
	sta i Lp229
	add Lp235
	sta i Lp231
	add Lp236
	sta i Lp229
	add Lp237
	sta i Lp231
	add Lp238
	sta i Lp229
	add Lp239
	sta i Lp231
	add Lp240
	sta i Lp229
	add Lp241
	sta i Lp231
	add Lp242
	sta i Lp229
	add Lp243
	sta i Lp231
	add Lp244
	sta i Lp229
	add Lp245
	sta i Lp231
	add Lp246
	sta i Lp229
	add Lp247
	sta i Lp231
	add Lp248
	sta i Lp229
	add Lp249
	sta i Lp231
	add Lp250
	sta i Lp229
	add Lp251
	sta i Lp231
	add Lp252
	sta i Lp229
	add Lp253
	sta i Lp231
	add Lp254
	sta i Lp229
	add Lp255
	sta i Lp231
	add Lp256
	sta i Lp229
	add Lp257
	sta i Lp231
	add Lp258
	sta i Lp229
	add Lp259
	sta i Lp231
	add Lp260
	sta i Lp229
	add Lp261
	sta i Lp231
	add Lp262
	sta i Lp229
	add Lp263
	sta i Lp231
	add Lp264
	sta i Lp229
	add Lp265
	sta i Lp231
	add Lp266
	sta i Lp229
	add Lp267
	sta i Lp231
	add Lp268
	sta i Lp229
	add Lp269
	sta i Lp231
	add Lp270
	sta i Lp229
	add Lp271
	sta i Lp231
	add Lp272
	sta i Lp229
	add Lp273
	sta i Lp231
	add Lp274
	sta i Lp229
	add Lp275
	sta i Lp231
	add Lp276
	sta i Lp229
	add Lp277
	sta i Lp231
	add Lp278
	sta i Lp229
	add Lp279
	sta i Lp231
	add Lp280
	sta i Lp229
	add Lp281
	sta i Lp231
	add Lp282
	sta i Lp229
	add Lp283
	sta i Lp231
	add Lp284
	sta i Lp229
	add Lp285
	sta i Lp231
	add Lp286
	sta i Lp229
	add Lp287
	sta i Lp231
	add Lp288
	jmp Lk7
Lp226:	.word _5ENTR
Lp228:	.word _5LEAV
Lp229:	.word Lv1
Lp230:	.word 200
Lp231:	.word Lv2
Lp232:	.word 300
Lp233:	.word 201
Lp234:	.word 301
Lp235:	.word 202
Lp236:	.word 302
Lp237:	.word 203
Lp238:	.word 303
Lp239:	.word 204
Lp240:	.word 304
Lp241:	.word 205
Lp242:	.word 305
Lp243:	.word 206
Lp244:	.word 306
Lp245:	.word 207
Lp246:	.word 307
Lp247:	.word 208
Lp248:	.word 308
Lp249:	.word 209
Lp250:	.word 309
Lp251:	.word 210
Lp252:	.word 310
Lp253:	.word 211
Lp254:	.word 311
Lp255:	.word 212
Lp256:	.word 312
Lp257:	.word 213
Lp258:	.word 313
Lp259:	.word 214
Lp260:	.word 314
Lp261:	.word 215
Lp262:	.word 315
Lp263:	.word 216
Lp264:	.word 316
Lp265:	.word 217
Lp266:	.word 317
Lp267:	.word 218
Lp268:	.word 318
Lp269:	.word 219
Lp270:	.word 319
Lp271:	.word 220
Lp272:	.word 320
Lp273:	.word 221
Lp274:	.word 321
Lp275:	.word 222
Lp276:	.word 322
Lp277:	.word 223
Lp278:	.word 323
Lp279:	.word 224
Lp280:	.word 324
Lp281:	.word 225
Lp282:	.word 325
Lp283:	.word 226
Lp284:	.word 326
Lp285:	.word 227
Lp286:	.word 327
Lp287:	.word 228
Lp288:	.word 328
Lk7:
	sta i Lp229
	add Lp289
	sta i Lp231
	add Lp290
	sta i Lp229
	add Lp291
	sta i Lp231
	add Lp292
	sta i Lp229
	add Lp293
	sta i Lp231
	add Lp294
	sta i Lp229
	add Lp295
	sta i Lp231
	add Lp296
	sta i Lp229
	add Lp297
	sta i Lp231
	add Lp298
	sta i Lp229
	jmp Ll14
Ll15:
	copy sl dx
	stx ,b -120
	sta ,b -123
	lda i Lp300
	aaa 1
	sta i Lp300
	jmp i ,b -120
Ll14:
	lda ,b -122
	ldx ,b -126
	sta ,x 6
	jpl i Lp301
	jpl Ll15
	sta i Lp229
	jpl i Lp228
Lp289:	.word 229
Lp290:	.word 329
Lp291:	.word 230
Lp292:	.word 330
Lp293:	.word 231
Lp294:	.word 331
Lp295:	.word 232
Lp296:	.word 332
Lp297:	.word 233
Lp298:	.word 333
Lp300:	.word Lv3
Lp301:	.word Lr0
Lr5:			# QE
Ll21:
	copy ad1 sl dx
	jpl i Lp303
	.word 2
	lda ,b -122
	sat 1
	skp da lst st
	jmp Ll18
	saa 0
	jpl i Lp305
Ll18:
Ll17:
	lda i Lp306
	add Lp307
	sta i Lp308
	add Lp309
	sta i Lp306
	add Lp310
	sta i Lp308
	add Lp311
	sta i Lp306
	add Lp312
	sta i Lp308
	add Lp313
	sta i Lp306
	add Lp314
	sta i Lp308
	add Lp315
	sta i Lp306
	add Lp316
	sta i Lp308
	add Lp317
	sta i Lp306
	add Lp318
	sta i Lp308
	add Lp319
	sta i Lp306
	add Lp320
	sta i Lp308
	add Lp321
	sta i Lp306
	add Lp322
	sta i Lp308
	add Lp323
	sta i Lp306
	add Lp324
	sta i Lp308
	add Lp325
	sta i Lp306
	add Lp326
	sta i Lp308
	add Lp327
	sta i Lp306
	add Lp328
	sta i Lp308
	add Lp329
	sta i Lp306
	add Lp330
	sta i Lp308
	add Lp331
	sta i Lp306
	add Lp332
	sta i Lp308
	add Lp333
	sta i Lp306
	add Lp334
	sta i Lp308
	add Lp335
	sta i Lp306
	add Lp336
	sta i Lp308
	add Lp337
	sta i Lp306
	add Lp338
	sta i Lp308
	add Lp339
	sta i Lp306
	add Lp340
	sta i Lp308
	add Lp341
	sta i Lp306
	add Lp342
	sta i Lp308
	add Lp343
	sta i Lp306
	add Lp344
	sta i Lp308
	add Lp345
	sta i Lp306
	add Lp346
	sta i Lp308
	add Lp347
	sta i Lp306
	add Lp348
	sta i Lp308
	add Lp349
	sta i Lp306
	add Lp350
	sta i Lp308
	add Lp351
	sta i Lp306
	add Lp352
	sta i Lp308
	add Lp353
	sta i Lp306
	add Lp354
	sta i Lp308
	add Lp355
	sta i Lp306
	add Lp356
	sta i Lp308
	add Lp357
	sta i Lp306
	add Lp358
	sta i Lp308
	add Lp359
	sta i Lp306
	add Lp360
	sta i Lp308
	add Lp361
	sta i Lp306
	add Lp362
	sta i Lp308
	add Lp363
	sta i Lp306
	add Lp364
	sta i Lp308
	add Lp365
	jmp Lk9
Lp303:	.word _5ENTR
Lp305:	.word _5LEAV
Lp306:	.word Lv1
Lp307:	.word 200
Lp308:	.word Lv2
Lp309:	.word 300
Lp310:	.word 201
Lp311:	.word 301
Lp312:	.word 202
Lp313:	.word 302
Lp314:	.word 203
Lp315:	.word 303
Lp316:	.word 204
Lp317:	.word 304
Lp318:	.word 205
Lp319:	.word 305
Lp320:	.word 206
Lp321:	.word 306
Lp322:	.word 207
Lp323:	.word 307
Lp324:	.word 208
Lp325:	.word 308
Lp326:	.word 209
Lp327:	.word 309
Lp328:	.word 210
Lp329:	.word 310
Lp330:	.word 211
Lp331:	.word 311
Lp332:	.word 212
Lp333:	.word 312
Lp334:	.word 213
Lp335:	.word 313
Lp336:	.word 214
Lp337:	.word 314
Lp338:	.word 215
Lp339:	.word 315
Lp340:	.word 216
Lp341:	.word 316
Lp342:	.word 217
Lp343:	.word 317
Lp344:	.word 218
Lp345:	.word 318
Lp346:	.word 219
Lp347:	.word 319
Lp348:	.word 220
Lp349:	.word 320
Lp350:	.word 221
Lp351:	.word 321
Lp352:	.word 222
Lp353:	.word 322
Lp354:	.word 223
Lp355:	.word 323
Lp356:	.word 224
Lp357:	.word 324
Lp358:	.word 225
Lp359:	.word 325
Lp360:	.word 226
Lp361:	.word 326
Lp362:	.word 227
Lp363:	.word 327
Lp364:	.word 228
Lp365:	.word 328
Lk9:
	sta i Lp306
	add Lp366
	sta i Lp308
	add Lp367
	sta i Lp306
	add Lp368
	sta i Lp308
	add Lp369
	sta i Lp306
	add Lp370
	sta i Lp308
	add Lp371
	sta i Lp306
	add Lp372
	sta i Lp308
	add Lp373
	sta i Lp306
	add Lp374
	sta i Lp308
	add Lp375
	sta i Lp306
	lda ,b -122
	sat 5
	skp dt lst sa
	jmp Ll20
	stz i Lp306
Ll20:
Ll19:
	lda i Lp306
	jpl i Lp305
Lp366:	.word 229
Lp367:	.word 329
Lp368:	.word 230
Lp369:	.word 330
Lp370:	.word 231
Lp371:	.word 331
Lp372:	.word 232
Lp373:	.word 332
Lp374:	.word 233
Lp375:	.word 333
	.space 8
	.globl _MAIN
	.stabs "_MAIN",0x2a,0,0,0
_MAIN:
	sax 0
	jpl i Lp378
	.word 0
	.word Lv0
	.word 301
	.word 0
	.word 0
	saa 1
	sta i Lp379
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp380
	jpl i Lp381
	sta i Lp382
	saa 1
	ldx ,b -126
	sta ,x 6
	jpl i Lp383
	jpl i Lp381
	sta i Lp382
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp384
	stf ,x 7
	lda i Lp382
	.word 0154760
	std ,x 10
	jpl i Lp385
	jpl i Lp381
	saa 2
	ldx ,b -126
	sta ,x 6
	jpl i Lp386
	jpl i Lp381
	saa 3
	ldx ,b -126
	sta ,x 6
	jpl i Lp387
	jpl i Lp381
	saa 9
	ldx ,b -126
	sta ,x 6
	jpl i Lp388
	jpl i Lp381
	sta i Lp382
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp389
	stf ,x 7
	lda i Lp382
	.word 0154760
	std ,x 10
	jpl i Lp385
	jpl i Lp381
	saa 1
	ldx ,b -126
	sta ,x 6
	saa 1
	swap cld sa dd
	ldt Lp390
	stf ,x 7
	lda i Lp391
	.word 0154760
	std ,x 10
	jpl i Lp385
	jpl i Lp381
	jpl i Lp392
Lp378:	.word _5INIT
Lp379:	.word Lv1
Lp380:	.word Lr5
Lp381:	.word _5ERET
Lp382:	.word Lv2
Lp383:	.word Lr1
Lp384:	.word Lt0
Lp385:	.word _5UTI4
Lp386:	.word Lr2
Lp387:	.word Lr3
Lp388:	.word Lr4
Lp389:	.word Lt1
Lp390:	.word Lt2
Lp391:	.word Lv3
Lp392:	.word _5QUIT
Lt0:
	.word 0x4937
Lt1:
	.word 0x4937
Lt2:
	.word 0x4937
