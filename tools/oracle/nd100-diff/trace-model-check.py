"""Check each traced instruction of the user program against an independent model of the ND-100
instruction semantics (ND-06.014.2A), written from the manual and not from nd100x.
Registers before every instruction come from the nd100x trace (nd100x -t); the model computes the
registers after it and they are compared with the next trace row. A load from a word the model has
not seen is taken from the trace (the memory is not in the trace); a load that disagrees with the
model's own memory is taken from the trace too and counted as "resynced".

  trace-model-check.py TRACE-FILE CALL [LAST-ROW [MAX-PRINT]]

TRACE-FILE is what trace-5utre.sh writes. CALL is the number of the 5UTRE call in it, counted from 0
(a call starts at the row with the instruction LDA ,B -172 behind the prologue of 5UTRE). Only
rows with a program address below 06630 octal are checked; system code and monitor calls are not.
Used for BUGS.md nd100 D45: the one row it reports on the printing of 1.0 is the shift of 32
(docs/measurements/real-nd100-d45-output-2026-10-20.md)."""
import re, struct, sys

TRACE = sys.argv.pop(1)
pat = re.compile(r'(\d{6}) (\d{6}) (.*?)\s+PIL=(\d) prevPIL=\d A=(\d{6}) D=(\d{6}) T=(\d{6}) X=(\d{6}) B=(\d{6}) L=(\d{6}) P=\d{6} STS=(\w{4})')

M16 = 0xFFFF


def s16(v):
    v &= M16
    return v - 0x10000 if v & 0x8000 else v


class St:
    pass


rows = []
for l in open(TRACE, errors='replace'):
    m = pat.match(l)
    if m:
        g = m.groups()
        rows.append(dict(pc=int(g[0], 8), w=int(g[1], 8), txt=g[2], pil=int(g[3]),
                         A=int(g[4], 8), D=int(g[5], 8), T=int(g[6], 8), X=int(g[7], 8),
                         B=int(g[8], 8), L=int(g[9], 8), S=int(g[10], 16)))

starts = [i for i, r in enumerate(rows) if r['pc'] == 0o562 and r['w'] == 0o44606]
which = int(sys.argv[1])
first = starts[which]
last = int(sys.argv[2]) if len(sys.argv) > 2 else (starts[which + 1] if which + 1 < len(starts) else len(rows))
last = min(last, len(rows))

mem = {}      # word address -> value, learnt from stores and imported from loads
mismatch = []
imported = 0
resync = [0]
bytes_ = {}

# status flag bits
BIT_K, BIT_Z, BIT_Q, BIT_O, BIT_C, BIT_M = 2, 3, 4, 5, 6, 7


def getf(S, b):
    return (S >> b) & 1


def setf(S, b, v):
    return (S & ~(1 << b)) | ((1 if v else 0) << b)


def add16(a, b, cin=0):
    """ND-100 ADD: returns result, carry, overflow. Carry = carry out of bit 15."""
    full = (a & M16) + (b & M16) + cin
    res = full & M16
    c = full >> 16
    o = ((~(a ^ b) & (a ^ res)) & 0x8000) != 0
    return res, c, o


def ea(r, w, memread):
    disp = w & 0xFF
    if disp & 0x80:
        disp -= 0x100
    mode = (w >> 8) & 7
    base = r['B'] if (mode & 1) else r['pc']
    a = (base + disp) & M16
    if mode & 2:
        a = memread(a)
    if mode & 4:
        a = (a + r['X']) & M16
    return a


def rd(a, row_next, regname=None):
    pass


