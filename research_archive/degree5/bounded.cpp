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
    int extra[20]{},minimum[20]{};
    bool boundedPartition(M rem,int groups){
        int n=pc(rem);
        if(!n)return true;
        if(n>4*groups)return false;
        int best=30,first=-1;
        bool singles=true;
        for(M it=rem;it;it&=it-1){
            int i=low(it);
            int slack=pc(rem&~adjacency[i])-1-minimum[i];
            if(slack<0)return false;
            if(minimum[i])singles=false;
            if(slack<best){first=i;best=slack;}
        }
        if(singles&&n<=groups)return true;
        rem^=1u<<first;
        M eligible=rem&~adjacency[first];
        int lower=std::max(minimum[first],n-4*(groups-1)-1);
        if(lower>3)return false;
        // Try complete groups before partial ones. Every selected vertex
        // must have enough group mates among the points already chosen.
        for(M s=eligible;s;s&=s-1){
            int b=low(s);M after=rem^(1u<<b);
            M others=(s&(s-1))&~adjacency[b];
            for(M w=others;w;w&=w-1){
                int c=low(w);M rest=after^(1u<<c);
                M last=(w&(w-1))&~adjacency[c];
                for(M x=last;x;x&=x-1)if(boundedPartition(rest^(x&-x),groups-1))return true;
                if(lower<=2&&minimum[b]<=2&&minimum[c]<=2&&boundedPartition(rest,groups-1))return true;
            }
            if(lower<=1&&minimum[b]<=1&&boundedPartition(after,groups-1))return true;
        }
        return !lower&&boundedPartition(rem,groups-1);
    }
    bool feasible(int depth){
        M rem=(1u<<(depth+1))-1;
        for(int i=0;i<=depth;++i){
            M mates=rem&~adjacency[i]&~(1u<<i);
            minimum[i]=std::max(0,pc(mates)-extra[i]);
            if((mode&8)&&!exception&&(missedY>>i&1))
                minimum[i]=std::max(minimum[i],pc(mates&missedY));
            if(minimum[i]>3)return false;
            if(!extra[i])for(M s=mates;s;s&=s-1)
                if(adjacency[low(s)]&mates)return false;
        }
        return boundedPartition(rem,5);
    }
    int occurrences[27]{};
    using Perm=std::array<int,27>;
    std::vector<Perm> group;
    M adjacency[20]{};
    int mode=0;
    M missedY=0;
    // If x and y are nonadjacent then every two points not meeting y
    // must meet. In the selected rows they meet, or are in one x-group.
    bool commonHole(int depth,int k,M nb){
        M earlier=missedY&((1u<<depth)-1);
        missedY=earlier;
        if(!(slots[k]>>27&1))return true;
        missedY|=1u<<depth;
        M mates=earlier&~nb;
        if(pc(mates)>3)return false;
        for(M s=mates;s;s&=s-1){
            int i=low(s);
            if((earlier&~adjacency[i])!=mates)return false;
        }
        return true;
    }
    void permutations(){
        std::array<int,6> p{0,1,2,3,4,5};
        do{
            if(!exception&&p[0]!=0)continue;
            Perm perm{};M hits=0;bool ok=true,moved=false;
            for(int i=0;i<27;++i){
                M image=0;
                for(M s=h[i];s;s&=s-1)image|=1u<<p[low(s)];
                int j=0;
                while(j<27&&(h[j]!=image||(hits>>j&1)))++j;
                if(j==27){ok=false;break;}
                perm[i]=j;hits|=1u<<j;moved|=i!=j;
            }
            if(ok&&moved)group.push_back(perm);
        }while(std::next_permutation(p.begin(),p.end()));
    }
    // A permutation of the six symbols may also permute occurrences of
    // identical rows. Fix every prior candidate and every processed pivot.
    void stabilizer(std::vector<Perm>& maps,M frozen){
        for(const auto& p:group){
            Perm q{};M used=0;bool ok=true;
            for(int i=0;i<27;++i){
                int j=p[i];
                if(h[j]==h[i])j=i;
                else{
                    if(frozen>>i&1){ok=false;break;}
                    while(j>0&&h[j-1]==h[p[i]])--j;
                    while(j<27&&h[j]==h[p[i]]&&
                          ((frozen>>j&1)||(used>>j&1)||occurrences[i]!=occurrences[j]))++j;
                    if(j==27||h[j]!=h[p[i]]){ok=false;break;}
                }
                q[i]=j;used|=1u<<j;
            }
            if(ok)maps.push_back(q);
        }
    }
    bool representative(M mask,const std::vector<Perm>& maps){
        for(const auto& p:maps){
            M image=0;
            for(M s=mask;s;s&=s-1)image|=1u<<p[low(s)];
            M diff=mask^image;
            if(diff&&((diff&-diff)&image))return false;
        }
        return true;
    }
    // A partial choice must fit into five classes, each of size at most four.
    // At each call take a vertex with the fewest available companions.
    bool canColour(M rem,int groups){
        int n=pc(rem);
        if(n<=groups)return true;
        if(n>4*groups)return false;
        int best=30,first=-1;
        for(M s=rem;s;s&=s-1){
            int i=low(s),c=pc(rem&~adjacency[i]);
            if(c<best){first=i;best=c;if(best==1)break;}
        }
        rem^=1u<<first;
        M eligible=rem&~adjacency[first];
        int left=groups-1;
        if(!eligible)return canColour(rem,left);
        for(M s=eligible;s;s&=s-1){
            int b=low(s);M next=rem^(1u<<b);
            M others=eligible&~adjacency[b]&next;
            if(!others&&canColour(next,left))return true;
            for(M w=others&s&(s-1);w;w&=w-1){
                int c=low(w);M rest=next^(1u<<c);
                M last=others&~adjacency[c]&rest;
                if(!last&&canColour(rest,left))return true;
                for(M x=last&w&(w-1);x;x&=x-1)
                    if(canColour(rest^(x&-x),left))return true;
            }
        }
        return false;
    }

    bool dfs(Bits& active,int depth,int cont,M frozen){
        if(!depth)permutations();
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
        if(depth==0&&(mode&1)&&exception)pivot=33;
        if(depth==0&&(mode&2)&&h[0]==0)pivot=0;
        if(!depth)minCount=int(slots.size());
        if(pivot<0)throw std::logic_error("pivot");
        if(pivot<27)frozen|=1u<<pivot;
        else if(pivot<33)frozen|=1u<<30;
        // Equal H-intersections and equal previous incidences can be exchanged.
        // Freeze past pivots. Among valid solutions choose the lexicographically
        // smallest sequence of pivot-containing point masks.
        std::vector<Perm> maps;
        if(depth<5&&!(frozen>>30))stabilizer(maps,frozen);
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
                if(!canonical||!representative(r,maps))continue;
                M nb=0;
                for(M m=r;m;m&=m-1)nb|=occurrences[low(m)];
                if((mode&8)&&!exception&&!commonHole(depth,k,nb))continue;
                adjacency[depth]=nb;
                for(int p=0;p<depth;++p)adjacency[p]=(adjacency[p]&~(1u<<depth))|(((nb>>p)&1u)<<depth);
                extra[depth]=2-pc((slots[k]>>27)&63)+4*int(slots[k]>>33);
                if(depth>=4 && !feasible(depth))continue;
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
    if(argc!=5&&argc!=6)return 2;
    std::ifstream in(argv[1]);int index,adj;
    while(in>>index>>adj){
        auto ptr=new Solve();auto& s=*ptr;s.exception=adj;
        for(auto& h:s.h)if(!(in>>h))return 2;
        if(index>=std::stoi(argv[2])&&index<=std::stoi(argv[3])){
            s.mode=argc==6?std::stoi(argv[5]):0;s.limit=std::stoull(argv[4]);bool result=s.run();
            if(result){s.emit();delete ptr;return 0;}
            std::cout<<index<<' '<<s.slots.size()<<' '<<s.nodes<<' '<<s.leaves<<' '<<(s.stopped?"pending":"excluded")<<std::endl;
        }
        delete ptr;
    }
    return 0;
}
