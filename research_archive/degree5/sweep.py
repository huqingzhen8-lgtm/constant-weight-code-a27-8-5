"""Retest open indices only, storing each finished or capped search separately."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import subprocess,sys

root=Path(__file__).resolve().parent

def previous():
    data={}
    for path in sorted(root.glob('*.log')):
        for line in path.read_text().splitlines():
            fields=line.split()
            if 'WITNESS' in line:raise RuntimeError('Witness recorded in '+str(path))
            if len(fields)!=5 or fields[-1] not in ('pending','excluded'):continue
            i,n,c,l=map(int,fields[:4])
            if i not in data or fields[-1]=='excluded' or (data[i][-1]=='pending' and c>data[i][2]):
                data[i]=(i,n,c,l,fields[-1])
    return data

def run():
    app,budget,path=sys.argv[1:]
    prior=previous()
    ids=sorted([r[0] for r in prior.values() if r[-1]=='pending' and r[2]<int(budget)],key=lambda i:prior[i][1])
    def worker(i):
        cmd=[app,str(root/'six.txt'),str(i),str(i),budget]
        result=subprocess.run(cmd,check=True,text=True,capture_output=True).stdout
        if not result:raise RuntimeError('empty result')
        return result
    with (root/path).open('a') as out, ThreadPoolExecutor(max_workers=4) as pool:
        for line in pool.map(worker,ids):
            out.write(line);out.flush()
            if 'WITNESS' in line:print(line,flush=True);break
if __name__=='__main__':run()
