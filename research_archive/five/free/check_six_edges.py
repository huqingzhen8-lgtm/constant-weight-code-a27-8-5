"""Audit degree5/six.txt from scratch by partitioning the 15 labelled edges.
Only at the very end compare with the orbits expanded from the input file.
No call to the original enumerator or a graph canonicalizer.
"""
from collections import Counter
from itertools import combinations, permutations
from pathlib import Path

labels=range(6)
edge_list=list(combinations(labels,2))
edge_num={pair:i for i,pair in enumerate(edge_list)}
by_edge=[[] for _ in edge_list]
for size in (2,3,4,5):
    for row in combinations(labels,size):
        edges=sum(1<<edge_num[pair] for pair in combinations(row,2))
        mask=sum(1<<i for i in row)
        for pair in combinations(row,2):
            by_edge[edge_num[pair]].append((row,edges,mask))

def labelled(adj):
    target=(5+adj,6,6,6,6,6)
    residual=list(target)
    used_in_leave=[0]*6
    limit=(1 if adj else 5,1,1,1,1,1)
    chosen=[]
    layouts=set()
    def dfs(unclaimed):
        if not unclaimed:
            remaining=27-len(chosen)-sum(residual)
            if remaining>=0:
                rows=chosen+[1<<i for i,n in enumerate(residual) for _ in range(n)]+[0]*remaining
                state=tuple(sorted(rows))
                assert state not in layouts
                layouts.add(state)
            return
        low=unclaimed&-unclaimed
        edge=low.bit_length()-1
        a,b=edge_list[edge]
        if used_in_leave[a]<limit[a] and used_in_leave[b]<limit[b]:
            used_in_leave[a]+=1
            used_in_leave[b]+=1
            dfs(unclaimed^low)
            used_in_leave[a]-=1
            used_in_leave[b]-=1
        for block,edges,mask in by_edge[edge]:
            if edges&unclaimed!=edges or any(residual[i]==0 for i in block):
                continue
            chosen.append(mask)
            for i in block:residual[i]-=1
            dfs(unclaimed^edges)
            for i in block:residual[i]+=1
            chosen.pop()
    dfs((1<<15)-1)
    return layouts

def check(path):
    raw=[list(map(int,line.split())) for line in path.read_text().splitlines()]
    assert [r[0] for r in raw]==list(range(len(raw))) and all(r[1] in (0,1) and len(r)==29 for r in raw)
    for adj in (0,1):
        states=labelled(adj)
        total=len(states)
        tables=[[sum(1<<p[i] for i in labels if b>>i&1) for b in range(64)] for p in permutations(labels) if adj or p[0]==0]
        count=0
        sizes=Counter()
        histogram=Counter()
        for index,flag,*rows in raw:
            if flag!=adj:continue
            expanded={tuple(sorted(table[m] for m in rows)) for table in tables}
            assert expanded<=states,(index,expanded-states)
            states-=expanded
            count+=1
            sizes[len(expanded)]+=1
            q=120-sum(m.bit_count()*(5-m.bit_count()) for m in rows)
            histogram[q]+=1
        assert not states,(adj,len(states),next(iter(states)))
        print('adjacent',adj,'labelled',total,'classes',count,'counts by q',sorted(histogram.items()),'orbit sizes',sorted(sizes.items()))
if __name__=='__main__':
    if not __debug__: raise RuntimeError('Assertions must be enabled')
    check(Path(__file__).resolve().parents[2]/'degree5/six.txt')
