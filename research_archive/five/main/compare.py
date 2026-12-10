"""Map each of the 29 labelled representatives to the independent S5 catalogue."""
from pathlib import Path
import sys
from collections import defaultdict
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'audit'))
from skeletons import canonical,enumerate_stars

def compare():
    groups=defaultdict(list)
    for line in (root/'main/cases.txt').read_text().splitlines():
        i,a,b,*data=map(int,line.split())
        triples=data[:b]; c=data[b:b+5]; d=data[b+5:b+10]; deficient=data[-1]
        pairs=[('T',t) for t in triples]+[('S',j) for j,x in enumerate(c) for _ in range(2*x)]
        mark=('-',0) if deficient<0 else (pairs[deficient] if deficient<len(pairs) else ('F',0))
        groups[canonical(a,triples,c,d,mark)].append(i)
    assert groups.keys()==enumerate_stars().keys()
    print('correspondence',sorted(groups.values()))
    print('unreduced',sum(map(len,groups.values())),'reduced',len(groups))
if __name__=='__main__':compare()
