"""Self-contained replay of the A(27,8,5) computation. Requires Python 3.10+ and C++17."""
import argparse
from collections import Counter
from itertools import combinations
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from exhaust import run as exhaust
from cover_check import check as check_six

root=Path(__file__).resolve().parent

def execute(*args):
    result=subprocess.run(args,capture_output=True,text=True)
    if result.returncode:raise RuntimeError((args,result.returncode,result.stdout,result.stderr))
    return result.stdout

def check_lower():
    rows=(root/'lower31.txt').read_text().split()
    assert len(rows)==31 and all(len(w)==27 and set(w)=={'0','1'} and w.count('1')==5 for w in rows)
    points=[[i for i,b in enumerate(w) if b=='1'] for w in rows]
    pairs=[pair for block in points for pair in combinations(block,2)]
    assert len(set(pairs))==len(pairs)==310
    print('lower bound: 31 blocks, 310 different pairs',flush=True)

def four(wd):
    basic,other=wd/'ten.txt',wd/'matching.txt'
    print(execute(wd/'ten',basic).splitlines()[-1],flush=True)
    print(execute(wd/'matching_first',other).strip(),flush=True)
    sizes=Counter()
    for idx,line in enumerate(basic.read_text().splitlines()):
        i,k,*rows=map(int,line.split())
        assert i==idx and len(rows)==28 and all(0<m<1024 and m.bit_count()<=5 for m in rows)
        assert all((a&b).bit_count()<=1 for a,b in combinations(rows,2))
        assert all(sum(m>>j&1 for m in rows)==6 for j in range(10))
        missing=[(i,j) for i,j in combinations(range(10),2) if not any((m>>i&1) and (m>>j&1) for m in rows)]
        assert len(missing)==k and len(set(x for pair in missing for x in pair))==2*k
        sizes[k]+=1
    assert [sizes[k] for k in range(6)]==[126,2339,14742,30466,17282,1299]
    print('degree-four projections checked',sum(sizes.values()),flush=True)
    original=execute(wd/'complete4',basic,'0','66253','0').splitlines()
    assert len(original)==66254
    leaves=0
    for index,line in enumerate(original):
        i,k,options,nodes,complete,answer=line.split()
        assert int(i)==index and answer=='excluded'
        leaves+=int(complete)
    assert leaves==1221
    print('degree four: 1221 final selections, no valid partition',flush=True)
    rerun=execute(wd/'recheck',other)
    assert 'checked 66254 calls' in rerun and 'complete selections 1221 no survivor' in rerun
    print('degree four recheck:',rerun.splitlines()[-1],flush=True)

def five(wd,args):
    copy=wd/'six.py'
    shutil.copy(root/'six.py',copy)
    print(execute(sys.executable,copy).strip(),flush=True)
    data=wd/'six.txt'
    assert data.read_bytes()==(root/'six.txt').read_bytes()
    check_six(data)
    if args.classify:return
    indices=list(range(216)) if args.case is None else [args.case]
    output=wd/'five-output.txt'
    exhaust(wd/'complete5',data,output,args.jobs,indices)
    expected=(root/'complete5.log').read_text().splitlines()
    observed=output.read_text().splitlines()
    assert len(expected)==216
    assert observed==[expected[i] for i in indices]
    print('degree five: checked',len(observed),'patterns against the reference counts',flush=True)

def main():
    if not __debug__:raise RuntimeError('Python assertions are required; run without -O')
    ap=argparse.ArgumentParser()
    ap.add_argument('--jobs',type=int,default=4,help='number of independent single-threaded searches')
    ap.add_argument('--case',type=int,metavar='0..215',help='run only the specified degree-five case')
    ap.add_argument('--classify',action='store_true',help='check lower bound and both projection catalogues, including the degree-four completion')
    ap.add_argument('--lower',action='store_true',help='verify the 31-block construction only')
    args=ap.parse_args()
    if args.jobs<1 or (args.case is not None and not 0<=args.case<216):ap.error('invalid job count or index')
    check_lower()
    if args.lower:return
    compiler=shutil.which('clang++') or shutil.which('g++')
    if not compiler:raise RuntimeError('C++17 compiler required')
    with TemporaryDirectory(prefix='D27-check-') as work:
        wd=Path(work)
        binaries=['ten','matching_first','complete4','recheck'] if args.case is None else []
        if not args.classify:binaries.append('complete5')
        for name in binaries:execute(compiler,'-O3','-std=c++17',root/(name+'.cpp'),'-o',wd/name)
        if args.case is None:four(wd)
        five(wd,args)
    if args.case is None and not args.classify:print('Upper and lower bounds agree: A(27,8,5) = 31')
if __name__=='__main__':main()
