"""Enumerate labelled fixed-point stars, then quotient the full decorated data by S5."""
from collections import Counter
from itertools import combinations, permutations, product
from pathlib import Path

labels = tuple(range(5))
perms = tuple(permutations(labels))
triples = [sum(1 << i for i in t) for t in combinations(labels,3)]
def images(mask,p):
    return sum(1<<p[i] for i in labels if mask>>i&1)
def canonical(a, triple_list,c,d,mark):
    keys = []
    for p in perms:
        variables = sorted((p[j], c[j], d[j]) for j in labels)
        tlist = tuple(sorted(images(t,p) for t in triple_list))
        typ, loc=mark
        if typ=='T': loc=images(loc,p)
        if typ=='S': loc=p[loc]
        keys.append((a,tlist,tuple(z[1] for z in variables),tuple(z[2] for z in variables),(typ,loc)))
    return min(keys)
def enumerate_stars():
    T=[(1,())]
    for k in range(3):
        for family in combinations(triples,k):
            if all((x&y).bit_count()<=1 for x,y in combinations(family,2)):
                T.append((0,family))
    out={}
    for a,ts in T:
        b=len(ts)
        for d in product((4,5,6),repeat=5):
            if sum(d) not in (28,30):continue
            stars=[]
            for i,di in enumerate(d):
                bi=sum(t>>i&1 for t in ts)
                choices=[(ci,u) for ci in range(6) for u in range(3)
                         if a+bi+ci+2*u==di and bi+2*ci+4*u<=11]
                stars.append(choices)
            for star in product(*stars):
                c=tuple(z[0] for z in star)
                u=sum(z[1] for z in star)
                rem=32-a-b-sum(c)-2*u
                if rem<0 or rem%2 or b+2*sum(c)>11:continue
                free=rem//2
                marks=[('-',0)]
                if sum(d)==30:
                    marks=[('T',t) for t in ts]+[('S',i) for i in labels if c[i]]
                    if b+2*sum(c)<11:marks.append(('F',0))
                for m in marks:
                    key=canonical(a,ts,c,d,m)
                    out[key]=(u,free)
    return out
if __name__=='__main__':
    rows=enumerate_stars()
    print('total',len(rows))
    print('counts by (a,b,c,u,v):')
    for k,n in sorted(Counter((k[0],len(k[1]),sum(k[2]),*v) for k,v in rows.items()).items()):print(k,n)
    Path(__file__).with_name('canonical-stars.txt').write_text(''.join(str((k,*rows[k]))+'\n' for k in sorted(rows)))
