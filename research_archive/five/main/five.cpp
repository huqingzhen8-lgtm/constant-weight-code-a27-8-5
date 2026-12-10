// Input: case, a, b, b triple masks, five c_i, five d_i, deficient cycle (-1 if none).
// Each moving orbit is one support and its mate. Pair capacities and triple
// intersections are tested before solving the exact sign equations over F_2.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>
using Bits=uint64_t;
using Mask=unsigned;
constexpr int F=5, T=11;
constexpr Mask all=(1u<<T)-1;
using Counts=std::array<int,T>;
int pc(Mask s){return __builtin_popcount(s);}
int low(Bits s){return __builtin_ctzll(s);}
struct Option { Mask first,second; Bits inversions=0,distinguishes=0; };
struct Group {int point;std::vector<Option> choices;};
struct Search {
    std::array<Bits,1<<T> pairs{},inversions{},distinguishes{};
    std::array<Mask,F> blocked{};
    Counts need{},used{},minAnchored{};
    std::array<Counts,F+1> lo{},hi{};
    std::vector<Group> groups;
    std::vector<Mask> fixed,rows;
    std::vector<int> anchor;
    Bits full=0,twins=0;
    int unanchored=0,cycles=0;
    uint64_t nodes=0,tails=0,systems=0;
    std::ostream* record=nullptr;
    Search(){
        rows.reserve(16);anchor.reserve(16);
        for(Mask s=0;s<=all;++s){
            int p=0;
            for(int i=0;i<T;++i)for(int j=0;j<i;++j,++p){
                if((s>>i&1)&&(s>>j&1))pairs[s]|=Bits(1)<<p;
                if((s>>i&1)&&!(s>>j&1))inversions[s]|=Bits(1)<<p;
                if((s>>i&1)!=(s>>j&1))distinguishes[s]|=Bits(1)<<p;
            }
        }
    }
    bool lift(){
        ++systems;
        if(record){
            *record<<1;
            for(auto s:rows)*record<<' '<<s;
            *record<<'\n';
        }
        std::array<std::array<Bits,T>,16> vars{};
        std::array<Bits,64> basis{};
        constexpr Bits rhs=Bits(1)<<63;
        int n=0;
        for(int i=0;i<(int)rows.size();++i){
            // Complementing a representative changes no orbit.
            Mask s=rows[i];s&=s-1;
            for(;s;s&=s-1)vars[i][low(s)]=Bits(1)<<n++;
        }
        if(n>=63)throw std::logic_error("too many variables");
        for(int i=0;i<(int)rows.size();++i)for(int j=0;j<i;++j){
            Mask s=rows[i]&rows[j];
            if(pc(s)!=2)continue;
            Bits eq=rhs;
            for(;s;s&=s-1)eq^=vars[i][low(s)]^vars[j][low(s)];
            while(eq&~rhs){
                int k=low(eq);
                if(!basis[k]){basis[k]=eq;break;}
                eq^=basis[k];
            }
            if(eq==rhs)return false;
        }
        Bits solution=0;
        for(int k=n-1;k>=0;--k)if(basis[k] && (__builtin_parityll(basis[k]&solution)!=bool(basis[k]&rhs)))
            solution|=Bits(1)<<k;
        std::vector<Mask> witness=fixed;
        for(int i=0;i<(int)rows.size();++i)for(int t:{0,1}){
            Mask block=anchor[i]<0?0u:1u<<anchor[i];
            for(Mask s=rows[i];s;s&=s-1){
                int j=low(s);
                block|=1u<<(F+2*j+(t^bool(solution&vars[i][j])));
            }
            witness.push_back(block);
        }
        if(witness.size()!=32)throw std::logic_error("size");
        for(int i=0;i<32;++i){
            if(pc(witness[i])!=5)throw std::logic_error("weight");
            for(int j=0;j<i;++j)if(pc(witness[i]&witness[j])>1)throw std::logic_error("intersection");
        }
        std::cout<<"WITNESS\n";
        for(auto s:witness){for(int i=0;i<27;++i)std::cout<<((s>>i)&1);std::cout<<'\n';}
        return true;
    }
    bool push(Mask s,int x,Bits& once,Bits& twice){
        Bits p=pairs[s];
        if(p&twice)return false;
        for(Mask t:rows)if(pc(s&t)>2)return false;
        twice|=p&once;once|=p;
        rows.push_back(s);anchor.push_back(x);
        for(;s;s&=s-1)++used[low(s)];
        return true;
    }
    void pop(){
        for(Mask s=rows.back();s;s&=s-1)--used[low(s)];
        rows.pop_back();anchor.pop_back();
    }
    bool finish(int left,Mask last,Bits once,Bits twice){
        ++tails;
        Mask mandatory=0,optional=0;
        for(int j=0;j<T;++j){
            int rem=need[j]-used[j];
            if(rem<0||rem>left)return false;
            if(rem==left&&rem)mandatory|=1u<<j;
            else if(rem)optional|=1u<<j;
        }
        if(!left)return lift();
        if(pc(mandatory)>5||pc(mandatory|optional)<5||(pc(mandatory)>2&&left>1))return false;
        // Enumerate unordered remaining five-supports in strictly increasing order.
        for(Mask s=optional;;s=(s-1)&optional){
            Mask m=mandatory|s;
            if(m<=last)break;
            if(pc(m)==5){
                Bits a=once,b=twice;
                if(push(m,-1,a,b)){
                    if(finish(left-1,m,a,b))return true;
                    pop();
                }
            }
            if(!s)break;
        }
        return false;
    }
    bool walk(int g,Bits once,Bits twice,Bits interchangeable){
        ++nodes;
        for(int j=0;j<T;++j){
            int upper=used[j]+hi[g][j];
            if(upper<minAnchored[j]||upper+unanchored<need[j]||used[j]+lo[g][j]>need[j])return false;
        }
        if(g==F)return finish(unanchored,0,once,twice);
        // A lexicographically minimal tuple under the remaining cycle transpositions
        // always assigns smaller indices to the first support, then to the second.
        for(auto const& opt:groups[g].choices){
            if(interchangeable&opt.inversions)continue;
            Bits a=once,b=twice;
            if(opt.first&&!push(opt.first,groups[g].point,a,b))continue;
            if(opt.second&&!push(opt.second,groups[g].point,a,b)){pop();continue;}
            if(walk(g+1,a,b,interchangeable&~opt.distinguishes))return true;
            if(opt.second)pop();
            if(opt.first)pop();
        }
        return false;
    }
    bool run(std::vector<int> const& x){
        int a=x.at(1),b=x.at(2),deficient=x.back();
        if(x.size()!=size_t(14+b))throw std::logic_error("case format");
        std::array<int,F> rep{};
        need.fill(6);
        if(deficient>=0)--need.at(deficient);
        auto addFixed=[&](Mask m,int number){
            Mask pairMask=0,block=m;
            for(int k=0;k<number;++k,++cycles){
                pairMask|=1u<<cycles;block|=3u<<(F+2*cycles);
                --need.at(cycles);
                if(number==2)minAnchored[cycles]+=2;
            }
            fixed.push_back(block);full|=pairs[pairMask];
            for(;m;m&=m-1){++rep[low(m)];blocked[low(m)]|=pairMask;}
        };
        if(a)addFixed(31,0);
        for(int j=0;j<b;++j)addFixed(x[3+j],1);
        for(int i=0;i<F;++i)for(int j=0;j<x[3+b+i];++j)addFixed(1u<<i,2);
        // Only swap the two cycles in one mixed fixed block, or unused cycles.
        // The deficient cycle, if present, may never be swapped.
        twins=full|pairs[all^((1u<<cycles)-1)];
        if(deficient>=0)twins&=~distinguishes[1u<<deficient];
        // Each cycle has 20 available cross-cycle pair orbits. An anchored row
        // uses 3 there, an unanchored row 4, a one-fixed-point block uses 2.
        for(int j=0;j<T;++j)minAnchored[j]+=4*need[j]-2*(T-1);
        unanchored=(32-(int)fixed.size())/2;
        for(int i=0;i<F;++i){
            int rem=x[3+b+F+i]-rep[i];
            if(rem<0||rem%2||rem>4)throw std::logic_error("fixed degree");
            unanchored-=rem/2;
            std::vector<Mask> eligible;
            for(Mask s=0;s<=all;++s)
                if(pc(s)==4&&!(s&blocked[i])&&!(pairs[s]&full))eligible.push_back(s);
            Group group{i,{}};
            if(!rem)group.choices.push_back({0,0});
            if(rem==2)for(auto s:eligible)group.choices.push_back({s,0});
            if(rem==4)for(auto s:eligible)for(auto t:eligible)if(s<t&&!(s&t))group.choices.push_back({s,t});
            if(group.choices.empty())return false;
            for(auto& opt:group.choices){
                opt.inversions=inversions[opt.first]|(inversions[opt.second]&~distinguishes[opt.first]);
                opt.distinguishes=distinguishes[opt.first]|distinguishes[opt.second];
            }
            groups.push_back(std::move(group));
        }
        std::sort(groups.begin(),groups.end(),[](auto const&g,auto const&h){return g.choices.size()<h.choices.size();});
        for(int i=F-1;i>=0;--i){
            Mask forced=all,possible=0;
            for(auto opt:groups[i].choices){Mask s=opt.first|opt.second;forced&=s;possible|=s;}
            for(int j=0;j<T;++j){
                lo[i][j]=lo[i+1][j]+((forced>>j)&1);
                hi[i][j]=hi[i+1][j]+((possible>>j)&1);
            }
        }
        return walk(0,0,full,twins);
    }
};
int main(int argc,char**argv){
    if(argc!=2&&argc!=4&&argc!=5)return 2;
    std::ofstream out;if(argc==5)out.open(argv[4]);
    std::ifstream in(argv[1]);if(!in)return 2;
    std::string line;
    while(std::getline(in,line)){
        std::istringstream stream(line);int v;std::vector<int> data;while(stream>>v)data.push_back(v);
        if(argc>=4&&(data[0]<std::stoi(argv[2])||data[0]>std::stoi(argv[3])))continue;
        auto start=std::chrono::steady_clock::now();
        Search job;if(argc==5)job.record=&out;bool found=job.run(data);
        std::cout<<"case "<<data[0]<<" nodes "<<job.nodes<<" tails "<<job.tails<<" systems "<<job.systems<<" found "<<found
                 <<" seconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;
        if(found)break;
    }
}
