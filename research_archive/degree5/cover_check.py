"""Check all labelled six-point patterns by independently partitioning edges of K6."""
from itertools import combinations, permutations
from collections import Counter
from pathlib import Path
import sys
points=tuple(range(6))
edges=list(combinations(points,2))
incident=[sum(1<<k for k,e in enumerate(edges) if v in e) for v in points]
cliques=[[] for _ in edges]
for mask in range(64):
    if 2<=mask.bit_count()<=5:
        pairs=sum(1<<i for i,(a,b) in enumerate(edges) if mask>>a&1 and mask>>b&1)
        for i in range(15):
            if pairs>>i&1:cliques[i].append((pairs,mask))

def all_labelled(adj):
    target=[6]*6
    if not adj:target[0]=5
    def split(left,blocks):
        if not left:
            remainder=[target[i]-sum(m>>i&1 for m in blocks) for i in points]
            if min(remainder)<0:return
            total=sum(remainder)+len(blocks)
            if total<=27:
                singleton=[1<<i for i,n in enumerate(remainder) for _ in range(n)]
                yield bytes(sorted(blocks+singleton+[0]*(27-total)))
            return
        first=(left&-left).bit_length()-1
        for subset,block in cliques[first]:
            if left&subset==subset:
                yield from split(left^subset,blocks+[block])
    for missing in range(1<<15):
        if all((missing&incident[i]).bit_count()<=1 for i in points if adj or i):
            yield from split(((1<<15)-1)^missing,[])

def check(path):
    data=[list(map(int,line.split())) for line in path.read_text().splitlines()]
    assert [r[0] for r in data]==list(range(216))
    for adj in (0,1):
        maps=[[sum(1<<p[i] for i in points if m>>i&1) for m in range(64)]
              for p in permutations(points) if adj or p[0]==0]
        expanded=set()
        classes=0
        for idx,kind,*rows in data:
            if kind!=adj:continue
            orbit={bytes(sorted(p[m] for m in rows)) for p in maps}
            assert not orbit&expanded
            expanded.update(orbit)
            classes+=1
        counted=0
        for rows in all_labelled(adj):
            expanded.remove(rows)
            counted+=1
        assert not expanded
        print('adjacent',adj,'classes',classes,'labelled',counted,flush=True)
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Assertions required')
    check(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name('six.txt'))
