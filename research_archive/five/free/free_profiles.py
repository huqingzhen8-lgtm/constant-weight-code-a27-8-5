"""Classify all possible sets of free five-cycle supports up to the labels of
the 11 moving cycles and the order of the at most four free block orbits."""
from itertools import combinations, permutations, product
from collections import Counter
from pathlib import Path

def canonical(columns,k):
    best=None
    for perm in permutations(range(k)):
        rename=[sum((v>>i&1)<<p for i,p in enumerate(perm)) for v in range(1<<k)]
        val=tuple(sorted(rename[x] for x in columns))
        if best is None or val<best:best=val
    return best

def next_profiles(previous,k):
    answers=set()
    for cols in previous:
        types=Counter(cols)
        choices=list(types)
        for n in product(*(range(min(types[t],5)+1) for t in choices)):
            if sum(n)!=5:continue
            if any(sum(v for v,t in zip(n,choices) if t>>j&1)>2 for j in range(k)):continue
            result=[]
            for t,m in zip(choices,n):result.extend([t]*(types[t]-m)+[t|(1<<k)]*m)
            if any((x&y).bit_count()>2 for x,y in combinations(result,2)):continue
            answers.add(canonical(result,k+1))
    return answers

def supports(c,k):
    return [sum(1<<j for j,t in enumerate(c) if t>>i&1) for i in range(k)]

if __name__=='__main__':
    old={(0,)*11}
    out=Path(__file__).with_name('supports.txt').open('w')
    for k in range(1,5):
        old=next_profiles(old,k-1)
        print(k,len(old))
        for i,c in enumerate(sorted(old)):print(k,i,*supports(c,k),file=out)
