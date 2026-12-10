// Exhaust all ways to retain exactly 30-m lines of AG(2,5) on 25 of 27 points.
// clang++ -O3 -std=c++17 affine_overlap.cpp -o /tmp/affine_overlap
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <set>
#include <vector>
int repeat_target=1;
using U=uint32_t;
using std::vector;
int pc(U x){return __builtin_popcount(x);}
int low(U x){return __builtin_ctz(x);}
U bit(int p){return 1u<<p;}
int point(int x,int y){return (x%5)+5*(y%5);}
struct Candidate { U points, required; };
struct Clique {
    vector<U> kept,chosen; uint64_t terminals=0;
    bool checkExtra(){
        ++terminals;
        vector<U> packing=kept;packing.insert(packing.end(),chosen.begin(),chosen.end());
        if(packing.size()!=31)abort();
        int deg[27]{};U used[27]{};
        for(U b:packing)for(U m=b;m;m&=m-1){int a=low(m);++deg[a];used[a]|=b;}
        U available=0;for(int a=0;a<27;++a)if(deg[a]<6)available|=bit(a);
        for(U extra=available;extra;extra=(extra-1)&available)if(pc(extra)==5){
            int err=0;
            for(U m=extra;m;m&=m-1)err+=pc(used[low(m)]&(m&(m-1)));
            if(err<=repeat_target){
                std::cout<<"CANDIDATE "<<err<<" repeated pairs"<<std::endl;
                packing.push_back(extra);
                for(U b:packing){for(int i=0;i<27;++i)std::cout<<((b>>i)&1u);std::cout<<'\n';}
                return true;
            }
        }
        return false;
    }
    vector<vector<unsigned char>> adj;
    vector<U> blocks;
    vector<int> solution;
    uint64_t nodes=0;
    bool find(const vector<int>& p,int k){
        ++nodes;
        if(k==0)return checkExtra();
        if((int)p.size()<k)return false;
        vector<int> pool=p, order,bound;
        for(int color=1;!pool.empty();++color){
            vector<int> remaining, independent;
            for(int v:pool){
                bool ok=true;
                for(int w:independent)if(adj[v][w]){ok=false;break;}
                if(ok){independent.push_back(v);order.push_back(v);bound.push_back(color);}
                else remaining.push_back(v);
            }
            pool.swap(remaining);
        }
        for(int i=(int)order.size()-1;i>=0;--i){
            if(bound[i]<k)return false;
            int v=order[i];
            vector<int> next;
            for(int j=0;j<i;j++)if(adj[v][order[j]])next.push_back(order[j]);
            chosen.push_back(blocks[v]);if(find(next,k-1))return true;chosen.pop_back();
        }
        return false;
    }
    bool solve(vector<U> b,int k){
        blocks=std::move(b);
        int n=blocks.size();
        adj.assign(n,vector<unsigned char>(n));
        vector<int> deg(n);
        for(int i=0;i<n;i++)for(int j=0;j<i;j++){
            if(pc(blocks[i]&blocks[j])<=1){adj[i][j]=adj[j][i]=1;deg[i]++;deg[j]++;}
        }
        vector<int> p(n); std::iota(p.begin(),p.end(),0);
        std::sort(p.begin(),p.end(),[&](int i,int j){return deg[i]>deg[j];});
        return find(p,k);
    }
};
int main(int argc,char**argv){
    if(argc!=2 && argc!=3){std::cerr<<"supply m (0..15)\n";return 2;}
    if(argc==3)repeat_target=atoi(argv[2]);
    int m=atoi(argv[1]);
    if(m<0||m>15)return 2;
    vector<U> lines;
    for(int slope=0;slope<6;slope++) for(int off=0;off<5;off++){
        U l=0;
        for(int t=0;t<5;t++) l|=bit(slope==5?point(off,t):point(t,slope*t+off));
        lines.push_back(l);
    }
    U pairline[25][25]={};
    for(int i=0;i<25;i++)for(int j=0;j<i;j++){
        for(int h=0;h<30;h++)if((lines[h]&bit(i))&&(lines[h]&bit(j)))pairline[i][j]|=bit(h);
        if(pc(pairline[i][j])!=1)return 2;
    }
    vector<Candidate> all;
    for(U p=31;p<bit(27);){
        U required=0;
        for(U x=p&(bit(25)-1);x;x&=x-1){
            int i=low(x);
            for(U y=p&(bit(i)-1);y;y&=y-1)required|=pairline[i][low(y)];
        }
        if(pc(required)<=m&&std::find(lines.begin(),lines.end(),p)==lines.end())all.push_back({p,required});
        U bottom=p&(-p), inc=p+bottom;p=inc+((p^inc)/bottom>>2);
    }
    using Perm=std::array<unsigned char,30>;
    vector<Perm> group;
    for(int a=0;a<5;a++)for(int b=0;b<5;b++)
    for(int c=0;c<5;c++)for(int d=0;d<5;d++)if((a*d-b*c)%5)
    for(int tx=0;tx<5;tx++)for(int ty=0;ty<5;ty++){
        Perm g;
        for(int i=0;i<30;i++){
            U p=0;
            for(U x=lines[i];x;x&=x-1){
                int u=low(x)%5,v=low(x)/5;
                p|=bit(point(a*u+b*v+tx,c*u+d*v+ty));
            }
            int j=std::find(lines.begin(),lines.end(),p)-lines.begin();if(j==30)return 2;g[i]=j;
        }
        group.push_back(g);
    }
    if(group.size()!=12000)return 2;
    // 2^30 membership bits use 128 MiB; a point is touched only for known m-subsets.
    vector<uint64_t> seen((1u<<30)/64);
    uint64_t total=0,orbits=0,nodes=0,maxnodes=0;
    for(U del=bit(m)-1;del<bit(30);){
        total++;
        if(!(seen[del>>6]&(1ull<<(del%64)))){
            orbits++;
            for(const auto&g:group){
                U d=0;for(U x=del;x;x&=x-1)d|=bit(g[low(x)]);
                seen[d>>6]|=1ull<<(d%64);
            }
            vector<U> b;
            for(const auto& e:all)if(!(e.required&~del))b.push_back(e.points);
            Clique s;
            for(int i=0;i<30;++i)if(!(del&bit(i)))s.kept.push_back(lines[i]);
            if(s.solve(std::move(b),m+1)){std::cout<<"m "<<m<<" deleted "<<del<<std::endl;return 0;}
            nodes+=s.nodes;maxnodes=std::max(maxnodes,s.nodes);
        }
        if(m==0)break;
        U bottom=del&(-del), inc=del+bottom;del=inc+((del^inc)/bottom>>2);
    }
    uint64_t expected=1;for(int i=1;i<=m;i++)expected=expected*(31-i)/i;
    if(total!=expected)return 2;
    std::cout<<"exhausted 31-block seeds and one addition, tolerance="<<repeat_target<<" m="<<m<<" subsets="<<total<<" affine_orbits="<<orbits<<" clique_nodes="<<nodes<<" max_nodes="<<maxnodes<<std::endl;
}
