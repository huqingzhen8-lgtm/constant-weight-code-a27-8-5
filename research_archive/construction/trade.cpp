#include <algorithm>
#include <array>
#include <bitset>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>
using Mask=uint32_t;
static int pop(Mask x){return __builtin_popcount(x);}
static int pos(Mask x){return __builtin_ctz(x);}
bool compatible(Mask a,Mask b){Mask x=a&b;return !(x&(x-1));}
void output(const std::string& filename,const std::vector<Mask>& blocks){
    for(size_t i=0;i<blocks.size();++i){
        if(pop(blocks[i])!=5)std::abort();
        for(size_t j=0;j<i;++j)if(!compatible(blocks[i],blocks[j]))std::abort();
    }
    std::ofstream file(filename);
    for(Mask m:blocks)file<<std::bitset<27>(m)<<'\n';
}
class Trade {
    std::mt19937 rng;
    std::string prefix;
    std::array<Mask,27> leave;
    uint64_t nodes=0, cap=0;
    int bestExtraScore=11;
    bool repairWithExtra(const std::vector<Mask>& blocks,Mask extra){
        std::vector<Mask> fixed, oneClash;
        for(Mask b:blocks){
            if(compatible(b,extra))fixed.push_back(b);
            else if(pop(b&extra)==2)oneClash.push_back(b);
        }
        const bool permitOne=bestExtraScore>1 && !oneClash.empty() && rng()%2;
        Mask partner=permitOne?oneClash[rng()%oneClash.size()]:0;
        std::shuffle(fixed.begin(),fixed.end(),rng);
        int keep=std::min(int(fixed.size()),17+int(rng()%9));
        fixed.resize(keep);fixed.push_back(extra);if(permitOne)fixed.push_back(partner);
        available(fixed);found.clear();nodes=0;cap=10000;
        if(!clique(pool,32-int(fixed.size())))return false;
        fixed.insert(fixed.end(),found.begin(),found.end());
        if(permitOne){
            std::array<int,27> degree{};
            int score=0;
            for(size_t i=0;i<fixed.size();++i){
                for(Mask w=fixed[i];w;w&=w-1)++degree[pos(w)];
                for(size_t j=0;j<i;++j){int k=pop(fixed[i]&fixed[j]);score+=k*(k-1)/2;}
            }
            if(int(fixed.size())!=32||score!=1)abort();
            if(*std::max_element(degree.begin(),degree.end())<=6){
                bestExtraScore=1;std::ofstream out(prefix+"-near.txt");
                for(Mask b:fixed)out<<std::bitset<27>(b)<<'\n';
                std::cout<<"one repeated pair, verified degrees <=6"<<std::endl;
            }
            return false;
        }
        output(prefix+"-32.txt",fixed);
        return true;
    }
    bool checkExtra(const std::vector<Mask>& blocks){
        std::array<int,27> degree{};
        std::array<Mask,27> covered{};
        for(Mask row:blocks)for(Mask m=row;m;m&=m-1){
            int a=pos(m);++degree[a];covered[a]|=row;
        }
        Mask lowDegree=0;
        for(int a=0;a<27;++a)if(degree[a]<6)lowDegree|=1u<<a;
        std::vector<std::pair<int,Mask>> repairs;
        for(Mask extra=lowDegree;extra;extra=(extra-1)&lowDegree){
            if(pop(extra)!=5)continue;
            int conflict=0;
            for(Mask m=extra;m;m&=m-1)conflict+=pop(covered[pos(m)]&(m&(m-1)));
            repairs.emplace_back(conflict,extra);
            if(conflict>=bestExtraScore)continue;
            bestExtraScore=conflict;
            std::vector<Mask> extended=blocks;extended.push_back(extra);
            if(!conflict){output(prefix+"-32.txt",extended);return true;}
            std::ofstream witness(prefix+"-near.txt");
            for(Mask m:extended)witness<<std::bitset<27>(m)<<'\n';
            std::cout<<"degree-compatible extra block, repeated pairs="<<conflict<<std::endl;
        }
        if(!repairs.empty()){
            std::shuffle(repairs.begin(),repairs.end(),rng);
            auto entry=std::min_element(repairs.begin(),repairs.end(),[](auto a,auto b){return a.first<b.first;});
            for(int repeat=0;repeat<8;++repeat)if(repairWithExtra(blocks,entry->second))return true;
        }
        return false;
    }
    std::vector<Mask> found, original, pool;
    void enumerate(Mask vertices,Mask selected,int need) {
        if(need==0) {pool.push_back(selected);return;}
        while(pop(vertices)>=need) {
            Mask bit=vertices&-vertices;vertices-=bit;
            enumerate(vertices&leave[pos(bit)],selected|bit,need-1);
        }
    }
    bool clique(const std::vector<Mask>& candidates,int need) {
        if(++nodes>cap || int(candidates.size())<need)return false;
        if(need==1){found.push_back(candidates.back());return true;}
        std::vector<std::vector<Mask>> colors;
        for(Mask x:candidates){
            auto c=colors.begin();
            for(;c!=colors.end();++c)
                if(std::none_of(c->begin(),c->end(),[&](Mask y){return compatible(x,y);}))break;
            if(c==colors.end())colors.push_back({x});else c->push_back(x);
        }
        if(int(colors.size())<need)return false;
        std::vector<Mask> ordered;
        for(const auto& c:colors)ordered.insert(ordered.end(),c.begin(),c.end());
        for(int i=int(colors.size())-1;i>=need-1;--i)for(size_t j=0;j<colors[i].size();++j){
            Mask x=ordered.back();ordered.pop_back();
            std::vector<Mask> next;
            for(Mask y:ordered)if(compatible(x,y))next.push_back(y);
            if(clique(next,need-1)){found.push_back(x);return true;}
            if(nodes>cap)return false;
        }
        return false;
    }
    void available(const std::vector<Mask>& fixed) {
        for(int p=0;p<27;++p)leave[p]=((1u<<27)-1)^(1u<<p);
        for(Mask row:fixed) for(Mask m=row;m;m&=m-1)leave[pos(m)]&=~row;
        pool.clear();enumerate((1u<<27)-1,0,5);std::shuffle(pool.begin(),pool.end(),rng);
    }
    void pickPartial(std::vector<Mask>& states, int d){
        if(rng()%3){
            std::shuffle(states.begin(),states.end(),rng);
            return;
        }
        // Centre the deletion on a small collection of points or a prospective new block.
        std::array<int,27> points;std::iota(points.begin(),points.end(),0);
        std::shuffle(points.begin(),points.end(),rng);
        int k=2+rng()%5;
        Mask probe=0;
        for(int i=0;i<k;++i)probe|=1u<<points[i];
        std::vector<std::pair<int,Mask>> scores;
        for(auto x:states)scores.push_back({int(rng()%110)+pop(x&probe)*int(50+rng()%80),x});
        std::sort(scores.begin(),scores.end());
        for(size_t i=0;i<scores.size();++i)states[i]=scores[i].second;
    }
public:
    Trade(uint32_t seed,const std::string& path,std::string out):rng(seed),prefix(std::move(out)) {
        std::ifstream f(path);std::string s;
        while(f>>s)original.push_back(std::stoul(s,nullptr,2));
        if(original.size()!=31)abort();
        std::sort(original.begin(),original.end());
    }
    void run(double seconds) {
        using clock=std::chrono::steady_clock;
        auto t=clock::now();
        std::vector<Mask> state=original, farState=original;
        int bestD=0,steps=0,all31=0,walk=0;
        uint64_t totalNodes=0,timeLimited=0;
        while(std::chrono::duration<double>(clock::now()-t).count()<seconds){
            ++steps;
            int d=4+rng()%10;
            pickPartial(state,d);
            auto boundary=state.end()-d;
            std::vector<Mask> fixed(state.begin(),boundary), removed(boundary,state.end());
            available(fixed);
            nodes=0;found.clear();
            cap=500+rng()%4000;
            bool ok=clique(pool,d+1);
            totalNodes+=nodes;timeLimited+=(nodes>cap);
            if(ok){
                fixed.insert(fixed.end(),found.begin(),found.end());
                output(prefix+"-32.txt",fixed);
                std::cout<<"FOUND32 steps="<<steps<<std::endl;return;
            }
            // Retain a different packing of size 31. Forbid 1 to 5 randomly chosen removed blocks.
            std::shuffle(removed.begin(),removed.end(),rng);
            removed.resize(1+rng()%std::min(d,5));
            pool.erase(std::remove_if(pool.begin(),pool.end(),[&](Mask x){
                return std::find(removed.begin(),removed.end(),x)!=removed.end();}),pool.end());
            nodes=0;found.clear();cap=300+rng()%700;
            if(clique(pool,d)){
                ++all31;++walk;fixed.insert(fixed.end(),found.begin(),found.end());state=fixed;
                if(checkExtra(state)){std::cout<<"FOUND32"<<std::endl;return;}
                int distance=0;for(Mask x:state)distance+=!std::binary_search(original.begin(),original.end(),x);
                if(distance>bestD){bestD=distance;farState=state;output(prefix+"-31.txt",state);}
            }
            totalNodes+=nodes;timeLimited+=(nodes>cap);
            if(walk>70 && rng()%100==0){state=(rng()%2)?farState:original;walk=0;}
        }
        std::cout<<"steps="<<steps<<" accepted_31_trades="<<all31<<" largest_labelled_distance="<<bestD
                 <<" clique_nodes="<<totalNodes<<" terminated_at_node_cap="<<timeLimited<<" seed_prefix="<<prefix<<std::endl;
    }
};
int main(int argc,char**argv){if(argc!=5)return 2;Trade s(std::stoul(argv[1]),argv[2],argv[3]);s.run(std::stod(argv[4]));}
