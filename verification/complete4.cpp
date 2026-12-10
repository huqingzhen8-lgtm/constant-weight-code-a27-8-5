// Label the four blocks through the special point as four groups of four points.
// A point in a group uses five of the remaining 28 rows, meeting distinct
// members of H. Select sixteen such row sets, then find a 4+4+4+4 partition.
#include <array>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using Mask=unsigned;
using Word=uint64_t;
int count(Mask m){return __builtin_popcount(m);}
int low(Word m){return __builtin_ctzll(m);}
constexpr int MAXW=48;
struct Bits{Word data[MAXW];};
struct Solver{
    Mask h[28]{},mandatory=0;
    int need[38]{},words=0,selected[16]{},classes[16]{};
    std::vector<Mask> rows;
    std::vector<Word> covers;
    Bits columns[38]{};
    std::vector<Bits> conflict;
    uint64_t nodes=0,leaves=0,cap=0;
    bool stopped=false;
    void build(int start,int k,Mask used,Mask picked){
        if(!k){
            if(count(used)<8||(used&mandatory)!=mandatory)return;
            rows.push_back(picked);
            covers.push_back(picked|(Word(1023^used)<<28));
            return;
        }
        for(int j=start;j+k<=28;++j)
            if(need[j]>0 && !(used&h[j]))build(j+1,k-1,used|h[j],picked|(1u<<j));
    }
    bool partition(Mask remaining,int group){
        if(!remaining)return true;
        int first=low(remaining);remaining^=1u<<first;
        Mask a=rows[selected[first]];classes[first]=group;
        for(Mask s=remaining;s;s&=s-1){
            int i=low(s);Mask b=rows[selected[i]];
            if(a&b)continue;
            for(Mask t=s&(s-1);t;t&=t-1){
                int j=low(t);Mask c=rows[selected[j]];
                if((a|b)&c)continue;
                for(Mask u=t&(t-1);u;u&=u-1){
                    int l=low(u);if((a|b|c)&rows[selected[l]])continue;
                    classes[i]=classes[j]=classes[l]=group;
                    if(partition(remaining^(1u<<i)^(1u<<j)^(1u<<l),group+1))return true;
                }
            }
        }
        return false;
    }
    void emit(){
        std::array<Mask,32> witness{};
        for(int j=0;j<28;++j)witness[j]=h[j];
        for(int i=0;i<16;++i){
            Mask bit=1u<<(10+i);
            witness[28+classes[i]]|=bit|(1u<<26);
            for(Mask s=rows[selected[i]];s;s&=s-1)witness[low(s)]|=bit;
        }
        for(int i=0;i<32;++i){
            if(count(witness[i])!=5)throw std::logic_error("size");
            for(int j=0;j<i;++j)if(count(witness[i]&witness[j])>1)throw std::logic_error("intersection");
        }
        std::cout<<"WITNESS\n";
        for(Mask b:witness){for(int j=0;j<27;++j)std::cout<<(b>>j&1);std::cout<<'\n';}
    }
    bool search(Bits& candidates,int depth,int continued){
        if(cap && nodes>=cap){stopped=true;return false;}
        ++nodes;
        if(depth==16){
            for(int n:need)if(n)throw std::logic_error("coverage");
            ++leaves;return partition(65535,0);
        }
        int best=continued,bestCount=100000,score=100000;
        for(int c=0;c<38;++c)if(need[c]){
            int num=0;
            for(int w=0;w<words;++w)num+=__builtin_popcountll(columns[c].data[w]&candidates.data[w]);
            if(num<need[c])return false;
            if(continued>=0){if(c==continued)bestCount=num;continue;}
            int priority=num-need[c];
            if(priority<score){score=priority;best=c;bestCount=num;}
        }
        if(best<0)throw std::logic_error("missing pivot");
        for(int w=0;w<words;++w){
            Word opts=columns[best].data[w]&candidates.data[w];
            while(opts){
                if(bestCount--<need[best])return false;
                int i=low(opts);opts&=opts-1;
                candidates.data[w]^=Word(1)<<i;
                int a=w*64+i;
                selected[depth]=a;
                Word done=0;
                for(Word m=covers[a];m;m&=m-1){
                    int j=low(m);
                    if(!--need[j])done|=Word(1)<<j;
                }
                Bits next;
                for(int v=0;v<words;++v)next.data[v]=candidates.data[v]&~conflict[a].data[v];
                for(Word m=done;m;m&=m-1){
                    const Bits& forbidden=columns[low(m)];
                    for(int v=0;v<words;++v)next.data[v]&=~forbidden.data[v];
                }
                if(search(next,depth+1,need[best]?best:-1))return true;
                for(Word m=covers[a];m;m&=m-1)++need[low(m)];
                if(stopped)return false;
            }
        }
        return false;
    }
    bool run(){
        for(int j=0;j<28;++j)need[j]=5-count(h[j]);
        for(int x=0;x<10;++x){
            int contacts=0;
            for(Mask b:h)if(b>>x&1)contacts+=count(b)-1;
            if(contacts==8)mandatory|=1u<<x;
            else if(contacts==9)need[28+x]=1;
            else throw std::logic_error("hole neighbours");
        }
        build(0,5,0,0);
        int n=rows.size();words=(n+63)/64;
        if(words>MAXW)throw std::logic_error("capacity");
        Bits candidates{};
        for(int i=0;i<n;++i){
            Word flag=Word(1)<<(i%64);
            candidates.data[i/64]|=flag;
            for(Word m=covers[i];m;m&=m-1)columns[low(m)].data[i/64]|=flag;
        }
        conflict.resize(n,Bits{});
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)if(count(rows[i]&rows[j])>=2){
            conflict[i].data[j/64]|=Word(1)<<(j%64);
            conflict[j].data[i/64]|=Word(1)<<(i%64);
        }
        return search(candidates,0,-1);
    }
};
int main(int argc,char**argv){
    if(argc!=5)return 2;
    int first=std::stoi(argv[2]),last=std::stoi(argv[3]),idx,k;
    std::ifstream in(argv[1]);if(!in)return 2;
    while(in>>idx>>k){
        Solver job;
        for(auto& m:job.h)if(!(in>>m))return 2;
        if(idx<first||idx>last)continue;
        job.cap=std::stoull(argv[4]);
        bool hit=job.run();
        if(hit){job.emit();return 0;}
        std::cout<<idx<<' '<<k<<' '<<job.rows.size()<<' '<<job.nodes<<' '<<job.leaves<<' '<<(job.stopped?"pending":"excluded")<<'\n';
        if(idx%100==0)std::cout.flush();
    }
}
