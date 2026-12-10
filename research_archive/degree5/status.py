"""Collect the largest completed or attempted search for each six-point pattern."""
from collections import Counter
from pathlib import Path
from sweep import previous
from advance import records as refined_records

def summarize():
    root=Path(__file__).resolve().parent
    result=previous()
    method=['base']*216
    for j,row in refined_records().items():
        old=result[j]
        if row[-1]=='excluded' and (old[-1]!='excluded' or int(row[2])<old[2]):
            result[j]=(*map(int,row[:4]),row[4])
            method[j]='refined'
        elif old[-1]=='pending' and row[-1]=='pending':
            result[j]=(*map(int,row[:4]),row[4])
            method[j]='refined'
    for f in sorted(root.glob('bound-*.out')):
        for line in f.read_text().splitlines():
            if 'WITNESS' in line:raise RuntimeError(str(f))
            idx,n,c,l,state=line.split()
            i=int(idx)
            if state=='excluded' or result[i][-1]!='excluded':
                method[i]='bounded'
                result[i]=(i,int(n),int(c),int(l),state)
    for f in sorted(root.glob('dual-*.out')):
        for line in f.read_text().splitlines():
            if 'WITNESS' in line:raise RuntimeError(str(f))
            idx,n,c,l,state=line.split()
            i=int(idx)
            if state=='excluded' or result[i][-1]!='excluded':
                method[i]='second' if i<177 else 'short'
                result[i]=(i,int(n),int(c),int(l),state)
    counts=Counter()
    pending=[]
    records=['# 编号  两五度点同组(1是0否)  H内缺对数  H与S之间缺对数  候选数  搜索节点数  完整选择数  求解程序  状态']
    cases=(root/'six.txt').read_text().splitlines()
    assert len(cases)==216 and len(result)==216
    for line in cases:
        i,adj,*h=map(int,line.split())
        k=15-sum(m.bit_count()*(m.bit_count()-1)//2 for m in h)
        q=6+4*(1-adj)-2*k
        assert q==120-sum(m.bit_count()*(5-m.bit_count()) for m in h)
        idx,candidates,nodes,leaves,fate=result[i]
        assert i==idx
        counts[adj,q,fate]+=1
        if fate=='pending':pending.append((i,q))
        records.append(' '.join(map(str,[i,adj,k,q,candidates,nodes,leaves,method[i],fate])))
    (root/'状态.txt').write_text('\n'.join(records)+'\n')
    for a,q in sorted({(a,q) for a,q,_ in counts}):
        print('adjacent',a,'missing',q,'excluded',counts[a,q,'excluded'],'pending',counts[a,q,'pending'])
    print('total excluded',216-len(pending),'pending',len(pending))
    print('pending q<=4',[(i,q) for i,q in pending if q<=4])
if __name__=='__main__':summarize()
