"""Usage: python3 核验构造.py 文件名   (27-bit rows, or rows of 5 labels 1..27)."""
import itertools
import sys
from collections import Counter, defaultdict
from pathlib import Path

def verify(path):
    blocks=[]
    for line in Path(path).read_text().splitlines():
        line=line.strip()
        if not line or line.startswith('#'):continue
        if len(line)==27 and set(line)<=set('01'):
            block=tuple(i for i,b in enumerate(line,1) if b=='1')
        else:
            block=tuple(sorted(map(int,line.split())))
        if len(set(block))!=5 or len(block)!=5 or not all(1<=x<=27 for x in block):
            raise ValueError(block)
        blocks.append(block)
    if len(set(blocks))!=len(blocks):raise ValueError('duplicate blocks')
    owners=defaultdict(list);degrees=Counter()
    for i,block in enumerate(blocks,1):
        degrees.update(block)
        for pair in itertools.combinations(block,2):owners[pair].append(i)
    conflicts={str(k):v for k,v in sorted(owners.items()) if len(v)>1}
    print('groups',len(blocks),'degrees',dict(sorted(Counter(degrees[i] for i in range(1,28)).items())),
          'distinct pairs',len(owners),'repeated pairs and row numbers',conflicts,
          'valid packing',not conflicts)
if __name__=='__main__':verify(sys.argv[1])
