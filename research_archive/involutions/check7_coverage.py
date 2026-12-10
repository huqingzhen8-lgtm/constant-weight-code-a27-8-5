"""Expand accepted cases under all permutations of the seven fixed points.
Independently enumerate admissible labelled triple families in lexicographic
order and compare with the expansion, before assigning moving-pair defects.
"""
from itertools import permutations, combinations, combinations_with_replacement
from pathlib import Path
from collections import defaultdict

def run():
    cases=[list(map(int,line.split())) for line in Path(__file__).with_name('fixed7_cases.txt').read_text().splitlines()]
    expanded=set()
    labels=range(7)
    for row in cases:
        deficient=row[1]
        if deficient>0:continue
        deg,c,fam=row[2:9],row[9:16],row[17:]
        for p in permutations(labels):
            nd,nc=[0]*7,[0]*7
            for i,j in enumerate(p):nd[j]=deg[i];nc[j]=c[i]
            nf=tuple(sorted(sum(1<<p[i] for i in labels if t>>i&1) for t in fam))
            expanded.add((nf,tuple(nd),tuple(nc)))
    variants=defaultdict(set)
    for r in cases:variants[tuple(r[2:])].add(r[1])
    for data,indices in variants.items(): assert indices==(set(range(10)) if sum(data[:7])==42 else {-1})
    triples=[sum(1<<i for i in t) for t in combinations(labels,3)]
    n=0
    def rec(fam,choices):
        nonlocal n
        if len(fam)>=4:
            k=len(fam)
            freq=[sum(t>>i&1 for t in fam) for i in labels]
            for count in range((10-k)//2+1):
                if (k+count)%2:continue
                for seq in combinations_with_replacement(labels,count):
                    c=tuple(seq.count(i) for i in labels)
                    # Enumerate the individual number of two-block orbits through each fixed point.
                    allowed=[]
                    for i in labels:
                        vals=[freq[i]+c[i]+2*u for u in range(3)
                              if freq[i]+2*c[i]+4*u<=10 and 4<=freq[i]+c[i]+2*u<=6]
                        allowed.append(vals)
                    if not all(allowed):continue
                    from itertools import product
                    for d in product(*allowed):
                        if sum(d) not in (40,42):continue
                        u=(sum(d)-3*k-count)//2
                        if k+count+2*u>32:continue
                        key=(tuple(sorted(fam)),d,c)
                        if key not in expanded:raise ValueError(key)
                        n+=1
        for j,b in enumerate(choices):
            rec(fam+(b,),[v for v in choices[j+1:] if (v&b).bit_count()<=1])
    rec((),triples)
    assert n==len(expanded)
    print('all labelled fixed configurations',n,'matched. Moving defect assignments checked.')
if __name__=='__main__':run()
