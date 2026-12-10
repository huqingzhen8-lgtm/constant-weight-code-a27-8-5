"""Test splitting each pair of projected rows without imposing an involution.
A 5-support may repeat one actual point within its two copies. An anchored
4-support may not: both copies already share their anchor.
"""
from itertools import combinations
from pathlib import Path
from collections import defaultdict,Counter

def bits(m):
    return [i for i in range(m.bit_length()) if m>>i&1]

def xor_correct(rows, active, edges):
    basis={}
    for i,j,columns in edges:
        pin=columns & active[i]
        assert pin==columns&active[j]
        variables=pin or columns
        expr=variables<<(13*i) | variables<<(13*j)
        value=1
        while expr:
            p=expr.bit_length()-1
            if p not in basis:
                basis[p]=expr,value
                break
            row,b=basis[p]
            expr^=row;value^=b
        if expr==0 and value:return False
    return True

def solve(rows):
    edges=[]
    graph=defaultdict(set)
    for i,j in combinations(range(len(rows)),2):
        m=rows[i]&rows[j]
        assert m.bit_count()<=2
        if m.bit_count()==2:
            edges.append((i,j,m))
            for a in bits(m):
                graph[i,a].add((j,a));graph[j,a].add((i,a))
    # Repeating one point is forced throughout its component. An isolated
    # cell cannot change any double-pair equation and can be ignored.
    todo=set(graph);parts=[]
    while todo:
        p=todo.pop();stack=[p];comp={p}
        while stack:
            x=stack.pop()
            for z in graph[x]:
                if z in todo:
                    comp.add(z);todo.remove(z);stack.append(z)
        if all(rows[i].bit_count()==5 for i,j in comp):parts.append(comp)
    checked=0
    active=[0]*len(rows)
    def choose(k):
        nonlocal checked
        if k==len(parts):
            checked+=1
            if xor_correct(rows,active,edges):return tuple(active)
            return None
        ans=choose(k+1)
        if ans is not None:return ans
        if all(active[i]==0 for i,c in parts[k]):
            for i,c in parts[k]:active[i]=1<<c
            ans=choose(k+1)
            for i,c in parts[k]:active[i]=0
            return ans
    result=choose(0)
    return len(parts),checked,result

def run(root):
    n=0
    for v in (3,4,7,8,9,13):
        path=root/f'proof-{v}.txt'
        for i,line in enumerate(path.read_text().splitlines()):
            mult,*rows=map(int,line.split())
            k,num,result=solve(rows);n+=num
            print('v',v,'class',i+1,'count',mult,'switch_components',k,'checks',num,'consistent',result)
    print('checked',n)
if __name__=='__main__':
    import sys
    run(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).parent)
