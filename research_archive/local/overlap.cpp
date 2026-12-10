// clang++ -O3 -std=c++17 overlap.cpp -o /tmp/overlap
// Usage: /tmp/overlap seed.txt first_removed last_removed [target_size=32]
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
using Mask = uint32_t;
int count(Mask m) { return __builtin_popcount(m); }
bool compatible(Mask a, Mask b) { Mask m=a&b; return (m&(m-1))==0; }

struct Partial { Mask right, block; };
struct Stats { uint64_t tested=0, large=0, dfs=0; };
constexpr int left_count=15, right_count=16;
constexpr Mask left_mask=(1u<<left_count)-1;

bool complete(std::vector<Mask> const& candidates, int need, std::vector<Mask>& chosen, Stats& stats) {
    ++stats.dfs;
    if (need==0) return true;
    for (int i=0; i+need<=(int)candidates.size(); ++i) {
        Mask a=candidates[i];
        chosen.push_back(a);
        if (need==1) return true;
        std::vector<Mask> next;
        for (int j=i+1; j<(int)candidates.size(); ++j)
            if (compatible(a,candidates[j])) next.push_back(candidates[j]);
        if ((int)next.size()>=need-1 && complete(next,need-1,chosen,stats)) return true;
        chosen.pop_back();
    }
    return false;
}

int main(int argc,char** argv) {
    if (argc<4) return 2;
    int lo=std::stoi(argv[2]), hi=std::stoi(argv[3]), target=argc>4?std::stoi(argv[4]):32;
    if(lo<0 || hi>31 || lo>hi || target<31 || target>32) return 2;
    bool near=argc>5 && std::string(argv[5])=="one-repeat";
    Mask locked=0;int seedClashes=0;
    std::vector<Mask> original;
    std::ifstream file(argv[1]); std::string word;
    while(file>>word) {
        if(word.size()!=27 || word.find_first_not_of("01")!=std::string::npos) return 2;
        Mask m=0;
        for(int x=0;x<27;++x) if(word[x]=='1') m|=1u<<x;
        if(count(m)!=5) return 2;
        for(int h=0;h<(int)original.size();++h) if(!compatible(m,original[h])){
            if(!near||count(m&original[h])!=2||++seedClashes>1)return 2;
            locked|=(1u<<h)|(1u<<original.size());
        }
        original.push_back(m);
    }
    if(original.size()!=31 || (near&&seedClashes!=1)) return 2;
    std::set<Mask> seed(original.begin(),original.end());
    std::vector<std::vector<Partial>> by_left(1u<<left_count);
    for(int a=0;a<27;++a) for(int b=0;b<a;++b) for(int c=0;c<b;++c)
    for(int d=0;d<c;++d) for(int e=0;e<d;++e) {
        Mask m=(1u<<a)|(1u<<b)|(1u<<c)|(1u<<d)|(1u<<e);
        if(seed.count(m)) continue;
        Mask hits=0;
        for(int j=0;j<31;++j) if(!compatible(m,original[j])) hits|=1u<<j;
        if(count(hits)<=hi) by_left[hits&left_mask].push_back({hits>>left_count,m});
    }
    std::array<std::vector<Mask>,right_count+1> masks;
    for(Mask m=0;m<(1u<<right_count);++m) masks[count(m)].push_back(m);
    std::vector<std::vector<Mask>> by_right(1u<<right_count);
    std::vector<Mask> touched,pool,chosen;
    std::array<Stats,32> records{};
    for(Mask l=0;l<=left_mask;++l) {
        int nl=count(l);
        if(nl>hi || (l&locked)) continue;
        for(Mask u=l;;u=(u-1)&l) {
            for(auto p:by_left[u]) {
                auto& bucket=by_right[p.right];
                if(bucket.empty()) touched.push_back(p.right);
                bucket.push_back(p.block);
            }
            if(!u) break;
        }
        for(int nr=std::max(0,lo-nl);nr<=std::min(right_count,hi-nl);++nr) {
            int k=nl+nr, need=target-(31-k);
            auto& stats=records[k];
            for(Mask r:masks[nr]) {
                if((r<<left_count)&locked)continue;
                ++stats.tested; pool.clear();
                for(Mask v=r;;v=(v-1)&r) {
                    auto const& bucket=by_right[v];
                    pool.insert(pool.end(),bucket.begin(),bucket.end());
                    if(!v) break;
                }
                if((int)pool.size()<need) continue;
                ++stats.large; chosen.clear();
                if(complete(pool,need,chosen,stats)) {
                    Mask removed=l|(r<<left_count);
                    for(int j=0;j<31;++j) if(!(removed&(1u<<j))) chosen.push_back(original[j]);
                    if((int)chosen.size()!=target) throw std::logic_error("wrong size");
                    int repeated=0;
                    for(int i=0;i<target;++i) for(int j=0;j<i;++j){
                        int k=count(chosen[i]&chosen[j]);repeated+=k*(k-1)/2;
                    }
                    if(repeated!=seedClashes)throw std::logic_error("invalid witness");
                    std::cout<<"FOUND "<<target<<" blocks, repeated pairs "<<repeated<<", removed "<<k<<"\n";
                    for(Mask m:chosen) { for(int i=0;i<27;++i) std::cout<<((m>>i)&1u); std::cout<<'\n'; }
                    return 0;
                }
            }
        }
        for(Mask v:touched) by_right[v].clear();
        touched.clear();
    }
    std::cout<<"removed,subsets,subsets_with_enough_candidates,recursive_calls\n";
    for(int k=lo;k<=hi;++k)
        std::cout<<k<<','<<records[k].tested<<','<<records[k].large<<','<<records[k].dfs<<'\n';
}