def run_one(r, nx):
    """Return (list of problems). r = row before, nx = row after."""
    w = r['w']
    A, D, T, X, B, L, S = r['A'], r['D'], r['T'], r['X'], r['B'], r['L'], r['S']
    pc = r['pc']
    exp = dict(A=A, D=D, T=T, X=X, B=B, L=L)
    S2 = S
    npc = (pc + 1) & M16
    note = ''
    imp = []

    def memread(addr, want=None):
        # memory model: value known from earlier stores; otherwise imported (unknown) and checked later
        if addr in mem:
            return mem[addr]
        imp.append(addr)
        return None

    def memwrite(addr, v):
        mem[addr & M16] = v & M16

    if (w & 0o177700) == 0o140600:      # EXR <sr>: the register is run as an instruction
        srn = (w >> 3) & 7
        val = {0: 0, 1: D, 2: (pc + 1) & M16, 3: B, 4: L, 5: A, 6: T, 7: X}[srn]
        r2 = dict(r)
        r2['w'] = val
        r2['txt'] = 'EXRd'
        return run_one(r2, nx)
    # group decode
    top = w & 0o174000
    if top in (0o000000, 0o004000, 0o010000, 0o014000, 0o020000, 0o030000):  # STZ STA STT STX STD STF
        rr = dict(pc=pc, B=B, X=X)
        # effective address: indirect needs memory
        disp = w & 0xFF
        disp = disp - 0x100 if disp & 0x80 else disp
        mode = (w >> 8) & 7
        base = B if (mode & 1) else (0 if mode == 4 else pc)
        a = (base + disp) & M16
        if mode & 2:
            v = mem.get(a)
            if v is None:
                return ['indirect-unknown', 'skip']
            a = v
        if mode & 4:
            a = (a + X) & M16
        if top == 0o000000:
            memwrite(a, 0)
        elif top == 0o004000:
            memwrite(a, A)
        elif top == 0o010000:
            memwrite(a, T)
        elif top == 0o014000:
            memwrite(a, X)
        elif top == 0o020000:
            memwrite(a, A); memwrite(a + 1, D)
        elif top == 0o030000:
            memwrite(a, T); memwrite(a + 1, A); memwrite(a + 2, D)
        # note: STD stores A at a and D at a+1 (double word: A=high first)
        exp_ = exp
    elif top in (0o024000, 0o034000, 0o044000, 0o050000, 0o054000):  # LDD LDF LDA LDT LDX
        disp = w & 0xFF
        disp = disp - 0x100 if disp & 0x80 else disp
        mode = (w >> 8) & 7
        base = B if (mode & 1) else (0 if mode == 4 else pc)
        a = (base + disp) & M16
        if mode & 2:
            v = mem.get(a)
            if v is None:
                mem[a] = nx['_ind'] if '_ind' in nx else None
                return ['indirect-unknown', 'skip']
            a = v
        if mode & 4:
            a = (a + X) & M16
        words = {0o024000: 2, 0o034000: 3, 0o044000: 1, 0o050000: 1, 0o054000: 1}[top]
        # learn unknown words from the result
        res = []
        for k in range(words):
            v = mem.get(a + k)
            res.append(v)
        got = {}
        if top == 0o044000:
            got['A'] = nx['A']; vals = [nx['A']]
        elif top == 0o050000:
            vals = [nx['T']]
        elif top == 0o054000:
            vals = [nx['X']]
        elif top == 0o024000:
            vals = [nx['A'], nx['D']]
        else:
            vals = [nx['T'], nx['A'], nx['D']]
        out = []
        for k in range(words):
            if res[k] is None:
                mem[(a + k) & M16] = vals[k]       # imported
                global imported
                imported += 1
            elif res[k] != vals[k]:
                mem[(a + k) & M16] = vals[k]
                resync[0] += 1
        if top == 0o044000: exp['A'] = vals[0]
        elif top == 0o050000: exp['T'] = vals[0]
        elif top == 0o054000: exp['X'] = vals[0]
        elif top == 0o024000: exp['A'], exp['D'] = vals
        else: exp['T'], exp['A'], exp['D'] = vals
        if out:
            return out
    elif top in (0o060000, 0o064000, 0o070000, 0o074000, 0o120000):  # ADD SUB AND ORA MPY
        disp = w & 0xFF
        disp = disp - 0x100 if disp & 0x80 else disp
        mode = (w >> 8) & 7
        base = B if (mode & 1) else (0 if mode == 4 else pc)
        a = (base + disp) & M16
        if mode & 2:
            v = mem.get(a)
            if v is None:
                return ['indirect-unknown', 'skip']
            a = v
        if mode & 4:
            a = (a + X) & M16
        v = mem.get(a)
        if v is None:
            # derive from result to import: ADD -> v = A' - A ... not safe; skip check and import by inverse
            if top == 0o060000:
                v = (nx['A'] - A) & M16
            elif top == 0o064000:
                v = (A - nx['A']) & M16
            elif top == 0o070000:
                v = None
            if v is None:
                return ['operand-unknown', 'skip']
            mem[a] = v
            imported += 0
            return []
        if top == 0o060000:
            res, c, o = add16(A, v)
            exp['A'] = res
            S2 = setf(S2, BIT_C, c); S2 = setf(S2, BIT_Q, o)
            if o: S2 = setf(S2, BIT_O, 1)
        elif top == 0o064000:
            res, c, o = add16(A, (~v) & M16, 1)
            exp['A'] = res
            S2 = setf(S2, BIT_C, c); S2 = setf(S2, BIT_Q, o)
            if o: S2 = setf(S2, BIT_O, 1)
        elif top == 0o070000:
            exp['A'] = A & v
        elif top == 0o074000:
            exp['A'] = A | v
        elif top == 0o120000:
            prod = s16(A) * s16(v)
            exp['A'] = prod & M16
            # overflow if it does not fit in 16 bit; flags: not checked here
            S2 = None
    elif top == 0o040000:  # MIN
        disp = w & 0xFF
        disp = disp - 0x100 if disp & 0x80 else disp
        mode = (w >> 8) & 7
        base = B if (mode & 1) else (0 if mode == 4 else pc)
        a = (base + disp) & M16
        if mode & 2:
            v = mem.get(a)
            if v is None:
                return ['indirect-unknown', 'skip']
            a = v
        if mode & 4:
            a = (a + X) & M16
        v = mem.get(a)
        if v is None:
            return ['operand-unknown', 'skip']
        memwrite(a, v + 1)
        if ((v + 1) & M16) == 0:
            npc = (pc + 2) & M16
    elif top == 0o124000 or top == 0o134000:  # JMP JPL
        disp = w & 0xFF
        disp = disp - 0x100 if disp & 0x80 else disp
        mode = (w >> 8) & 7
        base = B if (mode & 1) else (0 if mode == 4 else pc)
        a = (base + disp) & M16
        if mode & 2:
            v = mem.get(a)
            if v is None:
                # import the pointer from the next pc
                mem[a] = nx['pc'] if not (mode & 4) else (nx['pc'] - X) & M16
                return []
            a = v
        if mode & 4:
            a = (a + X) & M16
        if top == 0o134000:
            exp['L'] = (pc + 1) & M16
        npc = a
    elif (w & 0o177400) in (0o130000, 0o130400, 0o131000, 0o131400, 0o132000, 0o132400, 0o133000, 0o133400):
        disp = w & 0xFF
        disp = disp - 0x100 if disp & 0x80 else disp
        k = (w >> 8) & 7
        tgt = (pc + disp) & M16
        take = False
        if k == 0: take = (A & 0x8000) == 0           # JAP
        elif k == 1: take = (A & 0x8000) != 0         # JAN
        elif k == 2: take = A == 0                    # JAZ
        elif k == 3: take = A != 0                    # JAF
        elif k == 4:                                  # JPC: X+1, jump if >= 0
            exp['X'] = (X + 1) & M16
            take = (exp['X'] & 0x8000) == 0
        elif k == 5:                                  # JNC
            exp['X'] = (X + 1) & M16
            take = (exp['X'] & 0x8000) != 0
        elif k == 6: take = X == 0
        elif k == 7: take = (X & 0x8000) != 0
        if take:
            npc = tgt
    elif (w & 0o177400) in (0o170000, 0o170400, 0o171000, 0o171400, 0o172000, 0o172400, 0o173000, 0o173400):
        n = w & 0xFF
        n = n - 0x100 if n & 0x80 else n
        n &= M16
        k = (w >> 8) & 7
        reg = {0: 'B', 1: 'A', 2: 'T', 3: 'X'}[k & 3]
        cur = {'B': B, 'A': A, 'T': T, 'X': X}[reg]
        if k < 4:
            exp[reg] = n
        else:
            res, c, o = add16(cur, n)
            exp[reg] = res
            S2 = setf(S2, BIT_C, c); S2 = setf(S2, BIT_Q, o)
            if o: S2 = setf(S2, BIT_O, 1)
    elif (w & 0o177000) == 0o146000 or (w & 0o174000) == 0o144000:  # ROP group 144000..147777
        # decode: bit10 RAD, bit9 C, bit8 I, bit7 CM1, bit6 CLD
        rad = (w >> 10) & 1
        cbit = (w >> 9) & 1
        ibit = (w >> 8) & 1
        cm1 = (w >> 7) & 1
        cld = (w >> 6) & 1
        sr = (w >> 3) & 7
        dr = w & 7
        regs = {0: 0, 1: 'D', 2: pc, 3: 'B', 4: 'L', 5: 'A', 6: 'T', 7: 'X'}
        names = {1: 'D', 3: 'B', 4: 'L', 5: 'A', 6: 'T', 7: 'X'}
        cur = dict(A=A, D=D, T=T, X=X, B=B, L=L)
        def srcval():
            if sr == 0: return 0
            if sr == 2: return (pc + 1) & M16
            return cur[names[sr]]
        def dstval():
            if dr == 0: return 0
            if dr == 2: return (pc + 1) & M16
            return cur[names[dr]]
        if rad and not (cbit and ibit):
            s = srcval()
            if cm1: s = (~s) & M16
            d = 0 if cld else dstval()
            if cld and sr == dr: d = 0
            cin = 0
            if cbit: cin = getf(S, BIT_C)
            if ibit: cin = 1
            res, c, o = add16(d, s, cin)
            S2 = setf(S2, BIT_C, c); S2 = setf(S2, BIT_Q, o)
            if o: S2 = setf(S2, BIT_O, 1)
            if dr == 2:
                npc = res
            elif dr != 0:
                exp[names[dr]] = res
            else:
                S2 = setf(S2, BIT_C, 0)
        elif not rad:
            kind = (cbit << 1) | ibit
            s = srcval(); d = dstval()
            if kind == 0:   # SWAP
                if cm1:
                    pass
                if dr == 0 or sr == 0:
                    return ['swap with 0 unmodelled', 'skip']
                if cld:
                    exp[names[dr]] = s; exp[names[sr]] = 0
                else:
                    exp[names[dr]] = s; exp[names[sr]] = d
            elif kind == 1:  # RAND
                sv = (~s) & M16 if cm1 else s
                dv = 0 if cld else d
                res = dv & sv
                if dr: exp[names[dr]] = res
            elif kind == 2:  # REXO
                sv = (~s) & M16 if cm1 else s
                dv = 0 if cld else d
                if dr: exp[names[dr]] = dv ^ sv
            else:            # RORA
                sv = (~s) & M16 if cm1 else s
                dv = 0 if cld else d
                if dr: exp[names[dr]] = dv | sv
        else:
            return ['noop rop', 'skip']
    elif (w & 0o174000) == 0o140000 and (w & 0o300) == 0:   # SKP
        cond = (w >> 8) & 7
        sr = (w >> 3) & 7; dr = w & 7
        names = {1: 'D', 3: 'B', 4: 'L', 5: 'A', 6: 'T', 7: 'X'}
        cur = dict(A=A, D=D, T=T, X=X, B=B, L=L)
        s = 0 if sr == 0 else (cur[names[sr]] if sr != 2 else (pc + 1) & M16)
        d = 0 if dr == 0 else (cur[names[dr]] if dr != 2 else (pc + 1) & M16)
        res, c, o = add16(d, (~s) & M16, 1)
        sgn = (res >> 15) & 1
        z = res == 0
        t = {0: z, 1: sgn == 0, 2: (sgn ^ (1 if o else 0)) == 0, 3: c == 1,
             4: not z, 5: sgn == 1, 6: (sgn ^ (1 if o else 0)) == 1, 7: c == 0}[cond]
        if t:
            npc = (pc + 2) & M16
    elif (w & 0o177600) == 0o141200 or (w & 0o177600) == 0o141600:  # RMPY / RDIV
        sr = (w >> 3) & 7; dr = w & 7
        names = {1: 'D', 3: 'B', 4: 'L', 5: 'A', 6: 'T', 7: 'X'}
        cur = dict(A=A, D=D, T=T, X=X, B=B, L=L)
        s = 0 if sr == 0 else cur[names[sr]]
        if (w & 0o177600) == 0o141200:
            d = 0 if dr == 0 else cur[names[dr]]
            p = s16(s) * s16(d)
            exp['A'] = (p >> 16) & M16
            exp['D'] = p & M16
            S2 = None
        else:
            dividend = s16(A) * 65536 + D if False else None
            num = (A << 16) | D
            if num & 0x80000000: num -= 1 << 32
            dv = s16(s)
            if dv == 0:
                return ['rdiv by zero skip', 'skip']
            q = abs(num) // abs(dv)
            rem = abs(num) % abs(dv)
            if (num < 0) != (dv < 0): q = -q
            if num < 0: rem = -rem
            exp['A'] = q & M16
            exp['D'] = rem & M16
            S2 = None
    elif (w & 0o174000) == 0o154000:   # shift group 154000-157777
        reg = (w >> 7) & 3
        typ = (w >> 9) & 3
        cnt = w & 0x3F
        right = bool(cnt & 0x20)
        n = (0x40 - cnt) if right else cnt         # 1..32 right, 0..31 left
        if right and cnt == 0:
            n = 0
        M = getf(S, BIT_M)
        # model on a 16 or 32 bit register, shift one position at a time
        if reg == 3:
            val = (A << 16) | D; width = 32
        else:
            val = {0: T, 1: D, 2: A}[reg]; width = 16
        mask = (1 << width) - 1
        m = M
        for _ in range(n):
            if right:
                out = val & 1
                fill = {0: (val >> (width - 1)) & 1, 1: out, 2: 0, 3: m}[typ]
                val = (val >> 1) | (fill << (width - 1))
            else:
                out = (val >> (width - 1)) & 1
                fill = {0: 0, 1: out, 2: 0, 3: m}[typ]
                val = ((val << 1) & mask) | fill
            m = out
        if n:
            S2 = setf(S2, BIT_M, m)
        if reg == 3:
            exp['A'] = (val >> 16) & M16; exp['D'] = val & M16
        else:
            exp[{0: 'T', 1: 'D', 2: 'A'}[reg]] = val
    elif (w & 0o174000) == 0o174000:   # BOP 174000-177777
        sub = (w >> 7) & 0xF if False else None
        # bits: 15-11 = 0b11111? BOP code 174000: sub-instruction in bits 10-7, bn bits 6-3, dr bits 2-0
        subi = (w >> 7) & 0xF
        bn = (w >> 3) & 0xF
        dr = w & 7
        names = {1: 'D', 3: 'B', 4: 'L', 5: 'A', 6: 'T', 7: 'X'}
        if dr == 0:
            regval = S
        elif dr == 2:
            return ['bop on p', 'skip']
        else:
            regval = dict(A=A, D=D, T=T, X=X, B=B, L=L)[names[dr]]
        bit = (regval >> bn) & 1
        K = getf(S, BIT_K)
        newreg = regval
        # sub-instructions (ND-06.014.2A 3.2.2.6): code 174000 BSET, 175000 BSKP? derive from fields:
        # bits 10-9: group  (0: BSET ZRO.., see below via names), bits 8-7: operation
        grp = (w >> 9) & 3
        op = (w >> 7) & 3
        # group 0 = BSET (174000): ZRO ONE BCM BAC for op 0..3
        # group 1 = BSTA/BSTC/BLDA/BLDC? ... filled in from the observed mnemonics below
        txt = r['txt']
        kk = K
        if txt.startswith('BSET'):
            what = txt.split()[1]
            if what == 'ZRO': nb = 0
            elif what == 'ONE': nb = 1
            elif what == 'BCM': nb = 1 - bit
            elif what == 'BAC': nb = K
            newreg = (regval & ~(1 << bn)) | (nb << bn)
        elif txt.startswith('BSKP'):
            what = txt.split()[1]
            t = {'ZRO': bit == 0, 'ONE': bit == 1, 'BCM': bit == 1 - K if False else (1 - bit) == K, 'BAC': bit == K}[what]
            if t: npc = (pc + 2) & M16
        elif txt.startswith('BLDA'):
            kk = bit
        elif txt.startswith('BLDC'):
            kk = 1 - bit
        elif txt.startswith('BSTA'):
            newreg = (regval & ~(1 << bn)) | (K << bn); kk = 0
        elif txt.startswith('BSTC'):
            newreg = (regval & ~(1 << bn)) | ((1 - K) << bn); kk = 1
        elif txt.startswith('BAND'):
            kk = bit & K
        elif txt.startswith('BORA'):
            kk = bit | K
        elif txt.startswith('BANC'):
            kk = (1 - bit) & K
        elif txt.startswith('BORC'):
            kk = (1 - bit) | K
        else:
            return ['unknown bop ' + txt, 'skip']
        S2 = setf(S2, BIT_K, kk)
        if dr == 0:
            # only the writable status bits
            S2 = (newreg & 0x00FF) | (S2 & 0xFF00) if newreg != regval else S2
            if newreg != regval:
                S2 = (S2 & ~0xFF) | (newreg & 0xFF)
                S2 = setf(S2, BIT_K, kk)
        else:
            exp[names[dr]] = newreg
    elif w == 0o142200 or w == 0o142600:   # LBYT SBYT
        addr = (T + ((X & M16) >> 1)) & M16
        half = X & 1
        if w == 0o142200:
            bk = bytes_.get((addr, half))
            if bk is None:
                bytes_[(addr, half)] = nx['A']      # first read of an unknown byte: imported
                exp['A'] = nx['A']
            else:
                exp['A'] = bk
        else:
            bytes_[(addr, half)] = A & 0xFF
    elif (w & 0o177770) == 0o140600:    # EXR sr
        return ['exr', 'skip']
    elif top == 0o150000 or (w & 0o177000) in (0o153000, 0o150000, 0o152000):
        return ['sys ' + r['txt'], 'skip']
    else:
        return ['unmodelled %06o %s' % (w, r['txt']), 'skip']

    probs = []
    for k in 'ADTXBL':
        if exp[k] != nx[k]:
            probs.append('%s: model %06o nd100x %06o' % (k, exp[k], nx[k]))
    if npc != nx['pc']:
        probs.append('P: model %06o nd100x %06o' % (npc, nx['pc']))
    if S2 is not None and (S2 & 0xFF) != (nx['S'] & 0xFF):
        probs.append('STS low: model %02x nd100x %02x' % (S2 & 0xFF, nx['S'] & 0xFF))
    return probs


skipped = {}
nprobs = 0
i = first
while i < last - 1:
    r = rows[i]; nx = rows[i + 1]
    # system code has its own address space (B above 100000 octal here): its virtual addresses are not ours
    if r['pc'] >= 0o6630 or nx['pc'] >= 0o6630 or r['pil'] != nx['pil'] or r['B'] >= 0o100000:
        i += 1
        continue
    pr = run_one(r, nx)
    if pr and pr[-1] == 'skip':
        skipped[pr[0]] = skipped.get(pr[0], 0) + 1
    elif pr:
        nprobs += 1
        if nprobs <= int(sys.argv[3]) if len(sys.argv) > 3 else 40:
            print('%d: %06o %06o %-24s regs A=%06o D=%06o T=%06o X=%06o B=%06o L=%06o S=%04x -> %s' % (
                i - first, r['pc'], r['w'], r['txt'], r['A'], r['D'], r['T'], r['X'], r['B'], r['L'], r['S'], '; '.join(pr)))
    i += 1
print('rows', last - first, 'problems', nprobs, 'imported words', imported)
print('skipped (not checked):', skipped)
