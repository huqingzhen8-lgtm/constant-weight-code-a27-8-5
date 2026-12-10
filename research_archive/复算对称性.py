"""Reproduce the finite parts of the symmetry argument without external libraries.
Python >= 3.10 and clang++ or g++ with unsigned __int128 support.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import shutil
import subprocess
import sys

if not __debug__:raise RuntimeError('Please enable Python assertions.')
root=Path(__file__).resolve().parent
q=root/'quotient'
env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1',PYTHONOPTIMIZE='')

def run(*cmd):
    r=subprocess.run(cmd,check=True,env=env,text=True,capture_output=True)
    return r.stdout.strip()

def check(work):
    compiler=shutil.which('clang++') or shutil.which('g++')
    if not compiler:raise RuntimeError('A C++17 compiler is required')
    for tool in ('catalog','extend13','stars'):
        run(compiler,'-O3','-std=c++17',q/(tool+'.cpp'),'-o',work/tool)
    print('Checking permutations of prime order 5 and involutions fixing 7 points',flush=True)
    print(run(sys.executable,root/'orbits/check5.py'),flush=True)
    copies=work/'involutions'
    copies.mkdir()
    for name in ('fixed7.py','check7_coverage.py','check7.py'):
        shutil.copy(root/'involutions'/name,copies/name)
    print(run(sys.executable,copies/'fixed7.py'))
    print(run(sys.executable,copies/'check7_coverage.py'))
    out=run(sys.executable,copies/'check7.py')
    assert out.splitlines()==[f'{i} False' for i in range(23)]
    print('All 23 cases excluded',flush=True)
    for t,levels in [(11,[1,3,6,14]),(12,[1,3,9,36,184,935,3069,4406,2208]),(13,[1,3,12,63,639,8868,108840])]:
        lines=run(work/'catalog',str(t),str(len(levels)),work/f't{t}-').splitlines()
        assert [int(line.split()[-1]) for line in lines]==levels
        print('cycles',t,'catalogue sizes',levels,flush=True)
    log=run(work/'extend13',work/'t13-7.txt','0','108840',work/'v-','relaxed')
    assert log.endswith('rows 13 types 944\nrows 14 types 0')
    print('\n'.join(log.splitlines()[-3:]),flush=True)
    for f,v in [(1,13),(3,7),(3,8),(3,9),(5,3),(5,4)]:
        data=work/(f'v-{v}.txt' if f==1 else f't{(27-f)//2}-{v}.txt')
        target=work/f'proof-{v}.txt'
        line=run(work/'stars',str(f),str(v),data,target,'relaxed')
        if 'WITNESS' in line:raise RuntimeError(line)
        assert line.endswith('no witness')
        assert target.read_bytes()==(q/'relaxed'/target.name).read_bytes()
        print(line,flush=True)
    print(run(sys.executable,q/'verify.py',work,'--relaxed'),flush=True)
    assert (work/'odd-xor.txt').read_bytes()==(q/'relaxed/odd-xor.txt').read_bytes()
    extra=run(sys.executable,q/'relaxed/independent.py',work)
    assert extra.count('consistent None')==10 and extra.endswith('checked 35')
    print('35 splitting patterns excluded. Reproduction complete.',flush=True)

if __name__=='__main__':
    with TemporaryDirectory(prefix='packing27-') as tmp:check(Path(tmp))
