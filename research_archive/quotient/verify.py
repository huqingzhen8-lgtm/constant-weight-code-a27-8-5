"""Check odd parity witnesses over row-column cells directly, without fixing signs.
Run with Python 3.10+. Optional argument is the directory containing proof-*.txt.
"""
from itertools import combinations
from collections import Counter
from pathlib import Path
import sys

def bits(m):
    return [i for i in range(m.bit_length()) if (m>>i)&1]

def contradiction(rows):
    basis={}
    dependencies=[]
    for i,j in combinations(range(len(rows)),2):
        inter=rows[i]&rows[j]
        assert inter.bit_count()<=2
        if inter.bit_count()!=2:continue
        cells={(r,c) for r in (i,j) for c in bits(inter)}
        equations={(i,j)}
        while cells:
            pivot=max(cells)
            if pivot not in basis:
                basis[pivot]=cells,equations
                break
            old,comb=basis[pivot]
            cells=cells^old
            equations=equations^comb
        if not cells:
            if len(equations)==9:return sorted(equations)
            dependencies.append(equations)
    # A short witness can also be a sum of several basis dependencies.
    mask=set()
    for k in range(1,1<<len(dependencies)):
        mask.symmetric_difference_update(dependencies[(k&-k).bit_length()-1])
        if len(mask)==9:return sorted(mask)
    raise ValueError("no nine-equation contradiction")

def verify(rows,eqs):
    counts=Counter()
    assert len(eqs)==9 and len(set(eqs))==len(eqs)
    for i,j in eqs:
        common=set(bits(rows[i]))&set(bits(rows[j]))
        assert len(common)==2 and i<j
        for cell in ((r,c) for r in (i,j) for c in common):counts[cell]+=1
    assert all(n%2==0 for n in counts.values())

def check_one(rows):
    # The single fixed point must meet twelve different moving cycles.
    # An orbit through it uses four columns. A fixed block uses two.
    assert len(rows)==13
    deg=[sum(m>>i&1 for m in rows) for i in range(13)]
    assert sorted(deg) in ([5]*13,[4]+[5]*11+[6])
    used=Counter(p for r in rows for p in combinations(bits(r),2))
    assert max(used.values())<=2
    options=[]
    for k in (2,4):
        for group in combinations(range(13),k):
            m=sum(1<<x for x in group)
            if any(deg[x]>=6 for x in group):continue
            if any(used[e] >= k//2 for e in combinations(group,2)):continue
            if any((r&m).bit_count()>2 for r in rows):continue
            options.append(m)
    # Ignore all sign tests and allow every disjoint union of possible parts.
    unions={0}
    for m in options:unions|={u|m for u in unions if not u&m}
    return max(u.bit_count() for u in unions)

def run(root,archive,relaxed=False):
    total=0
    output=[]
    cases=[(3,172800),(4,1920),(7,6),(8,24),(9,18)]
    if relaxed:cases.append((13,1))
    for v,expected in cases:
        lines=(root/f'proof-{v}.txt').read_text().splitlines()
        subtotal=0
        for idx,line in enumerate(lines):
            n,*rows=map(int,line.split())
            assert sum(m.bit_count()==5 for m in rows)==v
            certificate=contradiction(rows)
            verify(rows,certificate)
            output.append(f'v={v} case={idx+1} copies={n} rows={rows}\nodd XOR ({len(certificate)} equations): '+ ' '.join(f'{i+1}-{j+1}' for i,j in certificate))
            subtotal+=n
        assert subtotal==expected
        total+=subtotal
    print('full signed-orbit contradictions:',total,'before equivalence,',len(output),'after')
    prefix='v-' if relaxed else 'signable-'
    one=(root/(prefix+'13.txt')).read_text().splitlines()
    assert len(one)==(944 if relaxed else 48) and not (root/(prefix+'14.txt')).read_text().strip()
    assert len(output)==(10 if relaxed else 9)
    widths=Counter(check_one(list(map(int,row.split()))) for row in one)
    print('one fixed point: maximum covered cycles -> number of types',sorted(widths.items()))
    if relaxed:assert widths[12]==1 and max(widths)==12
    else:assert max(widths)<12
    if archive:
        raw=(Path(__file__).resolve().parents[1]/'five'/'main'/'parity.txt').read_text().splitlines()
        assert len(raw)==648
        for line in raw:
            _,*rows=map(int,line.split())
            verify(rows,contradiction(rows))
        print('independent fixed-first check:',len(raw),'contradictions')
    (root/'odd-xor.txt').write_text('\n\n'.join(output)+'\n')

if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions must be enabled')
    run(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parent,len(sys.argv)==1,'--relaxed' in sys.argv)
