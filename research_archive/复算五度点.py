"""Replay closed cases or inspect an individual unclosed case with a node budget."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
root=Path(__file__).resolve().parent/'degree5'

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--case',type=int,choices=range(216),metavar='0..215')
    p.add_argument('--limit',type=int,help='node limit for a specified case, 0 means exhaustive')
    p.add_argument('--jobs',type=int,default=3)
    args=p.parse_args()
    if args.limit is not None and (args.case is None or args.limit<0):p.error('use --case with a nonnegative --limit')
    if not __debug__:raise RuntimeError('Enable Python assertions.')
    compiler=shutil.which('clang++') or shutil.which('g++')
    if not compiler:raise RuntimeError('C++17 compiler required')
    states=[line.split() for line in (root/'状态.txt').read_text().splitlines() if not line.startswith('#')]
    assert [int(s[0]) for s in states]==list(range(216))
    with TemporaryDirectory(prefix='packing27-r5-') as tmp:
        wd=Path(tmp)
        shutil.copy(root/'six.py',wd)
        subprocess.run([sys.executable,wd/'six.py'],check=True)
        assert (wd/'six.txt').read_bytes()==(root/'six.txt').read_bytes()
        for file,app in [('fill.cpp','base'),('refined.cpp','refined'),('bounded.cpp','bounded')]:
            subprocess.run([compiler,'-std=c++17','-O3',root/file,'-o',wd/app],check=True)
        def check(state):
            i,_,_,_,n,steps,leaves,app,fate=state
            limit=args.limit if args.limit is not None else (0 if fate=='excluded' else int(steps))
            binary='bounded' if app in ('short','second') else app
            command=[wd/binary,wd/'six.txt',i,i,str(limit)]
            if app=='short':command.append('1')
            if app=='second':command.append('8')
            result=subprocess.run(command,check=True,capture_output=True,text=True).stdout.strip()
            if 'WITNESS' in result:print(result,flush=True);raise RuntimeError('Witness encountered')
            if args.limit is None:
                assert result.split()==[i,n,steps,leaves,fate],result
            return result
        if args.case is not None:
            print(check(states[args.case]))
            return
        tasks=[s for s in states if s[-1]=='excluded']
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for i,answer in enumerate(pool.map(check,tasks),1):
                if i%10==0:print('rechecked',i,flush=True)
        print('confirmed excluded',len(tasks),'open',len(states)-len(tasks))
if __name__=='__main__':main()
