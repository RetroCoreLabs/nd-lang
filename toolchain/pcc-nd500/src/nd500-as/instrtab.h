/* Instruction Table Initialisation */


 { ":=",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[0],
   1,
   &oprnd_tab[0],
   NULL
 },

 { "b:=",
   0,
   011,
   &code_tab[6],
   1,
   &oprnd_tab[1],
   NULL
 },

 { "r:=",
   0,
   011,
   &code_tab[7],
   1,
   &oprnd_tab[2],
   NULL
 },

 { "=:",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[8],
   1,
   &oprnd_tab[3],
   NULL
 },

 { "b=:",
   0,
   011,
   &code_tab[14],
   1,
   &oprnd_tab[4],
   NULL
 },

 { "r=:",
   0,
   011,
   &code_tab[15],
   1,
   &oprnd_tab[5],
   NULL
 },

 { "move",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[16],
   2,
   &oprnd_tab[6],
   NULL
 },

 { "swap",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[22],
   2,
   &oprnd_tab[8],
   NULL
 },

 { "comp",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[28],
   1,
   &oprnd_tab[10],
   NULL
 },

 { "comp2",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[34],
   2,
   &oprnd_tab[11],
   NULL
 },

 { "test",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[40],
   1,
   &oprnd_tab[13],
   NULL
 },

 { "neg",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[46],
   0,
   NULL,
   NULL
 },

 { "inv",
   D_BI + D_BY + D_H + D_W + R_N,
   014,
   &code_tab[51],
   0,
   NULL,
   NULL
 },

 { "invc",
   D_W + R_N,
   011,
   &code_tab[55],
   0,
   NULL,
   NULL
 },

 { "abs",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[56],
   0,
   NULL,
   NULL
 },

 { "clr",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[61],
   0,
   NULL,
   NULL
 },

 { "stz",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[67],
   1,
   &oprnd_tab[14],
   NULL
 },

 { "set1",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[73],
   1,
   &oprnd_tab[15],
   NULL
 },

 { "incr",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[79],
   1,
   &oprnd_tab[16],
   NULL
 },

 { "decr",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[84],
   1,
   &oprnd_tab[17],
   NULL
 },

 { "and",
   D_BI + D_BY + D_H + D_W + R_N,
   014,
   &code_tab[89],
   1,
   &oprnd_tab[18],
   NULL
 },

 { "or",
   D_BI + D_BY + D_H + D_W + R_N,
   014,
   &code_tab[93],
   1,
   &oprnd_tab[19],
   NULL
 },

 { "xor",
   D_BI + D_BY + D_H + D_W + R_N,
   014,
   &code_tab[97],
   1,
   &oprnd_tab[20],
   NULL
 },

 { "shl",
   D_BY + D_H + D_W,
   013,
   &code_tab[101],
   2,
   &oprnd_tab[21],
   NULL
 },

 { "sha",
   D_BY + D_H + D_W,
   013,
   &code_tab[104],
   2,
   &oprnd_tab[23],
   NULL
 },

 { "shr",
   D_BY + D_H + D_W,
   013,
   &code_tab[107],
   2,
   &oprnd_tab[25],
   NULL
 },

 { "getbi",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[110],
   2,
   &oprnd_tab[27],
   NULL
 },

 { "putbi",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[113],
   2,
   &oprnd_tab[29],
   NULL
 },

 { "clebi",
   D_BY + D_H + D_W,
   013,
   &code_tab[116],
   2,
   &oprnd_tab[31],
   NULL
 },

 { "setbi",
   D_BY + D_H + D_W,
   013,
   &code_tab[119],
   2,
   &oprnd_tab[33],
   NULL
 },

 { "getbf",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[122],
   3,
   &oprnd_tab[35],
   NULL
 },

 { "putbf",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[125],
   3,
   &oprnd_tab[38],
   NULL
 },

 { "rem",
   D_F + D_D + R_N,
   012,
   &code_tab[128],
   3,
   &oprnd_tab[41],
   NULL
 },

 { "int",
   D_F + D_D + R_N,
   012,
   &code_tab[130],
   1,
   &oprnd_tab[44],
   NULL
 },

 { "intr",
   D_F + D_D + R_N,
   012,
   &code_tab[132],
   1,
   &oprnd_tab[45],
   NULL
 },

 { "+",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[134],
   1,
   &oprnd_tab[46],
   NULL
 },

 { "-",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[139],
   1,
   &oprnd_tab[47],
   NULL
 },

 { "*",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[144],
   1,
   &oprnd_tab[48],
   NULL
 },

 { "/",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[149],
   1,
   &oprnd_tab[49],
   NULL
 },

 { "add2",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[154],
   2,
   &oprnd_tab[50],
   NULL
 },

 { "sub2",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[159],
   2,
   &oprnd_tab[52],
   NULL
 },

 { "mul2",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[164],
   2,
   &oprnd_tab[54],
   NULL
 },

 { "div2",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[169],
   2,
   &oprnd_tab[56],
   NULL
 },

 { "add3",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[174],
   3,
   &oprnd_tab[58],
   NULL
 },

 { "sub3",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[179],
   3,
   &oprnd_tab[61],
   NULL
 },

 { "mul3",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[184],
   3,
   &oprnd_tab[64],
   NULL
 },

 { "div3",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[189],
   3,
   &oprnd_tab[67],
   NULL
 },

 { "mul4",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[194],
   3,
   &oprnd_tab[70],
   NULL
 },

 { "div4",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[197],
   3,
   &oprnd_tab[73],
   NULL
 },

 { "umul",
   D_W + R_N,
   011,
   &code_tab[200],
   3,
   &oprnd_tab[76],
   NULL
 },

 { "udiv",
   D_W + R_N,
   011,
   &code_tab[201],
   3,
   &oprnd_tab[79],
   NULL
 },

 { "addc",
   D_W + R_N,
   011,
   &code_tab[202],
   1,
   &oprnd_tab[82],
   NULL
 },

 { "subc",
   D_W + R_N,
   011,
   &code_tab[203],
   1,
   &oprnd_tab[83],
   NULL
 },

 { "mulad",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[204],
   2,
   &oprnd_tab[84],
   NULL
 },

 { "psum",
   D_BY + D_H + D_W + D_F + D_D + R_N,
   015,
   &code_tab[209],
   2,
   &oprnd_tab[86],
   NULL
 },

 { "axi",
   D_F + D_D + R_N,
   012,
   &code_tab[214],
   2,
   &oprnd_tab[88],
   NULL
 },

 { "ixi",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[216],
   2,
   &oprnd_tab[90],
   NULL
 },

 { "poly",
   D_F + D_D + R_N,
   012,
   &code_tab[219],
   3,
   &oprnd_tab[92],
   NULL
 },

 { "sqrt",
   D_F + D_D + R_N,
   012,
   &code_tab[221],
   1,
   &oprnd_tab[95],
   NULL
 },

 { "sin",
   D_F + D_D + R_N,
   012,
   &code_tab[223],
   1,
   &oprnd_tab[96],
   NULL
 },

 { "asin",
   D_F + D_D + R_N,
   012,
   &code_tab[225],
   1,
   &oprnd_tab[97],
   NULL
 },

 { "cos",
   D_F + D_D + R_N,
   012,
   &code_tab[227],
   1,
   &oprnd_tab[98],
   NULL
 },

 { "acos",
   D_F + D_D + R_N,
   012,
   &code_tab[229],
   1,
   &oprnd_tab[99],
   NULL
 },

 { "tan",
   D_F + D_D + R_N,
   012,
   &code_tab[231],
   1,
   &oprnd_tab[100],
   NULL
 },

 { "atan",
   D_F + D_D + R_N,
   012,
   &code_tab[233],
   1,
   &oprnd_tab[101],
   NULL
 },

 { "atan2",
   D_F + D_D + R_N,
   012,
   &code_tab[235],
   2,
   &oprnd_tab[102],
   NULL
 },

 { "exp",
   D_F + D_D + R_N,
   012,
   &code_tab[237],
   1,
   &oprnd_tab[104],
   NULL
 },

 { "alog",
   D_F + D_D + R_N,
   012,
   &code_tab[239],
   1,
   &oprnd_tab[105],
   NULL
 },

 { "alog2",
   D_F + D_D + R_N,
   012,
   &code_tab[241],
   1,
   &oprnd_tab[106],
   NULL
 },

 { "alog10",
   D_F + D_D + R_N,
   012,
   &code_tab[243],
   1,
   &oprnd_tab[107],
   NULL
 },

 { "go",
   0,
   031,
   &code_tab[245],
   1,
   &oprnd_tab[108],
   NULL
 },

 { "jumpg",
   0,
   011,
   &code_tab[248],
   1,
   &oprnd_tab[109],
   NULL
 },

 { "if=go",
   0,
   021,
   &code_tab[249],
   1,
   &oprnd_tab[110],
   NULL
 },

 { "if><go",
   0,
   021,
   &code_tab[251],
   1,
   &oprnd_tab[111],
   NULL
 },

 { "if>go",
   0,
   021,
   &code_tab[253],
   1,
   &oprnd_tab[112],
   NULL
 },

 { "if<go",
   0,
   021,
   &code_tab[255],
   1,
   &oprnd_tab[113],
   NULL
 },

 { "if>=go",
   0,
   021,
   &code_tab[257],
   1,
   &oprnd_tab[114],
   NULL
 },

 { "if<=go",
   0,
   021,
   &code_tab[259],
   1,
   &oprnd_tab[115],
   NULL
 },

 { "ifkgo",
   0,
   021,
   &code_tab[261],
   1,
   &oprnd_tab[116],
   NULL
 },

 { "if-kgo",
   0,
   021,
   &code_tab[263],
   1,
   &oprnd_tab[117],
   NULL
 },

 { "if>>go",
   0,
   021,
   &code_tab[265],
   1,
   &oprnd_tab[118],
   NULL
 },

 { "if>>=go",
   0,
   021,
   &code_tab[267],
   1,
   &oprnd_tab[119],
   NULL
 },

 { "if<<go",
   0,
   021,
   &code_tab[269],
   1,
   &oprnd_tab[120],
   NULL
 },

 { "if<<=go",
   0,
   021,
   &code_tab[271],
   1,
   &oprnd_tab[121],
   NULL
 },

 { "ifstgo",
   0,
   021,
   &code_tab[273],
   2,
   &oprnd_tab[122],
   NULL
 },

 { "if-stgo",
   0,
   021,
   &code_tab[275],
   2,
   &oprnd_tab[124],
   NULL
 },

 { "loopi",
   D_BY + D_H + D_W + D_F + D_D,
   025,
   &code_tab[277],
   3,
   &oprnd_tab[126],
   NULL
 },

 { "loopd",
   D_BY + D_H + D_W + D_F + D_D,
   025,
   &code_tab[287],
   3,
   &oprnd_tab[129],
   NULL
 },

 { "loop",
   D_BY + D_H + D_W + D_F + D_D,
   025,
   &code_tab[297],
   4,
   &oprnd_tab[132],
   NULL
 },

 { "callg",
   0,
   011,
   &code_tab[307],
   3,
   &oprnd_tab[136],
   NULL
 },

 { "call",
   0,
   011,
   &code_tab[308],
   3,
   &oprnd_tab[139],
   NULL
 },

 { "init",
   0,
   011,
   &code_tab[309],
   3,
   &oprnd_tab[142],
   NULL
 },

 { "entm",
   0,
   011,
   &code_tab[310],
   3,
   &oprnd_tab[145],
   NULL
 },

 { "entd",
   0,
   011,
   &code_tab[311],
   0,
   NULL,
   NULL
 },

 { "ents",
   0,
   011,
   &code_tab[312],
   1,
   &oprnd_tab[148],
   NULL
 },

 { "entsn",
   0,
   011,
   &code_tab[313],
   2,
   &oprnd_tab[149],
   NULL
 },

 { "entf",
   0,
   011,
   &code_tab[314],
   1,
   &oprnd_tab[151],
   NULL
 },

 { "entfn",
   0,
   011,
   &code_tab[315],
   2,
   &oprnd_tab[152],
   NULL
 },

 { "entt",
   0,
   011,
   &code_tab[316],
   2,
   &oprnd_tab[154],
   NULL
 },

 { "entb",
   0,
   011,
   &code_tab[317],
   1,
   &oprnd_tab[156],
   NULL
 },

 { "ret",
   0,
   011,
   &code_tab[318],
   0,
   NULL,
   NULL
 },

 { "retk",
   0,
   011,
   &code_tab[319],
   0,
   NULL,
   NULL
 },

 { "retd",
   0,
   011,
   &code_tab[320],
   0,
   NULL,
   NULL
 },

 { "rett",
   0,
   011,
   &code_tab[321],
   0,
   NULL,
   NULL
 },

 { "ifkret",
   0,
   011,
   &code_tab[322],
   0,
   NULL,
   NULL
 },

 { "retb",
   0,
   011,
   &code_tab[323],
   0,
   NULL,
   NULL
 },

 { "retbk",
   0,
   011,
   &code_tab[324],
   0,
   NULL,
   NULL
 },

 { "smove",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[325],
   2,
   &oprnd_tab[157],
   NULL
 },

 { "smvwh",
   D_BY,
   011,
   &code_tab[331],
   4,
   &oprnd_tab[159],
   NULL
 },

 { "smvun",
   D_BY,
   011,
   &code_tab[332],
   4,
   &oprnd_tab[163],
   NULL
 },

 { "smvtr",
   D_BY,
   011,
   &code_tab[333],
   3,
   &oprnd_tab[167],
   NULL
 },

 { "smvtu",
   D_BY,
   011,
   &code_tab[334],
   3,
   &oprnd_tab[170],
   NULL
 },

 { "smovn",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[335],
   3,
   &oprnd_tab[173],
   NULL
 },

 { "sfill",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[341],
   1,
   &oprnd_tab[176],
   NULL
 },

 { "sfilln",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[347],
   2,
   &oprnd_tab[177],
   NULL
 },

 { "scomp",
   D_BY,
   011,
   &code_tab[353],
   2,
   &oprnd_tab[179],
   NULL
 },

 { "scotr",
   D_BY,
   011,
   &code_tab[354],
   3,
   &oprnd_tab[181],
   NULL
 },

 { "scopa",
   D_BY,
   011,
   &code_tab[355],
   3,
   &oprnd_tab[184],
   NULL
 },

 { "scopt",
   D_BY,
   011,
   &code_tab[356],
   4,
   &oprnd_tab[187],
   NULL
 },

 { "sskip",
   D_BY,
   011,
   &code_tab[357],
   2,
   &oprnd_tab[191],
   NULL
 },

 { "sloca",
   D_BI + D_BY,
   012,
   &code_tab[358],
   2,
   &oprnd_tab[193],
   NULL
 },

 { "sscan",
   D_BY,
   011,
   &code_tab[360],
   3,
   &oprnd_tab[195],
   NULL
 },

 { "sspan",
   D_BY,
   011,
   &code_tab[361],
   3,
   &oprnd_tab[198],
   NULL
 },

 { "smatch",
   D_BY,
   011,
   &code_tab[362],
   2,
   &oprnd_tab[201],
   NULL
 },

 { "sspar",
   D_BY,
   011,
   &code_tab[363],
   2,
   &oprnd_tab[203],
   NULL
 },

 { "schpar",
   D_BY,
   011,
   &code_tab[364],
   2,
   &oprnd_tab[205],
   NULL
 },

 { "bmove",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[365],
   3,
   &oprnd_tab[207],
   NULL
 },

 { "biconv",
   D_BY + D_H + D_W + D_F + D_D,
   015,
   &code_tab[370],
   2,
   &oprnd_tab[210],
   NULL
 },

 { "byconv",
   D_BI + D_H + D_W + D_F + D_D,
   015,
   &code_tab[375],
   2,
   &oprnd_tab[212],
   NULL
 },

 { "hconv",
   D_BI + D_BY + D_W + D_F + D_D,
   015,
   &code_tab[380],
   2,
   &oprnd_tab[214],
   NULL
 },

 { "wconv",
   D_BI + D_BY + D_H + D_F + D_D,
   015,
   &code_tab[385],
   2,
   &oprnd_tab[216],
   NULL
 },

 { "fconv",
   D_BI + D_BY + D_H + D_W + D_D,
   015,
   &code_tab[390],
   2,
   &oprnd_tab[218],
   NULL
 },

 { "dconv",
   D_BI + D_BY + D_H + D_W + D_F,
   015,
   &code_tab[395],
   2,
   &oprnd_tab[220],
   NULL
 },

 { "byconr",
   D_F + D_D,
   012,
   &code_tab[400],
   2,
   &oprnd_tab[222],
   NULL
 },

 { "hconr",
   D_F + D_D,
   012,
   &code_tab[402],
   2,
   &oprnd_tab[224],
   NULL
 },

 { "wconr",
   D_F + D_D,
   012,
   &code_tab[404],
   2,
   &oprnd_tab[226],
   NULL
 },

 { "fconr",
   D_W + D_D,
   012,
   &code_tab[406],
   2,
   &oprnd_tab[228],
   NULL
 },

 { "laddr",
   D_BI + D_BY + D_H + D_W + D_F + D_D + R_N,
   016,
   &code_tab[408],
   1,
   &oprnd_tab[230],
   NULL
 },

 { "rladdr",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[414],
   1,
   &oprnd_tab[231],
   NULL
 },

 { "bladdr",
   D_BI + D_BY + D_H + D_W + D_F + D_D,
   016,
   &code_tab[420],
   1,
   &oprnd_tab[232],
   NULL
 },

 { "chain",
   D_W + R_N,
   011,
   &code_tab[426],
   3,
   &oprnd_tab[233],
   NULL
 },

 { "lind",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[427],
   3,
   &oprnd_tab[236],
   NULL
 },

 { "cind",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[430],
   3,
   &oprnd_tab[239],
   NULL
 },

 { "noop",
   0,
   011,
   &code_tab[433],
   0,
   NULL,
   NULL
 },

 { "setk",
   0,
   011,
   &code_tab[434],
   0,
   NULL,
   NULL
 },

 { "clrk",
   0,
   011,
   &code_tab[435],
   0,
   NULL,
   NULL
 },

 { "getb",
   D_W + R_N,
   011,
   &code_tab[436],
   1,
   &oprnd_tab[242],
   NULL
 },

 { "freeb",
   0,
   011,
   &code_tab[437],
   2,
   &oprnd_tab[243],
   NULL
 },

 { "solo",
   0,
   011,
   &code_tab[438],
   0,
   NULL,
   NULL
 },

 { "tutti",
   0,
   011,
   &code_tab[439],
   0,
   NULL,
   NULL
 },

 { "tset",
   D_BY,
   011,
   &code_tab[440],
   1,
   &oprnd_tab[245],
   NULL
 },

 { "bp",
   0,
   011,
   &code_tab[441],
   0,
   NULL,
   NULL
 },

 { "sete",
   0,
   011,
   &code_tab[442],
   1,
   &oprnd_tab[246],
   NULL
 },

 { "clte",
   0,
   011,
   &code_tab[443],
   1,
   &oprnd_tab[247],
   NULL
 },

 { "l:=",
   0,
   011,
   &code_tab[444],
   1,
   &oprnd_tab[248],
   NULL
 },

 { "hl:=",
   0,
   011,
   &code_tab[445],
   1,
   &oprnd_tab[249],
   NULL
 },

 { "ll:=",
   0,
   011,
   &code_tab[446],
   1,
   &oprnd_tab[250],
   NULL
 },

 { "st1:=",
   0,
   011,
   &code_tab[447],
   1,
   &oprnd_tab[251],
   NULL
 },

 { "ote1:=",
   0,
   011,
   &code_tab[448],
   1,
   &oprnd_tab[252],
   NULL
 },

 { "ote2:=",
   0,
   011,
   &code_tab[449],
   1,
   &oprnd_tab[253],
   NULL
 },

 { "tos:=",
   0,
   011,
   &code_tab[450],
   1,
   &oprnd_tab[254],
   NULL
 },

 { "tha:=",
   0,
   011,
   &code_tab[451],
   1,
   &oprnd_tab[255],
   NULL
 },

 { "l=:",
   0,
   011,
   &code_tab[452],
   1,
   &oprnd_tab[256],
   NULL
 },

 { "hl=:",
   0,
   011,
   &code_tab[453],
   1,
   &oprnd_tab[257],
   NULL
 },

 { "ll=:",
   0,
   011,
   &code_tab[454],
   1,
   &oprnd_tab[258],
   NULL
 },

 { "st1=:",
   0,
   011,
   &code_tab[455],
   1,
   &oprnd_tab[259],
   NULL
 },

 { "ote1=:",
   0,
   011,
   &code_tab[456],
   1,
   &oprnd_tab[260],
   NULL
 },

 { "ote2=:",
   0,
   011,
   &code_tab[457],
   1,
   &oprnd_tab[261],
   NULL
 },

 { "mte1=:",
   0,
   011,
   &code_tab[458],
   1,
   &oprnd_tab[262],
   NULL
 },

 { "mte2=:",
   0,
   011,
   &code_tab[459],
   1,
   &oprnd_tab[263],
   NULL
 },

 { "cte1=:",
   0,
   011,
   &code_tab[460],
   1,
   &oprnd_tab[264],
   NULL
 },

 { "cte2=:",
   0,
   011,
   &code_tab[461],
   1,
   &oprnd_tab[265],
   NULL
 },

 { "temm1=:",
   0,
   011,
   &code_tab[462],
   1,
   &oprnd_tab[266],
   NULL
 },

 { "temm2=:",
   0,
   011,
   &code_tab[463],
   1,
   &oprnd_tab[267],
   NULL
 },

 { "ced=:",
   0,
   011,
   &code_tab[464],
   1,
   &oprnd_tab[268],
   NULL
 },

 { "cad=:",
   0,
   011,
   &code_tab[465],
   1,
   &oprnd_tab[269],
   NULL
 },

 { "ps=:",
   0,
   011,
   &code_tab[466],
   1,
   &oprnd_tab[270],
   NULL
 },

 { "tos=:",
   0,
   011,
   &code_tab[467],
   1,
   &oprnd_tab[271],
   NULL
 },

 { "tha=:",
   0,
   011,
   &code_tab[468],
   1,
   &oprnd_tab[272],
   NULL
 },

 { "p=:",
   0,
   011,
   &code_tab[469],
   1,
   &oprnd_tab[273],
   NULL
 },

 { "a1:=",
   0,
   011,
   &code_tab[470],
   1,
   &oprnd_tab[274],
   NULL
 },

 { "a2:=",
   0,
   011,
   &code_tab[471],
   1,
   &oprnd_tab[275],
   NULL
 },

 { "a3:=",
   0,
   011,
   &code_tab[472],
   1,
   &oprnd_tab[276],
   NULL
 },

 { "a4:=",
   0,
   011,
   &code_tab[473],
   1,
   &oprnd_tab[277],
   NULL
 },

 { "e1:=",
   0,
   011,
   &code_tab[474],
   1,
   &oprnd_tab[278],
   NULL
 },

 { "e2:=",
   0,
   011,
   &code_tab[475],
   1,
   &oprnd_tab[279],
   NULL
 },

 { "e3:=",
   0,
   011,
   &code_tab[476],
   1,
   &oprnd_tab[280],
   NULL
 },

 { "e4:=",
   0,
   011,
   &code_tab[477],
   1,
   &oprnd_tab[281],
   NULL
 },

 { "a1=:",
   0,
   011,
   &code_tab[478],
   1,
   &oprnd_tab[282],
   NULL
 },

 { "a2=:",
   0,
   011,
   &code_tab[479],
   1,
   &oprnd_tab[283],
   NULL
 },

 { "a3=:",
   0,
   011,
   &code_tab[480],
   1,
   &oprnd_tab[284],
   NULL
 },

 { "a4=:",
   0,
   011,
   &code_tab[481],
   1,
   &oprnd_tab[285],
   NULL
 },

 { "e1=:",
   0,
   011,
   &code_tab[482],
   1,
   &oprnd_tab[286],
   NULL
 },

 { "e2=:",
   0,
   011,
   &code_tab[483],
   1,
   &oprnd_tab[287],
   NULL
 },

 { "e3=:",
   0,
   011,
   &code_tab[484],
   1,
   &oprnd_tab[288],
   NULL
 },

 { "e4=:",
   0,
   011,
   &code_tab[485],
   1,
   &oprnd_tab[289],
   NULL
 },

 { "dcc",
   0,
   011,
   &code_tab[486],
   0,
   NULL,
   NULL
 },

 { "pcc",
   0,
   011,
   &code_tab[487],
   0,
   NULL,
   NULL
 },

 { "dmon",
   0,
   011,
   &code_tab[488],
   0,
   NULL,
   NULL
 },

 { "pmon",
   0,
   011,
   &code_tab[489],
   0,
   NULL,
   NULL
 },

 { "dmof",
   0,
   011,
   &code_tab[490],
   0,
   NULL,
   NULL
 },

 { "pmof",
   0,
   011,
   &code_tab[491],
   0,
   NULL,
   NULL
 },

 { "rwip",
   D_BI + D_H + R_N,
   012,
   &code_tab[492],
   1,
   &oprnd_tab[290],
   NULL
 },

 { "zwip",
   D_BI,
   011,
   &code_tab[494],
   1,
   &oprnd_tab[291],
   NULL
 },

 { "cwip",
   0,
   011,
   &code_tab[495],
   0,
   NULL,
   NULL
 },

 { "rpgu",
   D_BI + D_H + R_N,
   012,
   &code_tab[496],
   1,
   &oprnd_tab[292],
   NULL
 },

 { "zpgu",
   D_BI,
   011,
   &code_tab[498],
   1,
   &oprnd_tab[293],
   NULL
 },

 { "cpgu",
   0,
   011,
   &code_tab[499],
   0,
   NULL,
   NULL
 },

 { "riom",
   D_H,
   011,
   &code_tab[500],
   3,
   &oprnd_tab[294],
   NULL
 },

 { "pctsb",
   0,
   011,
   &code_tab[501],
   0,
   NULL,
   NULL
 },

 { "dctsb",
   0,
   011,
   &code_tab[502],
   0,
   NULL,
   NULL
 },

 { "rdus",
   D_BI + D_BY + D_H + D_W + R_N,
   014,
   &code_tab[503],
   1,
   &oprnd_tab[297],
   NULL
 },

 { "wdus",
   D_BY + D_H + D_W + R_N,
   013,
   &code_tab[507],
   1,
   &oprnd_tab[298],
   NULL
 },

 { "padd",
   0,
   011,
   &code_tab[510],
   3,
   &oprnd_tab[299],
   NULL
 },

 { "paddr",
   0,
   011,
   &code_tab[511],
   3,
   &oprnd_tab[302],
   NULL
 },

 { "psub",
   0,
   011,
   &code_tab[512],
   3,
   &oprnd_tab[305],
   NULL
 },

 { "psubr",
   0,
   011,
   &code_tab[513],
   3,
   &oprnd_tab[308],
   NULL
 },

 { "pmpy",
   0,
   011,
   &code_tab[514],
   3,
   &oprnd_tab[311],
   NULL
 },

 { "pmpyr",
   0,
   011,
   &code_tab[515],
   3,
   &oprnd_tab[314],
   NULL
 },

 { "pcomp",
   0,
   011,
   &code_tab[516],
   2,
   &oprnd_tab[317],
   NULL
 },

 { "pshift",
   0,
   011,
   &code_tab[517],
   2,
   &oprnd_tab[319],
   NULL
 },

 { "pshiftr",
   0,
   011,
   &code_tab[518],
   2,
   &oprnd_tab[321],
   NULL
 },

 { "ppack",
   0,
   011,
   &code_tab[519],
   2,
   &oprnd_tab[323],
   NULL
 },

 { "ppackr",
   0,
   011,
   &code_tab[520],
   2,
   &oprnd_tab[325],
   NULL
 },

 { "pupack",
   0,
   011,
   &code_tab[521],
   2,
   &oprnd_tab[327],
   NULL
 },

 { "pupackr",
   0,
   011,
   &code_tab[522],
   2,
   &oprnd_tab[329],
   NULL
 },

 { "pwconv",
   D_W + R_N,
   011,
   &code_tab[523],
   1,
   &oprnd_tab[331],
   NULL
 },

 { "wpconv",
   D_W + R_N,
   011,
   &code_tab[524],
   1,
   &oprnd_tab[332],
   NULL
 },

 { "wphs",
   0,
   011,
   &code_tab[525],
   1,
   &oprnd_tab[333],
   NULL,
   1
 },

 { "rphs",
   0,
   011,
   &code_tab[526],
   1,
   &oprnd_tab[334],
   NULL,
   1
 },

 { "ps:=",
   0,
   011,
   &code_tab[527],
   1,
   &oprnd_tab[335],
   NULL
 },

 { "cad:=",
   0,
   011,
   &code_tab[528],
   1,
   &oprnd_tab[336],
   NULL,
   1
 },

 { "sregbl",
   0,
   011,
   &code_tab[529],
   2,
   &oprnd_tab[337],
   NULL,
   1
 },

 { "lregbl",
   0,
   011,
   &code_tab[530],
   2,
   &oprnd_tab[339],
   NULL,
   1
 },

 { "scntxt",
   0,
   011,
   &code_tab[531],
   2,
   &oprnd_tab[341],
   NULL,
   1
 },

 { "lcntxt",
   0,
   011,
   &code_tab[532],
   3,
   &oprnd_tab[343],
   NULL,
   1
 },

 { "jumps",
   0,
   011,
   &code_tab[533],
   1,
   &oprnd_tab[346],
   NULL,
   1
 },

 { "svers",
   0,
   011,
   &code_tab[534],
   1,
   &oprnd_tab[347],
   NULL,
   1
 },

 { "scpuno",
   0,
   011,
   &code_tab[535],
   1,
   &oprnd_tab[348],
   NULL,
   1
 },

 { "phyladr",
   D_W + R_N,
   011,
   &code_tab[536],
   1,
   &oprnd_tab[349],
   NULL,
   1
 },

 { "ddirt",
   0,
   011,
   &code_tab[538],
   0,
   NULL,
   NULL,
   1
 },

 { "ddirt",
   0,
   011,
   &code_tab[537],
   0,
   NULL,
   NULL,
   1
 },

 { "clinit",
   0,
   011,
   &code_tab[539],
   0,
   NULL,
   NULL,
   1
 },

 { "clread",
   0,
   011,
   &code_tab[540],
   0,
   NULL,
   NULL,
   1
 },

 { "plccn",
   D_W,
   011,
   &code_tab[541],
   2,
   &oprnd_tab[350],
   NULL,
   1
 },

 { "ncplc",
   D_W,
   011,
   &code_tab[542],
   2,
   &oprnd_tab[352],
   NULL,
   1
 },

 { "send",
   D_W + R_1,
   011,
   &code_tab[543],
   1,
   &oprnd_tab[354],
   NULL,
   1
 },

 { "recve",
   D_W + R_1,
   011,
   &code_tab[544],
   2,
   &oprnd_tab[355],
   NULL,
   1
 },

 { "rext",
   D_W + R_N,
   011,
   &code_tab[545],
   1,
   &oprnd_tab[357],
   NULL,
   1
 },

 { "wext",
   D_W + R_N,
   011,
   &code_tab[546],
   1,
   &oprnd_tab[358],
   NULL,
   1
 },

 { "whole",
   D_BY,
   011,
   &code_tab[547],
   2,
   &oprnd_tab[359],
   NULL,
   1
 },

 { "tossp:=",
   0,
   011,
   &code_tab[548],
   1,
   &oprnd_tab[361],
   NULL,
   1
 },

 { "entier",
   D_F + D_D,
   012,
   &code_tab[549],
   2,
   &oprnd_tab[362],
   NULL,
   1
 },

 { "rhole",
   D_BY,
   011,
   &code_tab[551],
   2,
   &oprnd_tab[364],
   NULL,
   1
 },

 { "ces=:",
   0,
   011,
   &code_tab[552],
   1,
   &oprnd_tab[366],
   NULL
 },

 { "cas=:",
   0,
   011,
   &code_tab[553],
   1,
   &oprnd_tab[367],
   NULL
 }

 /* end of instr_tab[] init */
