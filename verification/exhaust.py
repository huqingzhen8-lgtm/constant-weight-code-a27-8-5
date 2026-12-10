"""Run every listed pattern with no time, node or memory cut-off."""
from concurrent.futures import ThreadPoolExecutor,as_completed
from pathlib import Path
import argparse,subprocess

def run(binary,data,log,jobs,indices):
    logs={}
    def work(i):
        p=subprocess.run([binary,data,str(i)],text=True,capture_output=True)
        if p.returncode or not p.stdout.endswith(' excluded\n'):
            raise RuntimeError((i,p.returncode,p.stdout,p.stderr))
        index,n,steps,leaves,state=p.stdout.split()
        if int(index)!=i or int(steps)<1 or state!='excluded':raise RuntimeError(p.stdout)
        return p.stdout
    with log.open('w') as out,ThreadPoolExecutor(max_workers=jobs) as pool:
        batch={pool.submit(work,i):i for i in indices}
        for future in as_completed(batch):
            try:line=future.result()
            except Exception:
                for task in batch:task.cancel()
                raise
            i=batch[future];logs[i]=line
            out.write(line);out.flush()
            if len(logs)%20==0 or len(logs)==len(indices):print('completed',len(logs),'of',len(indices),flush=True)
    if sorted(logs)!=sorted(indices):raise RuntimeError('incomplete')
    log.write_text(''.join(logs[i] for i in sorted(logs)))

if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('binary',type=Path);ap.add_argument('data',type=Path);ap.add_argument('log',type=Path)
    ap.add_argument('--jobs',type=int,default=4)
    a=ap.parse_args()
    order=sorted(range(216),key=lambda i: (not(i<17 or 177<=i<=185),i%7,i))
    run(a.binary.resolve(),a.data,a.log,a.jobs,order)
