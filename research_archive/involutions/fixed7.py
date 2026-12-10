"""Canonical fixed-block data for an involution with seven fixed points.
Each output row: case id; defect on moving pair or -1; 7 degrees;
7 counts of fixed blocks with one fixed point; masks of fixed triples.
"""
from itertools import combinations, combinations_with_replacement, permutations
from collections import Counter
from pathlib import Path

def relabel(values, permutation):
    out = [0]*7
    for i, v in enumerate(values):
        out[permutation[i]] = v
    return tuple(out)

def make_cases():
    triples=[sum(1<<i for i in t) for t in combinations(range(7),3)]
    perms=list(permutations(range(7)))
    maps=[{t:sum(1<<p[i] for i in range(7) if t>>i&1) for t in triples} for p in perms]
    compatible=lambda a,b: (a&b).bit_count()<=1
    families={()}
    number=0
    for b in range(1,8):
        extended={tuple(sorted(fam+(t,))) for fam in families for t in triples if all(compatible(t,v) for v in fam)}
        families={min(tuple(sorted(m[x] for x in f)) for m in maps) for f in extended}
        if b<4: continue
        for fam in sorted(families):
            stab=[p for p,m in zip(perms,maps) if tuple(sorted(m[x] for x in fam))==fam]
            r=[sum(t>>i&1 for t in fam) for i in range(7)]
            deficits=[(0,)*7]+[tuple((i==j)+(i==k) for i in range(7)) for j,k in combinations_with_replacement(range(7),2)]
            for c in range((10-b)//2+1):
                if (b+c)%2: continue
                for marked in combinations_with_replacement(range(7),c):
                    singles=tuple(marked.count(i) for i in range(7))
                    for defect in deficits:
                        deg=tuple(6-z for z in defect)
                        if any((d-a-h)<0 or (d-a-h)%2 or 2*d-a>10 for d,a,h in zip(deg,r,singles)):continue
                        u=sum((d-a-h)//2 for d,a,h in zip(deg,r,singles))
                        v=(32-b-c)//2-u
                        if v<0: continue
                        if any((relabel(singles,p),relabel(defect,p))<(singles,defect) for p in stab):continue
                        # Moving pairs ordered by fixed triples, then by one-point
                        # fixed blocks (two pair labels per block), then free pairs.
                        defects_on_pairs=range(10) if sum(defect)==0 else [-1]
                        for deficient in defects_on_pairs:
                            yield [number,deficient,*deg,*singles,b,*fam]
                            number+=1
if __name__=='__main__':
    rows=list(make_cases())
    out=Path(__file__).with_name('fixed7_cases.txt')
    out.write_text(''.join(' '.join(map(str,row))+'\n' for row in rows))
    print('cases',len(rows),'by number of fixed triples',dict(Counter(row[16] for row in rows)))
