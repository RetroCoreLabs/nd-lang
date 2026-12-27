import re,sys
mac=open(sys.argv[1],encoding='latin-1').read().split('\n')
nplof=[int(x) for x in open(sys.argv[1].replace('unit.mac','unit.map')).read().split()]
defs={}
for i,l in enumerate(mac):
    for p in l.split(';'):
        m=re.match(r'\s*([0-9A-Z]{1,5})=\*',p)
        if m: defs.setdefault(m.group(1),i)
start=0
for i,l in enumerate(mac):
    if ')FILL' in l:
        uses={}
        for j in range(start,i):
            for n in re.findall(r'\(([0-9A-Z]+)',mac[j]):
                if n in defs and j < defs[n] < i:   # forward reference, defined before the )FILL (SH06 case)
                    uses[n]=uses.get(n,0)+1
        extra={n:c-1 for n,c in uses.items() if c>1}
        if extra: print('FILL mac line',i+1,'npl',nplof[i] if i<len(nplof) else '?','extra',sum(extra.values()),extra)
        start=i+1
