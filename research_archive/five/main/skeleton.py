"""Classify fixed blocks and degrees for an involution on 5 + 2*11 points."""
from itertools import combinations, combinations_with_replacement, permutations
from pathlib import Path
from collections import Counter

def distributions():
    F=range(5)
    # Two intersecting triples on five labels are unique up to permutation.
    for a,triples in [(1,()),(0,()),(0,(7,)),(0,(7,25))]:
        b=len(triples)
        for marked_size in range((11-b)//2+1):
            if (a+b+marked_size)%2: continue
            for labels in combinations_with_replacement(F,marked_size):
                singles=tuple(labels.count(i) for i in F)
                for excess in [()]+list(combinations_with_replacement(F,2)):
                    deg=tuple(6-excess.count(i) for i in F)
                    need=[];origins=[];blocked=[0]*5;exceptions=[]
                    def allocate(mask,size):
                        m=sum(1<<(len(origins)+i) for i in range(size))
                        for i in F:
                            if mask>>i&1:blocked[i]|=m
                        origins.extend([mask]*size)
                    for mask in triples:allocate(mask,1)
                    for i,c in enumerate(singles):
                        for _ in range(c):allocate(1<<i,2)
                    for i in F:
                        rem=deg[i]-a-singles[i]-sum(t>>i&1 for t in triples)
                        if rem<0 or rem%2 or blocked[i].bit_count()+2*rem>11:break
                        need.append(rem//2)
                    if len(need)!=5:continue
                    v=(32-a-b-marked_size)//2-sum(need)
                    if v<0:continue
                    original=(singles,deg)
                    for perm in permutations(F):
                        if sorted(sum(1<<perm[i] for i in F if t>>i&1) for t in triples)!=sorted(triples):continue
                        if (tuple(singles[p] for p in perm),tuple(deg[p] for p in perm))<original:break
                    else:
                        if excess:exceptions=[-1]
                        else:
                            # Pair-cycles used by the same type of fixed block
                            # are interchangeable by relabelling moving points.
                            tags=origins+[0]*(11-len(origins))
                            exceptions=[tags.index(i) for i in sorted(set(tags))]
                        for ex in exceptions:
                            yield (a,b,*triples, *singles,*deg,ex),v
if __name__=='__main__':
    cases=list(distributions())
    path=Path(__file__).with_name('cases.txt')
    path.write_text(''.join(' '.join(map(str,(i,*case)))+'\n' for i,(case,v) in enumerate(cases)))
    print('cases',len(cases),'(a,b,v) counts',sorted(Counter((c[0],c[1],v) for c,v in cases).items()))
