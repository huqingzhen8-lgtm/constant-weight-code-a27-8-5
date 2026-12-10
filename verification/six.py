"""Residual six-point patterns about a degree-five point.
For adjacent exceptional points all six have degree six. Otherwise label
the other exceptional point 0. A missing edge on a regular point is unique.
"""
from itertools import combinations, permutations
from pathlib import Path
from collections import Counter

def enumerate_cases(adjacent):
    labels=range(6)
    perms=list(permutations(labels))
    if not adjacent:perms=[p for p in perms if p[0]==0]
    maps=[[sum(1<<p[j] for j in labels if m>>j&1) for m in range(64)] for p in perms]
    degree=[6]*6
    if not adjacent:degree[0]=5
    possible=[m for m in range(64) if 3<=m.bit_count()<=5]
    edges=[m for m in range(64) if m.bit_count()==2]
    known=set()
    def complete(big,missing,stab):
        code=min(tuple(sorted(rename[t] for t in big)) for rename in stab)
        key=(tuple(missing),code)
        if key in known:return
        known.add(key)
        rows=list(code)
        rows+=[m for m in edges if m not in missing and not any(b&m==m for b in code)]
        for j,deg in enumerate(degree):
            n=deg-sum(b>>j&1 for b in rows)
            if n<0:return
            rows+=[1<<j]*n
        if len(rows)>27:return
        rows+=[0]*(27-len(rows))
        assert all((a&b).bit_count()<=1 for a,b in combinations(rows,2))
        assert all(sum(x>>j&1 for x in rows)==degree[j] for j in labels)
        yield tuple(sorted(rows))
    def pack(big,rem,missing,stab):
        yield from complete(big,missing,stab)
        for k,b in enumerate(rem):
            yield from pack(big+[b],[v for v in rem[k+1:] if (v&b).bit_count()<=1],missing,stab)
    for n in (range(1) if adjacent else range(6)):
        free=list(range(0 if adjacent else n+1,6))
        for k in range(len(free)//2+1):
            missing=sorted([1|1<<j for j in range(1,n+1)]+[(1<<free[h])|(1<<free[h+1]) for h in range(0,2*k,2)])
            stab=[p for p in maps if sorted(p[b] for b in missing)==missing]
            yield from pack([], [b for b in possible if all((b&m)!=m for m in missing)],missing,stab)
if __name__=='__main__':
    output=Path(__file__).with_name('six.txt')
    index=0
    with output.open('w') as out:
        for adj in (0,1):
            cases=list(enumerate_cases(adj))
            print('adjacent',adj,'count',len(cases),'by largest block',Counter(max(m.bit_count() for m in c) for c in cases))
            for c in cases:
                print(index,adj,*c,file=out)
                index+=1
