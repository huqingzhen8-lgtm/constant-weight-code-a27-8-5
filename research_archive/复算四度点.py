"""Rebuild both exhaustive searches. Python 3.10+, g++ or clang++ (C++17)."""
from collections import Counter
from itertools import combinations
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import shutil

root=Path(__file__).resolve().parent/'degree4'
compiler=shutil.which('clang++') or shutil.which('g++')
if not compiler or not __debug__:raise RuntimeError('Use a C++17 compiler and enable Python assertions')

def execute(*cmd):
    return subprocess.run(cmd,check=True,text=True,capture_output=True).stdout

def audit(work):
    for base in ('ten','matching_first','complete','recheck'):
        execute(compiler,'-O3','-std=c++17',root/(base+'.cpp'),'-o',work/base)
    a,b=work/'ten.txt',work/'matching.txt'
    print(execute(work/'ten',a).splitlines()[-1],flush=True)
    print(execute(work/'matching_first',b).strip(),flush=True)
    counts=Counter()
    for index,line in enumerate(a.read_text().splitlines()):
        i,k,*blocks=map(int,line.split())
        assert len(blocks)==28 and index==i
        assert all(0<m<1024 and m.bit_count()<=5 for m in blocks)
        assert all((x&y).bit_count()<=1 for x,y in combinations(blocks,2))
        assert all(sum(m>>j&1 for m in blocks)==6 for j in range(10))
        leave=[(u,v) for u,v in combinations(range(10),2) if not any(m>>u&1 and m>>v&1 for m in blocks)]
        assert len(leave)==k and len({x for pair in leave for x in pair})==2*k
        counts[k]+=1
    assert [counts[k] for k in range(6)]==[126,2339,14742,30466,17282,1299]
    print('degree and pair checks passed:',sum(counts.values()),flush=True)
    first=execute(work/'complete',a,'0','66253','0').splitlines()
    assert len(first)==66254
    leaves=0
    for idx,line in enumerate(first):
        i,k,num,nodes,n,status=line.split()
        assert int(i)==idx and status=='excluded'
        leaves+=int(n)
    assert leaves==1221
    print('first search:',leaves,'complete selections, 0 extensions',flush=True)
    second=execute(work/'recheck',b)
    print(second.strip(),flush=True)
    assert 'checked 66254 calls' in second and 'complete selections 1221 no survivor' in second

if __name__=='__main__':
    with TemporaryDirectory(prefix='packing27-r4-') as tmp:audit(Path(tmp))
