#include <algorithm>
#include <bitset>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
using Mask = uint32_t;
static int pop(Mask x) {return __builtin_popcount(x);}
class Neighborhood {
    int radius;
    std::vector<Mask> old, pool, selection;
    std::unordered_map<Mask,std::vector<Mask>> blockedBy;
    uint64_t tested = 0, largeEnough = 0, cliqueNodes = 0;
    bool solved = false;
    bool fits(Mask a, Mask b) {
        Mask common = a & b;
        return !(common & (common-1));
    }
    bool clique(const std::vector<Mask>& candidates,int need) {
        ++cliqueNodes;
        if (int(candidates.size())<need) return false;
        if (need==1) {selection.push_back(candidates.front());return true;}
        // A colour class in the compatibility graph consists of mutually incompatible blocks.
        // Its members compete for the same one slot in any extension.
        std::vector<std::vector<Mask>> classes;
        for (auto x:candidates) {
            auto c=classes.begin();
            while(c!=classes.end() && std::any_of(c->begin(),c->end(),[&](Mask y){return fits(x,y);})) ++c;
            if (c==classes.end()) classes.push_back({x}); else c->push_back(x);
        }
        if (int(classes.size())<need) return false;
        std::vector<Mask> ordered;
        for (auto &c:classes) for (auto x:c) ordered.push_back(x);
        for(int color=int(classes.size())-1;color>=need-1;--color) {
            for(size_t j=0;j<classes[color].size();++j) {
                Mask x=ordered.back(); ordered.pop_back();
                std::vector<Mask> next;
                for(auto y:ordered) if(fits(x,y)) next.push_back(y);
                if (clique(next,need-1)) {selection.push_back(x);return true;}
            }
        }
        return false;
    }
    void search(int start,int remaining,Mask removed) {
        if (remaining==0) {
            ++tested;
            if (pool.size()<size_t(radius+1)) return;
            ++largeEnough;
            if (!clique(pool,radius+1)) return;
            solved=true;
            std::ofstream out("solution32-radius.txt");
            for (size_t i=0;i<old.size();++i) if(!(removed & (Mask(1)<<i))) out << std::bitset<27>(old[i]) << '\n';
            for (auto word:selection) out << std::bitset<27>(word) << '\n';
            return;
        }
        for(int i=start;i<=int(old.size())-remaining && !solved;++i) {
            Mask bit=Mask(1)<<i;
            size_t restore=pool.size();
            for(Mask sub=removed;;sub=(sub-1)&removed) {
                auto it=blockedBy.find(sub|bit);
                if(it!=blockedBy.end()) pool.insert(pool.end(),it->second.begin(),it->second.end());
                if(!sub)break;
            }
            search(i+1,remaining-1,removed|bit);
            pool.resize(restore);
        }
    }
public:
    Neighborhood(int r,const char* input):radius(r) {
        std::ifstream in(input);
        std::string s;
        while(in>>s) {if(s.size()!=27) std::exit(2);old.push_back(std::stoul(s,nullptr,2));}
        if (old.size()!=31) std::exit(2);
        for(size_t i=0;i<old.size();++i){
            if(pop(old[i])!=5)std::exit(2);
            for(size_t j=0;j<i;++j)if(!fits(old[i],old[j]))std::exit(2);
        }
        for(int a=0;a<27;++a)for(int b=0;b<a;++b)for(int c=0;c<b;++c)for(int d=0;d<c;++d)for(int e=0;e<d;++e){
            Mask m=(1u<<a)|(1u<<b)|(1u<<c)|(1u<<d)|(1u<<e);
            if(std::find(old.begin(),old.end(),m)!=old.end()) continue;
            Mask mask=0;
            for(size_t i=0;i<old.size();++i)if(!fits(m,old[i]))mask|=1u<<i;
            if(pop(mask)<=radius)blockedBy[mask].push_back(m);
        }
        if(blockedBy.count(0))pool=blockedBy.at(0);
    }
    void run() {
        auto t=std::chrono::steady_clock::now();
        search(0,radius,0);
        std::cout<<"radius="<<radius<<" deletion_sets="<<tested<<" enough_candidates="<<largeEnough<<" clique_nodes="<<cliqueNodes<<" solution="<<solved<<" seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()<<std::endl;
    }
};
int main(int argc,char** argv){if(argc!=3)return 2; Neighborhood s(std::atoi(argv[1]),argv[2]);s.run();}
