"""Independent necessary-condition check of the 23 fixed-point cases.
Two distinct moving orbits can share at most two transpositions, and every
pair of transpositions can occur in at most two moving-orbit supports. A candidate passing these tests would need lifting.
"""
from itertools import combinations
from pathlib import Path

def check(row):
    case, deficient, *data = row
    degree = data[:7]
    ones = data[7:14]
    triples = data[15:]
    assert data[14] == len(triples)
    fixed = [(frozenset(i for i in range(7) if 1<<i & t), {j}) for j,t in enumerate(triples)]
    j = len(triples)
    for x,c in enumerate(ones):
        for _ in range(c):
            fixed.append(({x},{j,j+1}))
            j+=2
    cycles=set(range(10))
    targets = [6-(i==deficient)-sum(i in p for f,p in fixed) for i in cycles]
    forbidden = [p for f,p in fixed if len(p)==2]
    groups = []
    empty_count=(32-len(fixed))//2
    def masks(s,k):
        return [sum(1<<i for i in m) for m in combinations(sorted(s),k)
                if all(not p.issubset(m) for p in forbidden)]
    for x,d in enumerate(degree):
        incident=[p for f,p in fixed if x in f]
        u,r=divmod(d-len(incident),2)
        assert r==0
        empty_count-=u
        allowed=cycles.difference(*incident)
        opts=[opt for opt in combinations(masks(allowed,4),u) if all(not a&b for a,b in combinations(opt,2))]
        groups.append(opts)
    assert empty_count in (0,1,2)
    groups.sort(key=len)
    free=masks(cycles,5)
    t=tuple(targets)
    def evaluate(extra, selected):
        rs=selected+extra
        if not all(sum(r>>i&1 for r in rs)==n for i,n in enumerate(t)): return False
        if any((a&b).bit_count()>2 for a,b in combinations(rs,2)): return False
        for i,j in combinations(cycles,2):
            edge=1<<i|1<<j
            if sum((r&edge)==edge for r in rs)>2:return False
        return True
    def go(i, chosen):
        used=tuple(sum(r>>x&1 for r in chosen) for x in cycles)
        if any(k>v or k+len(groups)-i+empty_count<v for k,v in zip(used,t)):
            return False
        if i==len(groups):
            possible=[m for m in free if all(used[x]<t[x] for x in cycles if m>>x&1) and all((m&r).bit_count()<=2 for r in chosen)]
            return any(evaluate(extra,chosen) for extra in combinations(possible,empty_count))
        return any(go(i+1, chosen+opt) for opt in groups[i] if all((a&b).bit_count()<=2 for a in opt for b in chosen))
    return go(0,())

if __name__=='__main__':
    rows=Path(__file__).with_name('fixed7_cases.txt').read_text().splitlines()
    for line in rows:
        r=list(map(int,line.split()))
        print(r[0],check(r),flush=True)
