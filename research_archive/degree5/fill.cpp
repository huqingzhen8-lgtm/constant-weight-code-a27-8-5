// Assign rows for the 20 points lying with the first exceptional point.
// Branching uses row demands, the singleton exceptional position, and
// the prescribed number of points that miss each member of H.
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>
using M=uint32_t;
using W=uint64_t;
int pc(M x){return __builtin_popcount(x);}
int low(W x){return __builtin_ctzll(x);}
constexpr int words=200;
using Bits=std::array<W,words>;
struct Solve{
    int need[34]{},labels[20]{},numWords=0,exception=0;
    M h[27]{},chosen[20]{},must=0;
    std::vector<W> slots;
    std::vector<Bits> clash;
    Bits columns[34]{};
    Bits pairRows[27][27]{};
    uint64_t nodes=0,leaves=0,limit=0;
    bool stopped=false;
    void build(int first,int count,M rows,M covered,bool special){
        if(!count){
            if((covered&must)!=must||(!special&&pc(covered)<4))return;
            slots.push_back(W(rows)|(W(63^covered)<<27)|(W(special)<<33));
            return;
        }
        for(int i=first;i+count<=27;++i)
            if(need[i]&&!(h[i]&covered))build(i+1,count-1,rows|(1u<<i),covered|h[i],special);
    }
    bool colour(M remaining,int id){
        if(!remaining)return true;
        int a=low(remaining);remaining&=remaining-1;labels[a]=id;
        for(M s=remaining;s;s&=s-1){
            int b=low(s);if(chosen[a]&chosen[b])continue;
            for(M t=s&(s-1);t;t&=t-1){
                int c=low(t);if((chosen[a]|chosen[b])&chosen[c])continue;
                for(M u=t&(t-1);u;u&=u-1){
                    int d=low(u);if((chosen[a]|chosen[b]|chosen[c])&chosen[d])continue;
                    labels[b]=labels[c]=labels[d]=id;
                    if(colour(remaining^(1u<<b)^(1u<<c)^(1u<<d),id+1))return true;
                }
            }
        }
        return false;
    }
    void emit(){
        M blocks[32]{};
        for(int i=0;i<27;++i)blocks[i]=h[i];
        for(int i=0;i<20;++i){
            M flag=1u<<(6+i);
            blocks[27+labels[i]]|=flag|(1u<<26);
            for(M s=chosen[i];s;s&=s-1)blocks[low(s)]|=flag;
        }
        for(int i=0;i<32;++i){
            if(pc(blocks[i])!=5)throw std::logic_error("size");
            for(int j=0;j<i;++j)if(pc(blocks[i]&blocks[j])>1)throw std::logic_error("intersection");
        }
        std::cout<<"WITNESS\n";
        for(M b:blocks){for(int i=0;i<27;++i)std::cout<<(b>>i&1);std::cout<<'\n';}
    }
    int occurrences[27]{};
    bool dfs(Bits& active,int depth,int cont,M frozen){
        if(limit&&nodes>=limit){stopped=true;return false;}
        ++nodes;
        if(depth==20){
            for(int n:need)if(n)throw std::logic_error("demand");
            ++leaves;return colour((1u<<20)-1,0);
        }
        int pivot=cont,minCount=99999,score=999999;
        for(int i=0;i<34;++i)if(need[i]){
            int n=0;
            for(int j=0;j<numWords;++j)n+=__builtin_popcountll(active[j]&columns[i][j]);
            if(n<need[i])return false;
            if(i==cont)minCount=n;
            if(cont<0&&n*6/need[i]<score){score=n*6/need[i];pivot=i;minCount=n;}
        }
        if(pivot<0)throw std::logic_error("pivot");
        if(pivot<27)frozen|=1u<<pivot;
        // Equal H-intersections and equal previous incidences can be exchanged.
        // Freeze past pivots. Among valid solutions choose the lexicographically
        // smallest sequence of pivot-containing point masks.
        M earlier[27]{};
        for(int i=1;i<27;++i)if(!(frozen>>i&1))
            for(int j=i-1;j>=0&&h[j]==h[i];--j)
                if(!(frozen>>j&1)&&occurrences[i]==occurrences[j]){earlier[i]=1u<<j;break;}
        for(int w=0;w<numWords;++w){
            W choices=active[w]&columns[pivot][w];
            for(;choices;choices&=choices-1){
                if(minCount--<need[pivot])return false;
                int j=low(choices),k=64*w+j;active[w]^=W(1)<<j;
                M r=slots[k]&((1u<<27)-1);
                bool canonical=true;
                for(M m=r;m;m&=m-1)if(earlier[low(m)]&~r){canonical=false;break;}
                if(!canonical)continue;
                chosen[depth]=r;
                W banned=0;
                for(W m=slots[k];m;m&=m-1)if(!--need[low(m)])banned|=W(1)<<low(m);
                for(M m=r;m;m&=m-1)occurrences[low(m)]|=1u<<depth;
                Bits next;
                for(int v=0;v<numWords;++v)next[v]=active[v]&~clash[k][v];
                for(W m=banned;m;m&=m-1){
                    auto& b=columns[low(m)];
                    for(int v=0;v<numWords;++v)next[v]&=~b[v];
                }
                if(dfs(next,depth+1,need[pivot]?pivot:-1,frozen))return true;
                for(M m=r;m;m&=m-1)occurrences[low(m)]^=1u<<depth;
                for(W m=slots[k];m;m&=m-1)++need[low(m)];
                if(stopped)return false;
            }
        }
        return false;
    }
    bool run(){
        for(int i=0;i<27;++i)need[i]=5-pc(h[i]);
        for(int j=0;j<6;++j){
            int contacts=0;
            for(int i=0;i<27;++i)if(h[i]>>j&1)contacts+=need[i];
            need[27+j]=20-contacts;
            if(need[27+j]<0)return false;
            if(need[27+j]==0)must|=1u<<j;
        }
        need[33]=exception;
        if(exception)build(0,4,0,0,true);
        build(0,5,0,0,false);
        numWords=(int(slots.size())+63)/64;
        if(numWords>words)throw std::logic_error("capacity");
        Bits active{};
        for(int i=0;i<(int)slots.size();++i){
            W bit=W(1)<<(i%64);active[i/64]|=bit;
            for(W s=slots[i];s;s&=s-1)columns[low(s)][i/64]|=bit;
        }
        for(int i=0;i<27;++i)for(int j=i+1;j<27;++j)for(int k=0;k<numWords;++k)
            pairRows[i][j][k]=columns[i][k]&columns[j][k];
        clash.resize(slots.size(),Bits{});
        for(int i=0;i<(int)slots.size();++i){
            for(M r=slots[i]&((1u<<27)-1);r;r&=r-1)for(M s=r&(r-1);s;s&=s-1){
                const auto& p=pairRows[low(r)][low(s)];
                for(int k=0;k<numWords;++k)clash[i][k]|=p[k];
            }
        }
        return dfs(active,0,-1,0);
    }
};
int main(int argc,char**argv){
    if(argc!=5)return 2;
    std::ifstream in(argv[1]);int index,adj;
    while(in>>index>>adj){
        auto ptr=new Solve();auto& s=*ptr;s.exception=adj;
        for(auto& h:s.h)if(!(in>>h))return 2;
        if(index>=std::stoi(argv[2])&&index<=std::stoi(argv[3])){
            s.limit=std::stoull(argv[4]);bool result=s.run();
            if(result){s.emit();delete ptr;return 0;}
            std::cout<<index<<' '<<s.slots.size()<<' '<<s.nodes<<' '<<s.leaves<<' '<<(s.stopped?"pending":"excluded")<<std::endl;
        }
        delete ptr;
    }
}
