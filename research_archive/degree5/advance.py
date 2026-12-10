"""Run the refined solver on specified remaining families, saving each result."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor,as_completed
import argparse,subprocess
root=Path(__file__).resolve().parent

def records():
    previous={}
    for p in sorted(root.glob('pass-*.out')):
        for line in p.read_text().splitlines():
            if 'WITNESS' in line:raise RuntimeError(str(p))
            i,n,c,l,s=line.split()
            if s not in ('pending','excluded'):raise ValueError(line)
            idx=int(i)
            if idx not in previous or s=='excluded' or (previous[idx][-1]=='pending' and int(c)>int(previous[idx][2])):
                previous[idx]=(i,n,c,l,s)
    return previous

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('app');parser.add_argument('limit',type=int);parser.add_argument('name')
    parser.add_argument('--jobs',type=int,default=4);parser.add_argument('--q',type=int,nargs='*')
    parser.add_argument('--low',type=int,default=0);parser.add_argument('--high',type=int,default=215)
    args=parser.parse_args()
    states=[s.split() for s in (root/'状态.txt').read_text().splitlines() if not s.startswith('#')]
    earlier=records()
    ids=[]
    for i,a,k,q,n,steps,l,*method,fate in states:
        j=int(i)
        if j<args.low or j>args.high or fate=='excluded':continue
        if args.q and int(q) not in args.q:continue
        if j in earlier and (earlier[j][-1]=='excluded' or int(earlier[j][2])>=args.limit):continue
        ids.append((int(n),j))
    def execute(i):
        return subprocess.run([args.app,root/'six.txt',str(i),str(i),str(args.limit)],capture_output=True,text=True,check=True).stdout
    log=root/f'pass-{args.name}.out'
    with log.open('a') as out,ThreadPoolExecutor(max_workers=args.jobs) as pool:
        todo=[pool.submit(execute,i) for size,i in sorted(ids)]
        for future in as_completed(todo):
            line=future.result()
            if not line:raise RuntimeError('empty output')
            out.write(line);out.flush()
            if 'WITNESS' in line:
                for task in todo:task.cancel()
                print(line,flush=True);break
if __name__=='__main__':main()
