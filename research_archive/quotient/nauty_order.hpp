#pragma once
#include "nauty.h"

using Rows=std::array<unsigned short,16>;
int pop(unsigned s){return __builtin_popcount(s);}
Rows canonical(int t,int k,const Rows& rows){
    graph g[32]{},canon[32]{};
    int lab[32],ptn[32],orbits[32];
    int n=t+k;
    for(int i=0;i<n;++i){lab[i]=i;ptn[i]=(i!=t-1&&i!=n-1);}
    for(int r=0;r<k;++r)for(int j=0;j<t;++j)if((rows[r]>>j)&1)ADDONEEDGE(g,j,t+r,1);
    static DEFAULTOPTIONS_GRAPH(options);
    options.getcanon=TRUE;options.defaultptn=FALSE;
    statsblk stats;
    densenauty(g,lab,ptn,orbits,&options,&stats,1,n,canon);
    if(stats.errstatus)throw std::runtime_error("nauty error");
    Rows key{};
    for(int i=0;i<k;++i)for(int j=0;j<t;++j)if(ISELEMENT(GRAPHROW(canon,t+i,1),j))key[i]|=1u<<j;
    for(int i=0;i<k;++i)if(pop(key[i])!=pop(rows[lab[t+i]-t]))throw std::logic_error("bad canonical labelling");
    return key;
}
