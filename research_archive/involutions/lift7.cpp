// clang++ -O3 -std=c++17 lift7.cpp -o /tmp/lift7
// Usage: /tmp/lift7 fixed7_cases.txt [minimum_case maximum_case]
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>
using Bits=uint64_t;
using Row=unsigned;
int weight(Row x){return __builtin_popcount(x);}
int low(Bits x){return __builtin_ctzll(x);}
struct Group { int point; std::vector<std::vector<Row>> options; };
struct Search {
    static constexpr Row all=(1u<<10)-1;
    std::array<Bits,1024> pairs{};
    std::array<int,10> want{},used{};
    std::array<Row,7> blocked{};
    std::array<std::array<int,10>,8> minFuture{},maxFuture{};
    std::vector<Row> fixed,rows;
    std::vector<int> fixedPoint;
    std::vector<Group> groups;
    int freeRows=0;
    uint64_t nodes=0, systems=0;
    Bits unavailable=0;
    Search(){
        for(Row s=0;s<=all;++s) {
            int p=0;
            for(int i=0;i<10;++i) for(int j=0;j<i;++j,++p)
                if((s>>i&1)&&(s>>j&1))pairs[s]|=Bits(1)<<p;
        }
    }
    bool lift(){
        ++systems;
        std::array<std::array<Bits,10>,16> variables{};
        std::array<Bits,64> basis{};
        constexpr Bits rhs=Bits(1)<<63; int n=0;
        for(int i=0;i<(int)rows.size();++i) {
            Row s=rows[i];s&=s-1; // Independent choice of representative in every orbit.
            for(;s;s&=s-1)variables[i][low(s)]=Bits(1)<<n++;
        }
        if(n>=63)throw std::logic_error("dimension");
        for(int i=0;i<(int)rows.size();++i)for(int j=0;j<i;++j){
            Row s=rows[i]&rows[j];
            if(weight(s)!=2) continue;
            Bits eq=rhs;
            for(;s;s&=s-1){int a=low(s);eq^=variables[i][a]^variables[j][a];}
            while(eq & ~rhs) {
                int k=low(eq);
                if(!basis[k]){basis[k]=eq;break;}
                eq^=basis[k];
            }
            if(eq==rhs)return false;
        }
        Bits solution=0;
        for(int k=n-1;k>=0;--k) if(basis[k] && (__builtin_parityll(basis[k]&solution) != bool(basis[k]&rhs)))
            solution|=Bits(1)<<k;
        std::vector<Row> blocks=fixed;
        for(int i=0;i<(int)rows.size();++i)for(int t:{0,1}){
            Row m=fixedPoint[i]<0?0u:1u<<fixedPoint[i];
            for(Row s=rows[i];s;s&=s-1){int a=low(s);m|=1u<<(7+2*a+(t^bool(solution&variables[i][a])));}
            blocks.push_back(m);
        }
        if(blocks.size()!=32)throw std::logic_error("number of blocks");
        for(int i=0;i<32;++i){
            if(weight(blocks[i])!=5)throw std::logic_error("block weight");
            for(int j=0;j<i;++j)if(weight(blocks[i]&blocks[j])>1)throw std::logic_error("overlap");
        }
        std::cout<<"WITNESS\n";for(Row m:blocks){for(int i=0;i<27;++i)std::cout<<((m>>i)&1u);std::cout<<'\n';}
        return true;
    }
    bool push(Row s,int f,Bits& once,Bits& twice) {
        Bits p=pairs[s];
        if(p&twice)return false;
        for(Row v:rows)if(weight(s&v)>2)return false;
        twice|=p&once;once|=p;rows.push_back(s);fixedPoint.push_back(f);
        for(;s;s&=s-1)++used[low(s)];
        return true;
    }
    void pop(){
        for(Row s=rows.back();s;s&=s-1)--used[low(s)];
        rows.pop_back();fixedPoint.pop_back();
    }
    bool finish(Bits once,Bits twice){
        Row single=0,both=0;
        for(int i=0;i<10;++i){
            int missing=want[i]-used[i];
            if(missing<0||missing>freeRows)return false;
            if(missing==1)single|=1u<<i;
            if(missing==2)both|=1u<<i;
        }
        if(freeRows==0)return lift();
        if(freeRows==1){
            if(weight(single)!=5||!push(single,-1,once,twice))return false;
            bool found=lift();pop();return found;
        }
        if(freeRows!=2)throw std::logic_error("unexpected free rows");
        for(Row s=single;;s=(s-1)&single){
            Row a=both|s,b=both|(single^s);
            if(a<b&&weight(a)==5&&weight(b)==5){
                Bits one=once,two=twice;
                if(push(a,-1,one,two)){
                    if(push(b,-1,one,two)){bool found=lift();pop();if(found){pop();return true;}}
                    pop();
                }
            }
            if(!s)break;
        }
        return false;
    }
    bool walk(int i,Bits once,Bits twice){
        ++nodes;
        for(int a=0;a<10;++a) {
            if(used[a]+minFuture[i][a]>want[a] || used[a]+maxFuture[i][a]+freeRows<want[a])return false;
        }
        if(i==(int)groups.size())return finish(once,twice);
        for(const auto& opt:groups[i].options){
            Bits one=once,two=twice;int added=0;
            for(Row s:opt){if(!push(s,groups[i].point,one,two))break;++added;}
            bool found=added==(int)opt.size()&&walk(i+1,one,two);
            while(added-->0)pop();
            if(found)return true;
        }
        return false;
    }
    bool run(std::vector<int> const& x){
        int deficient=x[1],b=x[16],cycle=0;
        std::array<int,7> rep{};
        want.fill(6);if(deficient>=0)--want[deficient];
        auto addFixed=[&](Row f,int number){
            Row m=f,cycles=0;
            for(int k=0;k<number;++k,++cycle){cycles|=1u<<cycle;m|=3u<<(7+2*cycle);--want[cycle];}
            for(Row s=f;s;s&=s-1){int i=low(s);++rep[i];blocked[i]|=cycles;}
            fixed.push_back(m);unavailable|=pairs[cycles];
        };
        for(int j=0;j<b;++j)addFixed(x[17+j],1);
        for(int i=0;i<7;++i)for(int j=0;j<x[9+i];++j)addFixed(1u<<i,2);
        freeRows=(32-int(fixed.size()))/2;
        for(int i=0;i<7;++i){
            int u=(x[2+i]-rep[i])/2;freeRows-=u;
            std::vector<Row> eligible;
            for(Row s=0;s<=all;++s)if(weight(s)==4&&!(s&blocked[i])&&!(pairs[s]&unavailable))eligible.push_back(s);
            Group g{i,{}};
            if(u==0)g.options.push_back({});
            else if(u==1){for(Row s:eligible)g.options.push_back({s});}
            else if(u==2){for(Row s:eligible)for(Row t:eligible)if(s<t && !(s&t))g.options.push_back({s,t});}
            else throw std::logic_error("number of orbits through a fixed point");
            if(g.options.empty())return false;
            groups.push_back(std::move(g));
        }
        std::sort(groups.begin(),groups.end(),[](auto const&a,auto const&b){return a.options.size()<b.options.size();});
        for(int i=6;i>=0;--i){
            Row required=all,possible=0;
            for(auto const& opt:groups[i].options){Row s=0;for(Row t:opt)s|=t;required&=s;possible|=s;}
            for(int j=0;j<10;++j){
                minFuture[i][j]=minFuture[i+1][j]+(required>>j&1);
                maxFuture[i][j]=maxFuture[i+1][j]+(possible>>j&1);
            }
        }
        return walk(0,0,unavailable);
    }
};
int main(int argc,char** argv){
    if(argc!=2&&argc!=4)return 2;
    std::ifstream in(argv[1]);if(!in)return 2;std::string line;
    while(std::getline(in,line)){
        std::istringstream is(line);std::vector<int> c;int v;while(is>>v)c.push_back(v);
        if(argc==4&&(c[0]<std::stoi(argv[2])||c[0]>std::stoi(argv[3])))continue;
        Search s;bool found=s.run(c);
        std::cout<<"case "<<c[0]<<" nodes "<<s.nodes<<" parity_systems "<<s.systems<<" found "<<found<<std::endl;
        if(found)break;
    }
}
